# Handoff

State on 2026-12-28. Read `CLAUDE.md` first, then this file. Spec 001 (`docs/specs/001-player-and-scanning/`) is built, and spec 002 (`docs/specs/002-timing-target/`, `Tab` picks the line that `z`/`Z` and the align keys adjust) is built on top of it; the test suite is green.

## What exists

| Area | Where | Notes |
| --- | --- | --- |
| Pure logic | `src/cueindex.*`, `textutil.*`, `subtitles.*`, `matroska.*`, `subtiming.h`, `pinyin.*`, `glossary.*`, `popupmodel.*` | Ported from mugi-reader `core/`, same test cases (`tests/t_core.cpp`, `t_matroska.cpp`, `t_popup.cpp`) |
| Dictionaries | `dictionaries.*`, `dictfetcher.*`, `third_party/hoshidicts` | hoshidicts import/lookup per profile; first-run download pinned by SHA-256 (same hashes as mugi-reader) |
| Player | `mpvplayer.*`, `mpvvideo.*`, `playerbackend.h` | libmpv render API: `MpvVideo` (OpenGL FBO) and `MpvVideoSw` (software texture node, used offscreen) |
| Session | `session.*` | Tracks, auto-selection, cue navigation, offsets, scan, memory (`library.*`) |
| UI | `src/*.qml` | Main window, cue lines with hover (`CueText.qml`), popup (`PopupCard.qml`), panels, shortcuts overlay |
| Omarchy and portals | `theme.*`, `translator.*`, `portalfilepicker.*` | All optional with fallbacks (ADR-0006) |
| Packaging | `pkgbuild/`, `bin/install` | Arch package built and inspected; not installed by the agent (sudo needs a password) |

## Build and test

```sh
git submodule update --init --recursive
python3 tools/fixtures/build_fixtures.py       # fixtures (ffmpeg); gitignored
python3 tools/bundle/fetch_dictionaries.py     # optional: real Jitendex and CC-CEDICT for two more tests
bin/build && bin/test
```

Last run: 123 Qt Test cases (29 core, 7 Matroska, 15 popup, 10 dictionary, 27 session, 11 app, 24 QML harness), all passing, including the real CC-CEDICT import and lookup under 150 ms (NFR-01) and the real Jitendex gloss flattening.

Real runs (offscreen, software scene graph, libmpv decoding in software): `tools/fixtures/out/cues.mkv` and a 1080p HEVC 10-bit episode of The Bad Kids (E09, taken read-only from the trash folder because `~/Downloads/drama` did not exist) with Chinese popups and tone colors. Screenshots: `docs/screenshots/`.

## Gotchas

- Timing target (spec 002): `Session::m_timingKey` is a track key; `timingKey()` falls back to the scanned key when that track is no longer on either line. Cue navigation and scanning never use it. In `CueText.qml` the geometry `TextEdit` is `enabled: false` so it does not swallow the click meant for the cue's `TapHandler`; `Main.qml` skips the pause tap when the tap lands on a cue.
- Dolby Vision profile 5 (ADR-0007): `MpvPlayer::prepareVideo()` runs in mpv's `on_preloaded` hook. To test the fallback, run with `VK_DRIVER_FILES=/none`. There is no fixture: check by hand with a real file.
- libmpv needs `setlocale(LC_NUMERIC, "C")` (done in `main.cpp`) and a render context before the first `loadfile` (`MpvPlayer` waits for it).
- Qt `Text` has no `positionToRectangle`; `CueText.qml` overlays a transparent `TextEdit` for geometry. Keep both in sync (no `lineHeight`).
- A `QQuickPaintedItem` drew nothing on the software scene graph; `MpvVideoSw` is a texture node.
- In QML, the video items have their own `player` property, so the context object is also exposed as `appPlayer`.
- `Dictionaries::lookup` rebuilds the hoshidicts query when the dictionary set changes (`dirty`).
- Tests that need fixtures or real dictionaries skip with a message when they are missing.

## Not done or not verified

1. **OpenGL path.** `MpvVideo` was run twice on the owner's Wayland session (a short window with `--screenshot`, about 10 s each): it renders the video, subtitles and popup, and mpv loaded the `vaapi` hwdec driver on the Intel GPU. Not measured: dropped frames on a 1080p HEVC episode with VAAPI, and `Settings > Decoding with:` on a real episode. Do that by hand (NFR, ADR-0002).
2. **Portal file chooser** was not exercised against a running portal (`PortalFilePicker`); the Qt Quick Dialogs fallback is wired but also untested interactively.
3. **Package installed?** Not installed. Run `sudo pacman -U pkgbuild/mugi-0.1.0-1-x86_64.pkg.tar.zst`.
4. Debian/Ubuntu and Fedora build lines in the README are not verified.
5. Hover with held modifier keys is tested in the harness with synthetic events (Shift, Ctrl, Alt); on a real compositor, Alt+hover may be grabbed by the window manager (Hyprland uses Super, so it should be fine).
6. Only the Matroska container is read for embedded subtitles; MP4 `mov_text` is not supported.
7. Spanish is the only translation besides English (`src/i18n/es.json`).
8. W-01: `b`/`n` word navigation, the next spec (`docs/roadmap.md`).
9. Branch workflow: v1 went straight to `main` by delegation; use branches and PRs from now on (`CONTRIBUTING.md`).
