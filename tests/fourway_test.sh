#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music room's four-way view, ALL FOUR (2026-11-30): tests/scripts/fourway.txt played in the room, checked by
# tests/fourway_check.py (open from the room, an instrument and the pool; SELECT; knobs as with the one open; levels)
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
FWSTATE=1 tests/run_arcave.sh fourway 4 11 > build/host/fourway.log 2>&1 || { echo "FAIL fourway: the run"; exit 1; }
"$PY" tests/fourway_check.py build/host/fourway.log build/host/fourway
