#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music room through ARCAVE and through MUTABLE, one after the other, filmed on this computer with the game's own
# sound and the FM-1's panel under the screen, the caption on top (macOS only: swiftc, afconvert). The host build plays
# film-mutable.txt in the music room (story 4, scene 11). The way of docs/room-advanced/film on branch room/advanced.
#   docs/mutable/film/film.sh   -> docs/mutable/film/mutable.mp4, mutable-1.png, mutable-2.png
#   OUT=/some/dir  where the build and the frames go (default: a new temporary folder; KEEP=1 keeps it)
#   PYTHON=/path/to/python3 with Pillow     FPS=20     EU=the folder of the euclid previews' make_gifs.py (its panel)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
EU="${EU:-$ROOT/../FM-ARCAVE/docs/music-room-proposals/euclid/proto}"
FPS="${FPS:-20}"
PY="${PYTHON:-python3}"
[ -f "$EU/make_gifs.py" ] || { echo "no make_gifs.py in $EU (set EU=)"; exit 1; }
if [ -z "$OUT" ]; then OUT="$(mktemp -d "${TMPDIR:-/tmp}/mutable-film.XXXXXX")"; MADE=1; fi
mkdir -p "$OUT"
[ -x "$OUT/make_mp4" ] && [ "$OUT/make_mp4" -nt "$HERE/make_mp4.swift" ] || swiftc -O -o "$OUT/make_mp4" "$HERE/make_mp4.swift" 2>/dev/null
N=mutable
( cd "$ROOT" && c++ -O2 -std=c++11 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffp-contract=off -DTEST -w \
    -Ifirmware/mutable/compat -Ifirmware/mutable/third_party -Ifirmware/mutable -c firmware/mutable/mv_unity.cpp -o "$OUT/mv.o" &&
  cc -O2 -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable -Wno-empty-body -DDINGHY_HOST \
    '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_TEST_STORY=4 -DAC_TEST_SCENE=11 \
    -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$OUT/$N.bin" firmware/src/fm_arcave.c "$OUT/mv.o" )
rm -rf "$OUT/$N"; mkdir -p "$OUT/$N"
"$OUT/$N.bin" "$OUT/$N/f" "$HERE/film-$N.txt" "$FPS" > "$OUT/$N/run.txt" || true
grep -E 'sound engine|room setting' "$OUT/$N/run.txt" > "$HERE/trace-$N.txt" || true
"$PY" "$HERE/make_film.py" "$N" "$OUT/$N" "$HERE/film-$N.txt" "$OUT" "$FPS" "$ROOT/web/emu/panel.js" "$EU/make_gifs.py"
for i in 1 2; do [ -f "$OUT/$N-$i.png" ] && cp "$OUT/$N-$i.png" "$HERE/$N-$i.png"; done
afconvert -f m4af -d aac -b 160000 "$OUT/$N/loud.wav" "$OUT/$N/sound.m4a"
"$OUT/make_mp4" "$OUT/$N/png" "$FPS" "$OUT/$N/sound.m4a" "$HERE/$N.mp4"
if [ -n "$MADE" ] && [ -z "$KEEP" ]; then rm -rf "$OUT"; else echo "kept: $OUT"; fi
