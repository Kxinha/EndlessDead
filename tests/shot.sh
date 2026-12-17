#!/bin/bash
# isolated scenario screenshot (xvfb, own XDG dir, no KDE windows). env as in tests/shot.gd
cd "$(dirname "$0")/.."
mkdir -p /tmp/ed-data
rm -f "/tmp/ed-data/godot/app_userdata/Endless Dead/world.json" "/tmp/ed-data/godot/app_userdata/Endless Dead/settings2d.cfg"
env -u WAYLAND_DISPLAY -u DISPLAY XDG_DATA_HOME=/tmp/ed-data ED_WINDOWED=1 ED_AUTOSTART=solo \
  xvfb-run -a -s "-screen 0 1920x1080x24" timeout 120 godot --display-driver x11 --rendering-driver opengl3 --path . --resolution 1920x1080 --script res://tests/shot.gd 2>&1 \
  | grep -vE "leaked|PagedAllocator|^\s+at: |^$|RID alloc|resources still|V-Sync|GDScript backtrace|^\s+\[[0-9]\]"
