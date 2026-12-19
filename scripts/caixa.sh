#!/bin/sh
# Runs a command inside the build container, with the project at the same path.
# The image is created once and reused. Works with Podman or Docker.
set -e
root=$(cd "$(dirname "$0")/.." && pwd)
tool=$(command -v podman || command -v docker) || {
    echo "Instale Podman ou Docker, ou use scripts/testar.sh para compilar direto no sistema." >&2
    exit 1
}
tag=endlessdead-tools:$(cksum <"$root/scripts/Containerfile" | cut -d' ' -f1)
"$tool" image inspect "$tag" >/dev/null 2>&1 || "$tool" build -t "$tag" -f "$root/scripts/Containerfile" "$root/scripts" >&2
user=
case "$tool" in *docker) user="--user $(id -u):$(id -g)" ;; esac
# shellcheck disable=SC2086
exec "$tool" run --rm --init --network none --security-opt label=disable $user -e HOME=/tmp \
    -e LIBGL_ALWAYS_SOFTWARE=1 -v "$root:$root" -w "$root" "$tag" "$@"
