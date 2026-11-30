#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# THE GROUNDS stage 4 (O28): Rock rolls into MUSHROOM RACK. Each of BUILD.md's rules played on the host and read from the
# log (tests/rock_check.py): RI_WX, the gesture, THE SPRING without a ground, the rack's rules, REC, rin_step's time.
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
PY="${PYTHON:-python3}"
B=build/host
ROCKWX=1 AS=rockwx tests/run_arcave.sh rockspring 4 11 > $B/rockwx.log 2>&1 || exit 1
AS=rockin tests/run_arcave.sh rockin 4 11 > $B/rockin.log 2>&1 || exit 1
INS=2 AS=rockspring tests/run_arcave.sh rockspring 4 11 > $B/rockspring.log 2>&1 || exit 1
for w in roll land spring sticky gap tilt sieve rec time; do
    n=rock$w; [ $w = spring ] && n=rockspring_
    ROCKTEST=$w AS=$n tests/run_arcave.sh rocktest 4 11 > $B/$n.log 2>&1 || exit 1
done
"$PY" tests/rock_check.py $B
