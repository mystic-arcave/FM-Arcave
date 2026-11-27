# docs/fx/latched.gif: what FX latched to the beat looks like, drawn over a frame of the course (docs/fx/course.ppm,
# from the host test "intro"). A mock of the plan in docs/FX.md, made before the code: the wave, retriggered on every
# beat at 112 BPM; FX held and KNOB 3 turned (its helper in at the top right edge), then PRESETS (left edge) to MOSAIC,
# then FX let go: the helpers go, the latch stays (the small LATCHED tab at the foot). Run: python3 docs/fx/make_gif.py
import math, os
from PIL import Image, ImageDraw, ImageChops
D = os.path.dirname(os.path.abspath(__file__))
base = Image.open(os.path.join(D, "course.ppm")).convert("RGB")
W = 240; BEAT = 60000 / 112; FPS = 25
PAD, TXT, MUTE, PANEL, CAP = (120, 240, 200), (230, 240, 240), (90, 100, 110), (14, 24, 30), (230, 90, 200)
def text(d, xy, s, c, sc=1):            # a 5x5-ish block font is not needed for a mock: PIL's default, small
    d.text(xy, s, fill=c)
def wave(img, p, q3, q2):
    src = img.copy(); out = img.copy(); amp = 14 * q3 / 50 * (1 - p)
    for y in range(W):
        dx = int(amp * math.sin(y * 0.09 * q2 / 50 + p * 6))
        out.paste(ImageChops.offset(src.crop((0, y, W, y + 1)), dx, 0), (0, y))   # (what leaves comes back in, as the firmware's)
    return out
def mosaic(img, p, q3):
    b = max(2, int((2 + (p if p < .5 else 1 - p) * 20) * q3 / 50))
    small = img.resize((W // b, W // b), Image.NEAREST); return small.resize((W, W), Image.NEAREST)
def tab(d, side, y, name, v, a):         # an edge helper: in from its edge, the knob's name and its value as a bar
    w = 74; x = (W - w * a) if side == "R" else (-w + w * a)
    d.rectangle([x, y, x + w - 1, y + 21], fill=PANEL, outline=PAD)
    text(d, (x + 5, y + 2), name, TXT); d.rectangle([x + 5, y + 14, x + w - 6, y + 16], fill=MUTE)
    d.rectangle([x + 5, y + 14, x + 5 + int((w - 11) * v / 100), y + 16], fill=PAD)
frames = []
for f in range(int(FPS * 6.0)):
    t = f * 1000 / FPS; p = (t % BEAT) / BEAT
    kind = "WAVE" if t < 3400 else "MOSAIC"
    q3 = 50 if t < 900 else min(90, 50 + (t - 900) / 25) if t < 2200 else 90
    img = wave(base, p, q3, 50) if kind == "WAVE" else mosaic(base, p, q3)
    d = ImageDraw.Draw(img)
    held = 600 < t < 4300
    if 900 < t < 3300:
        a = min(1, (t - 900) / 150) if t < 3000 else max(0, (3300 - t) / 300); tab(d, "R", 6, "KNOB 3  SIZE", q3, a)
    if 3000 < t < 4600:
        a = min(1, (t - 3000) / 150) if t < 4300 else max(0, (4600 - t) / 300); tab(d, "L", 40, "PRESETS  " + kind, 100, a)
    lab = "FX HELD" if held else "LATCHED"
    d.rectangle([92, 226, 148, 238], fill=PANEL, outline=CAP if held else PAD); text(d, (96, 227), lab, TXT)
    if p < .12: d.rectangle([0, 0, W - 1, W - 1], outline=PAD)   # the beat
    frames.append(img.resize((480, 480), Image.NEAREST))
frames[0].save(os.path.join(D, "latched.gif"), save_all=True, append_images=frames[1:], duration=int(1000 / FPS), loop=0)
print("docs/fx/latched.gif:", len(frames), "frames")
