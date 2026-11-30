# SPDX-License-Identifier: GPL-3.0-only
"""(F8 stage 3) a track's settings and a hit's, measured: each run puts one note (track 1, HOLLOW) or one hit (the KIT's
THUD) on step 0, changes one thing on VOICE or THE KIT, and plays it from 6 s. Each run less its silent twin (advtone3:
the note at LEVEL 1; advk2: the hit at LEVEL 0; the synth is the same sample for sample), from 6.05 s:
  advv1 TONE 12          brighter than the SOUND's own (first difference 1.3 times as strong for the same loudness)
  advv2 OCTAVE +1        twice the pitch (by autocorrelation, 1.95 to 2.05 times)
  advv3 TREMOLO 8        the loudness moves: against the note's own, 20 ms at a time, its loudest at least 3 times its quietest
  advv4 ATTACK 8         its first 30 ms under half as loud as the note's own
  advv5 DRIVE 8          brighter (1.2 times), and within 6 dB of the note without it
  advk1 LEVEL 4          -6.0 dB against LEVEL 8, within 1.5 dB
  advk3 SKIN, FALL 0, TUNE A4        440 Hz within 1 %
  advk4 the same, +50 cents (KNOB 1) 452.9 Hz within 1 %
and every one centred (its mean under 5 % of its level) and heard (its level over 50).
    python3 tests/adv_voice_level.py build/host"""
import math, struct, sys, wave

def mono(path):
    w = wave.open(path)
    rate, ch, n = w.getframerate(), w.getnchannels(), w.getnframes()
    s = struct.unpack("<%dh" % (n * ch), w.readframes(n))
    return rate, [sum(s[i * ch:(i + 1) * ch]) / ch for i in range(n)]

def rms(x): return math.sqrt(sum(v * v for v in x) / max(1, len(x)))
def bright(x): return rms([x[i] - x[i - 1] for i in range(1, len(x))]) / max(1e-9, rms(x))
def crossings(x): return sum(1 for i in range(1, len(x)) if (x[i - 1] < 0) != (x[i] < 0))
def freq(x, rate):                                 # from the first to the last upward crossing
    up = [i for i in range(1, len(x)) if x[i - 1] < 0 <= x[i]]
    if len(up) < 3: return 0.0
    def at(i): return i - 1 + (-x[i - 1]) / (x[i] - x[i - 1])
    return (len(up) - 1) * rate / (at(up[-1]) - at(up[0]))
def pitch(x, rate):                                # the first autocorrelation peak within 85 % of the highest
    rs = [(l, sum(x[i] * x[i + l] for i in range(0, len(x) - l, 2))) for l in range(20, 500)]
    m = max(v for _, v in rs)
    for (_, a), (l, b), (_, c) in zip(rs, rs[1:], rs[2:]):
        if b > 0.85 * m and b >= a and b >= c: return rate / l
    return 0.0
def swing(x, b, n):                                # x against b, n samples at a time: loudest over quietest
    r = [rms(x[i:i + n]) / rms(b[i:i + n]) for i in range(0, len(x) - n, n) if rms(b[i:i + n]) > 200]
    return max(r) / max(1e-9, min(r))

d = sys.argv[1] if len(sys.argv) > 1 else "build/host"
rate, _ = mono(f"{d}/advtone0.wav")
def sig(name, ref, t0=6.05, t1=7.0):
    _, a = mono(f"{d}/{name}.wav"); _, z = mono(f"{d}/{ref}.wav")
    return [p - q for p, q in zip(a[int(t0 * rate):int(t1 * rate)], z[int(t0 * rate):int(t1 * rate)])]

bad = 0
def check(ok, line):
    global bad
    print(("ok    " if ok else "FAIL  ") + line); bad |= not ok
base = sig("advtone0", "advtone3")
for name in ("advtone0", "advv1", "advv2", "advv3", "advv4", "advv5"):
    x = sig(name, "advtone3")
    check(rms(x) > 50 and abs(sum(x) / len(x)) < 0.05 * rms(x), f"{name}: heard (level {rms(x):.0f}) and centred (mean {sum(x) / len(x):.1f})")
v = sig("advv1", "advtone3"); check(bright(v) / bright(base) >= 1.3, f"TONE 12: {bright(v) / bright(base):.2f} times as bright")
r = pitch(sig("advv2", "advtone3", 6.1, 6.2), rate) / max(1e-9, pitch(sig("advtone0", "advtone3", 6.1, 6.2), rate))
check(1.95 <= r <= 2.05, f"OCTAVE +1: {r:.2f} times the pitch")
r = swing(sig("advv3", "advtone3"), base, rate // 50); check(r >= 3, f"TREMOLO 8: its loudest {r:.1f} times its quietest, against the note's own")
v = sig("advv4", "advtone3", 6.04, 6.07); b = sig("advtone0", "advtone3", 6.04, 6.07); r = rms(v) / max(1e-9, rms(b))
check(r < 0.5, f"ATTACK 8: its first 30 ms {r:.2f} of the note's own")
v = sig("advv5", "advtone3"); db = 20 * math.log10(rms(v) / rms(base))
check(bright(v) / bright(base) >= 1.2 and abs(db) <= 6, f"DRIVE 8: {bright(v) / bright(base):.2f} times as bright, {db:+.1f} dB")
k0 = sig("advk0", "advk2"); k1 = sig("advk1", "advk2")
check(rms(k0) > 50 and abs(sum(k0) / len(k0)) < 0.05 * rms(k0), f"THUD: heard (level {rms(k0):.0f}) and centred")
db = 20 * math.log10(rms(k1) / rms(k0)); check(abs(db + 6.0) <= 1.5, f"THUD LEVEL 4: {db:+.1f} dB (want -6.0)")
for name, want in (("advk3", 440.0), ("advk4", 452.89)):
    f = freq(sig(name, "advk2", 6.05, 6.25), rate)
    check(abs(f / want - 1) <= 0.01, f"{name}: {f:.1f} Hz (want {want:.1f})")
print("adv_voice_level: " + ("FAILED" if bad else "passed"))
sys.exit(1 if bad else 0)
