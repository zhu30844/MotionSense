#!/bin/bash
# Prints the guide to out/guide-r0.1.pdf.
# Needs kicad-cli, python3 with Pillow, the Noto Sans CJK fonts and google-chrome.
set -euo pipefail
HERE=$(cd "$(dirname "$(realpath "$0")")" && pwd)
OUT=$HERE/out
mkdir -p "$OUT"

kicad-cli pcb render --side top --width 3000 --height 2200 --quality high --background opaque \
    -o "$OUT/top.png" "$HERE/../baseboard.kicad_pcb"
python3 "$HERE/annotate.py" "$OUT"
python3 "$HERE/oled.py" "$OUT"
cp "$HERE/guide.html" "$OUT/"
google-chrome --headless=new --disable-gpu --no-pdf-header-footer \
    --print-to-pdf="$OUT/guide-r0.1.pdf" "file://$OUT/guide.html" 2>/dev/null
echo "$OUT/guide-r0.1.pdf"
