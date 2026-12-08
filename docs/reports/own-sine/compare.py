# SPDX-License-Identifier: GPL-3.0-only
# old.wav against new.wav, sample for sample (the same run of the game, so they line up without shifting):
#   python3 compare.py OLDDIR NEWDIR NAME ...
# For each: the whole run's level of (new - old) against old's, in dB; the worst 100 ms (where old is louder than
# -60 dBFS) and when; the largest single-sample difference; the signal's own level. Needs numpy.
import sys
import wave
import numpy as np


def load(p):
    w = wave.open(p)
    a = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(np.float64)
    return a


def db(x):
    return 10 * np.log10(max(x, 1e-30))


od, nd = sys.argv[1], sys.argv[2]
print("| performance | length | signal (dBFS RMS) | new - old, whole run (dB re signal) | worst 100 ms (dB re signal), at | largest sample difference |")
print("|---|---|---|---|---|---|")
for n in sys.argv[3:]:
    o, w = load("%s/%s.wav" % (od, n)), load("%s/%s.wav" % (nd, n))
    if len(o) != len(w):
        print("| %s | lengths differ: %d / %d |" % (n, len(o), len(w)))
        continue
    d = w - o
    whole = db((d * d).mean() / (o * o).mean())
    W = 4410 * 2                                 # 100 ms of interleaved stereo
    m = len(o) // W
    oo = (o[:m * W].reshape(m, W) ** 2).mean(1)
    dd = (d[:m * W].reshape(m, W) ** 2).mean(1)
    ok = oo > (32768 * 10 ** (-60 / 20)) ** 2
    r = np.where(ok, dd / np.maximum(oo, 1e-30), 0)
    i = int(np.argmax(r))
    print("| %s | %.1f s | %.1f | %.1f | %.1f at %.1f s | %d |" % (
        n, len(o) / 2 / 44100, db((o * o).mean() / 32768 ** 2), whole, db(r[i]), i * 0.1, int(np.abs(d).max())))
