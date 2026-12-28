#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "cue.h"

// Dictionary profile: one language with its own dictionary set (FR-08).
enum class Profile { None, Japanese, Chinese };
QString profileId(Profile p);          // "ja", "zh", ""
Profile profileFromId(const QString &id);

// Maps a subtitle language tag to a profile. Ported from LanguageResolver.kt.
namespace LanguageResolver {
QString normalize(const QString &tag);                  // "zh-CN" -> "zh", "jpn" stays "jpn"
Profile profileFor(const QString &tag);                 // None when unknown or empty
// A per-video override wins, then the track language, then the last used profile.
Profile resolve(Profile override, const QString &trackLanguage, Profile lastUsed);
}

// Parses text subtitle files into cues (FR-03). Ported from SubtitleParser.kt.
namespace SubtitleParser {
QList<Cue> parse(const QString &content, const QString &format);
QList<Cue> parseSrt(const QString &text);
QList<Cue> parseVtt(const QString &text);
QList<Cue> parseAss(const QString &text);
// Text of one Matroska ASS block: "ReadOrder,Layer,Style,Name,MarginL,MarginR,MarginV,Effect,Text".
QString assBlockText(const QString &payload);
// Reads a file, guessing UTF-8 (BOM allowed) or UTF-16 with BOM, and parses it by extension.
QList<Cue> parseFile(const QString &path);
}

struct SubtitleCandidate {
    QString name;
    QString language;  // normalized tag, empty if none
    QString format;
};

// Finds external subtitle files next to a video, like mpv's sub-auto=fuzzy (FR-03).
namespace SubtitleFileMatcher {
QList<SubtitleCandidate> match(const QString &videoName, const QStringList &siblings);
}
