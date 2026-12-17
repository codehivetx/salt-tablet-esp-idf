# vendor/ghostty

Vendored `libghostty-vt` build area for ESP32-S3 (Xtensa, freestanding). This directory contains the local build script, cached toolchain, built outputs consumed by ESP-IDF, and a checked-out upstream Ghostty source tree used for builds.

## Layout

- `build-libghostty-vt-esp32s3.sh` — local build script (the supported entrypoint).
- `ghostty/` — upstream Ghostty checkout used as build source (script clones `https://github.com/ghostty-org/ghostty.git` tag `vt-1.1.0` if missing). **Do not hand-edit files in `ghostty/` for this repo's checkpoint notes; treat as upstream source.**
- `zig-esp-toolchain/` — cached Espressif Xtensa-enabled Zig download (gitignored).
- `lib/libghostty-vt.a` — static library linked by `main/CMakeLists.txt`.
- `include/ghostty/` — C headers used by the firmware.

## Build

Run:

```sh
./vendor/ghostty/build-libghostty-vt-esp32s3.sh
```

Notes:

- The script `cd`s to `vendor/ghostty/`, builds in `vendor/ghostty/ghostty/`, and installs to `PREFIX` (default: `vendor/ghostty/`).
- It uses an Espressif Xtensa-enabled Zig fork because stock Zig cannot target Xtensa. Default pinned version is `0.17.0-xtensa`.
- Env overrides: `ZIG_ESP` (use an existing Zig binary), `ZIG_ESP_VERSION`, `ZIG_ESP_BASE_URL`, `PREFIX`.
- First run may need network access for the Zig toolchain download and Zig package dependencies (unless using cached deps / `--system`).
- `main/CMakeLists.txt` links the prebuilt archive via `add_prebuilt_library(...)` and adds `vendor/ghostty/include`.

## Current status / known issues (checkpoint)

- No known-good ESP32-S3 `libghostty-vt.a` is produced yet.
- The script builds an archive (`ReleaseSmall`), but ESP-IDF linking fails because the archive is not link-complete: `xtensa-esp32s3-elf-nm --undefined-only vendor/ghostty/lib/libghostty-vt.a` reports many unresolved symbols.
- Missing symbols include Zig std/runtime and Ghostty internals (examples: `Io.Writer.writeAll`, `unicode.Utf8View.init`, `terminal.modes.modeFromInt`, `terminal.stream.Stream(terminal.stream_terminal.Handler).csiDispatchFinal`, `log.scoped(.stream).warn__func_*`) and compiler-rt symbols (`compiler_rt.*`).
- The archive currently contains only `ghostty-vt-static_zcu.o` and a cached Zig `compiler_rt.o`.
- With the current Espressif Zig (`0.17.0-xtensa`), `-Doptimize=Debug`, `ReleaseFast`, and `ReleaseSafe` fail with an Xtensa LLVM backend ICE (`Cannot scavenge register without an emergency spill slot!`); only `ReleaseSmall` has been observed to produce an archive.
- The build script arg handling bug is fixed (`DEFAULT_ARGS` is a bash array; args print/expand correctly). The remaining problem is the xtensa build output/toolchain compatibility, not this repo's ESP-IDF wiring.

## When changing the build

- Keep the script portable (bash/POSIX tools), avoid machine-specific hardcoded paths, and document env/flag/output changes in `README.md` and this file.
- Do not add submodules for Zig deps; Ghostty uses `build.zig.zon` + Zig cache / `--system`.
- After rebuilding, sanity-check the archive before running `idf.py build`:
  - `xtensa-esp32s3-elf-ar t vendor/ghostty/lib/libghostty-vt.a`
  - `xtensa-esp32s3-elf-nm --undefined-only vendor/ghostty/lib/libghostty-vt.a | head`
