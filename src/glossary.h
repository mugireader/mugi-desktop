#pragma once

#include <QString>
#include <QStringList>

// Reads Yomitan glossary JSON (structured content) for the compact popup (FR-14, mobile spec 002 FR-07).
namespace Glossary {
// The gloss texts of one glossary string: the list items of Jitendex "glossary" lists and CC-CEDICT
// "definition" lists, else plain strings or the flattened text. Examples, notes and ruby readings are dropped.
QStringList flatten(const QString &raw);

struct Headwords { QString simplified, traditional; };
// CC-CEDICT stores both forms in spans (headword-simp / headword-trad) of the glossary.
Headwords headwords(const QString &raw);

// Joins at most `cap` glosses with " ◆ " and appends " …" when more were dropped.
QString line(const QStringList &glosses, int cap = 6);
}
