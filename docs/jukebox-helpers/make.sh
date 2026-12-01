#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The jukebox recorder's helpers (2026-12-01, Ben; docs/KNOBS.md), from tests/scripts/dishhelp.txt in English, German
# and French, doubled in size: pair1/pair2/pair3-<lang>.png the three pairs, dip-<lang>.png the change between two
# (nearly black), undo-<lang>.png OCT- held (UNDO); sheet.png the English ones side by side.
#   docs/jukebox-helpers/make.sh            (PYTHON: a python3 with Pillow)
cd "$(dirname "$0")/../.." || exit 1
PY="${PYTHON:-python3}"; D=docs/jukebox-helpers
for l in 0:en 1:de 3:fr; do
    n=${l#*:}
    TLANG=${l%:*} AS=helpdoc-$n tests/run_arcave.sh dishhelp 4 2 > /dev/null 2>&1 || exit 1
done
"$PY" - "$D" <<'PY'
import sys
from PIL import Image
d = sys.argv[1]
pick = [("15400", "pair1"), ("22400", "pair2"), ("29400", "pair3"), ("21361", "dip"), ("66700", "undo")]
for n in ("en", "de", "fr"):
    for t, name in pick:
        Image.open(f"build/host/helpdoc-{n}-{t}.ppm").convert("RGB").resize((480, 480), Image.NEAREST).save(f"{d}/{name}-{n}.png")
ims = [Image.open(f"{d}/{name}-en.png") for _, name in pick]
sheet = Image.new("RGB", (490 * len(ims) - 10, 480), (40, 40, 40))
for i, im in enumerate(ims): sheet.paste(im, (i * 490, 0))
sheet.save(f"{d}/sheet.png")
PY
