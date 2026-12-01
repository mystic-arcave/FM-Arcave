#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# THE LAUNCHER's ambers, scenes and THE PATH (stages 2 and 3, docs/LAUNCHER.md): tests/scripts/launcher2.txt played in
# the room with every sound logged (LPLOG=1), checked by tests/launcher2_check.py. The event list goes to
# build/host/launcher2-events.txt.
#   tests/launcher2_test.sh --mutants   two builds broken on purpose (LCH_MUT in ac_launch.h); each must fail:
#     6 an amber jumps instead of travelling a bar      7 THE PATH plays a bar ahead of itself
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
if [ "$1" = --mutants ]; then
    st=0
    for m in 6 7; do
        LPMUT=$m LPLOG=1 AS=launcher2-m$m tests/run_arcave.sh launcher2 4 11 > build/host/launcher2-m$m.log 2>&1
        if "$PY" tests/launcher2_check.py build/host/launcher2-m$m.log > build/host/launcher2-m$m.check 2>&1; then
            echo "FAIL launcher2: mutant $m passed the check"; st=1
        else echo "ok   launcher2 mutant $m caught: $(head -1 build/host/launcher2-m$m.check)"; fi
    done
    exit $st
fi
LPLOG=1 tests/run_arcave.sh launcher2 4 11 > build/host/launcher2.log 2>&1 || { echo "FAIL launcher2: the run"; exit 1; }
"$PY" tests/launcher2_check.py build/host/launcher2.log build/host/launcher2-events.txt
