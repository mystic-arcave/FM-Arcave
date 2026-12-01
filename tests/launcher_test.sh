#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# THE LAUNCHER test (2026-11-30, branch launcher-test): tests/scripts/launcher.txt played in the room with every sound
# logged (LPLOG=1), checked by tests/launcher_check.py: keeps on bar lines, launches and returns on bar lines, worlds
# frozen while stone, nothing heard twice, every pass of a slab what was heard. The event list goes to
# build/host/launcher-events.txt.
#   tests/launcher_test.sh --mutants   five builds each broken on purpose (LCH_MUT in ac_launch.h); each must fail:
#     1 the world muted, not frozen   2 a launch at once, not on the bar line   3 the live world heard under its slab
#     4 a keep a bar too early        5 the hits tidied to sixteenths (the check wants them as heard)
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
if [ "$1" = --mutants ]; then
    st=0
    for m in 1 2 3 4 5; do
        LPMUT=$m LPLOG=1 AS=launcher-m$m tests/run_arcave.sh launcher 4 11 > build/host/launcher-m$m.log 2>&1
        if "$PY" tests/launcher_check.py build/host/launcher-m$m.log > build/host/launcher-m$m.check 2>&1; then
            echo "FAIL launcher: mutant $m passed the check"; st=1
        else echo "ok   launcher mutant $m caught: $(head -1 build/host/launcher-m$m.check)"; fi
    done
    exit $st
fi
LPLOG=1 tests/run_arcave.sh launcher 4 11 > build/host/launcher.log 2>&1 || { echo "FAIL launcher: the run"; exit 1; }
"$PY" tests/launcher_check.py build/host/launcher.log build/host/launcher-events.txt
