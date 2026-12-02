#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The emulator's home-screen icons (web/emu/app/), drawn from the site's own mark: the pink glowing mushroom on the
cave floor (web/site/home/mark-big.png, 256 x 256 on black). No lettering on them, so the rule that the name
FM-ARCAVE is all white has nothing to colour.

    python3 tools/make_app_icons.py          (needs Pillow; writes the four PNGs, commit them)

  icon-512.png           2x the mark, pixel for pixel
  icon-maskable-512.png  the same: the mushroom and its floor sit inside the maskable safe circle (radius 40 %)
                         with room to spare, and the black reaches every edge, so any mask shape crops only glow
  icon-192.png           the mark at 3/4 (box filtered: at this size the pixels are finer than a phone shows them)
  apple-touch-icon.png   180 x 180, opaque (iOS draws its own rounded corners)
"""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "web" / "site" / "home" / "mark-big.png"
OUT = ROOT / "web" / "emu" / "app"


def main():
    mark = Image.open(SRC).convert("RGB")
    OUT.mkdir(parents=True, exist_ok=True)
    big = mark.resize((512, 512), Image.NEAREST)
    big.save(OUT / "icon-512.png", optimize=True)
    big.save(OUT / "icon-maskable-512.png", optimize=True)
    mark.resize((192, 192), Image.BOX).save(OUT / "icon-192.png", optimize=True)
    mark.resize((180, 180), Image.BOX).save(OUT / "apple-touch-icon.png", optimize=True)
    for p in sorted(OUT.glob("*.png")):
        print(p.relative_to(ROOT), Image.open(p).size, p.stat().st_size, "B")


if __name__ == "__main__":
    main()
