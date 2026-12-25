#!/bin/sh
# Builds in build/ and runs every automatic test, printing only errors and a one-line summary, so an AI
# reading the result spends few tokens. Full logs: build/build.log and build/test.log. VERBOSE=1 shows all.
set -e
cd "$(dirname "$0")/.."
jobs=$(nproc 2>/dev/null || echo 2)
if [ -n "${VERBOSE:-}" ]; then
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j"$jobs"
    ctest --test-dir build -j"$jobs" --output-on-failure
else
    mkdir -p build
    if ! { cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j"$jobs"; } >build/build.log 2>&1; then
        grep -E -A3 'error|undefined reference' build/build.log | grep -v 'Werror' | head -40
        echo "BUILD FAILED (build/build.log)"
        exit 1
    fi
    if ! ctest --test-dir build -j"$jobs" --output-on-failure >build/test.log 2>&1; then
        grep -E -B2 -A12 'Failed|\*\*\*|Assertion' build/test.log | head -60
        echo "TESTS FAILED (build/test.log)"
        exit 1
    fi
fi
if [ -n "${DISPLAY:-}" ]; then
    cmake --build build -j"$jobs" --target check_vision >>build/build.log 2>&1
    (cd build && ./check_vision >vision.log 2>&1) || { tail -20 build/vision.log; echo "VISION FAILED"; exit 1; }
fi
echo "Tests passed ($(grep -c 'Passed' build/test.log 2>/dev/null || echo all) suites). Run ./build/EndlessDead"
