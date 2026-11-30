#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# THE WATER (O28 stage 2): the pool's EFFECT on the instruments whose stones are under it. tests/scripts/water.txt with
# WATER=0..13: MUSHROOM RACK's stone under, THE GEODE's dry; each played alone (WATERPASS=wet, dry; 0: the geode without
# echo or reverb). Measured by tests/water_level.py against STILL (water 0).
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
BUILD_ONLY=1 WATER=0 WATERPASS=wet tests/run_arcave.sh water 4 11 || exit 1
w=0
while [ $w -le 13 ]; do
    for p in wet dry 0; do
        WATER=$w WATERPASS=$p AS=water-$w-$p tests/run_arcave.sh water 4 11 > build/host/water-$w-$p.log 2>&1 || exit 1 &
    done
    wait
    w=$((w + 1))
done
python3 tests/water_level.py build/host/water
