#!/bin/sh
# From the container's /work, with port mounted read-only and out writable.
set -eu
uname -m
test "$(uname -m)" = aarch64
src=port/rg35xxh-knulli
cc -std=c11 -O2 -Wall -Wextra -Werror "$src/triangle.c" -o out/triangle $(pkg-config --cflags --libs sdl3 glesv2)
file out/triangle
readelf -h -l -d -V out/triangle
SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy EGL_PLATFORM=surfaceless \
    LIBGL_ALWAYS_SOFTWARE=1 out/triangle
cc -std=c11 -O2 -Wall -Wextra -Werror -DPORT_ASPECT_W=4 -DPORT_ASPECT_H=3 \
    '-DPORT_NAME="probe"' '-DPORT_TITLE="probe"' "$src/memory.c" -o out/memory
out/memory
cc -O2 -DPORT_ASPECT_W=4 -DPORT_ASPECT_H=3 '-DPORT_NAME="probe"' '-DPORT_TITLE="probe"' \
    -c port/runtime/runner.c -o out/runner.o
file out/runner.o
cc -std=gnu11 -O2 -DPORT_GLES -DPORT_ASPECT_W=4 -DPORT_ASPECT_H=3 \
    '-DPORT_NAME="probe"' '-DPORT_TITLE="probe"' "$src/triangle.c" port/runtime/draw.c \
    port/runtime/render.c -o out/renderer $(pkg-config --cflags --libs sdl3 glesv2) -lm
SDL_VIDEO_DRIVER=offscreen SDL_AUDIO_DRIVER=dummy EGL_PLATFORM=surfaceless \
    LIBGL_ALWAYS_SOFTWARE=1 out/renderer
