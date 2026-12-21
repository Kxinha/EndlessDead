#!/bin/sh
set -eu
cd "$(dirname "$0")/bin"
case "$(uname -m)" in
 x86_64) exec ./EndlessDead64 ;;
 i?86) exec ./EndlessDead32 ;;
 *) echo "This version requires an x86 or x86-64 processor." >&2; exit 1 ;;
esac
