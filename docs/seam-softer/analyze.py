# SPDX-License-Identifier: GPL-3.0-only
# CRYSTAL SEAM, made gentler: the numbers of one scripted minute (docs/seam-softer/make.sh runs it).
#   python3 docs/seam-softer/analyze.py build/host/seamrun LABEL
# For each STRESS (1, 4, 8), from base-S-all/-noise/-tone .wav and .log, over 6-66 s:
#   noise/tone    the level of the noise waves alone against the tonal ones alone (dB, RMS)
#   above 4 kHz   the share of the minute's energy above 4 kHz, as heard (dB under the whole)
#   peak          the loudest sample (dBFS) and the loudest 10 ms (RMS, dBFS)
#   at a break    the noise waves alone against the tonal ones alone over the 200 ms after each break (dB, RMS)
#   pile-ups      the moments where two or more crystals break within 100 ms, and the loudest 10 ms in the 150 ms after any
#   noise peak    the loudest sample of the noise waves alone, and of the tonal ones alone (dBFS)
# and writes the seam's events (time, kind, degree, size, quality; velocity apart) as LABEL-events-S<stress>.txt beside
# this file, so two runs can be compared event by event. Also build/host/seamrun-S-cut.wav: 4-64 s as heard.
import sys, os, re, wave
import numpy as np

base, label = sys.argv[1], sys.argv[2]
here = os.path.dirname(os.path.abspath(__file__))
T0, T1 = 6.0, 66.0
KIND = {0: "CLICK", 1: "QUARTZ", 2: "QUARTZ BREAK", 3: "SING", 4: "KIN", 7: "CRACKLE", 8: "STONE", 9: "AMETHYST",
        12: "SALT", 13: "OPAL", 14: "SHARD"}
BREAK = {2, 7}   # a QUARTZ breaking (SK_CRACK), any other kind breaking (its crackle, SK_SEA_BRK)


def load(p):
    w = wave.open(p, "rb")
    rate, ch = w.getframerate(), w.getnchannels()
    a = np.frombuffer(w.readframes(w.getnframes()), dtype="<i2").astype(np.float64).reshape(-1, ch)
    return rate, a


def db(x):
    return 20 * np.log10(max(x, 1e-9))


def rms(x):
    return float(np.sqrt(np.mean(x * x))) if len(x) else 0.0


def win10(m, rate):
    n = int(rate * 0.01)
    k = len(m) // n
    return np.sqrt(np.mean(m[:k * n].reshape(k, n) ** 2, axis=1))


print("CRYSTAL SEAM alone, %s: FIRST at its default knobs, STRESS as named, a shake every 10 s; measured %g-%g s" % (label, T0, T1))
print("%-7s %11s %11s %11s %9s %11s %7s %9s %11s %10s %9s %7s" % ("STRESS", "noise/tone", "at a break", "above 4kHz", "peak", "loudest10ms", "breaks", "pile-ups", "after pile", "noise peak", "tone peak", "sounds"))
for s in (1, 4, 8):
    rate, a = load("%s-%d-all.wav" % (base, s))
    _, an = load("%s-%d-noise.wav" % (base, s))
    _, at = load("%s-%d-tone.wav" % (base, s))
    i0, i1 = int(T0 * rate), int(T1 * rate)
    m = a[i0:i1].mean(axis=1) / 32768.0
    mn = an[i0:i1].mean(axis=1) / 32768.0
    mt = at[i0:i1].mean(axis=1) / 32768.0
    nt = db(rms(mn)) - db(rms(mt))
    spec = np.abs(np.fft.rfft(m)) ** 2
    f = np.fft.rfftfreq(len(m), 1.0 / rate)
    hi = db(np.sqrt(spec[f >= 4000].sum() / max(spec.sum(), 1e-30)))
    peak = db(float(np.max(np.abs(a[i0:i1]))) / 32768.0)
    w10 = win10(m, rate)
    log = open("%s-%d-all.log" % (base, s)).read()
    ev = [(int(t), int(k), int(d), int(v), int(z), int(q)) for t, k, d, v, z, q in
          re.findall(r"^ *(\d+) ms  seam sound: kind (\d+), deg (\d+), vel (\d+), size (\d+), qual (\d+)$", log, re.M)]
    brk = {}
    for t, k, d, v, z, q in ev:
        if k in BREAK:
            brk[t] = brk.get(t, 0) + 1
    bt = sorted(t for t, n in brk.items() for _ in range(n) if T0 * 1000 <= t < T1 * 1000)
    piles = sorted(set(bt[i] for i in range(len(bt) - 1) if bt[i + 1] - bt[i] <= 100))
    mask = np.zeros(len(m), bool)
    for t in bt:
        j = int((t / 1000.0 - T0) * rate)
        mask[j:j + int(0.2 * rate)] = True
    atb = db(rms(mn[mask])) - db(rms(mt[mask]))
    after = -200.0
    for t in piles:
        j0 = int((t / 1000.0 - T0) * 100)
        if 0 <= j0 < len(w10):
            after = max(after, db(float(np.max(w10[j0:j0 + 15]))))
    nb = sum(n for t, n in brk.items() if T0 * 1000 <= t < T1 * 1000)
    nsounds = sum(1 for e in ev if T0 * 1000 <= e[0] < T1 * 1000)
    print("%-7d %+8.1f dB %+8.1f dB %+8.1f dB %+6.1f dB %+8.1f dB %7d %9d %+8.1f dB %+7.1f dB %+6.1f dB %7d" % (
        s, nt, atb, hi, peak, db(float(np.max(w10))), nb, len(piles), after, db(float(np.max(np.abs(an[i0:i1]))) / 32768.0), db(float(np.max(np.abs(at[i0:i1]))) / 32768.0), nsounds))
    with open(os.path.join(here, "%s-events-S%d.txt" % (label, s)), "w") as o:
        o.write("# CRYSTAL SEAM alone, STRESS %d (%s): ms, sound, degree, size, quality, velocity\n" % (s, label))
        for t, k, d, v, z, q in ev:
            o.write("%6d  %-12s %2d %d %d  vel %d\n" % (t, KIND.get(k, str(k)), d, z, q, v))
    # the minute as heard, 4-64 s, for the ear
    c0, c1 = int(4.0 * rate), int(64.0 * rate)
    ow = wave.open("%s-%d-cut.wav" % (base, s), "wb")
    ow.setnchannels(a.shape[1]); ow.setsampwidth(2); ow.setframerate(rate)
    ow.writeframes(a[c0:c1].astype("<i2").tobytes()); ow.close()
print()
print("noise/tone: the noise waves alone against the tonal ones alone; above 4 kHz: that share of the energy; peak: the")
print("loudest sample; loudest10ms: the loudest 10 ms; at a break: noise/tone over the 200 ms after each break; pile-ups:")
print("breaks within 100 ms of the next; after pile: the")
print("loudest 10 ms within 150 ms of one; noise peak, tone peak: the loudest sample of each alone (dBFS but the first three)")
