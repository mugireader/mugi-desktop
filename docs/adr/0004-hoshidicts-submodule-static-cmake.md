# hoshidicts as a pinned submodule, built with CMake into static libraries

Approved by the owner's delegation, 2026-12-27.

The dictionary engine is `hoshidicts` (Manhhao, GPL-3.0; fork by HuangAntimony with Chinese support), the same engine and commit as Mugi Reader (`5293a12`, via its `hoshidicts-kotlin-bridge` pin), so dictionaries and lookups behave the same on both. We add it as `third_party/hoshidicts` directly (the bridge only adds Android JNI code we do not need).

hoshidicts ships a CMake project with its own dependencies (glaze, zstd, libdeflate, utf8proc, unordered_dense, utfcpp, xxHash as submodules). The app builds with qmake6 (the omarchy-app convention). `bin/build-hoshidicts` runs CMake once and produces static archives in `build/hoshidicts`; `mugi.pro` includes the headers and links those archives. `bin/build` and `bin/test` call it first.

## Considered Options

- **Port the qmake project by hand** (list ~40 source files and four third-party libraries, compile zstd and libdeflate through qmake): fragile whenever the submodule updates.
- **Switch the whole app to CMake:** works, but departs from the platform convention for no gain for the app's own code.
- **Static archives from CMake (chosen):** one extra build dependency (`cmake`), no change when the submodule moves.

## Consequences

- Build dependency `cmake` and a C++23 compiler (GCC 13+/Clang 17+, from hoshidicts). Documented in the README.
- First build compiles hoshidicts (about a minute); later builds reuse `build/hoshidicts`.
