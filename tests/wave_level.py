# SPDX-License-Identifier: GPL-3.0-only
# The waves with a TONE, measured (tests/wave_test.sh). tests/scripts/waves.txt rendered with HOLD=4 and without: the
# difference is A3 (220 Hz) held 0.8 s in each wave in turn, one a second from 1 s. Every one stays centred (no offset
# to pile up when notes are held, as the triangle's once did), and each has its own character:
#   FM, TONE 200       harmonics 2 and 3 strong beside the note
#   FM, TONE 255 -> 0  bright at first, a near sine 0.6 s on
#   PD, TONE 255       saw-like: harmonic 2 a third of the note or more;   PD, TONE 0: a sine (harmonic 2 under 2%)
#   SYNC, TONE 100     the saw 2.56 times the note, restarted each cycle: the note's own pitch there (a third of the
#                      strongest or more), though no saw runs at it
#   RING, ratio 2      the product of A3 and A4: 220 and 660 Hz, nothing at 440
#   FOLD, TONE 255     harmonics 3 and 5 strong (folded: odd harmonics)
#   SUB, TONE 255      an octave under the note, 110 Hz, as strong as a third of the note or more
#   NES                a loop of 93 steps, 8 to a cycle: its own pitch 220 * 8 / 93 Hz
#   METAL              spread: no harmonic of 220 Hz holds half its level (one of the six squares is at 220 Hz)
#   CRACK              clicks: its loudest samples five times its level or more
#   python3 tests/wave_level.py build/host/waves build/host/wavesq
import sys, wave, struct, math


def left(path):
    w = wave.open(path + ".wav", "rb")
    rate, ch = w.getframerate(), w.getnchannels()
    d = w.readframes(w.getnframes())
    return rate, struct.unpack("<%dh" % (len(d) // 2), d)[0::ch]


rate, m = left(sys.argv[1])
_, q = left(sys.argv[2])
x = [a - b for a, b in zip(m, q)]


def seg(t0, t1):
    return x[int(t0 * rate):int(t1 * rate)]


def tone(s, f):
    k = 2 * math.cos(2 * math.pi * f / rate)
    p = qq = 0.0
    for v in s:
        p, qq = v + k * p - qq, p
    return 2 * math.sqrt(max(p * p + qq * qq - k * p * qq, 0)) / len(s)


def rms(s):
    return math.sqrt(sum(v * v for v in s) / len(s))


F = 220.0
bad = 0


def check(ok, msg):
    global bad
    print(("ok    " if ok else "FAIL  ") + msg)
    bad |= not ok


names = ["FM 200", "FM 255->0", "PD 255", "PD 0", "SYNC", "RING", "FOLD", "SUB", "NES", "METAL", "CRACK"]
H = {}
for k, n in enumerate(names):
    s = seg(1.0 + k + 0.15, 1.0 + k + 0.65)
    mean, r = sum(s) / len(s), rms(s)
    h = [tone(s, F * j) for j in range(1, 6)]
    H[n] = (s, mean, r, h)
    check(r > 500 and abs(mean) < r * 0.05, "%-10s centred: mean %d, level %d" % (n, mean, r))


def hs(n):
    return H[n][3]


h = hs("FM 200"); check(h[1] > 0.3 * h[0] and h[2] > 0.15 * h[0], "FM 200: harmonics 1-3 %d %d %d" % tuple(h[:3]))
e, l = seg(2.02, 2.12), seg(2.6, 2.75)
be, bl = (tone(e, 440) + tone(e, 660)) / tone(e, 220), (tone(l, 440) + tone(l, 660)) / tone(l, 220)
check(be > 0.5 and bl < 0.1, "FM 255->0: harmonics 2+3 against the note %.2f at first, %.2f later" % (be, bl))
h = hs("PD 255"); check(h[1] > 0.3 * h[0], "PD 255: harmonic 2 %.2f of the note" % (h[1] / h[0]))
h = hs("PD 0"); check(h[1] < 0.02 * h[0], "PD 0: harmonic 2 %.3f of the note" % (h[1] / h[0]))
h = hs("SYNC"); check(h[0] > max(h) / 3, "SYNC: harmonics 1-5 %d %d %d %d %d" % tuple(h))
s = H["RING"][0]; a, b, c = tone(s, 220), tone(s, 440), tone(s, 660)
check(a > 1000 and c > 1000 and b < 0.05 * min(a, c), "RING: 220 Hz %d, 440 Hz %d, 660 Hz %d" % (a, b, c))
h = hs("FOLD"); check(h[2] > 0.2 * h[0] and h[4] > 0.1 * h[0], "FOLD: harmonics 1 3 5 %d %d %d" % (h[0], h[2], h[4]))
s = H["SUB"][0]; check(tone(s, 110) > 0.33 * tone(s, 220), "SUB: 110 Hz %d, 220 Hz %d" % (tone(s, 110), tone(s, 220)))
s = H["NES"][0]; fn = F * 8 / 93
check(tone(s, fn) > 3 * tone(s, fn * 1.5), "NES: its pitch %.1f Hz %d, between harmonics %d" % (fn, tone(s, fn), tone(s, fn * 1.5)))
s, _, r, h = H["METAL"]; check(max(h) < 0.5 * r * 1.414, "METAL: level %d, harmonics of 220 Hz at most %d" % (r, max(h)))
s, _, r, _ = H["CRACK"]; check(max(abs(v) for v in s) > 5 * r, "CRACK: loudest %d, level %d" % (max(abs(v) for v in s), r))
sys.exit(bad)
