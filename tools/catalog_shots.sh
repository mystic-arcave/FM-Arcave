#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The catalogue's pictures on the MACHINES page (web/site/machines/img/NAME.png, NAME as the page's slug of a name),
# taken from the game itself as tools/site_shots.sh takes the site's: the host build plays the test scripts and the
# frames named here are kept, as they are on the FM-1's screen (240 x 240). The firmware's three machines are the
# site's own pictures (web/site/img: run, table, bloom). Frames chosen on main 97ad360 (W1, 2026-12-03); a script that
# changes may need its frame chosen again (build/host/NAME.png is its contact sheet).
#   PYTHON=/path/to/python3 tools/catalog_shots.sh      (a Python with Pillow)
#   tools/catalog_shots.sh --keep                       only copy the frames already in build/host
set -e
cd "$(dirname "$0")/.."
if [ "$1" != "--keep" ]; then
    tests/run_arcave.sh roots 4 11 >/dev/null
    tests/run_arcave.sh rack 4 11 >/dev/null
    tests/run_arcave.sh seam 4 11 >/dev/null
    ROOMLESSON=1 tests/run_arcave.sh room 4 11 >/dev/null
    INS=2 ROOMLESSON=1 tests/run_arcave.sh spring 4 11 >/dev/null
    INS=2 INSID=23 tests/run_arcave.sh mill 4 11 >/dev/null
    INS=2 INSID=24 tests/run_arcave.sh catshot_cascade 4 11 >/dev/null
    INS=2 INSID=25 tests/run_arcave.sh moths 4 11 >/dev/null
    MOD=1 tests/run_arcave.sh glowcaps 4 3 >/dev/null
    MOD=1 MSN=1 SNPLAY=2 SNMODE=1 tests/run_arcave.sh serppower 4 3 >/dev/null
    MOD=1 MSB=1 tests/run_arcave.sh slingbells 4 3 >/dev/null
fi
mkdir -p web/site/machines/img
"${PYTHON:-python3}" - <<'PY'
from PIL import Image
S = {"crystal-road": "web/site/img/run.png", "juice-works": "web/site/img/table.png", "night-bloom": "web/site/img/bloom.png",
     "glow-caps": "glowcaps-11300", "serpentine": "serppower-39801", "sling-bells": "slingbells-13300", "roots": "roots-68000", "the-geode": "room-62000", "mushroom-rack": "rack-71500",
     "crystal-seam": "seam-68500", "the-spring": "spring-63000", "the-drum-mill": "mill-68100",
     "the-cascade": "catshot_cascade-60000", "moth-lantern": "moths-126000"}
for name, src in S.items():
    path = src if src.endswith(".png") else f"build/host/{src}.ppm"
    Image.open(path).convert("RGB").save(f"web/site/machines/img/{name}.png", optimize=True)
    print("web/site/machines/img/" + name + ".png <- " + src)
PY
