#!/usr/bin/env bash
set -euo pipefail

# Build libghostty-vt as a C-export object for ESP32-S3 (Xtensa, freestanding).
#
# Uses the pinned Espressif Zig 0.16.0-xtensa fork and Ghostty
# 2c854a1aa42c96ec484f136fdd38d060bd6a7683 via the vt-object wrapper.
# ESP-IDF links vendor/ghostty/lib/libghostty-vt.o directly (not a .a).
#
# Usage:
#   ./vendor/ghostty/build-libghostty-vt-esp32s3.sh [zig build args...]
#
# Environment:
#   ZIG_ESP               Use an existing zig binary (highest precedence)
#   ZIG_ESP_VERSION       Prebuilt release tag (default: 0.16.0-xtensa)
#   ZIG_OPTIMIZE          Zig optimize mode (default: ReleaseSafe)
#   PREFIX                Install prefix (default: vendor/ghostty)
#   ZIG_GLOBAL_CACHE_DIR  Zig global cache (default: vendor/ghostty/.zig-cache/global)
#   ZIG_LOCAL_CACHE_DIR   Zig local cache  (default: vendor/ghostty/.zig-cache/local)
#
# Output:
#   vendor/ghostty/lib/libghostty-vt.o

VENDOR_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "${VENDOR_ROOT}"

usage() {
  sed -n '2,28p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

BUILD_ARGS=()
while [ $# -gt 0 ]; do
  case "$1" in
    --help|-h) usage; exit 0 ;;
    --) shift; while [ $# -gt 0 ]; do BUILD_ARGS+=("$1"); shift; done; break ;;
    *) BUILD_ARGS+=("$1"); shift ;;
  esac
done

GHOSTTY_PIN="2c854a1aa42c96ec484f136fdd38d060bd6a7683"
if [ -d "${VENDOR_ROOT}/ghostty/.git" ]; then
  ACTUAL_PIN="$(git -C "${VENDOR_ROOT}/ghostty" rev-parse HEAD)"
  if [ "${ACTUAL_PIN}" != "${GHOSTTY_PIN}" ]; then
    echo "error: vendor/ghostty/ghostty is at ${ACTUAL_PIN}, expected ${GHOSTTY_PIN}" >&2
    exit 1
  fi
else
  echo "error: upstream Ghostty checkout missing at ${VENDOR_ROOT}/ghostty" >&2
  exit 1
fi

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
TOOLCACHE="${VENDOR_ROOT}/zig-esp-toolchain"
ZIG_DIR="${TOOLCACHE}/${ZIG_DIR_NAME}"
ZIG_ARCHIVE="${TOOLCACHE}/${ZIG_DIR_NAME}.${ARCHIVE_EXT}"

# SHA256 hashes for the 0.16.0-xtensa prebuilt releases
# (kassane/zig-espressif-bootstrap).
expected_hash() {
  case "${ZIG_TRIPLET}" in
    aarch64-macos-baseline)      echo "7f5058c23ae822b9585ca054023676b7e07e48e4d1e265a6bd3104a55b0295ef" ;;
    x86_64-linux-musl-baseline)  echo "9e3dcef9d6f6d552df641a12addc9e443a69b7cbdad85492ec677acd55b7de9b" ;;
    aarch64-linux-musl-baseline) echo "5304f43cd30dfcbdc555fde3e2b6501b4838322ba47dd71da34111e08b02eef4" ;;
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
elif [ -x "${TOOLCACHE}/bin/zig" ]; then
  ZIG_BIN="${TOOLCACHE}/bin/zig"
elif [ -x "${ZIG_DIR}/zig" ]; then
  ZIG_BIN="${ZIG_DIR}/zig"
else
  download_prebuilt_zig
  ZIG_BIN="${ZIG_DIR}/zig"
fi

if [ ! -x "${ZIG_BIN}" ]; then
  echo "error: zig binary not found/executable: ${ZIG_BIN}" >&2
  exit 1
fi

echo "==> using zig: ${ZIG_BIN}"
"${ZIG_BIN}" version

# Isolate caches from host Zig / other targets (known source of bad builds).
export ZIG="${ZIG_BIN}"
export ZIG_GLOBAL_CACHE_DIR="${ZIG_GLOBAL_CACHE_DIR:-${VENDOR_ROOT}/.zig-cache/global}"
export ZIG_LOCAL_CACHE_DIR="${ZIG_LOCAL_CACHE_DIR:-${VENDOR_ROOT}/.zig-cache/local}"
mkdir -p "${ZIG_GLOBAL_CACHE_DIR}" "${ZIG_LOCAL_CACHE_DIR}"

PREFIX="${PREFIX:-${VENDOR_ROOT}}"

DEFAULT_ARGS=(
  -Dtarget=xtensa-freestanding-none
  -Dcpu=esp32s3
  -Doptimize=${ZIG_OPTIMIZE:-ReleaseSafe}
  --prefix "${PREFIX}"
  --cache-dir "${ZIG_LOCAL_CACHE_DIR}"
)

echo "==> building libghostty-vt object for esp32s3 (xtensa-freestanding-none)"
echo "    ghostty:      ${GHOSTTY_PIN}"
echo "    global cache: ${ZIG_GLOBAL_CACHE_DIR}"
echo "    local cache:  ${ZIG_LOCAL_CACHE_DIR}"
echo "    prefix:       ${PREFIX}"
echo "    args:         ${DEFAULT_ARGS[*]} ${BUILD_ARGS[*]:-}"

if [ ${#BUILD_ARGS[@]} -gt 0 ]; then
  "${ZIG_BIN}" build --build-file "${VENDOR_ROOT}/vt-object/build.zig" \
    "${DEFAULT_ARGS[@]}" "${BUILD_ARGS[@]}"
else
  "${ZIG_BIN}" build --build-file "${VENDOR_ROOT}/vt-object/build.zig" \
    "${DEFAULT_ARGS[@]}"
fi
