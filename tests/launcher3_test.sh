#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# THE LAUNCHER, stage 4 (docs/LAUNCHER.md): an old room (ver 3) loaded, a slab opened and changed, WHEN TO SWITCH at
# BEAT, a slot cleared: tests/scripts/launcher3.txt with LCHOLD=1 LCHWHEN=1 LPLOG=1, checked by tests/launcher3_check.py.
#   tests/launcher3_test.sh --mutants   a build broken on purpose (LCH_MUT 8: an opened slab's shift ignored); must fail
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
if [ "$1" = --mutants ]; then
    LPMUT=8 LCHOLD=1 LCHWHEN=1 LPLOG=1 AS=launcher3-m8 tests/run_arcave.sh launcher3 4 11 > build/host/launcher3-m8.log 2>&1
    if "$PY" tests/launcher3_check.py build/host/launcher3-m8.log > build/host/launcher3-m8.check 2>&1; then echo "FAIL launcher3: mutant 8 passed the check"; exit 1; fi
    echo "ok   launcher3 mutant 8 caught: $(head -1 build/host/launcher3-m8.check)"; exit 0
fi
LCHOLD=1 LCHWHEN=1 LPLOG=1 tests/run_arcave.sh launcher3 4 11 > build/host/launcher3.log 2>&1 || { echo "FAIL launcher3: the run"; exit 1; }
"$PY" tests/launcher3_check.py build/host/launcher3.log build/host/launcher3-events.txt
