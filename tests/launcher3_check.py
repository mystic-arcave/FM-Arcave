# SPDX-License-Identifier: GPL-3.0-only
# tests/launcher3_test.sh: THE LAUNCHER, stage 4 (tests/scripts/launcher3.txt; LCHOLD=1 LCHWHEN=1 LPLOG=1)
#   python3 tests/launcher3_check.py build/host/launcher3.log [EVENTS_OUT]
#   1 a room saved before THE LAUNCHER (ver 3) loads with its loop cut into a slab an instrument in slot 1, the hits
#     of its two bars as they were (a held one with its length), the one past them left out; saved again (ver 4) and
#     loaded, every slot byte for byte the same
#   2 a slab opened and changed (trimmed both ends, shifted a 16th, two steps up the scale, a hit dropped, double
#     length) is exactly those changes made to the slab as it was opened
#   3 launched with WHEN TO SWITCH at BEAT: it turns to stone on the next beat (not the bar line), and plays the slab
#     as changed, pass after pass
#   4 REC held in an opened slab clears its slot (and REC let go does not start keeping)
import re, sys
L = open(sys.argv[1]).read().splitlines()
BAR, BEAT, STEP = 384, 96, 24
bad = []
def need(c, what):
    if not c: bad.append(what)
def find(rx): return [m for m in (re.match(rx, l) for l in L) if m]
HIT = r"off (\d+) kind (\d+) deg (\d+) vel (\d+) size (\d+) qual (\d+) len (\d+)"
def slot_hits(when, i, j): return [tuple(map(int, m.groups()[3:])) for m in find(r"\s*\d+ ms  LP slot hit %s (\d) (\d)\D.*" % re.escape(when)) if False] or \
    [tuple(map(int, m.groups())) for m in find(r"\s*\d+ ms  LP slot hit %s %d %d: %s" % (re.escape(when), i, j, HIT))]
# 1 the old room
old = find(r"\s*\d+ ms  LP old room: ver 3, (\d+) hits")
need(old and int(old[0][1]) == 48, "no old room of 48 hits loaded")
for i in range(4):
    got = slot_hits("loaded", i, 1)
    exp = []
    for j in range(12):
        if j == 11: continue                      # (past the two bars)
        t = j * 64 + i * 5; vel = max(1, min(63, (100 + j * 9 + 2) >> 2)) * 4
        exp.append((t, j % 3, (j * 3 + i) % 14, vel, 3, 2, 144 if j == 4 else 0))
    need(got == exp, "instrument %d's slot 1 from the old loop: %s, expected %s" % (i, got[:3], exp[:3]))
s1 = {m[1] + m[2]: m[3] for m in find(r"\s*\d+ ms  LP slots loaded: (.+?) (\d): .* sum (\w+)")}
s2 = {m[1] + m[2]: m[3] for m in find(r"\s*\d+ ms  LP slots loaded again: (.+?) (\d): .* sum (\w+)")}
need(len(s1) == 4 and s1 == s2, "saved again and loaded, the slots differ: %s / %s" % (s1, s2))
need(find(r"\s*\d+ ms  LP old room: saved again as ver 4"), "not saved again as ver 4")
# 2 the slab opened and changed
orig = slot_hits("loaded again", 0, 1)
ed = find(r"\s*\d+ ms  LP slab opened: ROOTS slot 1 now 16ths (-?\d+)\.\.(-?\d+) of it, shift (-?\d+), scale ([+-]\d+), speed (-?\d+), variance (\d+): (\d+) hits, (\d+) 16ths long")
need(ed, "the slab was never changed")
if ed:
    s0, s1_, sh, tr, sp, var, n, l16 = (int(x) for x in ed[-1].groups())
    need((s0, s1_, sh, tr, sp, var) == (2, 28, 1, 2, 1, 0), "the changes were %s" % ((s0, s1_, sh, tr, sp, var),))
    # the editor's steps: VARIANCE 3 undone, done again, undone; a slide back into the margin, undone
    seq = [(int(m[1]), m[2], m[3], m[4]) for m in find(r"\s*(\d+) ms  LP slab (undo|redo): (\d) back, (\d) forward")]
    need([x[1:] for x in seq] == [("undo", "2", "1"), ("redo", "3", "0"), ("undo", "2", "1"), ("undo", "2", "1")],
         "undo and redo went %s (3 steps back at most)" % ([x[1:] for x in seq],))
    vs = [int(m[1]) for m in find(r"\s*\d+ ms  LP slab opened: ROOTS slot 1 now .* variance (\d+):")]
    need(3 in vs and vs[-1] == 0, "VARIANCE 3 was not set, or not undone: %s" % vs)
    sl = [(int(m[1]), int(m[2])) for m in find(r"\s*\d+ ms  LP slab opened: ROOTS slot 1 now 16ths (-?\d+)\.\.(-?\d+) of it")]
    need((-1, 25) in sl, "the slide back into the margin (16ths -1..25) never made: %s" % sl[-4:])
    a, w = s0 * STEP, (s1_ - s0) * STEP
    exp = []
    for k, (t, kind, deg, vel, sz, q, ln) in enumerate(orig):
        if k == 1 or not (a <= t < a + w): continue   # (SELECT once from the first: hit 2 dropped)
        t2 = (t - a + sh * STEP) % w * 2; ln2 = min(ln * 2, 1524); L2 = w * 2
        if ln2 and t2 + ln2 > L2: ln2 = L2 - t2
        exp.append((t2, kind, min(40, deg + tr), vel, ln2))
    blocks, cur = [], []
    for l in L:
        m = re.match(r"\s*(\d+) ms  LP edited 0 1: off (\d+) kind (\d+) deg (\d+) vel (\d+) len (\d+)", l)
        if m: cur.append((int(m[1]), tuple(int(x) for x in m.groups()[1:])))
    last_ms = max(ms for ms, _ in cur) if cur else 0
    got = [h for ms, h in cur if ms == last_ms]
    need(sorted(got) == sorted(exp), "the slab as changed: %s, expected %s" % (sorted(got)[:4], sorted(exp)[:4]))
    need(l16 == (s1_ - s0) * 2, "its length %d 16ths, not %d" % (l16, (s1_ - s0) * 2))
# 3 on the beat, and played as changed
rv = [dict(ms=int(m[1]), src=m[2], inst=int(m[3]), kind=int(m[4]), deg=int(m[5]), tick=int(m[6])) for m in find(r"\s*(\d+) ms  RV (\w+) (\d) kind (\d+) deg (\d+) vel \d+ size \d+ qual \d+ tick (\d+)")]
st = [(int(m[1]), int(m[2])) for m in find(r"\s*(\d+) ms  LP state: ROOTS plays slab at tick (\d+)")]
key = find(r"\s*(\d+) ms  LP key 1: ROOTS slot 1 waits for the beat")
need(st and key, "ROOTS not launched on the beat")
if st and key and rv:
    kt = max(r["tick"] for r in rv if r["ms"] <= int(key[0][1])); B = st[0][1]
    need(B % BEAT == 0 and kt < B <= kt - kt % BEAT + BEAT, "launched at tick %d, key at %d: not the next beat" % (B, kt))
    need(B % BAR != 0, "it waited for the bar line (tick %d) though WHEN TO SWITCH is BEAT" % B)
    if ed and got:
        Ls = l16 * STEP; end = max(r["tick"] for r in rv)
        expt = sorted((B + p * Ls + o, kd, dg) for p in range((end - B) // Ls + 1) for o, kd, dg, _, _ in got if B + p * Ls + o <= end - 4)
        heard = sorted((r["tick"], r["kind"], r["deg"]) for r in rv if r["src"] == "slab" and r["inst"] == 0)
        left = list(expt); miss = 0
        for t, kd, dg in heard:
            j = next((x for x, (et, ek, ed_) in enumerate(left) if ek == kd and ed_ == dg and 0 <= t - et <= 3), None)
            if j is None: miss += 1
            else: left.pop(j)
        need(not miss and not left, "ROOTS' changed slab: %d sounds not in it, %d of it never heard" % (miss, len(left)))
        need(len(expt) > len(got), "not even one whole pass heard")
# 4 cleared
need(find(r"\s*\d+ ms  LP slab cleared: CRYSTAL SEAM slot 1"), "REC held in the SEAM's opened slab did not clear it")
need(not any("LP key 5: THE GEODE slot 1 is full, asked" in l for l in L), "REC let go after clearing started keeping")
need(any(re.match(r"\s*\d+ ms  LP key 5: THE GEODE slot 1 waits for the beat", l) for l in L), "THE GEODE's key after the clear did not launch")
# 5 VARIANCE: THE GEODE's slab at 7, every whole pass after it a little different from the slab and from the others
gst = [int(m[1]) for m in find(r"\s*\d+ ms  LP state: THE GEODE plays slab at tick (\d+)")]
gv = find(r"\s*(\d+) ms  LP slab opened: THE GEODE slot 1 now 16ths 0\.\.32 of it, shift 0, scale \+0, speed 0, variance 7: (\d+) hits")
gsl = sorted((o, k, d, v) for o, k, d, v, _, _, _ in slot_hits("loaded again", 1, 1))
need(gst and gv, "THE GEODE's slab never launched, or VARIANCE 7 never set")
if gst and gv:
    B, Lg = gst[0], 2 * BAR; vms = int(gv[-1][1])
    passes = {}
    for r in rv:
        if r["src"] == "slab" and r["inst"] == 1 and r["ms"] > vms + 50: passes.setdefault((r["tick"] - B) // Lg, []).append(((r["tick"] - B) % Lg, r["kind"], r["deg"]))
    whole = [sorted(passes[p]) for p in sorted(passes)[1:-1]]
    plain = sorted((o, k, d) for o, k, d, v in gsl)
    need(len(whole) >= 2, "fewer than two whole passes heard after VARIANCE 7 (%d)" % len(whole))
    need(all(w != plain for w in whole), "a pass at VARIANCE 7 was the slab exactly as kept")
    need(len(set(map(tuple, whole))) == len(whole), "two passes at VARIANCE 7 were the same")
    need(all(abs(len(w) - len(plain)) <= len(plain) // 2 for w in whole), "VARIANCE 7 left out too much: %s of %d" % ([len(w) for w in whole], len(plain)))
if len(sys.argv) > 2:
    with open(sys.argv[2], "w") as f:
        f.write("# THE LAUNCHER, stage 4 (tests/scripts/launcher3.txt): an old room loaded, a slab opened and changed, launched on the beat\n")
        for l in L:
            if " RV " in l or " LP " in l: f.write(l.strip() + "\n")
for b_ in bad: print("FAIL launcher3:", b_)
if bad: sys.exit(1)
print("ok   launcher3: an old room's loop cut into four slabs and kept byte for byte; THE SLAB EDITOR (key + EDIT): a slab trimmed, shifted, raised, a hit dropped, doubled, slid into its margin, undone and redone, as asked; launched on the beat and heard as changed; VARIANCE 7 a little different each pass; a slot cleared")
