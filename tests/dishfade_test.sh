#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The words under the dish fade in as they first appear (2026-12-01, Ben): tests/scripts/dishfade.txt, measured by
# tests/dishfade_check.py
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
tests/run_arcave.sh dishfade 4 2 > build/host/dishfade.log 2>&1 || { echo "FAIL dishfade: the run"; exit 1; }
"${PYTHON:-python3}" tests/dishfade_check.py build/host/dishfade.log build/host/dishfade
