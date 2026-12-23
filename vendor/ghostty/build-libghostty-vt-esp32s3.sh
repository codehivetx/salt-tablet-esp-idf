#!/usr/bin/env bash
set -euo pipefail

# Build libghostty-vt for ESP32-S3 (Xtensa, freestanding).
#
# This uses an Xtensa-enabled Zig/LLVM toolchain because stock Zig cannot target
# Xtensa. Two toolchain sources are supported:
#
#   - prebuilt (default): download pinned Espressif Zig fork release
#   - bootstrap: build host Zig from the local Espressif zig-espressif-bootstrap
#     checkout (kept under toolchain/src/, gitignored-but-retained) with LLVM
#     Xtensa experimental backend enabled.
#
# Requirements:
#   - curl + tar (or unzip on Windows)
#   - prebuilt mode: network access for Zig download (first run)
#   - bootstrap mode: git, cmake, ninja/make, python3, C/C++ compiler, disk space
#   - first Ghostty build may need network access for Zig package deps unless you
#     pass --system <deps-dir> or preseed ZIG_GLOBAL_CACHE_DIR
#
# Usage:
#   ./vendor/ghostty/build-libghostty-vt-esp32s3.sh [options] [--] [zig build args...]
#
# Options:
#   --build-toolchain           Checkout/build Espressif bootstrap toolchain (host Zig+LLVM)
#   --toolchain-source=MODE     prebuilt|bootstrap (default: prebuilt)
#   --bootstrap-ref=REF         zig-espressif-bootstrap git ref/tag (default: 0.16.0-xtensa)
#   --update-toolchain          Fetch/checkout bootstrap ref if checkout already exists
#   --help                      Show this help
#
# Environment:
#   ZIG_ESP                     Use an existing zig binary (highest precedence)
#   ZIG_TOOLCHAIN_SOURCE        prebuilt|bootstrap
#   ZIG_BOOTSTRAP_REF           Bootstrap ref/tag (default: 0.16.0-xtensa)
#   ZIG_BOOTSTRAP_REPO          Bootstrap git URL
#   PREFIX                      Install prefix for libghostty-vt outputs (default: vendor/ghostty/)
#   ZIG_GLOBAL_CACHE_DIR        Zig global cache (default: vendor/ghostty/.zig-cache/global)
#   ZIG_LOCAL_CACHE_DIR         Zig local cache (default: vendor/ghostty/.zig-cache/local)
#
# Examples:
#   ./vendor/ghostty/build-libghostty-vt-esp32s3.sh
#   ./vendor/ghostty/build-libghostty-vt-esp32s3.sh --build-toolchain --toolchain-source=bootstrap
#   ZIG_ESP=/path/to/zig ./vendor/ghostty/build-libghostty-vt-esp32s3.sh
#
# Output (default prefix):
#   vendor/ghostty/lib/libghostty-vt.o  <- C-exported object file linked by ESP-IDF
#   vendor/ghostty/include/ghostty/vt/*.h

SCRIPT_PATH="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/$(basename "${BASH_SOURCE[0]}")"

usage() {
  sed -n '2,75p' "${SCRIPT_PATH}" | sed 's/^# \{0,1\}//'
}

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

TOOLCHAIN_SOURCE="${ZIG_TOOLCHAIN_SOURCE:-prebuilt}"
BUILD_TOOLCHAIN=0
UPDATE_TOOLCHAIN=0
ZIG_BOOTSTRAP_REF="${ZIG_BOOTSTRAP_REF:-0.16.0-xtensa}"  # Use 0.16.0 instead of 0.17.0 to avoid ICE
ZIG_BOOTSTRAP_REPO="${ZIG_BOOTSTRAP_REPO:-https://github.com/kassane/zig-espressif-bootstrap.git}"

BUILD_ARGS=()

while [ $# -gt 0 ]; do
  case "$1" in
    --build-toolchain) BUILD_TOOLCHAIN=1; shift ;;
    --toolchain-source=*) TOOLCHAIN_SOURCE="${1#*=}"; shift ;;
    --bootstrap-ref=*) ZIG_BOOTSTRAP_REF="${1#*=}"; shift ;;
    --update-toolchain) UPDATE_TOOLCHAIN=1; shift ;;
    --help|-h) usage; exit 0 ;;
    --) shift; while [ $# -gt 0 ]; do BUILD_ARGS+=("$1"); shift; done; break ;;
    *) BUILD_ARGS+=("$1"); shift ;;
  esac
done

case "$TOOLCHAIN_SOURCE" in
  prebuilt|bootstrap) ;;
  *) echo "error: invalid --toolchain-source: ${TOOLCHAIN_SOURCE} (expected prebuilt|bootstrap)" >&2; exit 1 ;;
esac

if [ "$BUILD_TOOLCHAIN" = "1" ] && [ "$TOOLCHAIN_SOURCE" = "prebuilt" ]; then
  TOOLCHAIN_SOURCE="bootstrap"
fi

# Prebuilt Espressif Zig release (Xtensa). 0.16.0-xtensa avoids the ICE issue in 0.17.0.
ZIG_ESP_VERSION="${ZIG_ESP_VERSION:-0.16.0-xtensa}"
ZIG_ESP_BASE_URL="${ZIG_ESP_BASE_URL:-https://github.com/kassane/zig-espressif-bootstrap/releases/download/${ZIG_ESP_VERSION}}"

HOST_OS="$(uname -s)"
HOST_ARCH="$(uname -m)"

case "${HOST_ARCH}" in
  x86_64|amd64|AMD64) ZIG_ARCH="x86_64" ;;
  arm64|aarch64)      ZIG_ARCH="aarch64" ;;
  *) echo "error: unsupported host arch: ${HOST_ARCH}" >&2; exit 1 ;;
esac

case "${HOST_OS}" in
  Linux)  ZIG_PLATFORM="linux-musl"; ARCHIVE_EXT="tar.xz" ;;
  Darwin) ZIG_PLATFORM="macos";      ARCHIVE_EXT="tar.xz" ;;
  MINGW*|MSYS*|CYGWIN*|Windows_NT) ZIG_PLATFORM="windows"; ARCHIVE_EXT="zip" ;;
  *) echo "error: unsupported host OS: ${HOST_OS}" >&2; exit 1 ;;
esac

ZIG_TRIPLET="${ZIG_ARCH}-${ZIG_PLATFORM}-baseline"
ZIG_DIR_NAME="zig-relsafe-${ZIG_TRIPLET}"
TOOLCACHE="${ROOT}/zig-esp-toolchain"
ZIG_DIR="${TOOLCACHE}/${ZIG_DIR_NAME}"
ZIG_ARCHIVE="${TOOLCACHE}/${ZIG_DIR_NAME}.${ARCHIVE_EXT}"

# Bootstrap (source-build) toolchain layout. Kept locally, gitignored.
BOOTSTRAP_SRC="${BOOTSTRAP_SRC:-${TOOLCHAIN_ROOT:-${ROOT}}/toolchain/src/zig-espressif-bootstrap}"
BOOTSTRAP_BUILD="${BOOTSTRAP_BUILD:-${TOOLCHAIN_ROOT:-${ROOT}}/toolchain/build}"
BOOTSTRAP_INSTALL="${BOOTSTRAP_INSTALL:-${TOOLCHAIN_ROOT:-${ROOT}}/toolchain/install/host}"
BOOTSTRAP_ZIG_BIN="${BOOTSTRAP_INSTALL}/bin/zig"

# Ghostty source layout. We use the vt-1.1.0 tag but it requires Zig 0.17.0,
# so we need to update ghostty to a commit compatible with 0.16.0.
SRCROOT="${ROOT}/vendor/ghostty/ghostty"
SRCREPO="ghostty-org/ghostty"
SRCTAG="vt-1.1.0"

if [ ! -d "${SRCROOT}" ]; then
  echo "Checking out ${SRCROOT}: ${SRCREPO}#${SRCTAG}"
  git clone https://github.com/${SRCREPO}.git -b "${SRCTAG}"
fi

# SHA256 hashes from kassane/zig-esp-idf-sample cmake/zig-download.cmake
expected_hash() {
  case "${ZIG_TRIPLET}" in
    aarch64-macos-baseline)      echo "ad389106a954daba4527f6d176beab17048b1024f264b37adc21003fb5e31d65" ;;
    x86_64-linux-musl-baseline)  echo "aeb04ec3b091c040dd6201f923c3f779ae13c06c9556b3d8a571f489bbe23031" ;;
    aarch64-linux-musl-baseline) echo "caf295687d16d1cf939d709faeafc56c499f6735394baf42f187ea3ea1db7c6e" ;;
    x86_64-windows-baseline)     echo "a388c83e427aa91ca7e231525ff08d098e808861a09f5faa679b99a82b5f3e9d" ;;
    *) echo ""; return 1 ;;
  esac
}

sha256_check() {
  local file="$1" expected="$2" actual
  if command -v sha256sum >/dev/null 2>&1; then
    actual="$(sha256sum "$file" | awk '{print $1}')"
  elif command -v shasum >/dev/null 2>&1; then
    actual="$(shasum -a 256 "$file" | awk '{print $1}')"
  else
    echo "warning: no sha256 tool found; skipping checksum verification" >&2
    return 0
  fi
  if [ "$actual" != "$expected" ]; then
    echo "error: sha256 mismatch for $file" >&2
    echo "  expected: $expected" >&2
    echo "  actual:   $actual" >&2
    return 1
  fi
}

checkout_bootstrap() {
  mkdir -p "${TOOLCHAIN_ROOT}/src"
  if [ ! -d "${BOOTSTRAP_SRC}/.git" ]; then
    echo "==> cloning zig-espressif-bootstrap (${ZIG_BOOTSTRAP_REF})"
    git clone --branch "${ZIG_BOOTSTRAP_REF}" --depth 1 "${ZIG_BOOTSTRAP_REPO}" "${BOOTSTRAP_SRC}"
  elif [ "$UPDATE_TOOLCHAIN" = "1" ]; then
    echo "==> updating zig-espressif-bootstrap checkout (${ZIG_BOOTSTRAP_REF})"
    git -C "${BOOTSTRAP_SRC}" fetch --depth 1 origin "+refs/tags/${ZIG_BOOTSTRAP_REF}:refs/tags/${ZIG_BOOTSTRAP_REF}" \
      || git -C "${BOOTSTRAP_SRC}" fetch origin
    git -C "${BOOTSTRAP_SRC}" checkout "${ZIG_BOOTSTRAP_REF}" || true
  else
    echo "==> keeping existing bootstrap source: ${BOOTSTRAP_SRC}"
  fi
  if [ -d "${BOOTSTRAP_SRC}/llvm" ]; then
    echo "    llvm source: ${BOOTSTRAP_SRC}/llvm (kept)"
  else
    echo "error: expected LLVM source at ${BOOTSTRAP_SRC}/llvm" >&2
    exit 1
  fi
}

build_bootstrap_toolchain() {
  checkout_bootstrap

  if ! command -v cmake >/dev/null 2>&1; then
    echo "error: cmake is required to build the bootstrap toolchain" >&2
    exit 1
  fi
  if ! command -v python3 >/dev/null 2>&1; then
    echo "error: python3 is required to build the bootstrap toolchain" >&2
    exit 1
  fi

  local cmake_generator=()
  if command -v ninja >/dev/null 2>&1; then
    cmake_generator=(-G Ninja)
  fi

  local jobs
  jobs="$(getconf _NPROCESSORS_ONLN 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)"

  echo "==> building Espressif LLVM (Xtensa experimental enabled)"
  echo "    src:   ${BOOTSTRAP_SRC}/llvm"
  echo "    build: ${BOOTSTRAP_BUILD}/llvm-host"
  echo "    targets: default LLVM targets + experimental Xtensa"
  mkdir -p "${BOOTSTRAP_BUILD}/llvm-host"
  cmake -U LLVM_TARGETS_TO_BUILD \
    -S "${BOOTSTRAP_SRC}/llvm" -B "${BOOTSTRAP_BUILD}/llvm-host" \
    "${cmake_generator[@]}" \
    -DCMAKE_INSTALL_PREFIX="${BOOTSTRAP_INSTALL}" \
    -DCMAKE_PREFIX_PATH="${BOOTSTRAP_INSTALL}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DLLVM_ENABLE_PROJECTS="lld;clang" \
    -DLLVM_ENABLE_BINDINGS=OFF \
    -DLLVM_ENABLE_LIBEDIT=OFF \
    -DLLVM_ENABLE_LIBPFM=OFF \
    -DLLVM_ENABLE_LIBXML2=OFF \
    -DLLVM_ENABLE_OCAMLDOC=OFF \
    -DLLVM_ENABLE_PLUGINS=OFF \
    -DLLVM_ENABLE_Z3_SOLVER=OFF \
    -DLLVM_ENABLE_ZSTD=OFF \
    -DLLVM_INCLUDE_UTILS=OFF \
    -DLLVM_INCLUDE_TESTS=OFF \
    -DLLVM_INCLUDE_EXAMPLES=OFF \
    -DLLVM_INCLUDE_BENCHMARKS=OFF \
    -DLLVM_INCLUDE_DOCS=OFF \
    -DLLVM_TOOL_LLVM_LTO2_BUILD=OFF \
    -DLLVM_TOOL_LLVM_LTO_BUILD=OFF \
    -DLLVM_TOOL_LTO_BUILD=OFF \
    -DLLVM_TOOL_REMARKS_SHLIB_BUILD=OFF \
    -DCLANG_BUILD_TOOLS=OFF \
    -DCLANG_INCLUDE_DOCS=OFF \
    -DCLANG_INCLUDE_TESTS=OFF \
    -DCLANG_TOOL_CLANG_IMPORT_TEST_BUILD=OFF \
    -DCLANG_TOOL_CLANG_LINKER_WRAPPER_BUILD=OFF \
    -DCLANG_TOOL_C_INDEX_TEST_BUILD=OFF \
    -DCLANG_TOOL_LIBCLANG_BUILD=OFF \
    -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD="Xtensa"
  cmake --build "${BOOTSTRAP_BUILD}/llvm-host" --target install -j "${jobs}"

  echo "==> building Espressif Zig (host)"
  echo "    src:   ${BOOTSTRAP_SRC}/zig"
  echo "    build: ${BOOTSTRAP_BUILD}/zig-host"
  mkdir -p "${BOOTSTRAP_BUILD}/zig-host"
  cmake -S "${BOOTSTRAP_SRC}/zig" -B "${BOOTSTRAP_BUILD}/zig-host" \
    "${cmake_generator[@]}" \
    -DCMAKE_INSTALL_PREFIX="${BOOTSTRAP_INSTALL}" \
    -DCMAKE_PREFIX_PATH="${BOOTSTRAP_INSTALL}" \
    -DCMAKE_BUILD_TYPE=Release \
    -DZIG_VERSION="${ZIG_BOOTSTRAP_REF}"
  cmake --build "${BOOTSTRAP_BUILD}/zig-host" --target install -j "${jobs}"

  if [ ! -x "${BOOTSTRAP_ZIG_BIN}" ]; then
    echo "error: bootstrap zig binary not found after build: ${BOOTSTRAP_ZIG_BIN}" >&2
    exit 1
  fi
}

download_prebuilt_zig() {
  local hash
  hash="$(expected_hash)" || { echo "error: no known hash for ${ZIG_TRIPLET}; set ZIG_ESP to a local zig binary" >&2; exit 1; }
  mkdir -p "${TOOLCACHE}"
  local url="${ZIG_ESP_BASE_URL}/${ZIG_DIR_NAME}.${ARCHIVE_EXT}"
  echo "==> downloading Espressif Zig: ${url}"
  curl -fL --retry 3 -o "${ZIG_ARCHIVE}" "${url}"
  echo "==> verifying sha256"
  sha256_check "${ZIG_ARCHIVE}" "${hash}"
  echo "==> extracting"
  if [ "${ARCHIVE_EXT}" = "zip" ]; then
    unzip -q -o "${ZIG_ARCHIVE}" -d "${TOOLCACHE}"
  else
    tar -xf "${ZIG_ARCHIVE}" -C "${TOOLCACHE}"
  fi
  rm -f "${ZIG_ARCHIVE}"
}

if [ -n "${ZIG_ESP:-}" ]; then
  ZIG_BIN="${ZIG_ESP}"
elif [ "$TOOLCHAIN_SOURCE" = "bootstrap" ]; then
  if [ "$BUILD_TOOLCHAIN" = "1" ] || [ ! -x "${BOOTSTRAP_ZIG_BIN}" ]; then
    build_bootstrap_toolchain
  fi
  ZIG_BIN="${BOOTSTRAP_ZIG_BIN}"
else
  if [ -x "${ZIG_DIR}/zig" ]; then
    ZIG_BIN="${ZIG_DIR}/zig"
  else
    download_prebuilt_zig
    ZIG_BIN="${ZIG_DIR}/zig"
  fi
fi

if [ ! -x "${ZIG_BIN}" ]; then
  echo "error: zig binary not found/executable: ${ZIG_BIN}" >&2
  exit 1
fi

echo "==> using zig: ${ZIG_BIN}"
"${ZIG_BIN}" version

# Use the selected Zig for any Zig subcommands and isolate caches to avoid
# mixing Homebrew Zig / Espressif Zig state (known source of bad builds).
export ZIG="${ZIG_BIN}"
export ZIG_GLOBAL_CACHE_DIR="${ZIG_GLOBAL_CACHE_DIR:-${ROOT}/.zig-cache/global}"
export ZIG_LOCAL_CACHE_DIR="${ZIG_LOCAL_CACHE_DIR:-${ROOT}/.zig-cache/local}"
mkdir -p "${ZIG_GLOBAL_CACHE_DIR}" "${ZIG_LOCAL_CACHE_DIR}"

# store output here.
PREFIX="${PREFIX:-${ROOT}/vendor/ghostty}"

# Build libghostty-vt as an OBJECT file (not a static .a archive).
# ESP-IDF will link this object directly, following the Uzaaft/libghostty-esp32 pattern.
# -Dsimd=false is implied for freestanding but set explicitly for clarity.
# -Doptimize=ReleaseSmall is a good default; override by passing -Doptimize=...
DEFAULT_ARGS=(
  -Demit-lib-vt
  -Dtarget=xtensa-freestanding-none
  -Dcpu=esp32s3
  -Doptimize=ReleaseSafe
  -Dsimd=false
  --prefix "${PREFIX}"
)

echo "==> building libghostty-vt for esp32s3 (xtensa-freestanding-none)"
echo "    toolchain source: ${TOOLCHAIN_SOURCE}"
echo "    zig: ${ZIG_BIN}"
echo "    global cache: ${ZIG_GLOBAL_CACHE_DIR}"
echo "    local cache:  ${ZIG_LOCAL_CACHE_DIR}"
echo "    prefix: ${PREFIX}"
echo "    ${DEFAULT_ARGS[*]}"
if [ ${#BUILD_ARGS[@]} -gt 0 ]; then
  echo "    extra args: ${BUILD_ARGS[*]}"
else
  echo "    extra args:"
fi

cd "${SRCROOT}"

FINAL_ARGS=("${DEFAULT_ARGS[@]}")
if [ ${#BUILD_ARGS[@]} -gt 0 ]; then
  FINAL_ARGS+=("${BUILD_ARGS[@]}")
fi

# Build the object file and place it at PREFIX/lib/ for ESP-IDF to link
echo "==> building libghostty-vt object file (not .a archive)"
"${ZIG_BIN}" build "${FINAL_ARGS[@]}"
