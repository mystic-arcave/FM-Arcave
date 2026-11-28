#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Movement on held notes (ac_synth.h sfx_move): tests/scripts/holdm.txt rendered with HOLD=3 and without, and the
# difference measured by tests/move_level.py.
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
HOLD=3 AS=holdm tests/run_arcave.sh holdm > build/host/holdm.log 2>&1 &&
    AS=holdmq tests/run_arcave.sh holdm > build/host/holdmq.log 2>&1 || exit 1
python3 tests/move_level.py build/host/holdm build/host/holdmq
