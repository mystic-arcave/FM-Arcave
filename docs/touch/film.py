# SPDX-License-Identifier: GPL-3.0-only
# docs/touch/film.mjs's frames into the GIFs docs/TOUCH.md shows: each frame three times its size, and the finger over
# it (a fingertip in outline, filled while it is on the glass, a ring where it lands).
import json, glob, os
from PIL import Image, ImageDraw
S = 3
for name in ("course", "geode"):
    fr = json.load(open(f"build/touch-film/{name}.json"))
    out, ring = [], None
    for i, f in enumerate(fr):
        im = Image.frombytes("RGB", (240, 240), open(f"build/touch-film/{name}-{i:04d}.rgb", "rb").read()).resize((240 * S, 240 * S), Image.NEAREST)
        d = ImageDraw.Draw(im, "RGBA")
        if f:
            x, y, down = f[0] * S, f[1] * S, f[2]
            if down and (ring is None or ring[2] == 0): ring = [x, y, 1]
            # the finger: a rounded tip and the finger behind it, down and to the right
            d.ellipse([x + 6, y + 10, x + 58, y + 150], fill=(244, 246, 243, 150 if down else 90), outline=(20, 20, 24, 200))
            d.ellipse([x - 22, y - 22, x + 22, y + 22], fill=(244, 246, 243, 210 if down else 110), outline=(20, 20, 24, 230), width=2)
            if down: d.ellipse([x - 30, y - 30, x + 30, y + 30], outline=(127, 230, 210, 255), width=4)
        if ring and ring[2] < 10:
            r = 30 + ring[2] * 6; d.ellipse([ring[0] - r, ring[1] - r, ring[0] + r, ring[1] + r], outline=(127, 230, 210, 255 - ring[2] * 24), width=3); ring[2] += 1
        if f is None or not f[2]:
            if ring and ring[2] >= 10: ring = None
        out.append(im.convert("P", palette=Image.ADAPTIVE, colors=64))
    out[0].save(f"docs/touch/{name}.gif", save_all=True, append_images=out[1:], duration=40, loop=0, optimize=True)
    out[len(out) // 3].convert("RGB").save(f"docs/touch/{name}.png")
    print(name, len(out), "frames ->", f"docs/touch/{name}.gif", os.path.getsize(f"docs/touch/{name}.gif"), "B")
