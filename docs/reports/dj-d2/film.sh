#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# DOUBLE JUMP v2's film (docs/reports/dj-d2/double-jump-v2.mp4) and its four stills: the game on this computer
# (tests/host.c, as tests/run_arcave.sh builds it, DJ=2 on CRYSTAL ROAD's title) playing tests/scripts/djfilm2.txt, a
# frame every 40 ms and the sound of the same run, joined with macOS's own AVFoundation (make_mp4.swift, from the MOTH
# LANTERN film; no ffmpeg). macOS only: cc, swiftc, afconvert; PYTHON a python3 with Pillow.
#   sh docs/reports/dj-d2/film.sh          (from anywhere; the frames go to build/scratch/djfilm)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
PY="${PYTHON:-python3}"
O="$ROOT/build/scratch/djfilm"
rm -rf "$O"; mkdir -p "$O"
( cd "$ROOT" && cc -O2 -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable -Wno-empty-body -DDINGHY_HOST \
    '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_TEST_STORY=4 -DAC_TEST_SCENE=3 -DAC_TEST_DJ=2 \
    -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$O/host" firmware/src/fm_arcave.c )
"$O/host" "$O/f" "$ROOT/tests/scripts/djfilm2.txt" 25 > "$O/run.txt"
grep 'double jump' "$O/run.txt"
# the stills: the cue, halfway through the charge, the burst, the banner (ms of the run)
"$PY" "$HERE/film.py" "$O" "$HERE" 3000 9700 10900 14000
afconvert -f m4af -d aac -b 192000 "$O/f.wav" "$O/sound.m4a"
swiftc -O -o "$O/make_mp4" "$HERE/make_mp4.swift"
"$O/make_mp4" "$O/png" 25 "$O/sound.m4a" "$HERE/double-jump-v2.mp4"
