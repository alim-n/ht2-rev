#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cxx=${CXX:-g++}
"$cxx" -std=c++11 -O2 -ffp-contract=off -fno-strict-aliasing -DHT2_PORTABLE -Isrc/common -Isrc/truck \
 src/common/x87.cpp src/engine/vecmath.cpp src/truck/drivetrain.cpp web/bridge.cpp web/math_test.cpp -o "$tmp/math"
"$tmp/math"
"$cxx" -std=c++11 -O2 -Isrc/common src/common/game_clock.cpp tools/clock_test/main.cpp -o "$tmp/clock"
"$tmp/clock"
python3 web/build.py
node web/smoke.js
