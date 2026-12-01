# SPDX-License-Identifier: GPL-3.0-only
# tests/dishq_test.sh: each note HOLD=12 played, as the difference of the two runs' sound, its first 1.2 s.
# VOLUME: in every SOUND the note at VOLUME 0 is 12 dB (+-1) under the same at full (a quarter: still clearly heard).
# SOUND QUALITIES: what is heard of a note, measured: its loudness over time (20 ms steps, dB: attack, length, tremolo),
# its brightness over time (the RMS of its slope against its own, 20 ms steps, the mean and a third of the most, in semitones of that ratio: TONE, ratio,
# fold) and how much its pitch wavers (cents, cycle by cycle: vibrato). A quality at 0 or at 8 against its default must
# differ by at least 2.5 times what two notes of that SOUND at the same setting differ by (measured, its worst such pair) at one end,
# and the knob must reach most of that at the other end where that end is not the default; and no setting may take the
# note more than 9 dB under its default (nothing goes nearly silent).
#   python3 tests/dishq_level.py build/host/dishq.log build/host/dishq.wav build/host/dishqq.wav
import array, math, re, sys, wave
def load(p):
    w = wave.open(p); a = array.array("h", w.readframes(w.getnframes()))
    return [(a[i] + a[i + 1]) / 2 for i in range(0, len(a) - 1, 2)]
A, B = load(sys.argv[2]), load(sys.argv[3])
def seg(t): s = int(t * 44.1); return [x - y for x, y in zip(A[s:s + 52920], B[s:s + 52920])]
def rms(x): return math.sqrt(sum(v * v for v in x) / max(1, len(x)))
def db(x): return 20 * math.log10(max(rms(x), 1e-3))
def feats(x):
    env = [db(x[i:i + 882]) for i in range(0, len(x) - 882, 882)]
    top = max(env); env = [max(e, top - 50) for e in env]
    br = []
    for i in range(0, len(x) - 882, 882):
        f = x[i:i + 882]; r = rms(f)
        if 20 * math.log10(max(r, 1e-3)) > top - 30: br.append(12 * math.log2(max(rms([f[k] - f[k - 1] for k in range(1, len(f))]), 1e-3) / max(r, 1e-3)))
    sm = x[:26460]
    for w in (64, 64, 64, 64, 64):                       # (the first 0.6 s, low-passed three times over: the fundamental, 220 Hz)
        c = [0.0]
        for v in sm: c.append(c[-1] + v)
        sm = [(c[i + w] - c[i]) / w for i in range(len(sm) - w)]
    zc = [i - sm[i - 1] / (sm[i] - sm[i - 1]) for i in range(1, len(sm)) if sm[i - 1] < 0 <= sm[i] and sm[i] != sm[i - 1]]
    per = [b - a for a, b in zip(zc, zc[1:]) if 100 < b - a < 400]
    per = per[len(per) // 5:]
    pw = 0.0
    if len(per) > 10:
        m = sorted(per)[len(per) // 2]; c = [1200 * math.log2(p / m) for p in per if abs(1200 * math.log2(p / m)) < 200]
        pw = math.sqrt(sum(v * v for v in c) / max(1, len(c)))
    return env, br, pw
def dist(a, b):
    (ea, ba, pa), (eb, bb, pb) = a, b
    e = sum(abs(x - y) for x, y in zip(ea, eb)) / max(1, min(len(ea), len(eb)))
    n = min(len(ba), len(bb)); dd = [abs(x - y) for x, y in zip(ba[:n], bb[:n])] or [0]
    br = sum(dd) / len(dd) + 0.3 * max(dd) + abs(len(ba) - len(bb)) * 0.5   # (the mean, and the most at any moment: a pluck's first 20 ms)
    return e + br + abs(pa - pb) / 5
vol, qual = {}, {}
for l in open(sys.argv[1]):
    m = re.match(r"\s*(\d+) ms  test: sound (\S+) volume (\d+)", l)
    if m: vol[(m.group(2), int(m.group(3)))] = seg(int(m.group(1)))
    m = re.match(r"\s*(\d+) ms  test: sound (\S+) quality (\S+) at (\d+)", l)
    if m: qual.setdefault((m.group(2), m.group(3)), []).append((int(m.group(4)), seg(int(m.group(1)))))
bad, out = [], []
if len(vol) != 24 or len(qual) != 48: bad.append("the notes were not all played: %d volumes, %d qualities" % (len(vol), len(qual)))
for (s, v), x in sorted(vol.items()):
    if v: continue
    d = db(x) - db(vol[(s, 8)])
    out.append("%s %+.1f" % (s, d))
    if abs(d + 12) > 1: bad.append("%s at VOLUME 0: %+.1f dB against full, not -12" % (s, d))
F = {k: [(v, feats(x), x) for v, x in l] for k, l in qual.items()}
noise = {}
for (s, q), l in F.items():                      # two notes at the same setting: a SOUND's default played twice
    for (va, fa, _), (vb, fb, _) in ((l[0], l[1]), (l[1], l[2])):
        if va == vb: noise[s] = max(noise.get(s, 0.0), dist(fa, fb))
qo = []
for (s, q), l in sorted(F.items()):
    if len(l) != 3: continue
    need = max(2.5 * noise.get(s, 99), 1.0)
    (v0, f0, x0), (vd, fd, xd), (v8, f8, x8) = l
    d0, d8 = dist(f0, fd), dist(f8, fd)
    qo.append("%s %s %.1f/%.1f" % (s, q, d0, d8))
    if max(d0, d8) < need: bad.append("%s's %s barely heard: %.1f at 0, %.1f at 8 (two equal notes differ by %.1f)" % (s, q, d0, d8, noise.get(s, 99)))
    elif v0 != vd and v8 != vd and min(d0, d8) < need / 2: bad.append("%s's %s does little on one side: %.1f at 0, %.1f at 8" % (s, q, d0, d8))
    lo = min(db(x0), db(x8)) - db(xd)
    if lo < -9: bad.append("%s's %s takes the note %.1f dB under its default" % (s, q, lo))
for b in bad: print("FAIL dishq: " + b)
if not bad: print("dishq: VOLUME 0 against full: " + ", ".join(out) + "; two equal notes: " + ", ".join("%s %.1f" % kv for kv in sorted(noise.items())) + "; qualities heard (0/8 against default): " + ", ".join(qo))
sys.exit(1 if bad else 0)
