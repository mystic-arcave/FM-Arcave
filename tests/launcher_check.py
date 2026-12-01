# SPDX-License-Identifier: GPL-3.0-only
# tests/launcher_test.sh: THE LAUNCHER test (tests/scripts/launcher.txt), from the room's every sound (LPLOG=1)
#   python3 tests/launcher_check.py build/host/launcher.log [EVENTS_OUT]
# Checks, from the list of events alone:
#   1 the four keeps take the last 2 whole bars, ending at the last bar line passed before the key
#   2 every state change falls on a bar line, the first one after its key, in the order played
#   3 a world plays no step while its instrument plays a slab (frozen, not muted), and goes on from that count
#   4 nothing sounds twice: no live sound of an instrument while it is stone, no slab sound while it is live,
#     nothing from the old shared loop at all
#   5 a launched slab's hits are the hits heard live in the bars it was cut from (kind, step, velocity, size,
#     quality the same; the place in the bar the same to within one 10 ms step), on every complete pass
#   6 a held sound in a slab ends by the slab's end
#   7 the rest: a full slot asks before it is kept over, a wipe, an empty slot's blip
#   8 a slab's margins (THE SLAB EDITOR): the hits heard in the beat after its end (as far as the key) at its length +
#     their place, and in the beat before its start at its length + a beat + their place; never heard
import re, sys
log = sys.argv[1]
L = open(log).read().splitlines()
NAMES = {"ROOTS": 0, "THE GEODE": 1, "MUSHROOM RACK": 2, "CRYSTAL SEAM": 3}
BAR = 384
bad = []
def need(c, what):
    if not c: bad.append(what)
RV = re.compile(r"\s*(\d+) ms  RV (\w+) (\d) kind (\d+) deg (\d+) vel (\d+) size (\d+) qual (\d+) tick (\d+)( held)?")
rv = []
for l in L:
    m = RV.match(l)
    if m: rv.append(dict(ms=int(m[1]), src=m[2], inst=int(m[3]), hit=(int(m[4]), int(m[5]), int(m[6]), int(m[7]), int(m[8])), tick=int(m[9]), held=bool(m[10])))
need(len(rv) > 1000, "too few room sounds logged (%d): LPLOG off, or the room silent" % len(rv))
kept = []
for l in L:
    m = re.match(r"\s*(\d+) ms  LP kept (.+) slot (\d) at tick (\d+): (\d) bars, ticks (\d+)\.\.(\d+), (\d+) hits", l)
    if m: kept.append(dict(ms=int(m[1]), inst=NAMES[m[2]], slot=int(m[3]), now=int(m[4]), bars=int(m[5]), st=int(m[6]), end=int(m[7]), n=int(m[8]), hits=[]))
    m = re.match(r"\s*\d+ ms  LP slab (\d) (\d): off (\d+) kind (\d+) deg (\d+) vel (\d+) size (\d+) qual (\d+) len (\d+)", l)
    if m: kept[-1]["hits"].append((int(m[3]), (int(m[4]), int(m[5]), int(m[6]), int(m[7]), int(m[8])), int(m[9])))
MG = 96
for k in kept:                                    # (8: the margins apart from the slab itself)
    Ls = k["bars"] * BAR
    k["mg"] = sorted((o, h) for o, h, _ in k["hits"] if o >= Ls); k["hits"] = [x for x in k["hits"] if x[0] < Ls]; k["n_all"] = k["n"]; k["n"] = len(k["hits"])
    def pk(h): return (h[0], h[1], max(1, min(63, (h[2] + 2) >> 2)) * 4, h[3], h[4])
    post = sorted((Ls + r["tick"] - k["end"], pk(r["hit"])) for r in rv if r["src"] == "live" and r["inst"] == k["inst"] and k["end"] <= r["tick"] < min(k["end"] + MG, k["now"]))
    pre = sorted((Ls + MG + r["tick"] - (k["st"] - MG), pk(r["hit"])) for r in rv if r["src"] == "live" and r["inst"] == k["inst"] and k["st"] - MG <= r["tick"] < k["st"])
    got_post = [x for x in k["mg"] if x[0] < Ls + MG]; got_pre = [x for x in k["mg"] if x[0] >= Ls + MG]
    need(got_post == post, "%d's margin after: %s, heard %s" % (k["inst"], got_post[:3], post[:3]))
    need(got_pre in (pre, []), "%d's margin before: %s, heard %s" % (k["inst"], got_pre[:3], pre[:3]))
    need(len(k["mg"]) + k["n"] == k["n_all"], "%d's keep counts %d, lists %d" % (k["inst"], k["n_all"], len(k["mg"]) + k["n"]))
states = []
for l in L:
    m = re.match(r"\s*(\d+) ms  LP state: (.+) (plays slab|live) at tick (\d+) \(bar line (\d+)(?:, off it)?\), world steps (\d+)", l)
    if m: states.append(dict(ms=int(m[1]), inst=NAMES[m[2]], slab=m[3] == "plays slab", B=int(m[4]), steps=int(m[6])))
keys = [(int(m[1]), NAMES[m[3]]) for m in (re.match(r"\s*(\d+) ms  LP key (\d+): (.+) slot \d waits", l) for l in L) if m]

# what a keep should hold, from what was heard (oldest first): a hit less than a 32nd (12 ticks) before the slab's end
#   belongs to its start (offset 0), dropped if a hit of the same kind and step already starts it; the velocity packed
#   to 6 bits (ac_launch.h lx_put: (v + 2) >> 2, at least 1, times 4)
def cut(k, heard):
    Ls = k["bars"] * BAR; out = []
    for o, h in heard:
        h = (h[0], h[1], max(1, min(63, (h[2] + 2) >> 2)) * 4, h[3], h[4])
        if Ls - o < 12:
            if any(oo < 12 and hh[0] == h[0] and hh[1] == h[1] for oo, hh in out): continue
            o = 0
        out.append((o, h))
    return sorted(out)
# 1 the keeps
need(len(kept) >= 4 and [k["inst"] for k in kept[:4]] == [0, 1, 2, 3], "not one keep of each instrument in order: %s" % [k["inst"] for k in kept])
for k in kept:
    need(k["bars"] == 2, "kept %d bars, not 2" % k["bars"])
    need(k["end"] == k["now"] - k["now"] % BAR and k["st"] == k["end"] - 2 * BAR, "keep at tick %d took %d..%d, not the last 2 whole bars" % (k["now"], k["st"], k["end"]))
    need(k["n"] > 0, "keep lists no hits")
    heard = cut(k, [(r["tick"] - k["st"], r["hit"]) for r in rv if r["src"] == "live" and r["inst"] == k["inst"] and k["st"] <= r["tick"] < k["end"]])
    need(heard == sorted((o, h) for o, h, _ in k["hits"]), "%s's slab is not what was heard live in ticks %d..%d (%d heard, %d kept)" % (k["inst"], k["st"], k["end"], len(heard), len(k["hits"])))
# 2 the states: four to stone, then four live, each on the first bar line after its key
want = [(0, True), (1, True), (2, True), (3, True), (0, False), (1, False), (2, False), (3, False)]
need([(s["inst"], s["slab"]) for s in states] == want, "the state changes were %s" % [(s["inst"], s["slab"]) for s in states])
need(len(keys) == len(states), "%d launch keys, %d state changes" % (len(keys), len(states)))
for (kms, ki), s in zip(keys, states):
    need(s["B"] % BAR == 0, "a state change at tick %d, not on a bar line" % s["B"])
    kt = max([r["tick"] for r in rv if r["ms"] <= kms] or [0])
    need(ki == s["inst"] and kt < s["B"] <= kt - kt % BAR + BAR, "key at tick %d (%s): its change at tick %d is not the next bar line" % (kt, ki, s["B"]))
# 3 frozen: no steps between stone and live
for i in range(4):
    st = [s for s in states if s["inst"] == i]
    if len(st) == 2: need(st[0]["steps"] == st[1]["steps"], "%d's world stepped %d times while it was stone" % (i, st[1]["steps"] - st[0]["steps"]))
    need(any(r["src"] == "live" and r["inst"] == i and r["tick"] >= (st[-1]["B"] if st else 0) for r in rv), "%d not heard live again after its slab" % i)
# 4 nothing twice; no old loop
need(not any(r["src"] == "loop" for r in rv), "the old shared loop sounded")
span = {}
for i in range(4):
    st = [s for s in states if s["inst"] == i]
    if len(st) == 2: span[i] = (st[0]["B"], st[1]["B"])
for r in rv:
    if r["inst"] not in span or r["src"] not in ("live", "slab"): continue
    a, b = span[r["inst"]]
    inside = a <= r["tick"] < b
    if r["src"] == "live" and inside: bad.append("%d heard live at tick %d while stone" % (r["inst"], r["tick"])); break
    if r["src"] == "slab" and not (a <= r["tick"] <= b + 3) and r["ms"] < 49000: bad.append("%d's slab heard at tick %d while live" % (r["inst"], r["tick"])); break
# 5 the slab's hits, pass after pass, are what was heard (each one to within a 10 ms step late: a hit at a pass's very
#   end may be logged in the next pass's first step), and 6 its held sounds end in it
for k in kept[:4]:
    i = k["inst"]
    if i not in span: continue
    a, b = span[i]; Ls = k["bars"] * BAR
    exp = sorted((a + p * Ls + o, h) for p in range((b - a) // Ls + 1) for o, h, _ in k["hits"] if a + p * Ls + o < b)
    got = sorted((r["tick"], r["hit"]) for r in rv if r["src"] == "slab" and r["inst"] == i)
    left = list(exp); miss = 0
    for t, h in got:
        m = next((j for j, (et, eh) in enumerate(left) if eh == h and 0 <= t - et <= 3), None)
        if m is None: miss += 1
        else: left.pop(m)
    need(not miss and not left, "%d's slab: %d sounds not in it (or out of place), %d of it never heard (%d expected over %d ticks)" % (i, miss, len(left), len(exp), b - a))
    need((b - a) // Ls >= 2, "%d's slab played %d whole passes" % (i, (b - a) // Ls))
    for o, h, ln in k["hits"]: need(o + ln <= Ls, "%d's slab holds a sound past its end (%d + %d > %d)" % (i, o, ln, Ls))
# 7 the rest
def has(s): return any(s in l for l in L)
need(has("LP key 1: ROOTS slot 1 is full, asked"), "a full slot was kept over without asking")
need(len(kept) == 5 and kept[4]["inst"] == 0 and kept[4]["ms"] > 49500, "the full slot's key a second time did not keep over it")
need(has("LP wiped THE GEODE slot 1"), "REC held + a key did not wipe")
need(has("LP key 2: ROOTS slot 2 is empty, a blip"), "an empty slot's key did not just blip")
if len(sys.argv) > 2:   # the event list, for the eye: the launcher's lines and every sound of the room, who sent it
    with open(sys.argv[2], "w") as f:
        f.write("# THE LAUNCHER test, the scripted session (tests/scripts/launcher.txt): every sound the room sent out (RV: live =\n"
                "# an instrument's world, slab = a slab playing, other = Rock/UI) and the launcher's own lines. tick: 384 a bar, 110 BPM\n")
        for l in L:
            if " RV " in l or " LP " in l or "ALL FOUR: open" in l or "ALL FOUR: SELECT" in l: f.write(l.strip() + "\n")
for b_ in bad: print("FAIL launcher:", b_)
if bad: sys.exit(1)
print("ok   launcher: 4 slabs kept (%s hits), launched and returned on bar lines, worlds frozen, nothing twice, every pass as heard" % "/".join(str(k["n"]) for k in kept[:4]))
