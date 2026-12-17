#!/usr/bin/env bash
# Linux x86_64 export template for Godot 4.8 that runs on OLD systems:
#  * built with Godot's buildroot SDK godot-2023.08.x-4 (glibc 2.28, GCC 13) instead of the
#    2026 SDK of the official 4.8 template (glibc 2.34): Debian 10/11, RHEL/Alma 8, Ubuntu 20.04
#  * no -msse4.2/-mpopcnt and no SSE4.2 CPU check: Core 2, Athlon II, Phenom, old Atoms
#  * accesskit=no (screen reader bridge, not used by the game)
# Reuses the relocated SDK from the MicroRPG 4.7.2 build (mounted at /b/sdk).
#   tools/build-linux-template.sh [WORK]   result WORK/out/linux_release.x86_64
set -euo pipefail
WORK="${1:-/mnt/Samsung980Pro/ArchLinux/DESENVOLVIMENTO/Builds/godot-compat-4.8}"
SDK=/mnt/Samsung980Pro/ArchLinux/DESENVOLVIMENTO/Builds/godot-compat-4.7.2/sdk
COMMIT=6b1d9928daae3867beddb1110a99468b4b09cf34
cd "$WORK"
[ -d src/.git ] || git clone -q --depth 1 --branch 4.8-stable https://github.com/godotengine/godot.git src
[ "$(git -C src rev-parse HEAD)" = "$COMMIT" ] || { echo "src is not 4.8-stable"; exit 1; }
git -C src checkout -q -- .
python3 - "$WORK/src" <<'PY'
import sys
root = sys.argv[1] + "/"
p = root + "SConstruct"; s = open(p).read()
old = '        env.Append(CCFLAGS=["-msse4.2", "-mpopcnt"])'
assert old in s; open(p, "w").write(s.replace(old, '        pass  # Endless Dead: plain x86-64 (SSE2)', 1))
p = root + "platform/linuxbsd/godot_linuxbsd.cpp"; s = open(p).read()
i = s.index("#if defined(__x86_64) || defined(__x86_64__)\n\tint cpuinfo[4];"); j = s.index("#endif", i) + 6
open(p, "w").write(s[:i] + "// Endless Dead: no SSE4.2 check, this build only needs SSE2." + s[j:])
PY
podman run --rm --cpus="${JOBS:-8}" --memory=14g --memory-swap=14g -v "$WORK:/b" -v "$SDK:/b/sdk" docker.io/library/fedora:43 bash -c "
set -e
dnf -y -q install --setopt=install_weak_deps=False bzip2 findutils python3-pip wayland-devel which file patch pkgconfig make >/dev/null
pip install -q --root-user-action=ignore scons==4.10.1 zstandard
export PATH=/b/sdk/bin:\$PATH
pip install -q --root-user-action=ignore --target=/tmp/pyz --python-version 3.11 --only-binary=:all: --platform manylinux2014_x86_64 zstandard; export PYTHONPATH=/tmp/pyz
cd /b/src && nice -n 19 scons -j${JOBS:-8} warnings=no progress=no platform=linuxbsd arch=x86_64 production=yes accesskit=no target=template_release"
mkdir -p out && cp src/bin/godot.linuxbsd.template_release.x86_64 out/linux_release.x86_64
n="$(objdump -d --no-show-raw-insn out/linux_release.x86_64 | awk '{print $2}' | grep -cE '^(popcnt|pcmpestri|pcmpistri|crc32[bwlq]?|pminsd|pmaxsd|pmulld|ptest|pblendvb|pextrd|pinsrd|roundss|roundsd|insertps|extractps)$' || true)"
echo "SSE4 instructions: $n"
objdump -T out/linux_release.x86_64 | grep -oE 'GLIBC_[0-9.]+' | sort -Vu | tail -1
(cd out && sha256sum linux_release.x86_64 > SHA256SUMS && cat SHA256SUMS)
