#!/usr/bin/env bash
set -euo pipefail

cd "$PWD"
SCRIPT="${BASH_SOURCE[0]}"
if ! SCRIPT_PATH="$(readlink -f "$SCRIPT" 2>/dev/null || echo "$SCRIPT")"; then
  echo "ERROR: realpath failed on $SCRIPT" >&2
  exit 1
fi
ROOT="$(cd "$(dirname "${SCRIPT_PATH}")" && pwd)"

ZIG_UPSTREAM="${ROOT}/zig-upstream"
ZIG_PREBUILDS="${ZIG_UPSTREAM}/zig-prebuilds/x86_64-linux-0.18.0-dev.1851+6d8f45aa1"
XCODESTORE="${ZIG_UPSTREAM}/.build/xcodestore/zig-x86_64-linux-0.18.0-dev.1851+6d8f45aa1"
PREFIX="${ROOT}/zig-bootstrap-output-xtensa-freestanding"

OPTIMIZE="ReleaseSafe"
BUILD_ARGS=()

while [[ $# -gt 0 ]]; do
  case "$1" in
    --help|-h) echo "Usage: $SCRIPT [-- zig-build-args...]"; exit 0 ;;
    *) BUILD_ARGS+=("$1"); shift ;;
  esac
done

echo "==> Zig Xtensa Bootstrap for libghostty-vt ESP32-S3 builds"
echo "    ZIG_UPSTREAM:     ${ZIG_UPSTREAM}"
echo "    XCODESTORE:      ${XCODESTORE}"

# Check if xcodestore exists and is usable
if [[ -f "${XCODESTORE}/zig" ]]; then
  echo ""
  echo "===> Found existing xcodestore at ${XCODESTORE}"
  
  ZIG="${XCODESTORE}/zig"
  
  # Ensure it's executable
  if ! [[ -x "${ZIG}" ]]; then
    chmod +x "${ZIG}"
  fi
  
  # Verify Xtensa target exists in the bootstrap
  TARGETS=$("${ZIG}" targets 2>&1 || true)
  
  if echo "$TARGETS" | grep -q "llvm_has_xtensa:yes"; then
    echo "===> Xtensa support detected in pre-fetched xcodestore"
    
    mkdir -p "${PREFIX}/bin"
    
    # Verify the Zig binary works
    if "${ZIG}" version >/dev/null 2>&1; then
      echo ""
      echo "Environment setup:"
      echo "  export ZIG_ESP=${ZIG}"
      echo "  sh build-libghostty-vt-esp32s3.sh"
      
    else
      echo "ERROR: xcodestore/zig is not executable or invalid." >&2
      exit 1
    fi
    
  else
    echo "ERROR: Pre-fetched xcodestore missing Xtensa target. Must rebuild with:" >&2
    echo "  CONFIG_XTENSA=1" >&2
    rm -rf "${PREFIX}"
    exit 1
  fi
  
else
  # Download the pre-fetched x86_64-linux xcodestore
  if [[ ! -d "${ZIG_PREBUILDS}" ]]; then
    echo "ERROR: Prebuilds directory not found at ${ZIG_PREBUILDS}" >&2
    exit 1
  fi
  
  # Check if this is a git repository without the xcodestore structure
  IS_GIT_REPOSITORY=0
  if [[ -f "${ZIG_PREBUILDS}/.git" ]]; then
    IS_GIT_REPOSITORY=1
  fi
  
  NEEDS_CLONE=0
  if [[ $IS_GIT_REPOSITORY -eq 1 ]]; then
    # Check for xcodestore structure (bin/zig and lib/)
    if [[ -d "${ZIG_PREBUILDS}/bin" ]] && [[ -f "${ZIG_PREBUILDS}/zig" ]]; then
      echo "===> Git repo has xcodestore structure, setting XCODESTORE..."
      cp --parents "${ZIG_PREBUILDS}"/"* "$XCODESTORE/" || {
        echo "ERROR: Failed to copy pre-fetched files." >&2
        exit 1
      }
    else
      # Git repo without xcodestore — need to fetch the correct commit
      if [[ -f "${ZIG_PREBUILDS}/build.zig.zon" ]]; then
        echo "===> Git repo exists but lacks xcodestore, fetching specific commit..."
        
        ACTUAL_COMMIT="$(git -C "${ZIG_PREBUILDS}" log --oneline -1 2>/dev/null || echo "")"
        if [[ "$ACTUAL_COMMIT" != *"7c26d7709"* ]]; then
          NEEDS_CLONE=1
        fi
        
        if [[ $NEEDS_CLONE -eq 1 ]] || [[ -z "$ACTUAL_COMMIT" ]]; then
          git clone --quiet --depth 1 https://github.com/ziglang/zig-bootstrap.git "${ZIG_PREBUILDS}" || {
            echo "ERROR: Failed to fetch zig-bootstrap." >&2
            exit 1
          }
        fi
        
      else
        # No build.zig.zon either — needs initial clone
        git clone --quiet --depth 1 https://github.com/ziglang/zig-bootstrap.git "${ZIG_PREBUILDS}" || {
          echo "ERROR: Failed to fetch zig-bootstrap." >&2
          exit 1
        }
      fi
    fi
  else
    # Not a git repository — unknown format
    echo "ERROR: Unknown pre-fetch format at ${ZIG_PREBUILDS}." >&2
    rm -rf "${PREFIX}"
    exit 1
  fi
  
  # Verify the clone has the expected structure
  if [[ ! -f "${ZIG_PREBUILDS}/zig" ]]; then
    echo "ERROR: Git repository missing 'zig' binary in ${ZIG_PREBUILDS}." >&2
    rm -rf "${PREFIX}"
    exit 1
  fi
  
  # Make it executable
  chmod +x "${ZIG_PREBUILDS}/zig"
  
  # Verify Xtensa target exists in the bootstrap
  TARGETS=$("${ZIG_PREBUILDS}/zig" targets 2>&1 || true)
  
  if echo "$TARGETS" | grep -q "llvm_has_xtensa:yes"; then
    echo "===> Pre-fetch verified: Zig with Xtensa codegen at ${ZIG_PREBUILDS}"
    
    # Copy to our expected location
    cp --parents "${ZIG_PREBUILDS}"/"* "$XCODESTORE/" || {
      echo "ERROR: Failed to copy pre-fetched files." >&2
      exit 1
    }
    
    mkdir -p "${PREFIX}/bin"
    
    echo ""
    echo "Environment setup:"
    echo "  export ZIG_ESP=${ZIG_PREBUILDS}/zig"
    echo "  sh build-libghostty-vt-esp32s3.sh"
    
  else
    echo "ERROR: Git repository missing Xtensa target in targets output." >&2
    rm -rf "${PREFIX}"
    exit 1
  fi
  
fi
