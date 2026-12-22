#!/bin/bash
# build-libghostty-vt-esp32s3.sh
# Build libghostty-vt for ESP32-S3 (Xtensa freestanding) using Zig

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

ZIG_UPSTREAM="${SCRIPT_DIR}/zig-upstream"
ZIG_MASTER="${ZIG_UPSTREAM}/zig-master"

# Get the prebuilt Zig toolchain from kassane's fork (latest HEAD, which has esp32s3)
KASSANE_ZIG="${SCRIPT_DIR}/zig-upstream/zig-kassane"

echo "=== Downloading/Cloning Zig from kassane/zig-espressif-bootstrap ==="

if [[ ! -d "$ZIG_MASTER" ]]; then
    echo "Cloning upstream Zig repository..."
    git clone https://github.com/kassane/zig-espressif-bootstrap.git "$ZIG_MASTER"
fi

cd "$KASSANE_ZIG" || exit

# Update to latest HEAD (which has esp32s3 CPU model support)
git fetch origin master 2>/dev/null || true
git reset --hard origin/master 2>/dev/null || git pull origin master

echo "=== Verifying Zig build for Xtensa ==="
ZIG_VERSION=$(./zig version | head -1)
echo "Zig version: $ZIG_VERSION"

# Check esp32s3 support
if grep -q "esp32s3" lib/std/Target/xtensa.zig; then
    echo "✓ Zig has esp32s3 CPU model support"
else
    echo "✗ ERROR: esp32s3 not found in Xtensa target definition"
    exit 1
fi

echo "=== Building libghostty-vt for ESP32-S3 ==="

# Clean previous build artifacts
cd "${SCRIPT_DIR}/ghostty" || exit
rm -rf zig-cache .zig-cache

echo "Building Ghostty lib-vt for xtensa-freestanding-none with esp32s3 CPU..."
if ! "$KASSANE_ZIG/zig" build -Demit-lib-vt -Dtarget=xtensa-freestanding-none -Dcpu=esp32s3 -Doptimize=ReleaseSafe; then
    echo "Build failed!"
    exit 1
fi

# Copy the built archive to the output location
cp "${SCRIPT_DIR}/lib/libghostty-vt.a" "${SCRIPT_DIR}/build/lib/libghostty-vt.a"

echo "=== Build complete ==="
echo "Output: ${SCRIPT_DIR}/build/lib/libghostty-vt.a"
