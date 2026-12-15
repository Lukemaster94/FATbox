#!/usr/bin/env bash
# FATbox Web-Version: baut FAT und FBF mit Emscripten als WebAssembly
# und legt die fertige Seite in build/web (Standard) ab.
#
#   tools/web/build.sh [Ausgabeordner]
#
# Voraussetzungen: emcc (Emscripten) im PATH, einmal "pio pkg install -e fat"
# (oder TFT_eSPI + ArduinoJson in .pio/libdeps/fat, siehe tools/sim/build.sh).
set -euo pipefail
cd "$(dirname "$0")/../.."

LIB=.pio/libdeps/fat
if [ ! -d "$LIB/TFT_eSPI" ] || [ ! -d "$LIB/ArduinoJson" ]; then
  pio pkg install -e fat
fi

OUT=${1:-build/web}
mkdir -p "$OUT"

VERSION=$(python3 tools/fatbox_version.py 2>/dev/null || echo "dev")

CXX=(em++ -std=gnu++17 -O2 -w -Itools/web/shim -Itools/sim/shim -Isrc/common -Isrc/fat
     -I"$LIB/TFT_eSPI" -I"$LIB/ArduinoJson/src" -DFATBOX_SIM=1 -DFATBOX_WEB=1 "-DFATBOX_VERSION=\"$VERSION\"")
LINK=(-sMODULARIZE=1 -sENVIRONMENT=web -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576
      -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,UTF8ToString,HEAPU8,HEAPU16)

"${CXX[@]}" -DFATBOX_WEB_FAT=1 tools/web/web_main.cpp tools/sim/sim_tft.cpp \
  src/common/fatbox.cpp src/fat/bmz.cpp src/fat/main.cpp src/fat/web.cpp \
  "${LINK[@]}" -sEXPORT_NAME=FatModul -o "$OUT/fat.js"
"${CXX[@]}" tools/web/web_main.cpp tools/sim/sim_tft.cpp \
  src/common/fatbox.cpp src/fbf/main.cpp \
  "${LINK[@]}" -sEXPORT_NAME=FbfModul -o "$OUT/fbf.js"

cp tools/web/index.html tools/web/app.js "$OUT/"
sed -i "s/__VERSION__/$VERSION/g" "$OUT/index.html"
echo "Web-Version gebaut: $OUT (v$VERSION)"
