#!/usr/bin/env python3
"""Bisect a set of ghostty_* symbols to find which fail Xtensa codegen.

Usage:
  python3 vendor/ghostty/vt-object/bisect_api.py $(python3 vendor/ghostty/vt-object/probe_api.py --list | awk '{print $1}')

Calls probe_api.py on progressively smaller subsets; prints the failing symbols.
"""

import subprocess
import sys
from pathlib import Path

PROBE = Path(__file__).resolve().with_name("probe_api.py")


def test(group, extra=()):
    p = subprocess.run([sys.executable, str(PROBE), *extra, *group], capture_output=True, text=True)
    ok = p.returncode == 0
    print(f"{'PASS' if ok else 'FAIL'} {len(group):2d}: {' '.join(group[:6])}{' ...' if len(group) > 6 else ''}", flush=True)
    if not ok:
        print("\n".join("  " + l for l in p.stdout.splitlines()[:8]), flush=True)
    return ok


def bisect(group, extra=()):
    if len(group) == 1:
        print("  OFFENDER:", group[0], flush=True)
        return [group[0]]
    mid = len(group) // 2
    bad = []
    if not test(group[:mid], extra):
        bad += bisect(group[:mid], extra)
    if not test(group[mid:], extra):
        bad += bisect(group[mid:], extra)
    return bad


def main():
    extra = [a for a in sys.argv[1:] if a.startswith("--")]
    group = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not group:
        print("error: pass ghostty_* symbols to bisect", file=sys.stderr)
        return 2
    if test(group, extra):
        print("ALL PASS")
        return 0
    bad = bisect(group, extra)
    print("OFFENDERS:", ", ".join(bad))
    return 1


if __name__ == "__main__":
    sys.exit(main())
