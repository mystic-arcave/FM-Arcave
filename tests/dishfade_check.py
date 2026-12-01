#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The words under the dish fade in as they first appear (2026-12-01, Ben): tests/scripts/dishfade.txt shoots the screen
# 60 ms after "ready to record" and after the take is kept, and again once they are in. The words at the foot (the rows
# under the bars: the helpers and what to press) must be at most a third as bright at first as once they are in, and
# there at all once in. Usage: dishfade_check.py LOG PREFIX
import re, sys

def ppm(path):
    b = open(path, 'rb').read()
    head, px = b.split(b'\n', 1)                 # ("P6 W H 255", the pixels)
    _, w, h, _ = head.split()
    return int(w), int(h), px

def ink(path, y0, y1):
    w, h, px = ppm(path)
    s = 0
    for y in range(y0, min(y1, h)):
        row = px[y * w * 3:(y + 1) * w * 3]
        s += sum(row)
    return s

log, pre = sys.argv[1], sys.argv[2]
t = open(log).read()
ready = int(re.search(r'(\d+) ms  dish: ready to record', t).group(1))
kept = int(re.search(r'(\d+) ms  dish: the take is', t).group(1))
bad = 0
for name, t0, early, late in (("ready to record", ready, 14420, 15400), ("the take kept", kept, 31740, 32600)):
    if not (0 < early - t0 <= 100 and late - t0 >= 700):
        print(f"FAIL dishfade: the shots for {name} are not where the script meant them ({t0} ms)"); bad = 1; continue
    a, b = ink(f"{pre}-{early}.ppm", 212, 240), ink(f"{pre}-{late}.ppm", 212, 240)
    print(f"dishfade: {name}: the words' ink {a} at {early - t0} ms, {b} at {late - t0} ms ({a / max(b, 1):.2f})")
    if b < 20000 or a > b / 3:
        print(f"FAIL dishfade: {name}: the words did not fade in"); bad = 1
sys.exit(bad)
