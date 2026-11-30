# SPDX-License-Identifier: GPL-3.0-only
# Held notes in the music room (MI_API 3), heard: tests/scripts/springheld.txt played twice with THE SPRING's test pad
# on every key the player presses, once held (HELD=3: a->hold, let go with the key) and once hit (HELD=2). The runs
# differ only by the pad. Held, it stays on while the key is down and is gone soon after the key is let go; the one held
# with REC on goes onto the loop with its length (the log: "onto the loop: a held sound, N sixteenths"), and the loop
# plays it back held as long ("the loop holds a sound for N ticks"), then lets it go.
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


m = re.search(r"(\d+) ms  onto the loop: a held sound, (\d+) sixteenths, THE SPRING", log)   # (O28: not the rack's STICKY cap, held too)
k = re.search(r"(\d+) ms  the loop holds a sound for (\d+) ticks, THE SPRING", log)
if not m or not k:
    print("FAIL  held notes: the log has no held sound onto the loop (%s) or from it (%s)" % (bool(m), bool(k)))
    sys.exit(1)
T, ticks = int(k.group(1)) / 1000.0, int(k.group(2))
L = ticks * 60.0 / (110 * 96)                    # (the room at 110 BPM)
live, after = diff(53.0, 53.9), diff(54.5, 55.4)    # the key held 52.0-54.0 s (after: the echo's tail, up and down)
loop, gone = diff(T + 0.45, T + L - 0.1), diff(T + L + 0.4, T + L + 1.6)
ok = (live > 300 and after < live * 0.3 and m.group(2) == "8" and ticks == 192
      and loop > 300 and gone < loop * 0.3)
print(("ok    " if ok else "FAIL  ") + "held notes: the pad adds %d held, %d after its key; onto the loop %s sixteenths, "
      "from it at %.2f s for %d ticks: %d held, %d after" % (live, after, m.group(2), T, ticks, loop, gone))
sys.exit(0 if ok else 1)
