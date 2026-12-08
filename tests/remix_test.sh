#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# YOUR SONG's remix (2026-12-01, Ben; docs/SONG-REMIX.md): tests/scripts/remix.txt, checked by tests/remix_check.py
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
IDLE=0 tests/run_arcave.sh remix 4 2 > build/host/remix.log 2>&1 || { echo "FAIL remix: the run"; exit 1; }
"${PYTHON:-python3}" tests/remix_check.py build/host/remix.log
