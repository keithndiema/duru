#!/usr/bin/env bash
# Render docs/diagrams/*.mmd to PNG using headless Chrome + mermaid.min.js
# (2.6 MB, cached in ~/.cache/lumbra). Avoids installing mermaid-cli (~150 MB).
set -euo pipefail
CACHE="$HOME/.cache/lumbra"
MERMAID="$CACHE/mermaid.min.js"
mkdir -p "$CACHE"
[ -f "$MERMAID" ] || curl -sL -o "$MERMAID" https://cdn.jsdelivr.net/npm/mermaid@11.4.1/dist/mermaid.min.js
CHROME=$(command -v google-chrome || command -v chromium || command -v chromium-browser)
tmp=$(mktemp -d)
for src in docs/diagrams/*.mmd; do
  name=$(basename "$src" .mmd)
  cp "$MERMAID" "$tmp/mermaid.min.js"
  { echo '<html><body style="margin:0;background:#fff"><pre class="mermaid">'
    sed 's/&/\&amp;/g; s/</\&lt;/g; s/>/\&gt;/g' "$src" | sed 's/&amp;lt;/\&lt;/g; s/&amp;gt;/\&gt;/g; s/&lt;br\/&gt;/<br\/>/g'
    echo '</pre><script src="mermaid.min.js"></script>'
    echo '<script>mermaid.initialize({startOnLoad:true, theme:"neutral", fontFamily:"sans-serif",'
    echo '  flowchart:{htmlLabels:true}, themeVariables:{fontSize:"18px"}});</script></body></html>'
  } > "$tmp/$name.html"
  "$CHROME" --headless=new --disable-gpu --no-sandbox --hide-scrollbars --force-device-scale-factor=2 \
    --virtual-time-budget=5000 --window-size=1600,3200 --screenshot="$tmp/$name.png" "file://$tmp/$name.html" 2>/dev/null
  magick "$tmp/$name.png" -trim -bordercolor white -border 24 "docs/diagrams/$name.png"
  echo "rendered docs/diagrams/$name.png"
done
rm -rf "$tmp"
