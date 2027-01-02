#pragma once

#include "playerbackend.h"

struct mpv_handle;
struct mpv_render_context;

// libmpv with its own configuration (D-06): never reads ~/.config/mpv. Hardware decoding follows the
// owner's mpv.conf (vaapi, else auto-safe) and mpv falls back to software decoding by itself.
class MpvPlayer : public PlayerBackend {
    Q_OBJECT
public:
    explicit MpvPlayer(const QString &hwdec = QStringLiteral("auto"), QObject *parent = nullptr);
    ~MpvPlayer() override;

    void load(const QString &path, double startSeconds) override;
    void stop() override;
    void setPaused(bool paused) override;
    void seek(double seconds, bool relative, bool exact) override;
    void setSpeed(double speed) override;
    void setVolume(int percent) override;
    void setAudioTrack(int id) override;
    void setHardwareDecoding(const QString &mode) override;

    mpv_handle *handle() const { return m_mpv; }
    // The video items keep one render context each; it must be freed before the player is destroyed.
    // The first file waits for it: with vo=libmpv a file opened earlier fails with "No render context set".
    void attachRenderContext(mpv_render_context *ctx);
    static QString hwdecOption(const QString &mode);
    // True when a video track is Dolby Vision profile 5, whose colors mpv's render API cannot show by
    // itself (ADR-0007). `tracks` is mpv's track-list.
    static bool needsDolbyVision(const QVariantList &tracks);

private slots:
    void processEvents();

private:
    void command(const QStringList &args);
    QVariantList trackList() const;
    void updateAudioTracks();
    void prepareVideo();          // runs in mpv's on_preloaded hook: tracks are known, decoding has not started
    void dolbyVisionFailed();
    mpv_handle *m_mpv = nullptr;
    mpv_render_context *m_render = nullptr;
    double m_startAt = 0;
    QString m_pendingPath, m_path;
    QString m_hwdecMode;
    bool m_dolbyVision = false;             // the conversion filter is on for this file
    bool m_dolbyVisionUnavailable = false;  // it failed once (no libplacebo or Vulkan): do not try again
    void startLoad(const QString &path, double startSeconds);
};
