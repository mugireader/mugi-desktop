# 001 Player with subtitle scanning (desktop)

Status: approved by the owner's delegation, 2026-12-27 (grill decisions D-01 to D-08 below). No blocking open questions.

## Context

The owner learns Japanese and Mandarin from dramas and anime. On the desktop mpv cannot scan its own subtitles, so each cue is streamed to a texthooker page in Chrome and scanned there with Yomitan (Japanese) or Zhongwen (Chinese). Mugi Reader (Android, `../mugi-reader`) already solves this on the phone. Mugi Desktop is its sibling: one native window where the video, the subtitles and the dictionary popup live together. See `../../context/owner-workflow.md`, `../../../../mugi-reader/docs/specs/001-player-and-scanning/requirements.md` and `.../002-compact-dictionary-style/requirements.md`.

## Owner decisions (grill)

- **D-01** Separate repo with its own spec-driven workflow and specs, copied from mugi-reader and adapted to C++/Qt.
- **D-02** Works for anyone on Linux with Qt 6 and libmpv, independent of Omarchy. Omarchy integration (accent from `~/.local/state/omarchy/current/theme/colors.toml`, Hyprland rounding, `~/.config/omarchy/language`) is used when present and silently falls back otherwise: own Mugi theme (near-black `#0D0D0D`/`#141414`, accent purple `#9B2CF5` from the logo). File dialogs go through xdg-desktop-portal with a fallback. Build with qmake6 (CMake only for the hoshidicts submodule, ADR-0004). README documents Arch, Debian/Ubuntu and Fedora. Arch `PKGBUILD` in `pkgbuild/`. GPL-3.0-or-later (hoshidicts is GPL-3.0).
- **D-03** Binary, package, `.desktop` and app id are `mugi`. Installed as a package so it shows in launchers. `mugi <file>` from a terminal and "Open with". mpv stays the user's default player.
- **D-04** Scanning is by hover, like Yomitan. Configurable activation key: none (plain hover, default), Shift, Ctrl or Alt. No click-to-scan.
- **D-05** Keys like mpv and Yomitan (table in FR-06). `b`/`n` to move the scan across words (Zhongwen) is a later spec, W-01.
- **D-06** libmpv with its own configuration. Hardware decoding like the owner's `mpv.conf` (hwdec auto/vaapi, gpu-next where available, Wayland) with safe fallbacks. The app never reads or changes `~/.config/mpv`.
- **D-07** v1 scope is FR-01 to FR-15.
- **D-08** Out of v1: EPUB and manga, phone sync, Anki, word navigation with `b`/`n`.

## Requirements

| ID | Pri | Requirement |
| --- | --- | --- |
| BR-01 | M | Scanning never loses the user's place. Hovering and leaving never changes the play state. With "pause on scan" on, leaving the popup returns to the state before (BR-01 of mobile). |
| FR-01 | M | **Open a video.** `mugi <file>`, `mugi <folder>`, Open with, the Open button (portal file chooser) and drag-and-drop. A folder opens its first video and queues the others by name. The app remembers the position per video and resumes it. |
| FR-02 | M | **Playback.** libmpv plays the video with hardware decoding where available. Play/pause, seek bar, speed, audio track, subtitle tracks, volume, fullscreen. |
| FR-03 | M | **Subtitle sources.** External files next to the video (`Name.<lang>.srt\|ass\|ssa\|vtt`, including Netflix-style `.Jpn`/`.Chs`/`.Eng`, untagged files) and the embedded Matroska text tracks (SRT, ASS/SSA, WebVTT). Picked tracks are remembered per video. Image subtitles are listed as unsupported and ignored. |
| FR-04 | M | **Cue overlay.** The app draws the cue text itself in a CJK serif; mpv's subtitle rendering is off. Formatting tags are stripped. Font family, size and vertical margin are settings. |
| FR-05 | M | **Scan by hover.** With the activation key held (or none required), hovering a character opens the popup for the text from that character to the end of the line (cap 24 code points). Leaving the cue and popup closes it after 250 ms. Punctuation and spaces do not scan. The scanned character is highlighted. |
| FR-06 | M | **Keys.** Space pause. `Ctrl+Left/Right` previous/next cue (mpv `sub-seek` semantics). `Ctrl+Shift+Left/Right` align timing to the previous/next cue. `z`/`Z` offset ∓100 ms (z: −0.1 s, Z: +0.1 s). `j`/`J` cycle the scanned subtitle track forward/backward. `Ctrl+t` swaps scanned line and second line. `?` shortcuts overlay. `q` quit. `f` fullscreen. `Left/Right` seek 5 s, `Up/Down` 60 s. `Esc` leaves fullscreen or closes the popup. |
| FR-07 | M | **Own cue index.** Cue navigation uses our index of all cues (external files parsed, embedded Matroska tracks read by our own reader, ADR-0005), not mpv's `sub-seek`. Navigation of an embedded track works once it is indexed (a background read, a fraction of a second for a local file); until then the track list shows it is still reading. The `sub-seek` fallback is dropped (changelog 2026-12-28). |
| FR-08 | M | **Dictionaries and profiles.** Import Yomitan zips (term, frequency, pitch, kanji) per profile (日本語 `ja`, 中文 `zh`) through hoshidicts. The profile follows the scanned track's language, overridable per video, with last used as fallback. Dictionaries can be enabled, ordered and deleted. |
| FR-09 | M | **First-run dictionaries.** If a profile has no dictionary, offer to download Jitendex (ja) and CC-CEDICT (zh), pinned by SHA-256 (same URLs and hashes as mugi-reader `tools/bundle/fetch_dictionaries.py`), with progress and cancel, then import. Manual import stays available. A hash mismatch discards the file. |
| FR-10 | M | **Timing.** Per-track offsets in ms (`sub-delay`/`secondary-sub-delay`), changed with `z`/`Z` and the align keys, shown briefly, remembered per video and per track. |
| FR-11 | M | **Second line.** A second track at the top of the window, the scanned line at the bottom. An English track is chosen automatically as second line when the scanned track is not English; a second line in Japanese or Chinese is scannable with its own profile. |
| FR-12 | S | **Settings.** Activation key, pause on scan, font and size, tone palette, OLED popup, hover delay, hardware decoding mode. Stored per user. |
| FR-13 | S | **Theme and language.** The Mugi theme by default. With Omarchy present, the accent follows its theme live and corners follow Hyprland rounding; the UI language follows `~/.config/omarchy/language`, else the system locale; English when no catalog exists. |
| FR-14 | M | **Compact popup** (mobile spec 002). Per entry the headword line then the **gloss line** (glosses joined by ` ◆ `, at most 6, then "…"). Japanese: expression with furigana above and frequency/pitch chips. Chinese: simplified then traditional (when different) and pinyin with each syllable colored by tone (Standard palette default, Pleco option), neutral tone included. Structured content is flattened to gloss texts; examples and notes are dropped. OLED option: popup background `#000000` instead of `#141414`. Rendered natively in Qt Quick. |
| FR-15 | M | **Packaging.** `bin/build`, `bin/test`, `bin/install` and `pkgbuild/PKGBUILD` produce package `mugi` with binary, `.desktop` (MimeType video), icon and licenses. |
| W-01 | W | Word navigation with `b`/`n` like Zhongwen (backlog: `docs/roadmap.md`). |
| W-02 | W | EPUB, manga, phone sync, Anki, network sources, image subtitles, ASS typesetting. |

## Non-functional requirements and constraints

| ID | Requirement |
| --- | --- |
| NFR-01 | Hover to popup visible under 150 ms on a warm dictionary (measured in a test with the real Jitendex when present, skipped otherwise). |
| NFR-02 | A cue navigation shows the new cue within 500 ms. Indexing an embedded track runs off the UI thread. |
| NFR-03 | Works offline. The only network use is the first-run download (FR-09), started by the user. Tests never use the network. |
| NFR-04 | Runs on plain Linux, Wayland and X11, Qt 6.6 or newer, libmpv 0.35 or newer. No Omarchy, Hyprland or KDE needed. |
| NFR-05 | Qt Test suite runs offscreen with no GPU, no display and no libmpv playback (`bin/test`). |
| C-01 | GPL-3.0-or-later. Ported code (mugi-reader core, Kotlin to C++) keeps its license; hoshidicts is GPL-3.0; Zhongwen palette values are facts, no Zhongwen code. |
| C-02 | C++17, Qt 6, qmake6. libmpv render API (ADR-0002). No WebEngine. |
| C-03 | Never read or change `~/.config/mpv` or desktop config. |

## Assumptions

- A-01 libmpv exposes `sub-text`, `secondary-sub-text` and `track-list`; with `sid` set and `sub-visibility=no`, `sub-text` still updates (mobile A-01). Verified in the first spike (see handoff).
- A-02 Jitendex and CC-CEDICT zips (pinned) import with hoshidicts. Verified by the optional real-dictionary test.
- A-03 In CC-CEDICT for Yomitan the traditional form is stored in the term's definition text. The design checks the data and falls back to showing only the simplified form.

## Open questions

| ID | Blocks | Question |
| --- | --- | --- |
| OQ-01 | FR-09 | Should the first-run download also be offered on every start while a profile is empty? Default: ask once per profile, then only from Settings. (default, confirm) |
| OQ-02 | FR-06 | `b`/`n` are reserved for W-01 and unused in v1. |

## Acceptance criteria

- FR-01: `mugi cues.mkv` plays it; closing at 15 s and reopening resumes within 2 s.
- FR-03: with `Name.mkv`, `Name.en.srt`, `Name.zh.srt` both external tracks are listed; with `Brush.Up.Life.EP01.mkv` and `.Chs/.Eng/.Jpn.srt` the languages resolve to zh, en, ja; `cues.mkv` lists its embedded Japanese track.
- FR-04: the overlay text equals mpv's `sub-text` cleaned of tags, no subtitle is burned into the frame.
- FR-05: with activation key Shift, hovering without Shift shows no popup, with Shift it does; with none, hovering the 3rd character of `今日は学校に行く` opens a popup whose headword is the longest match from that character.
- FR-06: each key in the table triggers its action (harness test per key).
- FR-07: on the embedded track of `cues.mkv`, next from t=3 s goes to 6 s; the index matches mpv `sub-seek` results (cues 2–4, 6–8, 10–12 s).
- FR-08: a `.ja` track resolves to 日本語, `.Chs` to 中文; unknown language uses the last used profile.
- FR-09: with a local test server replaced by an injected fetcher, a good file imports; a wrong hash is rejected and deleted.
- FR-10: after "align to previous", that cue shows now; the offset persists per video and track.
- FR-11: with `en` and `zh` tracks, `zh` is scanned at the bottom and `en` on top; `Ctrl+t` swaps them.
- FR-14: 详细 `xiáng xì` renders tone 2 and tone 4 colors; `ma` in 什么 uses tone 5; 食べる shows たべる as furigana; 9 glosses show 6 and "…"; OLED on gives `#000000`, off `#141414`; 详细 shows `详细 詳細`, 吃 only `吃`.
- FR-13: with a temp Omarchy directory containing `accent = "#112233"` the theme accent is `#112233`; with none it is `#9B2CF5`.
- FR-15: `makepkg` in `pkgbuild/` produces `mugi-*.pkg.tar.zst` containing `/usr/bin/mugi`, the `.desktop` and the icon.

## Changelog

- 2026-12-27: first draft with owner decisions D-01 to D-08; approved by delegation.
- 2026-12-28: built. FR-07 drops the `sub-seek` fallback (the app never loads subtitles into mpv, so mpv has no subtitle ids to `sub-seek` on). NFR-04 raises Qt to 6.6 (`QQuickOpenGLUtils`). Cue text, scan and navigation all come from our own index.
