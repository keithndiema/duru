#!/usr/bin/env bash
# Capture screenshots of every screen and level, plus a short GIF, into
# docs/screenshots/. Uses the game's own deterministic headless mode.
# Run from the repo root after building:  tools/capture_screenshots.sh
# (On a machine without a display, prefix the game with: xvfb-run -a)
set -euo pipefail
GAME=${GAME:-./build/alba}
OUT=docs/screenshots
mkdir -p "$OUT"
RUN=""
if [ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then RUN="xvfb-run -a -s '-screen 0 1280x720x24'"; fi
shot() { eval $RUN "$GAME" "$@" > /dev/null; }

for s in splash title levels settings credits about; do
  shot --screen "$s" --frames 150 --screenshot "$OUT/screen_$s.png"
done
shot --screen pause --level 6 --frames 60 --screenshot "$OUT/screen_pause.png"
shot --screen complete --level 2 --frames 140 --screenshot "$OUT/screen_complete.png"

# One action shot per level, using the verified solution (--autoplay).
frames=(250 140 420 200 400 230 150 500)
for i in $(seq 1 8); do
  shot --level "$i" --autoplay --mobile-preview --frames "${frames[$((i-1))]}" \
       --screenshot "$OUT/level_$i.png"
done

# A 20:9 phone-shaped capture (Samsung A05 is 1600x720): shows the letterboxing.
# (Capture mode renders the 16:9 canvas; this documents the touch layout.)
shot --level 3 --mobile-preview --frames 60 --screenshot "$OUT/touch_controls.png"

# Animated GIF: level 3, the bridge being eaten behind Nakato.
tmp=$(mktemp -d)
n=0
for f in $(seq 40 4 300); do
  shot --level 3 --autoplay --frames "$f" --screenshot "$tmp/$(printf %04d $n).png"
  n=$((n+1))
done
magick -delay 8 -loop 0 "$tmp"/*.png -resize 480x270 -colors 96 -layers Optimize "$OUT/alba.gif"
rm -rf "$tmp"

# PNG captures are ~1 MB each; JPEG keeps the repo light for slow connections.
for f in "$OUT"/screen_*.png "$OUT"/level_*.png "$OUT"/touch_controls.png; do
  magick "$f" -quality 86 "${f%.png}.jpg" && rm "$f"
done
echo "screenshots written to $OUT"
