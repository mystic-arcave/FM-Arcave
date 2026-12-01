#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music room plays on under the settings (2026-12-01): tests/scripts/glomusic.txt opens them four times (walking,
# inside ROOTS, in ALL FOUR, at the pool); the same script without the GLO taps is the reference. Every hit of the
# room (HITLOG=1: inst, kind, degree, velocity, when) must come in both, at the same time, from 3 s to the end
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
grep -v ' btn 7$' tests/scripts/glomusic.txt | cmp -s - tests/scripts/glomusic0.txt || { echo "FAIL glomusic: tests/scripts/glomusic0.txt is not glomusic.txt without its GLO taps (grep -v ' btn 7\$' makes it)"; exit 1; }
HITLOG=1 tests/run_arcave.sh glomusic 4 11 > build/host/glomusic.log 2>&1 || { echo "FAIL glomusic: the run"; exit 1; }
HITLOG=1 tests/run_arcave.sh glomusic0 4 11 > build/host/glomusic0.log 2>&1 || { echo "FAIL glomusic: the reference run"; exit 1; }
"$PY" tests/glomusic_check.py build/host/glomusic.log build/host/glomusic0.log
