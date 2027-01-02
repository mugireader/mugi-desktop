#pragma once

#include <QObject>
#include <QVariantList>

// What the session needs from a video player. MpvPlayer implements it with libmpv; tests use a fake.
// State lives here so both implementations only write through the protected setters.
class PlayerBackend : public QObject {
    Q_OBJECT
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY loadedChanged)
    Q_PROPERTY(double speed READ speed NOTIFY speedChanged)
    Q_PROPERTY(int volume READ volume NOTIFY volumeChanged)
    Q_PROPERTY(QVariantList audioTracks READ audioTracks NOTIFY audioTracksChanged)
    Q_PROPERTY(int audioTrack READ audioTrack NOTIFY audioTracksChanged)
    Q_PROPERTY(QString hwdec READ hwdec NOTIFY hwdecChanged)

public:
    using QObject::QObject;

    double position() const { return m_position; }
    double duration() const { return m_duration; }
    bool paused() const { return m_paused; }
    bool loaded() const { return m_loaded; }
    double speed() const { return m_speed; }
    int volume() const { return m_volume; }
    QVariantList audioTracks() const { return m_audioTracks; }
    int audioTrack() const { return m_audioTrack; }
    QString hwdec() const { return m_hwdec; }

    virtual void load(const QString &path, double startSeconds) = 0;
    virtual void stop() = 0;
    virtual void setPaused(bool paused) = 0;
    // exact seeks land on the requested time instead of the nearest keyframe.
    virtual void seek(double seconds, bool relative, bool exact) = 0;
    virtual void setSpeed(double speed) = 0;
    virtual void setVolume(int percent) = 0;
    virtual void setAudioTrack(int id) = 0;
    virtual void setHardwareDecoding(const QString &mode) { Q_UNUSED(mode) }

signals:
    void positionChanged();
    void durationChanged();
    void pausedChanged();
    void loadedChanged();
    void speedChanged();
    void volumeChanged();
    void audioTracksChanged();
    void hwdecChanged();
    void fileLoaded();
    void endReached();
    void errorOccurred(const QString &message);
    void notice(const QString &message);   // the file still plays, but the user should know something

protected:
    void setPosition(double v) { if (v != m_position) { m_position = v; emit positionChanged(); } }
    void setDuration(double v) { if (v != m_duration) { m_duration = v; emit durationChanged(); } }
    void setPausedState(bool v) { if (v != m_paused) { m_paused = v; emit pausedChanged(); } }
    void setLoaded(bool v) { if (v != m_loaded) { m_loaded = v; emit loadedChanged(); } }
    void setSpeedState(double v) { if (v != m_speed) { m_speed = v; emit speedChanged(); } }
    void setVolumeState(int v) { if (v != m_volume) { m_volume = v; emit volumeChanged(); } }
    void setAudioTracks(const QVariantList &t, int current) { m_audioTracks = t; m_audioTrack = current; emit audioTracksChanged(); }
    void setHwdecState(const QString &v) { if (v != m_hwdec) { m_hwdec = v; emit hwdecChanged(); } }

private:
    double m_position = 0, m_duration = 0, m_speed = 1;
    bool m_paused = false, m_loaded = false;
    int m_volume = 100, m_audioTrack = 0;
    QVariantList m_audioTracks;
    QString m_hwdec;
};
