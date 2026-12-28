# 002 Design

Satisfies `requirements.md`.

## Session (C++)

- `m_timingKey`: a track key. Empty means "the scanned line". `timingKey()` resolves it: the stored key if it is still the scanned or second track, else the scanned key (FR-19 fallback, so no extra bookkeeping when tracks change).
- `timingTarget` (`"scanned"`/`"second"`) is derived: `second` when the resolved key equals `m_secondKey`. `timingTrackName` is the track's label.
- `setSelection()` (used by swap, track pick, cycle) keeps `m_timingKey` when that track is still shown on either line, otherwise clears it. `openFile()` clears it.
- `toggleTimingTarget()` (FR-17), `setTimingTarget(role)` (FR-20).
- `nudge`, `alignToNext/Previous` use `timingKey()`; `nudgeTrack(key, ms)` adjusts any track (FR-23). Cue navigation still uses the scanned key.
- Signal `timingChanged` for the property changes; the toast uses the existing toast timer. `timingFlash` (bool, true while the toast shows) lets the bottom marker appear only during the toast (FR-21).

## QML

- `CueText` gets `property bool targeted` and `property bool flash`; it draws a 3 px accent `Rectangle` at its left edge when `targeted` and `role == "second"`, or when `flash` and targeted (bottom). A `TapHandler` sets the target on click.
- `Main.qml`: `Shortcut Tab`. The stage `TapHandler` (pause on click) ignores taps while the pointer is over a cue line, so a click on a line does not pause (FR-20).
- `SidePanel.qml`: − / + `KitButton`s per track call `session.nudgeTrack`.
- `ShortcutsOverlay.qml`, README table and `es.json` get the new key and strings.

## Tests

`tests/t_session.cpp` (FR-16..19, FR-22, FR-23, persistence) and `tests/t_harness.cpp` (Tab and click in the real `Main.qml`, no pause on click). Test names cite the FR.
