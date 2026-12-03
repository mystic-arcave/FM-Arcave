#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""DOUBLE JUMP's note at the jump notes' level (tests/dj_test.sh): the same cave run (djstill) at JNV=0 and JNV=100,
unlocked and not. Unlocked, the second jump's note is in the window after the second press and changes with JNV;
not unlocked, nothing there changes with JNV (no second jump, no note).
    dj_level.py UNLOCKED0.wav UNLOCKED100.wav LOCKED0.wav LOCKED100.wav"""
import sys, wave, struct

def window(path, t0=1.80, t1=2.30):
    w = wave.open(path, 'rb')
    rate, ch, n = w.getframerate(), w.getnchannels(), w.getnframes()
    raw = w.readframes(n)
    s = struct.unpack('<%dh' % (len(raw) // 2), raw)
    a, b = int(t0 * rate) * ch, int(t1 * rate) * ch
    return s[a:b]

def rms_diff(p, q):
    x, y = window(p), window(q)
    m = min(len(x), len(y))
    return (sum((x[i] - y[i]) ** 2 for i in range(m)) / max(m, 1)) ** 0.5

u0, u100, l0, l100 = sys.argv[1:5]
du, dl = rms_diff(u0, u100), rms_diff(l0, l100)
print(f"dj_level: JNV 0 against 100 after the second press: unlocked {du:.1f}, not unlocked {dl:.1f}")
if du < 50:
    sys.exit("dj_level: the second jump's note does not follow the jump notes' level")
if dl > du / 10:
    sys.exit("dj_level: not unlocked, something after the second press still follows the jump notes' level")
print("dj_level: ok")
