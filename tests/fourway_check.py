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
# opened from the room, from inside an instrument, from the room by the pool; HOME in it is THE POOL
for s in ("ALL FOUR: open from the room, ROOTS chosen", "ALL FOUR: open from THE GEODE, THE GEODE chosen",
          "ALL FOUR: open from the room, THE POOL chosen", "ALL FOUR: closed, THE POOL"):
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
# and the box shows it (2026-12-08, Ben: "each box had on their left or right perimeter edge an output volume bar", in
# place of the whole box going dim and grey, which had every pixel of it sent to the screen again whenever its
# loudness moved): the bar up ROOTS's outer edge (top left box, its left edge) well up playing, empty stopped; the
# box's own picture as bright and as coloured stopped as playing
# and across each bar a mark where that instrument's volume is set (2026-12-08, Ben: "a small simple marker ... what the
# maximum volume is set to. That way even if no sounds are playing I can see the volume the instruments have each been
# set to"): two bright rows the whole width of the bar's well, at the square root of its level in the pool (16: the top)
import math
def level(i, t): return int(part(at(t), NAMES[i]).split(" m")[1].split(",")[0])
def mark_rows(i, t):
    y0 = 123 if i & 2 else 5
    top = y0 + 2 + 106 - math.isqrt(min(level(i, t), 16) * 106 * 106 // 16)
    return (top, top + 1)
NAMES = ("ROOTS", "THE GEODE", "MUSHROOM RACK", "CRYSTAL SEAM")
def mark(i, t):
    im = Image.open("%s-%d.ppm" % (base, t)).convert("RGB")
    x, y0 = (233 if i & 1 else 3), (123 if i & 2 else 5)          # (the well's outer column: the bar itself never reaches it)
    rows = tuple(y for y in range(y0 + 2, y0 + 110) if min(im.getpixel((x, y))) > 150)
    need(rows == mark_rows(i, t), "%s's volume mark at %d ms is at rows %s, not %s (its level %d of 16)" % (NAMES[i], t, rows, mark_rows(i, t), level(i, t)))
    return rows
for i in range(4): mark(i, 2600)
m_stop = mark(0, 6800)                                             # (ROOTS stopped and silent: its mark where it was)
g0, g1 = mark(1, 2600), mark(1, 15800)                             # (THE GEODE's volume turned up at the dish at 13 s: its mark higher)
need(level(1, 15800) == level(1, 2600) + 1 and g1 and g0 and g1[0] < g0[0], "THE GEODE's volume turned up (%d -> %d) but its mark went from rows %s to %s" % (level(1, 2600), level(1, 15800), g0, g1))
def box(t):
    im = Image.open("%s-%d.ppm" % (base, t)).convert("RGB")
    px = [im.getpixel((x, y)) for x in range(10, 116, 2) for y in range(8, 114, 2)]
    lum = sum(0.3 * r + 0.59 * g + 0.11 * b for r, g, b in px) / len(px)
    sat = sum(max(p) - min(p) for p in px) / len(px)
    col = [im.getpixel((5, y)) for y in range(8, 114) if y not in mark_rows(0, t)]   # (a column of the bar, top to bottom, but for the mark across it)
    lit = [max(p) > 120 for p in col]
    need(lit == sorted(lit), "ROOTS's bar at %d ms is not one piece standing on the bottom" % t)
    return lum, sat, sum(lit)
(l0, s0, b0), (l1, s1, b1), (l2, s2, b2) = box(2600), box(6800), box(9000)
need(min(b0, b2) > 40, "ROOTS playing but its bar low: %d and %d of 106 rows" % (b0, b2))
need(b1 < 16, "ROOTS stopped but its bar still %d of 106 rows" % b1)
need(l1 > 0.75 * min(l0, l2), "ROOTS's box dimmer stopped (%.1f vs %.1f, %.1f): the bar says how loud, the picture stays" % (l1, l0, l2))
need(s1 > 0.75 * min(s0, s2), "ROOTS's box greyer stopped (%.1f vs %.1f, %.1f): the bar says how loud, the picture stays" % (s1, s0, s2))
# each box its instrument's own picture, half size (Ben 2026-11-30, "more detailed"): inside it (clear of its name and
# the dish) many pixels apart from its ground, and moving: 200 ms on, a good many of them changed
def inner(im, b):
    x0, y0 = (121 if b & 1 else 1), (123 if b & 2 else 5)
    return [im.getpixel((x, y)) for y in range(y0 + 16, y0 + 96) for x in range(x0 + 4, x0 + 114)
            if (x - 120) ** 2 + (y - 120) ** 2 > 36 ** 2]
ia, ib = (Image.open("%s-%d.ppm" % (base, t)).convert("RGB") for t in (2600, 2800))
detail = []
for b in range(4):
    pa, pb = inner(ia, b), inner(ib, b)
    ground = max(set(pa), key=pa.count)
    n = sum(1 for p in pa if sum(abs(p[i] - ground[i]) for i in range(3)) > 60)
    mv = sum(1 for p, q in zip(pa, pb) if sum(abs(p[i] - q[i]) for i in range(3)) > 60)
    detail.append("%s %d/%d" % (NAMES[b], n, mv))
    need(n > 250, "%s's box shows too little (%d pixels apart from its ground): not its picture" % (NAMES[b], n))
    need(mv > 15, "%s's box still over 200 ms (%d pixels changed): not its picture as it plays" % (NAMES[b], mv))
# PLAY in the view (Ben 2026-12-01): a tap acts as it is let go; held, the chosen one opens full screen, nothing toggled
def run(t): return [p.split(" run")[1] for p in at(t).split(" | ")[:4]]
r0 = run(17450)
need(r0[1] == "1", "THE GEODE not playing before the PLAY test: %s" % r0)
need(run(17880) == r0, "PLAY went down at 17.5 s and THE GEODE changed before it was let go: %s -> %s" % (r0, run(17880)))
need(run(18000)[1] == "0" and run(18000)[::2] == r0[::2] and run(18000)[3] == r0[3], "PLAY let go at 17.9 s: THE GEODE alone should stop: %s -> %s" % (r0, run(18000)))
need(run(18500) == r0, "a quick PLAY tap at 18.3 s: THE GEODE should start again: %s" % run(18500))
held = [l for l in L if "ALL FOUR: PLAY held," in l]
hm = [int(l.split()[0]) for l in held]
need(len(held) == 2 and "THE GEODE full screen" in held[0] and "THE POOL full screen" in held[1], "PLAY held: not THE GEODE then THE POOL full screen: %s" % held)
need(len(hm) == 2 and 19350 <= hm[0] <= 19500 and 21550 <= hm[1] <= 21700, "PLAY held: opened at %s ms, not 0.6 s after it went down (18.8 s, 21 s)" % hm)
need(has("station 2 opens") and has("station 3 opens"), "PLAY held: the station did not open (station 2, station 3)")
need(all(run(t) == r0 for t in (19000, 19600, 20300, 21300, 21900, 22400)), "PLAY held: something started or stopped: %s" % [run(t) for t in (19000, 19600, 20300, 21300, 21900, 22400)])
for b in bad: print("FAIL fourway: " + b)
if not bad: print("fourway: opened from the room, an instrument and the pool; SELECT round all five; KNOB 2 as with THE GEODE and THE POOL open; ROOTS's level and its bar %d -> %d stopped -> %d rows of 106, its box as bright (%.0f, %.0f, %.0f); each bar's volume mark at its level's height (ROOTS rows %s, playing or stopped; THE GEODE %s -> %s turned up); each box its own picture (detail/moving: %s); PLAY on release, held opens THE GEODE at %s and THE POOL at %s ms, nothing toggled" % (b0, b1, b2, l0, l1, l2, m_stop, g0, g1, ", ".join(detail), hm[0], hm[1]))
sys.exit(1 if bad else 0)
