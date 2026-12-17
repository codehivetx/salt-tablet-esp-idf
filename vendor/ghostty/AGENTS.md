# Scripts

- This directory contains small helper scripts for building/packaging
  libghostty-vt for specific targets (e.g. ESP32-S3).
- Keep scripts portable (`bash`, POSIX-ish tools) and avoid machine-specific
  hardcoded paths; prefer env vars for overrides (document them in
  `scripts/README.md`).
- The ESP32-S3 build uses an Espressif Xtensa-enabled Zig fork because stock
  Zig cannot target Xtensa. The pinned version must remain compatible with
  Ghostty's `minimum_zig_version` in `build.zig.zon`.
- Do not add submodules for Zig package dependencies; Ghostty consumes them via
  `build.zig.zon` and the Zig cache / `--system` deps-dir flow.
- When changing a script's flags, env vars, or outputs, update
  `scripts/README.md`.
