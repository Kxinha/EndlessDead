#!/bin/sh
# Linux launcher: runs the game, and if the PC has no working OpenGL 3.3 it retries with
# Mesa's software renderer (slow, but it opens on anything).
DIR="$(cd "$(dirname "$0")" && pwd)"
BIN="$DIR/EndlessDead.x86_64"
STATE="${XDG_STATE_HOME:-$HOME/.local/state}/endless-dead"
mkdir -p "$STATE"
if [ "${ED_SOFTWARE_GL:-}" = 1 ] || [ -f "$STATE/software-gl" ]; then
    LIBGL_ALWAYS_SOFTWARE=1 exec "$BIN" "$@"
fi
LOG="$STATE/last-run.log"
"$BIN" "$@" 2>&1 | tee "$LOG"
if grep -q -E "Could not initialize OpenGL|Your video card drivers seem not to support" "$LOG"; then
    touch "$STATE/software-gl"
    LIBGL_ALWAYS_SOFTWARE=1 exec "$BIN" "$@"
fi
