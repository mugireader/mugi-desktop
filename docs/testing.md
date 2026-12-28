# Testing

| Layer | What | How |
| --- | --- | --- |
| Units | cue index, parsers, Matroska on fixtures, file matcher, language resolver, tone parsing, gloss flattening, theme, translator, settings, library, dictionary import and lookup on fixture dictionaries, fetcher hash check | `bin/test` (Qt Test, offscreen) |
| Harness | the real `Main.qml` with a fake player: hover scanning with each activation key, popup, key bindings, screenshots | `bin/test` (`harness_tests`) |
| Real | `build/mugi` on `tools/fixtures/out/cues.mkv` and a real episode | by hand, offscreen with `MUGI_SOFTWARE=1 QT_QPA_PLATFORM=offscreen mugi --screenshot out.png <file>` |

Fixtures: `python3 tools/fixtures/build_fixtures.py` (needs ffmpeg) writes `tools/fixtures/out/` (gitignored). Tests that need a missing fixture or the real dictionaries (`tools/bundle/fetch_dictionaries.py`) skip with a message instead of failing. Tests never use the network.
