# SPDX-License-Identifier: GPL-3.0-only
# Movement on held notes (sfx_move), measured (tests/move_test.sh): tests/scripts/holdm.txt rendered with HOLD=3 and
# without; the difference is the five held notes alone.
#   1-2.5 s  A4 sine, vibrato 30 cents at 6 Hz: its pitch swings 10-20 Hz top to bottom, centred on 440
#   3-4.5 s  A4 sine, tremolo 200: its level swings by 3 times or more
#   5-6.5 s  A3 square, width 220 at 1 Hz: it stays centred (the width moves it off zero, the engine takes that out),
#            and its second harmonic (none in an even square) comes and goes
#   7-8.5 s  A2 saw through a low-pass, cutoff +-24 semitones at 1 Hz: its brightness swings by 2 times or more
#   9-10.5 s A4 sine, vibrato after 0.6 s: steady for the first half second, swinging later
#   python3 tests/move_level.py build/host/holdm build/host/holdmq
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


def pitches(t0, t1, win=0.02):
    """the pitch in each window, from the time between upward zero crossings"""
    out = []
    t = t0
    while t + win <= t1:
        s = seg(t, t + win)
        ups = [i + s[i] / (s[i] - s[i + 1]) for i in range(len(s) - 1) if s[i] < 0 <= s[i + 1] and s[i] != s[i + 1]]
        if len(ups) >= 3:
            out.append(rate * (len(ups) - 1) / (ups[-1] - ups[0]))
        t += win
    return out


def rmss(t0, t1, win=0.025, f=lambda s: s):
    out, t = [], t0
    while t + win <= t1:
        s = f(seg(t, t + win))
        out.append(math.sqrt(sum(v * v for v in s) / len(s)))
        t += win
    return out


def tone(s, f):
    k = 2 * math.cos(2 * math.pi * f / rate)
    p = qq = 0.0
    for v in s:
        p, qq = v + k * p - qq, p
    return 2 * math.sqrt(max(p * p + qq * qq - k * p * qq, 0)) / len(s)


bad = 0


def check(ok, msg):
    global bad
    print(("ok    " if ok else "FAIL  ") + msg)
    bad |= not ok


p = pitches(1.4, 2.4)
check(10 < max(p) - min(p) < 20 and abs((max(p) + min(p)) / 2 - 440) < 3,
      "vibrato: pitch %.1f-%.1f Hz" % (min(p), max(p)))
r = rmss(3.4, 4.4)
check(max(r) > 3 * min(r), "tremolo: level %d-%d" % (min(r), max(r)))
s = seg(5.3, 6.4)
mean, pk = sum(s) / len(s), max(abs(v) for v in s)
h2 = [tone(seg(t, t + 5 / 220.0), 440) for t in [5.3 + i * 0.02 for i in range(55)]]   # (five cycles of A3 at a time)
check(abs(mean) < pk * 0.03 and max(h2) > 4 * min(h2) and max(h2) > 300,
      "square's width: mean %d of peak %d, 2nd harmonic %d-%d" % (mean, pk, min(h2), max(h2)))
b = rmss(7.3, 8.4, 0.05, lambda s: [s[i + 1] - s[i] for i in range(len(s) - 1)])
check(max(b) > 2 * min(b), "filter: brightness %d-%d" % (min(b), max(b)))
p0, p1 = pitches(9.05, 9.5), pitches(10.0, 10.45)
check(max(p0) - min(p0) < 2 and max(p1) - min(p1) > 10,
      "vibrato after a wait: %.1f-%.1f Hz first, then %.1f-%.1f Hz" % (min(p0), max(p0), min(p1), max(p1)))
sys.exit(bad)
