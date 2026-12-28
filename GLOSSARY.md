# Mugi Desktop

Linux desktop video player with subtitles you can scan by hover. Terms are shared with Mugi Reader (Android) where they mean the same thing.

## Player

**Cue**:
One timed subtitle line.
_Avoid_: Line (in code), caption

**Scanned line**:
The cue of the track whose text is looked up, drawn at the bottom of the window. `Ctrl+t` swaps it with the **Second line**.

**Second line**:
The other subtitle track, drawn at the top of the window (like the owner's `dual-subs.lua`). English by default. Scannable when it is Japanese or Chinese.
_Avoid_: Secondary subs (in UI copy)

**Offset**:
The per-track subtitle delay in milliseconds, applied as mpv `sub-delay` (and `secondary-sub-delay`).
_Avoid_: Sync, timing shift

**Cue index**:
Our own sorted list of every cue of a track (ADR-0005), so navigation works on embedded Matroska tracks that mpv's `sub-seek` cannot see.

## Dictionary

**Scan**:
Hovering a character of a cue (with the activation key, if one is set) to look up the text starting there. There is no click-to-scan.

**Activation key**:
None (plain hover, default), Shift, Ctrl or Alt: must be held for a scan to happen.

**Profile**:
A language with its own dictionary set: 日本語 (`ja`) or 中文 (`zh`). Picked from the subtitle language, overridable per video, falling back to the last used.
_Avoid_: Language pack

**Popup**:
The compact Zhongwen-like card shown by the scanned word (spec 001 FR-14).

**Gloss line**:
All glosses of one entry flattened to plain text, joined by ` ◆ `, at most 6, then "…".
