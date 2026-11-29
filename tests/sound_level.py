# SPDX-License-Identifier: GPL-3.0-only
# The song's twelve SOUNDs (ALGORITHM at the dish), measured (tests/wave_test.sh): tests/scripts/sounds.txt with HOLD=5
# plays a note in each, one a second from 1 s; the same run without HOLD gives the difference. Each is within 4 dB of
# GLASS (its first 0.3 s) and centred.
#   python3 tests/sound_level.py build/host/sounds build/host/soundsq
import sys, wave, struct, math


def left(p):
    w = wave.open(p + ".wav", "rb")
    r, c = w.getframerate(), w.getnchannels()
    d = w.readframes(w.getnframes())
    return r, struct.unpack("<%dh" % (len(d) // 2), d)[0::c]


r, m = left(sys.argv[1])
_, q = left(sys.argv[2])
x = [a - b for a, b in zip(m, q)]
bad, base = 0, None
for k, n in enumerate(["GLASS", "BELL", "KEYS", "PLUCK", "TEAR", "HOLLOW", "CLANG", "BUZZ", "STRING", "PIPE", "CHOIR", "SWARM"]):
    s = x[int((1 + k) * r):int((1 + k + 0.3) * r)]
    v = math.sqrt(sum(a * a for a in s) / len(s))
    mean = sum(s) / len(s)
    base = base or v
    db = 20 * math.log10(v / base)
    ok = abs(db) <= 4 and abs(mean) < v * 0.05
    print("%s  %-7s level %d (%+.1f dB against GLASS), mean %d" % ("ok   " if ok else "FAIL ", n, v, db, mean))
    bad |= not ok
sys.exit(bad)
