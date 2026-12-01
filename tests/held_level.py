# SPDX-License-Identifier: GPL-3.0-only
# Held notes in the music room (MI_API 3), heard: tests/scripts/springheld.txt played twice with THE SPRING's test pad
# on every key the player presses, once held (HELD=3: a->hold, let go with the key) and once hit (HELD=2). The runs
# differ only by the pad. Held, it stays on while the key is down and is gone soon after the key is let go; the one held
# 1.2 s is kept in a slab with its length (THE LAUNCHER, 2026-12-01: "LP slab 1 1: ... len N", N ticks; 1.2 s at 110 BPM
# is 211, kept to 12 ticks and to the host's 40-60 ms frames), and the slab, launched, plays it back held as long ("the
# loop holds a sound for N ticks", the same N), then lets it go.
#   python3 tests/held_level.py build/host/held3 build/host/held2
import sys, wave, struct, math, re


def rd(p):
    w = wave.open(p + ".wav", "rb")
    d = w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    return w.getframerate(), a[0::2]


r, A = rd(sys.argv[1])
_, B = rd(sys.argv[2])
log = open(sys.argv[1] + ".log").read()
n = min(len(A), len(B))


def diff(t0, t1):                                # what the pad adds, t0..t1 seconds: the held run's power over the other's
    a, b = int(t0 * r), min(n, int(t1 * r))      # (not their difference: the echo's tail of a held pad stays out of step)
    pa = sum(A[i] * A[i] for i in range(a, b)) / max(1, b - a)
    pb = sum(B[i] * B[i] for i in range(a, b)) / max(1, b - a)
    return math.sqrt(max(0.0, pa - pb))


hs = [x for x in re.finditer(r"(\d+) ms  LP slab 1 1: off \d+ kind \d+ deg \d+ vel \d+ size \d+ qual \d+ len (\d+)", log) if int(x.group(2))]
m = hs[0] if len(hs) == 1 else None             # (THE SPRING in THE GEODE's place: instrument 1, its slot 1)
k = re.search(r"(\d+) ms  the loop holds a sound for (\d+) ticks, THE SPRING", log)
if not m or not k or "LP state: THE SPRING plays slab" not in log:
    print("FAIL  held notes: the log has not one held sound kept in THE SPRING's slab (%d) or none played from it (%s)" % (len(hs), bool(k)))
    sys.exit(1)
T, ticks = int(k.group(1)) / 1000.0, int(k.group(2))
L = ticks * 60.0 / (110 * 96)                    # (the room at 110 BPM)
live, after = diff(53.0, 53.9), diff(54.5, 55.4)    # the key held 52.0-54.0 s (after: the echo's tail, up and down)
loop, gone = diff(T + 0.45, T + L - 0.1), diff(T + L + 0.4, T + L + 1.6)
ok = (live > 300 and after < live * 0.3 and abs(int(m.group(2)) - 211) <= 24 and ticks == int(m.group(2))
      and loop > 300 and gone < loop * 0.3)
print(("ok    " if ok else "FAIL  ") + "held notes: the pad adds %d held, %d after its key; kept in the slab for %s ticks, "
      "from it at %.2f s for %d ticks: %d held, %d after" % (live, after, m.group(2), T, ticks, loop, gone))
sys.exit(0 if ok else 1)
