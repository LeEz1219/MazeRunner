#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/web
# Keep both shader bodies byte-for-byte. WebGL 2 requires a GLSL ES preamble.
python3 - <<'SHADERS'
from pathlib import Path
source = Path('src/graphics/Shaders.cpp').read_text()
preamble = '\n#version 330 core'
if source.count(preamble) != 2:
    raise SystemExit('Check the two native shader versions for WebGL compatibility')
Path('build/web/Shaders.cpp').write_text(
    source.replace(preamble, '#version 300 es\nprecision highp float;'))
SHADERS
em++ -std=c++17 -O3 -DNDEBUG -fexceptions -Iweb/include -Isrc --no-entry \
  web/bridge.cpp src/core/Difficulty.cpp src/{maze,simulation,ai,solver}/*.cpp \
  src/graphics/{Geometry,Renderer,Themes}.cpp build/web/Shaders.cpp src/ui/{Font,UiRenderer,UiState}.cpp \
  -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 \
  -sALLOW_MEMORY_GROWTH=1 -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=MazeCore \
  -sWASM_ASYNC_COMPILATION=0 -sENVIRONMENT=web,node -sFILESYSTEM=0 \
  --post-js web/memory.js -o build/web/core.js
node web/test-core.cjs
if [[ "${1:-}" != "--core-only" ]]; then
  python3 web/package.py
fi
