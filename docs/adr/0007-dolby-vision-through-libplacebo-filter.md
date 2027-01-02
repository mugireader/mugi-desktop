# Dolby Vision profile 5 through mpv's libplacebo filter

Approved by the owner, 2027-01-01.

Dolby Vision profile 5 video has no HDR10 or SDR base layer. mpv's window output `gpu-next` handles it, but the render API (ADR-0002) uses the older `gpu` renderer, which ignores the Dolby Vision metadata, so these files play green and purple. For these files only, Mugi sets mpv's `libplacebo` video filter, which applies the metadata and outputs BT.709 (SDR).

## Considered Options

- **Leave it, or only warn:** whole series are released in profile 5 only.
- **Filter for every video:** costs GPU time and zero-copy decoding for files that already look right.
- **Filter for profile 5 only (chosen):** set in mpv's `on_preloaded` hook, where the tracks are known and decoding has not started.

## Consequences

- These files decode in software: the filter needs frames in system memory, and copying them back from VAAPI was slower (43 fps against 72 fps at 3840x1608 on the owner's Intel Arc 130T/140T). The hardware decoding setting applies again with the next file.
- The filter needs FFmpeg built with libplacebo, and Vulkan. When it cannot start, mpv drops the video track, so Mugi reloads the file without the filter and shows a message that the colors will look wrong.
- The output is SDR. Other Dolby Vision profiles are untouched.
