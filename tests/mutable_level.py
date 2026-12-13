# SPDX-License-Identifier: GPL-3.0-only
# The MUTABLE engine's loudness against FM-ARCAVE's own (docs/MUTABLE.md). tests/scripts/rvoices.txt (RVOICE=1) plays
# every voice of the music room's instruments one by one, 2.5 s apart; tests/mutable_test.sh plays it twice, once with
# the room's SOUND ENGINE on ARCAVE and once on MUTABLE (MUT=n), and this measures each voice in both.
#   python3 tests/mutable_level.py ARCAVE_BASE MUTABLE_BASE [--report] [--tol DB]
# Each voice's level (RMS over the 2 s after it begins, both channels) through MUTABLE against ARCAVE, the engines its
# notes took (the MUTABLE run's log), and, per engine, the middle of its voices' differences.
#   pass   the middle of every voice the engines played within 2 dB of ARCAVE (MUTABLE VOICE AUTO; a voice forced on
#          one engine: within --tol dB, default 3); each engine (or set of engines) heard in four voices or more, its
#          middle within tol (a dB more for a set); no voice further than 4 x tol (AUTO; forced: 6 x tol, an engine on
#          every kind of voice), a voice's the mean of its two strengths: ARCAVE's string plucks a new burst of noise each
#          time, and a short string's level differs by up to 8 dB from pluck to pluck (SEAM KIN); none silent that
#          ARCAVE sounds, nothing clipped (no sample at full scale), no offset from zero that ARCAVE's voice has not (12 %)
import sys, wave, struct, math, re, statistics


def load(base):
    w = wave.open(base + ".wav", "rb")
    rate, ch = w.getframerate(), w.getnchannels()
    d = w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    log = open(base + ".out").read()
    return rate, a[0::ch], a[1::ch], log


ROW = re.compile(r"^ *(\d+) ms  rvoice (\d+): (.+?), vel (\d+): asked ([0-9a-f]{8})$", re.M)
MUT = re.compile(r"^ *(\d+) ms  mutable (\w+), slot (\d+), wave (\d+), note of (\d+) ms", re.M)


def levels(base):
    rate, L, R, log = load(base)
    out = []
    for ms, k, name, vel, dig in ROW.findall(log):
        t0 = int(ms) / 1000.0
        i0, i1 = int(t0 * rate), min(int((t0 + 2.0) * rate), len(L))
        s = [(L[i] + R[i]) / 2.0 for i in range(i0, i1)]
        rms = math.sqrt(sum(v * v for v in s) / len(s)) if s else 0.0
        peak = max(max(abs(L[i]), abs(R[i])) for i in range(i0, i1)) if s else 0
        mean = sum(s) / len(s) if s else 0.0
        out.append((int(ms), int(k), name, int(vel), rms, peak, mean))
    return out, log


def db(x):
    return 20 * math.log10(max(x, 1e-9))


args = [a for a in sys.argv[1:] if not a.startswith("--")]
tol = 3.0
if "--tol" in sys.argv:
    tol = float(sys.argv[sys.argv.index("--tol") + 1]); args = [a for a in args if a != str(sys.argv[sys.argv.index("--tol") + 1])]
report = "--report" in sys.argv
A, alog = levels(args[0])
M, mlog = levels(args[1])
notes = [(int(ms), m) for ms, m, s, w, d in MUT.findall(mlog)]
auto = re.search(r"sound engine MUTABLE, voice AUTO", mlog) is not None
if len(A) != len(M) or len(A) < 50:
    print("FAIL  mutable level: %d voices through ARCAVE, %d through MUTABLE" % (len(A), len(M)))
    sys.exit(1)
fail = []
per = {}
pervoice = {}
rows = []
for (ta, ka, na, va, ra, pa, ma), (tm, km, nm, vm, rm, pm, mm) in zip(A, M):
    eng = sorted({m for t, m in notes if tm - 5 <= t < tm + 2400})
    d = db(rm) - db(ra) if ra > 1 else 0.0
    rows.append((na, va, db(ra), db(rm), d, pm, eng))
    if not eng:
        continue                                 # (no note of the room's: the same sound)
    key = "+".join(eng)
    per.setdefault(key, []).append(d)
    if ra > 30 and rm < 3:
        fail.append("%s vel %d silent through MUTABLE" % (na, va))
    if pm >= 32767:
        fail.append("%s vel %d clipped (peak %d)" % (na, va, pm))
    if abs(mm - ma) > 0.12 * max(rm, 1.0) and abs(mm - ma) > 30:   # (an offset ARCAVE's voice does not have)
        fail.append("%s vel %d offset from zero (%.0f)" % (na, va, mm))
    if ra > 10:
        pervoice.setdefault(na, []).append((ra, d))
if report:
    print("%-20s %4s %8s %8s %7s %6s  %s" % ("voice", "vel", "ARCAVE", "MUTABLE", "diff", "peak", "engines"))
    for na, va, a, m, d, pm, eng in rows:
        print("%-20s %4d %8.1f %8.1f %+7.1f %6d  %s" % (na, va, a, m, d, pm, " ".join(eng) or "-"))
    print()
for key in sorted(per):
    med = statistics.median(per[key])
    print("%-24s %2d voices, middle %+5.1f dB (from %+.1f to %+.1f)" % (key, len(per[key]), med, min(per[key]), max(per[key])))
    if len(per[key]) >= 4 and abs(med) > (tol if "+" not in key else tol + 1.0):   # (a voice of several engines: a dB more)
        fail.append("%s: middle %+.1f dB" % (key, med))
for na, rd in pervoice.items():
    ds = [d for ra, d in rd]
    if max(ra for ra, d in rd) > 30 and abs(sum(ds) / len(ds)) > (4 if auto else 6) * tol:
        fail.append("%s %+.1f dB (%s)" % (na, sum(ds) / len(ds), ", ".join("%+.1f" % d for d in ds)))
alld = [d for k in per for d in per[k]]
if alld:
    print("%-24s %2d voices, middle %+5.1f dB" % ("ALL", len(alld), statistics.median(alld)))
    if abs(statistics.median(alld)) > (2.0 if auto else tol):
        fail.append("all the voices: middle %+.1f dB" % statistics.median(alld))
if fail:
    for f in fail:
        print("FAIL  mutable level: " + f)
    sys.exit(1)
print("ok    mutable level: %d voices, their middle %+.1f dB from ARCAVE, every engine heard in four or more within %.0f dB" % (len(M), statistics.median(alld), tol))
