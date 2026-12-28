#pragma once

#include <QString>
#include <QVariantList>

#include "subtitles.h"

// Engine-independent lookup results (FR-14), filled by Dictionaries from hoshidicts.
struct GlossaryBlock {
    QString dictName, glossary, definitionTags, termTags;
    bool operator==(const GlossaryBlock &o) const { return dictName == o.dictName && glossary == o.glossary; }
};
struct FrequencyBlock { QString dictName; QStringList values; };
struct PitchBlock { QString dictName; QList<int> positions; };
struct DictEntry {
    QString matched, expression, reading;
    QList<GlossaryBlock> glossaries;
    QList<FrequencyBlock> frequencies;
    QList<PitchBlock> pitches;
    QStringList deinflection;
};

// Builds what the compact popup draws: one map per entry (FR-14). Entries are grouped by expression and
// reading like Yomitan does.
namespace PopupModel {
QList<DictEntry> group(const QList<DictEntry> &entries, int limit = 12);
QVariantList build(const QList<DictEntry> &entries, Profile profile, const QString &palette);
}
