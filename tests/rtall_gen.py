# SPDX-License-Identifier: GPL-3.0-only
# tests/rtall_gen.py: writes tests/scripts/rtall{0..4}.txt and rtallk{0..4}.txt for tests/rtall_test.sh, every HOW IT
# WORKS topic in every list of the music room (ROOTS, THE GEODE, THE POOL, MUSHROOM RACK, CRYSTAL SEAM: ALL FOUR's order).
#   python3 tests/rtall_gen.py
# Each script: HOME (ALL FOUR); "k" scripts first keep an amber of THE GEODE in its slot 2 and launch ROOTS' slot 1 (run
# with LCHOLD=1: an old room's loop in slot 1 of each, as Ben's converted room has); SELECT to the place; HOME held:
# its HOW IT WORKS. AN AMBER (the list's fourth from the end) started with PLAY and left midway with HOME; back to the
# top; then PLAY every 9 s, 64 times: each step runs its whole length (8.4 s at most) before PLAY moves on, a topic's
# last step gone through brings the list back with the next topic chosen, and PLAY starts that one. Every topic, every
# step, start to end.
import os
HERE = os.path.dirname(os.path.abspath(__file__))
STEP = 9000
PRESSES = 64


def script(sel, kept):
    ev = []
    t = 1000
    ev.append((t, "btn 8"))                          # HOME: ALL FOUR
    cur = 0
    if kept:                                         # THE GEODE's amber in slot 2 (key 6), ROOTS' slab 1 launched
        ev += [(1500, "enc 0 1"), (2000, "btn 13"), (2100, "btn 13"), (2400, "keys 512"), (2500, "keys 0"),
               (3000, "keys 1"), (3100, "keys 0")]
        cur = 1
        t = 3600
    else:
        t = 1500
    for _ in range((sel - cur) % 5):                 # SELECT to the place
        ev.append((t, "enc 0 1")); t += 150
    t += 400
    ev += [(t, "btndown 8"), (t + 1300, "btnup 8")]  # HOME held: HOW IT WORKS
    t += 1800
    for _ in range(30):                              # to the bottom of the list (a knob moves the row one a frame)
        ev.append((t, "enc 0 1")); t += 60
    for _ in range(3):                               # ... and up to AN AMBER
        ev.append((t, "enc 0 -1")); t += 60
    t += 300
    ev.append((t, "btn 12")); t += 4000              # PLAY: AN AMBER
    ev.append((t, "shot"))
    ev.append((t + 100, "btn 8")); t += 800          # HOME midway: the list again
    for _ in range(30):                              # to the top
        ev.append((t, "enc 0 -1")); t += 60
    t += 400
    for k in range(PRESSES):                         # PLAY: every topic and step, to its end
        ev.append((t, "btn 12"))
        if k % 8 == 4: ev.append((t + 4000, "shot"))
        t += STEP
    ev += [(t, "btn 8"), (t + 600, "btn 8"), (t + 1500, "end")]
    head = ("# HOW IT WORKS, every topic of ALL FOUR's place %d (tests/rtall_test.sh; made by tests/rtall_gen.py)%s\n"
            % (sel, ", with an amber kept and a slab playing (LCHOLD=1)" if kept else ", a new room"))
    return head + "".join("%d %s\n" % e for e in sorted(ev, key=lambda e: e[0]))


for kept in (0, 1):
    for sel in range(5):
        with open(os.path.join(HERE, "scripts", "rtall%s%d.txt" % ("k" if kept else "", sel)), "w") as f:
            f.write(script(sel, kept))
