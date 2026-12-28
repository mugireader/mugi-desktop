#pragma once

#include <QColor>
#include <QList>
#include <QString>

struct PinyinSyllable {
    QString text;  // marked form, "xiáng"
    int tone = 5;  // 1..4, 5 = neutral
    bool operator==(const PinyinSyllable &o) const { return text == o.text && tone == o.tone; }
};

namespace Pinyin {
// Splits a reading into syllables with their tones (FR-14). Accepts spaced and unspaced pinyin with
// diacritics ("xiángxì", "chī fàn") and tone numbers ("xiang2 xi4", "lu:4"); numbers are converted to marks.
QList<PinyinSyllable> syllables(const QString &reading);
// Tone colors on a black background. palette: "standard" (Zhongwen) or "pleco". Tone 5 is neutral.
QString toneColor(const QString &palette, int tone);
}
