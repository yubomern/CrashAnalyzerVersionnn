#!/usr/bin/env bash
# run.sh - end to end demo:
#   1. build crash_analyzer (C++)
#   2. build the crashing test program (test.cpp)
#   3. run the test program so it dumps a .core file
#   4. run: crash_analyzer --cores <coredump_input>
#
# Usage:
#   ./run.sh                 # default: NULL pointer crash
#   ./run.sh divzero          # SIGFPE crash
#   ./run.sh abort            # SIGABRT crash
#   ./run.sh recurse          # stack overflow crash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"
CORES_DIR="$SCRIPT_DIR/coredump_input"
OUT_DIR="$SCRIPT_DIR/output"
CRASH_MODE="${1:-null}"

echo "=== [1/4] Building crash_analyzer ==="
cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo
echo "=== [2/4] Building test.cpp (crash_test) ==="
mkdir -p "$CORES_DIR"
g++ -g -O0 -o "$SCRIPT_DIR/crash_test" "$SCRIPT_DIR/test/test.cpp"

echo
echo "=== [3/4] Running crash_test to generate a core dump (mode: $CRASH_MODE) ==="
cd "$CORES_DIR"

# Make sure core dumps are enabled and land in this directory as
# "core.<pid>". This overrides any system-wide core_pattern (e.g. apport)
# for the lifetime of this script's child process tree only if running as
# root; otherwise it relies on the existing core_pattern already being a
# plain filename pattern (the common case in containers/CI).
ulimit -c unlimited
if [ -w /proc/sys/kernel/core_pattern ]; then
    echo "core.%p" > /proc/sys/kernel/core_pattern 2>/dev/null || true
fi

set +e
"$SCRIPT_DIR/crash_test" "$CRASH_MODE"
EXIT_CODE=$?
set -e

if [ $EXIT_CODE -lt 128 ]; then
    echo "WARNING: crash_test exited normally (code $EXIT_CODE) instead of crashing."
fi

# Locate whatever core file was produced and normalize its name/location.
CORE_FILE=$(find "$CORES_DIR" "$SCRIPT_DIR" -maxdepth 1 -type f -name 'core*' -newer "$SCRIPT_DIR/crash_test" 2>/dev/null | head -n1)
if [ -z "$CORE_FILE" ]; then
    echo "ERROR: no core file was produced."
    echo "Check that core dumps are enabled on this system (ulimit -c, /proc/sys/kernel/core_pattern)."
    exit 1
fi
if [ "$CORE_FILE" != "$CORES_DIR/$(basename "$CORE_FILE")" ]; then
    mv "$CORE_FILE" "$CORES_DIR/"
    CORE_FILE="$CORES_DIR/$(basename "$CORE_FILE")"
fi
echo "Core file generated: $CORE_FILE"

cd "$SCRIPT_DIR"

echo
echo "=== [4/4] Running crash_analyzer --cores $CORES_DIR ==="
mkdir -p "$OUT_DIR"
"$BUILD_DIR/crash_analyzer" --cores "$CORES_DIR" --exe "$SCRIPT_DIR/crash_test" --out "$OUT_DIR"

echo
echo "Done. Reports:"
echo "  $OUT_DIR/crash_report.csv"
echo "  $OUT_DIR/crash_report.json"
