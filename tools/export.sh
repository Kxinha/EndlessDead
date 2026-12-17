#!/bin/bash
# Exports Linux x86_64, Windows x86_64 and Windows x86_32 builds into build/ (Samsung disk).
cd "$(dirname "$0")/.."
export XDG_DATA_HOME=/tmp/ed-data
mkdir -p /tmp/ed-data/godot/export_templates build/linux build/windows build/windows32
ln -sfn /mnt/Samsung980Pro/ArchLinux/DESENVOLVIMENTO/Builds/godot-templates/4.8.stable /tmp/ed-data/godot/export_templates/4.8.stable
godot --headless --path . --import >/dev/null 2>&1
for p in Linux Windows Windows32; do
  out=$(grep -A10 "name=\"$p\"" export_presets.cfg | grep export_path | cut -d'"' -f2)
  godot --headless --path . --export-release "$p" "$out" 2>&1 | grep -E "ERROR|error" | grep -v "leaked" | head -5
  ls -la "$out"
done
