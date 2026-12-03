# SPDX-License-Identifier: GPL-3.0-only
"""MOTH LANTERN's six kinds as loud as each other (tests/scripts/mothlevel.txt; INS=2 INSID=25).
   python3 tests/moths_level.py build/host/mothlevel     (reads .log and .wav) -> PASS / FAIL; exits 1 if anything failed
One held note at a time, big (midi 48) then small (midi 72), each kind on lantern 7, PULSE 0: its level from 2.6 s after
it began (the attack over) to its let-go. CANDLE (a reed pipe, MIW_PIPE) is only breath in a loop, so its breath is its
loudness: the preview's left it 2.5 to 3.5 dB under the others whatever its a->vo level (held to 8000). It must now be
within 1.5 dB of the middle of the other five, big and small; and no kind more than 6 dB from that middle."""
import sys, re, wave, math, array, statistics

base = sys.argv[1] if len(sys.argv) > 1 else "build/host/mothlevel"
w = wave.open(base + ".wav"); fs, ch = w.getframerate(), w.getnchannels()
a = array.array("h"); a.frombytes(w.readframes(w.getnframes()))
ON = re.compile(r"RH MOTH\s+(\d+) on\s+moth\s+(\d+) (BIG|SMALL)\s+lamp\s+\d+\s+(.{11})")
OFF = re.compile(r"RH MOTH\s+(\d+) off\s+moth\s+(\d+)")
ons, lv = {}, {}
for l in open(base + ".log", errors="replace"):
    m = ON.match(l)
    if m: ons[m.group(2)] = (int(m.group(1)), m.group(3), m.group(4).strip()); continue
    m = OFF.match(l)
    if m and m.group(2) in ons:
        t0, size, kind = ons.pop(m.group(2))
        i0, i1 = int((t0 + 2600) * fs / 1000) * ch, int(int(m.group(1)) * fs / 1000) * ch
        seg = a[i0:i1]
        lv[(size, kind)] = 10 * math.log10(sum(x * x for x in seg) / max(1, len(seg)) / 32768.0 ** 2 + 1e-20)
ok_all = len(lv) == 12
print(("PASS" if ok_all else "FAIL") + "  %d of 12 notes measured" % len(lv))
for size in ("BIG", "SMALL"):
    others = [v for (s, k), v in lv.items() if s == size and k != "CANDLE"]
    if len(others) < 5 or (size, "CANDLE") not in lv: continue
    mid = statistics.median(others)
    print("      %s: %s" % (size, "  ".join("%s %.1f" % (k, v) for (s, k), v in sorted(lv.items()) if s == size)))
    d = lv[(size, "CANDLE")] - mid
    ok = abs(d) <= 1.5; ok_all &= ok
    print("%s  %s CANDLE %.1f dB, the others' middle %.1f dB (%+.1f)" % ("PASS" if ok else "FAIL", size, lv[(size, "CANDLE")], mid, d))
    far = [(k, v - mid) for (s, k), v in lv.items() if s == size and abs(v - mid) > 6]
    ok = not far; ok_all &= ok
    print("%s  %s: every kind within 6 dB of that middle%s" % ("PASS" if ok else "FAIL", size, "; not: %s" % far if far else ""))
sys.exit(0 if ok_all else 1)
