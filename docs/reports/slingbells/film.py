# SPDX-License-Identifier: GPL-3.0-only
"""SLING BELLS's film, the frames (film.sh runs it): each frame of the host run (FRAMEDIR/f-NNNNN.ppm) three times its
size, 720 x 720, as PNG for make_mp4.swift, and the stills (name=ms ...) into OUTDIR as slingbells-NAME.png.
    film.py FRAMEDIR OUTDIR FPS [NAME=MS ...]"""
import sys, os, glob
from PIL import Image
src, out, fps = sys.argv[1], sys.argv[2], int(sys.argv[3])
stills = {k: int(v) for k, v in (a.split("=") for a in sys.argv[4:])}
files = sorted(glob.glob(os.path.join(src, "f-[0-9]*.ppm")))
png = os.path.join(src, "png"); os.makedirs(png, exist_ok=True)
for old in glob.glob(os.path.join(png, "*.png")): os.remove(old)
kept = set()
for n, path in enumerate(files):
    ms = n * 1000 // fps
    im = Image.open(path).convert("RGB").resize((720, 720), Image.NEAREST)
    im.save(os.path.join(png, "%05d.png" % n), compress_level=1)
    for name, t in stills.items():
        if name not in kept and ms >= t: kept.add(name); im.save(os.path.join(out, "slingbells-%s.png" % name))
print("film.py: %d frames, stills %s" % (len(files), sorted(kept)))
