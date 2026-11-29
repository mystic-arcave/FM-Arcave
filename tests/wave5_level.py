# SPDX-License-Identifier: GPL-3.0-only
# Step 5's waves, measured (tests/wave_test.sh): tests/scripts/waves5.txt rendered with HOLD=7 and without; the
# difference is A3 (220 Hz) held 1.2 s in each in turn, from 1 s, 2 s apart, then five strings at once at 9 s.
#   every one centred (its offset under 5% of its level, early and late)
#   STRING  plucked and dying: a third of its first level or less by 0.9 s; its pitch there (220 Hz over 250)
#   PIPE    odd harmonics only (2 and 4 under a tenth of the note), and it holds its level while held
#   VOICE   from A to U: its 3rd harmonic against the note falls to half or less
#   SWARM   its saws beat: the 5th harmonic comes and goes, 1.5 times over or more
#   five strings at once (one more than there are delays): all sound, nothing near the clip
#   python3 tests/wave5_level.py build/host/waves5 build/host/waves5q
import sys, wave, struct, math


def rd(p):
    w = wave.open(p + ".wav", "rb")
    r = w.getframerate()
    d = w.readframes(w.getnframes())
    return r, struct.unpack("<%dh" % (len(d) // 2), d)[0::2]


r, L = rd(sys.argv[1])
_, q = rd(sys.argv[2])
x = [a - b for a, b in zip(L, q)]


def rms(s):
    return math.sqrt(sum(v * v for v in s) / max(1, len(s)))


def tone(s, f):
    k = 2 * math.cos(2 * math.pi * f / r)
    p = qq = 0.0
    for v in s:
        p, qq = v + k * p - qq, p
    return 2 * math.sqrt(max(p * p + qq * qq - k * p * qq, 0)) / len(s)


def seg(a, b):
    return x[int(a * r):int(b * r)]


bad = 0


def check(ok, msg):
    global bad
    print(("ok    " if ok else "FAIL  ") + msg)
    bad |= not ok


E, Lt = {}, {}
for k, n in enumerate(["STRING", "PIPE", "VOICE", "SWARM"]):
    t0 = 1 + 2 * k
    E[n], Lt[n] = seg(t0 + 0.05, t0 + 0.25), seg(t0 + 0.9, t0 + 1.15)
    me, ml = sum(E[n]) / len(E[n]), sum(Lt[n]) / len(Lt[n])
    check(abs(me) < 0.05 * rms(E[n]) and abs(ml) < 0.05 * max(rms(Lt[n]), 1) + 20,
          "%-6s centred: mean %d of %d at first, %d of %d later" % (n, me, rms(E[n]), ml, rms(Lt[n])))
e, l = E["STRING"], Lt["STRING"]
check(rms(l) < rms(e) / 3 and tone(e, 220) > 3 * tone(e, 250), "STRING: %d then %d; 220 Hz %d, 250 Hz %d" % (rms(e), rms(l), tone(e, 220), tone(e, 250)))
h = [tone(E["PIPE"], 220 * j) for j in (1, 2, 3, 4)]
check(h[1] < 0.1 * h[0] and h[3] < 0.1 * h[0] and rms(Lt["PIPE"]) > 0.7 * rms(E["PIPE"]),
      "PIPE: harmonics 1-4 %d %d %d %d; %d then %d" % (h[0], h[1], h[2], h[3], rms(E["PIPE"]), rms(Lt["PIPE"])))
ra, ru = tone(E["VOICE"], 660) / tone(E["VOICE"], 220), tone(Lt["VOICE"], 660) / tone(Lt["VOICE"], 220)
check(ru < ra / 2, "VOICE: 3rd harmonic against the note %.2f at A, %.2f at U" % (ra, ru))
h5 = [tone(seg(7.1 + i * 0.05, 7.15 + i * 0.05), 1100) for i in range(20)]
check(max(h5) > 1.5 * min(h5), "SWARM: 5th harmonic %d-%d" % (min(h5), max(h5)))
s = seg(9.05, 9.4)
check(rms(s) > 1000 and max(abs(v) for v in seg(9, 10.5)) < 30000, "five strings: level %d, peak %d" % (rms(s), max(abs(v) for v in seg(9, 10.5))))
sys.exit(bad)
