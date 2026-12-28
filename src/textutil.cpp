#include "textutil.h"

#include <QRegularExpression>

namespace CueText {
QString clean(const QString &raw) {
    if (raw.isEmpty()) return {};
    static const QRegularExpression assOverride(R"(\{[^}]*\})");
    static const QRegularExpression htmlTag(R"(</?(i|b|u|s|font|span|ruby|rt|rp)(\s[^>]*)?>)",
                                            QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression spaces(QStringLiteral("[ \\t\\x{3000}]+"));
    QString s = raw;
    s.replace("\r\n", "\n").replace("\\N", "\n").replace("\\n", "\n").replace("\\h", " ");
    s.remove(assOverride);
    s.remove(htmlTag);
    s.replace("&amp;", "&").replace("&lt;", "<").replace("&gt;", ">").replace("&nbsp;", " ");
    QStringList out;
    for (QString line : s.split('\n')) {
        line.replace(spaces, " ");
        line = line.trimmed();
        if (!line.isEmpty()) out << line;
    }
    return out.join('\n');
}
}

namespace LookupText {
bool isScannable(char32_t cp) {
    if (QChar::isSpace(cp)) return false;
    switch (QChar::category(cp)) {
    case QChar::Separator_Space: case QChar::Separator_Line: case QChar::Separator_Paragraph:
    case QChar::Punctuation_Connector: case QChar::Punctuation_Dash: case QChar::Punctuation_Open:
    case QChar::Punctuation_Close: case QChar::Punctuation_InitialQuote: case QChar::Punctuation_FinalQuote:
    case QChar::Punctuation_Other: case QChar::Symbol_Math: case QChar::Other_Control:
        return false;
    default:
        return true;
    }
}

QString from(const QString &cue, int index, int maxCodePoints) {
    if (index < 0 || index >= cue.size()) return {};
    int start = index;
    if (start > 0 && cue[start].isLowSurrogate() && cue[start - 1].isHighSurrogate()) start--;
    const char32_t first = cue[start].isHighSurrogate() && start + 1 < cue.size()
        ? QChar::surrogateToUcs4(cue[start], cue[start + 1]) : cue[start].unicode();
    if (!isScannable(first)) return {};
    int lineEnd = cue.indexOf('\n', start);
    if (lineEnd < 0) lineEnd = cue.size();
    int i = start, n = 0;
    while (i < lineEnd && n < maxCodePoints) {
        i += cue[i].isHighSurrogate() && i + 1 < lineEnd ? 2 : 1;
        n++;
    }
    return cue.mid(start, i - start);
}
}
