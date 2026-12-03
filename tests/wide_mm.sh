#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# A loaded machine in the wide picture (docs/WIDE.md, "The machines"; mm.h MM_REV 2), GLOW CAPS played by its script
# (tests/scripts/glowcaps.txt) at margin 0 and 160, each time with the wide check (rule 1 and rule 2):
#   as it is (version 4, MMF_SIDES): it draws its own sides on its own screens (the start card, the game, the card
#   after it; not HOME's page of its words, which is plain);
#   as a file from before MM_REV 2 would be (TVER=1: it says version 1, and its header has no MMF_SIDES): kept to the 240 columns, its sides plain on every one of them.
# Run by tests/run_arcave_tests.sh (area machines) in its serial pass, so it is not played twice at once by the wide area.
set -e
cd "$(dirname "$0")/.."
SHOTS="900 3900 5400 9000 20000 37000"
MOD=1 WIDE=160 AS=glowcapswide tests/run_arcave.sh glowcaps 4 3 > build/host/glowcapswide.log 2>&1
grep -q "slot 0 version 4" build/host/glowcapswide.log
python3 tests/wide_sides.py build/host/glowcapswide-wide 160 drawn $SHOTS
python3 tests/wide_sides.py build/host/glowcapswide-wide 160 plain 1600
MOD=1 TVER=1 WIDE=160 AS=glowcapsold tests/run_arcave.sh glowcaps 4 3 > build/host/glowcapsold.log 2>&1
grep -q "slot 0 version 1" build/host/glowcapsold.log
python3 tests/wide_sides.py build/host/glowcapsold-wide 160 plain 1600 $SHOTS
