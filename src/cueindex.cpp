#include "cueindex.h"

#include <algorithm>

CueIndex::CueIndex(QList<Cue> cues) {
    cues.erase(std::remove_if(cues.begin(), cues.end(),
                              [](const Cue &c) { return c.endMs <= c.startMs || c.text.trimmed().isEmpty(); }),
               cues.end());
    std::stable_sort(cues.begin(), cues.end(), [](const Cue &a, const Cue &b) {
        return a.startMs != b.startMs ? a.startMs < b.startMs : a.endMs < b.endMs;
    });
    // Merge cues that share a start time (ASS often splits one line into several events).
    for (const Cue &c : std::as_const(cues)) {
        if (!m_cues.isEmpty() && m_cues.last().startMs == c.startMs) {
            Cue &last = m_cues.last();
            last.endMs = std::max(last.endMs, c.endMs);
            last.text += "\n" + c.text;
        } else {
            m_cues.append(c);
        }
    }
}

int CueIndex::lastStarted(qint64 t) const {
    int lo = 0, hi = m_cues.size() - 1, ans = -1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        if (m_cues[mid].startMs <= t) { ans = mid; lo = mid + 1; } else hi = mid - 1;
    }
    return ans;
}

std::optional<Cue> CueIndex::current(qint64 t) const {
    const int k = lastStarted(t);
    if (k >= 0 && t < m_cues[k].endMs) return m_cues[k];
    return std::nullopt;
}

std::optional<Cue> CueIndex::next(qint64 t) const {
    const int k = lastStarted(t) + 1;
    if (k < m_cues.size()) return m_cues[k];
    return std::nullopt;
}

std::optional<Cue> CueIndex::previous(qint64 t) const {
    const int k = lastStarted(t);
    if (k < 0) return std::nullopt;
    if (t < m_cues[k].endMs) {
        if (k >= 1) return m_cues[k - 1];
        return std::nullopt;
    }
    return m_cues[k];
}

std::optional<Cue> CueIndex::restart(qint64 t) const {
    const int k = lastStarted(t);
    if (k >= 0) return m_cues[k];
    return std::nullopt;
}
