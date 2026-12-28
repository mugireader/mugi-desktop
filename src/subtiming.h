#pragma once

#include <QString>
#include <QtMath>

// Subtitle offset in milliseconds, applied to mpv as sub-delay (FR-10). Ported from Timing.kt.
namespace SubTiming {
// Offset that makes a cue starting at cueStartMs (file time) show at nowMs.
inline qint64 alignTo(qint64 cueStartMs, qint64 nowMs) { return nowMs - cueStartMs; }

inline QString label(qint64 ms) {
    const QString sign = ms < 0 ? QStringLiteral("\u2212") : QStringLiteral("+");
    const qint64 a = qAbs(ms);
    return QStringLiteral("%1%2.%3 s").arg(sign).arg(a / 1000).arg(a % 1000, 3, 10, QChar('0'));
}

inline QString clock(double seconds) {
    const qint64 t = seconds > 0 && qIsFinite(seconds) ? qint64(seconds) : 0;
    const qint64 h = t / 3600, m = (t % 3600) / 60, s = t % 60;
    return h > 0 ? QStringLiteral("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(s, 2, 10, QChar('0'))
                 : QStringLiteral("%1:%2").arg(m).arg(s, 2, 10, QChar('0'));
}

// When to offer resuming a video (FR-01).
inline bool shouldResume(double positionSec, double durationSec) {
    return durationSec > 0 && positionSec > 5.0 && positionSec < durationSec - 10.0;
}
}

// Restores the playback state that existed before a scan (BR-01).
class ScanPauseTracker {
public:
    // Called when a scan opens the popup. Returns true if the player should pause now.
    bool onScan(bool pauseOnScan, bool isPaused) {
        if (!pauseOnScan) return false;
        if (!isPaused) m_resume = true;
        return !isPaused;
    }
    // The user changed the play state while the popup was open: do not override their choice.
    void onUserPlayToggle() { m_resume = false; }
    // Called when the popup closes. Returns true if the player should resume.
    bool onDismiss() { const bool r = m_resume; m_resume = false; return r; }
private:
    bool m_resume = false;
};
