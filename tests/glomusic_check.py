# SPDX-License-Identifier: GPL-3.0-only
# tests/glomusic_test.sh: the room's hits with the settings opened four times against the same run without them
#   python3 tests/glomusic_check.py build/host/glomusic.log build/host/glomusic0.log
import re, sys
def hits(path):
    out = []
    for l in open(path):
        m = re.match(r"\s*(\d+) ms  room hit: (\d+) kind (\d+) deg (-?\d+) vel (\d+) \+(\d+)", l)
        if m and int(m.group(1)) >= 3000: out.append((int(m.group(1)) + int(m.group(6)), m.groups()[1:5]))
    return out
L = open(sys.argv[1]).read().splitlines()
a, b = hits(sys.argv[1]), hits(sys.argv[2])
bad = []
opened = [int(l.split()[0]) for l in L if "GLO let go: the settings" in l]
if len(opened) != 4: bad.append("the settings opened %d times, not 4: %s" % (len(opened), opened))
WIN = [(3130, 5130), (7130, 8630), (10130, 11630), (14130, 15630)]
# ROOTS, THE GEODE and MUSHROOM RACK play from the clock and the loop alone: every hit of the reference comes, the same,
# within a frame (16 ms), and nothing else. CRYSTAL SEAM's shards fly by ac_rnd, which Rock's rolling also draws on (not
# stepped under the settings), so its notes differ: it must go on sounding as densely, with no gap longer than the
# reference's longest
for inst in (0, 1, 2):
    A = [x for x in a if x[1][0] == str(inst)]; B = [x for x in b if x[1][0] == str(inst)]
    for lo, hi in WIN:
        if inst == 0 and sum(1 for t, _ in B if lo <= t < hi) < 4: bad.append("ROOTS nearly silent %d-%d ms in the reference: the test proves nothing there" % (lo, hi))
    late, rest = [], list(A)
    for t, w in B:
        k = next((i for i, (u, v) in enumerate(rest) if v == w and abs(u - t) <= 16), None)
        if k is None: late.append((t, w))
        else: rest.pop(k)
    if late: bad.append("instrument %d: %d hits of the reference missing or off time, first %s" % (inst, len(late), late[:3]))
    if rest: bad.append("instrument %d: %d hits not in the reference, first %s" % (inst, len(rest), rest[:3]))
def gap(H, lo, hi):
    ts = [lo] + sorted(t for t, w in H if w[0] == "3" and lo <= t < hi) + [hi]
    return max(y - x for x, y in zip(ts, ts[1:]))
for lo, hi in WIN:
    n0 = sum(1 for t, w in b if w[0] == "3" and lo <= t < hi); n1 = sum(1 for t, w in a if w[0] == "3" and lo <= t < hi)
    if n1 < 0.7 * n0: bad.append("CRYSTAL SEAM under the settings %d-%d ms: %d hits, %d without them" % (lo, hi, n1, n0))
    if gap(a, lo, hi) > gap(b, 3000, 17000) + 100: bad.append("CRYSTAL SEAM silent %d ms under the settings %d-%d ms" % (gap(a, lo, hi), lo, hi))
for x in bad: print("FAIL glomusic: " + x)
if not bad: print("glomusic: settings opened walking, in ROOTS, in ALL FOUR, at the pool; %d hits from 3 s, %s under the settings, all on time as without them" % (len(b), "/".join(str(sum(1 for t, _ in a if lo <= t < hi)) for lo, hi in WIN)))
sys.exit(1 if bad else 0)
