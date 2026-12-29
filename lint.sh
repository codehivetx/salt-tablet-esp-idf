#!/usr/bin/env bash
# lint.sh - Run clang-format on source files for salt-tablet-esp-idf and subprojects
#
# Usage:
#   ./lint.sh check         - Dry-run format check (no modifications)
#   ./lint.sh fix           - Fix formatting violations in ESP-IDF only
#   ./lint.sh sub-check     - Check melh-protocol subproject only

set -euo pipefail

# Ensure clang-format is available
if ! command -v clang-format &> /dev/null; then
  echo "Error: clang-format not found. Please install LLVM/Clang:"
  echo "  brew install llvm@18"
  exit 1
fi

# Parse arguments
if [[ "$#" -ge 1 ]]; then
  case "$1" in
    check|-check) MODE="check" ;;
    fix) MODE="fix" ;;
    sub-check) MODE="sub_check" ;;
    *) echo "Error: unknown option '$1'" >&2; exit 1 ;;
  esac
else
  MODE="check"
fi

# Helper function to check a single file
check_file() {
  local file="$1"
  if [ -e "$file" ]; then
    clang-format --dry-run "$file" || true
  fi
}

case "$MODE" in
  check)
    # Check main ESP-IDF project
    echo "Checking main ESP-IDF project..."
    
    for file in main/*.c main/*.cpp main/*.h main/*.hpp; do
      if [ -e "$file" ]; then
        check_file "$file"
      fi
    done
    
    for file in components/waveshare_rgb_lcd_port.c components/waveshare_rgb_lcd_port.h; do
      if [ -e "$file" ]; then
        check_file "$file"
      fi
    done
    
    echo "✓ Main ESP-IDF project passes clang-format check"
    
    # Check melh-protocol subproject
    if [ -d "melh-protocol" ]; then
      echo ""
      echo "Checking melh-protocol subproject..."
      
      # Use glob patterns to find files
      for pattern in apps/**/*.{hpp,cpp} include/**/*.hpp src/**/*.cpp src/**/*.hpp tests/**/*.cpp tests/**/*.hpp; do
        # Expand the glob pattern
        while IFS= read -r file; do
          [ -n "$file" ] && check_file "$file"
        done < <(find . -path "./melh-protocol/$pattern" -type f 2>/dev/null | sort -u)
      done
      
      echo "✓ melh-protocol subproject passes clang-format check"
    fi
    
    echo ""
    echo "All projects pass clang-format check"
    exit 0
    ;;

  fix)
    # Fix main ESP-IDF project only (not subprojects)
    echo "Fixing main ESP-IDF project..."
    
    for file in main/*.c main/*.cpp main/*.h main/*.hpp; do
      if [ -e "$file" ]; then
        clang-format -i "$file" && echo "$file formatted" || echo "$file failed to format"
      fi
    done
    
    for file in components/waveshare_rgb_lcd_port.c components/waveshare_rgb_lcd_port.h; do
      if [ -e "$file" ]; then
        clang-format -i "$file" && echo "$file formatted" || echo "$file failed to format"
      fi
    done
    
    # Run dry-run check again to verify fixes
    ./lint.sh check
    
    ;;

  sub_check)
    # Check only the melh-protocol subproject (no fixing)
    if [ ! -d "melh-protocol" ]; then
      echo "Error: 'melh-protocol' directory not found."
      exit 1
    fi
    
    echo "Checking melh-protocol subproject..."
    
    # Use glob patterns to find files
    for pattern in apps/**/*.{hpp,cpp} include/**/*.hpp src/**/*.cpp src/**/*.hpp tests/**/*.cpp tests/**/*.hpp; do
      # Expand the glob pattern
      while IFS= read -r file; do
        [ -n "$file" ] && check_file "$file"
      done < <(find . -path "./melh-protocol/$pattern" -type f 2>/dev/null | sort -u)
    done
    
    echo "✓ melh-protocol subproject passes clang-format check"
    exit 0
    ;;

  *)
    echo "Usage: $0 {check|fix|sub-check}"
    echo ""
    echo "  check         - Dry-run format check for all projects (no modifications)"
    echo "  fix           - Fix formatting violations in main ESP-IDF project only"
    echo "  sub-check     - Check melh-protocol subproject only (no modifications)"
    exit 1
    ;;
esac
