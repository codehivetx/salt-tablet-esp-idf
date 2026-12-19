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
- The real artifact path is `vendor/ghostty/lib/libghostty-vt.a`; the `out/esp32s3/` path in older script comments is stale/misleading.
- It uses an Espressif Xtensa-enabled Zig fork because stock Zig cannot target Xtensa. Default pinned version is `0.17.0-xtensa`.
- Env overrides: `ZIG_ESP` (use an existing Zig binary), `ZIG_ESP_VERSION`, `ZIG_ESP_BASE_URL`, `PREFIX`.
- First run may need network access for the Zig toolchain download and Zig package dependencies (unless using cached deps / `--system`).
- `main/CMakeLists.txt` links the prebuilt archive via `add_prebuilt_library(...)` and adds `vendor/ghostty/include`.

## Current status / known issues (checkpoint)

- No known-good ESP32-S3 `libghostty-vt.a` is produced yet.
- `main/CMakeLists.txt` wiring is fine (`add_prebuilt_library` + include path). Link failures come from the archive contents, not ESP-IDF CMake wiring.
- The script builds an archive (`ReleaseSmall`), but ESP-IDF linking fails because the archive is not link-complete: `xtensa-esp32s3-elf-nm --undefined-only vendor/ghostty/lib/libghostty-vt.a` reports many unresolved symbols.
- Missing symbols include Zig std/runtime and Ghostty internals (examples: `Io.Writer.writeAll`, `unicode.Utf8View.init`, `terminal.modes.modeFromInt`, `terminal.stream.Stream(terminal.stream_terminal.Handler).csiDispatchFinal`, `log.scoped(.stream).warn__func_*`) and compiler-rt/softfloat symbols (`compiler_rt.*`, `__adddf3`, `__muldf3`, etc.).
- The archive currently contains only `ghostty-vt-static_zcu.o` and a cached Zig `compiler_rt.o`.
- With the current Espressif Zig (`0.17.0-xtensa`), `-Doptimize=Debug`, `ReleaseFast`, and `ReleaseSafe` fail with an Xtensa LLVM backend ICE (`Cannot scavenge register without an emergency spill slot!`); only `ReleaseSmall` has been observed to produce an archive.
- The build script arg handling bug is fixed (`DEFAULT_ARGS` is a bash array; args print/expand correctly). The remaining problem is the xtensa build output/toolchain compatibility, not this repo's ESP-IDF wiring.

## Critical finding: toolchain mixing (invalidate current build)

- The script reports/uses Espressif Xtensa Zig (`zig-esp-toolchain/.../zig`, `0.17.0-xtensa`), but failed sub-compilation logs show:
  - `/opt/homebrew/Cellar/zig/0.17.1/bin/zig build-lib ...`
  - `--zig-lib-dir /opt/homebrew/Cellar/zig/0.17.1/lib/zig/`
  - then `LLVM failed to parse 'xtensa-unknown-unknown-unknown': Unable to find target for this triple (no targets are registered)`
- This means Homebrew Zig 0.17.1 (no Xtensa) was used for a sub-build. Any resulting `.a` from mixed runs is not trustworthy.
- Action: rebuild with a single Zig binary only; isolate caches (`ZIG_GLOBAL_CACHE_DIR` / local cache) so Espressif Zig and Homebrew Zig do not share state.

## Local patch status (treat as fork patch, not final fix)

- `vendor/ghostty/ghostty/src/build/GhosttyLibVt.zig` was changed to skip `bundle_compiler_rt`/`bundle_ubsan_rt` when `target.result.os.tag == .freestanding`.
- Reason: bundling triggered Zig compiler-rt subcompilation on Xtensa and failed in this setup.
- This is only a workaround. It leaves compiler-rt/softfloat symbols unresolved and does NOT explain/fix missing Ghostty/Zig internal symbols.
- Per this file, `vendor/ghostty/ghostty/` is upstream source; keep this only as an explicit fork patch.

## Evaluated references

### Zig compiler-rt bundling comment

- Ref: https://github.com/ziglang/zig/issues/2551#issuecomment-495797656
- Relevance: **yes, same problem class** (Zig-produced static lib consumed by a non-Zig linker may need compiler-rt symbols).
- Modern equivalent of the old `--bundle-compiler-rt` flag is the build API: `lib.bundle_compiler_rt = true` (and `bundle_ubsan_rt` where appropriate). Ghostty already does this in `vendor/ghostty/ghostty/src/build/GhosttyLibVt.zig` for static builds.
- Not a new fix for this repo: the bundling attempt already failed earlier due to **toolchain mixing** (Espressif Xtensa Zig main build, but compiler-rt subcompile invoked Homebrew Zig 0.17.1 + Homebrew `--zig-lib-dir`, which cannot target Xtensa). That is a provenance/cache issue, not “missing bundling flag”.
- ESP-IDF nuance: disabling bundling may still link if ESP-IDF/libgcc provides soft-float/compiler-rt symbols (`__adddf3`, etc.), but that only covers runtime intrinsics. It does **not** explain/fix undefined Ghostty/Zig internal symbols (`array_hash_map.*`, terminal/stream/unicode symbols, etc.).

### Reddit thread: “How can I bundle the compiler_rt when building a static library?”

- Ref: https://www.reddit.com/r/Zig/comments/1c3lz9d/how_can_i_bundle_the_compiler_rt_when_building_a/
- Status: could not fetch directly (Reddit blocked request from this environment with a network-policy/403 page).
- Evaluation (from the known question + current Zig behavior): directionally the same advice as above — bundle compiler-rt for standalone static libs. No new actionable change beyond: after fixing toolchain provenance, retry with compiler-rt bundling enabled and verify with a real `idf.py build`.

### Codeberg `ziglang/zig#38032`: “Unable to target xtensa with LLVM”

- Ref: https://codeberg.org/ziglang/zig/issues/38032
- Upstream Zig issue, open, labels include `arch/xtensa`, `backend/llvm`, `enhancement`, `upstream`; milestone `Post-1.0`.
- Reproducer: Zig `0.18.0-dev.1708+99ab0934a`, `zig build-obj src/empty.zig -target xtensa-freestanding-none` fails with `LLVM failed to parse 'xtensa-unknown-unknown-unknown': Unable to find target for this triple (no targets are registered)`.
- Andrew Kelley: LLVM lists Xtensa in `LLVM_ALL_EXPERIMENTAL_TARGETS`, so it is disabled by default.
- Alex Rønne Petersen: even if you build LLVM yourself and enable it, the Xtensa backend is early enough that you should not expect compiler-rt to build yet.
- Relevance: confirms why stock/Homebrew Zig cannot target Xtensa and supports treating compiler-rt bundling on Xtensa as fragile. It does not invalidate our intended Espressif Xtensa Zig/LLVM fork path.

### Rockheung/zig-xtensa-esp32s3

- Ref: https://github.com/Rockheung/zig-xtensa-esp32s3 (README reviewed)
- **Not a sea change** for the current blocker.
- Useful confirmations:
  - Upstream Zig 0.17+ has Xtensa wired up, but prebuilt Zig doesn’t ship Xtensa; usable path is building Zig+LLVM from source.
  - Proven ESP-IDF integration shape is Zig **object/module linked by ESP-IDF** (their `example/`), not a freestanding prebuilt standalone `.a`.
  - Xtensa backend is fragile: `std.fmt.bufPrint` object for `-mcpu=esp32` failed on Zig 0.17.0 + LLVM 22.1.8 (`fixup value must be 4-byte aligned`), but built on Zig master + LLVM 23.1.6 with `-fno-PIC`.
- Why it doesn’t solve this repo now:
  - No `esp32s3` CPU recognized in their observed upstream setup (they built ESP32-S3 example with `-mcpu=esp32`; S3 correctness not tested). Current project targets Espressif-fork `-mcpu=esp32s3`.
  - Uses upstream LLVM Xtensa backend, not Espressif’s fork (README notes Espressif fork has a larger Xtensa backend). Risky for ESP32-S3-specific behavior.
  - Does not address the confirmed local blocker (mixed Espressif/Homebrew Zig toolchain + shared cache/provenance) or the incomplete Ghostty static archive.

## Toolchain research notes

- `kassane/zig-espressif-bootstrap` `0.17.0-xtensa` is the right toolchain (Zig 0.17.0 + Espressif LLVM 22.1.4; Xtensa CPU models including `esp32s3`).
- Xtensa backend is still fragile: observed here that Debug/ReleaseFast/ReleaseSafe hit Xtensa LLVM ICE; only `ReleaseSmall` produced an archive. Espressif LLVM has active Xtensa issues (e.g. windowed ABI/miscompile/QR asm limitations), so backend instability is plausible.

## How to evaluate the next build

1. Rebuild cleanly with Espressif Zig only (no Homebrew zig on PATH used by subcommands; isolated cache).
2. Inspect archive:
   - `xtensa-esp32s3-elf-ar t vendor/ghostty/lib/libghostty-vt.a`
   - `xtensa-esp32s3-elf-nm --undefined-only vendor/ghostty/lib/libghostty-vt.a | head`
3. Classify undefineds:
   - Runtime/softfloat/compiler-rt (`__adddf3`, etc.): may be provided by ESP-IDF/Xtensa final link.
   - Ghostty/Zig internals (`array_hash_map.*`, `terminal.*`, etc.): means the Ghostty archive is still incomplete/wrong for this target.
4. Run a real `idf.py build` to see what the ESP-IDF linker actually resolves.
5. If Ghostty/Zig internals remain undefined, switch integration to the ESP-IDF-linked object pattern (`addObject -> .o`, like `zig-esp-idf-sample` / `libghostty-esp32`) instead of a freestanding standalone `.a`, while keeping the Espressif Xtensa toolchain (`esp32s3`).

## When changing the build

- Keep the script portable (bash/POSIX tools), avoid machine-specific hardcoded paths, and document env/flag/output changes in `README.md` and this file.
- Do not add submodules for Zig deps; Ghostty uses `build.zig.zon` + Zig cache / `--system`.
- After rebuilding, sanity-check the archive before running `idf.py build`:
  - `xtensa-esp32s3-elf-ar t vendor/ghostty/lib/libghostty-vt.a`
  - `xtensa-esp32s3-elf-nm --undefined-only vendor/ghostty/lib/libghostty-vt.a | head`
