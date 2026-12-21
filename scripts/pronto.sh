#!/bin/sh
# One command before publishing: builds Linux 64, Linux 32 and Windows 64, tests them and,
# only if everything passes, updates bin/. "quick" builds and tests Linux 64 only and keeps bin/.
set -e
cd "$(dirname "$0")/.."
if [ "${1:-}" != inside ]; then
    [ "${1:-}" != rapido ] || set -- quick
    exec scripts/caixa.sh sh scripts/pronto.sh inside "${1:-}"
fi
targets="64 32 win"
[ "$2" = quick ] && targets=64
jobs=$(nproc)
[ "$2" = quick ] || jobs=$(((jobs + 2) / 3))

build() {
    dir=build-$1
    case $1 in
    win) set -- "$1" -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc-posix \
        -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-g++-posix ;;
    *)
        arch=x86_64-linux-gnu
        [ "$1" = 32 ] && arch=i386-linux-gnu
        set -- "$1" -DCMAKE_C_FLAGS=-m$1 -DCMAKE_CXX_FLAGS=-m$1 -DCMAKE_LIBRARY_ARCHITECTURE=$arch \
            "-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc"
        ;;
    esac
    name=$1
    shift
    cmake -S . -B "$dir" -DCMAKE_BUILD_TYPE=Release "$@" || return 1
    if [ "$name" = win ]; then
        cmake --build "$dir" -j"$jobs" --target EndlessDead
    else
        cmake --build "$dir" -j"$jobs" --target all check_vision
    fi
}
# Each step runs for every target at the same time and shows the log only when it fails.
each() {
    step=$1
    shift
    pids=
    for t in "$@"; do
        $step "$t" >"build-$t.log" 2>&1 &
        pids="$pids $!:$t"
    done
    bad=
    for p in $pids; do
        wait "${p%%:*}" || bad="$bad ${p#*:}"
    done
    for t in $bad; do
        echo "FAILED ($step $t):"
        grep -E "error|Error|FAIL|Assert|\*\*\*" "build-$t.log" | head -20 || tail -20 "build-$t.log"
    done
    [ -z "$bad" ] || exit 1
    echo "ok: $step $*"
}
check() {
    ctest --test-dir "build-$1" --output-on-failure || return 1
    (cd "build-$1" && xvfb-run -a ./check_vision)
}
each build $targets
each check $(echo "$targets" | sed 's/win//')
if [ "$2" = quick ]; then
    echo "Tests passed. Left bin/ unchanged."
    exit
fi
for t in 64 32; do
    strip -o bin/.new build-$t/EndlessDead && mv bin/.new bin/EndlessDead$t
done
x86_64-w64-mingw32-strip -o bin/.new build-win/EndlessDead.exe && mv bin/.new bin/EndlessDead64.exe
mkdir -p bin/assets && cp assets/* bin/assets/
echo "Tests passed. Updated bin/."
