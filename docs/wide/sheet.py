# SPDX-License-Identifier: GPL-3.0-only
# docs/wide/make.sh's sheets: for each margin a column of the opening's pictures, scaled 2x, the FM-1's own 240 columns
# marked by a tick above and below; and each picture on its own (title, roll, course) at 16:9 and 21:9.
import glob
import os
import sys
from PIL import Image, ImageDraw

src, out = sys.argv[1], sys.argv[2]
NAMES = {3500: "title", 9300: "woken", 13400: "roll", 24000: "course-1", 34000: "course-2", 44000: "course-3",
         54000: "course-4", 64000: "course-5", 72000: "course-6"}
RATIO = {0: "fm1", 93: "16x9", 160: "21x9", "g160": "glass-21x9"}


def shots(m):
    fs = glob.glob(f"{src}/{m if str(m).startswith('g') else 'm' + str(m)}-[0-9]*.ppm")
    return sorted(((int(f.rsplit("-", 1)[1][:-4]), f) for f in fs))


def framed(im, m, k=2):
    """the picture at k x, on black, ticks in teal where the FM-1's screen begins and ends"""
    w, h = im.size
    c = Image.new("RGB", (w * k, h * k + 16), (0, 0, 0))
    c.paste(im.resize((w * k, h * k), Image.NEAREST), (0, 8))
    d = ImageDraw.Draw(c)
    if m:
        for x in (m * k, (m + 240) * k - 1):
            d.line([(x, 0), (x, 5)], fill=(127, 230, 210)); d.line([(x, h * k + 10), (x, h * k + 15)], fill=(127, 230, 210))
    return c


for m, tag in RATIO.items():
    mm = 160 if m == "g160" else m
    rows = [framed(Image.open(f).convert("RGB"), mm) for t, f in shots(m) if t in NAMES]
    if not rows:
        raise SystemExit(f"no pictures at margin {m} in {src}")
    for (t, f) in shots(m):
        if NAMES.get(t) in ("title", "roll", "course-2", "course-6"):
            framed(Image.open(f).convert("RGB"), mm).save(f"{out}/{NAMES[t]}-{tag}.png")
    sheet = Image.new("RGB", (rows[0].width, sum(r.height + 8 for r in rows)), (16, 18, 20))
    y = 0
    for r in rows:
        sheet.paste(r, (0, y)); y += r.height + 8
    sheet.save(f"{out}/sheet-{tag}.png")
    print(f"{out}/sheet-{tag}.png", sheet.size)
