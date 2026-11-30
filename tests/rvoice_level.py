# SPDX-License-Identifier: GPL-3.0-only
# The music room's own voices, measured (tests/rvoice_test.sh, O28). tests/scripts/rvoices.txt with RVOICE=1 plays every
# voice of the four instruments and the room alone, one every 2.5 s, at velocities 90 and 200 (ac_hall.h rv_test); the
# log says when each began and what the synth was asked for it, as one number.
#
# tests/rvoice_ref.txt holds each voice as 0.29 had it (O28 stage 0: the same voices): that number and its level.
#   a voice in NEW     its level within 2 dB of the voice it replaces (NEW names which, at the same velocity), centred
#                      (no offset from zero), and the synth asked something else than before
#   every other voice  the synth asked exactly what it asked before (the same notes, waves, envelopes, filters: the
#                      same sound)
# Then the room's held-oscillator cap (8) and, once the roots ring, the strings' share.
#   python3 tests/rvoice_level.py build/host/rvoice [--write-ref]
import sys, wave, struct, math, re

# the voices remade by O28 stage 1, each with the voice it is measured against (its name as the reference has it)
NEW = {
    "ROOTS POD": "ROOTS POD", "ROOTS NUT": "ROOTS NUT", "ROOTS BELL": "ROOTS BELL", "ROOTS GOURD": "ROOTS GOURD", "ROOTS HUSK": "ROOTS HUSK",
    "GEODE CRYSTAL": "GEODE CRYSTAL", "GEODE LAST": "GEODE CRYSTAL",
    "RACK FLAT": "RACK ROUND", "RACK SPRING": "RACK ROUND", "RACK TWIN": "RACK ROUND",
    "SEAM QUARTZ": "SEAM QUARTZ", "SEAM AMETHYST": "SEAM AMETHYST", "SEAM SALT": "SEAM SALT", "SEAM OPAL": "SEAM OPAL", "SEAM BREAK": "SEAM BREAK",
    "ROOM CHIME": "ROOM CHIME", "ROOM TILE": "ROOM TILE",
}
# a voice that adds a sound where there was none: measured beside another (velocity 200: a pod knocked hard rings its
# root's string, a pitched note where the pod was only noise, so it stands beside the roots' BELL)
BESIDE = {("ROOTS POD", 200): "ROOTS BELL"}
# a layer under another sound, not in its place: between LO and HI dB beside that sound (the breath under a crystal
# of CRYSTAL SEAM breaking, a hit of its own: its voice is what a QUARTZ's break has under it)
LAYER = {"SEAM CRACKLE": ("SEAM BREAK", -24.0, -14.0),   # (2026-11-30, docs/seam-softer: now a soft breath, well under the break)
         # (O28 stage 3) held sounds that are a warning or a murmur, not a note in their own right: quiet beside a voice
         "SEAM SING": ("SEAM QUARTZ", -16.0, -4.0), "ROOTS HUM": ("ROOTS BELL", -16.0, -4.0)}
# (O28 stage 3) held sounds that hold what was a hit: within 2 dB of the hit they hold, held 1.2 s; the kin's string in
# place of the shard's tick it answered with before
NEW.update({"RACK STICKY HELD": "RACK STICKY", "GEODE OOZE HELD": "GEODE OOZE", "SEAM KIN": "SEAM SHARD"})

base = sys.argv[1]
w = wave.open(base + ".wav", "rb")
rate, ch = w.getframerate(), w.getnchannels()
d = w.readframes(w.getnframes())
a = struct.unpack("<%dh" % (len(d) // 2), d)
L, R = a[0::ch], a[1::ch]
log = open(base + ".log").read()
rows = re.findall(r"^ *(\d+) ms  rvoice (\d+): (.+?), vel (\d+): asked ([0-9a-f]{8})$", log, re.M)
if len(rows) < 54:
    print("FAIL  rvoice: the log has %d voices, not 54" % len(rows))
    sys.exit(1)


def measure(t, span=2.0):
    i0, i1 = int(t * rate), int((t + span) * rate)
    s = [(L[i] + R[i]) / 2.0 for i in range(i0, min(i1, len(L)))]
    m = sum(s) / len(s)
    return math.sqrt(sum(v * v for v in s) / len(s)), m


got, start = {}, {}
for ms, k, name, vel, dig in rows:
    r, m = measure(int(ms) / 1000.0)
    got[(name, int(vel))] = (int(k), dig, r, m)
    start[(name, int(vel))] = int(ms) / 1000.0
# (O28 stage 3) a held sound against the hit it holds: their first 300 ms, both from this run (over 2 s a held one is
# always louder than a hit that dies away)
HELD = {"RACK STICKY HELD": "RACK STICKY", "GEODE OOZE HELD": "GEODE OOZE"}

if "--write-ref" in sys.argv:
    with open("tests/rvoice_ref.txt", "w") as f:
        f.write("# the music room's voices before O28 stage 1 (tests/rvoice_level.py): name, velocity, what the synth was asked, level\n")
        for (name, vel), (k, dig, r, m) in sorted(got.items(), key=lambda x: x[1][0]):
            f.write("%s\t%d\t%s\t%.1f\n" % (name, vel, dig, r))
    print("written tests/rvoice_ref.txt (%d voices)" % len(got))
    sys.exit(0)

ref = {}
for line in open("tests/rvoice_ref.txt"):
    if line.startswith("#") or not line.strip():
        continue
    name, vel, dig, r = line.rstrip("\n").split("\t")
    ref[(name, int(vel))] = (dig, float(r))

bad = 0


def check(ok, msg):
    global bad
    print(("ok    " if ok else "FAIL  ") + msg)
    bad |= not ok


for name in list(NEW) + list(LAYER):
    if not any(n == name for n, v in got):
        check(False, "%s: not in the log" % name)
for (name, vel), (k, dig, r, m) in sorted(got.items(), key=lambda x: x[1][0]):
    if (name, vel) not in ref:
        check(False, "%s vel %d: not in the reference" % (name, vel))
        continue
    rdig, rr = ref[(name, vel)]
    if name in LAYER:
        was, lo, hi = LAYER[name]
        wr = ref[(was, vel)][1]
        db = 20 * math.log10(max(r, 1) / max(wr, 1))
        check(dig != rdig and lo <= db <= hi and abs(m) < max(r * 0.05, 8),
              "%-14s vel %3d  a layer: %+.1f dB beside %s (%.0f to %.0f), mean %d" % (name, vel, db, was, lo, hi, m))
    elif name in HELD:
        hr, hm = measure(start[(name, vel)], 0.3)
        wr = measure(start[(HELD[name], vel)], 0.3)[0]
        db = 20 * math.log10(max(hr, 1) / max(wr, 1))
        check(dig != rdig and abs(db) <= 2.0 and abs(m) < max(r * 0.05, 8),
              "%-14s vel %3d  held: %+.1f dB beside %s's first 300 ms (level %d, was %d), mean %d" % (name, vel, db, HELD[name], hr, wr, m))
    elif name in NEW:
        was = BESIDE.get((name, vel), NEW[name])
        wr = ref[(was, vel)][1]
        db = 20 * math.log10(max(r, 1) / max(wr, 1))
        check(dig != rdig and abs(db) <= 2.0 and abs(m) < max(r * 0.05, 8),
              "%-14s vel %3d  new: %+.1f dB beside %s (level %d, was %d), mean %d" % (name, vel, db, was, r, wr, m))
    else:
        check(dig == rdig, "%-14s vel %3d  the same as before (%s)%s" % (name, vel, rdig, "" if dig == rdig else ", now " + dig))

m = re.search(r"rvoice: three oozes held, (\d+) oscillators held \(the room's most: (\d+)\)", log)
check(bool(m) and m.group(1) == m.group(2) == "8" and "rvoice: let go, 0 held" in log,
      "the held-oscillator cap: three oozes of four held, %s held" % (m.group(1) if m else "?"))
t4 = re.search(r"^ *(\d+) ms  rvoice: four pods knocked hard at once$", log, re.M)
sh = re.findall(r"^ *(\d+) ms  strings: (\d+) of (\d+) sounding, its share", log, re.M)
check(bool(t4) and [(a, b, c) for a, b, c in sh if a == t4.group(1)] == [(t4.group(1), "3", "3")] and len(sh) == 1,
      "the roots' strings: four pods knocked hard at once, three ring, the fourth over ROOTS' share of 3 (%s)" % sh)
sys.exit(1 if bad else 0)
