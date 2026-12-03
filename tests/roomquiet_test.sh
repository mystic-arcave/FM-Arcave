#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# A quieter room and the status strip (R2, Ben 2026-12-03: ac_hall.h rm_going / rm_quiet_in, ac_room.h rm_status).
# ROOMQUIET=1 gives the host build the rule the FM-1 and the browser have (without it the room tests meet all four
# playing, as before R2). Pixel-free: the game's own lines ("room comes in", "strip").
#   a new save: only ROOTS (by the door) plays; the strip in the room, in ROOTS and at the pool says so
#   at the pool: GEODE started (the room is set going), RACK muted, SEAM solo: the strip shows SILENT SILENT MUTED SOLO
#   that save comes back as left (GEODE playing, RACK and SEAM stopped, the mute and the solo), inside GEODE too
#   a new save kept without anything started or stopped comes back quiet (never set going)
#   0.30's saves load: one with a room in it (tests/fixtures/save-0.30-room-lessons-off.bin) and Ben's kind with none
#   (tests/fixtures/save-0.30-bloom.bin): both come in quiet
#   the Hat's first visit over the quiet room: his tour goes in on ROOTS and leaves only ROOTS playing
#   without ROOMQUIET: the room as before (all four), so the other room tests are unchanged
cd "$(dirname "$0")/.." && mkdir -p build/host/rq || exit 1
say() { echo "FAIL roomquiet: $1"; exit 1; }
H=build/host/rq
has() { grep -q "$2" "$H/$1.log" || say "$3"; }
rm -f $H/q1.bin $H/q3.bin
ROOMQUIET=1 SAVEOUT="$PWD/$H/q1.bin" tests/run_arcave.sh roomquiet 4 11 > $H/q1.log 2>&1 || say "the first run failed"
has q1 'room comes in quiet (new): run 1 0 0 0' "a new save did not come in with only ROOTS playing"
has q1 'strip the room: PLAYING STOPPED STOPPED STOPPED' "the room's strip did not show ROOTS alone playing"
has q1 'strip in ROOTS: PLAYING STOPPED STOPPED STOPPED' "the strip inside ROOTS was not drawn"
has q1 'strip the pool: PLAYING STOPPED STOPPED STOPPED' "the pool's strip was not drawn"
has q1 'room set going' "starting GEODE did not set the room going"
has q1 'strip the pool: PLAYING PLAYING STOPPED STOPPED' "the strip did not show GEODE started"
has q1 'strip the pool: PLAYING PLAYING MUTED STOPPED' "the strip did not show RACK muted"
has q1 'strip the pool: SILENT SILENT MUTED SOLO' "the strip did not show SEAM solo (and the rest not heard)"
[ "$(grep -c 'room set going' $H/q1.log)" = 1 ] || say "the room was set going more than once"
[ -s $H/q1.bin ] || say "the first run left no save"
ROOMQUIET=1 SAVEIN="$PWD/$H/q1.bin" tests/run_arcave.sh roomquiet2 4 11 > $H/q2.log 2>&1 || say "the run from that save failed"
has q2 'room comes in as left: run 1 1 0 0' "a room set going did not come back as left"
has q2 'strip the room: SILENT SILENT MUTED SOLO' "the mute and the solo did not come back"
has q2 'strip in GEODE: SILENT SILENT MUTED SOLO' "the strip inside GEODE was not drawn"
ROOMQUIET=1 SAVEOUT="$PWD/$H/q3.bin" tests/run_arcave.sh roomquiet3 4 11 > $H/q3.log 2>&1 || say "the save-only run failed"
ROOMQUIET=1 SAVEIN="$PWD/$H/q3.bin" AS=roomquiet4 tests/run_arcave.sh roomquiet2 4 11 > $H/q4.log 2>&1 || say "the run from the untouched save failed"
has q4 'room comes in quiet (never set going): run 1 0 0 0' "a kept room never set going did not come back quiet"
ROOMQUIET=1 SAVEIN="$PWD/tests/fixtures/save-0.30-room-lessons-off.bin" AS=roomquiet030r tests/run_arcave.sh roomquiet2 4 11 > $H/q030r.log 2>&1 || say "0.30's save with a room did not run"
has q030r 'room comes in quiet (never set going): run 1 0 0 0' "0.30's room did not come in quiet"
ROOMQUIET=1 SAVEIN="$PWD/tests/fixtures/save-0.30-bloom.bin" AS=roomquiet030 tests/run_arcave.sh roomquiet2 4 11 > $H/q030.log 2>&1 || say "0.30's save did not run"
has q030 'room comes in quiet (new): run 1 0 0 0' "0.30's save (no room) did not come in quiet"
ROOMQUIET=1 ROOMHAT=1 AS=roomquiethat tests/run_arcave.sh roomhat 4 11 > $H/qhat.log 2>&1 || say "the Hat's walk over a quiet room failed"
has qhat 'the Hat drifts in' "the Hat did not come over the quiet room"
has qhat 'the Hat: landed in ROOTS' "THE INSTRUMENTS did not go in on ROOTS"
has qhat 'the Hat floats off; instruments running 1000' "the Hat's tour did not leave only ROOTS playing"
SAVEIN="$PWD/$H/q3.bin" AS=roomquietold tests/run_arcave.sh roomquiet2 4 11 > $H/qold.log 2>&1 || say "the run without ROOMQUIET failed"
has qold 'room comes in as before R2: run 1 1 1 1' "without ROOMQUIET the room did not come in as the other tests know it"
echo "ok   roomquiet: a new room plays ROOTS alone, set going it comes back as left, 0.30's saves come in quiet, the strip shows playing, stopped, muted, solo, silent in the room, in an instrument and at the pool"
