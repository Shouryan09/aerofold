#!/bin/sh
# Tests the real sketch on this computer with simulated servos, relay, current sensor and buttons.
# VERBOSE=1 ./run.sh also prints the sketch's own messages.
cd "$(dirname "$0")" || exit 1
B=$(mktemp -d); g++ -std=c++17 -Wall -Wextra -I. -I../../simulator/mock -x c++ test.cpp -o "$B/t" && "$B/t" > "$B/out"; r=$?
if [ -n "$VERBOSE" ]; then cat "$B/out"; else grep -E "^(PASS|FAIL|VIOLATION|     )" "$B/out"; fi
rm -rf "$B"; exit $r
