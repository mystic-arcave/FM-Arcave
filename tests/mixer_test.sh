#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The settings' SOUND MIXER heard (2026-12-01, Ben): tests/scripts/mixer.txt, measured by tests/mixer_check.py
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
tests/run_arcave.sh mixer 4 > build/host/mixer.log 2>&1 || { echo "FAIL mixer: the run"; exit 1; }
"${PYTHON:-python3}" tests/mixer_check.py build/host/mixer.log build/host/mixer.wav
