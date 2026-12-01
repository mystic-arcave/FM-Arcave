#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The SOUND MIXER heard (2026-12-01, Ben; tests/scripts/mixer.txt): in the cave with the jukebox playing, JUKEBOX all
# the way down takes the music away (20 dB and more under the jukebox at full), MASTER LEVEL all the way down is
# silence, sample for sample; CHILD EAR PROTECTION (REC held two seconds) is 8 dB and more under full; each turn
# logged, and the save written. Usage: mixer_check.py LOG WAV
import array, math, re, sys, wave
log, wav = sys.argv[1], sys.argv[2]
t = open(log).read()
w = wave.open(wav); r = w.getframerate(); a = array.array('h', w.readframes(w.getnframes()))
seg = lambda t0, t1: a[t0 * r // 1000 * 2:t1 * r // 1000 * 2]
def db(t0, t1):
    s = seg(t0, t1)[::3]
    return 20 * math.log10(max(1e-9, math.sqrt(sum(x * x for x in s) / max(1, len(s)))) / 32768)
full, juke0, master0, ear = db(5500, 8900), db(9500, 12900), seg(17500, 20900), db(25600, 28900)
print(f"mixer: full {full:.1f} dB, JUKEBOX 0 {juke0:.1f} dB, MASTER LEVEL 0 peak {max(abs(x) for x in master0)}, ear protection {ear:.1f} dB")
bad = 0
def fail(m):
    global bad
    print("FAIL mixer: " + m); bad = 1
if juke0 > full - 20: fail("JUKEBOX all the way down did not take the music away")
if any(master0): fail("MASTER LEVEL all the way down is not silence")
if ear > full - 8: fail("CHILD EAR PROTECTION is not quieter")
for line in ("sound mixer: KNOB 1, level 0", "sound mixer: KNOB 4, level 0", "sound mixer: KNOB 2, level 7", "sound mixer: KNOB 3, level 7", "sound mixer: CHILD EAR PROTECTION ON"):
    if line not in t: fail("not in the log: " + line)
if not re.search(r'2[6-9]\d{3} ms  settings 0 saved', t): fail("not saved after the settings closed")
sys.exit(bad)
