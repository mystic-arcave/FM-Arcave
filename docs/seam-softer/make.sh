#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# CRYSTAL SEAM, made gentler (2026-11-30): the same scripted minute of the seam alone, measured.
#   docs/seam-softer/make.sh LABEL     (LABEL: before | after)
# For STRESS 1, 4 (the default) and 8 it plays tests/scripts/seamrun.txt with SEAMRUN=<stress> (ac_hall.h: the room still,
# from 4 s the seam's FIRST at its default knobs, a shake every 10 s) three times: as heard, with only the noise waves
# (W_NOISE, W_HAT, W_NES, W_CRACK: -noise, SEAMMUTE=tone silences the rest) and with only the others (-tone,
# SEAMMUTE=noise); a silenced note still sounds at no level, so voices are stolen and nothing else changes. analyze.py measures 6-66 s: noise against tone, the energy above 4 kHz, the peaks,
# and writes the seam's event list. Out: docs/seam-softer/LABEL-numbers.txt, LABEL-events-S<stress>.txt and
# LABEL-stress4.m4a, LABEL-stress8.m4a (the minute as heard; macOS afconvert).
# Needs PYTHON: a Python with numpy (this Mac: the tools venv).
set -e
cd "$(dirname "$0")/../.."
mkdir -p build/host; L="${1:?before or after}"; PY="${PYTHON:-python3}"; D=docs/seam-softer
for s in 1 4 8; do
    for m in all noise tone; do
        if [ $m = all ]; then SEAMRUN=$s AS=seamrun-$s-$m tests/run_arcave.sh seamrun 4 11 > build/host/seamrun-$s-$m.log 2>&1
        else SEAMRUN=$s SEAMMUTE=$([ $m = noise ] && echo tone || echo noise) AS=seamrun-$s-$m tests/run_arcave.sh seamrun 4 11 > build/host/seamrun-$s-$m.log 2>&1; fi
    done
done
"$PY" $D/analyze.py build/host/seamrun $L > $D/$L-numbers.txt
cat $D/$L-numbers.txt
for s in 4 8; do
    if command -v afconvert >/dev/null; then afconvert -f m4af -d aac -b 160000 build/host/seamrun-$s-cut.wav $D/$L-stress$s.m4a; fi
done
