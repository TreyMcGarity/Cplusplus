#!/usr/bin/env bash
set -euo pipefail

# Build and run Goblin Chase from project root.
# Usage:
#   bash run-game.sh
#   bash run-game.sh /c/Program\ Files/LLVM/bin/clang++.exe
#   bash run-game.sh --build-only

OUT="goblin_chase.exe"
BUILD_ONLY=0
COMPILER=""

if [[ "${1:-}" == "--build-only" ]]; then
  BUILD_ONLY=1
elif [[ -n "${1:-}" ]]; then
  COMPILER="$1"
fi

if [[ -z "$COMPILER" ]]; then
  if command -v clang++ >/dev/null 2>&1; then
    COMPILER="clang++"
  elif command -v clang++.exe >/dev/null 2>&1; then
    COMPILER="clang++.exe"
  elif command -v g++ >/dev/null 2>&1; then
    COMPILER="g++"
  elif [[ -x "/c/Program Files/LLVM/bin/clang++.exe" ]]; then
    COMPILER="/c/Program Files/LLVM/bin/clang++.exe"
  elif [[ -x "/mnt/c/Program Files/LLVM/bin/clang++.exe" ]]; then
    COMPILER="/mnt/c/Program Files/LLVM/bin/clang++.exe"
  else
    echo "Could not find a C++ compiler (clang++, clang++.exe, or g++)." >&2
    echo "Install a compiler or pass compiler path:" >&2
    echo "  bash run-game.sh /c/Program\\ Files/LLVM/bin/clang++.exe" >&2
    exit 1
  fi
fi

echo "Building $OUT with: $COMPILER"
"$COMPILER" \
  -std=c++20 \
  -g \
  src/main.cpp src/Game.cpp src/Menu.cpp \
  -I src \
  -o "$OUT"

if [[ "$BUILD_ONLY" -eq 1 ]]; then
  echo "Build succeeded. Skipping launch (--build-only)."
  exit 0
fi

echo "Build succeeded. Launching $OUT ..."
./"$OUT"
