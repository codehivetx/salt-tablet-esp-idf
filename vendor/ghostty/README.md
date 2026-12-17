# ghostty build

Helper scripts for building/packaging libghostty-vt targets that are not covered
by the default release artifacts.

## `build-libghostty-vt-esp32s3.sh`

Builds `libghostty-vt` as a **static library** for ESP32-S3
(`xtensa-freestanding-none`, `-Dcpu=esp32s3`).

ESP32-S3 is Xtensa, and stock Zig cannot codegen Xtensa. The script downloads
and caches a pinned [Espressif Zig fork](https://github.com/kassane/zig-espressif-bootstrap)
(Xtensa-enabled LLVM) on first run (SHA256-verified).

You do **not** need the ESP-IDF environment sourced to build the `.a`; ESP-IDF
is only needed later when linking the produced library into an ESP-IDF project.

### Requirements

- `bash`, `curl`, and `tar` (`unzip` on Windows)
- Network access on first run (Zig toolchain download + Zig package deps),
  unless you provide a local toolchain / cached deps (see below)

### Usage

```sh
scripts/build-libghostty-vt-esp32s3.sh
scripts/build-libghostty-vt-esp32s3.sh -Doptimize=ReleaseSmall
scripts/build-libghostty-vt-esp32s3.sh -Dvt-features=-all,+render-state
```

Extra arguments are passed through to `zig build`.

### Output

Default prefix: `out/esp32s3/`

- `out/esp32s3/lib/libghostty-vt.a`
- `out/esp32s3/include/ghostty/vt.h`
- `out/esp32s3/include/ghostty/vt/*.h`

Override the install prefix with `PREFIX=/path`.

### Caching / reproducibility

- **Xtensa Zig toolchain**: cached in `.zig-esp-toolchain/` (gitignored). Set
  `ZIG_ESP=/path/to/zig` to use an existing Xtensa-capable Zig and skip the
  download. `ZIG_ESP_VERSION` / `ZIG_ESP_BASE_URL` can override the pinned
  release.
- **Zig package deps** (from `build.zig.zon`): cache them with Zig's global
  cache, e.g.:

  ```sh
  ZIG_GLOBAL_CACHE_DIR="$PWD/.zig-global-cache" scripts/build-libghostty-vt-esp32s3.sh
  ```

  For the offline libghostty-vt deps flow, prefetch/extract the matching deps
  dir and pass `--system` through (see `PACKAGING-LIBGHOSTTY.md`):

  ```sh
  ZIG_GLOBAL_CACHE_DIR=/tmp/offline-cache ./nix/build-support/fetch-zig-cache.sh deps/libghostty-vt.txt
  scripts/build-libghostty-vt-esp32s3.sh --system /tmp/offline-cache/p
  ```

### Feature trimming

libghostty-vt features are controlled with `-Dvt-features=` (comma-separated,
`-Dcpu`-style; default is all enabled). Example:

```sh
scripts/build-libghostty-vt-esp32s3.sh -Dvt-features=-all,+render-state
```

Valid feature names (see `src/terminal/build_options.zig`): `snapshot`,
`formatter`, `selection`, `search`, `render_state`, `input_encode`, `color`,
`grid_introspection`, `glyph_protocol`, `kitty_graphics`. (`kitty_graphics` is
forced off on freestanding targets.)

### Using the result with ESP-IDF

The build only produces the static library + C headers. To use it in an ESP-IDF
(v5.5.x) project, add it as a prebuilt component (see ESP-IDF "Integrating
Third-Party Libraries" / `add_prebuilt_library`) and link it into your
component:

```cmake
idf_component_register()
add_prebuilt_library(ghostty_vt_lib "${CMAKE_CURRENT_SOURCE_DIR}/lib/libghostty-vt.a")
target_include_directories(ghostty_vt_lib INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(${COMPONENT_LIB} INTERFACE ghostty_vt_lib)
```

Provide a `GhosttyAllocator` backed by the ESP-IDF heap when calling the
libghostty-vt C API.
