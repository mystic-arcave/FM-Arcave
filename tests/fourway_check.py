# SPDX-License-Identifier: GPL-3.0-only
# tests/fourway_test.sh: the music room's four-way view, ALL FOUR (tests/scripts/fourway.txt), from its log and screens
#   python3 tests/fourway_check.py build/host/fourway.log build/host/fourway
import re, sys
from PIL import Image
log, base = sys.argv[1], sys.argv[2]
L = open(log).read().splitlines()
bad = []
def need(cond, what):
    if not cond: bad.append(what)
def has(s): return any(s in l for l in L)
# opened from the room, from inside an instrument, from the pool; HOME in it is the room
for s in ("ALL FOUR: open from the room, ROOTS chosen", "ALL FOUR: open from THE GEODE, THE GEODE chosen",
          "ALL FOUR: open from THE POOL, THE POOL chosen", "ALL FOUR: closed, the room"):
    need(has(s), "no line: " + s)
# SELECT round the five places, both ways
sel = [l.split("SELECT, ")[1] for l in L if "ALL FOUR: SELECT, " in l]
want = ["THE GEODE", "THE POOL", "MUSHROOM RACK", "CRYSTAL SEAM", "ROOTS", "CRYSTAL SEAM", "MUSHROOM RACK", "THE POOL", "THE GEODE", "ROOTS"]
need(sel[:10] == want, "SELECT went %s, not %s" % (sel[:10], want))
# a knob turned in the view changes what the same turn changes with the one open
st = [(int(m.group(1)), m.group(2)) for m in (re.match(r"\s*(\d+) ms  room state: (.*)", l) for l in L) if m]
def at(t): return [s for (u, s) in st if u <= t][-1]
def part(s, name): return [p for p in s.split(" | ") if p.startswith(name)][0]
S0, S1 = at(9300), at(9800)
need(S0 != S1, "KNOB 2 in the view on THE GEODE changed nothing")
need(part(S0, "THE GEODE") != part(S1, "THE GEODE") and S0.replace(part(S0, "THE GEODE"), "") == S1.replace(part(S1, "THE GEODE"), ""),
     "KNOB 2 in the view changed something not THE GEODE's")
need(at(11600) == S0, "THE GEODE open, KNOB 2 back: not the state before the view's turn")
need(at(12200) == S1, "THE GEODE open, KNOB 2 again: not the state the view's turn gave")
S2 = at(13200)
need(S2 != S1, "KNOB 2 in the view on the dish changed nothing")
need(at(14800) == S1, "THE POOL open, KNOB 2 back: not the state before the view's turn")
need(at(15200) == S2, "THE POOL open, KNOB 2 again: not the state the view's turn gave")
# ROOTS stopped at 4.8 s, started at 7 s: its level falls and comes back, the others go on
lv = [(int(m.group(1)), [int(m.group(k)) for k in (2, 3, 4, 5)]) for m in (re.match(r"\s*(\d+) ms  ALL FOUR: levels (\d+) (\d+) (\d+) (\d+),", l) for l in L) if m]
def lat(t): return [v for (u, v) in lv if u <= t][-1]
need(min(lat(t)[0] for t in (2100, 3100, 4200)) > 120, "ROOTS playing but its level low: %s" % [lat(t)[0] for t in (2100, 3100, 4200)])
need(lat(6750)[0] < 40, "ROOTS stopped but its level %d" % lat(6750)[0])
need(max(lat(6750)[1:]) > 60, "the other three silent while ROOTS was stopped: %s" % lat(6750))
need(lat(8300)[0] > 120, "ROOTS started again but its level %d" % lat(8300)[0])
# and the box shows it: ROOTS's box (top left) dim and grey stopped, bright and coloured playing, never black
def box(t):
    im = Image.open("%s-%d.ppm" % (base, t)).convert("RGB")
    px = [im.getpixel((x, y)) for x in range(4, 116, 2) for y in range(8, 114, 2)]
    lum = sum(0.3 * r + 0.59 * g + 0.11 * b for r, g, b in px) / len(px)
    sat = sum(max(p) - min(p) for p in px) / len(px)
    return lum, sat
(l0, s0), (l1, s1), (l2, s2) = box(2600), box(6800), box(9000)
need(l1 < 0.6 * min(l0, l2), "ROOTS's box not dimmer stopped: %.1f vs %.1f, %.1f" % (l1, l0, l2))
need(s1 < 0.5 * min(s0, s2), "ROOTS's box not greyer stopped: %.1f vs %.1f, %.1f" % (s1, s0, s2))
need(l1 > 6, "ROOTS's box black when stopped (%.1f): it should be dim and grey" % l1)
# each box its instrument's own picture, half size (Ben 2026-11-30, "more detailed"): inside it (clear of its name and
# the dish) many pixels apart from its ground, and moving: 200 ms on, a good many of them changed
def inner(im, b):
    x0, y0 = (121 if b & 1 else 1), (123 if b & 2 else 5)
    return [im.getpixel((x, y)) for y in range(y0 + 16, y0 + 96) for x in range(x0 + 4, x0 + 114)
            if (x - 120) ** 2 + (y - 120) ** 2 > 36 ** 2]
ia, ib = (Image.open("%s-%d.ppm" % (base, t)).convert("RGB") for t in (2600, 2800))
NAMES = ("ROOTS", "THE GEODE", "MUSHROOM RACK", "CRYSTAL SEAM")
detail = []
for b in range(4):
    pa, pb = inner(ia, b), inner(ib, b)
    ground = max(set(pa), key=pa.count)
    n = sum(1 for p in pa if sum(abs(p[i] - ground[i]) for i in range(3)) > 60)
    mv = sum(1 for p, q in zip(pa, pb) if sum(abs(p[i] - q[i]) for i in range(3)) > 60)
    detail.append("%s %d/%d" % (NAMES[b], n, mv))
    need(n > 250, "%s's box shows too little (%d pixels apart from its ground): not its picture" % (NAMES[b], n))
    need(mv > 15, "%s's box still over 200 ms (%d pixels changed): not its picture as it plays" % (NAMES[b], mv))
for b in bad: print("FAIL fourway: " + b)
if not bad: print("fourway: opened from the room, an instrument and the pool; SELECT round all five; KNOB 2 as with THE GEODE and THE POOL open; ROOTS's level and box %.0f/%.0f -> %.0f/%.0f stopped -> %.0f/%.0f; each box its own picture (detail/moving: %s)" % (l0, s0, l1, s1, l2, s2, ", ".join(detail)))
sys.exit(1 if bad else 0)
