# Cue navigation uses our own cue index, not mpv's `sub-seek`

Same decision and measurements as mugi-reader ADR-0005. mpv's `sub-seek` only knows subtitle events it has already read, so on tracks embedded in Matroska it does nothing for unplayed cues. The app parses external SRT/ASS/VTT files and reads Matroska text tracks with its own reader (ported to C++), keeps a sorted `CueIndex`, and seeks with `seek <start + 20 ms + sub-delay> absolute+exact`, keeping `sub-seek` semantics: inside a cue "previous" is the cue before it, between cues it is the last cue that started, "next" is the first cue starting after now. Until an embedded track is indexed, navigation falls back to `sub-seek`. The cue shown is also taken from this index, so hover text is exact right after a seek.

## Consequences

- The desktop app never loads subtitles into mpv, so there is no `sub-seek` fallback while an embedded track is still being indexed; the track list shows that it is reading. Indexing is a background task and takes well under a second on a local file.
- Image-based tracks are ignored by the reader.
