#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A contact sheet of the touch HUD's pictures (docs/touch-hud/): tools/hud_sheet.py OUT.png DIR [COLS] [WIDTH].
Each picture scaled to WIDTH px wide (default 420), labelled with its file name, COLS a row (default 4)."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw
out, d = sys.argv[1], Path(sys.argv[2])
cols = int(sys.argv[3]) if len(sys.argv) > 3 else 4
tw = int(sys.argv[4]) if len(sys.argv) > 4 else 420
files = sorted(d.glob("*.png"))
ims = [Image.open(f).convert("RGB") for f in files]
hs = [round(i.height * tw / i.width) for i in ims]
rows = (len(ims) + cols - 1) // cols
rh = [max(hs[r * cols:(r + 1) * cols]) + 26 for r in range(rows)]   # (each row as tall as its tallest picture)
top = [10 + sum(rh[:r]) for r in range(rows)]
sheet = Image.new("RGB", (cols * (tw + 10) + 10, sum(rh) + 10), (28, 30, 34))
dr = ImageDraw.Draw(sheet)
for k, (f, im) in enumerate(zip(files, ims)):
    x, y = 10 + (k % cols) * (tw + 10), top[k // cols]
    dr.text((x, y), f.stem, fill=(230, 233, 236))
    sheet.paste(im.resize((tw, round(im.height * tw / im.width)), Image.LANCZOS), (x, y + 14))
sheet.save(out, optimize=True)
