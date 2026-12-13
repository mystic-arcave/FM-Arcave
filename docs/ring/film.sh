#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# THE RING's film (docs/ring/ring.mp4): the play of tests/ring_test.mjs (a browser build as the FM-1, another as the
# page's game, the page's remote.js between them) written out, the game on the computer beside the FM-1's own screen,
# with the game's sound; joined with macOS's own AVFoundation (make_mp4.swift; no ffmpeg). macOS only: node, swiftc,
# afconvert; PYTHON a python3 with Pillow; build/emu built (web/emu/build.sh).
#   sh docs/ring/film.sh [NAME=FRAME ...]     (the frames go to build/scratch/ringfilm; stills to docs/ring)
# LOOK=waves for THE WAVES (the default build) -> docs/ring/waves.mp4, waves-NAME.png; THE RING: RING_WASM a build with EMU_DEFS=-DFMV_RING=1
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
PY="${PYTHON:-python3}"
O="$ROOT/build/scratch/ringfilm"
rm -rf "$O"; mkdir -p "$O"
( cd "$ROOT" && node tests/ring_test.mjs film "$O" )
"$PY" "$HERE/film.py" "$O" "$HERE" "$@"
afconvert -f m4af -d aac -b 128000 "$O/sound.wav" "$O/sound.m4a"
swiftc -O -o "$O/make_mp4" "$HERE/make_mp4.swift"
"$O/make_mp4" "$O/png" 25 "$O/sound.m4a" "$HERE/${LOOK:-ring}.mp4"
