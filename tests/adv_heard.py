# SPDX-License-Identifier: GPL-3.0-only
"""(F8 stage 2) a note's LEVEL and TONE, heard: advtone0 (as put), advtone1 (KNOB 3: TONE 14), advtone2 (KNOB 2: LEVEL 36),
each less advtone3 (LEVEL 1: the cave without the note; the synth is the same sample for sample), from 6.05 s to 7.5 s
(the note played by PLAY, long after the keys' and the knobs' own sounds).
LEVEL 36 against 100 (each less LEVEL 1): 35/99 of it, -9.0 dB, within 1.5 dB. TONE 14: brighter than the SOUND's own (HOLLOW ends its sweep
at 40 of 255), its first difference at least 1.3 times as strong for the same loudness.
    python3 tests/adv_heard.py build/host"""
import math, struct, sys, wave

def window(path, t0=6.05, t1=7.5):
    w = wave.open(path)
    rate, ch, n = w.getframerate(), w.getnchannels(), w.getnframes()
    raw = w.readframes(n)
    s = struct.unpack("<%dh" % (n * ch), raw)
    mono = [sum(s[i * ch:(i + 1) * ch]) / ch for i in range(n)]
    return mono[int(t0 * rate):int(t1 * rate)]

def rms(x): return math.sqrt(sum(v * v for v in x) / max(1, len(x)))
def bright(x): return rms([x[i] - x[i - 1] for i in range(1, len(x))]) / max(1e-9, rms(x))

d = sys.argv[1] if len(sys.argv) > 1 else "build/host"
a, t, l, z = (window(f"{d}/advtone{v}.wav") for v in (0, 1, 2, 3))
a, t, l = ([p - q for p, q in zip(x, z)] for x in (a, t, l))
lv = 20 * math.log10(rms(l) / rms(a))
br = bright(t) / bright(a)
print(f"adv_heard: LEVEL 36 is {lv:+.1f} dB (want -9.0 +-1.5); TONE 14 is {br:.2f} times as bright (want 1.3 or more)")
ok = abs(lv + 9.0) <= 1.5 and br >= 1.3
print("adv_heard: passed" if ok else "adv_heard: FAILED")
sys.exit(0 if ok else 1)
