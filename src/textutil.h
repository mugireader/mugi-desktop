#pragma once

#include <QString>

// Turns raw subtitle text into the plain text the overlay draws (FR-04). Ported from CueText.kt.
namespace CueText {
QString clean(const QString &raw);
}

// Builds the text sent to the dictionary from a hovered character (FR-05). Ported from LookupText.kt.
// `index` is a UTF-16 offset. The result starts at the code point containing it and runs to the end
// of the line, capped at maxCodePoints. Empty when whitespace or punctuation is hovered.
namespace LookupText {
QString from(const QString &cue, int index, int maxCodePoints = 24);
bool isScannable(char32_t cp);
}
