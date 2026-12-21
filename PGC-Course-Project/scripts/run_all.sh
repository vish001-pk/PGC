#!/usr/bin/env bash
# Run from any directory. The original console programs are independent executables.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build results
for src in src/development-stages/*.cpp src/main.cpp; do
  name="$(basename "$src" .cpp)"
  "${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -pedantic "$src" -o "build/$name"
  "build/$name" | tee "results/$name.txt"
done
python3 scripts/verify_results.py
