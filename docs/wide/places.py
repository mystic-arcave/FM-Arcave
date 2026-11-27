# SPDX-License-Identifier: GPL-3.0-only
# docs/wide/make.sh's pictures of the places (docs/wide/places.txt): each place at 16:9 and 21:9 (NAME-16x9.png,
# NAME-21x9.png), framed as sheet.py frames the opening, and a sheet of all of them at each (sheet-places-*.png) with
# the FM-1's own picture beside it. A third argument names another list in the same form (machines.txt: the machines,
# sheet-machines-*.png); a line's last word is its moment (ms).
import os
import sys
from PIL import Image, ImageDraw

src, out = sys.argv[1], sys.argv[2]


def framed(im, m, k=2):
    """the picture at k x, on black, ticks in teal where the FM-1's screen begins and ends (as sheet.py's)"""
    w, h = im.size
    c = Image.new("RGB", (w * k, h * k + 16), (0, 0, 0))
    c.paste(im.resize((w * k, h * k), Image.NEAREST), (0, 8))
    d = ImageDraw.Draw(c)
    if m:
        for x in (m * k, (m + 240) * k - 1):
            d.line([(x, 0), (x, 5)], fill=(127, 230, 210)); d.line([(x, h * k + 10), (x, h * k + 15)], fill=(127, 230, 210))
    return c


lst = sys.argv[3] if len(sys.argv) > 3 else "places.txt"
places = []
for line in open(os.path.join(os.path.dirname(__file__), lst)):
    line = line.split("#")[0].split()
    if line:
        places.append((line[0], int(line[-1])))
RATIO = {0: "fm1", 93: "16x9", 160: "21x9"}
for m, tag in RATIO.items():
    rows = []
    for name, ms in places:
        f = f"{src}/p-{name}-m{m}-{ms}.ppm"
        if not os.path.exists(f):
            raise SystemExit(f"no picture {f}: is {ms} a shot of its script?")
        pic = framed(Image.open(f).convert("RGB"), m)
        if m:
            pic.save(f"{out}/{name}-{tag}.png")
        rows.append(pic)
    sheet = Image.new("RGB", (rows[0].width, sum(r.height + 8 for r in rows)), (16, 18, 20))
    y = 0
    for r in rows:
        sheet.paste(r, (0, y)); y += r.height + 8
    kind = os.path.splitext(lst)[0]
    sheet.save(f"{out}/sheet-{kind}-{tag}.png")
    print(f"{out}/sheet-{kind}-{tag}.png", sheet.size)
