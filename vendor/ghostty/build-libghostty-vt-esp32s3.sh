#!/usr/bin/env bash
set -euo pipefail

# Build libghostty-vt as a static library for ESP32-S3 (Xtensa, freestanding).
#
# This uses the Espressif Zig fork (Xtensa-enabled LLVM) because stock Zig
# cannot target Xtensa. The fork is downloaded and cached locally.
#
# Requirements:
#   - curl + tar (or unzip on Windows)
#   - network access for the Zig download (first run) and for Zig package deps
#     (first run), unless you pass --system <deps-dir> / ZIG_GLOBAL_CACHE_DIR
#
# Usage:
#   scripts/build-libghostty-vt-esp32s3.sh [zig build args...]
#
# Examples:
#   scripts/build-libghostty-vt-esp32s3.sh
#   scripts/build-libghostty-vt-esp32s3.sh -Doptimize=ReleaseSmall
#   scripts/build-libghostty-vt-esp32s3.sh -Dvt-features=-all,+render-state
#   ZIG_ESP=/path/to/zig scripts/build-libghostty-vt-esp32s3.sh
#
# Output (default prefix):
#   out/esp32s3/lib/libghostty-vt.a
#   out/esp32s3/include/ghostty/vt/*.h

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

# Pinned Espressif Zig (Xtensa) release. Must be compatible with Ghostty's
# minimum_zig_version (see build.zig.zon; currently 0.17.0).
ZIG_ESP_VERSION="${ZIG_ESP_VERSION:-0.17.0-xtensa}"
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
SRCROOT="${ROOT}/ghostty"
SRCREPO="ghostty-org/ghostty"
SRCTAG="vt-1.1.0"

if [ ! -d ${SRCROOT} ]; then
  echo "Checking out ${SRCROOT}: ${SRCREPO}#${SRCTAG}"
  git clone https://github.com/${SRCREPO}.git -b ${SRCTAG}
fi

# SHA256 hashes from kassane/zig-esp-idf-sample cmake/zig-download.cmake
# (0.17.0-xtensa release). Update when bumping ZIG_ESP_VERSION.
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

if [ -n "${ZIG_ESP:-}" ]; then
  ZIG_BIN="${ZIG_ESP}"
elif [ -x "${ZIG_DIR}/zig" ]; then
  ZIG_BIN="${ZIG_DIR}/zig"
else
  HASH="$(expected_hash)" || { echo "error: no known hash for ${ZIG_TRIPLET}; set ZIG_ESP to a local zig binary" >&2; exit 1; }
  mkdir -p "${TOOLCACHE}"
  URL="${ZIG_ESP_BASE_URL}/${ZIG_DIR_NAME}.${ARCHIVE_EXT}"
  echo "==> downloading Espressif Zig: ${URL}"
  curl -fL --retry 3 -o "${ZIG_ARCHIVE}" "${URL}"
  echo "==> verifying sha256"
  sha256_check "${ZIG_ARCHIVE}" "${HASH}"
  echo "==> extracting"
  if [ "${ARCHIVE_EXT}" = "zip" ]; then
    unzip -q -o "${ZIG_ARCHIVE}" -d "${TOOLCACHE}"
  else
    tar -xf "${ZIG_ARCHIVE}" -C "${TOOLCACHE}"
  fi
  rm -f "${ZIG_ARCHIVE}"
  ZIG_BIN="${ZIG_DIR}/zig"
fi

if [ ! -x "${ZIG_BIN}" ]; then
  echo "error: zig binary not found/executable: ${ZIG_BIN}" >&2
  exit 1
fi

echo "==> using zig: ${ZIG_BIN}"
"${ZIG_BIN}" version

# Export ZIG environment variable so that subcommands (zig build-lib, etc.)
# also use the same Espressif Zig fork instead of picking up a default from PATH.
export ZIG="${ZIG_BIN}"

# store output here.
PREFIX="${PREFIX:-${ROOT}/}"

# Default build args (can be overridden/appended by passing args).
# -Dsimd=false is implied for freestanding but set explicitly for clarity.
# -Doptimize=ReleaseSmall is a good MCU default; override by passing -Doptimize=...
DEFAULT_ARGS=(
  -Demit-lib-vt
  -Dtarget=xtensa-freestanding-none
  -Doptimize=ReleaseSmall
  -Dsimd=false
  --prefix "${PREFIX}"
)

echo "==> building libghostty-vt for esp32s3 (xtensa-freestanding-none)"
echo "    prefix: ${PREFIX}"
echo "    ${DEFAULT_ARGS[*]}"
echo "    extra args: $*"
echo "    dir: ${SRCROOT}"

cd "${SRCROOT}"

exec "${ZIG_BIN}" build "${DEFAULT_ARGS[@]}" "$@"
