# SPDX-License-Identifier: GPL-3.0-only
# Held notes, measured (tests/hold_test.sh). The same script is rendered three times: with HOLD=1, HOLD=2 and without
# HOLD. The game is the same in each, so HOLD=1 minus the plain run is the held notes alone.
#  HOLD=1: a C major chord (C4 E4 G4, sines) held from 1 s, let go at 4 s; at 2 s a burst of 30 short notes (more than
#          the 22 voices); and C6 let go in the same moment it was asked for.
#    - the chord is as loud at 3.6-3.95 s (after the burst has died away) as at 1.3-1.9 s: it was held, and the
#      burst took other voices, not its own
#    - 0.5 s after it is let go, it is gone
#    - C6 sounds at first and is gone by 1.4 s (let go before it started: it rang out as an ordinary note)
#  HOLD=2: 22 saws at full level held 1-3 s: the limiter keeps every sample under 30100 (the clip is 32767), and the
#          sound stays loud (it is turned down, not off)
#   python3 tests/hold_level.py build/host/hold1 build/host/hold2 build/host/holdq
import sys, wave, struct, math


def left(path):
    w = wave.open(path + ".wav", "rb")
    rate, ch = w.getframerate(), w.getnchannels()
    d = w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    return rate, a[0::ch]


def tone(x, rate, f, t0, t1):
    """the level of frequency f in x between t0 and t1 s (Goertzel, as an amplitude)"""
    s = x[int(t0 * rate):int(t1 * rate)]
    k = 2 * math.cos(2 * math.pi * f / rate)
    p = q = 0.0
    for v in s:
        p, q = v + k * p - q, p
    return 2 * math.sqrt(max(p * p + q * q - k * p * q, 0)) / len(s)


def rms(x, rate, t0, t1):
    s = x[int(t0 * rate):int(t1 * rate)]
    return math.sqrt(sum(v * v for v in s) / len(s))


rate, h1 = left(sys.argv[1])
_, h2w = wave.open(sys.argv[2] + ".wav", "rb").getframerate(), None
w2 = wave.open(sys.argv[2] + ".wav", "rb")
d2 = w2.readframes(w2.getnframes())
h2 = struct.unpack("<%dh" % (len(d2) // 2), d2)
_, q = left(sys.argv[3])
n = min(len(h1), len(q))
d = [h1[i] - q[i] for i in range(n)]
bad = 0


def check(ok, what):
    global bad
    print(("ok    " if ok else "FAIL  ") + what)
    bad += not ok


C4, C6 = 261.63, 1046.5
a, b, gone = tone(d, rate, C4, 1.3, 1.9), tone(d, rate, C4, 3.6, 3.95), tone(d, rate, C4, 4.5, 5.0)
check(a > 500 and 0.9 < b / a < 1.1, "chord held: C4 %.0f at 1.3-1.9 s, %.0f at 3.6-3.95 s (after the burst)" % (a, b))
check(gone < a / 50, "chord let go: C4 %.0f at 4.5-5.0 s" % gone)
e, l = tone(d, rate, C6, 1.02, 1.12), tone(d, rate, C6, 1.4, 1.9)
check(e > 300 and l < e / 20, "C6 let go before it started: %.0f at first, %.0f at 1.4-1.9 s" % (e, l))
s = h2[int(1.1 * rate) * 2:int(3.0 * rate) * 2]
pk = max(abs(v) for v in s)
loud = math.sqrt(sum(v * v for v in s) / len(s))
check(pk < 30100 and loud > 6000, "22 held saws: peak %d (under 30100), level %.0f (still loud)" % (pk, loud))
sys.exit(1 if bad else 0)
