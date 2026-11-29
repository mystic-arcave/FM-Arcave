#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The song's EFFECTs (ac_synth.h sy_efx_block, EF_*): tests/scripts/efx.txt rendered with HOLD=6 and without, the
# difference measured by tests/efx_level.py.
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
HOLD=6 AS=efx tests/run_arcave.sh efx > build/host/efx.log 2>&1 &&
    AS=efxq tests/run_arcave.sh efx > build/host/efxq.log 2>&1 || exit 1
python3 tests/efx_level.py build/host/efx build/host/efxq
