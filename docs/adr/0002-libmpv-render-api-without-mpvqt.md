# libmpv through its render API, with our own Qt item (no mpvqt)

Approved by the owner's delegation, 2026-12-27.

Video plays with libmpv (`mpv_create`, `mpv_render_context_create`), the same engine as Mugi Reader and the owner's mpv. We write a small `QQuickFramebufferObject` (OpenGL) and a software fallback item instead of using the KDE library `mpvqt` (Arch `extra/mpvqt`, LGPL).

## Considered Options

- **mpvqt:** less code for the item and property bindings. Not installed on the dev machine, not in Debian/Ubuntu stable and Fedora main repos at the time of writing, and its API is shaped around QML-declared properties while we need a thin synchronous handle for the cue index, offsets and test seam. One more dependency for every user.
- **Embed mpv with `--wid`:** native window embedding conflicts with Qt Quick overlays (the cue text and popup must be drawn above the video) and does not work on Wayland.
- **Own item (chosen):** about 250 lines, depends only on `libmpv` headers, the same render path mpvKt/mpvqt use. A software item (`MPV_RENDER_API_TYPE_SW`) makes real-video offscreen tests and screenshots possible.

## Consequences

- `vo=gpu-next` of the owner's mpv.conf is a window VO and is not selectable with the render API; libmpv renders with its own `gpu` renderer on our OpenGL context. Hardware decoding (`hwdec=auto-safe`, VAAPI) is unaffected.
- Qt Quick must run on the OpenGL RHI backend for the fast path; `main.cpp` forces it unless `MUGI_SOFTWARE=1`.
- The render context must be freed on the render thread before the mpv handle is destroyed.
- The first `loadfile` waits for the render context (`vo=libmpv` has no output otherwise).
- The software item is a `QQuickItem` with a texture node. `QQuickPaintedItem` drew nothing on the software scene graph in testing.
- Zero-copy hardware decoding cannot feed the software renderer, so `hwdec=no` is used there.
