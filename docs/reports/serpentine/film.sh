#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# SERPENTINE's film (docs/reports/serpentine/serpentine.mp4) and its stills: the game on this computer (tests/host.c,
# as tests/run_arcave.sh builds it, SERPENTINE loaded on the first ledge, Rock in the cave beside its cabinet, the game
# steering itself in ROCK) playing
# tests/scripts/serpfilm.txt, a frame every 40 ms and the sound of the same run, joined with macOS's own AVFoundation
# (make_mp4.swift; no ffmpeg). macOS only: cc, swiftc, afconvert; PYTHON a python3 with Pillow.
#   sh docs/reports/serpentine/film.sh          (from anywhere; the frames go to build/scratch/serpfilm)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
PY="${PYTHON:-python3}"
O="$ROOT/build/scratch/serpfilm"
rm -rf "$O"; mkdir -p "$O"
( cd "$ROOT" && cc -O2 -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable -Wno-empty-body -DDINGHY_HOST \
    '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_TEST_STORY=4 -DAC_TEST_SCENE=9 -DAC_TEST_X=736 -DAC_TEST_Y=316 -DAC_TEST_MOD=1 -DAC_TEST_MSN=1 -DAC_TEST_SNPLAY=3 -DAC_TEST_SNMODE=1 \
    -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$O/host" firmware/src/fm_arcave.c )
"$O/host" "$O/f" "$ROOT/tests/scripts/serpfilm.txt" 25 > "$O/run.txt"
grep 'serpentine' "$O/run.txt" | grep -v 'note \|turns\|lights' || true
"$PY" "$HERE/film.py" "$O" "$HERE" 25 "$@"
afconvert -f m4af -d aac -b 128000 "$O/f.wav" "$O/sound.m4a"
swiftc -O -o "$O/make_mp4" "$HERE/make_mp4.swift"
"$O/make_mp4" "$O/png" 25 "$O/sound.m4a" "$HERE/serpentine.mp4"
