#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MOTH LANTERN version 2 (R3, Ben 2026-12-03): the top row's key of each moth lit while that moth sings in a light,
the others dark (MI_API 5's a->lights), and the FM-1's top-row lights the same while the instrument is open.

   python3 tests/moths_keys.py build/host/moths.log     -> PASS / FAIL lines; exits 1 if anything failed

The moths' own trace (RH MOTH ... on / off / way) says which sing; the firmware's says what the instrument asked for
(place N: top row lights) and what the panel lit (room: top keys lit)."""
import re
import sys

log = open(sys.argv[1] if len(sys.argv) > 1 else "build/host/moths.log", encoding="utf-8", errors="replace").read().split("\n")
sing, asked, bad, n_ask, n_lit, most = set(), None, [], 0, 0, 0
for ln in log:
    m = re.search(r"RH MOTH +\d+ (on|off|way) +moth +(\d+)", ln)
    if m:
        k = int(m.group(2)) - 1
        (sing.add if m.group(1) == "on" else sing.discard)(k)
        continue
    m = re.search(r"(\d+) ms  place \d: top row lights ([0-9a-f]+)", ln)
    if m:
        n_ask += 1
        asked = int(m.group(2), 16)
        want = sum(1 << k for k in sing)
        most = max(most, bin(asked).count("1"))
        if asked != want and len(bad) < 5: bad.append(f"{m.group(1)} ms: asked {asked:03x}, singing {want:03x}")
        continue
    m = re.search(r"(\d+) ms  room: top keys lit ([0-9a-f]+) \(MOTH LANTERN open\)", ln)
    if m:
        n_lit += 1
        if asked is not None and int(m.group(2), 16) != asked and len(bad) < 5: bad.append(f"{m.group(1)} ms: lit {m.group(2)}, asked {asked:03x}")
ok = True
def check(c, what):
    global ok
    print(("PASS  " if c else "FAIL  ") + what); ok = ok and c
check(n_ask >= 4, f"the lights asked for as the moths come and go ({n_ask} changes)")
check(most >= 2, f"two moths or more lit at once at some point (most {most})")
check(not bad, "every change: the keys lit are the moths singing" + ("; " + "; ".join(bad) if bad else ""))
check(n_lit >= 4, f"the FM-1's top-row lights followed while MOTH LANTERN was open ({n_lit} changes)")
print("ALL PASS" if ok else "SOME FAILED")
sys.exit(0 if ok else 1)
