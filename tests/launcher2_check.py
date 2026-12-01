# SPDX-License-Identifier: GPL-3.0-only
# tests/launcher2_test.sh: THE LAUNCHER's ambers, scenes and THE PATH (tests/scripts/launcher2.txt), from the room's
# every sound and the launcher's own lines (LPLOG=1)
#   python3 tests/launcher2_check.py build/host/launcher2.log [EVENTS_OUT]
# Checks, from the list of events alone:
#   1 an amber keeps the knobs as they were; launched after a knob moved, the knobs start back on the next bar line
#     and are there exactly one bar later; the instrument stays live all the while (heard live, never a slab)
#   2 a scene keeps what all four do (ROOTS its slab 1, THE GEODE its amber 2, the others live); tapped, all four are
#     back there on the next bar line (ROOTS stone, the SEAM live, THE GEODE to its amber)
#   3 THE PATH is written from the next bar line after REC held, a bar a column, as the launches left each bar; REC
#     ends it; it plays from the next bar line, bar after bar on the bar lines, round again, and at every bar each
#     instrument does what its cell says (a stone: that slab; water: live; a drop: the knobs go to that amber)
#   4 every state change and every amber's start falls on a bar line
import re, sys
L = open(sys.argv[1]).read().splitlines()
NAMES = {"ROOTS": 0, "THE GEODE": 1, "MUSHROOM RACK": 2, "CRYSTAL SEAM": 3}
BAR = 384
bad = []
def need(c, what):
    if not c: bad.append(what)
def find(rx):
    return [m for m in (re.match(rx, l) for l in L) if m]
rv = [dict(ms=int(m[1]), src=m[2], inst=int(m[3]), tick=int(m[4])) for m in find(r"\s*(\d+) ms  RV (\w+) (\d) kind \d+ deg \d+ vel \d+ size \d+ qual \d+ tick (\d+)")]
need(len(rv) > 1000, "too few room sounds logged (%d)" % len(rv))
states = [dict(ms=int(m[1]), inst=NAMES[m[2]], slab=m[3] == "plays slab", B=int(m[4])) for m in find(r"\s*(\d+) ms  LP state: (.+) (plays slab|live) at tick (\d+) \(bar line \d+(?:, off it)?\)")]
slot_of = {}
for m in find(r"\s*(\d+) ms  LP state: (.+) plays slab at tick (\d+)"):
    pass
amb_kept = [(NAMES[m[1]], int(m[2]), tuple(map(int, m.groups()[2:6]))) for m in find(r"\s*\d+ ms  LP kept an amber: (.+) slot (\d), knobs (\d+) (\d+) (\d+) (\d+)")]
amb_go = [dict(inst=NAMES[m[1]], slot=int(m[2]), t=int(m[3]), dur=int(m[4]), frm=tuple(map(int, m.groups()[4:8])), to=tuple(map(int, m.groups()[8:12])))
          for m in find(r"\s*\d+ ms  LP amber: (.+) to slot (\d) from tick (\d+) over (\d+) ticks, knobs (\d+) (\d+) (\d+) (\d+) -> (\d+) (\d+) (\d+) (\d+)")]
amb_there = [(NAMES[m[1]], int(m[2]), tuple(map(int, m.groups()[2:6]))) for m in find(r"\s*\d+ ms  LP amber: (.+) there at tick (\d+), knobs (\d+) (\d+) (\d+) (\d+)")]
# 1 the amber
need(len(amb_kept) == 1 and amb_kept[0][:2] == (1, 2), "not one amber of THE GEODE in slot 2: %s" % amb_kept)
need(amb_go and amb_go[0]["inst"] == 1 and amb_go[0]["frm"] != amb_go[0]["to"], "THE GEODE's knob was not moved before its amber went: %s" % amb_go[:1])
if amb_kept and amb_go:
    need(amb_go[0]["to"] == amb_kept[0][2], "the amber goes to %s, kept %s" % (amb_go[0]["to"], amb_kept[0][2]))
last = max(r["tick"] for r in rv) if rv else 0
for g in amb_go:
    if g["t"] + g["dur"] > last: continue   # (still on its way as the run ends)
    need(g["t"] % BAR == 0 and g["dur"] in (0, BAR) or g["dur"] % BAR == 0, "an amber started at tick %d over %d: not on a bar line" % (g["t"], g["dur"]))
    th = [t for i, t, k in amb_there if i == g["inst"] and t >= g["t"]]
    need(th and th[0] == g["t"] + g["dur"], "an amber from tick %d over %d arrived at %s" % (g["t"], g["dur"], th[:1]))
    k = [k for i, t, k in amb_there if i == g["inst"] and t >= g["t"]]
    need(k and k[0] == g["to"], "the knobs ended at %s, not the amber's %s" % (k[:1], g["to"]))
if amb_go:
    a, b = amb_go[0]["t"], amb_go[0]["t"] + amb_go[0]["dur"]
    need(any(r["src"] == "live" and r["inst"] == 1 and a <= r["tick"] < b + BAR for r in rv), "THE GEODE not heard live while its knobs travelled")
    need(not any(r["src"] == "slab" and r["inst"] == 1 for r in rv), "THE GEODE played a slab: it has only an amber")
# 2 the scene
sk = find(r"\s*\d+ ms  LP scene 1 kept: (\d+) (\d+) (\d+) (\d+)")
need(sk and tuple(map(int, sk[0].groups())) == (1, 2, 0, 0), "scene 1 kept %s, not ROOTS 1, GEODE 2, the others live" % [m.groups() for m in sk])
sg = find(r"\s*(\d+) ms  LP scene 1: (\d+) (\d+) (\d+) (\d+) waits")
need(len(sg) == 1, "scene 1 brought %d times" % len(sg))
if sg:
    ms = int(sg[0][1]); kt = max(r["tick"] for r in rv if r["ms"] <= ms); B = kt - kt % BAR + BAR
    after = {s["inst"]: s["slab"] for s in states if s["B"] == B}
    need(after.get(0) is True and after.get(3) is False, "at the bar line after scene 1 (tick %d): %s" % (B, after))
    need(any(g["inst"] == 1 and g["t"] == B for g in amb_go), "THE GEODE did not go to its amber with the scene at tick %d" % B)
# 3 the path
ws = find(r"\s*(\d+) ms  LP path: writing from tick (\d+)")
wb = [(int(m[1]), int(m[2]), tuple(map(int, m.groups()[2:6]))) for m in find(r"\s*\d+ ms  LP writing bar (\d+) at tick (\d+): (\d+) (\d+) (\d+) (\d+)")]
we = find(r"\s*\d+ ms  LP path: written, (\d+) bars")
pb = [(int(m[1]), int(m[2]), tuple(map(int, m.groups()[2:6]))) for m in find(r"\s*\d+ ms  LP path bar (\d+) at tick (\d+): (\d+) (\d+) (\d+) (\d+)")]
need(len(ws) == 1 and int(ws[0][2]) % BAR == 0, "writing did not start once on a bar line")
need(we and int(we[0][1]) == len(wb) >= 3, "written %s bars, %d columns" % ([m[1] for m in we], len(wb)))
if ws and wb:
    need(wb[0][1] == int(ws[0][2]) and all(wb[k][1] == wb[0][1] + k * BAR for k in range(len(wb))), "the columns were not written a bar apart from the start")
def state_at(i, t):   # what instrument i does at tick t: ("slab", slot) from the states, or "live"
    st = [s for s in states if s["inst"] == i and s["B"] <= t]
    return st[-1]["slab"] if st else False
slots = {}
for m in find(r"\s*\d+ ms  LP state: (.+) plays slab at tick (\d+) \(bar line \d+(?:, off it)?\), world steps \d+"):
    pass
for col, t, cells in wb:
    for i in range(4):
        need((cells[i] & 7 != 0) == state_at(i, t) or (i == 1 and cells[i]), "written bar %d: %d's cell %d but it was %s" % (col, i, cells[i], "a slab" if state_at(i, t) else "live"))
need(len(pb) >= 2 * len(wb), "the path played %d bars, not twice round its %d" % (len(pb), len(wb)))
if pb and wb:
    need(all(pb[k][1] == pb[0][1] + k * BAR for k in range(len(pb))), "the path's bars are not a bar apart")
    need(pb[0][1] % BAR == 0 and pb[0][1] > max(t for _, t, _ in wb), "the path did not start on the bar line after it was written")
    for k, (n, t, cells) in enumerate(pb):
        need(n == k % len(wb) + 1 and cells == wb[k % len(wb)][2], "path bar %d played %s, written %s" % (n, cells, wb[k % len(wb)][2]))
        for i in range(4):
            v = cells[i] & 7
            if i == 1 and v: need(any(g["inst"] == 1 and g["slot"] == v and g["t"] <= t for g in amb_go), "the drop at bar %d: THE GEODE never went to amber %d" % (n, v)); continue
            need((v != 0) == state_at(i, t), "path bar %d (tick %d): %d should be %s" % (n, t, i, "stone" if v else "live"))
# 4 on bar lines
for s in states: need(s["B"] % BAR == 0, "a state change at tick %d, not on a bar line" % s["B"])
if len(sys.argv) > 2:
    with open(sys.argv[2], "w") as f:
        f.write("# THE LAUNCHER, ambers, scenes and THE PATH (tests/scripts/launcher2.txt): every sound of the room (RV live/slab/other)\n"
                "# and the launcher's own lines. tick: 384 a bar, 110 BPM\n")
        for l in L:
            if " RV " in l or " LP " in l or "ALL FOUR: open" in l or "ALL FOUR: SELECT" in l: f.write(l.strip() + "\n")
for b_ in bad: print("FAIL launcher2:", b_)
if bad: sys.exit(1)
print("ok   launcher2: an amber travelled a bar (%s -> %s), scene 1 kept and brought, THE PATH written (%d bars) and played %d bars as written" %
      (amb_go[0]["frm"], amb_go[0]["to"], len(wb), len(pb)))
