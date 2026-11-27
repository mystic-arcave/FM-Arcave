# SPDX-License-Identifier: GPL-3.0-only
# docs/wide/make.sh's last sheet: every screen of the wide picture at 16:9 (margin 93, BIG SCREEN in a 16:9 window),
# one under another three to a row, each with its name and what it shows, for reading through: the opening
# (sheet.py's title, roll, course), then the lists places.txt (O16), machines.txt (O17), undersong.txt (O18) and
# o19.txt (O19), in their order. The FM-1's own 240 columns are marked by teal ticks above and below each picture.
#   python3 docs/wide/all.py docs/wide          -> docs/wide/sheet-all-16x9.png
import os
import sys
from PIL import Image, ImageDraw

d = sys.argv[1]
items = [("title", "the title: the night sky and its stars on into the sides"),
         ("roll", "the roll: the land and sky go on"),
         ("course-2", "the course: hills, mushrooms and decorations past the stage"),
         ("course-6", "the course further on")]
for lst in ("places.txt", "machines.txt", "undersong.txt", "o19.txt"):
    for line in open(os.path.join(d, lst)):
        if line.startswith("#") or not line.split():
            continue
        what = line.split("#", 1)[1].strip() if "#" in line else ""
        items.append((line.split()[0], what))
COLS, PW, PH, CAP = 3, 426, 248, 30
pics = [(n, w, os.path.join(d, f"{n}-16x9.png")) for n, w in items if os.path.exists(os.path.join(d, f"{n}-16x9.png"))]
missing = [n for n, w in items if not os.path.exists(os.path.join(d, f"{n}-16x9.png"))]
rows = (len(pics) + COLS - 1) // COLS
sheet = Image.new("RGB", (COLS * (PW + 12) + 12, 40 + rows * (PH + CAP + 12)), (16, 18, 20))
dr = ImageDraw.Draw(sheet)
dr.text((12, 12), "FM-ARCAVE, BIG SCREEN at 16:9: every screen (docs/WIDE.md). Teal ticks: the FM-1's own 240 columns.", fill=(127, 230, 210))
for i, (n, w, f) in enumerate(pics):
    x, y = 12 + (i % COLS) * (PW + 12), 40 + (i // COLS) * (PH + CAP + 12)
    im = Image.open(f).convert("RGB")
    im = im.resize((im.width // 2, im.height // 2), Image.NEAREST)
    sheet.paste(im, (x, y + CAP))
    dr.text((x, y), n, fill=(255, 255, 255))
    dr.text((x, y + 13), w[:70], fill=(170, 176, 186))
sheet.save(os.path.join(d, "sheet-all-16x9.png"))
print(os.path.join(d, "sheet-all-16x9.png"), sheet.size, len(pics), "screens", ("missing: " + " ".join(missing)) if missing else "")
