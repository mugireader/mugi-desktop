#include "pinyin.h"

namespace {
struct Ch { QChar base; int tone = 0; bool vowel = false; bool digit = false; QString raw; };

Ch classify(QChar c) {
    Ch r;
    r.raw = QString(c);
    const QString d = r.raw.normalized(QString::NormalizationForm_D);
    r.base = d[0].toLower();
    for (int k = 1; k < d.size(); ++k) {
        switch (d[k].unicode()) {
        case 0x304: r.tone = 1; break;
        case 0x301: r.tone = 2; break;
        case 0x30C: r.tone = 3; break;
        case 0x300: r.tone = 4; break;
        }
    }
    r.vowel = QStringLiteral("aeiouv").contains(r.base);
    r.digit = c >= '0' && c <= '5';
    return r;
}

QString mark(const QString &plain, int tone) {
    // plain: lower/upper letters with ü for u:/v. Mark a or e, else the o of "ou", else the last vowel.
    static const QChar marks[] = {QChar(0), QChar(0x304), QChar(0x301), QChar(0x30C), QChar(0x300)};
    if (tone < 1 || tone > 4) return plain;
    int at = -1;
    const QString low = plain.toLower();
    for (QChar v : {QChar('a'), QChar('e')}) if (at < 0) at = low.indexOf(v);
    if (at < 0 && low.contains("ou")) at = low.indexOf("ou");
    if (at < 0) for (int i = low.size() - 1; i >= 0; --i) if (QStringLiteral("iouü").contains(low[i])) { at = i; break; }
    if (at < 0) return plain;
    QString out = plain.left(at) + QString(plain[at]) + marks[tone] + plain.mid(at + 1);
    return out.normalized(QString::NormalizationForm_C);
}
}

namespace Pinyin {
QList<PinyinSyllable> syllables(const QString &reading) {
    QList<PinyinSyllable> out;
    QString word;
    auto flush = [&] {
        if (word.isEmpty()) return;
        QList<Ch> cs;
        for (QChar c : word) cs << classify(c);
        const int n = cs.size();
        auto vowelAt = [&](int i) { return i < n && cs[i].vowel; };
        int i = 0;
        while (i < n) {
            const int start = i;
            int tone = 0;
            while (i < n && !cs[i].vowel && !cs[i].digit) i++;
            if (i < n) {
                while (i < n && (cs[i].vowel || cs[i].raw == ":")) { if (cs[i].tone) tone = cs[i].tone; i++; }
                if (i < n && cs[i].base == 'n') {
                    if (i + 1 < n && cs[i + 1].base == 'g' && !vowelAt(i + 2)) i += 2;
                    else if (!vowelAt(i + 1)) i += 1;
                } else if (i < n && cs[i].base == 'r' && (i + 1 >= n || cs[i + 1].digit)) {
                    i += 1;
                }
            }
            int digit = 0;
            if (i < n && cs[i].digit) { digit = cs[i].raw.toInt(); i++; }
            if (i == start) i++;
            QString text;
            for (int k = start; k < i; ++k) if (!cs[k].digit) text += cs[k].raw;
            if (digit) {
                text.replace("u:", QString(QChar(0xFC))).replace("U:", QString(QChar(0xDC))).replace('v', QChar(0xFC)).replace('V', QChar(0xDC));
                if (digit >= 1 && digit <= 4) { text = mark(text, digit); tone = digit; }
                else tone = 5;
            }
            out.append({text, tone ? tone : 5});
        }
        word.clear();
    };
    for (QChar c : reading) {
        if (c.isSpace() || c == '\'' || c == '-' || c == QChar(0x2019) || c == QChar(0xB7)) flush();
        else word += c;
    }
    flush();
    return out;
}

QString toneColor(const QString &palette, int tone) {
    // Standard values are Zhongwen's black-background colors. Pleco's tone 3 and 4 are lightened for black.
    static const char *standard[] = {"#ee363e", "#f47c36", "#73bb4f", "#649cd3", "#a0a0a0"};
    static const char *pleco[] = {"#e30000", "#02b31c", "#6f6bff", "#c15cf0", "#8a8a8a"};
    const int i = qBound(1, tone, 5) - 1;
    return QString::fromLatin1(palette == "pleco" ? pleco[i] : standard[i]);
}
}
