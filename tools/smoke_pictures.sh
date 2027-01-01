#!/usr/bin/env bash
# Draw every menu, level and story page once, without a real screen, into a
# folder. CI runs this on every push: a crash or a missing picture fails it.
#   tools/smoke_pictures.sh [folder]
set -euo pipefail
OUT=${1:-pictures}
export GAME=${GAME:-./build/lumbra}
mkdir -p "$OUT"
list=$(mktemp)
trap 'rm -f "$list"' EXIT
{
  for s in title levels settings credits about; do
    echo "$OUT/screen_$s.png --screen $s --frames 150"
  done
  # One moment per level, played by its verified solution (even ones as on a phone).
  frames=(130 190 330 330 230 430 620 100 380 1100)
  for i in $(seq 1 10); do
    touch=""
    [ $((i % 2)) = 0 ] && touch="--mobile-preview"
    echo "$OUT/level_$(printf %02d "$i").png --level $i --autoplay $touch --frames ${frames[$((i-1))]}"
  done
  echo "$OUT/hint_10.png --level 10 --frames 320"
  # Story pages turn every 240 frames in capture mode. Number 6 is the ending.
  pages=(4 3 4 3 3 2)
  for act in $(seq 1 6); do
    for p in $(seq 1 "${pages[$((act-1))]}"); do
      echo "$OUT/story_${act}_$p.png --screen story --level $act --frames $((p * 240 - 30))"
    done
  done
} > "$list"
one='f=$1; shift; "$GAME" "$@" --screenshot "$f" > /dev/null 2>&1; test -s "$f" || { echo "missing $f"; exit 1; }'
run=(xargs -P "${JOBS:-4}" -L1 bash -c "$one" _)
if [ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
  run=(xvfb-run -a -s "-screen 0 1280x720x24" "${run[@]}")
fi
"${run[@]}" < "$list"
echo "$(wc -l < "$list") pictures in $OUT"
