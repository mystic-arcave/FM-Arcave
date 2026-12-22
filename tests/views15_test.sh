#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# (2026-12-15) the music room's controls of that day, read from the log of tests/scripts/views15.txt:
#   1. SELECT on an instrument's screen goes round the four, both ways, never THE POOL
#   2. HOME: ALL FOUR, then THE POOL, then the room
#   3. the room starts on MUTABLE, with 24 slots
#   4. a room saved before has ROOTS' old WIND and LEAN, its ambers' too, turned into the one knob, once, and is on MUTABLE
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
H=build/host; fail=0
say() { echo "FAIL  views15: $*"; fail=1; }
AS=views15 ENGDEF=1 tests/run_arcave.sh views15 4 11 > $H/views15.log 2>&1 || say "the run"
got=$(sed -n 's/^.* ms  SELECT: //p' $H/views15.log | tr '\n' ',')
[ "$got" = "THE GEODE,MUSHROOM RACK,CRYSTAL SEAM,ROOTS,CRYSTAL SEAM," ] || say "SELECT went $got"
grep -q "ALL FOUR: open from CRYSTAL SEAM" $H/views15.log || say "HOME on an instrument is not ALL FOUR"
grep -q "ALL FOUR: closed, THE POOL" $H/views15.log || say "HOME in ALL FOUR is not THE POOL"
awk '/ALL FOUR: closed, THE POOL/ {p = 1} p && /strip the room/ {ok = 1} END {exit !ok}' $H/views15.log || say "HOME at THE POOL is not the room"
grep -q "sound engine MUTABLE, voice AUTO, 24 slots" $H/views15.log || say "the room does not start on MUTABLE with 24 slots"
ROOMR4=1 AS=views15-old ENGDEF=1 tests/run_arcave.sh views15 4 11 > $H/views15-old.log 2>&1 || say "the old room's run"
[ "$(grep -c "R4 room [0-2]: WIND 3 swing 2 HEIGHTS 1, the amber 1 swing 3, MUTABLE" $H/views15-old.log)" = 3 ] || { say "the old room"; grep "R4 room" $H/views15-old.log; }
[ $fail = 0 ] && echo "ok    views15: SELECT, HOME, the engine it starts on"
exit $fail
