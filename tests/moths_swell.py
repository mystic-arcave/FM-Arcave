# SPDX-License-Identifier: GPL-3.0-only
"""MOTH LANTERN's slow swell heard in step with its light (tests/scripts/mothswell.txt; INS=2 INSID=25).
   python3 tests/moths_swell.py build/host/mothswell     (reads .log and .wav) -> PASS / FAIL; exits 1 if anything failed
The light is drawn from mh_turn: the lantern's swell counted from its first singer at its kind's pace, darkest at a
quarter of each turn. Every held note there asks the synth (a->move with a wait below 0, MI_API 4) to start its sway at
that point, and the sway lowers the level most at a quarter of its turn too. So the sound's level, fitted with a sine
at the kind's pace while the same moths sing, must be lowest within 20 degrees of where the light is darkest. Without
the firmware's start point each voice sways from where its synth voice's place puts it, out of step with the light."""
import sys, re, wave, math, array

base = sys.argv[1] if len(sys.argv) > 1 else "build/host/mothswell"
RATE = {"FIREFLY JAR": 4}
ev = [(int(m.group(1)), m.group(2)) for m in (re.match(r"RH MOTH\s+(\d+) (.*)", l) for l in open(base + ".log", errors="replace")) if m]
w = wave.open(base + ".wav"); fs, ch = w.getframerate(), w.getnchannels()
a = array.array("h"); a.frombytes(w.readframes(w.getnframes()))
mono = [(a[i] + a[i + 1]) / 2 if ch == 2 else a[i] for i in range(0, len(a), ch)]
ok_all = True
# stretches where the same moths sing: from 2.6 s after the last of them began (attacks over) and 5 s after the last
# let go (its fade over), to the next change; at least 4 s long
REL = 5000
sing, t0, spans, kind, since = {}, None, [], None, 0
for t, e in ev:
    m = re.match(r"on\s+moth\s+(\d+).*lamp\s+7\s+(.{11})", e)
    g = re.match(r"(?:off|way)\s+moth\s+(\d+)", e)
    if not m and not (g and g.group(1) in sing): continue
    if sing and t - since >= 4000: spans.append((since, t, t0, kind))
    if m:
        if not sing: t0 = t; kind = m.group(2).strip()
        sing[m.group(1)] = t; since = max(since, t + 2600)
    else:
        del sing[g.group(1)]; since = max(since, t + REL)
print("stretches: %s" % [(s, e, z) for s, e, z, k in spans])
if not spans: print("FAIL  no stretch of steady singing found"); sys.exit(1)
for s, e, z, kind in spans:
    f = RATE[kind] / 10.0
    hop = fs // 50; env = []
    for i in range(int(s * fs / 1000), int(e * fs / 1000) - hop, hop):
        seg = mono[i:i + hop]; env.append((i / fs * 1000, math.sqrt(sum(x * x for x in seg) / len(seg))))
    n = len(env); mean = sum(v for _, v in env) / n
    c = sum((v - mean) * math.cos(2 * math.pi * f * (t - z) / 1000) for t, v in env) * 2 / n
    sn = sum((v - mean) * math.sin(2 * math.pi * f * (t - z) / 1000) for t, v in env) * 2 / n
    low = math.degrees(math.atan2(-sn, -c)) % 360     # where the fitted level is lowest, degrees of the turn from z
    err = (low - 90 + 180) % 360 - 180               # the light is darkest at 90 degrees (a quarter turn)
    depth = 20 * math.log10((mean + math.hypot(c, sn)) / max(1e-9, mean - math.hypot(c, sn)))
    ok = abs(err) <= 20 and depth > 2
    ok_all &= ok
    print("%s  %.1f-%.1f s, %s at %.1f Hz, counted from %.2f s: the level swells %.1f dB and is lowest at %.0f degrees of the turn, the light darkest at 90 (%+.0f)"
          % ("PASS" if ok else "FAIL", s / 1000, e / 1000, kind, f, z / 1000, depth, low, err))
sys.exit(0 if ok_all else 1)
