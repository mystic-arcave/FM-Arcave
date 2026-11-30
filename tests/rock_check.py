# SPDX-License-Identifier: GPL-3.0-only
# THE GROUNDS stage 4 (O28): Rock rolled into MUSHROOM RACK, read from the logs of tests/rock_test.sh.
#   rock_check.py DIR      (DIR/rock<rule>.log, DIR/rockin.log, DIR/rockspring.log, DIR/rockwx.log)
import re, sys
d = sys.argv[1]
bad = []
def say(ok, what):
    print(("ok   " if ok else "FAIL ") + what)
    if not ok: bad.append(what)
def log(n): return open("%s/%s.log" % (d, n)).read().splitlines()
def ms(l): return int(l.split()[0])

# 1. RI_WX: clear of both courses' ends
L = log("rockwx")
say(any("rockwx:" in l and "clear of them all" in l for l in L), "RI_WX: the room's ground stands clear of the course's left end, its wall and both courses' ends")

# 4. the gesture: PLAY held rolls him in and out, whether it plays unchanged; a short press acts as it is let go
L = log("rockin")
inn = [l for l in L if "rock: rolls into MUSHROOM RACK" in l]
out = [l for l in L if "rock: rolls out of MUSHROOM RACK" in l]
lets = [l for l in L if "MUSHROOM RACK: PLAY let go after" in l]
say(len(inn) == 1 and inn[0].endswith("run 1") and 2450 <= ms(inn[0]) <= 2600,
    "PLAY held 500 ms in the rack rolls Rock in, and the rack plays on (%s)" % (inn[0].strip() if inn else "none"))
say(len(lets) == 1 and 7140 <= ms(lets[0]) <= 7200 and lets[0].endswith("run 0") and int(re.search(r"after (\d+) ms", lets[0]).group(1)) < 500,
    "a short PLAY stops it as it is let go (7150 ms), not as it goes down (%s)" % (lets[0].strip() if lets else "none"))
say(len(out) == 1 and out[0].endswith("run 0"), "PLAY held again rolls him out, and it stays stopped (the long presses' letting go does nothing)")
hops = [l for l in L if "rock: a hop (mid)" in l]
say(len(hops) >= 1, "a key hops him (bottom row: HOP_MID)")
L = log("rockspring")
say(any("rock: cannot roll into THE SPRING yet" in l for l in L) and not any("rock: rolls into" in l for l in L),
    "THE SPRING, loaded, has no ground: PLAY held there says ROCK CANNOT ROLL IN HERE YET")

# 5. the rack's rules
def pairs(L, how):
    """(speed, vel) of each 'rolls onto' / 'lands on' followed by its cap's sound"""
    out, last = [], None
    for l in L:
        m = re.search(r"rack: Rock (rolls onto|lands on) cap (\d+) at (\d+) px/s(, just sounded)?", l)
        if m: last = (m.group(1), m.group(2), int(m.group(3)), bool(m.group(4))); continue
        m = re.search(r"rack: Rock sounds cap (\d+) \(\w+\), vel (\d+)", l)
        if m and last and last[1] == m.group(1) and not last[3] and last[0] == how: out.append((last[2], int(m.group(2))))
        last = None if m else last
    return out
L = log("rockroll")
p = pairs(L, "rolls onto")
say(len(p) >= 5 and all(v == max(30, min(255, 36 + s * 3 // 4)) for s, v in p), "a cap he rolls onto: 36 + three quarters of his speed (%s)" % p[:6])
p = pairs(log("rockland"), "lands on") + pairs(L, "lands on")
say(len(p) >= 2 and all(v == max(30, min(255, 50 + s * 2 // 3)) for s, v in p), "a landing: 50 + two thirds of his fall (%s)" % p[:6])
ok = True
for n in ("rockroll", "rockland", "rocksticky"):
    snd = {}
    for l in log(n):
        m = re.search(r"rack: Rock sounds cap (\d+)", l)
        if m:
            if m.group(1) in snd and ms(l) - snd[m.group(1)] < 120: ok = False
            snd[m.group(1)] = ms(l)
skipped = sum("just sounded: no new note" in l for n in ("rockroll", "rockland") for l in log(n))
say(ok and skipped >= 1, "a cap that has just sounded does not sound again for 120 ms (%d bounces not heard)" % skipped)
L = log("rockspring_")
say(any("rack: Rock thrown by the spring 8, going right" in l for l in L), "SPRING throws him the way he was going")
L = log("rocksticky")
st = [(ms(l), l) for l in L if "rack: Rock held on the sticky cap" in l or "rack: Rock off the sticky cap" in l or "rock test: a hop" in l]
t = lambda l: int(re.search(r"tick (\d+)", l).group(1))
h6 = [l for _, l in st if "held on the sticky cap 6 " in l]; o6 = [l for _, l in st if "off the sticky cap 6 " in l]
h11 = [l for _, l in st if "held on the sticky cap 11 " in l]; o11 = [l for _, l in st if "off the sticky cap 11 " in l]
say(h6 and o6 and "(its time)" in o6[0] and 96 <= t(o6[0]) - t(h6[0]) <= 100, "STICKY holds him as it holds a pod: SIZE + 1 sixteenths (cap 6: %s ticks)" % ((t(o6[0]) - t(h6[0])) if h6 and o6 else "?"))
say(h11 and o11 and "(a hop)" in o11[0] and t(o11[0]) - t(h11[0]) < 8 * 24, "and a hop frees him sooner (cap 11, 8 sixteenths: off after %s ticks)" % ((t(o11[0]) - t(h11[0])) if h11 and o11 else "?"))
L = log("rockgap")
say(sum("rack: Rock into the net under 8, thrown back up" in l for l in L) >= 2, "a GAP drops him to the net, which throws him back")
L = log("rocktilt")
say(sum("rock: at the right end" in l for l in L) >= 2 and sum("rock: at the left end" in l for l in L) >= 2,
    "TILT, with nothing turned, rolls him by itself: a push that turns round at the rack's ends (both ends, twice)")
L = log("rocksieve")
w = [l for l in L if "waits for the sixteenth" in l]; s = [l for l in L if "rack: Rock sounds cap" in l]
say(len(w) >= 5 and s and all(t(l) % 24 <= 3 for l in s), "SIEVE holds his note for the sixteenth (%d waited, every note within 3 ticks of one)" % len(w))
# 7. REC
L = log("rockrec")
n = [int(re.search(r"done, (\d+) of the rack", l).group(1)) for l in L if "rock test: done" in l]
k = sum("rack: Rock sounds cap" in l for l in L)
say(n and n[0] == k and k >= 5, "REC records what Rock plays (%s on the loop, %d sounded)" % (n[0] if n else "?", k))
# the timing
L = log("rocktime")
m = [l for l in L if "rock time:" in l]
say(m and "or less: ok" in m[0], "rin_step's frame grows by no more than one rock_phys step (%s)" % (m[0].split("rock time: ")[1] if m else "?"))
sys.exit(1 if bad else 0)
