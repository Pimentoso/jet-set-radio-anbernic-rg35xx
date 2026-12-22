#!/bin/bash
# Run after compile_game.py and the probe image build.
set -euo pipefail
cd "$(dirname "$0")/../.."
out=build/rg35xxh-knulli
src=port/rg35xxh-knulli
cc="$(brew --prefix llvm@18)/bin/clang"
"$cc" --target=arm64_32-apple-watchos -O1 -S -emit-llvm "$src/abi_guest.c" -o "$out/abi.ll"
"$out/lower" "$out/abi.ll" "$out/library.txt" "$out/data.txt" "$out/target.ll" |
    "$cc" --target=aarch64-linux-gnu -O2 -x ir -c - -o "$out/abi.o"
docker run --rm --platform linux/arm64 --user "$(id -u):$(id -g)" \
    -v "$PWD/port:/work/port:ro" -v "$PWD/decomp/port:/work/decomp/port:ro" -v "$PWD/$out:/work/out" jsr-knulli-probe sh -ec '
    src=port/rg35xxh-knulli
    set -- -O2 -DPORT_ASPECT_W=4 -DPORT_ASPECT_H=3 -DPORT_NAME=\"probe\" -DPORT_TITLE=\"probe\"
    cc "$@" -ffunction-sections -fdata-sections -Dmain=runner_main -c port/runtime/runner.c -o out/abi_runner.o
    cc "$@" -DCHECK_GUEST_ABI "$src/memory.c" "$src/abi_host.c" out/abi.o out/abi_runner.o \
        out/obj/FUN_8c013c10.o -Wl,--gc-sections -o out/abi_test
    file out/abi_test
    out/abi_test
'
