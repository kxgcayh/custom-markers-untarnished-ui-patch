# Building

1. Put `CustomMarkers.dll` from each supported Custom Markers version ([Nexus 191027](https://www.nexusmods.com/skyrimspecialedition/mods/191027)) in `inputs/<version>/`: 1.3.9 (archive uploaded 2026-12-09) and 1.4.0 (file 868087, uploaded 2026-12-27). `inputs.sha256` pins them. They are used for the test only and are never packed.
2. Needs Python 3.11+, LLVM (`clang-cl`, `lld-link`, `clang++`, `llvm-objdump`) and an `xwin` sysroot with `crt/` and `sdk/`. Set `LLVM_BIN` and `WINSDK_PATH` if they are not in the default places.
3. `python3 build.py` packs an INI with the colour keys only. `python3 build.py --ini <CustomMarkers.ini>` keeps that file's other settings; do not share that zip.

The zip and its `.meta` are written to `dist/`. The build stops if the test fails.

New Custom Markers version: add its DLL as `inputs/<version>/CustomMarkers.dll`, pin it in `inputs.sha256`, add the version to `kVersions` and a count to each `kCode` entry in `src/recolor.h`, and to `TARGETS` in `build.py`. Compare `include/MapTheme.h` and `src/Settings.cpp` in the [source](https://github.com/rijosan87/CustomMarkers) for new colours and INI keys. Set the constants its shading reads in `SHADES`. The test compares the `llvm-objdump` output of the DLL before and after the patch and stops at any difference that is not a listed kind of change.
