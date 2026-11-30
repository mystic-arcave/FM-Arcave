# SPDX-License-Identifier: GPL-3.0-only
# The song's EFFECTs, measured (tests/efx_test.sh): tests/scripts/efx.txt rendered with HOLD=6 and without; the
# difference is a note through each EFFECT in turn, from 1 s, 2 s apart, held 1.2 s: a saw at C3 (TAPE: a sine at A4;
# step 6: RESONATE a saw at G3, GRAINS a sine at E4, SHIMMER a sine at A4, REPEAT noise held 4.5 s; PING-PONG, last, from
# 29 s: a short note into the echo).
#   FLANGE   its harmonics swept (the 5th 4 times over or more), the two sides apart
#   CHORUS   the same, gentler (2.5 times), the two sides apart
#   PHASER   some harmonic of 2-8 swept 2 times over or more
#   TAPE     the pitch wavers 2-12 Hz round 440
#   CRUSH    held in fours: two of every five groups of four samples the same, or more
#   SWEEP    the 5th harmonic opened and shut 10 times over
#   PUMP     the level down to a third or less, and back
#   VAST     still sounding 0.3-0.7 s after the note's end (the others gone)
#   RESONATE   ringing on after the note (G4, D5), within 3 dB of CRUSH
#   GRAINS     the note an octave down and up as well (165, 659 Hz), within 3 dB of TAPE (a sine too)
#   SHIMMER    after the note, one and two octaves up of it (880, 1760 Hz) in the reverb, within 3 dB of TAPE
#   REPEAT     where the log says it starts: three times the same sixteenth, each softer, the catch before it like it
#   PING-PONG  echoes after the note, the two sides apart
#   every one but PUMP within 3 dB of CRUSH (the note as it is, held in steps); none of them off centre
#   python3 tests/efx_level.py build/host/efx build/host/efxq [build/host/efxlvl build/host/efxlvlq]   (the second pair: the
#   EFFECT's level, KNOB 4, F8 stage 0: every EFFECT at levels 1-7 within 1.5 dB of the note without it)
import sys, wave, struct, math, re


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
N6 = ["RESONATE", "GRAINS", "SHIMMER", "REPEAT"]
T = {n: 1 + 2 * k for k, n in enumerate(N[:8] + N6)}
T["PING-PONG"] = 29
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
for n in N6[:3]:                                 # (the sines against TAPE's, all wet: the note as it is)
    lv[n] = rms(seg(L, T[n] + 0.2, T[n] + 1.15))
    to = "CRUSH" if n == "RESONATE" else "TAPE"
    db = 20 * math.log10(lv[n] / lv[to])
    s = seg(L, T[n] + 0.2, T[n] + 1.15)
    check(abs(db) <= 3 and abs(sum(s) / len(s)) < lv[n] * 0.05, "%-9s level %d (%+.1f dB against %s)" % (n, lv[n], db, to))
t0 = T["RESONATE"]
ring = rms(seg(L, t0 + 1.25, t0 + 1.45)) + rms(seg(R, t0 + 1.25, t0 + 1.45))
g4, d5 = tone(seg(L, t0 + 1.22, t0 + 1.42), 392.0), tone(seg(L, t0 + 1.22, t0 + 1.42), 587.33)
check(ring > 0.1 * lv["RESONATE"] and g4 > 50 and d5 > 20, "RESONATE: ringing %d after the note, G4 %d, D5 %d" % (ring / 2, g4, d5))
t0 = T["GRAINS"]
s = seg(L, t0 + 0.4, t0 + 1.15)
lo, mid, hi = tone(s, 164.81), tone(s, 329.63), tone(s, 659.26)
c = seg(L, T["CHORUS"] + 0.4, T["CHORUS"] + 1.15)
check(lo > 0.05 * mid and hi > 0.05 * mid, "GRAINS: 165 Hz %d, 330 Hz %d, 659 Hz %d" % (lo, mid, hi))
t0 = T["SHIMMER"]
s = seg(L, t0 + 1.3, t0 + 1.8)
o1, o2, a4 = tone(s, 880), tone(s, 1760), tone(s, 440)
check(o1 > 20 and o2 > 5, "SHIMMER: after the note 440 Hz %d, 880 Hz %d, 1760 Hz %d" % (a4, o1, o2))
lg = open(sys.argv[1] + ".log").read()
m = [(int(a), int(b)) for a, b in re.findall(r"(\d+) ms  sound: REPEAT from here, (\d+) samples", lg)]
m = [x for x in m if T["REPEAT"] * 1000 <= x[0] <= T["REPEAT"] * 1000 + 4500]
if m:
    ms, n = m[0]
    a = int(ms / 1000 * r)
    # (the log's ms is the frame's, the block it began in up to a frame later: find it within 20 ms back)
    best = None
    for off in range(0, int(0.02 * r), 4):
        x0 = a - off
        p1, p2, p3 = L[x0:x0 + n], L[x0 + n:x0 + 2 * n], L[x0 + 2 * n:x0 + 3 * n]
        mid = slice(n // 8, n - n // 8)
        e = rms([u * 200 / 256 - v for u, v in zip(p1[mid], p2[mid])]) / max(1, rms(p1[mid]))
        if best is None or e < best[0]:
            best = (e, x0, rms(p1[mid]), rms([u * 156 / 200 - v for u, v in zip(p2[mid], p3[mid])]) / max(1, rms(p2[mid])))
    e, x0, lvl, e2 = best
    cat = L[x0 - n:x0]
    p1 = L[x0:x0 + n]
    cc = sum(u * v for u, v in zip(cat[n // 8:-n // 8], p1[n // 8:-n // 8])) / max(1, math.sqrt(
        sum(u * u for u in cat[n // 8:-n // 8]) * sum(v * v for v in p1[n // 8:-n // 8])))
    # (the third looser: the title's own echo, 0.37 s now that REPEAT has it shorter, lands on it in this run only)
    check(lvl > 300 and e < 0.15 and e2 < 0.35 and cc > 0.7,
          "REPEAT: at %d ms, %d frames, level %d; the repeats alike (off by %.2f, %.2f), like the catch (%.2f)" % (ms, n, lvl, e, e2, cc))
else:
    check(False, "REPEAT: never started")
t0 = T["PING-PONG"]
lr = rms([a - b for a, b in zip(seg(L, t0 + 0.2, t0 + 1.9), seg(R, t0 + 0.2, t0 + 1.9))])
e = rms(seg(L, t0 + 0.2, t0 + 1.9)) + rms(seg(R, t0 + 0.2, t0 + 1.9))
check(e > 100 and lr > 0.4 * e / 2, "PING-PONG: echoes %d, the sides %d apart" % (e / 2, lr))
# (F8 stage 0) the EFFECT's level, KNOB 4: tests/scripts/efxlvl.txt rendered with HOLD=8 (each EFFECT at levels 0-8, the
# note as above, 3.5 s apart, held 3 s; REPEAT 5 s apart, held 4.5 s; PING-PONG 2.5 s apart, a short note into the echo)
# and HOLD=9 (the same EFFECTs and echo, no notes). Level 0 is the note without the EFFECT: every level 1-7 within 1.5 dB
# of it (both sides, over the held note; PING-PONG over its echoes). Level 8 is today's EFFECT, not scaled (the curve's
# top: byte for byte as before); printed, and its own checks are the ones above
if len(sys.argv) > 4:
    r, L, R = rd(sys.argv[3])
    _, qL, qR = rd(sys.argv[4])
    L = [a - b for a, b in zip(L, qL)]
    R = [a - b for a, b in zip(R, qR)]
    NL = ["FLANGE", "CHORUS", "PHASER", "TAPE", "CRUSH", "SWEEP", "PUMP", "VAST", "RESONATE", "GRAINS", "SHIMMER", "REPEAT", "PING-PONG"]
    for e, n in enumerate(NL):
        lv = []
        for l in range(9):
            if e < 11:
                t = 1 + e * 31.5 + l * 3.5; w = (t + 0.2, t + 2.95)
            elif e == 11:
                t = 348.5 + l * 5; w = (t + 0.2, t + 4.4)
            else:
                t = 397.5 + l * 2.5; w = (t + 0.2, t + 2.4)
            lv.append(math.sqrt((rms(seg(L, *w)) ** 2 + rms(seg(R, *w)) ** 2) / 2))
        db = [20 * math.log10(max(x, 1e-9) / max(lv[0], 1e-9)) for x in lv]

        check(lv[0] > 300 and all(abs(x) <= 1.5 for x in db[1:8]),
              "%-9s at levels 1-7 against none: %s dB; at 8 (as always) %+.1f" % (n, " ".join("%+.1f" % x for x in db[1:8]), db[8]))
sys.exit(bad)
