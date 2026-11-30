#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The music room's own voices (O28): every voice of ROOTS, THE GEODE, MUSHROOM RACK, CRYSTAL SEAM and the room itself,
# one at a time (tests/scripts/rvoices.txt with RVOICE=1), measured against tests/rvoice_ref.txt by
# tests/rvoice_level.py: a remade voice within 2 dB of the one it replaces, every other one asking the synth exactly
# what it asked before.
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
RVOICE=1 AS=rvoice tests/run_arcave.sh rvoices 4 11 > build/host/rvoice.log 2>&1 || exit 1
python3 tests/rvoice_level.py build/host/rvoice
