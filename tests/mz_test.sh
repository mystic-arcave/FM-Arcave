#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The jukebox's tune watched (the tap) and touched (the nudges) by the machines: firmware/src/arcave/ac_mz.h,
# docs/MACHINE-MUSIC.md. The runs here, their sounds and logs judged by tests/mz_check.py (which says what must hold).
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
MZ=1 DONE=7 BUILD_ONLY=1 tests/run_arcave.sh mztune 4 4 >/dev/null 2>&1; MZ=1 DONE=7 JUKESONG=1 BUILD_ONLY=1 tests/run_arcave.sh mztune 4 4 >/dev/null 2>&1   # (the two builds, once)
for k in 0 1 2 3 4; do MZ=1 NUDGE=$k DONE=7 AS=mzn$k tests/run_arcave.sh mztune 4 4 > build/host/mzn$k.log 2>&1 & done
wait
for k in 5 6 7 8 9 10; do MZ=1 NUDGE=$k DONE=7 AS=mzn$k tests/run_arcave.sh mztune 4 4 > build/host/mzn$k.log 2>&1 & done
MZ=1 TAP=1 DONE=7 AS=mztap tests/run_arcave.sh mztune 4 4 > build/host/mztap.log 2>&1 &
MZ=1 TAP=1 DONE=7 AS=mztrack tests/run_arcave.sh mztrack 4 4 > build/host/mztrack.log 2>&1 &
MZ=1 TAP=1 DONE=7 JUKESONG=1 AS=mztake tests/run_arcave.sh mztake 4 4 > build/host/mztake.log 2>&1 &
wait
for n in mzn0 mzn1 mzn2 mzn3 mzn4 mzn5 mzn6 mzn7 mzn8 mzn9 mzn10 mztap mztrack mztake; do grep -q '^sound' build/host/$n.log || { echo "mz_test: $n did not run"; exit 1; }; done
python3 tests/mz_check.py build/host
