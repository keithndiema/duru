#!/usr/bin/env bash
# Capture the screenshots and the short GIF that the docs use, into
# docs/screenshots/. Uses the game's own deterministic headless mode.
# Run from the repo root after building:  tools/capture_screenshots.sh
# (On a machine without a display, prefix the game with: xvfb-run -a)
set -euo pipefail
GAME=${GAME:-./build/lumbra}
OUT=docs/screenshots
mkdir -p "$OUT"
RUN=""
if [ -z "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then RUN="xvfb-run -a -s '-screen 0 1280x720x24'"; fi
shot() { eval $RUN "$GAME" "$@" > /dev/null; }

for s in title levels; do
  shot --screen "$s" --frames 150 --screenshot "$OUT/screen_$s.png"
done

# Action shots, using the verified solution (--autoplay).
shot --level 4 --autoplay --mobile-preview --frames 200 --screenshot "$OUT/level_4.png"
shot --level 8 --autoplay --mobile-preview --frames 500 --screenshot "$OUT/level_8.png"

# Animated GIF: level 3, the bridge being eaten behind Kato.
tmp=$(mktemp -d)
n=0
for f in $(seq 40 4 300); do
  shot --level 3 --autoplay --frames "$f" --screenshot "$tmp/$(printf %04d $n).png"
  n=$((n+1))
done
magick -delay 8 -loop 0 "$tmp"/*.png -resize 480x270 -colors 96 -layers Optimize "$OUT/lumbra.gif"
rm -rf "$tmp"

# PNG captures are ~1 MB each; JPEG keeps the repo light for slow connections.
for f in "$OUT"/screen_*.png "$OUT"/level_*.png; do
  magick "$f" -quality 86 "${f%.png}.jpg" && rm "$f"
done
echo "screenshots written to $OUT"
