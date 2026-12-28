# 001 Plan

Order matters: each task is test first (skill `tdd`). Status in `handoff.md`.

| ID | Task | Satisfies | Done when |
| --- | --- | --- | --- |
| T-01 | Scaffold: `mugi.pro`, `bin/*`, resources, fonts, Theme, Translator, fake player | FR-13, FR-15, NFR-04 | `bin/build` and `bin/test` run |
| T-02 | Cue, CueText, CueIndex, SubtitleParser, FileMatcher, LanguageResolver, LookupText, SubTiming (ported tests) | FR-03, FR-05, FR-07, FR-08, FR-10 | unit tests green |
| T-03 | Fixtures script and Matroska reader | FR-03, FR-07 | fixture tests green |
| T-04 | hoshidicts build, `Dictionaries` import/lookup, `DictFetcher` | FR-08, FR-09, NFR-01 | fixture tests green |
| T-05 | Glossary flatten, Pinyin, PopupModel | FR-14 | unit tests green |
| T-06 | `MpvPlayer`, `MpvVideo` (GL + SW) | FR-02 | cues.mkv plays, SW screenshot shows a frame |
| T-07 | `Session`: tracks, auto-selection, navigation, offsets, memory, scan | FR-01, FR-06, FR-07, FR-10, FR-11 | session tests with fake player |
| T-08 | QML UI and shortcuts, popup, panels, harness tests | FR-04, FR-05, FR-06, FR-12, FR-14 | harness tests green |
| T-09 | Portal file picker, CLI args, packaging, install, README | FR-01, FR-15 | `makepkg` builds package |
| T-10 | Real-data run, screenshots, polish, handoff | all | screenshots checked |
