# 003 Word navigation

Status: approved by the owner, 2026-12-31. Builds W-01 of spec 001; extends FR-05 and FR-06.

## Context

Scanning needs the pointer on a character (FR-05). Zhongwen also lets the reader move the scan along the text with `n` and `b`. The owner wants the same keys here. They were reserved in spec 001 (D-05, OQ-02).

## Owner decisions (grill, 2026-12-31)

- **D-09** With no popup open, the keys start a scan, so the mouse is not needed. (Zhongwen ignores them without a popup.)
- **D-10** The keys move on the line that has the popup, else on the scanned line. The timing target (FR-16) plays no part.
- **D-11** Steps work like Zhongwen: `n` jumps past the matched word, `b` goes back one character. Checked in Zhongwen's `content.js` on 2026-12-31.
- **D-12** The keys stop at the ends of the line. They never change the cue.
- **D-13** No special pause or close rules for the keys. Without "pause on scan" the video plays on, and the popup closes when the cue changes.

## Requirements

| ID | Pri | Requirement |
| --- | --- | --- |
| FR-24 | M | **Next word.** With a popup open, `n` scans from the first character after the highlighted match. |
| FR-25 | M | **Back.** With a popup open, `b` scans from the character before the start of the highlighted match. It is not the exact reverse of `n`: it can land inside the previous word. |
| FR-26 | M | **Skipping.** Both keys keep going in their direction, one character at a time, over characters that do not scan (spaces, punctuation) or have no dictionary entry. |
| FR-27 | M | **Starting without a popup.** `n` starts at the first character of the scanned line and `b` at its last, with the skipping of FR-26. With no scanned line on screen, nothing happens. |
| FR-28 | M | **Line.** With a popup open, the keys stay on its line, top or bottom, and use that line's profile. |
| FR-29 | M | **Ends of the line.** When there is nothing left to scan in that direction, the popup, highlight and playback position stay as they are. |
| FR-30 | M | **Same popup as hover.** A scan by key gives the same popup, highlight and "pause on scan" behavior as hovering that character. Existing close rules apply (`Esc`, cue change, pointer leaving the line or popup). The activation key is not needed. |
| FR-31 | S | **Help.** The shortcuts overlay and the README list both keys, in English and Spanish. |

A character is a Unicode code point, so characters outside the BMP count as one step.

## Non-functional requirements and constraints

- NFR-01 applies to each key press. NFR-03 and NFR-05 apply unchanged.
- C-01: no Zhongwen code is copied, only its key behavior.

## Out of scope

- Zhongwen's `m` (one character forward) and its other keys.
- Splitting a line into words so `b` exactly reverses `n`. The owner wants it later as a toggle (`docs/roadmap.md`).
- Moving to another cue when the line ends (`Ctrl+Left/Right` does that).

## Open questions

None.

## Acceptance criteria

The examples use `今日は学校に行く` with a dictionary holding 今日, は, 学校, 校, に and 行く, but not 日.

- FR-24: from 今日, pressing `n` four times gives は, 学校, に, 行く.
- FR-25: from に, `b` gives 校, and `b` again gives 学校.
- FR-26: from は, `b` skips 日 (no entry) and gives 今日. In `学校、行く`, `n` from 学校 gives 行く.
- FR-27: with no popup, `n` gives 今日. `b` skips く (no entry) and gives 行く. Between cues, neither key opens a popup.
- FR-28: with the popup on a Chinese top line, `n` moves along the top line with the `zh` profile, whichever line is the timing target.
- FR-29: on 行く, `n` changes nothing; on 今日, `b` changes nothing; the playback position does not jump.
- FR-30: with activation key Shift, `n` works without Shift. With "pause on scan" on, `n` pauses and `Esc` resumes. With it off, playback goes on and the popup closes at the next cue.
- FR-31: the overlay shows `n` and `b` in both languages.

## Changelog

- 2026-12-31: first draft with owner decisions D-09 to D-13; approved by the owner.
