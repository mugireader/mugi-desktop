#include "subtitles.h"

#include <QFile>
#include <QRegularExpression>
#include <QStringDecoder>
#include <algorithm>

#include "textutil.h"

QString profileId(Profile p) { return p == Profile::Japanese ? "ja" : p == Profile::Chinese ? "zh" : QString(); }
Profile profileFromId(const QString &id) {
    return id == "ja" ? Profile::Japanese : id == "zh" ? Profile::Chinese : Profile::None;
}

namespace LanguageResolver {
QString normalize(const QString &tag) {
    QString t = tag.toLower();
    t.replace('_', '-');
    return t.section('-', 0, 0);
}

Profile profileFor(const QString &tag) {
    if (tag.trimmed().isEmpty()) return Profile::None;
    static const QStringList ja{"ja", "jp", "jpn", "japanese"};
    static const QStringList zh{"zh", "chi", "zho", "cmn", "chs", "cht", "sc", "tc", "chinese", "yue"};
    const QString t = normalize(tag);
    if (ja.contains(t)) return Profile::Japanese;
    if (zh.contains(t)) return Profile::Chinese;
    return Profile::None;
}

Profile resolve(Profile override, const QString &trackLanguage, Profile lastUsed) {
    if (override != Profile::None) return override;
    const Profile p = profileFor(trackLanguage);
    return p != Profile::None ? p : lastUsed;
}
}

namespace SubtitleParser {
static qint64 ms(const QString &h, const QString &m, const QString &s, QString frac) {
    frac = frac.leftJustified(3, '0').left(3);
    return ((h.toLongLong() * 3600) + m.toLongLong() * 60 + s.toLongLong()) * 1000 + frac.toLongLong();
}

// Kotlin's split(',', limit = n): at most n parts, the last keeps the rest.
static QStringList splitLimit(const QString &s, QChar sep, int limit) {
    QStringList out;
    int from = 0;
    while (out.size() < limit - 1) {
        const int i = s.indexOf(sep, from);
        if (i < 0) break;
        out << s.mid(from, i - from);
        from = i + 1;
    }
    out << s.mid(from);
    return out;
}

static QList<Cue> parseTimed(const QString &text, const QRegularExpression &time, bool optionalHours) {
    static const QRegularExpression blank(QStringLiteral("\n\\s*\n"));
    QList<Cue> out;
    for (const QString &block : text.split(blank)) {
        QStringList lines;
        for (const QString &l : block.split('\n')) if (!l.trimmed().isEmpty()) lines << l;
        int i = -1;
        QRegularExpressionMatch m;
        for (int k = 0; k < lines.size(); ++k) {
            m = time.match(lines[k]);
            if (m.hasMatch()) { i = k; break; }
        }
        if (i < 0) continue;
        Q_UNUSED(optionalHours)
        const QString body = CueText::clean(lines.mid(i + 1).join('\n'));
        out.append({ms(m.captured(1), m.captured(2), m.captured(3), m.captured(4)),
                    ms(m.captured(5), m.captured(6), m.captured(7), m.captured(8)), body});
    }
    return out;
}

QList<Cue> parseSrt(const QString &text) {
    static const QRegularExpression time(R"((\d{1,2}):(\d{2}):(\d{2})[,.](\d{1,3})\s*-->\s*(\d{1,2}):(\d{2}):(\d{2})[,.](\d{1,3}))");
    return parseTimed(text, time, false);
}

QList<Cue> parseVtt(const QString &text) {
    static const QRegularExpression time(R"((?:(\d{1,2}):)?(\d{2}):(\d{2})\.(\d{3})\s*-->\s*(?:(\d{1,2}):)?(\d{2}):(\d{2})\.(\d{3}))");
    return parseTimed(text, time, true);
}

static std::optional<qint64> assTime(const QString &s) {
    static const QRegularExpression re(R"(^(\d+):(\d{2}):(\d{2})[.:](\d{1,3})$)");
    const auto m = re.match(s);
    if (!m.hasMatch()) return std::nullopt;
    // ASS uses centiseconds: "0:00:02.50" is 2.5 s.
    const QString f = m.captured(4);
    const qint64 frac = f.size() == 2 ? f.toLongLong() * 10 : f.leftJustified(3, '0').toLongLong();
    return (m.captured(1).toLongLong() * 3600 + m.captured(2).toLongLong() * 60 + m.captured(3).toLongLong()) * 1000 + frac;
}

QList<Cue> parseAss(const QString &text) {
    QStringList format;
    bool inEvents = false;
    QList<Cue> out;
    for (const QString &raw : text.split('\n')) {
        const QString line = raw.trimmed();
        if (line.startsWith('[')) { inEvents = line.compare("[Events]", Qt::CaseInsensitive) == 0; continue; }
        if (!inEvents) continue;
        if (line.startsWith("Format:", Qt::CaseInsensitive)) {
            format.clear();
            for (const QString &f : line.section(':', 1).split(',')) format << f.trimmed().toLower();
            continue;
        }
        if (!line.startsWith("Dialogue:", Qt::CaseInsensitive)) continue;
        const QStringList fmt = format.isEmpty()
            ? QStringList{"layer", "start", "end", "style", "name", "marginl", "marginr", "marginv", "effect", "text"} : format;
        const QStringList fields = splitLimit(line.mid(line.indexOf(':') + 1), ',', fmt.size());
        if (fields.size() < fmt.size()) continue;
        const auto start = assTime(fields[fmt.indexOf("start")].trimmed());
        const auto end = assTime(fields[fmt.indexOf("end")].trimmed());
        if (!start || !end) continue;
        const QString body = CueText::clean(fields[fmt.indexOf("text")]);
        if (!body.isEmpty()) out.append({*start, *end, body});
    }
    return out;
}

QList<Cue> parse(const QString &content, const QString &format) {
    QString text = content;
    if (text.startsWith(QChar(0xFEFF))) text.remove(0, 1);
    text.replace("\r\n", "\n").replace('\r', '\n');
    const QString f = format.toLower();
    if (f == "srt") return parseSrt(text);
    if (f == "ass" || f == "ssa") return parseAss(text);
    if (f == "vtt") return parseVtt(text);
    return {};
}

QString assBlockText(const QString &payload) {
    const QStringList parts = splitLimit(payload, ',', 9);
    return CueText::clean(parts.size() > 8 ? parts[8] : payload);
}

QList<Cue> parseFile(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QByteArray bytes = f.readAll();
    QString text;
    if (bytes.startsWith("\xFF\xFE") || bytes.startsWith("\xFE\xFF")) {
        QStringDecoder dec(QStringDecoder::Utf16);
        text = dec(bytes);
    } else {
        text = QString::fromUtf8(bytes);
    }
    return parse(text, path.section('.', -1));
}
}

namespace SubtitleFileMatcher {
QList<SubtitleCandidate> match(const QString &videoName, const QStringList &siblings) {
    static const QStringList formats{"srt", "ass", "ssa", "vtt"};
    static const QRegularExpression knownTag(R"(^[a-z]{2,3}([-_][a-z]{2,4})?$)", QRegularExpression::CaseInsensitiveOption);
    const QString base = videoName.left(videoName.lastIndexOf('.'));
    QList<SubtitleCandidate> out;
    for (const QString &name : siblings) {
        if (name == videoName) continue;
        const int dot = name.lastIndexOf('.');
        const QString ext = dot < 0 ? QString() : name.mid(dot + 1).toLower();
        if (!formats.contains(ext)) continue;
        const QString stem = name.left(dot);
        if (!stem.startsWith(base, Qt::CaseInsensitive)) continue;
        QString rest = stem.mid(base.size());
        int s = 0;
        while (s < rest.size() && QStringLiteral(". _-").contains(rest[s])) s++;
        rest = rest.mid(s);
        const QString tag = rest.section('.', -1);
        QString lang;
        if (!tag.isEmpty() && knownTag.match(tag).hasMatch()) lang = LanguageResolver::normalize(tag);
        out.append({name, lang, ext});
    }
    std::sort(out.begin(), out.end(), [](const SubtitleCandidate &a, const SubtitleCandidate &b) {
        const bool an = a.language.isEmpty(), bn = b.language.isEmpty();
        return an != bn ? !an : a.name < b.name;
    });
    return out;
}
}
