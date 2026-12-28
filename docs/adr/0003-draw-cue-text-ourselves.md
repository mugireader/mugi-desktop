# The app draws subtitle text itself, so it can be scanned

Same decision as mugi-reader ADR-0003. mpv's own subtitle rendering is off (`sub-visibility=no`) and the app draws the cue text in Qt Quick, so hover can map to characters. ASS styling and typesetting are lost; image subtitles (PGS, VobSub) are out of scope. This replaces the owner's texthooker workaround (mpv_websocket plus a browser page).
