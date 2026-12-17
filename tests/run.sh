#!/bin/bash
# isolated run: never touches the real user dir, never pops a window on KDE
#   tests/run.sh OUT.png SECONDS [extra env...]
cd "$(dirname "$0")/.."
OUT=${1:-/tmp/ed2.png}; T=${2:-8}; shift 2
mkdir -p /tmp/ed-data
env -u WAYLAND_DISPLAY -u DISPLAY XDG_DATA_HOME=/tmp/ed-data ED_WINDOWED=1 ED_GOD=1 ED_AUTOSTART=${ED_AUTOSTART:-solo} ED_SHOT_AT=$T ED_SHOT_OUT=$OUT "$@" \
  xvfb-run -a -s "-screen 0 1920x1080x24" timeout $((T+60)) godot --display-driver x11 --rendering-driver opengl3 --path . --resolution 1920x1080 2>&1 \
  | grep -vE "leaked|PagedAllocator|^\s+at: |^$|RID alloc|resources still|V-Sync"
