#!/bin/bash
# LAN smoke test on this PC: host + guest in xvfb, isolated user dirs, screenshots /tmp/ed_net_*.png
cd "$(dirname "$0")/.."
T=${T:-25}
TP=${TP:-}
run() { rm -rf /tmp/ed-$1; env -u WAYLAND_DISPLAY -u DISPLAY XDG_DATA_HOME=/tmp/ed-$1 ED_WINDOWED=1 ED_GOD=1 ED_TP=$TP ED_AUTOSTART=$2 ED_SHOT_AT=$3 ED_SHOT_OUT=/tmp/ed_net_$1.png \
  xvfb-run -a -s "-screen 0 1280x720x24" timeout $((T+40)) godot --display-driver x11 --rendering-driver opengl3 --path . --resolution 1280x720 2>&1 \
  | grep -E "SHOT|SCRIPT ERROR|at: res" | sed "s/^/[$1] /"; }
run host host $((T+6)) &
sleep 6
run client join:127.0.0.1 $T &
wait
