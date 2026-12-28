# 002 Timing target

Status: approved by the owner's delegation, 2026-12-28. Extends FR-06, FR-10 and FR-11 of spec 001.

## Context

Each subtitle track has its own offset (FR-10), but `z`/`Z` and the align keys only act on the scanned (bottom) line. When the top line (for example English in The Bad Kids) is late and the bottom line is not, there is no way to fix it. Owner request: "focus" one of the two lines and have the timing keys act on it.

## Requirements

| ID | Pri | Requirement |
| --- | --- | --- |
| FR-16 | M | **Timing target.** The session has a timing target: the bottom (scanned) line or the top (second) line. It is the bottom line by default. The target is a track, not a position. |
| FR-17 | M | **Toggle.** `Tab` switches the target between the bottom and the top line and shows a toast naming the line, the track and its offset (e.g. "Timing: top line · English · +1.200 s"). With no second line, `Tab` keeps the bottom line and the toast says there is no top line. |
| FR-18 | M | **Keys act on the target.** `z`/`Z` and `Ctrl+Shift+←`/`→` change the offset of the targeted track only. Aligning the top line uses the top track's own cue index. Cue navigation (`Ctrl+←`/`→`) and scanning stay on the bottom line. |
| FR-19 | M | **Target follows the track.** After `Ctrl+T` the same track stays targeted (the target moves between top and bottom). If the targeted track is turned off or replaced, the target falls back to the bottom line. Opening a file resets the target to the bottom line. |
| FR-20 | M | **Click to target.** A single left click on a subtitle line (top or bottom) makes it the target. It does not pause or unpause, and hover scanning is unchanged. |
| FR-21 | M | **Indicator.** While the top line is the target, a thin accent bar sits at the left edge of the top line. The bottom line shows the same bar only while the toast is visible. No marker otherwise. |
| FR-22 | M | **Labels.** The offset toast and `offsetLabel` name the line ("Top line delay +1.200 s", "Bottom line delay −0.300 s"). |
| FR-23 | S | **Panel buttons.** Each track in the Tracks panel with a non-zero offset, or any track, has −/+ 100 ms buttons that adjust that track's offset. |

## Out of scope

Per-track offsets stay stored as in FR-10 (per video, per track key); the target itself is not stored.
