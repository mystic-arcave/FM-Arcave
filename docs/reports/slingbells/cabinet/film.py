# SPDX-License-Identifier: GPL-3.0-only
"""SLING BELLS' cabinet film, the frames (film.sh runs it): the caption at the TOP (Ben, 2026-12-06), under it the
FM-1's screen, 720 x 720: close on the cabinet (the 120 x 120 dots round it at six times) or the whole screen at three.
    film.py OUTDIR DARKDIR LITDIR FPS"""
import sys, os, glob
from PIL import Image, ImageDraw, ImageFont
out, dark, lit, fps = sys.argv[1], sys.argv[2], sys.argv[3], int(sys.argv[4])
W, CAP = 720, 96
F = ImageFont.truetype("/System/Library/Fonts/Supplemental/Arial Bold.ttf", 22)
CX, CY = 146, 148                                  # the cabinet's middle on the screen (x 722 in the cave, the first ledge)
def caption(text):
    im = Image.new("RGB", (W, CAP), (10, 12, 16)); d = ImageDraw.Draw(im)
    lines, line = [], ""
    for w in text.split(" "):
        if line and d.textlength(line + " " + w, font=F) > W - 40: lines.append(line); line = w
        else: line = (line + " " + w).strip()
    lines.append(line)
    y0 = CAP // 2 - (len(lines) - 1) * 14
    for i, l in enumerate(lines): d.text((W // 2, y0 + i * 28), l, font=F, fill=(232, 236, 240), anchor="mm")
    d.line((0, CAP - 1, W, CAP - 1), fill=(36, 44, 52))
    return im
def frames(src): return sorted(glob.glob(os.path.join(src, "f-[0-9]*.ppm")))
# (part, frames, caption, close)
D, L = frames(dark), frames(lit)
plan = [(D, 0, len(D), "SLING BELLS' OWN CABINET. BEFORE THE JUKEBOX IS MENDED: DARK, ONLY ITS OUTLINE", True),
        (L, 0, fps * 5, "A JELLYFISH STANDING ON ITS TENTACLES IN A TIDE POOL. ITS GLASS BELL BREATHES AT THE SONG'S TEMPO", True),
        (L, fps * 5, fps * 10, "EVERY FOUR SECONDS IT SLINGS A PEBBLE AT ONE OF ITS TWO LITTLE BELLS, WHICH LIGHTS UP AND RINGS", True),
        (L, fps * 10, len(L), "ON THE FIRST LEDGE OF THE ARCAVE, BESIDE ROCK. PLAY BY IT: THE GAME", False)]
os.makedirs(out, exist_ok=True)
for old in glob.glob(os.path.join(out, "*.png")): os.remove(old)
n = 0
for src, a, b, text, close in plan:
    cap = caption(text)
    for path in src[a:b]:
        scr = Image.open(path).convert("RGB")
        view = scr.crop((CX - 60, CY - 60, CX + 60, CY + 60)).resize((W, W), Image.NEAREST) if close else scr.resize((W, W), Image.NEAREST)
        im = Image.new("RGB", (W, CAP + W)); im.paste(cap, (0, 0)); im.paste(view, (0, CAP))
        im.save(os.path.join(out, "%05d.png" % n), compress_level=1); n += 1
print("film.py: %d frames" % n)
