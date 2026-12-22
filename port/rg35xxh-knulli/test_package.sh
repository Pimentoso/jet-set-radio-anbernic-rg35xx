#!/bin/bash
# Test the actual ZIP offline with the owner's unmodified disc mounted read-only.
set -euo pipefail
cd "$(dirname "$0")/../.."
out="$PWD/build/rg35xxh-knulli"
zip="$out/jet-set-radio-knulli.zip"
work=$(mktemp -d "$out/package.XXXXXX")
cleanup() {
    python3 -c 'import shutil, sys; shutil.rmtree(sys.argv[1])' "$work"
}
trap cleanup EXIT
unzip -qt "$zip"
unzip -qo "$zip" -d "$work"
app="$work/jetsetradio"
test -x "$work/Jet Set Radio.sh" && test -x "$app/jsr-knulli"
mkdir "$app/vmu"
echo test-save > "$app/vmu/marker"
unzip -qo "$zip" -d "$work"
grep -qx test-save "$app/vmu/marker"
echo 'Save preserved across update'
docker run --rm --platform linux/arm64 --user "$(id -u):$(id -g)" \
    -v "$PWD/port:/port:ro" -v "$PWD/decomp/port:/decomp/port:ro" -v "$work:/test ports" -v "${1:-$PWD/gamedata}:/disc:ro" \
    -e SDL_VIDEODRIVER=x11 -e SDL_AUDIODRIVER=dummy -e EGL_PLATFORM=x11 \
    -e LIBGL_ALWAYS_SOFTWARE=1 jsr-knulli-xvfb bash -euc '
cd "/test ports/jetsetradio"
launch="../Jet Set Radio.sh"
reject() {
    local rc=0
    local output
    output=$(timeout 6 "$launch" 2>&1) || rc=$?
    test "$rc" = 2
    grep -F "$1" <<<"$output"
}
reject "Expected one"
touch one.gdi two.GDI
reject "Found 2"
rm one.gdi two.GDI
printf "3\n1 0 4 2352 \"missing.bin\" 0\n" > test.gdi
reject "incorrect size for track 1"
printf "3\n1 0 4 2352 \"../outside.bin\" 0\n" > test.gdi
reject "Expected Jet Set Radio Europe"
rm test.gdi
# Use sparse tracks for a bad revision.
printf "3\n1 0 4 2352 a.bin 0\n2 6835 0 2352 b.bin 0\n3 45000 4 2352 c.bin 0\n" > fake.gdi
truncate -s 16075920 a.bin
truncate -s 14347200 b.bin
truncate -s 1185760800 c.bin
reject "Wrong or damaged JET_PAL.BIN"
rm fake.gdi a.bin b.bin c.bin
# The descriptor and tracks appear in the game directory under their own names.
shopt -s nocaseglob
cp /disc/*.gdi "My game.GDI"
cp /disc/*.bin .
touch ._MyGame.gdi
chmod -x jsr-knulli
export DISPLAY=:99
Xvfb :99 -screen 0 640x480x24 -nolisten tcp -fbdir /tmp &
sleep 1
rc=0
export PORT_DEBUG_AUDIO=1 PORT_BOOT_LOG=1 PORT_PROFILE="$PWD/profile" PORT_DUMP_TEX="$PWD"
export MESA_SHADER_CACHE_DISABLE=true
find . -print | sort > ../before
cc -shared -fPIC -O2 -I/port/runtime -DPORT_ASPECT_W=4 -DPORT_ASPECT_H=3 \
    -DPORT_NAME=\"test\" -DPORT_TITLE=\"test\" /port/rg35xxh-knulli/test_comic.c -o /tmp/comic.so
# Sample the virtual display through the static splash screens and into the intro.
timeout -k 2 48 env LD_PRELOAD=/tmp/comic.so "$launch" > ../output 2>&1 &
pid=$!
for i in {1..11}; do
    sleep 4
    sha256sum /tmp/Xvfb_screen0 >> ../frames
done
wait "$pid" || rc=$?
cat ../output
test "$rc" = 124
test ! -s ../output
test -f /tmp/comic-ok
echo "New Game comic texture matches disc data"
distinct=$(sort -u ../frames | wc -l)
echo "$distinct different frames on the virtual display"
test "$distinct" -ge 3
find . -print | sort | diff -u ../before -
grep -qx test-save vmu/marker
echo "Packaged game booted directly from disc"
'
