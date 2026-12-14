# SPDX-License-Identifier: GPL-3.0-only
# Each pitched wave held as a note of the music room's, through FM-ARCAVE's own sound and through the MUTABLE engine
# (docs/MUTABLE.md; tests/scripts/mvwaves.txt with MVWAVES=n, ac_test_mvwaves in arcave.c): every wave at A3, A5 and A1,
# its level the RMS of 0.1-0.9 s after it begins, the game's own sound taken away (the same run without notes).
#   python3 tests/mutable_waves.py QUIET ARCAVE RUN [RUN ...] [--table] [--tol DB]
# Each RUN's every note against ARCAVE's same note, in dB.
#   --table   print every note
#   --write   (each RUN of one MUTABLE VOICE) add each wave's difference, the middle of its three octaves, to that
#             engine's row of firmware/mutable/mv_level.h: run the engines again and they are as loud as the waves
#   --timed   (with --write or --write-tilt) the runs are MVTIMED=1's, notes of 1 s not held: the second pair of tables
#   --write-tilt  (the same runs) add how each engine's and each wave's difference leans with pitch to MV_TILT
#   pass      each RUN: no note silent that ARCAVE sounds, the middle of its notes within --tol dB (default 3), and no
#             note further than 4 x tol (a forced voice over every kind of wave, at three octaves); and the engines that
#             stand in for a wave's tone (HARMONIC, ANALOG, FM), at A3 and A5: the note's own sine no further below
#             their strongest of the first twelve than 10 dB more than ARCAVE's is below its own (the note's pitch, not
#             a harmonic's: 2026-12-13, HARMONIC had been playing its eighth)
import sys, wave, struct, math, re, statistics

WNAME = {0: "SINE", 1: "TRI", 2: "SQUARE", 3: "SAW", 6: "FM", 7: "PD", 8: "SYNC", 9: "RING", 10: "FOLD", 11: "SUB",
         15: "STRING", 16: "PIPE", 17: "VOICE", 18: "SWARM"}


def samples(base):
    w = wave.open(base + ".wav", "rb")
    d = w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    return w.getframerate(), a


def notes(base):
    log = open(base + ".out").read()
    eng = re.search(r"mvwaves: engine (\w+), voice ([A-Z][A-Z ]*)$", log, re.M)   # (a voice's name may be two words: ANALOG VCF)
    return (eng.group(1) + " " + eng.group(2) if eng else "?"), \
        [(int(t), int(w), int(n)) for t, w, n in re.findall(r"^ *(\d+) ms  mvwaves: wave (\d+) note (\d+)$", log, re.M)]


def levels(quiet, base):
    rate, q = samples(quiet)
    _, a = samples(base)
    name, ns = notes(base)
    out = {}
    for t, w, n in ns:
        i0, i1 = int((t / 1000.0 + 0.1) * rate) * 2, int((t / 1000.0 + 0.9) * rate) * 2
        d = [(a[i] - q[i]) for i in range(i0, min(i1, len(a), len(q)))]
        out[(w, n)] = math.sqrt(sum(v * v for v in d) / max(1, len(d)))
    return name, out


def db(x):
    return 20 * math.log10(max(x, 1e-3))


def under(quiet, base):
    # each A3 and A5 note: how far its own sine is below the strongest of its first twelve sines, dB (Goertzel over
    # 0.3-0.5 s, the left channel, the game's own sound taken away)
    rate, q = samples(quiet)
    _, a = samples(base)
    _, ns = notes(base)
    out = {}
    for t, w, n in ns:
        if n not in (57, 81):
            continue
        i0 = int((t / 1000.0 + 0.3) * rate) * 2
        x = [a[i] - q[i] for i in range(i0, min(i0 + int(0.2 * rate) * 2, len(a), len(q)), 2)]
        f0 = 440.0 * 2 ** ((n - 69) / 12.0)
        mags = []
        for k in range(1, 13):
            if f0 * k >= rate / 2:
                break
            c = 2 * math.cos(2 * math.pi * f0 * k / rate); s1 = s2 = 0.0
            for v in x:
                s1, s2 = v + c * s1 - s2, s1
            mags.append(math.sqrt(max(s1 * s1 + s2 * s2 - c * s1 * s2, 0.0)))
        out[(w, n)] = db(max(mags)) - db(mags[0])
    return out


args = [a for a in sys.argv[1:] if not a.startswith("--")]
SUF = " timed" if "--timed" in sys.argv else ""   # (--timed: the runs are of notes not held: MV_LEVEL_T, MV_TILT_T)
tol = 3.0
if "--tol" in sys.argv:
    tol = float(sys.argv[sys.argv.index("--tol") + 1]); args.remove(sys.argv[sys.argv.index("--tol") + 1])
quiet, arc, runs = args[0], args[1], args[2:]
_, A = levels(quiet, arc)
fail = []
for r in runs:
    name, M = levels(quiet, r)
    diffs = []
    if "--table" in sys.argv:
        print("== " + name)
    for key in sorted(A):
        w, n = key
        if A[key] < 20 or key not in M:
            continue
        d = db(M[key]) - db(A[key])
        diffs.append(d)
        if "--table" in sys.argv:
            print("   %-7s note %2d  ARCAVE %5.1f dB  %+6.1f" % (WNAME.get(w, w), n, db(A[key]), d))
        if M[key] < 3:
            fail.append("%s: %s note %d silent" % (name, WNAME.get(w, w), n))
        elif abs(d) > 4 * tol:
            fail.append("%s: %s note %d %+.1f dB" % (name, WNAME.get(w, w), n, d))
    med = statistics.median(diffs)
    print("%-22s %2d notes, middle %+5.1f dB (from %+.1f to %+.1f)" % (name, len(diffs), med, min(diffs), max(diffs)))
    if abs(med) > tol:
        fail.append("%s: middle %+.1f dB" % (name, med))
    if name.split(" ", 1)[1] in ("HARMONIC", "ANALOG", "FM") and "--write" not in sys.argv and "--write-tilt" not in sys.argv:
        UA = UA if "UA" in dir() else under(quiet, arc)
        UM = under(quiet, r)
        for key in sorted(UM):
            if key in UA and UM[key] > UA[key] + 10.0:
                fail.append("%s: %s note %d its own sine %.0f dB under its strongest (ARCAVE's %.0f): not the note's pitch"
                            % (name, WNAME.get(key[0], key[0]), key[1], UM[key], UA[key]))
    if "--write" in sys.argv and name.startswith("MUTABLE ") and name.split(" ", 1)[1] != "AUTO":
        LV = "firmware/mutable/mv_level.h"
        rows = open(LV).read().split("\n")
        model = name.split(" ", 1)[1]
        for i, l in enumerate(rows):
            m = re.match(r"^    \{([-0-9, ]+)\},   /\* (.+) \*/$", l)
            if m and m.group(2) == model + SUF and m.group(1).count(",") == 18:   # (a row of the levels, not of MV_TILT)
                q = [int(v) for v in m.group(1).split(",")]
                for w in WNAME:
                    ds = [db(A[(w, n)]) - db(M[(w, n)]) for (ww, n) in A if ww == w and A[(ww, n)] >= 20 and M.get((ww, n), 0) > 0]
                    if ds:
                        q[w] = max(-127, min(127, q[w] + int(round(4 * statistics.median(ds)))))
                rows[i] = "    {" + ", ".join(str(v) for v in q) + "},   /* %s */" % (model + SUF)
        open(LV, "w").write("\n".join(rows))
        print("      %s's row written" % model)
if "--write-tilt" in sys.argv:
    # each engine's lean: the middle over the waves (not STRING or VOICE, which lean by themselves) of its difference at
    # A1 and at A5 from its difference at A3, made an octave's; then each wave's: the middle over the engines that do not
    # ring by themselves. Added to what the table holds (quarters of a dB an octave)
    LV = "firmware/mutable/mv_level.h"
    rows = open(LV).read().split("\n")
    per = {}
    for r in runs:
        name, M = levels(quiet, r)
        if not name.startswith("MUTABLE ") or name.split(" ", 1)[1] == "AUTO":
            continue
        per[name.split(" ", 1)[1]] = {k: db(A[k]) - db(M[k]) for k in A if A[k] >= 20 and M.get(k, 0) > 0}
    def lean(d, w):
        if (w, 57) not in d: return None
        lo = (d[(w, 33)] - d[(w, 57)]) / -2.0 if (w, 33) in d else None
        hi = (d[(w, 81)] - d[(w, 57)]) / 2.0 if (w, 81) in d else None
        return lo, hi
    new = {}
    for model, d in per.items():
        ls = [lean(d, w) for w in WNAME if w not in (15, 17)]
        ls = [x for x in ls if x]
        new[model] = (statistics.median([x[0] for x in ls]), statistics.median([x[1] for x in ls]))
    for w in WNAME:
        ls = [lean(per[m], w) for m in ("HARMONIC", "ANALOG", "FM", "FORMANT", "SWARM") if m in per]
        ls = [x for x in ls if x]
        if ls: new["wave " + {0: "SINE", 1: "TRI", 2: "SQUARE", 3: "SAW", 6: "FMW", 7: "PD", 8: "SYNC", 9: "RING", 10: "FOLD", 11: "SUB", 15: "STRING", 16: "PIPE", 17: "VOICE", 18: "SWARMW"}[w]] = \
            (statistics.median([x[0] for x in ls]), statistics.median([x[1] for x in ls]))
    for i, l in enumerate(rows):
        m = re.match(r"^    \{(-?\d+), (-?\d+)\},   /\* (.+) \*/$", l)
        if m and m.group(3).endswith(SUF) and m.group(3)[:len(m.group(3)) - len(SUF)] in new and (SUF or not m.group(3).endswith(" timed")):
            lo, hi = new[m.group(3)[:len(m.group(3)) - len(SUF)]]
            q0 = max(-60, min(60, int(m.group(1)) + int(round(4 * lo))))
            q1 = max(-60, min(60, int(m.group(2)) + int(round(4 * hi))))
            rows[i] = "    {%d, %d},   /* %s */" % (q0, q1, m.group(3))
    open(LV, "w").write("\n".join(rows))
    print("      the tilts written")
for f in fail:
    print("FAIL  mutable waves: " + f)
sys.exit(1 if fail and "--write" not in sys.argv and "--write-tilt" not in sys.argv else 0)
