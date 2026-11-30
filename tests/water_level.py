# SPDX-License-Identifier: GPL-3.0-only
# THE WATER, measured (tests/water_test.sh): PREFIX-W-P.wav for each water W 0..13 and pass P (wet: the rack, under it;
# dry: the geode, out of it; 0: the geode without echo or reverb sends).
#   the dry one without sends     byte for byte as under STILL, in every water; in DRIPS, SPRAY and WHIRLPOOL, which read
#                                 the room's echo line, within 16 of it (the line's last few counts of rounding left from
#                                 the room's sounds before, which never quite die: -66 dB under the room's own)
#   the dry one with its sends    the same, but in DRIPS, DEEP, MIST, SPRAY and WHIRLPOOL: they are the room's own echo and reverb
#                                 (side to side; ringing long; grains taken out of the echo; the echo kept short), which every instrument sends to
#   the wet one                   not as under STILL; within 6 dB of it from 8 s to the end (the room's level kept)
import sys, wave, struct, math

NAME = ["STILL", "EDDY", "RIPPLES", "CURRENT", "DRIPS", "SILT", "GRAVEL", "TIDE", "SWELL", "DEEP", "GLASS", "MIST", "SPRAY", "WHIRLPOOL"]
SHARED = {4, 9, 11, 12, 13}
ECHOLINE = {4, 12, 13}
P = sys.argv[1]


def raw(w, p):
    return open("%s-%d-%s.wav" % (P, w, p), "rb").read()


def near(w, p):
    a, b = raw(w, p)[44:], raw(0, p)[44:]
    if a == b:
        return True
    if w not in ECHOLINE or len(a) != len(b):
        return False
    x = struct.unpack("<%dh" % (len(a) // 2), a)
    y = struct.unpack("<%dh" % (len(b) // 2), b)
    return max(abs(i - j) for i, j in zip(x, y)) <= 16


def rms(w, p):
    f = wave.open("%s-%d-%s.wav" % (P, w, p), "rb")
    r = f.getframerate()
    f.readframes(8 * r)
    d = f.readframes(f.getnframes() - 8 * r)
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    return math.sqrt(sum(v * v for v in a) / max(1, len(a)))


bad = 0
r0 = rms(0, "wet")
for w in range(1, 14):
    d0 = near(w, "0")
    ds = raw(w, "dry") == raw(0, "dry")
    wd = raw(w, "wet") != raw(0, "wet")
    r = rms(w, "wet")
    db = 20 * math.log10(max(r, 1e-9) / max(r0, 1e-9))
    ok = d0 and (ds or w in SHARED) and (not ds or w not in SHARED) and wd and abs(db) <= 6
    print("water %-9s dry, no sends: %s; dry with sends: %s; wet: %s, %+.1f dB  %s" % (NAME[w], "as STILL" if d0 else "CHANGED", "as STILL" if ds else "changed (the room's echo/reverb)" if w in SHARED else "CHANGED",
          "changed" if wd else "AS STILL", db, "ok" if ok else "FAIL"))
    bad += not ok
print("water: %d of 13 waters wrong" % bad)
sys.exit(1 if bad else 0)
