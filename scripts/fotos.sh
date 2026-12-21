#!/bin/sh
# Takes every photo of tests/fotos.txt and tells which ones changed since the last run.
# New images: build-64/fotos. Previous ones: build-64/fotos-antes.
set -e
cd "$(dirname "$0")/.."
[ "${1:-}" = inside ] || exec scripts/caixa.sh sh scripts/fotos.sh inside "$@"
[ -f build-64/Makefile ] || cmake -S . -B build-64 -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build-64 -j"$(nproc)" --target EndlessDead >build-64.log 2>&1 || { grep -A4 error build-64.log; exit 1; }
new=build-64/fotos old=build-64/fotos-antes
rm -rf $old
[ -d $new ] && mv $new $old
mkdir -p $new
grep -v '^#' tests/fotos.txt | grep . >build-64/list
export GAME=build-64/EndlessDead OUT=$new LP_NUM_THREADS=2
xvfb-run -a -s "-screen 0 4096x4096x24" sh -c 'tr "\n" "\0" <build-64/list | xargs -0 -P 5 -I{} sh -c '\''
    eval "set -- $1"; name=$1; shift
    "$GAME" --photo "$OUT/$name.png" "$@" >"$OUT/$name.log" 2>&1 || { echo "FAILED: $name"; cat "$OUT/$name.log"; exit 1; }
'\'' _ {}'
changed=0
for f in $new/*.png; do
    name=$(basename "$f")
    if [ ! -f "$old/$name" ]; then
        echo "new: $f"
    elif ! cmp -s "$f" "$old/$name"; then
        echo "changed: $f"
        changed=$((changed + 1))
    fi
done
echo "$(ls $new/*.png | wc -l) photos, $changed changed since the last run"
