# SPDX-License-Identifier: GPL-3.0-only
# TEMP_JUMPVOL: the jump notes really are louder at KNOB 2's 200% than at 50%. Each level is rendered twice from the
# same script, once with the key that makes Rock jump at 9 s and once without (tests/scripts/jumpnotesN.txt and
# jumpnotesNq.txt): the game is the same to the sample until the key, so the difference of the two sounds in the half
# second after it is the jump's own notes alone (the key's voice, the bell, the run, the landing), whatever the roll's
# music does. Its level at 200% must be near four times its level at 50%, and the 200% render must not clip.
#   python3 tests/jumpnotes_level.py build/host/jumpnotes50 build/host/jumpnotes200   (each: NAME.wav and NAMEq.wav)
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


lo, hi = jump(sys.argv[1]), jump(sys.argv[2])
r = hi[0] / lo[0] if lo[0] else float("inf")
print("50%%: the jump's notes %.0f rms (the two renders before it differ by %d at most), peak of the mix %d" % lo)
print("200%%: the jump's notes %.0f rms (before it: %d at most), peak of the mix %d" % hi)
print("200%% against 50%%: %.2f times as loud (4 asked)" % r)
sys.exit(0 if lo[1] == 0 and hi[1] == 0 and 3.0 <= r <= 4.6 and hi[2] < 32000 else 1)
