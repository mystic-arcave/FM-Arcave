#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# SLING BELLS' cabinet film (docs/reports/slingbells/cabinet/cabinet.mp4): the game on this computer (tests/host.c, as
# tests/run_arcave.sh builds it, SLING BELLS loaded on the first ledge, Rock beside it in the cave), first before the
# jukebox is mended (tests/scripts/slingcabdark.txt), then after (slingcabfilm.txt: fifteen seconds), a frame every 40 ms and the sound
# of the same runs, the caption on top (film.py), joined with macOS's own AVFoundation (../make_mp4.swift; no ffmpeg).
# macOS only: cc, swiftc, afconvert; PYTHON a python3 with Pillow.
#   sh docs/reports/slingbells/cabinet/film.sh      (from anywhere; the frames go to build/scratch/slingcabfilm)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
PY="${PYTHON:-python3}"
O="$ROOT/build/scratch/slingcabfilm"
rm -rf "$O"; mkdir -p "$O/dark" "$O/lit" "$O/png"
for part in dark lit; do
    story=4; script=slingcabfilm; [ $part = dark ] && story=3 && script=slingcabdark
    ( cd "$ROOT" && cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_TEST_STORY=$story -DAC_TEST_SCENE=9 -DAC_TEST_X=722 -DAC_TEST_Y=316 \
        -DAC_TEST_MOD=1 -DAC_TEST_MSB=1 -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$O/$part/host" firmware/src/fm_arcave.c )
    "$O/$part/host" "$O/$part/f" "$ROOT/tests/scripts/$script.txt" 25 > "$O/$part/run.txt"
    grep 'cabinet' "$O/$part/run.txt" || true
done
"$PY" "$HERE/film.py" "$O/png" "$O/dark" "$O/lit" 25
"$PY" - "$O" <<'PY'
import sys, wave
o = sys.argv[1]
with wave.open(o + "/dark/f.wav") as a, wave.open(o + "/lit/f.wav") as b, wave.open(o + "/f.wav", "wb") as w:
    w.setparams(a.getparams()); w.writeframes(a.readframes(a.getnframes())); w.writeframes(b.readframes(b.getnframes()))
PY
afconvert -f m4af -d aac -b 128000 "$O/f.wav" "$O/sound.m4a"
swiftc -O -o "$O/make_mp4" "$HERE/../make_mp4.swift" 2>/dev/null
"$O/make_mp4" "$O/png" 25 "$O/sound.m4a" "$HERE/cabinet.mp4"
