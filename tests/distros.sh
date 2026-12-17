#!/usr/bin/env bash
# Runs build/linux/EndlessDead.x86_64 on many distros in podman (Xvfb + the distro's Mesa software GL):
# starts a solo game, plays 30 s, prints the SHOT line and saves /tmp/ed-distros/<distro>.png
#   tests/distros.sh [all | debian12 ubuntu24 ...]
cd "$(dirname "$0")/.."
ROOT=$PWD
declare -A IMG=( [debian11]=docker.io/library/debian:11 [debian12]=docker.io/library/debian:12 [debian13]=docker.io/library/debian:13
  [ubuntu22]=docker.io/library/ubuntu:22.04 [ubuntu24]=docker.io/library/ubuntu:24.04 [alma8]=docker.io/library/almalinux:8
  [alma9]=docker.io/library/almalinux:9 [fedora43]=registry.fedoraproject.org/fedora:43 [fedora45]=registry.fedoraproject.org/fedora:45
  [tumbleweed]=registry.opensuse.org/opensuse/tumbleweed:latest [arch]=docker.io/library/archlinux:latest )
declare -A FAM=( [debian11]=deb [debian12]=deb [debian13]=deb [ubuntu22]=deb [ubuntu24]=deb [alma8]=rpm [alma9]=rpm
  [fedora43]=rpm [fedora45]=rpm [tumbleweed]=suse [arch]=arch )
ALL="debian11 debian12 debian13 ubuntu22 ubuntu24 alma8 alma9 fedora43 fedora45 tumbleweed arch"
{ [ $# -eq 0 ] || [ "$1" = all ]; } && set -- $ALL
T=/tmp/ed-distros; mkdir -p $T
cat > $T/inside.sh <<'EOS'
#!/bin/sh
q() { "$@" >/tmp/pm.log 2>&1 || { tail -n 8 /tmp/pm.log; return 1; }; }
case "$FAMILY" in
  deb) export DEBIAN_FRONTEND=noninteractive
    [ "$DISTRO" = debian11 ] && { rm -f /etc/apt/sources.list.d/debian.sources; echo "deb http://deb.debian.org/debian bullseye main" > /etc/apt/sources.list; }
    q apt-get update && q apt-get install -y --no-install-recommends xvfb xauth libgl1-mesa-dri libxcursor1 libxinerama1 libxrandr2 libxi6 libfontconfig1 fonts-dejavu-core ;;
  rpm) q dnf install -y xorg-x11-server-Xvfb mesa-dri-drivers mesa-libGL libXcursor libXinerama libXrandr libXi fontconfig ;;
  suse) q zypper -n --gpg-auto-import-keys in --no-recommends xorg-x11-server-Xvfb Mesa-dri Mesa-libGL1 libXcursor1 libXinerama1 libXrandr2 libXi6 fontconfig ;;
  arch) q pacman -Sy --noconfirm xorg-server-xvfb mesa libxcursor libxinerama libxrandr libxi fontconfig ;;
esac
echo "### glibc $(ldd --version | head -n1)"
Xvfb :99 -screen 0 1280x720x24 -nolisten tcp >/tmp/xvfb.log 2>&1 &
sleep 2
export DISPLAY=:99 HOME=/tmp/home XDG_DATA_HOME=/tmp/data ED_WINDOWED=1 ED_GOD=1 ED_AUTOSTART=solo ED_SHOT_AT=30 ED_SHOT_OUT=/out/$DISTRO.png ED_PRESET=1
mkdir -p $HOME
timeout 240 /game/EndlessDead.x86_64 --audio-driver Dummy --display-driver x11 --rendering-driver opengl3 --resolution 1280x720 2>&1 | grep -E "OpenGL API|SHOT|SCRIPT ERROR|Could not|GLIBC|error while loading" | head -6
echo "### exit $?"
EOS
chmod +x $T/inside.sh
for d in "$@"; do
  echo "== $d"
  podman run --rm -e DISTRO=$d -e FAMILY=${FAM[$d]} -v $ROOT/build/linux:/game:ro,Z -v $T:/out:Z -v $T/inside.sh:/inside.sh:ro,Z ${IMG[$d]} sh /inside.sh > $T/$d.log 2>&1
  grep -E "###|SHOT|OpenGL|ERROR|Could not|GLIBC" $T/$d.log | head -8
done
