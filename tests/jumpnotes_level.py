# SPDX-License-Identifier: GPL-3.0-only
# The jump notes at their level: the game's (AC_JUMP_VOL, 75 %) against 0.29's (JNV=100). Each level is rendered twice
# from the same script, once with the key that makes Rock jump at 9 s and once without (tests/scripts/jumpnotes.txt and
# jumpnotesq.txt): the game is the same to the sample until the key, so the difference of the two sounds in the half
# second after it is the jump's own notes alone (the key's voice, the bell, the run, the landing), whatever the roll's
# music does. The game's must be near three quarters of 0.29's.
#   python3 tests/jumpnotes_level.py build/host/jumpnotes build/host/jumpnotes100   (each: NAME.wav and NAMEq.wav)
import sys, wave, struct, math


def samples(path):
    w = wave.open(path, "rb")
    rate, ch = w.getframerate(), w.getnchannels()
    d = w.readframes(w.getnframes())
    return rate, ch, struct.unpack("<%dh" % (len(d) // 2), d)


def jump(base, at_ms=9000, win_ms=500):
    rate, ch, a = samples(base + ".wav")
    _, _, b = samples(base + "q.wav")
    i0, i1 = int((at_ms - 40) * rate / 1000) * ch, int((at_ms + win_ms) * rate / 1000) * ch
    same = max(abs(a[k] - b[k]) for k in range(int((at_ms - 1000) * rate / 1000) * ch, int((at_ms - 50) * rate / 1000) * ch))   # (the frame with the key starts a moment before it)
    d = [a[k] - b[k] for k in range(i0, i1)]
    return math.sqrt(sum(v * v for v in d) / len(d)), same, max(abs(v) for v in a[i0:i1])


game, old = jump(sys.argv[1]), jump(sys.argv[2])
r = game[0] / old[0] if old[0] else float("inf")
print("the game: the jump's notes %.0f rms (the two renders before it differ by %d at most), peak of the mix %d" % game)
print("0.29's level: the jump's notes %.0f rms (before it: %d at most), peak of the mix %d" % old)
print("the game against 0.29: %.2f as loud (0.75 asked)" % r)
sys.exit(0 if game[1] == 0 and old[1] == 0 and 0.68 <= r <= 0.82 else 1)
