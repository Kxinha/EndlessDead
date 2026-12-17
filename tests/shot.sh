#!/bin/bash
# isolated screenshot: never touches the real user dir, never pops a window on KDE
cd "$(dirname "$0")/.."
mkdir -p /tmp/ed-data
XDG_DATA_HOME=/tmp/ed-data timeout 60 godot --headless --path . --script res://tests/check.gd 2>&1 | grep -E "Parse Error|at: GDScript::reload|bad=[1-9]" && exit 1
env -u WAYLAND_DISPLAY -u DISPLAY XDG_DATA_HOME=/tmp/ed-data ED_AUTOSTART=solo ED_WINDOWED=1 ED_NETDBG=1 ED_PRESET=${ED_PRESET:-2} xvfb-run -a -s "-screen 0 1920x1080x24" \
  timeout 120 godot --display-driver x11 --rendering-driver opengl3 --path . --resolution 1920x1080 --script res://tests/shot.gd 2>&1 | grep -vE "leaked|PagedAllocator|^\s+at: |^$|RID alloc|resources still"
