#!/bin/bash
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
if ! command -v cmake >/dev/null 2>&1; then
  echo "CMake 3.22+ is required. Install CMake and Xcode Command Line Tools first."
  read -r -p "Press return to close..."
  exit 1
fi
cmake -S . -B build/macos-xcode -G Xcode -DCMAKE_BUILD_TYPE=Release
open build/macos-xcode/VECOTEX.xcodeproj
echo "VECOTƎX Xcode project configured. Select the VST3, AU or Standalone scheme and build."
