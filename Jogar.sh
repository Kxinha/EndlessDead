#!/bin/sh
set -eu
cd "$(dirname "$0")/bin"
case "$(uname -m)" in
 x86_64) exec ./EndlessDead64 ;;
 i?86) exec ./EndlessDead32 ;;
 *) echo "Esta versão requer um processador x86 ou x86-64." >&2; exit 1 ;;
esac
