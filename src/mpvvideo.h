#pragma once

#include <QImage>
#include <QQuickFramebufferObject>
#include <QQuickItem>
#include <QPointer>

class MpvPlayer;
class PlayerBackend;
struct mpv_render_context;

// Draws the mpv video into Qt Quick (ADR-0002). OpenGL path: a framebuffer object rendered on the
// scene graph's render thread.
class MpvVideo : public QQuickFramebufferObject {
    Q_OBJECT
    Q_PROPERTY(QObject *player READ player WRITE setPlayer NOTIFY playerChanged)
public:
    explicit MpvVideo(QQuickItem *parent = nullptr);
    Renderer *createRenderer() const override;
    QObject *player() const { return m_player; }
    void setPlayer(QObject *p);
    MpvPlayer *mpv() const;
signals:
    void playerChanged();
private:
    QPointer<QObject> m_player;
};

// Software path (MPV_RENDER_API_TYPE_SW) for the software scene graph and the offscreen harness. It is
// also what makes real-video screenshots possible without a GPU.
class MpvVideoSw : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(QObject *player READ player WRITE setPlayer NOTIFY playerChanged)
public:
    explicit MpvVideoSw(QQuickItem *parent = nullptr);
    ~MpvVideoSw() override;
    QSGNode *updatePaintNode(QSGNode *old, UpdatePaintNodeData *) override;
    QObject *player() const { return m_player; }
    void setPlayer(QObject *p);
signals:
    void playerChanged();
private:
    void createContext();
    void freeContext();
    QPointer<QObject> m_player;
    mpv_render_context *m_ctx = nullptr;
    QImage m_frame;
};

void registerMpvVideoTypes();
