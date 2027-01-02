#include "mpvplayer.h"

#include <mpv/client.h>
#include <mpv/render.h>

#include <QDebug>
#include <QMetaObject>
#include <QVariantMap>

namespace {
void wakeup(void *ctx) {
    QMetaObject::invokeMethod(static_cast<MpvPlayer *>(ctx), "processEvents", Qt::QueuedConnection);
}
}

QString MpvPlayer::hwdecOption(const QString &mode) {
    if (mode == "no") return "no";
    if (mode == "vaapi") return "vaapi,auto-safe";
    return "vaapi,auto-safe";  // "auto": the owner's vaapi first, then whatever mpv considers safe
}

bool MpvPlayer::needsDolbyVision(const QVariantList &tracks) {
    for (const QVariant &v : tracks) {
        const QVariantMap t = v.toMap();
        if (t["type"].toString() == "video" && t["dolby-vision-profile"].toInt() == 5) return true;
    }
    return false;
}

MpvPlayer::MpvPlayer(const QString &hwdec, QObject *parent) : PlayerBackend(parent), m_hwdecMode(hwdec) {
    m_mpv = mpv_create();
    if (!m_mpv) { qWarning() << "mpv_create failed"; return; }
    auto opt = [&](const char *k, const char *v) { mpv_set_option_string(m_mpv, k, v); };
    opt("config", "no");                 // never read ~/.config/mpv (D-06)
    opt("load-scripts", "no");
    opt("ytdl", "no");
    opt("terminal", qEnvironmentVariableIsSet("MUGI_DEBUG") ? "yes" : "no");
    if (qEnvironmentVariableIsSet("MUGI_DEBUG")) opt("msg-level", "all=v");
    opt("vo", "libmpv");
    opt("hwdec", hwdecOption(hwdec).toUtf8().constData());
    opt("keep-open", "yes");
    opt("sub-auto", "no");               // we draw subtitles ourselves (ADR-0003)
    opt("sid", "no");
    opt("sub-visibility", "no");
    opt("audio-display", "no");
    opt("osd-level", "0");
    opt("input-default-bindings", "no");
    opt("input-vo-keyboard", "no");
    opt("cache", "yes");
    opt("demuxer-max-bytes", "150MiB");
    opt("audio-client-name", "mugi");
    if (mpv_initialize(m_mpv) < 0) { qWarning() << "mpv_initialize failed"; mpv_destroy(m_mpv); m_mpv = nullptr; return; }
    mpv_observe_property(m_mpv, 1, "time-pos", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 2, "duration", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 3, "pause", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 4, "speed", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 5, "volume", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 6, "track-list", MPV_FORMAT_NONE);
    mpv_observe_property(m_mpv, 7, "hwdec-current", MPV_FORMAT_STRING);
    mpv_observe_property(m_mpv, 8, "aid", MPV_FORMAT_NONE);
    mpv_observe_property(m_mpv, 9, "vid", MPV_FORMAT_STRING);
    mpv_hook_add(m_mpv, 0, "on_preloaded", 0);
    mpv_set_wakeup_callback(m_mpv, wakeup, this);
}

MpvPlayer::~MpvPlayer() {
    if (!m_mpv) return;
    mpv_set_wakeup_callback(m_mpv, nullptr, nullptr);
    if (m_render) { mpv_render_context_free(m_render); m_render = nullptr; }
    mpv_terminate_destroy(m_mpv);
}

void MpvPlayer::command(const QStringList &args) {
    if (!m_mpv) return;
    QList<QByteArray> bytes;
    for (const auto &a : args) bytes << a.toUtf8();
    QList<const char *> argv;
    for (const auto &b : bytes) argv << b.constData();
    argv << nullptr;
    mpv_command_async(m_mpv, 0, argv.data());
}

void MpvPlayer::attachRenderContext(mpv_render_context *ctx) {
    m_render = ctx;
    if (ctx && !m_pendingPath.isEmpty()) {
        const QString path = std::exchange(m_pendingPath, QString());
        startLoad(path, m_startAt);
    }
}

void MpvPlayer::load(const QString &path, double startSeconds) {
    if (!m_mpv) { emit errorOccurred(tr("libmpv could not start.")); return; }
    m_startAt = startSeconds;
    if (!m_render) { m_pendingPath = path; return; }
    startLoad(path, startSeconds);
}

void MpvPlayer::startLoad(const QString &path, double startSeconds) {
    m_path = path;
    setLoaded(false);
    setPosition(0);
    if (startSeconds > 1) {
        const QByteArray v = QByteArray::number(startSeconds, 'f', 3);
        mpv_set_property_string(m_mpv, "start", v.constData());
    } else {
        mpv_set_property_string(m_mpv, "start", "0");
    }
    mpv_set_property_string(m_mpv, "pause", "no");
    command({"loadfile", path, "replace"});
}

void MpvPlayer::stop() { m_dolbyVision = false; command({"stop"}); }

void MpvPlayer::setPaused(bool paused) {
    if (!m_mpv) return;
    int flag = paused ? 1 : 0;
    mpv_set_property_async(m_mpv, 0, "pause", MPV_FORMAT_FLAG, &flag);
}

void MpvPlayer::seek(double seconds, bool relative, bool exact) {
    command({"seek", QString::number(seconds, 'f', 3), QString(relative ? "relative" : "absolute") + (exact ? "+exact" : "")});
    if (!relative) setPosition(seconds);  // show the target at once; mpv confirms with time-pos
}

void MpvPlayer::setSpeed(double speed) {
    if (!m_mpv) return;
    mpv_set_property_async(m_mpv, 0, "speed", MPV_FORMAT_DOUBLE, &speed);
}

void MpvPlayer::setVolume(int percent) {
    if (!m_mpv) return;
    double v = qBound(0, percent, 130);
    mpv_set_property_async(m_mpv, 0, "volume", MPV_FORMAT_DOUBLE, &v);
}

void MpvPlayer::setAudioTrack(int id) {
    if (!m_mpv) return;
    mpv_set_property_string(m_mpv, "aid", QByteArray::number(id).constData());
}

void MpvPlayer::setHardwareDecoding(const QString &mode) {
    m_hwdecMode = mode;
    if (m_mpv && !m_dolbyVision) mpv_set_property_string(m_mpv, "hwdec", hwdecOption(mode).toUtf8().constData());
}

// ADR-0007: profile 5 goes through libplacebo's filter, which applies the Dolby Vision metadata and gives
// BT.709. It reads frames from system memory, so those files decode in software.
void MpvPlayer::prepareVideo() {
    static const char *filter = "libplacebo=colorspace=bt709:color_primaries=bt709:color_trc=bt709:range=tv:format=yuv420p";
    const bool needed = needsDolbyVision(trackList());
    m_dolbyVision = needed && !m_dolbyVisionUnavailable && mpv_set_property_string(m_mpv, "vf", filter) >= 0;
    if (!m_dolbyVision) mpv_set_property_string(m_mpv, "vf", "");
    mpv_set_property_string(m_mpv, "hwdec", m_dolbyVision ? "no" : hwdecOption(m_hwdecMode).toUtf8().constData());
    if (needed && !m_dolbyVision)
        emit notice(tr("Dolby Vision colors are not available on this system, so they will look wrong."));
}

// When the filter cannot start (no Vulkan), mpv drops the video track. Wrong colors beat no picture.
void MpvPlayer::dolbyVisionFailed() {
    m_dolbyVision = false;
    m_dolbyVisionUnavailable = true;
    startLoad(m_path, qMax(m_startAt, position()));
}

QVariantList MpvPlayer::trackList() const {
    mpv_node node;
    QVariantList out;
    if (mpv_get_property(m_mpv, "track-list", MPV_FORMAT_NODE, &node) < 0) return out;
    if (node.format == MPV_FORMAT_NODE_ARRAY) {
        for (int i = 0; i < node.u.list->num; ++i) {
            const mpv_node &t = node.u.list->values[i];
            if (t.format != MPV_FORMAT_NODE_MAP) continue;
            QVariantMap m;
            for (int k = 0; k < t.u.list->num; ++k) {
                const char *key = t.u.list->keys[k];
                const mpv_node &v = t.u.list->values[k];
                if (v.format == MPV_FORMAT_STRING) m[key] = QString::fromUtf8(v.u.string);
                else if (v.format == MPV_FORMAT_INT64) m[key] = qint64(v.u.int64);
                else if (v.format == MPV_FORMAT_FLAG) m[key] = bool(v.u.flag);
            }
            out << m;
        }
    }
    mpv_free_node_contents(&node);
    return out;
}

void MpvPlayer::updateAudioTracks() {
    QVariantList out;
    int current = 0;
    for (const QVariant &track : trackList()) {
        const QVariantMap m = track.toMap();
        if (m["type"].toString() != "audio") continue;
        QString label = m["title"].toString();
        const QString lang = m["lang"].toString();
        if (label.isEmpty()) label = lang.isEmpty() ? tr("Audio %1").arg(m["id"].toInt()) : lang;
        else if (!lang.isEmpty()) label += " (" + lang + ")";
        if (m["selected"].toBool()) current = m["id"].toInt();
        out << QVariantMap{{"id", m["id"]}, {"label", label}};
    }
    setAudioTracks(out, current);
}

void MpvPlayer::processEvents() {
    while (m_mpv) {
        mpv_event *e = mpv_wait_event(m_mpv, 0);
        if (e->event_id == MPV_EVENT_NONE) break;
        switch (e->event_id) {
        case MPV_EVENT_PROPERTY_CHANGE: {
            auto *p = static_cast<mpv_event_property *>(e->data);
            const QByteArray name = p->name;
            if (name == "time-pos" && p->format == MPV_FORMAT_DOUBLE) setPosition(*static_cast<double *>(p->data));
            else if (name == "duration" && p->format == MPV_FORMAT_DOUBLE) setDuration(*static_cast<double *>(p->data));
            else if (name == "pause" && p->format == MPV_FORMAT_FLAG) setPausedState(*static_cast<int *>(p->data));
            else if (name == "speed" && p->format == MPV_FORMAT_DOUBLE) setSpeedState(*static_cast<double *>(p->data));
            else if (name == "volume" && p->format == MPV_FORMAT_DOUBLE) setVolumeState(qRound(*static_cast<double *>(p->data)));
            else if (name == "track-list" || name == "aid") updateAudioTracks();
            else if (name == "hwdec-current" && p->format == MPV_FORMAT_STRING)
                setHwdecState(QString::fromUtf8(*static_cast<char **>(p->data)));
            else if (name == "vid" && p->format == MPV_FORMAT_STRING && m_dolbyVision && loaded()
                     && qstrcmp(*static_cast<char **>(p->data), "no") == 0)
                dolbyVisionFailed();
            break;
        }
        case MPV_EVENT_HOOK:
            prepareVideo();
            mpv_hook_continue(m_mpv, static_cast<mpv_event_hook *>(e->data)->id);
            break;
        case MPV_EVENT_FILE_LOADED:
            setLoaded(true);
            emit fileLoaded();
            break;
        case MPV_EVENT_END_FILE: {
            auto *ef = static_cast<mpv_event_end_file *>(e->data);
            if (ef->reason == MPV_END_FILE_REASON_ERROR && m_dolbyVision) { dolbyVisionFailed(); break; }
            if (ef->reason == MPV_END_FILE_REASON_EOF) emit endReached();
            else if (ef->reason == MPV_END_FILE_REASON_ERROR)
                emit errorOccurred(tr("mpv could not play this file: %1").arg(QString::fromUtf8(mpv_error_string(ef->error))));
            if (ef->reason != MPV_END_FILE_REASON_EOF) setLoaded(false);
            break;
        }
        case MPV_EVENT_SHUTDOWN: return;
        default: break;
        }
    }
}
