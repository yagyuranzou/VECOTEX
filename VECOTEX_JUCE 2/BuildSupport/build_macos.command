#!/bin/bash
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
cmake -S . -B build/macos-xcode -G Xcode -DCMAKE_BUILD_TYPE=Release
cmake --build build/macos-xcode --config Release --target VECOTEX_VST3 VECOTEX_AU VECOTEX_Standalone --parallel

echo "Build finished. Find the plugin bundles under build/macos-xcode."
