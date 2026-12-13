#!/bin/bash
set -eu
s=raylib-5.5/src
x86_64-w64-mingw32-gcc-posix -O2 -static -mwindows -Wl,--no-insert-timestamp -I$s -I$s/external/glfw/include -DPLATFORM_DESKTOP -DGRAPHICS_API_OPENGL_33 game.c $s/{rcore,rglfw,rtextures,rshapes,rtext,rmodels,utils,raudio}.c -lwinmm -lgdi32 -lopengl32 -luser32 -o Rift.exe
