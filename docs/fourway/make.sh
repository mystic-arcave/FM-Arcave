#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# docs/fourway: the music room's four-way view, ALL FOUR, as the game draws it (the host build, tests/host.c).
#   sh docs/fourway/make.sh     -> docs/fourway/all-four.png (the view, 2x) and docs/fourway/all-four.gif (film.txt, 10 fps)
# Needs cc and a Python with Pillow (PYTHON=..., as the tests).
set -e
cd "$(dirname "$0")/../.."
PY="${PYTHON:-python3}"; O=build/fourway-doc; mkdir -p "$O"; rm -f "$O"/f-*.ppm
cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_TEST_STORY=4 -DAC_TEST_SCENE=11 \
   -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$O/game" firmware/src/fm_arcave.c
"$O/game" "$O/f" docs/fourway/film.txt 10 > "$O/log.txt"
"$PY" - "$O" docs/fourway <<'PYEOF'
import glob, sys
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
fs = sorted(glob.glob(src + "/f-*.ppm"))
fr = [Image.open(f).convert("RGB") for f in fs]
fr = [im.resize((im.width * 2, im.height * 2), Image.NEAREST) for im in fr]
fr[int(5.8 * 10)].save(dst + "/all-four.png")                      # 5.8 s: the view, MUSHROOM RACK chosen, all four playing
gif = [im.quantize(colors=128, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE) for im in fr[9:]]
gif[0].save(dst + "/all-four.gif", save_all=True, append_images=gif[1:], duration=100, loop=0, optimize=True)
print("docs/fourway: all-four.png, all-four.gif (%d frames)" % len(gif))
PYEOF
