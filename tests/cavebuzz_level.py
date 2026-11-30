# SPDX-License-Identifier: GPL-3.0-only
# O30: the cave before the jukebox is mended, standing still (tests/scripts/cavebuzz.txt, STORY 3, SCENE 9). The cave's
# hum (55 Hz, ac_synth.h) went into the echo on one sample in eight, a pulse train that buzzed at 44100/8 Hz and its
# multiples, 55 Hz either side. Here: those six tones must be gone (the old code: 25, 25, 14, 14, 10, 10; the
# mended cave, no hum at all: under 0.5), and the hum itself still there at its level (the old code: 2110 at 55 Hz;
# the mended cave, the music alone: 48).
#   python3 tests/cavebuzz_level.py build/host/cavebuzz
import sys, wave, struct, math


def mono(path):
    w = wave.open(path, "rb")
    rate, ch = w.getframerate(), w.getnchannels()
    d = w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    return rate, [(a[i] + a[i + ch - 1]) / 2 for i in range(0, len(a), ch)]


def tone(x, f, rate):   # the level of one frequency (Goertzel, Hann window)
    c, s1, s2, n = 2 * math.cos(2 * math.pi * f / rate), 0.0, 0.0, len(x)
    for i, v in enumerate(x):
        s = v * (0.5 - 0.5 * math.cos(2 * math.pi * i / (n - 1))) + c * s1 - s2
        s2, s1 = s1, s
    return math.sqrt(max(s1 * s1 + s2 * s2 - c * s1 * s2, 0.0)) / n * 4


rate, a = mono(sys.argv[1] + ".wav")
x = a[5 * rate:5 * rate + 8192]
buzz = [(f, tone(x, f, rate)) for k in (1, 2, 3) for f in (rate * k / 8 - 55, rate * k / 8 + 55)]
hum = max(tone(x, f, rate) for f in (54, 55, 56))
worst = max(m for f, m in buzz)
print("the buzz's tones:", ", ".join("%.0f Hz %.1f" % b for b in buzz))
print("the hum at 55 Hz: %.0f" % hum)
sys.exit(0 if worst < 1.5 and 1700 < hum < 2500 else 1)
