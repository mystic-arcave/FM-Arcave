#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The waves with a TONE (ac_synth.h W_FM to W_CRACK, sfx_tone): tests/scripts/waves.txt rendered with HOLD=4 and
# without, the difference measured by tests/wave_level.py; and the song's eight SOUNDs (tests/scripts/sounds.txt,
# HOLD=5) by tests/sound_level.py; and step 5's waves (tests/scripts/waves5.txt, HOLD=7) by tests/wave5_level.py.
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
HOLD=4 AS=waves tests/run_arcave.sh waves > build/host/waves.log 2>&1 &&
    AS=wavesq tests/run_arcave.sh waves > build/host/wavesq.log 2>&1 || exit 1
python3 tests/wave_level.py build/host/waves build/host/wavesq || exit 1
HOLD=5 AS=sounds tests/run_arcave.sh sounds > build/host/sounds.log 2>&1 &&
    AS=soundsq tests/run_arcave.sh sounds > build/host/soundsq.log 2>&1 || exit 1
python3 tests/sound_level.py build/host/sounds build/host/soundsq || exit 1
HOLD=7 AS=waves5 tests/run_arcave.sh waves5 > build/host/waves5.log 2>&1 &&
    AS=waves5q tests/run_arcave.sh waves5 > build/host/waves5q.log 2>&1 || exit 1
python3 tests/wave5_level.py build/host/waves5 build/host/waves5q
