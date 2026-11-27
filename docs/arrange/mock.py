# SPDX-License-Identifier: GPL-3.0-only
# O25 mock (the plan in docs/ARRANGE.md, before the build): THE STEPPING STONES, the music room's loop arranged as a
# path of stones across four channels of water, Rock hopping along it as it plays; a stone lifted, carried and set down.
#   python3 docs/arrange/mock.py OUT.gif
import math, sys
from PIL import Image, ImageDraw

BG, TEXT, MUTE, PAD = (0, 0, 0), (244, 246, 243), (110, 116, 126), (127, 230, 210)
LANE = [(120, 220, 90), (90, 200, 255), (255, 80, 200), (170, 120, 255)]   # ROOTS GEODE RACK SEAM (as ri_col)
NAMES = ["ROOTS", "GEODE", "RACK", "SEAM"]
X0, SW, Y0, LH, VIS = 40, 24, 58, 34, 8
path = [[(s % 4) + 1 for s in range(8)] for _ in range(4)]
path[1][5] = 0; path[3][2] = 0; path[2][6] = 2
glints = {(l, b): [(i * 37 + l * 11 + b * 5) % 20 for i in range(2 + (l + b) % 3)] for l in range(4) for b in range(1, 5)}


def frame(t):
    im = Image.new("RGB", (240, 240), BG); d = ImageDraw.Draw(im)
    d.text((120, 6), "THE STEPPING STONES", fill=TEXT, anchor="mt")
    d.text((120, 20), "THE STONES PLAY  8 BARS", fill=PAD, anchor="mt")
    bar = (t / 500.0) % 8
    cur_l, cur_s = 2, 3
    lift = None
    if 2000 < t < 4600:                       # the stone in hand lifted at slot 3 and carried to slot 6
        k = min(1.0, max(0.0, (t - 2600) / 1400)); lift = (2, 3 + 3 * k)
        cur_s = 3 + round(3 * k)
    if t >= 4600:
        path[2][3], path[2][6] = path[2][6], path[2][3]; cur_s = 6
    for l in range(4):
        y = Y0 + l * LH
        d.rectangle((X0 - 4, y + 6, 236, y + 28), fill=tuple(c // 6 for c in LANE[l]))
        for x in range(X0 - 4, 236, 6):
            d.point((x + int(t / 120) % 6, y + 8 + (x // 6) % 3 * 7), fill=tuple(c // 3 for c in LANE[l]))
        d.text((4, y + 13), NAMES[l][:4], fill=LANE[l])
        for s in range(VIS):
            b = path[l][s]
            if lift and l == lift[0] and s == 3:
                continue
            cx, cy = X0 + s * SW + SW // 2, y + 17
            on = int(bar) == s
            if b:
                d.ellipse((cx - 10, cy - 8, cx + 10, cy + 8), fill=(40, 44, 50) if not on else tuple(c // 2 for c in LANE[l]), outline=LANE[l])
                for g in glints[(l, b)]:
                    d.point((cx - 8 + g * 16 // 20, cy - 2 + (g % 3)), fill=TEXT)
                d.text((cx, cy + 9), str(b), fill=MUTE, anchor="mt")
            if l == cur_l and s == cur_s and not lift:
                d.ellipse((cx - 13, cy - 11, cx + 13, cy + 11), outline=TEXT)
    if lift:                                  # the lifted stone, up off the water, its shadow under it
        l, s = lift; cx, cy = X0 + int(s * SW) + SW // 2, Y0 + l * LH + 17
        d.ellipse((cx - 9, cy - 2, cx + 9, cy + 6), fill=(20, 20, 24))
        d.ellipse((cx - 10, cy - 16, cx + 10, cy), fill=(60, 64, 70), outline=TEXT)
        d.text((cx, cy - 26), "IN HAND", fill=TEXT, anchor="mt")
    # Rock hopping along the top, over the stone that plays
    hx = X0 + bar * SW + SW / 2
    hop = abs(math.sin((bar % 1) * math.pi)) * 10
    ry = Y0 - 8 - hop
    d.ellipse((hx - 6, ry - 6, hx + 6, ry + 6), fill=(70, 74, 80), outline=TEXT)
    d.point((hx - 2, ry - 1), fill=TEXT); d.point((hx + 2, ry - 1), fill=TEXT)
    d.text((120, 200), "SELECT <-> ALGORITHM UP DOWN", fill=MUTE, anchor="mt")
    d.text((120, 212), "PRESETS: BAR   PLAY: LIFT   EDIT: COPY", fill=MUTE, anchor="mt")
    d.text((120, 224), "SEQ: STONES/LOOP   HOME: POOL", fill=MUTE, anchor="mt")
    return im.resize((480, 480), Image.NEAREST)


frames = [frame(t) for t in range(0, 6400, 80)]
frames[0].save(sys.argv[1], save_all=True, append_images=frames[1:], duration=80, loop=0, optimize=True)
print(sys.argv[1], len(frames), "frames")
