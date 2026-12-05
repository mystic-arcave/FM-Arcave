#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# A film of the winter skin (docs/WINTER.md): the game on this computer (tests/host.c) playing a script, a frame every
# 40 ms and the sound of the same run, joined with macOS's own AVFoundation (docs/reports/serpentine/make_mp4.swift and
# film.py; no ffmpeg). macOS only: cc, swiftc, afconvert; PYTHON a python3 with Pillow.
#   tools/winter_film.sh OUT.mp4 SCRIPT [-DDEFINE ...]      SCRIPT: a name in tests/scripts (without .txt)
# e.g. tools/winter_film.sh build/winter-preview/cave.mp4 lit -DAC_TEST_STORY=4 -DAC_TEST_LOOK=1
set -e
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PY="${PYTHON:-python3}"
OUT="$1"; S="$2"; shift 2
case "$OUT" in /*) ;; *) OUT="$ROOT/$OUT";; esac
O="$ROOT/build/scratch/film-$S-$$"
rm -rf "$O"; mkdir -p "$O" "$(dirname "$OUT")"
( cd "$ROOT" && cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' "$@" -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$O/host" firmware/src/fm_arcave.c )
"$O/host" "$O/f" "$ROOT/tests/scripts/$S.txt" 25 > "$O/run.txt"
"$PY" "$ROOT/docs/reports/serpentine/film.py" "$O" "$O" 25 > /dev/null
afconvert -f m4af -d aac -b 128000 "$O/f.wav" "$O/sound.m4a"
[ -x "$ROOT/build/scratch/make_mp4" ] || swiftc -O -o "$ROOT/build/scratch/make_mp4" "$ROOT/docs/reports/serpentine/make_mp4.swift"
"$ROOT/build/scratch/make_mp4" "$O/png" 25 "$O/sound.m4a" "$OUT"
rm -rf "$O"
echo "film: $OUT ($(wc -c < "$OUT" | tr -d ' ') B)"
