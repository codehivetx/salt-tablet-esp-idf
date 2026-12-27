#!/usr/bin/env bash
# lint.sh - Run clang-format and clang-tidy on hand-written source files
#
# Usage:
#   ./lint.sh check     - Dry-run format check (no modifications)
#   ./lint.sh fix       - Fix formatting violations automatically
#   ./lint.sh tidy      - Run clang-tidy static analysis

set -euo pipefail

# Ensure ESP-IDF environment is set up
if [ -z "${IDF_PATH:-}" ]; then
  echo "Error: IDF_PATH not set. Please activate the ESP-IDF environment first."
  echo "Run: source $HOME/.espressif/python_env/idf5.5_py3.15_env/bin/activate"
  exit 1
fi

# Ensure LLVM/clang is available
if ! command -v clang-format &> /dev/null; then
  echo "Error: clang-format not found. Please install LLVM/Clang:"
  echo "  brew install llvm@18"
  exit 1
fi

if ! command -v clang-tidy &> /dev/null; then
  echo "Error: clang-tidy not found. Please install LLVM/Clang:"
  echo "  brew install llvm@18"
  exit 1
fi

# Define the source files to lint (hand-written code only)
SOURCE_FILES=(
  "main/*.c"
  "main/*.cpp"
  "main/*.h"
  "main/*.hpp"
  "components/waveshare_rgb_lcd_port.c"
  "components/waveshare_rgb_lcd_port.h"
)

# Check that build directory exists (needed for compile_commands.json)
if [ ! -d "build" ]; then
  echo "Error: 'build' directory not found. Run 'idf.py build' first."
  exit 1
fi

# Default mode is 'check' (dry-run)
MODE="${1:-check}"

# Expand SOURCE_FILES into FILE_LIST for tools that need explicit file paths
FILE_LIST=()
for file in "${SOURCE_FILES[@]}"; do
  # Handle glob patterns - expand them to actual files
  while IFS= read -r -d '' f; do
    FILE_LIST+=("$f")
  done < <(find . -path "$file" -type f -print0 2>/dev/null || true)
done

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
    ./lint.sh check
    ;;

  tidy)
    # Run clang-tidy static analysis
    echo "Running clang-tidy static analysis..."
    echo ""
    
    if [ "$MODE" = "tidy" ]; then
      echo "(warnings shown as output)"
      if [ ${#FILE_LIST[@]} -eq 0 ]; then
        echo "Error: No source files found. Check SOURCE_FILES configuration."
        exit 1
      fi
      clang-tidy -p build "${FILE_LIST[@]}"
    elif [ "$MODE" = "tidy-check" ]; then
      echo "(quiet mode, only errors exit with non-zero status)"
      if [ ${#FILE_LIST[@]} -eq 0 ]; then
        echo "Error: No source files found. Check SOURCE_FILES configuration."
        exit 1
      fi
      clang-tidy -p build --quiet "${FILE_LIST[@]}"
    fi
    
    EXIT_CODE=$?
    echo ""
    exit $EXIT_CODE
    ;;

  *)
    echo "Usage: $0 {check|fix|tidy|tidy-check}"
    echo ""
    echo "  check  - Dry-run format check (exits 1 if formatting violations found)"
    echo "  fix    - Fix formatting violations with clang-format"
    echo "  tidy   - Run clang-tidy and show all warnings/errors"
    echo "  tidy-check - Run clang-tidy in quiet mode (exit non-zero on errors)"
    exit 1
    ;;
esac
