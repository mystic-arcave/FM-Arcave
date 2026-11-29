#!/bin/sh
# The jump notes at their level (AC_JUMP_VOL, 75 % of 0.29's): render a jump at the game's level and at JNV=100, each
# with and without the key, and compare the jump alone. Its own script so the suite's runner does not take it for one
# game test (its wide copy, AS name).
AS= tests/run_arcave.sh jumpnotes > build/host/jumpnotes.log 2>&1 &&
    AS= tests/run_arcave.sh jumpnotesq > build/host/jumpnotesq.log 2>&1 &&
    JNV=100 AS=jumpnotes100 tests/run_arcave.sh jumpnotes > build/host/jumpnotes100.log 2>&1 &&
    JNV=100 AS=jumpnotes100q tests/run_arcave.sh jumpnotesq > build/host/jumpnotes100q.log 2>&1 || exit 1
python3 tests/jumpnotes_level.py build/host/jumpnotes build/host/jumpnotes100 > build/host/jumpnotes_level.log 2>&1
