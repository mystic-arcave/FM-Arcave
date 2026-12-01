# SPDX-License-Identifier: GPL-3.0-only
# THE PATH at SEQ (tests/scripts/arrange.txt, the suite's "arrange"): what its editor did, what the path played, and
# what KEEP AS A SONG wrote out, from the run's log
#   python3 tests/arrange_check.py build/host/arrange.log
# Checks:
#   1 two slabs of ROOTS kept in ALL FOUR (slots 1 and 2), 2 bars each
#   2 the editor, line by line: opened (all water, it rests); PRESETS slot 1 then 2 (it plays); PLAY lifts, PLAY sets
#     down on bar 3 (a swap); EDIT copies onto bar 4; OCT+ 9 bars; SEQ rests, plays, rests; a key: bar 5; REC held:
#     cleared; laid again 1 2; HOME closes it
#   3 the path plays on bar lines as its cells say: ROOTS a slab on bars 1 and 2, live on bar 3
#   4 KEEP AS A SONG: the path written out, 9 bars, exactly the hits of slab 1's first bar and slab 2's first bar (each
#     run of stones from its slab's start), and kept as the MUSIC ROOM LOOP
import re, sys
L = open(sys.argv[1]).read().splitlines()
BAR = 384
bad = []
def need(c, what):
    if not c: bad.append(what)
def lines(rx): return [m for m in (re.match(rx, l) for l in L) if m]
kept = lines(r"\s*\d+ ms  LP kept ROOTS slot (\d) at tick \d+: (\d) bars")
need([(m[1], m[2]) for m in kept] == [("1", "2"), ("2", "2")], "not two 2-bar slabs of ROOTS in slots 1 and 2: %s" % [m.groups() for m in kept])
want = [("opened", 1, "0 0 0 0 0 0 0 0", "rests"), ("slot", 1, "1 0 0 0 0 0 0 0", "plays"), ("slot", 1, "2 0 0 0 0 0 0 0", "plays"),
        ("lifted", 1, "2 0 0 0 0 0 0 0", "plays"), ("set down", 3, "0 0 2 0 0 0 0 0", "plays"), ("copied on", 4, "0 0 2 2 0 0 0 0", "plays"),
        ("length", 4, "0 0 2 2 0 0 0 0 0", "plays"), ("SEQ", 4, "0 0 2 2 0 0 0 0 0", "rests"), ("SEQ", 4, "0 0 2 2 0 0 0 0 0", "plays"),
        ("SEQ", 4, "0 0 2 2 0 0 0 0 0", "rests"), ("key", 5, "0 0 2 2 0 0 0 0 0", "rests"), ("cleared", 5, "0 0 0 0 0 0 0 0 0", "rests"),
        ("key", 1, "0 0 0 0 0 0 0 0 0", "rests"), ("slot", 1, "1 0 0 0 0 0 0 0 0", "plays"), ("copied on", 2, "1 1 0 0 0 0 0 0 0", "plays"),
        ("slot", 2, "1 2 0 0 0 0 0 0 0", "plays"), ("slot", 2, "1 3 0 0 0 0 0 0 0", "plays"), ("slot", 2, "1 2 0 0 0 0 0 0 0", "plays"),
        ("closed", 2, "1 2 0 0 0 0 0 0 0", "plays")]
got = [(m[1], int(m[2]), m[3], m[4]) for m in lines(r"\s*\d+ ms  path: (.+); channel 0, bar (\d+); path ([\d j]+) \(it (plays|rests)\)")]
need(got == want, "the editor's lines differ:\n  got  %s\n  want %s" % (got, want))
# 3 the path played: after it was cleared and laid again, bars 1 2 3 on bar lines, ROOTS slab, slab, live
t_laid = max((int(re.match(r"\s*(\d+)", l)[1]) for l in L if " path: cleared;" in l), default=0)
pb = [(int(m[1]), int(m[2]), int(m[3]), int(m[4])) for m in lines(r"\s*(\d+) ms  LP path bar (\d+) at tick (\d+): (\d) \d \d \d") if int(m[1]) > t_laid]
st = [(int(m[2]), m[1]) for m in lines(r"\s*\d+ ms  LP state: ROOTS (plays slab|live) at tick (\d+)")]
need(len(pb) >= 3 and [p[1] for p in pb[:3]] == [1, 2, 3] and [p[3] for p in pb[:3]] == [1, 2, 0], "the path laid again played %s" % pb[:3])
need(all(p[2] % BAR == 0 for p in pb), "a path bar off a bar line")
if len(pb) >= 3:
    def at(t): s = [x for x in st if x[0] <= t]; return s[-1][1] if s else "live"
    need([at(pb[k][2]) for k in range(3)] == ["plays slab", "plays slab", "live"], "ROOTS on path bars 1-3: %s" % [at(pb[k][2]) for k in range(3)])
# 4 KEEP AS A SONG
first = lambda j: sum(1 for m in lines(r"\s*\d+ ms  LP slab 0 %d: off (\d+) " % j) if int(m[1]) < BAR)
ks = lines(r"\s*\d+ ms  KEEP AS A SONG: the path written out, (\d+) bars, (\d+) hits")
need(len(ks) == 1 and int(ks[0][1]) == 9, "the path not written out once, 9 bars: %s" % [m.groups() for m in ks])
if ks: need(int(ks[0][2]) == first(1) + first(2) > 0, "written out %s hits, slab 1's first bar %d + slab 2's first bar %d" % (ks[0][2], first(1), first(2)))
need(any("KEEP AS A SONG: the room's loop as MUSIC ROOM LOOP: kept" in l for l in L), "not kept as the MUSIC ROOM LOOP")
for b in bad: print("FAIL arrange:", b)
if bad: sys.exit(1)
print("ok   arrange: THE PATH edited (slot, swap, copy, length, SEQ, key, clear), played on bar lines, written out as a song of %s hits" % ks[0][2])
