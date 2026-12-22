#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The pool's knobs are named after what is in the four places (2026-12-08, Ben, with THE CASCADE loaded in ROOTS'
# place and MOTH LANTERN in MUSHROOM RACK's: "in the mixer it does say ROOTS"). tests/scripts/poolnames.txt chooses
# the dish in ALL FOUR and turns a knob: the strip's names as the room is, with THE CASCADE in the first place, and
# with MOTH LANTERN in the third.
cd "$(dirname "$0")/.."
H=build/host; bad=0
want() {   # want LOG "names"
    got=$(grep -m1 "the pool's knobs: " "$H/$1.log" | sed "s/.*the pool's knobs: //")
    [ "$got" = "$2" ] || { echo "FAIL poolnames ($1): the pool's knobs say '$got', not '$2'"; bad=1; }
}
tests/run_arcave.sh poolnames 4 11 > $H/poolnames.log 2>&1 || { echo "FAIL poolnames: the run"; exit 1; }
INS=1 INSID=24 AS=poolnames1 tests/run_arcave.sh poolnames 4 11 > $H/poolnames1.log 2>&1 || { echo "FAIL poolnames: the run with THE CASCADE"; exit 1; }
INS=3 INSID=25 AS=poolnames3 tests/run_arcave.sh poolnames 4 11 > $H/poolnames3.log 2>&1 || { echo "FAIL poolnames: the run with MOTH LANTERN"; exit 1; }
want poolnames "ROOTS, GEODE, RACK, SEAM"
want poolnames1 "CASCAD, GEODE, RACK, SEAM"
want poolnames3 "ROOTS, GEODE, MOTHS, SEAM"
[ $bad = 0 ] && echo "ok poolnames: the pool's knobs: ROOTS, GEODE, RACK, SEAM; with THE CASCADE first: CASCAD; with MOTH LANTERN third: MOTHS"
exit $bad
