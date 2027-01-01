#!/usr/bin/env bash
# Try the experiments that the "TRY" comments suggest, each in a scratch copy,
# and report what the tests say. Keeps the comments honest.
#   tools/try_experiments.sh <folder that contains doctest.h>
set -u
L=$PWD
D=$1
J=$(mktemp -d)
trap 'rm -rf "$J"' EXIT
try() {
  name=$1; file=${2:-}; expr=${3:-}; flags=${4:-}; W=$J/mut; rm -rf $W; mkdir -p $W/o; cp -r $L/src $L/tests $L/assets $W/; cd $W
  if [ -n "$file" ]; then sed -i "$expr" $file; diff -rq $L/$file $file >/dev/null && { echo "[$name] NO CHANGE MADE"; return; }; fi
  ls src/core/*.cpp src/game/*.cpp tests/*.cpp | xargs -P3 -I{} sh -c 'nice g++ -std=c++17 -O0 -Isrc -Itests -I'$D' "-DLUMBRA_LEVEL_DIR=\"'$W'/assets/levels\"" -c {} -o o/$(basename {}).o 2>>err'
  n=$(grep -c 'error:' err); if [ "$n" != 0 ]; then echo "[$name] compile errors: $n; first: $(grep -m1 error: err | cut -c1-120)"; return; fi
  g++ o/*.o -o t && ./t $flags > out 2>&1; echo "[$name] $(grep 'test cases' out | sed 's/.*cases: *//')"; grep -A1 '^TEST CASE' out | grep -vE '^--' | paste - - 2>/dev/null | sed 's/TEST CASE: *//' | grep -v 'solved by its' | sort -u | head -6 | cut -c1-120; grep -h 'ERROR' -B6 out | grep -oE '[0-9]{2}_[a-z_]+\.txt' | sort | uniq -c | head -8; }
try baseline
try run-500 src/game/Tuning.hpp 's/kRunSpeed = 290.0f/kRunSpeed = 500.0f/'
try paint-x2 src/game/World.cpp 's/return r.area() \* kInkPerPixelArea;/return 2.0f * r.area() * kInkPerPixelArea;/'
try sleep-5 src/game/Tuning.hpp 's/kUmbraSleepTime = 14.0f/kUmbraSleepTime = 5.0f/'
try coyote-0 src/game/Tuning.hpp 's/kCoyoteTime = 0.10f/kCoyoteTime = 0.0f/'
try drag-1 src/game/Tuning.hpp 's/kUmbraDragMax = 8.0f/kUmbraDragMax = 1.0f/'
try stars src/game/SaveData.cpp 's/if (deaths == 0)/if (deaths <= 2)/'
try no-reference src/game/Physics.cpp 's/void moveAxis(Body& body/void moveAxis(Body body/'
try farthest src/game/Umbra.cpp 's/if (d < bestD)/if (d > bestD)/; s/float bestD = std::numeric_limits<float>::max()/float bestD = -1.0f/'
try no-const src/core/Timer.hpp 's/bool running() const/bool running()/'
try startle src/game/Umbra.cpp 's|^void Umbra::landedOn(float /\*impactSpeed\*/) {|void Umbra::landedOn(float s) { if (asleep() \&\& s > kHardLandingSpeed) { sleep_.stop(); enter(UmbraState::Follow); }|' --no-skip
