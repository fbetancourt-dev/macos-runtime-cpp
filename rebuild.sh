#!/usr/bin/env bash
set -euo pipefail
ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC_DIR="$ROOT_DIR/src/macos-runtime-cpp"
BUILD_DIR="$SRC_DIR/build"

cmake -S "$SRC_DIR" -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"$(nproc)"
ln -sf "$BUILD_DIR/macos-runtime-cpp" "$ROOT_DIR/macos-runtime-cpp"
mkdir -p "$HOME/.local/bin"
ln -sf "$BUILD_DIR/macos-runtime-cpp" "$HOME/.local/bin/macos-runtime-cpp"
echo "[OK] Built native Qt6 C++ runtime: $ROOT_DIR/macos-runtime-cpp"
