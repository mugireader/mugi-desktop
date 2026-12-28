#pragma once

#include "playerbackend.h"

// A scripted player for tests: time only moves when the test says so, seeks land exactly.
class FakePlayer : public PlayerBackend {
    Q_OBJECT
public:
    using PlayerBackend::PlayerBackend;
    QString loadedPath;
    double loadedStart = -1;
    QList<double> seeks;
    void load(const QString &path, double start) override {
        loadedPath = path; loadedStart = start; setLoaded(true); setDuration(duration() > 0 ? duration() : 20);
        setPosition(start); emit fileLoaded();
    }
    void stop() override {}
    void setPaused(bool p) override { setPausedState(p); }
    void seek(double s, bool relative, bool) override {
        const double target = relative ? position() + s : s;
        seeks << target; setPosition(qBound(0.0, target, duration()));
    }
    void setSpeed(double s) override { setSpeedState(s); }
    void setVolume(int v) override { setVolumeState(v); }
    void setAudioTrack(int) override {}
    void setTime(double s) { setPosition(s); }
    void setLength(double s) { setDuration(s); }
};
