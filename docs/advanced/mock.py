# SPDX-License-Identifier: GPL-3.0-only
# F8 mock screens (the plan in docs/ADVANCED.md, before any build): the choice at the jukebox, and the advanced
# recording's screens. Drawn with PIL's own font, not the game's: they show the layout and the words, not the pixels.
#   python3 docs/advanced/mock.py OUTDIR        (writes the .png files and steps.gif, each 480 x 480: 240 x 240 twice)
import math, os, sys
from PIL import Image, ImageDraw

BG, TEXT, MUTE, RIM, PANEL = (0, 0, 0), (255, 255, 255), (142, 153, 166), (127, 230, 210), (11, 20, 24)
REC, GREEN, AMBER = (255, 69, 58), (53, 208, 92), (255, 214, 40)
TRK = [(255, 214, 40), (226, 72, 200), (24, 192, 200), (127, 230, 210), (86, 104, 230)]   # the KIT, then tracks 1-4
SND = ["KIT", "HOLLOW", "PLUCK", "CHOIR", "GLASS"]
NT = 5
S = 2


def new():
    im = Image.new("RGB", (240, 240), BG)
    return im, ImageDraw.Draw(im)


def dim(c, k):
    return tuple(int(v * k) for v in c)


def save(im, out, name):
    im.resize((240 * S, 240 * S), Image.NEAREST).save(os.path.join(out, name))


def foot(d, a, b=None):
    d.text((120, 218 if b else 226), a, fill=MUTE, anchor="mt")
    if b:
        d.text((120, 229), b, fill=MUTE, anchor="mt")


def crystal(d, x, y, load):                    # the sound-load crystal: teal, amber from 70 %, red from 85 %
    c = RIM if load < 70 else AMBER if load < 85 else REC
    d.polygon([(x, y - 6), (x + 4, y), (x, y + 6), (x - 4, y)], outline=c, fill=dim(c, load / 110.0))


# ------------------------------------------------------------------ the song the mocks show
# pat[track][pattern] = [(step 0-15, pitch 0-11, length in steps, tone locked?)]
pat = [
    {0: [(0, 0, 1, 0), (4, 2, 1, 0), (8, 0, 1, 0), (10, 0, 1, 0), (12, 2, 1, 0)] + [(s, 5, 1, 0) for s in range(2, 16, 4)],
     1: [(0, 0, 1, 0), (4, 2, 1, 0), (7, 0, 1, 0), (8, 0, 1, 0), (12, 2, 1, 0), (14, 2, 1, 1), (15, 2, 1, 1)]},
    {0: [(0, 1, 3, 0), (3, 1, 1, 0), (6, 4, 2, 0), (10, 3, 2, 0), (14, 1, 2, 0)], 1: [(0, 0, 6, 0), (8, 3, 4, 0), (12, 4, 4, 0)]},
    {0: [(0, 6, 1, 0), (3, 8, 1, 1), (6, 9, 2, 0), (9, 11, 1, 0), (11, 9, 1, 0), (14, 8, 2, 1)],
     1: [(0, 9, 2, 0), (4, 8, 2, 0), (8, 6, 4, 1)], 2: [(2, 11, 1, 0), (5, 9, 1, 0), (8, 8, 1, 0), (11, 6, 1, 0), (12, 8, 4, 0)]},
    {0: [(0, 4, 16, 0), (0, 7, 16, 0), (0, 9, 16, 0)], 1: [(0, 3, 16, 0), (0, 6, 16, 0), (0, 10, 16, 0)]},
    {0: [(s, 10 - (s // 2) % 4, 1, 0) for s in range(0, 16, 2)]},
]
chain = [
    [0, 0, 0, 1, 0, 0, 0, 1], [0, 0, 1, 1, 0, 0, 1, 1], [None, None, 0, 1, 0, 2, 0, 1],
    [None, None, None, None, 0, 0, 1, 1], [None, None, None, None, None, None, 0, 0],
]
BARS = 8


def steps(t, out=None, name=None, rec=False):
    """THE STEPS: the dish with a ring for each track (one turn = the bar in hand), and the track in hand's strip."""
    im, d = new()
    trk, bar, cur = 2, 4, 6                     # the track in hand, the bar in hand (0-based), the step in hand
    phase = (t / 2000.0) % 1.0                  # the needle: one turn a bar
    d.text((6, 4), "TRACK 2", fill=TRK[trk]); d.text((54, 4), "PLUCK", fill=TEXT)
    d.text((234, 4), "BAR 5 OF 8", fill=TEXT, anchor="ra")
    d.text((6, 15), "A MINOR PENTA", fill=MUTE); d.text((222, 15), "96 BPM", fill=MUTE, anchor="ra")
    crystal(d, 230, 21, 46)
    cx, cy = 120, 104
    d.ellipse((cx - 80, cy - 80, cx + 80, cy + 80), fill=PANEL, outline=dim(RIM, 0.5))
    for k in range(NT):                         # the KIT's ring outermost
        r = 74 - k * 13
        col = TRK[k]
        d.ellipse((cx - r, cy - r, cx + r, cy + r), outline=dim(col, 0.9 if k == trk else 0.28))
        p = chain[k][bar] if bar < len(chain[k]) else None
        for (s, pitch, ln, lock) in (pat[k].get(p, []) if p is not None else []):
            a0 = s / 16.0 * 2 * math.pi - math.pi / 2
            if ln > 1:                          # a held note: an arc along the ring
                d.arc((cx - r, cy - r, cx + r, cy + r), math.degrees(a0), math.degrees(a0) + ln * 22.5 - 6, fill=col, width=3)
            x, y = cx + r * math.cos(a0), cy + r * math.sin(a0)
            lit = abs(((phase * 16 - s) + 16) % 16) < 0.8
            d.ellipse((x - 3, y - 3, x + 3, y + 3), fill=TEXT if lit else col)
    for s in range(16):                         # the sixteen steps' ticks round the rim, the beats longer
        a = s / 16.0 * 2 * math.pi - math.pi / 2
        r0 = 78 if s % 4 else 76
        d.line((cx + r0 * math.cos(a), cy + r0 * math.sin(a), cx + 81 * math.cos(a), cy + 81 * math.sin(a)), fill=MUTE)
    a = cur / 16.0 * 2 * math.pi - math.pi / 2   # the step in hand: a bright spoke on the track in hand's ring
    r = 74 - trk * 13
    x, y = cx + r * math.cos(a), cy + r * math.sin(a)
    d.ellipse((x - 6, y - 6, x + 6, y + 6), outline=TEXT)
    a = phase * 2 * math.pi - math.pi / 2       # the needle
    d.line((cx, cy, cx + 80 * math.cos(a), cy + 80 * math.sin(a)), fill=REC if rec else GREEN)
    d.ellipse((cx - 9, cy - 9, cx + 9, cy + 9), fill=(70, 74, 80), outline=TEXT)   # Rock at the hub
    d.point((cx - 3, cy - 2), fill=TEXT); d.point((cx + 3, cy - 2), fill=TEXT)
    if rec:
        d.ellipse((8, 30, 16, 38), fill=REC); d.text((20, 29), "RECORDING", fill=REC)
    # the strip: the track in hand's bar, sixteen steps across, the pitch up the side
    X, Y, W, H = 22, 190, 196, 24
    d.rectangle((X, Y, X + W, Y + H), outline=dim(TRK[trk], 0.5))
    for s in range(1, 16):
        d.line((X + s * W / 16, Y + 1, X + s * W / 16, Y + H - 1), fill=(34, 38, 44) if s % 4 else (70, 76, 86))
    for (s, pitch, ln, lock) in pat[trk][chain[trk][bar]]:
        x0 = X + s * W / 16 + 1; yy = Y + H - 3 - pitch * (H - 5) / 11
        d.rectangle((x0, yy - 1, x0 + ln * W / 16 - 3, yy + 1), fill=TRK[trk])
        if lock:                                # a note with a TONE of its own: a spark over it
            d.point((x0 + 2, yy - 4), fill=AMBER); d.point((x0 + 1, yy - 3), fill=AMBER); d.point((x0 + 3, yy - 3), fill=AMBER)
    x0 = X + cur * W / 16
    d.rectangle((x0, Y - 2, x0 + W / 16, Y + H + 2), outline=TEXT)
    d.rectangle((X + phase * W, Y, X + phase * W, Y + H), fill=REC if rec else GREEN)
    d.text((120, 175), "STEP 7   A4   LENGTH 2   LEVEL 6   TONE 9", fill=TEXT, anchor="mt")
    foot(d, "KNOB 1 LENGTH  2 LEVEL  3 TONE  4 CHANCE")
    if out:
        save(im, out, name)
    return im


def choice(out, name, sel, have_song=True):
    im, d = new()
    d.text((120, 8), "RE-RECORD SONG", fill=TEXT, anchor="mt")
    d.text((120, 22), "HOW DO YOU WANT TO RECORD?", fill=RIM, anchor="mt")
    for i, (x, title) in enumerate(((62, "NORMAL"), (178, "ADVANCED"))):
        on = i == sel
        d.rounded_rectangle((x - 52, 40, x + 52, 176), radius=6, fill=PANEL, outline=TEXT if on else (50, 56, 64))
        cy = 92
        if i == 0:                              # the dish as it is: one ring of notes
            d.ellipse((x - 34, cy - 34, x + 34, cy + 34), outline=RIM)
            for k in range(7):
                a = k * 0.9 - 1.2
                d.ellipse((x + 26 * math.cos(a) - 3, cy + 26 * math.sin(a) - 3, x + 26 * math.cos(a) + 3, cy + 26 * math.sin(a) + 3), fill=TRK[k % 5])
        else:                                   # the dish lifted: five rings under it
            for k in range(NT):
                r = 36 - k * 6
                d.ellipse((x - r, cy - r, x + r, cy + r), outline=TRK[k])
                for j in range(2 + k % 3):
                    a = j * 1.7 + k
                    d.ellipse((x + r * math.cos(a) - 2, cy + r * math.sin(a) - 2, x + r * math.cos(a) + 2, cy + r * math.sin(a) + 2), fill=TRK[k])
        d.ellipse((x - 6, cy - 6, x + 6, cy + 6), fill=(70, 74, 80), outline=TEXT)
        d.text((x, 136), title, fill=TEXT if on else MUTE, anchor="mt")
        for j, line in enumerate((("PLAY IT, KEEP IT", "TWO BARS"), ("4 TRACKS AND A KIT", "UP TO 16 BARS"))[i]):
            d.text((x, 150 + j * 11), line, fill=MUTE, anchor="mt")
    if sel == 1:
        d.text((120, 184), "START:  < FROM YOUR SONG >" if have_song else "START:  EMPTY", fill=AMBER, anchor="mt")
        d.text((120, 197), "YOUR SONG STAYS UNTIL YOU KEEP A NEW ONE", fill=MUTE, anchor="mt")
    else:
        d.text((120, 184), "AS YOU KNOW IT", fill=MUTE, anchor="mt")
    foot(d, "SELECT: CHOOSE   PRESETS: START", "PLAY: GO     HOME: BACK")
    save(im, out, name)


def bars(out, name):
    """THE BARS: which pattern each track plays in each bar (the stepping stones' picture, for the jukebox)."""
    im, d = new()
    d.text((6, 4), "THE BARS", fill=TEXT); d.text((234, 4), "8 OF 16 BARS", fill=TEXT, anchor="ra")
    d.text((6, 15), "PRESETS: WHICH PATTERN", fill=MUTE)
    X, Y, CW, RH = 44, 44, 23, 28
    for b in range(8):
        d.text((X + b * CW + CW // 2, Y - 11), str(b + 1), fill=MUTE if b != 4 else TEXT, anchor="mt")
    for k in range(NT):
        y = Y + k * RH
        d.text((4, y + 7), SND[k][:5], fill=TRK[k])
        for b in range(8):
            p = chain[k][b]
            x = X + b * CW
            if p is None:
                d.line((x + 6, y + 12, x + CW - 8, y + 12), fill=(40, 46, 54))
                continue
            d.rounded_rectangle((x + 1, y + 2, x + CW - 3, y + RH - 4), radius=4, fill=dim(TRK[k], 0.25 + 0.12 * p), outline=TRK[k])
            d.text((x + CW // 2 - 1, y + 6), "ABCDEFGHIJKLMNOP"[p], fill=TEXT, anchor="mt")
            for (s, pitch, ln, lock) in pat[k].get(p, [])[:6]:
                d.point((x + 3 + s, y + RH - 7), fill=TEXT)
        if k == 2:
            x = X + 4 * CW
            d.rounded_rectangle((x - 1, y, x + CW - 1, y + RH - 2), radius=5, outline=TEXT)
    hx = X + 4 * CW + CW // 2                   # Rock hops along the top over the bar that plays
    d.ellipse((hx - 5, Y - 26, hx + 5, Y - 16), fill=(70, 74, 80), outline=TEXT)
    d.text((120, 196), "TRACK 2  BAR 5  PATTERN A, AS BARS 3, 7", fill=TEXT, anchor="mt")
    foot(d, "SELECT <->   ALGORITHM UP DOWN", "EDIT: OWN COPY  OCT: LENGTH  SEQ: STEPS")
    save(im, out, name)


def tabs(d, on):
    names = ["VOICE", "MIX", "CHAMBERS", "SONG"]
    x = 6
    for i, n in enumerate(names):
        w = 8 + len(n) * 6
        d.rounded_rectangle((x, 4, x + w, 18), radius=3, fill=PANEL if i == on else BG, outline=TEXT if i == on else (50, 56, 64))
        d.text((x + w // 2, 6), n, fill=TEXT if i == on else MUTE, anchor="mt")
        x += w + 4


def rows(d, items, sel, y0=30, rh=17, col=TEXT):
    for i, (k, v, bar) in enumerate(items):
        y = y0 + i * rh
        if i == sel:
            d.rounded_rectangle((4, y - 2, 236, y + rh - 4), radius=3, fill=PANEL, outline=RIM)
        d.text((10, y), k, fill=TEXT if i == sel else MUTE)
        d.text((150 if bar is not None else 230, y), v, fill=col if i == sel else TEXT, anchor="ra")
        if bar is not None:
            d.rectangle((158, y + 2, 230, y + 9), outline=(50, 56, 64))
            d.rectangle((158, y + 2, 158 + int(72 * bar), y + 9), fill=col)


def voice(out, name):
    im, d = new(); tabs(d, 0)
    d.text((236, 6), "TRACK 2", fill=TRK[2], anchor="ra")
    rows(d, [("SOUND", "PLUCK", None), ("TONE", "9", 9 / 15), ("OCTAVE", "+1", None), ("MOVE", "VIBRATO", 4 / 8),
             ("ATTACK", "0", 0), ("RELEASE", "3", 3 / 8), ("DRIVE", "2", 2 / 8), ("TO THE CHAMBERS", "6", 6 / 8)], 1, col=TRK[2])
    d.text((120, 172), "TONE: HOW HARD THE STRING IS PLUCKED", fill=MUTE, anchor="mt")
    d.text((120, 186), "KEYS PLAY THE TRACK WHILE YOU TURN", fill=MUTE, anchor="mt")
    foot(d, "SELECT: TABS   ALGORITHM: ROWS", "PRESETS: VALUE  OCT: TRACK  HOME: BACK")
    save(im, out, name)


def mix(out, name):
    im, d = new(); tabs(d, 1)
    d.text((62, 24), "LEVEL", fill=MUTE, anchor="mt"); d.text((108, 24), "PAN", fill=MUTE, anchor="mt")
    d.text((154, 24), "ECHO", fill=MUTE, anchor="mt"); d.text((204, 24), "REVERB", fill=MUTE, anchor="mt")
    vals = [(7, 8, 0, 1), (6, 8, 0, 0), (6, 11, 4, 2), (4, 8, 2, 6), (5, 4, 5, 3)]
    for k in range(NT):
        y = 42 + k * 28
        if k == 2:
            d.rounded_rectangle((2, y - 3, 238, y + 18), radius=3, fill=PANEL, outline=RIM)
        d.text((6, y - 2 if k == 1 else y), SND[k][:5], fill=TRK[k])
        if k == 1:
            d.text((6, y + 8), "MUTED", fill=REC)
        for j, v in enumerate(vals[k]):
            x = 44 + j * 47
            if j == 1:                          # pan: a mark on a line
                d.line((x, y + 7, x + 36, y + 7), fill=(50, 56, 64)); d.rectangle((x + v * 36 // 16 - 1, y + 3, x + v * 36 // 16 + 1, y + 11), fill=TRK[k])
            else:
                for p in range(8):
                    d.rectangle((x + p * 4.5, y + 2, x + p * 4.5 + 3, y + 12), fill=TRK[k] if p < v else (30, 34, 40))
    foot(d, "ALGORITHM: TRACK   KNOB 1-4: LEVELS", "PRESETS: PLAYS, MUTED, ALONE")
    save(im, out, name)


def chambers(out, name):
    im, d = new(); tabs(d, 2)
    # the picture: the six tracks' streams run into chamber 1, on into chamber 2, and out; echo and reverb beside
    for k in range(NT):
        y = 36 + k * 8
        d.line((8, y, 40, y), fill=TRK[k]); d.line((40, y, 54, 52), fill=dim(TRK[k], 0.7))
    for i, (x, nm, lv, on) in enumerate(((54, "SHIMMER", 5, True), (140, "PUMP", 3, False))):
        d.rounded_rectangle((x, 30, x + 72, 76), radius=10, fill=PANEL, outline=TEXT if on else RIM)
        d.text((x + 36, 34), "CHAMBER %d" % (i + 1), fill=MUTE, anchor="mt")
        d.text((x + 36, 46), nm, fill=TEXT, anchor="mt")
        for p in range(8):
            d.rectangle((x + 14 + p * 6, 62, x + 18 + p * 6, 70), fill=AMBER if p < lv else (30, 34, 40))
    d.line((126, 53, 140, 53), fill=TEXT); d.line((212, 53, 232, 53), fill=TEXT); d.polygon([(232, 49), (238, 53), (232, 57)], fill=TEXT)
    rows(d, [("CHAMBER 1", "SHIMMER", 5 / 8), ("CHAMBER 2", "PUMP", 3 / 8), ("ECHO", "3 / 16", 4 / 8), ("ECHO COMES BACK", "5", 5 / 8),
             ("REVERB", "LARGE", 6 / 8), ("WHOLE SONG'S DRIVE", "0", 0)], 0, y0=88, col=AMBER)
    crystal(d, 12, 196, 74); d.text((22, 191), "SOUND LOAD 74 %", fill=AMBER)
    d.text((120, 204), "GRAINS IS OUT: IT NEEDS THE ECHO'S ROOM", fill=MUTE, anchor="mt")
    foot(d, "ALGORITHM: ROWS   PRESETS: WHICH", "KNOB 1: HOW MUCH   SELECT: TABS")
    save(im, out, name)


def song(out, name):
    im, d = new(); tabs(d, 3)
    rows(d, [("TEMPO", "96", None), ("SWING", "58 %", 8 / 25), ("KEYS PLAY", "A MINOR PENTA", None), ("THE BAR", "16 SIXTEENTHS", None), ("LENGTH", "8 BARS", 8 / 16),
             ("REC SNAPS TO", "SIXTEENTHS", None), ("CLICK", "WHILE RECORDING", None),
             ("SONG IS", "71 % FULL", 0.71), ("SHARE IT", "ON THE SAVES PAGE", None)], 2, y0=30, rh=18)
    foot(d, "ALGORITHM: ROWS   PRESETS: VALUE", "SELECT: TABS     HOME: BACK")
    save(im, out, name)



HITS = ["THUD", "CRACK", "CLAP", "TICK", "HISS", "DRUM", "KNOCK", "BELL"]   # the cave kit's eight hits
HCOL = [(255, 214, 40), (255, 150, 60), (255, 110, 140), (226, 72, 200), (150, 62, 222), (86, 104, 230), (24, 192, 200), (127, 230, 210)]


def kit(out, name):
    """EDIT on the KIT: the eight hits down the left, the hit in hand's values at the right."""
    im, d = new()
    d.text((6, 4), "THE KIT", fill=TRK[0]); d.text((234, 4), "CAVE KIT, CHANGED", fill=TEXT, anchor="ra")
    for i, h in enumerate(HITS):
        y = 24 + i * 19
        on = i == 5
        d.rounded_rectangle((4, y, 66, y + 16), radius=3, fill=PANEL if on else BG, outline=HCOL[i] if on else (50, 56, 64))
        d.ellipse((8, y + 4, 16, y + 12), fill=HCOL[i]); d.text((20, y + 3), h, fill=TEXT if on else MUTE)
    vals = [("MADE OF", "SKIN", None), ("TUNE", "D2 +20", 0.38), ("FALL", "5", 5 / 8), ("LENGTH", "4", 4 / 8), ("TONE", "6", 6 / 15),
            ("BREATH", "2", 2 / 8), ("LEVEL", "7", 7 / 8), ("PAN", "LEFT 3", None), ("STOPS", "NOTHING", None)]
    for i, (k, v, bar) in enumerate(vals):
        y = 24 + i * 16
        if i == 1:
            d.rounded_rectangle((72, y - 2, 236, y + 12), radius=3, fill=PANEL, outline=RIM)
        d.text((76, y), k, fill=TEXT if i == 1 else MUTE)
        d.text((170 if bar is not None else 232, y), v, fill=HCOL[5] if i == 1 else TEXT, anchor="ra")
        if bar is not None:
            d.rectangle((176, y + 2, 232, y + 9), outline=(50, 56, 64)); d.rectangle((176, y + 2, 176 + int(56 * bar), y + 9), fill=HCOL[5])
    # the hit's shape: its pitch falling and its loudness dying away
    d.rectangle((72, 172, 236, 200), outline=(40, 46, 54))
    for x in range(160):
        t = x / 160.0
        d.point((74 + x, 176 + int(18 * (1 - math.exp(-t * 7)))), fill=HCOL[5])
        d.point((74 + x, 198 - int(20 * math.exp(-t * 4))), fill=MUTE)
    foot(d, "A KEY PICKS THE HIT   PRESETS: VALUE", "KNOB 1 TUNE  2 FALL  3 LENGTH  4 TONE")
    save(im, out, name)


def euclid_hits(k, n, rot=0):
    return [((i * k) % n) < k for i in range(n)][-rot % n:] + [((i * k) % n) < k for i in range(n)][:-rot % n] if n else []


def euclid(out, name):
    """EUCLID on the KIT: a ring for each hit that has a rhythm, the hit in hand bright (as JIANT draws it)."""
    im, d = new()
    for i, n in enumerate(["RHYTHMS", "EUCLID", "MORE"]):
        x = 6 + i * 62
        d.rounded_rectangle((x, 4, x + 58, 18), radius=3, fill=PANEL if i == 1 else BG, outline=TEXT if i == 1 else (50, 56, 64))
        d.text((x + 29, 6), n, fill=TEXT if i == 1 else MUTE, anchor="mt")
    d.text((236, 6), "KIT", fill=TRK[0], anchor="ra")
    cx, cy = 84, 108
    lanes = [(0, 4, 16, 0), (1, 2, 16, 4), (3, 7, 12, 0), (6, 5, 8, 0), (7, 3, 8, 2)]     # hit, HITS, STEPS, ROTATE
    for j, (h, k, n, rot) in enumerate(lanes):
        r = 70 - j * 13
        on = j == 2
        d.ellipse((cx - r, cy - r, cx + r, cy + r), outline=dim(HCOL[h], 0.9 if on else 0.3))
        for s, hit in enumerate(euclid_hits(k, n, rot)):
            a = s / float(n) * 2 * math.pi - math.pi / 2
            x, y = cx + r * math.cos(a), cy + r * math.sin(a)
            if hit:
                d.ellipse((x - 3, y - 3, x + 3, y + 3), fill=HCOL[h] if on else dim(HCOL[h], 0.55))
            elif on:
                d.point((x, y), fill=MUTE)
    a = 0.3 * 2 * math.pi - math.pi / 2
    d.line((cx, cy, cx + 74 * math.cos(a), cy + 74 * math.sin(a)), fill=GREEN)
    d.ellipse((cx - 7, cy - 7, cx + 7, cy + 7), fill=(70, 74, 80), outline=TEXT)
    for j, (h, k, n, rot) in enumerate(lanes):
        y = 34 + j * 17
        on = j == 2
        if on:
            d.rounded_rectangle((154, y - 2, 238, y + 12), radius=3, fill=PANEL, outline=RIM)
        d.text((158, y), HITS[h], fill=HCOL[h] if on else dim(HCOL[h], 0.6)); d.text((235, y), "%d IN %d" % (k, n), fill=TEXT if on else MUTE, anchor="ra")
    d.text((200, 124), "TICK", fill=HCOL[3], anchor="mt")
    d.text((200, 137), "7 IN 12", fill=TEXT, anchor="mt")
    d.text((200, 150), "TURNED 0", fill=MUTE, anchor="mt")
    d.text((200, 163), "LOOSE 0", fill=MUTE, anchor="mt")
    d.text((120, 190), "12 STEPS IN A BAR OF 16: THREE AGAINST FOUR", fill=AMBER, anchor="mt")
    d.text((120, 203), "OCT+ ANOTHER   OCT- THE ONE BEFORE", fill=MUTE, anchor="mt")
    foot(d, "KNOB 1 HITS  2 STEPS  3 TURN  4 LOOSE", "PRESETS: WHICH HIT   HITS 0: YOURS BACK")
    save(im, out, name)


def rhythms(out, name):
    """RHYTHMS: the traditions down the left, the tradition in hand's rhythms at the right, the one in hand drawn."""
    im, d = new()
    for i, n in enumerate(["RHYTHMS", "EUCLID", "MORE"]):
        x = 6 + i * 62
        d.rounded_rectangle((x, 4, x + 58, 18), radius=3, fill=PANEL if i == 0 else BG, outline=TEXT if i == 0 else (50, 56, 64))
        d.text((x + 29, 6), n, fill=TEXT if i == 0 else MUTE, anchor="mt")
    trad = ["WEST AFRICA", "CUBA", "BRAZIL", "THE BALKANS", "ARAB RHYTHMS", "NORTH INDIA"]
    for i, t in enumerate(trad):
        y = 26 + i * 15
        if i == 4:
            d.rounded_rectangle((4, y - 2, 100, y + 11), radius=3, fill=PANEL, outline=RIM)
        d.text((8, y), t, fill=TEXT if i == 4 else MUTE)
    lst = ["MAQSUM", "BALADI", "SAIDI", "AYYUB", "MALFUF", "SAMAI, IN 10"]
    for i, t in enumerate(lst):
        y = 26 + i * 15
        if i == 0:
            d.rounded_rectangle((106, y - 2, 236, y + 11), radius=3, fill=PANEL, outline=TEXT)
        d.text((110, y), t, fill=TEXT if i == 0 else MUTE)
    # the rhythm in hand, as boxes: two lanes
    X, Y, W = 22, 134, 196
    d.text((X, Y - 14), "MAQSUM    8 STEPS, TWICE A BAR", fill=AMBER)
    for row, (hn, mask, hc) in enumerate((("KNOCK", [1, 3, 6, 9, 11, 14], HCOL[6]), ("THUD", [0, 4, 8, 12], HCOL[0]))):
        y = Y + row * 18
        for s in range(16):
            x = X + s * W / 16
            d.rectangle((x + 1, y, x + W / 16 - 2, y + 12), fill=hc if s in mask else (26, 30, 36), outline=(60, 66, 76) if s % 4 == 0 else None)
        d.text((X - 2, y + 1), hn[0], fill=hc, anchor="ra")
    d.text((120, 176), "DUM TEK . TEK DUM . TEK .", fill=MUTE, anchor="mt")
    d.text((120, 188), "DUM IS THE LOW HIT, TEK THE HIGH ONE.", fill=MUTE, anchor="mt")
    d.text((120, 203), "LAYS: THUD, KNOCK   KIT: SKIN AND CLAY", fill=TEXT, anchor="mt")
    foot(d, "ALGORITHM: WHERE FROM   PRESETS: WHICH", "PLAY: HEAR IT   REC: LAY IT IN THIS BAR")
    save(im, out, name)


def newer(out, name):
    """What the first public release shows for a song made by a later firmware (stage 0)."""
    im, d = new()
    d.rounded_rectangle((20, 86, 220, 150), radius=8, fill=PANEL, outline=RIM)
    d.text((120, 96), "NOW PLAYING", fill=MUTE, anchor="mt")
    d.text((120, 110), "YOUR SONG", fill=TEXT, anchor="mt")
    d.text((120, 128), "MADE WITH A NEWER FM-ARCAVE", fill=AMBER, anchor="mt")
    save(im, out, name)


if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.abspath(__file__))
    choice(out, "choice-normal.png", 0); choice(out, "choice-advanced.png", 1)
    steps(700, out, "steps.png"); steps(900, out, "steps-rec.png", rec=True)
    bars(out, "bars.png"); voice(out, "voice.png"); mix(out, "mix.png"); chambers(out, "chambers.png"); song(out, "song.png")
    newer(out, "newer.png"); kit(out, "kit.png"); euclid(out, "euclid.png"); rhythms(out, "rhythms.png")
    fr = [steps(t).resize((480, 480), Image.NEAREST) for t in range(0, 2000, 100)]
    fr[0].save(os.path.join(out, "steps.gif"), save_all=True, append_images=fr[1:], duration=100, loop=0)
