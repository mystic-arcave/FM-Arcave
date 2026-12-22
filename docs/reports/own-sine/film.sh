#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The old/new sine film (docs/reports/own-sine/old-new-sine.mp4) and the WAV pairs beside it: render.sh played from
# the branch's starting commit (git archive, OLD) and from this tree, then film.py, afconvert and AVFoundation
# (dj-d2/make_mp4.swift; no ffmpeg). macOS only: cc, swiftc, afconvert; PYTHON a python3 with Pillow.
#   sh docs/reports/own-sine/film.sh [OLDCOMMIT]       (default bb46efc; everything goes to build/scratch-sine/film)
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../.." && pwd)"
PY="${PYTHON:-python3}"
O="$ROOT/build/scratch-sine/film"
mkdir -p "$O/old"
[ -d "$O/old/firmware" ] || { git -C "$ROOT" archive "${1:-bb46efc}" firmware tests | tar -x -C "$O/old"; }
[ -f "$O/wav-old/roll.wav" ] || sh "$HERE/render.sh" "$O/old" "$O/wav-old"
[ -f "$O/wav-new/roll.wav" ] || sh "$HERE/render.sh" "$ROOT" "$O/wav-new"
"$PY" "$HERE/film.py" "$O/wav-old" "$O/wav-new" "$HERE/segments.txt" "$O" "$HERE/wav"
afconvert -f m4af -d aac -b 192000 "$O/film.wav" "$O/sound.m4a"
swiftc -O -o "$O/make_mp4" "$HERE/../dj-d2/make_mp4.swift"
"$O/make_mp4" "$O/png" 10 "$O/sound.m4a" "$HERE/old-new-sine.mp4"
