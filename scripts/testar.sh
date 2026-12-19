#!/bin/sh
# Builds in build/ and runs every automatic test. The pixel test needs a display.
set -e
cd "$(dirname "$0")/.."
jobs=$(nproc 2>/dev/null || echo 2)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$jobs"
ctest --test-dir build --output-on-failure
if [ -n "${DISPLAY:-}" ]; then
    cmake --build build -j"$jobs" --target check_vision
    (cd build && ./check_vision)
fi
echo "Tudo certo. Para jogar: ./build/EndlessDead"
