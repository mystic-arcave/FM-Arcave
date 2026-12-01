#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The dish's three pairs of helpers and OCT- / OCT+ held (UNDO / REDO) (2026-12-01, Ben): tests/scripts/dishhelp.txt,
# checked by tests/dishhelp_check.py
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
tests/run_arcave.sh dishhelp 4 2 > build/host/dishhelp.log 2>&1 || { echo "FAIL dishhelp: the run"; exit 1; }
"${PYTHON:-python3}" tests/dishhelp_check.py build/host/dishhelp.log build/host/dishhelp
