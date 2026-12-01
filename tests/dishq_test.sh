#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The dish's VOLUME and SOUND QUALITIES heard (2026-12-01): tests/scripts/dishq.txt with HOLD=12 (each SOUND at full and
# at VOLUME 0, then each of its four qualities at 0, default and 8) and without it, measured by tests/dishq_level.py
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
HOLD=12 AS=dishq tests/run_arcave.sh dishq > build/host/dishq.log 2>&1 &&
    AS=dishqq tests/run_arcave.sh dishq > build/host/dishqq.log 2>&1 || { echo "FAIL dishq: the runs"; exit 1; }
"${PYTHON:-python3}" tests/dishq_level.py build/host/dishq.log build/host/dishq.wav build/host/dishqq.wav
