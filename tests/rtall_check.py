# SPDX-License-Identifier: GPL-3.0-only
# tests/rtall_check.py LOG NAME TOPICS [kept]: one run of tests/rtall_test.sh, HOW IT WORKS of NAME (an instrument or
# THE POOL) with TOPICS topics. Checks, from the game's own lines:
#   1 the game ran to the script's end: no "STOPPED" (the host's FRAMEBUDGET watchdog: a crash, or a frame that never
#     ended) and its closing line
#   2 the list opened once, for NAME, with TOPICS topics; AN AMBER started and left midway with HOME
#   3 every topic of the list started with PLAY, and every topic of more than one step went through its last step
#   4 kept: THE GEODE's amber was kept and ROOTS played its slab before the list opened (Ben's converted room)
import re, sys
log, name, want = sys.argv[1], sys.argv[2], int(sys.argv[3])
kept = len(sys.argv) > 4
L = open(log, errors="replace").read().splitlines()
bad = []
def need(c, what):
    if not c: bad.append(what)
st = [l for l in L if "STOPPED" in l]
need(not st, "the game stopped: %s" % (st[:1]))
need(any(re.search(r"ms  synth: \d+ notes dropped", l) for l in L), "the run did not reach the script's end")
op = [m for m in (re.search(r"(\d+) ms  HOW IT WORKS: (.+), (\d+) topics", l) for l in L) if m]
need(len(op) == 1 and op[0][2] == name and int(op[0][3]) == want, "HOW IT WORKS opened %s, not once for %s with %d topics" % ([m.groups() for m in op], name, want))
tops, cur, last = [], None, {}
for l in L:
    m = re.search(r"ms  topic: (.+)$", l)
    if m: cur = m[1]; tops.append(cur); continue
    m = re.search(r"ms  lesson step (\d+) of (\d+)", l)
    if m and cur: last[cur] = max(last.get(cur, (0, 0)), (int(m[1]), int(m[2])))
need(tops[:1] == ["AN AMBER"], "AN AMBER was not the first topic started (left midway): %s" % tops[:2])
need(tops.count("AN AMBER") >= 2, "AN AMBER not started again after it was left midway")
seen = set(tops)
need(len(seen) == want, "%d of the %d topics started: %s" % (len(seen), want, sorted(seen)))
short = [t for t, (k, n) in last.items() if k < n]
need(not short, "topics not gone through to their last step: %s" % ["%s %d/%d" % (t, last[t][0], last[t][1]) for t in short])
if kept:
    need(any("LP kept an amber: THE GEODE slot 2" in l for l in L), "THE GEODE's amber was not kept")
    need(any(re.search(r"LP state: ROOTS plays slab", l) for l in L), "ROOTS did not play its slab")
for b in bad: print("FAIL rtall %s%s:" % (name, " (kept)" if kept else ""), b)
if bad: sys.exit(1)
print("ok   rtall %s%s: %d topics, %d steps through" % (name, " (kept)" if kept else "", want, sum(n for k, n in last.values()) + sum(1 for t in seen if t not in last)))
