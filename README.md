# Mugi Desktop

![Hovering 学校 in a Japanese subtitle opens a compact dictionary popup](docs/screenshots/japanese.png)

A video player for Linux whose subtitles you can scan. Video plays through mpv (libmpv). The subtitle line is drawn by the app as text, so hovering a word looks it up in your Yomitan dictionaries, like the Yomitan and Zhongwen browser extensions but inside the player. Japanese uses Jitendex, Chinese uses CC-CEDICT. It is the desktop sibling of the Android app [Mugi Reader](https://github.com/mugireader/mugi-reader).

Part of the **milk** organization (tools for language learning). GPL-3.0-or-later.

![Chinese popup with simplified and traditional headwords and pinyin colored by tone](docs/screenshots/chinese.png)

## Features

- **Hover to scan.** Plain hover by default, or hold Shift, Ctrl or Alt (Settings). No click needed. The scanned characters are highlighted and the popup never covers the subtitle lines.
- **Compact popup** in the style of Zhongwen: headword (Japanese with furigana; Chinese as simplified and traditional, with pinyin colored by tone), then the glosses on one line joined by ` ◆ `, at most 6. Standard and Pleco tone palettes, optional pure-black background. Drawn natively in Qt Quick, no web engine.
- **Two subtitle lines.** The scanned line at the bottom, a second track (English by default) at the top, like a dual-subs script. `Ctrl+T` swaps them. A second line in Japanese or Chinese is scannable too.
- **Real cue navigation.** `Ctrl+←/→` jumps to the previous or next line, also on subtitle tracks embedded in MKV that mpv's own `sub-seek` cannot see, because the app reads them itself.
- **Timing fixes from the keyboard.** Align the timing to the previous or next line, or nudge ±100 ms. Offsets are remembered per video and per track. `Tab` (or a click on a line) picks which line the timing keys adjust, so a late top line can be fixed without touching the bottom one; a thin accent bar marks the top line while it is the target.
- **Subtitles from anywhere.** `Name.<lang>.srt|ass|ssa|vtt` next to the video (also `.Jpn`, `.Chs`, `.Eng` from Netflix rips) and embedded MKV text tracks.
- **Dictionaries per language.** Import Yomitan zips (terms, frequency, pitch, kanji) per profile. The profile follows the subtitle language. First run offers to download Jitendex and CC-CEDICT (checked by SHA-256).
- **Resumes** where you stopped, remembers the tracks you picked, queues the other episodes of the folder.
- **Works anywhere**: any Linux with Qt 6 and libmpv, Wayland or X11. If you run [Omarchy](https://omarchy.org), the accent color, corner rounding and language follow it live. Without it, the Mugi look (near-black, purple accent from the logo) and your system language are used.
- It never reads or changes `~/.config/mpv`. Hardware decoding is set up in the app (VAAPI first, then mpv's safe choices, then software).

## Install

Arch (the package builds from this checkout):

```sh
git clone --recurse-submodules https://github.com/mugireader/mugi-desktop
cd mugi-desktop
bin/install            # builds the package; installs it if sudo needs no password
sudo pacman -U pkgbuild/mugi-*.pkg.tar.zst     # otherwise run this yourself
```

Then `mugi` appears in your launcher, `mugi episode.mkv` or `mugi ~/videos/show/` works from a terminal, and "Open with Mugi" works from the file manager. mpv stays your default player unless you choose otherwise.

### Build from source

```sh
git clone --recurse-submodules https://github.com/mugireader/mugi-desktop
cd mugi-desktop
bin/build              # builds hoshidicts with CMake, then the app with qmake6: build/mugi
bin/test               # Qt Test, offscreen, no network (needs: python3 tools/fixtures/build_fixtures.py)
```

Build dependencies: a C++23 compiler (GCC 13+ or Clang 17+, required by hoshidicts), `make`, `cmake`, `git`, `pkg-config`, Qt 6.6+ (base, declarative with Quick Controls and Dialogs, svg) and libmpv.

| Distro | Packages |
| --- | --- |
| Arch | `pacman -S base-devel cmake git qt6-base qt6-declarative qt6-svg mpv xdg-desktop-portal` (optional: `qt6-wayland noto-fonts-cjk`) |
| Debian / Ubuntu 24.04+ | `apt install build-essential cmake git pkg-config qt6-base-dev qt6-declarative-dev qt6-svg-dev libmpv-dev qml6-module-qtquick-controls qml6-module-qtquick-dialogs qml6-module-qtquick-layouts qml6-module-qtquick-window qml6-module-qtquick-templates qt6-svg-plugins fonts-noto-cjk xdg-desktop-portal` (Debian 12 needs a newer GCC) |
| Fedora | `dnf install gcc-c++ make cmake git pkgconf-pkg-config qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtsvg-devel mpv-libs-devel google-noto-serif-cjk-fonts xdg-desktop-portal` |

Only the Arch build is tested so far; the Debian and Fedora lines are the equivalent package names, not verified.

Subtitles are drawn in "Noto Serif CJK JP" by default (Settings: SC or Yu Mincho). Install a CJK serif font, or pick one that you have.

## Keys

| Key | Action |
| --- | --- |
| `Space` | Pause or play |
| `Ctrl+←` / `Ctrl+→` | Previous / next subtitle line |
| `Ctrl+Shift+←` / `Ctrl+Shift+→` | Align the timing target so its previous / next line shows now |
| `z` / `Z` | Subtitle delay −0.1 s / +0.1 s, for the timing target (bottom line by default) |
| `Tab` | Switch the timing target between the bottom and the top line (a click on a line also targets it) |
| `j` / `J` | Next / previous scanned subtitle track (then off) |
| `Ctrl+T` | Swap the scanned line and the second line |
| `←` / `→` | Seek 5 s |
| `↓` / `↑` | Seek 60 s |
| `>` / `<` | Next / previous file in the folder |
| `f` | Fullscreen |
| `Esc` | Close the popup, the panel or help, leave fullscreen |
| `?` | Shortcuts overlay |
| `Ctrl+O` | Open a video |
| `q` | Quit |
| Click / double click | Pause / fullscreen |

Word navigation with `b`/`n` like Zhongwen is planned (`docs/roadmap.md`).

## How it's built

Spec-driven: `CLAUDE.md`, `docs/specs/`, `docs/adr/`. Start with `docs/handoff.md`. C++17 and Qt Quick, qmake6; libmpv through its render API (ADR-0002); the dictionary engine is a pinned submodule built as a static library (ADR-0004).

| Part | Source | License |
| --- | --- | --- |
| Playback | [libmpv](https://mpv.io) | GPL-2.0+ / LGPL-2.1+ (as built by your distro) |
| Dictionary engine | [hoshidicts](https://github.com/Manhhao/hoshidicts), fork [HuangAntimony/hoshidicts](https://github.com/HuangAntimony/hoshidicts), submodule | GPL-3.0 |
| Cue index, subtitle parsers, Matroska reader | ported from [Mugi Reader](https://github.com/mugireader/mugi-reader) | GPL-3.0-or-later |
| UI toolkit | Qt 6 | LGPL-3.0 / GPL-3.0 |
| Build scaffolding, `Theme`, `Translator`, portal file picker | patterns from Omarchy's apps (Omacut, Monologue, Hype) | MIT, David Heinemeier Hansson |
| Fonts | Space Grotesk, JetBrains Mono (bundled, `docs/licenses/`) | OFL-1.1 |
| Tone colors | facts from [Zhongwen](https://github.com/cschiller/zhongwen) (no code copied) | n/a |

Dictionaries are not shipped. The first-run download fetches, pinned by SHA-256:

- [Jitendex](https://jitendex.org) by Stephen Kraus, CC BY-SA 4.0
- [CC-CEDICT](https://cc-cedict.org) from MDBG, CC BY-SA 4.0, as Yomitan dictionary by [MarvNC](https://github.com/MarvNC/cc-cedict-yomitan) (converter MIT)

Screenshots show made-up subtitles over a generated gradient (`tools/fixtures/build_demo.py`).
