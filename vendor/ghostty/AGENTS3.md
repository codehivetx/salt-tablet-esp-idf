# AGENTS3.md (delta since AGENTS2.md)

## Evaluated references

### 1) Zig compiler-rt bundling comment
- Ref: https://github.com/ziglang/zig/issues/2551#issuecomment-495797656
- Relevance: **yes, same problem class** (Zig-produced static lib consumed by a non-Zig linker may need compiler-rt symbols).
- Modern equivalent of the old `--bundle-compiler-rt` flag is the build API: `lib.bundle_compiler_rt = true` (and `bundle_ubsan_rt` where appropriate). Ghostty already does this in `vendor/ghostty/ghostty/src/build/GhosttyLibVt.zig` for static builds.
- Not a new fix for this repo: the bundling attempt already failed earlier due to **toolchain mixing** (Espressif Xtensa Zig main build, but compiler-rt subcompile invoked Homebrew Zig 0.17.1 + Homebrew `--zig-lib-dir`, which cannot target Xtensa). That is a provenance/cache issue, not “missing bundling flag”.
- ESP-IDF nuance: disabling bundling may still link if ESP-IDF/libgcc provides soft-float/compiler-rt symbols (`__adddf3`, etc.), but that only covers runtime intrinsics. It does **not** explain/fix undefined Ghostty/Zig internal symbols (`array_hash_map.*`, terminal/stream/unicode symbols, etc.).

### 2) Reddit thread: “How can I bundle the compiler_rt when building a static library?”
- Ref: https://www.reddit.com/r/Zig/comments/1c3lz9d/how_can_i_bundle_the_compiler_rt_when_building_a/
- Status: could not fetch directly (Reddit blocked request from this environment with a network-policy/403 page).
- Evaluation (from the known question + current Zig behavior): directionally the same advice as (1) — bundle compiler-rt for standalone static libs. No new actionable change beyond: after fixing toolchain provenance, retry with compiler-rt bundling enabled and verify with a real `idf.py build`.

### 3) Rockheung/zig-xtensa-esp32s3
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

## Net result / next steps (unchanged)
1. Rebuild with **one** Espressif Xtensa Zig only; isolate caches (`ZIG_GLOBAL_CACHE_DIR` / local cache); ensure no Homebrew Zig binary/lib dir appears in build/sub-build commands.
2. Rebuild `vendor/ghostty/lib/libghostty-vt.a` and classify undefineds (`xtensa-esp32s3-elf-nm --undefined-only`): compiler-rt/softfloat vs Ghostty/Zig internals.
3. Run real `idf.py build` to see what ESP-IDF/libgcc resolves.
4. If Ghostty/Zig internals remain undefined, switch integration to the ESP-IDF-linked object pattern (`addObject -> .o`, like `zig-esp-idf-sample` / `libghostty-esp32`) instead of a freestanding standalone `.a`, while keeping the Espressif Xtensa toolchain (`esp32s3`).