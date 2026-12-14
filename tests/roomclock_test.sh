#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music room keeps its time however long a picture takes (2026-12-08, Ben: in ALL FOUR "it just begins playing back
# at a lower tempo"). The host draws a picture in no time, so FRAMEMS=a,b makes every picture take a ms of the FM-1's
# time (b with ALL FOUR up; firmware/src/fm_arcave.c). The room plays 32 s seen from the room at 40 ms a picture, then
# in ALL FOUR at 100 and at 200 ms a picture: its instruments must play as much, and what is tied to the clock at the
# same moments (tests/roomclock_check.py). Then the settings' DEV page says how long a picture takes: F 45/78.
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
HITLOG=1 AS=roomclock40 tests/run_arcave.sh clockroom 4 11 > build/host/roomclock40.log 2>&1 || { echo "FAIL roomclock: the run at 40 ms"; exit 1; }
HITLOG=1 FRAMEMS=40,100 AS=roomclock100 tests/run_arcave.sh clockfour 4 11 > build/host/roomclock100.log 2>&1 || { echo "FAIL roomclock: the run at 100 ms"; exit 1; }
HITLOG=1 FRAMEMS=40,200 AS=roomclock200 tests/run_arcave.sh clockfour 4 11 > build/host/roomclock200.log 2>&1 || { echo "FAIL roomclock: the run at 200 ms"; exit 1; }
ABOUTLOAD=1 FRAMEMS=45,78 tests/run_arcave.sh clockabout 4 11 > build/host/clockabout.log 2>&1 || { echo "FAIL roomclock: the ABOUT run"; exit 1; }
"$PY" tests/roomclock_check.py build/host/roomclock40.log build/host/roomclock100.log build/host/roomclock200.log build/host/clockabout.log
