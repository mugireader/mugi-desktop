# 001 Design

Status: approved by the owner's delegation, 2026-12-27. Satisfies `requirements.md`.

## 1. Architecture (FR-01..15, C-02)

One executable `mugi`, C++17, Qt 6 (Core, Gui, Qml, Quick, QuickControls2 Basic style, DBus, Network). `src/` is flat. QML owns layout, C++ owns state and anything that can fail.

| Layer | Files (`src/`) | Role |
| --- | --- | --- |
| Pure logic (Qt Core only, unit-tested) | `cue.h`, `cueindex.*`, `cuetext.*`, `subtitleparser.*`, `subtitlefilematcher.*`, `languageresolver.*`, `matroska.*`, `lookuptext.*`, `subtiming.*`, `glossary.*`, `pinyin.*`, `popupmodel.*` | Ported from mugi-reader `core/` (Kotlin to C++) plus tone parsing and gloss flattening |
| Dictionary | `dictionaries.*`, `dictfetcher.*` | hoshidicts import and lookup per profile, first-run download with SHA-256 |
| Player | `mpvplayer.*`, `mpvvideo.*`, `playerbackend.h`, `fakebackend.*` | libmpv handle, property observation, render item; `PlayerBackend` is the test seam |
| Session | `session.*` | Everything one watched video needs: tracks, cue indexes, offsets, current cues, scan state, navigation. QML sees this as `session` |
| App | `settings.*`, `library.*`, `theme.*`, `translator.*`, `filepicker.h`, `portalfilepicker.*`, `main.cpp` | Settings (QSettings), per-video memory (JSON), theme, language, portal chooser |
| QML | `Main.qml`, `CueText.qml`, `PopupCard.qml`, `ControlBar.qml`, `ShortcutsOverlay.qml`, `SettingsPanel.qml`, `DictionaryPanel.qml`, `Kit*.qml` | UI |

### Data flow

1. `Session.open(path)` starts `MpvPlayer` (hwdec options, `sub-visibility=no`, `sid=no` auto-load off), lists external files next to the video (`SubtitleFileMatcher`), parses them into `CueIndex` objects, and reads the embedded tracks in a worker thread (`MatroskaSubtitleReader`, ADR-0005).
2. mpv's `track-list` supplies embedded tracks. The scanned track and second line are chosen (FR-11) and loaded: external files are fed to mpv with `sub-add` only so audio/subtitle ids exist for the seek fallback; the text shown always comes from our own `CueIndex` by the current playback time (`time-pos` minus offset). This avoids depending on `sub-text` for embedded tracks and gives hover text instantly after seeks.
3. A 30 Hz time observer plus seek events update `session.scannedText` and `session.secondText` (FR-04, A-01 is therefore only needed for the fallback).
4. QML `CueText` lays out the text with one `Text` item per line; hover is a `HoverHandler` mapped to a character offset through `TextMetrics`/`positionAt`-style hit testing (`Text.positionAt`), and the activation key is checked against the pointer event's modifiers (FR-05, D-04).
5. `session.scan(trackRole, offset)` builds the lookup text (`LookupText`), asks `Dictionaries::lookup(profile, text)` on a worker thread, and publishes a `QVariantList` model of entries (`PopupModel`). QML draws it in `PopupCard`.

### Window layout

Video fills the window. Second line at the top, scanned line at the bottom, both centered over the picture with outline. A control bar (auto-hides after 2.5 s without pointer movement) at the bottom: play, time, seek bar, speed, tracks, volume, fullscreen. Panels (Tracks, Dictionaries, Settings) slide in from the right. Popup appears beside the hovered word, above or below depending on space, and never covers the cue lines.

## 2. Video rendering (ADR-0002)

`MpvVideo` is a `QQuickFramebufferObject` that owns an `mpv_render_context` (OpenGL). The renderer lives on the render thread, `mpv_render_context_set_update_callback` queues `update()`. When the Qt scene graph is not OpenGL (software backend, offscreen) `MpvVideoSw` (a `QQuickPaintedItem`) renders with `MPV_RENDER_API_TYPE_SW` into a `QImage`; it is also what the offscreen harness uses to take real screenshots. `main.cpp` forces the OpenGL scene graph unless `MUGI_SOFTWARE=1`.

mpv options (D-06, set programmatically, never reading `~/.config/mpv`): `config=no`, `hwdec=auto-safe` (setting `vaapi` is tried first when `VAAPI` is detectable, then falls back), `vo=libmpv`, `gpu-api=opengl` for the render API (`gpu-next` is a `vo` and does not apply to libmpv render API; recorded in ADR-0002), `keep-open=yes`, `sub-auto=no`, `sub-visibility=no`, `audio-display=no`, `osd-level=0`, `input-default-bindings=no`, `input-vo-keyboard=no`, `demuxer-max-bytes=150MiB`. Setting "Hardware decoding" offers auto-safe / off.

## 3. Cue index and Matroska (FR-07, ADR-0005)

`CueIndex` ports `CueIndex.kt` method for method: `lastStarted`, `current`, `next`, `previous`, `restart`, `back` with the same merging of shared starts. The `MatroskaSubtitleReader` ports `Matroska.kt` over a `ByteSource` interface (`FileSource` with `QFile`, `BufferSource` for tests), reading EBML IDs and sizes, `Tracks`, and the blocks of `S_TEXT/*` tracks, zlib (`qUncompress` with a prepended length header) and header-stripping compression. Navigation seeks to `start + 20 ms + sub-delay` with `seek <t> absolute+exact`.

## 4. Dictionaries (FR-08, FR-09, FR-14, ADR-0004)

`third_party/hoshidicts` (git submodule, same commit as mugi-reader's bridge) is built by `bin/build-hoshidicts` with CMake into static libraries under `build/hoshidicts`; `mugi.pro` links them. `Dictionaries` mirrors mugi-reader's `DictionaryManager`: `<data>/dictionaries/<profile>/<dir>/`, `dictionaries.json` with title, counts, enabled and order; one lookup session per profile rebuilt when dirty; import under an import lock, lookups under a short lock. `DictFetcher` downloads the two pinned zips with `QNetworkAccessManager`, streams to `.part`, verifies SHA-256 (`QCryptographicHash`), renames, then imports; the network access is behind `Fetcher` so tests inject a fake.

### Popup content (`PopupModel`)

For each `LookupResult` (grouped by expression and reading, limit 12):
- `Glossary::flatten(json)` returns the list of gloss texts: plain strings kept, structured-content nodes walked depth-first collecting `li` and top-level text, dropping nodes with `data.content` of `example-sentence*`, `extra-info`, `forms`, `xref` and similar (Jitendex classes). At most 6, then `…`.
- Chinese: `Pinyin::syllables(reading)` splits `xiáng xì` / `xiang2 xi4` into syllables with tone 1..5; palette colors from the requirements (Pleco 3 and 4 lightened for black: `#6f6bff`, `#c15cf0`, recorded here). Traditional form is read from the term's glossary prefix `Traditional:`/ the dictionary's definition tag if present, else the simplified form only (A-03; resolved in the real-data check, see handoff).
- Japanese: reading shown as furigana over the expression when it differs; frequency chips (`dict value`), pitch chips (`[n]`).

## 5. Theme, language, files (FR-13, D-02)

`Theme` follows the Omarchy template (accent from `colors.toml`, hyprctl rounding) but defaults to Mugi: accent `#9B2CF5`, foreground chosen by WCAG luminance, radius 8 without Hyprland data (a real value `0` from Hyprland is honoured). `Translator` reads `~/.config/omarchy/language` when present, else `QLocale::system()` language, catalogs in `src/i18n/*.json` (en, es), English fallback. `FilePicker` is abstract; `PortalFilePicker` calls `org.freedesktop.portal.FileChooser.OpenFile` and waits for `Response`; when the portal service is not on the bus, QML falls back to Qt Quick Dialogs.

## 6. Settings and memory

`Settings` wraps `QSettings` (`mugi/mugi`): `activationKey` (none|shift|ctrl|alt), `pauseOnScan`, `fontFamily`, `fontSize`, `tonePalette` (standard|pleco), `oledPopup`, `hwdec`. `Library` stores `<data>/library.json`: per video path key (absolute path): position, scanned and second track keys, offsets per track key, profile override; written atomically. Track key: `ext:<file name>` or `emb:<number>:<lang>`.

## 7. Test seams (NFR-05)

| Seam | Production | Test |
| --- | --- | --- |
| `PlayerBackend` | `MpvPlayer` | `FakePlayer`: scripted time, pause, seeks, track list |
| `ByteSource` | `FileSource` | `BufferSource` / fixture files |
| `Fetcher` | `NetworkFetcher` | in-memory fetcher |
| `FilePicker` | `PortalFilePicker` | fake that returns a path |
| `Theme(dir, hyprctl)`, `Translator(file, dir)` | defaults | temp dirs |
| `Dictionaries(root)` | data dir | temp dir + fixture zips |

Test binaries: `tests/mugi_tests.cpp` (units, Qt Test, names `fr05_...`) and `tests/harness_tests.cpp` (loads the real `Main.qml` with `QT_QPA_PLATFORM=offscreen`, `FakePlayer`, sends mouse and key events, grabs the window).

## 8. Requirement map

FR-01 `Session.open`, `Library`, `PortalFilePicker`, `main.cpp` args · FR-02 `MpvPlayer`, `ControlBar` · FR-03 `SubtitleFileMatcher`, `Matroska`, `Session` · FR-04 `CueText.qml`, `cuetext` · FR-05 `CueText.qml` hover, `LookupText`, `Settings.activationKey` · FR-06 `Main.qml` shortcuts, `Session` · FR-07 `CueIndex`, `Matroska` · FR-08 `LanguageResolver`, `Dictionaries` · FR-09 `DictFetcher` · FR-10 `SubTiming`, `Library` · FR-11 `Session` · FR-12 `Settings`, `SettingsPanel` · FR-13 `Theme`, `Translator` · FR-14 `Glossary`, `Pinyin`, `PopupModel`, `PopupCard.qml` · FR-15 `bin/*`, `pkgbuild/`. NFR-01 `dictionary_perf` test · NFR-05 test seams.
