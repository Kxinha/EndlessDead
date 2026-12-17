#!/bin/bash
# replaces ":=" by "=" on lines godot cannot infer (repeat until clean)
cd "$(dirname "$0")/.."
for n in $(seq 1 12); do
  out=$(XDG_DATA_HOME=/tmp/ed-data timeout 120 godot --headless --path . --script res://tests/check.gd 2>&1)
  lines=$(echo "$out" | grep -A1 -E "Cannot infer|inferred from a Variant" | grep -oE "res://scripts/[a-z_0-9]+\.gd:[0-9]+" | sort -u)
  [ -z "$lines" ] && break
  for l in $lines; do f=${l#res://}; f=${f%%:*}; ln=${l##*:}; sed -i "${ln}s/ := / = /" $f; done
done
echo "$out" | grep -E "SCRIPT ERROR|at: GDScript|FAIL|bad=" | head -30
