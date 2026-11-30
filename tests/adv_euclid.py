# SPDX-License-Identifier: GPL-3.0-only
"""(F8 stage 4) EUCLID's even spreading against one worked out independently (Bjorklund's algorithm, as Toussaint
describes it): every HITS from 0 to STEPS, STEPS 2 to 32, printed by the firmware (EUTEST=1) as x and . from step 0.
Each must be the same necklace as Bjorklund's (the same up to turning: TURN is the turning), start on a hit when it
has any, and have exactly HITS hits; LOOSE 1-8 (the eight counts after it) never changes how many. And the named
ones: tresillo (3 in 8), cinquillo (5 in 8), the 7-in-12 bell, as their usual written forms turned.
    python3 tests/adv_euclid.py build/host/eutest.log"""
import sys

def bjorklund(k, n):
    if k == 0: return "." * n
    a, b = [["x"]] * k, [["."]] * (n - k)
    while len(b) > 1:
        m = min(len(a), len(b))
        a, b = [a[i] + b[i] for i in range(m)], (a[m:] if len(a) > m else b[m:])
    return "".join(sum(a + b, []))

def same_necklace(p, q): return len(p) == len(q) and p in q + q

bad = seen = 0
lanes = {}
for line in open(sys.argv[1]):
    if not line.startswith("eu "): continue
    f = line.split(); n, k, pat, loose = int(f[1]), int(f[2]), f[3], [int(v) for v in f[4:12]]
    lanes[(n, k)] = pat; seen += 1
    ok = same_necklace(pat, bjorklund(k, n)) and pat.count("x") == k and (k == 0 or pat[0] == "x") and all(c == k for c in loose)
    if not ok: print(f"FAIL  {k} in {n}: {pat}, Bjorklund {bjorklund(k, n)}, after LOOSE 1-8: {loose}"); bad += 1
want = sum(n + 1 for n in range(2, 33))
if seen != want: print(f"FAIL  {seen} lanes printed, want {want}"); bad += 1
for name, (k, n), usual in (("tresillo", (3, 8), "x..x..x."), ("cinquillo", (5, 8), "x.xx.xx."), ("the 7-in-12 bell", (7, 12), "x.x.xx.x.x.x")):
    p = lanes.get((n, k), "")
    ok = same_necklace(p, usual)
    print(("ok    " if ok else "FAIL  ") + f"{name}: {p} is {usual} turned"); bad += not ok
print(f"adv_euclid: {seen} lanes; " + ("FAILED" if bad else "passed"))
sys.exit(1 if bad else 0)
