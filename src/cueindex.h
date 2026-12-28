#pragma once

#include <optional>

#include "cue.h"

// Sorted cues of one subtitle track (ADR-0005). Navigation follows mpv's `sub-seek` semantics, as
// measured in mobile OQ-03: inside a cue, "previous" is the cue before it; between cues it is the
// last cue that started. Ported from mugi-reader core/CueIndex.kt. `t` is playback time minus
// sub-delay, in ms.
class CueIndex {
public:
    CueIndex() = default;
    explicit CueIndex(QList<Cue> cues);

    // Where to seek so a cue is showing: just after its start, like mpv (it lands about 40 ms in).
    static constexpr qint64 LandAfterStartMs = 20;

    const QList<Cue> &cues() const { return m_cues; }
    int size() const { return m_cues.size(); }
    bool isEmpty() const { return m_cues.isEmpty(); }

    int lastStarted(qint64 t) const;                  // index of the last cue with start <= t, or -1
    std::optional<Cue> current(qint64 t) const;
    std::optional<Cue> next(qint64 t) const;          // sub-seek 1
    std::optional<Cue> previous(qint64 t) const;      // sub-seek -1
    std::optional<Cue> restart(qint64 t) const;       // sub-seek 0

private:
    QList<Cue> m_cues;
};
