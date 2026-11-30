#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# THE GROUNDS stage 3 (O28): each of the music room's instruments holds a sound while something rests, lets it go when it
# leaves, and REC keeps it on the loop with its length (tests/rihold_check.py). tests/rihold_test.sh [rack geode seam roots]
cd "$(dirname "$0")/.."
export NOLAUNCH=1   # (THE LAUNCHER test, 2026-11-30: these hold notes onto the old shared loop, silent while the launcher is on)
PY="${PYTHON:-python3}"; fail=0
for w in ${*:-rack}; do
    HOLDTEST=$w AS=hold$w tests/run_arcave.sh holdtest 4 11 > build/host/hold$w.log 2>&1 || { echo "FAIL hold$w: the run"; fail=1; continue; }
    "$PY" tests/rihold_check.py $w build/host/hold$w.log || fail=1
done
exit $fail
