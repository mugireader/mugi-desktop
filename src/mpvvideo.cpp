#include "mpvvideo.h"

#include <mpv/client.h>
#include <mpv/render.h>
#include <mpv/render_gl.h>

#include <QDebug>
#include <QGuiApplication>
#include <QImage>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QPointer>
#include <QSGSimpleTextureNode>
#include <QQuickOpenGLUtils>
#include <QQuickWindow>
#include <QtGui/qguiapplication_platform.h>
#include <qqml.h>

#include "mpvplayer.h"

namespace {
void *getProcAddress(void *, const char *name) {
    QOpenGLContext *ctx = QOpenGLContext::currentContext();
    return ctx ? reinterpret_cast<void *>(ctx->getProcAddress(name)) : nullptr;
}

class Renderer : public QQuickFramebufferObject::Renderer {
public:
    Renderer(MpvPlayer *player, QQuickFramebufferObject *item) : m_player(player), m_item(item) {}
    ~Renderer() override {
        if (m_ctx) {
            if (m_player) m_player->attachRenderContext(nullptr);
            mpv_render_context_set_update_callback(m_ctx, nullptr, nullptr);
            mpv_render_context_free(m_ctx);
        }
    }

    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override {
        if (!m_ctx && m_player && m_player->handle()) {
            mpv_opengl_init_params gl{getProcAddress, nullptr};
            const char *api = MPV_RENDER_API_TYPE_OPENGL;
            // Handing mpv the display lets VAAPI decode straight into textures instead of copying back.
            void *wl = nullptr, *x11 = nullptr;
            if (auto *w = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>()) wl = w->display();
            else if (auto *x = qGuiApp->nativeInterface<QNativeInterface::QX11Application>()) x11 = x->display();
            QList<mpv_render_param> params{{MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(api)},
                                           {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &gl}};
            if (wl) params.append({MPV_RENDER_PARAM_WL_DISPLAY, wl});
            if (x11) params.append({MPV_RENDER_PARAM_X11_DISPLAY, x11});
            params.append({MPV_RENDER_PARAM_INVALID, nullptr});
            if (mpv_render_context_create(&m_ctx, m_player->handle(), params.data()) < 0) {
                m_ctx = nullptr;
            } else {
                m_player->attachRenderContext(m_ctx);
                // A QQuickFramebufferObject only calls render() after the item itself is updated;
                // window->update() alone never draws a frame, which stalls mpv's video and audio.
                mpv_render_context_set_update_callback(m_ctx, [](void *p) {
                    QPointer<QQuickFramebufferObject> item = static_cast<Renderer *>(p)->m_item;
                    QMetaObject::invokeMethod(item, [item] { if (item) item->update(); }, Qt::QueuedConnection);
                }, this);
            }
        }
        return QQuickFramebufferObject::Renderer::createFramebufferObject(size);
    }

    void render() override {
        if (!m_ctx) return;
        QOpenGLFramebufferObject *fbo = framebufferObject();
        mpv_opengl_fbo f{static_cast<int>(fbo->handle()), fbo->width(), fbo->height(), 0};
        int flip = 0;
        mpv_render_param params[] = {{MPV_RENDER_PARAM_OPENGL_FBO, &f}, {MPV_RENDER_PARAM_FLIP_Y, &flip}, {MPV_RENDER_PARAM_INVALID, nullptr}};
        mpv_render_context_update(m_ctx);
        mpv_render_context_render(m_ctx, params);
        QQuickOpenGLUtils::resetOpenGLState();
    }


private:
    MpvPlayer *m_player;
    QPointer<QQuickFramebufferObject> m_item;
    mpv_render_context *m_ctx = nullptr;
};
}

MpvVideo::MpvVideo(QQuickItem *parent) : QQuickFramebufferObject(parent) {}

MpvPlayer *MpvVideo::mpv() const { return qobject_cast<MpvPlayer *>(m_player); }

QQuickFramebufferObject::Renderer *MpvVideo::createRenderer() const { return new ::Renderer(mpv(), const_cast<MpvVideo *>(this)); }

void MpvVideo::setPlayer(QObject *p) {
    if (m_player == p) return;
    m_player = p;
    emit playerChanged();
    update();
}

MpvVideoSw::MpvVideoSw(QQuickItem *parent) : QQuickItem(parent) { setFlag(ItemHasContents); }
MpvVideoSw::~MpvVideoSw() { freeContext(); }

void MpvVideoSw::setPlayer(QObject *p) {
    if (m_player == p) return;
    freeContext();
    m_player = p;
    emit playerChanged();
    update();
}

void MpvVideoSw::freeContext() {
    if (!m_ctx) return;
    if (auto *p = qobject_cast<MpvPlayer *>(m_player)) p->attachRenderContext(nullptr);
    mpv_render_context_set_update_callback(m_ctx, nullptr, nullptr);
    mpv_render_context_free(m_ctx);
    m_ctx = nullptr;
}

void MpvVideoSw::createContext() {
    auto *p = qobject_cast<MpvPlayer *>(m_player);
    if (m_ctx || !p || !p->handle()) return;
    const char *api = MPV_RENDER_API_TYPE_SW;
    mpv_render_param params[] = {{MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(api)}, {MPV_RENDER_PARAM_INVALID, nullptr}};
    const int rc = mpv_render_context_create(&m_ctx, p->handle(), params);
    if (rc < 0) { qWarning() << "mpv render context:" << mpv_error_string(rc); m_ctx = nullptr; return; }
    p->attachRenderContext(m_ctx);
    mpv_render_context_set_update_callback(m_ctx, [](void *self) {
        QMetaObject::invokeMethod(static_cast<MpvVideoSw *>(self), [s = static_cast<MpvVideoSw *>(self)] { s->update(); }, Qt::QueuedConnection);
    }, this);
}

QSGNode *MpvVideoSw::updatePaintNode(QSGNode *old, UpdatePaintNodeData *) {
    auto *node = static_cast<QSGSimpleTextureNode *>(old);
    createContext();
    const qreal dpr = window() ? window()->devicePixelRatio() : 1.0;
    const QSize size = (QSizeF(width(), height()) * dpr).toSize();
    if (!m_ctx || size.isEmpty()) { delete node; return nullptr; }
    if (m_frame.size() != size) m_frame = QImage(size, QImage::Format_RGB32);
    int sz[2] = {size.width(), size.height()};
    size_t stride = m_frame.bytesPerLine();
    const char *fmt = "bgr0";  // Format_RGB32 is 0xffRRGGBB, bytes B G R 0xff on little-endian
    mpv_render_param params[] = {{MPV_RENDER_PARAM_SW_SIZE, sz}, {MPV_RENDER_PARAM_SW_FORMAT, const_cast<char *>(fmt)},
                                 {MPV_RENDER_PARAM_SW_STRIDE, &stride}, {MPV_RENDER_PARAM_SW_POINTER, m_frame.bits()},
                                 {MPV_RENDER_PARAM_INVALID, nullptr}};
    mpv_render_context_update(m_ctx);  // required after every update callback, or mpv never advances frames
    if (mpv_render_context_render(m_ctx, params) < 0) { delete node; return nullptr; }
    if (!node) {
        node = new QSGSimpleTextureNode;
        node->setOwnsTexture(true);
    }
    node->setTexture(window()->createTextureFromImage(m_frame));
    node->setRect(boundingRect());
    return node;
}

void registerMpvVideoTypes() {
    qmlRegisterType<MpvVideo>("Mugi", 1, 0, "MpvVideo");
    qmlRegisterType<MpvVideoSw>("Mugi", 1, 0, "MpvVideoSw");
}
