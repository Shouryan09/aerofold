#!/bin/sh
# Compiles the real sketch against simulated hardware and runs every scenario.
# VERBOSE=1 ./run.sh prints the full log of each run.
cd "$(dirname "$0")" || exit 1
B=$(mktemp -d); rc=0
for m in 1 2; do for l in 1 2; do
  g++ -std=c++17 -Wall -Wextra -Imock -DAEROFOLD_MODEL=$m -DLAYOUT=$l -x c++ sim.cpp -o "$B/sim$m$l" 2> "$B/err$m$l" &
done; done; wait
for m in 1 2; do for l in 1 2; do
  [ -x "$B/sim$m$l" ] || { cat "$B/err$m$l"; exit 1; }
  cat "$B/err$m$l"
  for s in normal miss empty overfull nograb slip dead alarm estop thermistor; do
    [ $m = 1 ] && [ $s = thermistor ] && continue
    if "$B/sim$m$l" $s > "$B/out" 2>&1; then
      if [ -n "$VERBOSE" ]; then cat "$B/out"; else grep -E '^---|FAULT|per garment' "$B/out"; fi
    else rc=1; echo "FAILED:"; tail -25 "$B/out"; fi
  done; done; done
rm -rf "$B"; [ $rc = 0 ] && echo "ALL SCENARIOS PASSED"; exit $rc
