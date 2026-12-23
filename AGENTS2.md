## Review: `vendor/ghostty/build-libghostty-vt-esp32s3.sh` (hacky draft, now committed)

The current script is a **regression**, not an update: 57 lines, **38 insertions / 324 deletions** vs. the previous committed version (`HEAD~` / `f74b4e9`, 343 lines, last good form in `3ad827a`). It is now committed as `a81ede6 ("hack in progress")`. This is the **second** replacement observed from the other agent within ~21 minutes (an earlier 104-line draft at mtime Dec 13 13:14 was reviewed previously; this 57-line draft replaced it and was then committed). Neither draft existed in git history before `a81ede6`. Restoring means going back to `HEAD~` (not `HEAD`).

### Immediate failure

- **`line 23`: `cd "$KASSANE_ZIG" || exit`** fails immediately: `vendor/ghostty/zig-upstream/zig-kassane` **does not exist** (only `zig-master` and `zig-prebuilds` are present), and the script never creates it.
- **`lines 10–21`** clone/check `ZIG_MASTER` (`zig-upstream/zig-master`), which is **never used** afterwards — dead code. `zig-master` is upstream Codeberg Zig, not the kassane fork.

### Still broken even if that path existed

- **`lines 26–30`**: assumes `origin/master` and runs destructive `git reset --hard`; a Zig source checkout has no `./zig` binary to run `./zig version`; `grep -q "esp32s3" lib/std/Target/xtensa.zig` is not a valid CPU-model check (that path is not where Xtensa CPU models live, and doesn't exist in Zig 0.16/0.17 layouts).
- **`line 48`**: runs `"$KASSANE_ZIG/zig" build -Demit-lib-vt -Dtarget=xtensa-freestanding-none -Dcpu=esp32s3 -Doptimize=ReleaseSafe` — still `-Doptimize=ReleaseSafe` (LLVM register-allocation ICE on 0.17.0-xtensa), no `-Dsimd=false`, no isolated `ZIG_GLOBAL_CACHE_DIR`/`ZIG_LOCAL_CACHE_DIR`, no `ZIG_ESP` override, and no executable check on the Zig path. It ignores the **known-good `vendor/ghostty/zig-esp-toolchain/bin/zig` (`0.16.0`)** already on disk.
- **`line 45`**: `rm -rf zig-cache .zig-cache` destroys Zig deps cache instead of isolating caches.
- **`line 54`**: copies `${SCRIPT_DIR}/lib/libghostty-vt.a` → `${SCRIPT_DIR}/build/lib/libghostty-vt.a`; `build/lib/` doesn't exist, the actual Zig build output (`ghostty/zig-out/lib/...`) is never consumed, and `main/CMakeLists.txt` links `lib/libghostty-vt.a` anyway.
- **Ghostty version conflict unchanged**: vendored `vendor/ghostty/ghostty` (`vt-1.1.0-1-gf30c2b851`) requires `minimum_zig_version = "0.17.0"`, so the proven 0.16.0-xtensa toolchain cannot build it as-is.
- **Integration shape unchanged**: still targets a standalone `.a`, whereas the proven working path is a C-export `.o` linked by ESP-IDF.

### Was this rewrite intentional?

No evidence of an intentional, considered replacement:

- The discarded `HEAD~` script (343 lines) implements both prebuilt and bootstrap toolchain modes with pinning, SHA256 verification, isolated caches, and provenance logging; both drafts throw all of that away.
- Neither draft appeared in git history before `a81ede6`, and both contradict the checkpoint notes committed in `AGENTS.md` (which explicitly document the 0.17.0-xtensa failures and the 0.16.0-xtensa + `.o` plan).
- Most plausibly the other agent is exploring a new idea (comment on `line 13`: "kassane's fork (latest HEAD, which has esp32s3)") or regenerating the script from a stale/older draft, but the result is untested and fails at line 23 — not a viable replacement for `HEAD~`.

### Recommended direction

1. Restore the pre-`hack in progress` script (prebuilt/bootstrap, 343 lines):
   `git restore --source=HEAD~ -- vendor/ghostty/build-libghostty-vt-esp32s3.sh`
   (or `git checkout HEAD~ -- vendor/ghostty/build-libghostty-vt-esp32s3.sh`)
2. Then implement the `AGENTS.md` Next Move on top of it: use the local `0.16.0-xtensa` Zig, a Ghostty checkout compatible with 0.16 (known-good commit `2c854a1aa42c96ec484f136fdd38d060bd6a7683`), emit a **C-export `.o`** (not `.a`), run the `nm` gate, and switch `main/CMakeLists.txt` to link the object.

Also note the untracked 0-byte `vendor/ghostty/a.o` is still present — likely another agent's probe; leave it until checked.
