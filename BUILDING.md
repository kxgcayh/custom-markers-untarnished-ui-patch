# Building

1. Put `CustomMarkers.dll` from Custom Markers 1.3.9 ([Nexus 191027](https://www.nexusmods.com/skyrimspecialedition/mods/191027), archive uploaded 2026-12-09) in `inputs/`. `inputs.sha256` pins it. It is used for the test only and is never packed.
2. Needs Python 3.11+, LLVM (`clang-cl`, `lld-link`, `clang++`) and an `xwin` sysroot with `crt/` and `sdk/`. Set `LLVM_BIN` and `WINSDK_PATH` if they are not in the default places.
3. `python3 build.py` packs an INI with the colour keys only. `python3 build.py --ini <CustomMarkers.ini>` keeps that file's other settings; do not share that zip.

The zip and its `.meta` are written to `dist/`. The build stops if the test fails.

New Custom Markers version: replace the input, update `inputs.sha256`, run the build. If a count differs, compare `include/MapTheme.h` in the [source](https://github.com/rijosan87/CustomMarkers) and update `src/recolor.h`.
