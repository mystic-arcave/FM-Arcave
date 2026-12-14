#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# SLING BELLS' film (docs/reports/slingbells/slingbells.mp4) and its stills: the game on this computer (tests/host.c,
# as tests/run_arcave.sh builds it, SLING BELLS loaded on the first ledge, Rock in the cave beside its cabinet, the
# game aiming for itself, PEBBLE and then ROCK) playing tests/scripts/slingfilm.txt, a frame every 40 ms and the sound of the same
# run, joined with macOS's own AVFoundation (make_mp4.swift; no ffmpeg). macOS only: cc, swiftc, afconvert; PYTHON a
# python3 with Pillow.
#   sh docs/reports/slingbells/film.sh [NAME=MS ...]    (from anywhere; the frames go to build/scratch/slingfilm;
#                                                        NAME=MS keeps the frame at MS as slingbells-NAME.png)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
PY="${PYTHON:-python3}"
O="$ROOT/build/scratch/slingfilm"
rm -rf "$O"; mkdir -p "$O"
( cd "$ROOT" && cc -O2 -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable -Wno-empty-body -DDINGHY_HOST \
    '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_TEST_STORY=4 -DAC_TEST_SCENE=9 -DAC_TEST_X=736 -DAC_TEST_Y=316 -DAC_TEST_MOD=1 -DAC_TEST_MSB=1 -DAC_TEST_SBPLAY=3 \
    -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$O/host" firmware/src/fm_arcave.c )
"$O/host" "$O/f" "$ROOT/tests/scripts/slingfilm.txt" 25 > "$O/run.txt"
grep 'sling bells\|machine 3' "$O/run.txt" | grep -v 'pulled to\|knocks' || true
"$PY" "$HERE/film.py" "$O" "$HERE" 25 "$@"
afconvert -f m4af -d aac -b 128000 "$O/f.wav" "$O/sound.m4a"
swiftc -O -o "$O/make_mp4" "$HERE/make_mp4.swift"
"$O/make_mp4" "$O/png" 25 "$O/sound.m4a" "$HERE/slingbells.mp4"
