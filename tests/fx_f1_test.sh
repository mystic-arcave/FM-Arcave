#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Stage F1, the room and machine fixes Ben decided on 2026-12-03 (fm-1 arcave/room-fixes-plan/PLAN.md). Pixel-free: the
# game's own lines. One part per item:
#   1  CLEAR ALL SLOTS and ROOM AS NEW at the pool: a tap and an early let-go do nothing, PLAY held 3 s does it
cd "$(dirname "$0")/.." && mkdir -p build/host/f1 || exit 1
say() { echo "FAIL fx_f1: $1"; exit 1; }
H=build/host/f1
has() { grep -q "$2" "$H/$1.log" || say "$3"; }
hasnt() { ! grep -q "$2" "$H/$1.log" || say "$3"; }
cnt() { [ "$(grep -c "$2" "$H/$1.log")" = "$3" ] || say "$4"; }

# 1. hold to confirm
tests/run_arcave.sh f1hold 4 11 > $H/hold.log 2>&1 || say "the hold run failed"
cnt hold 'pool: CLEAR ALL SLOTS, PLAY let go after' 2 "a tap and a 1 s hold on CLEAR ALL SLOTS were not both refused"
cnt hold 'pool: CLEAR ALL SLOTS, PLAY held 3 s: done' 1 "CLEAR ALL SLOTS did not act once on PLAY held 3 s"
cnt hold 'pool: ROOM AS NEW, PLAY let go after' 1 "a tap on ROOM AS NEW was not refused"
cnt hold 'pool: ROOM AS NEW, PLAY held 3 s: done' 1 "ROOM AS NEW did not act once on PLAY held 3 s"
awk '/PLAY let go after/ && /CLEAR/ {n++} /CLEAR ALL SLOTS, PLAY held 3 s: done/ && n < 2 {bad=1} END {exit bad}' $H/hold.log || say "CLEAR ALL SLOTS acted before it was held"
echo "ok   fx_f1: (1) the pool's CLEAR ALL SLOTS and ROOM AS NEW act only on PLAY held 3 s"
