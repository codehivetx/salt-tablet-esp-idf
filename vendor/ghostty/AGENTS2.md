# AGENTS2.md (handoff / second-opinion notes)

## Current state (verified)
- Built artifact path is `vendor/ghostty/lib/libghostty-vt.a` (script prefix defaults to `vendor/ghostty/`, not `out/esp32s3/`).
- `main/CMakeLists.txt` wiring is fine (`add_prebuilt_library` + include path). Link failures are from the archive contents, not ESP-IDF CMake wiring.
- Archive is not link-complete yet. `xtensa-esp32s3-elf-nm --undefined-only vendor/ghostty/lib/libghostty-vt.a` shows many undefineds (compiler-rt/softfloat like `__adddf3` *and* Ghostty/Zig internals like `array_hash_map.*`, terminal symbols).

## Critical finding: toolchain mixing (invalidate current build)
- The script reports/uses Espressif Xtensa Zig (`zig-esp-toolchain/.../zig`, `0.17.0-xtensa`), but failed sub-compilation logs show:
  - `/opt/homebrew/Cellar/zig/0.17.1/bin/zig build-lib ...`
  - `--zig-lib-dir /opt/homebrew/Cellar/zig/0.17.1/lib/zig/`
  - then `LLVM failed to parse 'xtensa-unknown-unknown-unknown': Unable to find target for this triple`
- This means Homebrew Zig 0.17.1 (no Xtensa) was used for a sub-build. Any resulting `.a` from mixed runs is not trustworthy.
- Action: rebuild with a single Zig binary only; isolate caches (`ZIG_GLOBAL_CACHE_DIR` / local cache) so Espressif Zig and Homebrew Zig do not share state.

## Local patch status (treat as fork patch, not final fix)
- `vendor/ghostty/ghostty/src/build/GhosttyLibVt.zig` was changed to skip `bundle_compiler_rt`/`bundle_ubsan_rt` when `target.result.os.tag == .freestanding`.
- Reason: bundling triggered Zig compiler-rt subcompilation on Xtensa and failed in this setup.
- This is only a workaround. It leaves compiler-rt/softfloat symbols unresolved and does NOT explain/fix missing Ghostty/Zig internal symbols.
- Per `vendor/ghostty/AGENTS.md`, `vendor/ghostty/ghostty/` is upstream source; keep this only as an explicit fork patch.

## How to evaluate the next build
1. Rebuild cleanly with Espressif Zig only (no Homebrew zig on PATH used by subcommands; isolated cache).
2. Inspect archive:
   - `xtensa-esp32s3-elf-ar t vendor/ghostty/lib/libghostty-vt.a`
   - `xtensa-esp32s3-elf-nm --undefined-only vendor/ghostty/lib/libghostty-vt.a | head`
3. Classify undefineds:
   - Runtime/softfloat/compiler-rt (`__adddf3`, etc.): may be provided by ESP-IDF/Xtensa final link.
   - Ghostty/Zig internals (`array_hash_map.*`, `terminal.*`, etc.): means the Ghostty archive is still incomplete/wrong for this target.
4. Run a real `idf.py build` to see what the ESP-IDF linker actually resolves.

## Alternative integration path (worth trying if .a stays incomplete)
- Proven ESP-IDF + Zig pattern is to compile Zig as an object/module linked by ESP-IDF (`addObject` -> `.o`), not a freestanding prebuilt standalone `.a`.
- `zig-esp-idf-sample` uses `addObject` + ESP-IDF CMake linking; `Uzaaft/libghostty-esp32` also builds Ghostty VT as an object (`app.o`) for ESP-IDF.
- Consider switching Ghostty integration to that pattern if the freestanding static-lib packaging keeps dropping/mislinking Zig runtime symbols on Xtensa.

## Toolchain research notes
- `kassane/zig-espressif-bootstrap` `0.17.0-xtensa` is the right toolchain (Zig 0.17.0 + Espressif LLVM 22.1.4; Xtensa CPU models including `esp32s3`).
- Xtensa backend is still fragile: observed here that Debug/ReleaseFast/ReleaseSafe hit Xtensa LLVM ICE; only `ReleaseSmall` produced an archive. Espressif LLVM has active Xtensa issues (e.g. windowed ABI/miscompile/QR asm limitations), so backend instability is plausible.