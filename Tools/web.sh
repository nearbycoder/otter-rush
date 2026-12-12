#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p docs/play
if [[ "${1:-}" != --code ]]; then
    blender -b Art/Glasswater.blend --python-exit-code 1 -P Art/export.py
    python3 Web/assets.py
fi
zig c++ -target wasm32-wasi -mexec-model=reactor -std=c++20 -O3 -s -fno-exceptions -fno-rtti \
    -ISource/OtterRush Source/OtterRush/Match.cpp Web/bridge.cpp -o docs/play/match.wasm
if [[ ! -x Web/node_modules/.bin/esbuild ]]; then npm --prefix Web ci; fi
if [[ "${1:-}" != --code ]]; then node Web/lod.mjs; fi
npm --prefix Web run build
node Web/verify.mjs --stamp
