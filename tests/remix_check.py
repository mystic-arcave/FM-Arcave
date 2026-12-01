#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The song's remix (2026-12-01, Ben; docs/SONG-REMIX.md): tests/scripts/remix.txt records a take and a part in another
# SOUND, keeps it, and lets it go round 17 passes. Usage: remix_check.py LOG
#  - nothing remixed at the dish; after it, the passes follow the form (ac_music.h RMX_T), every fourth as recorded
#  - every note played in a changed pass is one of the song's pitches, or one an octave up
#  - ANSWER: the second bar is the first bar's pitches the other way round, in the first bar's rhythm
#  - FILL: the last beat is the song's four highest pitches going up, rung out
#  - DROP: one layer (here one SOUND: GLASS or PLUCK) is left out; LIFT: one layer an octave up
#  - SWELL: the echo swells for the second bar and comes back
import re, sys

FORM = [["THIN"], ["ANSWER"], ["FILL"]], [["DROP"], ["LIFT"], ["THIN", "FILL"]], [["ANSWER", "DROP"], ["SWELL"], ["FILL"]], [["THIN", "LIFT"], ["ANSWER"], ["DROP", "FILL"]]
ORDER = ["THIN", "ANSWER", "DROP", "LIFT", "FILL", "SWELL"]
t = open(sys.argv[1]).read()
bad = 0
def fail(m):
    global bad
    print("FAIL remix: " + m); bad = 1

kept = int(re.search(r'(\d+) ms  dish: the take is 14 notes', t).group(1))
first = re.search(r'(\d+) ms  remix:', t)
if not first or int(first.group(1)) < kept: fail("remixed at the dish, where the song is heard as recorded")
notes = [(int(p), int(s)) for p, s in re.findall(r'(\d+)@(\d+)', re.search(r"remix: the song's notes:(.*)", t).group(1))]
P = {p for p, _ in notes}
passes = [(int(ms), int(n), ops.split()) for ms, n, ops in re.findall(r'(\d+) ms  remix: pass (\d+):(.*)', t)]
if len(passes) < 17: fail(f"only {len(passes)} passes heard")
for ms, n, ops in passes:
    want = ["as", "recorded"] if n % 4 == 0 else sorted(FORM[n // 4 % 4][n % 4 - 1], key=ORDER.index)
    if ops != want: fail(f"pass {n} is {ops}, the form has {want}")
print("remix: passes " + " | ".join(f"{n}: {' '.join(o)}" for _, n, o in passes))
starts = [ms for ms, _, _ in passes] + [10 ** 9]
def played(n):                                   # [(step, note, pitch, rung out)] in pass n (the first pass numbered n)
    i = next(i for i, p in enumerate(passes) if p[1] == n)
    a, b = starts[i], starts[i + 1]
    return [(int(s), int(k), int(p), bool(r)) for ms, s, k, p, r in re.findall(r'(\d+) ms  remix: step (\d+), note (\d+) at (\d+)(, rung out)?', t) if a <= int(ms) < b]
for ms, n, ops in passes:
    for s, k, p, r in played(n):
        if p not in P and p - 12 not in P: fail(f"pass {n} played {p}, not the song's or an octave over it")
bar1 = sorted([(s, i, p) for i, (p, s) in enumerate(notes) if s < 16])
ans = [p for s, k, p, r in played(2) if s >= 16]
if ans != [p for _, _, p in bar1][::-1]: fail(f"ANSWER's second bar is {ans}, not the first bar's pitches reversed")
fill = [(s, p, r) for s, k, p, r in played(3) if s >= 28]
top = sorted(P)[-4:]
if [p for _, p, _ in fill] != top or not all(r for _, _, r in fill): fail(f"FILL's last beat is {fill}, not {top} going up, rung out")
d5 = {k for s, k, p, r in played(5)}           # (notes 0-9 the take in GLASS, 10-13 the part in PLUCK)
if not d5 or not (all(k < 10 for k in d5) or all(k >= 10 for k in d5)): fail(f"DROP played notes {sorted(d5)}: not one layer resting")
l6 = [p for s, k, p, r in played(6)]
if not any(p - 12 in P and p not in P for p in l6) or all(p - 12 in P and p not in P for p in l6): fail("LIFT did not lift one layer an octave")
sw = re.findall(r'(\d+) ms  remix: the echo (swells|back)', t)
if [w for _, w in sw] != ["swells", "back"] or not (passes[10][0] < int(sw[0][0]) < passes[11][0] <= int(sw[1][0])): fail(f"the echo's swell: {sw}")
sys.exit(bad)
