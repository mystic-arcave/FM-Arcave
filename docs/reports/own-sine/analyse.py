# SPDX-License-Identifier: GPL-3.0-only
# The numbers of docs/reports/own-sine/REPORT.md's routine table, from what measure.c wrote (needs numpy):
#   python3 analyse.py DIR
# For each routine: the largest and RMS error against 32767 sin (the exact phase), THD over one cycle (every harmonic
# against the fundamental, 2^20 phases, so nothing but harmonics), the largest harmonic, and for the low note
# (27.5 Hz) everything that is not the note against the note (THD+N); then old against new, sample by sample.
import sys
import numpy as np

d = sys.argv[1]
N = 1 << 20
k = np.arange(N, dtype=np.float64)
ref_c = 32767.0 * np.sin(2 * np.pi * k / N)
inc = np.uint32(int(27.5 / 44100.0 * 4294967296.0))
ph = (np.arange(N, dtype=np.uint64) * int(inc)) & 0xFFFFFFFF
ref_l = 32767.0 * np.sin(2 * np.pi * ph.astype(np.float64) / 4294967296.0)


def load(name, kind):
    return np.fromfile("%s/%s.%s" % (d, name, kind), dtype=np.int32).astype(np.float64)


def db(x):
    return 10 * np.log10(x)


def thd_cycle(y):
    s = np.abs(np.fft.rfft(y)) ** 2
    fund = s[1]
    rest = s[2:].sum() + s[0]
    top = int(np.argmax(s[2:]) + 2)
    return db(rest / fund), top, db(s[top] / fund)


def thdn_low(y):
    # the best-fitting sine at the note's own phase taken out; what is left against it
    a = np.dot(y, ref_l) / np.dot(ref_l, ref_l)
    r = y - a * ref_l
    return db(np.dot(r, r) / np.dot(a * ref_l, a * ref_l))


print("| routine | peak | max error (LSB) | RMS error (LSB) | THD, one cycle (dB) | largest harmonic (dB) | low note THD+N (dB) |")
print("|---|---|---|---|---|---|---|")
res = {}
for n in ("old", "new"):
    c, l = load(n, "cycle"), load(n, "low")
    e = c - ref_c
    t, h, hdb = thd_cycle(c)
    res[n] = (c, l)
    print("| %s | %+d / %+d | %.2f | %.2f | %.1f | %.1f (harmonic %d) | %.1f |" % (
        n, int(c.max()), int(c.min()), np.abs(e).max(), np.sqrt((e * e).mean()), t, hdb, h, thdn_low(l)))
for a, b in (("old", "new"),):
    dc = res[b][0] - res[a][0]
    dl = res[b][1] - res[a][1]
    print("\n%s -> %s: largest difference %d LSB; RMS difference against the signal %.1f dB (one cycle), %.1f dB (low note)" % (
        a, b, int(np.abs(dc).max()), db((dc * dc).mean() / (res[a][0] ** 2).mean()), db((dl * dl).mean() / (res[a][1] ** 2).mean())))
