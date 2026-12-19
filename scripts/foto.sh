#!/bin/sh
# Photo of the game without opening a window on the desktop. Compiles when needed.
#   scripts/foto.sh build-64/a.png --pos 1.4,-1.3 --olhar 220 --zoom 150
#   scripts/foto.sh build-64/b.png --trajeto "inicio 2 -1.3 220; 2s a 220" --fotos 9
# The file must be inside the project folder. build-64/ is ignored by Git.
set -e
[ $# -gt 0 ] || { sed -n '2,5s/^# //p' "$0"; exit 2; }
cd "$(dirname "$0")/.."
if [ "$1" != dentro ]; then
    exec scripts/caixa.sh sh scripts/foto.sh dentro "$@"
fi
shift
[ -f build-64/Makefile ] || cmake -S . -B build-64 -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build-64 -j"$(nproc)" --target EndlessDead >build-64.log 2>&1 || { grep -A4 error build-64.log; exit 1; }
out=$1
shift
exec xvfb-run -a -s "-screen 0 4096x4096x24" build-64/EndlessDead --foto "$out" "$@"
