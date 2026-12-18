#!/usr/bin/env bash
# ThereminSaw VST3 build script for macOS / Linux
# Requires: CMake, a C++17 compiler (Xcode CLT on macOS, gcc/clang on Linux).
# First configure downloads JUCE, so an internet connection is needed.
set -euo pipefail
cd "$(dirname "$0")"

echo "==> Configuring (CMake)..."
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

echo "==> Building (Release)..."
cmake --build build --config Release -j

echo
echo "Build finished."
echo "  VST3:       build/ThereminSaw_artefacts/Release/VST3/ThereminSaw.vst3"
echo "  Standalone: build/ThereminSaw_artefacts/Release/Standalone/"
echo
if [ "$(uname)" = "Darwin" ]; then
  echo "To install for your DAW, copy ThereminSaw.vst3 to:"
  echo "  ~/Library/Audio/Plug-Ins/VST3/"
else
  echo "To install for your DAW, copy ThereminSaw.vst3 to:"
  echo "  ~/.vst3/"
fi
echo "Then rescan plug-ins in your DAW."
