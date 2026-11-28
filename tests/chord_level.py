# SPDX-License-Identifier: GPL-3.0-only
# A seven-key chord held at the jukebox (tests/scripts/dishchord.txt), recorded twice and played back. The triangle the
# jukebox plays sat 14336 off zero, so held notes piled up on one side and went into the clip (a mean of 10000-12000 and
# hundreds of samples past 20000 a second). Now: every second from 20 s to 40 s averages within 300 of zero and no
# sample goes past 20000 (the soft knee's start).
#   python3 tests/chord_level.py build/host/dishchord
import sys, wave, struct

w = wave.open(sys.argv[1] + ".wav", "rb")
r, ch = w.getframerate(), w.getnchannels()
d = w.readframes(w.getnframes())
x = struct.unpack("<%dh" % (len(d) // 2), d)[0::ch]
bad = 0
for t in range(20, 40):
    s = x[t * r:(t + 1) * r]
    m, pk = sum(s) / len(s), max(abs(v) for v in s)
    if abs(m) > 300 or pk > 20000:
        print("chord: %d s mean %d peak %d" % (t, m, pk))
        bad = 1
print("chord: %s" % ("BAD" if bad else "centred and under the knee"))
sys.exit(bad)
