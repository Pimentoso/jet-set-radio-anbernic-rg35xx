#!/bin/bash
# Cross-compiled game objects plus a native Linux runtime from the SDL probe image.
set -euo pipefail
cd "$(dirname "$0")/../.."
out=build/rg35xxh-knulli
mkdir -p "$out/host"
image=jsr-knulli-probe
sdl=-lSDL3
engine=jsr-engine
if [[ ${1:-} == --device ]]; then
    image=jsr-knulli-device
    sdl=-lSDL2
    engine=jsr-knulli
fi
container=(docker run --rm --platform linux/arm64 --user "$(id -u):$(id -g)"
    -v "$PWD/port:/work/port:ro" -v "$PWD/decomp/port:/work/decomp/port:ro" -v "$PWD/$out:/work/$out" "$image")
flags=(-O2 -std=gnu11 -fno-omit-frame-pointer -fno-strict-aliasing -ffp-contract=off
    -Iport/runtime -Iport/third_party/sa_numeric -DPORT_GLES -DPORT_ASPECT_W=4
    -DPORT_ASPECT_H=3 '-DPORT_NAME="jsr"' '-DPORT_TITLE="Jet Set Radio"')
if [[ $engine == jsr-knulli ]]; then
    flags+=(-DPORT_KNULLI -mcpu=cortex-a53)
    if [[ ${2:-} == --release ]]; then
        flags+=(-DPORT_KNULLI_RELEASE -ffunction-sections -fdata-sections)
    else
        "${container[@]}" cc "${flags[@]}" port/rg35xxh-knulli/triangle.c port/runtime/{draw,render}.c \
            -lSDL2 -lGLESv2 -lm -o "$out/check-gles"
    fi
fi
if [[ ${2:-} == --timing && $engine == jsr-knulli ]]; then
    flags+=(-DPORT_TIMING)
    engine=jsr-timing
fi
"${container[@]}" sh -ec '
    out=$1; engine=$2; shift 2
    numeric=port/third_party/sa_numeric
    case "$engine" in
        jsr-knulli|jsr-timing)
            cc "$@" "$numeric/sine.c" "$numeric/math.c" -o "$out/sine"
            "$out/sine" > "$out/sine.h"
            cc "$@" -O3 -I"$out" -c "$numeric/fast.c" -o "$out/host/math.o" ;;
        *) cc "$@" -c "$numeric/math.c" -o "$out/host/math.o" ;;
    esac
    for src in port/runtime/*.c; do
        cc "$@" -c "$src" -o "$out/host/$(basename "$src" .c).o"
    done
' sh "$out" "$engine" "${flags[@]}"
if [[ $image == jsr-knulli-device ]]; then
    flags+=(-O3 -frounding-math port/rg35xxh-knulli/transform.c -Wl,--wrap=sa_ftrv,--wrap=sa_fipr)
    "${container[@]}" sh -ec '
        out=$1; shift
        cc "$@" port/rg35xxh-knulli/transform_test.c "$out/host/math.o" -lm -o "$out/transform-test"
        "$out/transform-test"
    ' sh "$out" "${flags[@]}"
fi
if [[ ${1:-} == --validate || ${2:-} == --validate ]]; then
    if [[ $engine == jsr-knulli ]]; then engine=jsr-device-validate; else engine=jsr-validate; fi
    flags+=(port/rg35xxh-knulli/capture.c -Wl,--wrap=player_anim_update,--wrap=port_mix,--wrap=port_frame_end)
fi
if [[ ${2:-} == --release ]]; then flags+=(-Wl,--gc-sections -s); fi
python3 port/rg35xxh-knulli/engine.py
# Keep weak SDK routines private so shared libraries use their own libc.
echo '{ local: *; };' > "$out/private.map"
"${container[@]}" cc "${flags[@]}" "$out/dispatch.c" "$out"/host/*.o "@$out/objects.txt" \
    -Wl,--version-script="$out/private.map" "$sdl" -lGLESv2 -lm -pthread -o "$out/$engine.new"
mv "$out/$engine.new" "$out/$engine"
"${container[@]}" file "$out/$engine"
