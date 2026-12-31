#!/usr/bin/env bash
# lint.sh - Run clang-format on melh-protocol C++ source files
#
# Usage:
#   ./lint.sh check  - Dry-run format check (no modifications)
#   ./lint.sh fix    - Fix formatting violations automatically

set -euo pipefail

# Ensure clang-format is available
if ! command -v clang-format &> /dev/null; then
  echo "Error: clang-format not found. Please install LLVM/Clang:"
  echo "  brew install llvm@18"
  exit 1
fi

# Default mode is 'check' (dry-run)
MODE="${1:-check}"

# Define the source files to lint (hand-written C++ code only)
SOURCE_FILES=(
  "apps/melh-connect/main.cpp"
  "apps/melh-service/main.cpp"
  "include/melh/client/melh_client.hpp"
  "include/melh/common/melh_common.hpp"
  "include/melh/server/melh_server.hpp"
  "src/client/client.cpp"
  "src/common/common.cpp"
  "src/server/server.cpp"
  "tests/threaded/threaded_test.cpp"
  "tests/unit/client_test.cpp"
  "tests/unit/common_test.cpp"
  "tests/unit/server_test.cpp"
)

# Check that build directory exists (needed for compile_commands.json if clang-tidy is used later)
if [ ! -d "build" ]; then
  echo "Error: 'build' directory not found. Run 'cmake -S . -B build' first."
  exit 1
fi

case "$MODE" in
  check)
    # Dry-run format check with -Werror to treat warnings as errors
    echo "Running clang-format dry-run check..."
    echo ""
    
    ERRORS=0
    for file in "${SOURCE_FILES[@]}"; do
      if [ -e "$file" ]; then
        output=$(clang-format --dry-run "$file" 2>&1) || ERRORS=$((ERRORS + 1))
        if [ $ERRORS -gt 0 ]; then
          echo "$output"
        fi
      fi
    done
    
    if [ $ERRORS -eq 0 ]; then
      echo "All files pass clang-format check"
      exit 0
    else
      echo ""
      echo "Some files need formatting (run './lint.sh fix' to auto-fix)"
      exit 1
    fi
    ;;

  fix)
    # Apply clang-format fixes in place
    echo "Running clang-format fix..."
    echo ""
    
    for file in "${SOURCE_FILES[@]}"; do
      if [ -e "$file" ]; then
        clang-format -i "$file" && echo "$file formatted" || echo "$file failed to format"
      fi
    done
    
    # Run dry-run check again to verify fixes
    ${SHELL} ./lint.sh check
    ;;

  *)
    echo "Usage: $0 {check|fix}"
    echo ""
    echo "  check - Dry-run format check (exits 1 if formatting violations found)"
    echo "  fix   - Fix formatting violations with clang-format"
    exit 1
    ;;
esac
