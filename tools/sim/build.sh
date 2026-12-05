#!/usr/bin/env bash
# FATbox-Simulator: baut FAT- und FBF-Oberfläche für den PC, führt die Logik-Prüfungen aus
# und speichert Screenshots als PNG (Standard: docs/img).
#
#   tools/sim/build.sh [Ausgabeordner]
#
# Voraussetzungen: g++, python3 mit Pillow, einmal "pio pkg install -e fat" (für Schriften/ArduinoJson).
set -euo pipefail
cd "$(dirname "$0")/../.."

LIB=.pio/libdeps/fat
if [ ! -d "$LIB/TFT_eSPI" ] || [ ! -d "$LIB/ArduinoJson" ]; then
  pio pkg install -e fat
fi

OUT=${1:-docs/img}
mkdir -p build/sim "$OUT"

CXX=(g++ -std=gnu++17 -O1 -w -Itools/sim/shim -Isrc/common -Isrc/fat
     -I"$LIB/TFT_eSPI" -I"$LIB/ArduinoJson/src" -DFATBOX_SIM=1)

"${CXX[@]}" tools/sim/sim_tft.cpp tools/sim/sim_fat.cpp src/common/fatbox.cpp \
  src/fat/bmz.cpp src/fat/main.cpp -o build/sim/fat
"${CXX[@]}" tools/sim/sim_tft.cpp tools/sim/sim_fbf.cpp src/common/fatbox.cpp \
  src/fbf/main.cpp -o build/sim/fbf

build/sim/fat build/sim
build/sim/fbf build/sim

python3 - "$OUT" <<'EOF'
import glob, os, sys
from PIL import Image
out = sys.argv[1]
for p in sorted(glob.glob("build/sim/*.ppm")):
    img = Image.open(p).resize((640, 480), Image.NEAREST)
    dst = os.path.join(out, os.path.basename(p)[:-4] + ".png")
    img.save(dst, optimize=True)
    print("PNG:", dst)
EOF

# Vorschau der Ausbilder-Web-Oberfläche (nur wenn Playwright vorhanden ist)
if command -v node >/dev/null && node -e "require('playwright')" 2>/dev/null; then
  node tools/sim/web_preview.js "$OUT"
else
  echo "Web-Vorschau übersprungen (node + playwright nicht gefunden)"
fi
