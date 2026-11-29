# SPDX-License-Identifier: GPL-3.0-only
# MI_API 2 (mi.h: a->tone, a->move, the MIW_ waves), heard: THE SPRING loaded into a place of the room with an FM bell on
# every voice (AC_TEST_API2), once with its header saying MI_API 2 and once saying 1. The two runs sound the same until
# the first voice, then apart: built for 2, the bell is an FM one swaying 25 cents (strong over 4 kHz where a sine has
# nothing); built for 1, the firmware gives it a sine, as an instrument from before MI_API 2 always heard.
#   python3 tests/api2_level.py build/host/api2 build/host/api1
import sys, wave, struct, math


def rd(p):
    w = wave.open(p + ".wav", "rb")
    d = w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    return w.getframerate(), a[0::2]


r, A = rd(sys.argv[1])
_, B = rd(sys.argv[2])
n = min(len(A), len(B))
d = [a - b for a, b in zip(A[:n], B[:n])]
first = next((i for i, v in enumerate(d) if v), n)


def rms(s):
    return math.sqrt(sum(v * v for v in s) / max(1, len(s)))


def hi(s):                                       # what is left over about 4 kHz (a two-pole high-pass, roughly)
    out, x1, y1 = [], 0, 0
    k = math.exp(-2 * math.pi * 4000 / r)
    for v in s:
        y = k * (y1 + v - x1)
        x1, y1 = v, y
        out.append(y)
    return out


seg = slice(first, min(n, first + 10 * r))
da, db = rms(hi(hi(A[seg]))), rms(hi(hi(B[seg])))
ok = first < n and rms(d[seg]) > 100 and da > 1.5 * db
print(("ok    " if ok else "FAIL  ") + "MI_API 2: apart from %.2f s, by %d; over 4 kHz %d built for 2, %d built for 1"
      % (first / r, rms(d[seg]), da, db))
sys.exit(0 if ok else 1)
