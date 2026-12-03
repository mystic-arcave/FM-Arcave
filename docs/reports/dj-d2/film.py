# SPDX-License-Identifier: GPL-3.0-only
"""DOUBLE JUMP v2's film, the frames (film.sh runs it): each frame of the host run (FRAMEDIR/f-NNNNN.ppm, its log line in
f-log.txt) three times its size, 720 x 720, as PNG for make_mp4.swift; while KNOB 1 is being turned a small mark at the
foot's left corner says so (the only thing not the game's own picture); and the four stills.
    film.py FRAMEDIR OUTDIR CUE_MS CHARGE_MS BURST_MS BANNER_MS"""
import sys, os, glob
from PIL import Image, ImageDraw
src, out = sys.argv[1], sys.argv[2]
stills = dict(zip(("cue", "mid-charge", "burst", "banner"), (int(v) for v in sys.argv[3:7])))
log = [[int(v) for v in l.split()] for l in open(os.path.join(src, "f-log.txt"))]
files = sorted(glob.glob(os.path.join(src, "f-[0-9]*.ppm")))
png = os.path.join(src, "png"); os.makedirs(png, exist_ok=True)
for old in glob.glob(os.path.join(png, "*.png")): os.remove(old)
prev, until, kept = None, 0, set()
for n, (path, l) in enumerate(zip(files, log)):
    ms, enc = l[0], l[4:11]
    if prev is not None and enc[2] != prev: until = ms + 300   # (KNOB 1: encoder 2)
    prev = enc[2]
    im = Image.open(path).convert("RGB").resize((720, 720), Image.NEAREST)
    clean = im.copy()
    if ms < until:   # a knob turning, drawn small in the corner: a ring, a pointer, and KNOB 1
        d = ImageDraw.Draw(im)
        d.rounded_rectangle((10, 672, 134, 710), 8, fill=(16, 20, 26), outline=(90, 220, 200), width=2)
        d.ellipse((18, 678, 44, 704), outline=(226, 230, 234), width=3)
        d.line((31, 691, 31 + 9 * [1, 0, -1, 0][ms // 80 % 4], 691 + 9 * [0, 1, 0, -1][ms // 80 % 4]), fill=(90, 220, 200), width=3)
        d.text((52, 684), "KNOB 1", fill=(226, 230, 234))
    im.save(os.path.join(png, "%05d.png" % n), compress_level=1)
    for name, t in stills.items():
        if name not in kept and ms >= t: kept.add(name); clean.save(os.path.join(out, "dj2-%s.png" % name))
print("film.py: %d frames, stills %s" % (len(files), sorted(kept)))
