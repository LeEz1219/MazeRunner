#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/web
em++ -std=c++17 -O3 -DNDEBUG -fexceptions -Isrc --no-entry \
  web/bridge.cpp src/core/Difficulty.cpp src/{maze,simulation,ai,solver}/*.cpp \
  -sALLOW_MEMORY_GROWTH=1 -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=MazeCore \
  -sWASM_ASYNC_COMPILATION=0 -sENVIRONMENT=web,node -sFILESYSTEM=0 \
  --post-js web/memory.js -o build/web/core.js
node web/test-core.cjs
if [[ "${1:-}" != "--core-only" ]]; then
  python3 web/package.py
fi
