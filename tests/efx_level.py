# SPDX-License-Identifier: GPL-3.0-only
# The song's EFFECTs, measured (tests/efx_test.sh): tests/scripts/efx.txt rendered with HOLD=6 and without; the
# difference is a note through each EFFECT in turn, from 1 s, 2 s apart, held 1.2 s: a saw at C3 (TAPE: a sine at A4;
# PING-PONG, last: a short note into the echo).
#   FLANGE   its harmonics swept (the 5th 4 times over or more), the two sides apart
#   CHORUS   the same, gentler (2.5 times), the two sides apart
#   PHASER   some harmonic of 2-8 swept 2 times over or more
#   TAPE     the pitch wavers 2-12 Hz round 440
#   CRUSH    held in fours: two of every five groups of four samples the same, or more
#   SWEEP    the 5th harmonic opened and shut 10 times over
#   PUMP     the level down to a third or less, and back
#   VAST     still sounding 0.3-0.7 s after the note's end (the others gone)
#   PING-PONG  echoes after the note, the two sides apart
#   every one but PUMP within 3 dB of CRUSH (the note as it is, held in steps); none of them off centre
#   python3 tests/efx_level.py build/host/efx build/host/efxq
import sys, wave, struct, math


def rd(p):
    w = wave.open(p + ".wav", "rb")
    r = w.getframerate()
    d = w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    return r, a[0::2], a[1::2]


r, L, R = rd(sys.argv[1])
_, qL, qR = rd(sys.argv[2])
L = [a - b for a, b in zip(L, qL)]
R = [a - b for a, b in zip(R, qR)]


def rms(s):
    return math.sqrt(sum(v * v for v in s) / max(1, len(s)))


def tone(s, f):
    k = 2 * math.cos(2 * math.pi * f / r)
    p = q = 0.0
    for v in s:
        p, q = v + k * p - q, p
    return 2 * math.sqrt(max(p * p + q * q - k * p * q, 0)) / len(s)


def seg(x, t0, t1):
    return x[int(t0 * r):int(t1 * r)]


def pitches(x, t0, t1, win=0.02):
    out, t = [], t0
    while t + win <= t1:
        s = seg(x, t, t + win)
        ups = [i + s[i] / (s[i] - s[i + 1]) for i in range(len(s) - 1) if s[i] < 0 <= s[i + 1] and s[i] != s[i + 1]]
        if len(ups) >= 3:
            out.append(r * (len(ups) - 1) / (ups[-1] - ups[0]))
        t += win
    return out


N = ["FLANGE", "CHORUS", "PHASER", "TAPE", "CRUSH", "SWEEP", "PUMP", "VAST", "PING-PONG"]
T = {n: 1 + 2 * k for k, n in enumerate(N)}
bad = 0


def check(ok, msg):
    global bad
    print(("ok    " if ok else "FAIL  ") + msg)
    bad |= not ok


def h(n, j):
    t0 = T[n]
    return [tone(seg(L, t0 + 0.2 + i * 0.05, t0 + 0.25 + i * 0.05), 130.81 * j) for i in range(18)]


lv = {n: rms(seg(L, T[n] + 0.2, T[n] + 1.15)) for n in N}
for n in N[:-1]:
    s = seg(L, T[n] + 0.2, T[n] + 1.15)
    m = sum(s) / len(s)
    db = 20 * math.log10(lv[n] / lv["CRUSH"])
    check(abs(m) < lv[n] * 0.05 and (n in ("PUMP", "TAPE") or abs(db) <= 3),
          "%-9s level %d (%+.1f dB against CRUSH), mean %d" % (n, lv[n], db, m))
for n, need in (("FLANGE", 4), ("CHORUS", 2.5)):
    x = h(n, 5)
    lr = rms([a - b for a, b in zip(seg(L, T[n], T[n] + 1.2), seg(R, T[n], T[n] + 1.2))])
    check(max(x) > need * min(x) and lr > 0.3 * lv[n], "%s: 5th harmonic %d-%d, the sides %d apart" % (n, min(x), max(x), lr))
sw = max(max(x) / max(1, min(x)) for x in (h("PHASER", j) for j in range(2, 9)))
check(sw > 2, "PHASER: a harmonic swept %.1f times over" % sw)
p = pitches(L, T["TAPE"] + 0.2, T["TAPE"] + 1.15)
check(2 < max(p) - min(p) < 12 and abs((max(p) + min(p)) / 2 - 440) < 3, "TAPE: pitch %.1f-%.1f Hz" % (min(p), max(p)))
s = seg(L, T["CRUSH"] + 0.2, T["CRUSH"] + 1.15)
run4 = sum(1 for i in range(0, len(s) - 4, 4) if s[i] == s[i + 1] == s[i + 2] == s[i + 3]) / (len(s) // 4)
check(run4 > 0.4, "CRUSH: %.0f%% of fours the same" % (run4 * 100))
x = h("SWEEP", 5)
check(max(x) > 10 * min(x), "SWEEP: 5th harmonic %d-%d" % (min(x), max(x)))
w = [rms(seg(L, T["PUMP"] + 0.2 + i * 0.01, T["PUMP"] + 0.21 + i * 0.01)) for i in range(95)]
check(max(w) > 3 * min(w), "PUMP: level %d-%d" % (min(w), max(w)))
tails = {n: rms(seg(L, T[n] + 1.5, T[n] + 1.9)) for n in N}
check(tails["VAST"] > 50 and all(tails[n] < 10 for n in N[:7]),
      "VAST: %d after the note; the others at most %d" % (tails["VAST"], max(tails[n] for n in N[:7])))
t0 = T["PING-PONG"]
lr = rms([a - b for a, b in zip(seg(L, t0 + 0.2, t0 + 1.9), seg(R, t0 + 0.2, t0 + 1.9))])
e = rms(seg(L, t0 + 0.2, t0 + 1.9)) + rms(seg(R, t0 + 0.2, t0 + 1.9))
check(e > 100 and lr > 0.4 * e / 2, "PING-PONG: echoes %d, the sides %d apart" % (e / 2, lr))
sys.exit(bad)
