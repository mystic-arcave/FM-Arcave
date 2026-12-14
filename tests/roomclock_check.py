# SPDX-License-Identifier: GPL-3.0-only
# tests/roomclock_test.sh: the music room's hits (HITLOG) with pictures of 40, 100 and 200 ms; ABOUT's F line
#   python3 tests/roomclock_check.py roomclock40.log roomclock100.log roomclock200.log clockabout.log
import re, sys
ref, slow, slower, about = sys.argv[1:5]
NAME = ["ROOTS", "THE GEODE", "MUSHROOM RACK", "CRYSTAL SEAM"]
def hits(path):   # per instrument: the moments its sounds are heard (the line's time and its delay), 4 s to 32 s
    out = [[], [], [], []]
    for l in open(path):
        m = re.match(r"\s*(\d+) ms  room hit: (\d) .* \+(\d+)$", l.rstrip())
        if m and 4000 <= int(m.group(1)) < 32000: out[int(m.group(2))].append(int(m.group(1)) + int(m.group(3)))
    return out
bad = []
R = hits(ref)
if min(len(r) for r in R) < 40: bad.append("the room at 40 ms a picture hardly plays: %s" % [len(r) for r in R])
for path, ms in ((slow, 100), (slower, 200)):
    if not any("ALL FOUR: open from the room" in l for l in open(path)): bad.append("%d ms: ALL FOUR never opened" % ms)
    S = hits(path)
    for i in range(4):
        a, b = len(R[i]), len(S[i])
        lo = 0.75 if i == 1 else 0.95      # (THE GEODE's stones fall by chance, 80 to 95 hits from one run to another: as many, roughly)
        if b < a * lo or b > a * (2 - lo): bad.append("%s: %d hits with pictures of 40 ms, %d with %d ms" % (NAME[i], a, b, ms))
    # MUSHROOM RACK goes by the clock alone: heard at the same moments (to 10 ms)
    same = sum(1 for t in R[2] if any(abs(t - u) <= 10 for u in S[2]))
    if same < len(R[2]) * (0.9 if ms == 100 else 0.8): bad.append("MUSHROOM RACK: only %d of %d sounds at the same moment with pictures of %d ms" % (same, len(R[2]), ms))
A = [l for l in open(about) if "DEV page:" in l]   # (2026-12-14: the measures moved from ABOUT's last page to DEV)
if not A or "S 12/31%" not in A[0] or not A[0].rstrip().endswith("F 45/78 M 52/53 D 30/38"): bad.append("the DEV page: not 'S 12/31% ... F 45/78 M 52/53 D 30/38': %s" % (A[0].strip() if A else "no line"))
if bad:
    print("FAIL roomclock:"); [print("  " + b) for b in bad]; sys.exit(1)
print("ok roomclock: the room plays as much, and its clock's hits at the same moments, with pictures of 100 and 200 ms; F 45/78 M 52/53 D 30/38")
