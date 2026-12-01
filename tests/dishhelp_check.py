#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The dish's helpers and OCT held (2026-12-01, Ben; tests/scripts/dishhelp.txt). Usage: dishhelp_check.py LOG PREFIX
#  - three pairs of helper lines, 7 s each from "ready to record": the first, the second and the third differ, the
#    first comes round again as it was, and at the change (a dip to black) the lines are nearly gone
#  - OCT- / OCT+ held: UNDO and REDO through the take (5 notes) and the part added (2): 5, empty, 5, 7, nothing to
#    redo; a new take (3) and UNDO goes back to the song there was (7), REDO to the new take; then 7 and 5
#  - OCT- tapped: the octave changes as it is let go (76100 ms), not as it goes down
import re, sys

def px(path):
    b = open(path, 'rb').read()
    head, p = b.split(b'\n', 1)
    _, w, h, _ = head.split()
    return int(w), p

def rows(path, y0=174, y1=196):
    w, p = px(path)
    return p[y0 * w * 3:y1 * w * 3]

log, pre = sys.argv[1], sys.argv[2]
t = open(log).read()
bad = 0
def fail(m):
    global bad
    print("FAIL dishhelp: " + m); bad = 1

ready = int(re.search(r'(\d+) ms  dish: ready to record', t).group(1))
if ready != 14361: fail(f"ready to record at {ready} ms, the shots were placed for 14361")
p1, dip, p2, p3, p1b = (rows(f"{pre}-{x}.ppm") for x in (15400, 21361, 22400, 29400, 36000))
ink = lambda r: sum(r)
print(f"dishhelp: the helpers' ink: first {ink(p1)}, at the change {ink(dip)}, second {ink(p2)}, third {ink(p3)}, first again {ink(p1b)}")
if min(ink(p1), ink(p2), ink(p3)) < 20000: fail("a pair of helpers is not there")
if ink(dip) > ink(p1) / 4: fail("no dip to black between the pairs")
if p1 == p2 or p2 == p3 or p1 == p3: fail("the three pairs are not three different pairs")
if p1 != p1b: fail("the first pair does not come round again as it was")
want = ["UNDO, the song 5 notes in 1 parts of 2", "UNDO, the song 0 notes in 0 parts of 2", "REDO, the song 5 notes in 1 parts of 2",
        "REDO, the song 7 notes in 2 parts of 2", "nothing to REDO, the song 7 notes in 2 parts of 2",
        "UNDO, the song 7 notes in 2 parts of 2", "REDO, the song 3 notes in 1 parts of 1",
        "UNDO, the song 7 notes in 2 parts of 2", "UNDO, the song 5 notes in 1 parts of 2"]
got = re.findall(r'dish: ((?:nothing to )?(?:UNDO|REDO), .*)', t)
print("dishhelp: OCT held: " + " | ".join(got))
if got != want: fail(f"UNDO and REDO went {got}, not {want}")
m = re.search(r'(\d+) ms  dish: OCT, the octave -1', t)
if not m or not 76100 <= int(m.group(1)) <= 76200: fail("OCT- tapped did not change the octave as it was let go")
sys.exit(bad)
