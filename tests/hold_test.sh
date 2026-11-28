#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Held notes (ac_synth.h sfx_hold / sfx_release) and the limiter: tests/scripts/hold.txt rendered with HOLD=1 and
# HOLD=2 and without, and the sounds measured by tests/hold_level.py.
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
HOLD=1 AS=hold1 tests/run_arcave.sh hold > build/host/hold1.log 2>&1 &&
    HOLD=2 AS=hold2 tests/run_arcave.sh hold > build/host/hold2.log 2>&1 &&
    AS=holdq tests/run_arcave.sh hold > build/host/holdq.log 2>&1 &&
    tests/run_arcave.sh dishhold 4 2 > build/host/dishhold.log 2>&1 &&
    tests/run_arcave.sh dishholdq 4 2 > build/host/dishholdq.log 2>&1 || exit 1
python3 tests/hold_level.py build/host/hold1 build/host/hold2 build/host/holdq build/host/dishhold build/host/dishholdq
