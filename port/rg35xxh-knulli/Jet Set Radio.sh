#!/bin/bash
set -eu
cd -- "$(dirname -- "$0")/jetsetradio"
umask 077
ulimit -c 0
export HOME="$PWD" TMPDIR="$PWD"
export XDG_CACHE_HOME="$PWD" XDG_CONFIG_HOME="$PWD" XDG_DATA_HOME="$PWD"

# Accept the previous test layout too. Ignore macOS resource forks.
shopt -s nullglob nocaseglob
discs=(*.gdi disc/*.gdi)
if (( ${#discs[@]} != 1 )); then
    echo >&2 "Expected one Europe PAL V1.002 .gdi and its three tracks in $PWD"
    echo >&2 "Found ${#discs[@]} GDI files. See README.md for help."
    exit 2
fi
export GDI="$PWD/${discs[0]}"
mkdir -p vmu
# Some extraction tools drop the executable bit.
chmod 755 ./jsr-knulli || [[ -x ./jsr-knulli ]]
exec ./jsr-knulli
