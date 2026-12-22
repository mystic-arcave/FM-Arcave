# SPDX-License-Identifier: GPL-3.0-only
"""The old/new sine film's frames and sound (film.sh runs it): for each line of SEGMENTS (NAME START_S LENGTH_S WHAT),
that stretch of the old run then the same stretch of the new run, each with the game's own frames (render.sh, a frame
every 100 ms) under a band at the TOP that says OLD SINE or NEW SINE and what is playing; a short quiet card between.
    film.py OLDDIR NEWDIR SEGMENTS OUTDIR [WAVDIR]  -> OUTDIR/png/NNNNN.png (10 a second), OUTDIR/film.wav and each
                                                      stretch as WAVDIR/NAME-old.wav, NAME-new.wav"""
import os
import sys
import wave
import glob
from PIL import Image, ImageDraw, ImageFont

old, new, segs, out = sys.argv[1:5]
wavdir = sys.argv[5] if len(sys.argv) > 5 else None
png = os.path.join(out, "png")
os.makedirs(png, exist_ok=True)
for f in glob.glob(os.path.join(png, "*.png")):
    os.remove(f)
FS, W, H, BAND = 44100, 600, 720, 120
font = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 40)
small = ImageFont.truetype("/System/Library/Fonts/Helvetica.ttc", 24)
frames = [0]
sound = bytearray()


def band(im, big, what, colour):
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, W, BAND), fill=(12, 14, 18))
    d.text((20, 18), big, font=font, fill=colour)
    d.text((20, 74), what, font=small, fill=(226, 230, 234))


def frame(im):
    im.save(os.path.join(png, "%05d.png" % frames[0]), compress_level=1)
    frames[0] += 1


def card(what, secs):
    for _ in range(int(secs * 10)):
        im = Image.new("RGB", (W, H), (0, 0, 0))
        band(im, "", what, (226, 230, 234))
        frame(im)
    sound.extend(b"\0" * (int(secs * FS) * 4))


def part(d, name, start, length, big, what, colour, tag):
    w = wave.open(os.path.join(d, name + ".wav"))
    w.setpos(int(start * FS))
    pcm = w.readframes(int(length * FS))
    sound.extend(pcm)
    if wavdir:
        os.makedirs(wavdir, exist_ok=True)
        x = wave.open(os.path.join(wavdir, "%s-%s.wav" % (name, tag)), "wb")
        x.setnchannels(2); x.setsampwidth(2); x.setframerate(FS); x.writeframes(pcm); x.close()
    for k in range(int(length * 10)):
        p = os.path.join(d, "%s-%05d.ppm" % (name, int(start * 10) + k))
        g = Image.open(p).convert("RGB")
        g = g.resize((W, W * g.height // g.width), Image.NEAREST)
        im = Image.new("RGB", (W, H), (0, 0, 0))
        im.paste(g, (0, BAND + (H - BAND - g.height) // 2))
        band(im, big, what, colour)
        frame(im)


card("The voices' sine, old and new: the same runs of the game", 2.5)
for line in open(segs):
    if not line.strip() or line.startswith("#"):
        continue
    name, start, length, what = line.split(None, 3)
    start, length, what = float(start), float(length), what.strip()
    part(old, name, start, length, "OLD SINE", what, (240, 200, 120), "old")
    card(what + ": now the new sine", 0.6)
    part(new, name, start, length, "NEW SINE", what, (110, 225, 205), "new")
    card("", 0.8)
o = wave.open(os.path.join(out, "film.wav"), "wb")
o.setnchannels(2)
o.setsampwidth(2)
o.setframerate(FS)
o.writeframes(bytes(sound))
o.close()
print("film.py: %d frames, %.1f s" % (frames[0], len(sound) / 4 / FS))
