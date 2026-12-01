#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The pictures for the 2026-12-01 changes, from the host game (tests/run_arcave.sh), into this folder:
#   docs/jukebox-knobs/make.sh            (PYTHON: a python3 with Pillow)
# - jukebox-qualities.png  the dish with KNOB 1-4 on SOUND QUALITIES (SELECT just turned left), BELL's RING just turned
# - jukebox-fx.png         the dish with KNOB 1-4 on FX LEVELS (SELECT turned right), KNOB 4 the chorus just turned
# - allfour-foot.png       ALL FOUR just opened: its foot, HOLD PLAY: FULL SCREEN over SELECT: CHOOSE  HOME: ROOM
# - allfour-playheld.png   ALL FOUR with PLAY held: the bar filling under HOLD PLAY: FULL SCREEN
# - sheet.png              all of them side by side, twice the size
cd "$(dirname "$0")/../.." || exit 1
PY="${PYTHON:-python3}"; D=docs/jukebox-knobs
tests/run_arcave.sh dishknobs 4 2 > build/host/dishknobs.log 2>&1 || exit 1
FWSTATE=1 tests/run_arcave.sh fourway 4 11 > build/host/fourway.log 2>&1 || exit 1
"$PY" - "$D" <<'PY'
import sys
from PIL import Image
d = sys.argv[1]
pick = [("build/host/dishknobs-14950.ppm", "jukebox-qualities.png"), ("build/host/dishknobs-27550.ppm", "jukebox-fx.png"),
        ("build/host/fourway-2600.ppm", "allfour-foot.png"), ("build/host/fourway-17800.ppm", "allfour-playheld.png")]
ims = []
for src, name in pick:
    im = Image.open(src).convert("RGB"); im.save("%s/%s" % (d, name)); ims.append(im.resize((480, 480), Image.NEAREST))
sheet = Image.new("RGB", (480 * len(ims) + 10 * (len(ims) - 1), 480), (40, 40, 40))
for i, im in enumerate(ims): sheet.paste(im, (i * 490, 0))
sheet.save("%s/sheet.png" % d)
print("pictures in", d)
PY
