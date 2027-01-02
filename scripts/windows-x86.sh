#!/bin/bash
set -e
export ZIG_GLOBAL_CACHE_DIR=$PWD/.tools/zc ZIG_LOCAL_CACHE_DIR=$PWD/.tools/zl
z=${ZIG:-zig}
r=vendor/raylib-5.5/src
mkdir -p .tools/w bin
cp -r assets bin/
for f in rcore rglfw rshapes rtextures rtext rmodels utils; do
 nice "$z" cc -target x86-windows-gnu -O2 -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_21 -I$r/external/glfw/include -c $r/$f.c -o .tools/w/$f.o
done
nice "$z" c++ -target x86-windows-gnu -std=c++17 -O2 -I$r src/*.cpp .tools/w/*.o -lurlmon -lws2_32 -liphlpapi -lwinmm -lgdi32 -lopengl32 -luser32 -lshell32 -Wl,--subsystem,windows -s -o bin/EndlessDead.exe
