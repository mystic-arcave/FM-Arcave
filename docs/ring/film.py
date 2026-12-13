# SPDX-License-Identifier: GPL-3.0-only
"""THE RING's film, the frames (film.sh runs it): each frame of `node tests/ring_test.mjs film DIR` (DIR/fNNNNN.rgb: the
FM-1's screen, then the game's, 240 x 240 each) as one PNG for make_mp4.swift: what is shown said at the TOP, the
computer's game at the left, the FM-1's own screen at the right, each twice its size. The sound (DIR/sound.f32, the
game's, stereo floats at 44100) becomes DIR/sound.wav. Stills NAME=FRAME go to OUTDIR as ring-NAME.png (the FM-1's
screen alone, three times its size).
    film.py DIR OUTDIR [NAME=FRAME ...]"""
import sys, os, glob, struct, wave, array
from PIL import Image, ImageDraw, ImageFont
src, out = sys.argv[1], sys.argv[2]
stills = {int(v): k for k, v in (a.split("=") for a in sys.argv[3:])}
W, H, S = 1040, 640, 480
def font(n):
    for p in ("/System/Library/Fonts/HelveticaNeue.ttc", "/System/Library/Fonts/Helvetica.ttc"):
        if os.path.exists(p): return ImageFont.truetype(p, n)
    return ImageFont.load_default()
F1, F2 = font(24), font(17)
caps = []
for line in open(os.path.join(src, "captions.txt")):
    n, _, t = line.rstrip("\n").partition("\t"); caps.append((int(n), t))
def cap(n):
    t = ""
    for at, s in caps:
        if at <= n: t = s
    return t
def wrap(d, t, w):
    lines, cur = [], ""
    for word in t.split():
        if d.textlength((cur + " " + word).strip(), font=F1) > w and cur: lines.append(cur); cur = word
        else: cur = (cur + " " + word).strip()
    return lines + ([cur] if cur else [])
png = os.path.join(src, "png"); os.makedirs(png, exist_ok=True)
for old in glob.glob(os.path.join(png, "*.png")): os.remove(old)
files = sorted(glob.glob(os.path.join(src, "f[0-9]*.rgb")))
for n, path in enumerate(files):
    b = open(path, "rb").read()
    fm1 = Image.frombytes("RGB", (240, 240), b[:172800]); game = Image.frombytes("RGB", (240, 240), b[172800:])
    im = Image.new("RGB", (W, H), (12, 13, 16)); d = ImageDraw.Draw(im)
    for i, line in enumerate(wrap(d, cap(n), W - 80)[:2]): d.text((W // 2, 30 + i * 32), line, font=F1, fill=(244, 240, 230), anchor="mm")
    d.text((30 + S // 2, 112), "THE COMPUTER: THE GAME AND ITS SOUND", font=F2, fill=(130, 140, 155), anchor="mm")
    d.text((W - 30 - S // 2, 112), "THE FM-1 IN YOUR HANDS: ITS OWN SCREEN", font=F2, fill=(130, 140, 155), anchor="mm")
    im.paste(game.resize((S, S), Image.NEAREST), (30, 135)); im.paste(fm1.resize((S, S), Image.NEAREST), (W - 30 - S, 135))
    im.save(os.path.join(png, "%05d.png" % n), compress_level=1)
    if n in stills: fm1.resize((720, 720), Image.NEAREST).save(os.path.join(out, "%s-%s.png" % (os.environ.get("LOOK", "ring"), stills[n])))
raw = array.array("f"); raw.frombytes(open(os.path.join(src, "sound.f32"), "rb").read())
pcm = array.array("h", (max(-32767, min(32767, int(v * 32767))) for v in raw))
w = wave.open(os.path.join(src, "sound.wav"), "wb"); w.setnchannels(2); w.setsampwidth(2); w.setframerate(44100); w.writeframes(pcm.tobytes()); w.close()
print("film.py: %d frames, %.1f s of sound" % (len(files), len(raw) / 2 / 44100))
