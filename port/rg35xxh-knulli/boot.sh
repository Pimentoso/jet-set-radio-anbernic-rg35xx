#!/bin/bash
# Run the SDL2 development or validation build in a disposable ARM64 container.
set -euo pipefail
cd "$(dirname "$0")/../.."
out="$PWD/build/rg35xxh-knulli"
disc=$(cd "${JSR_DISC_DIR:-gamedata}" && pwd)
shopt -s nullglob nocaseglob
discs=("$disc"/*.gdi)
if (( ${#discs[@]} != 1 )); then
    echo "Expected exactly one GDI in $disc" >&2
    exit 2
fi
engine=jsr-knulli
if [[ ${1:-} == --validate ]]; then
    engine=jsr-device-validate
    shift
fi
test -x "$out/$engine"
capture=$(mktemp -d "$out/run.XXXXXX")
echo "Captures in $capture"
docker run --init --rm --platform linux/arm64 --user "$(id -u):$(id -g)" \
    -v "$disc:/disc:ro" -v "$out/$engine:/work/game:ro" -v "$capture:/capture" \
    -e "GDI=/disc/${discs[0]##*/}" -e HOME=/tmp -e SDL_AUDIODRIVER=dummy \
    -e SDL_VIDEODRIVER=x11 -e EGL_PLATFORM=x11 -e LIBGL_ALWAYS_SOFTWARE=1 \
    jsr-knulli-xvfb xvfb-run -a -s "-screen 0 640x480x24 -nolisten tcp" \
    ./game --vmu /tmp/vmu --seconds 45 "$@"
