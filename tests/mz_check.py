# SPDX-License-Identifier: GPL-3.0-only
# The tune watched and touched (firmware/src/arcave/ac_mz.h, docs/MACHINE-MUSIC.md): tests/mz_test.sh's runs, judged.
#   python3 tests/mz_check.py build/host
# The nudges (mzn0: nothing leaned on; mzn1..7: that nudge, fully, at 3 s; mzn8: all seven at once; mzn9: all seven
# again and again from 3 s to 9 s; mzn10: the same without MZN_HUSH, the loudest the nudges can make the tune), CRYSTAL STEPS at 108 BPM under JUICE WORKS' start card:
#   - up to the moment a nudge is leaned on, the sound is the plain tune's, sample for sample
#   - each nudge then changes what is heard (the difference from the plain tune is well above nothing) ...
#   - ... gently: the level of the tune stays within +2 dB (MZN_HUSH, which rests the drums, and the runs with it in
#     them: not more than 4 dB under either)
#   - its level falls back to nothing by itself within two bars and a bit, not a note is added after that, and the
#     tune is as loud as the plain one again
# The tap (mztap: the same tune for sixteen bars; mztrack: the jukebox turned on to another tune; mztake: YOUR SONG):
#   - the kick, snare, hat, bass, arpeggio and chord are stamped on the very ticks the tune's patterns put them, and
#     not at all while its drums rest (bars 12-15 of 16), which the place says too
#   - every pitched part's note is one of the tune's key (A minor pentatonic); the bass on a bar's first beat is the
#     chord's root an octave down
#   - a reader's envelope is 256 at the hit and falls in a straight line to 0 in the ticks asked for
#   - another tune: everything long ago at once (no envelope left over), then the new tune's own stamps and place
#   - YOUR SONG's notes are stamped as the lead
import sys, wave, struct, math, re

D = sys.argv[1]
bad = []


def need(ok, what):
    if not ok:
        bad.append(what)


def rd(name, t0, t1):
    w = wave.open("%s/%s.wav" % (D, name), "rb")
    r, ch = w.getframerate(), w.getnchannels()
    w.setpos(int(t0 * r))
    d = w.readframes(int((t1 - t0) * r))
    return struct.unpack("<%dh" % (len(d) // 2), d)


def rms(a):
    return math.sqrt(sum(v * v for v in a) / max(1, len(a)))


def db(a, b):
    return 20 * math.log10(max(rms(a), 1e-9) / max(rms(b), 1e-9))


def log(name):
    return open("%s/%s.log" % (D, name)).read().splitlines()


# ---- the nudges
NAMES = ["", "BASS", "ARP", "DRUMS", "LEAD", "OPEN", "HUSH", "SPARK", "all at once", "all, again and again", "all but HUSH, again and again"]
BAR = 4 * 60.0 / 108                              # CRYSTAL STEPS: a bar is 2.22 s
plain_head, plain_on, plain_long, plain_after = rd("mzn0", 0, 3.0), rd("mzn0", 3.1, 7.6), rd("mzn0", 3.1, 13.5), rd("mzn0", 14, 18)
need(not any("nudge" in ln and "leaned on" not in ln for ln in log("mzn0")), "the plain run: something was nudged")
for k in range(1, 11):
    n, lg = "mzn%d" % k, log("mzn%d" % k)
    need(rd(n, 0, 3.0) == plain_head, "%s: the sound differs before anything is leaned on" % NAMES[k])
    on = rd(n, 3.1, 13.5) if k >= 9 else rd(n, 3.1, 7.6)
    ref = plain_long if k >= 9 else plain_on
    diff = rms([x - y for x, y in zip(on, ref)]) / rms(ref)
    lv = db(on, ref)
    print("nudge %d %-20s differs by %5.1f %% of the tune's level, the tune %+.2f dB; afterwards %+.2f dB" % (k, NAMES[k], diff * 100, lv, db(rd(n, 14, 18), plain_after)))
    need(diff > 0.04, "%s: it cannot be heard (the difference is %.1f %% of the tune)" % (NAMES[k], diff * 100))
    need(lv <= 2.0, "%s: the tune is %.2f dB louder (2 at most)" % (NAMES[k], lv))
    need(lv >= (-4.0 if k in (6, 8, 9) else -0.5), "%s: the tune is %.2f dB quieter" % (NAMES[k], lv))
    need(abs(db(rd(n, 14, 18), plain_after)) < 0.3, "%s: the tune is not as loud as the plain one afterwards" % NAMES[k])
    ups = [int(ln.split()[0]) for ln in lg if re.search(r"nudge \d up", ln)]
    downs = [int(ln.split()[0]) for ln in lg if "nudges: all back to nothing" in ln]
    last = 9000 if k >= 9 else 3000
    need(ups and downs and len(downs) == 1, "%s: its level did not rise and fall back once" % NAMES[k])
    if ups and downs:
        need(0 < downs[0] - last <= (2 * BAR + 0.4) * 1000, "%s: it took %d ms to fall back (two bars: %d)" % (NAMES[k], downs[0] - last, 2 * BAR * 1000))
    need(not any("a note added with nothing leaned on" in ln for ln in lg), "%s: a note was added after it had fallen back" % NAMES[k])
    added = [int(re.search(r"(\d+) notes added", ln).group(1)) for ln in lg if "notes added" in ln]
    need(added and (added[0] > 0 or k == 6), "%s: it added no notes" % NAMES[k])

# ---- the tap
PENT = {9, 0, 2, 4, 7}                            # A minor pentatonic
KICK, SNARE, HAT = "x...x...x...x...", "....x.......x...", "x.x.x.x.x.x.x.x."
BASS, ARP = "o..o..o.o..o..q.", "0.2.1.3.0.2.1.3."
ROOT = [45, 40, 48, 45]                           # CRYSTAL STEPS' four chords
lg = log("mztap")
hits = {}
for ln in lg:
    m = re.search(r"tap (\w+) tick (\d+) note (\d+)", ln)
    if m:
        hits.setdefault(m.group(1), []).append((int(m.group(2)), int(m.group(3))))
place = [tuple(int(v) for v in re.search(r"bar (\d+) chord (\d+) rest (\d+) tune (\d+) root (\d+)", ln).groups()) for ln in lg if "tap place" in ln]
need(len(place) >= 17, "the tap's place was told for %d bars only" % len(place))
for b, c, rest, tune, root in place:
    need(c == b % 4 and rest == (1 if b >= 12 else 0) and tune == 2 and root == ROOT[c], "the tap's place: bar %d chord %d rest %d tune %d root %d" % (b, c, rest, tune, root))
need([p[0] for p in place[:17]] == [i % 16 for i in range(17)], "the bars did not go 0..15 and round")
T0, T1 = 384, 16 * 384                            # bars 1..15 of the first phrase (the run starts inside bar 0)
for part, pat in (("kick", KICK), ("snare", SNARE), ("hat", HAT), ("bass", BASS), ("arp", ARP)):
    drums = part in ("kick", "snare", "hat")
    want = [t for t in range(T0, T1, 24) if pat[t // 24 % 16] != "." and not (drums and t // 384 >= 12)]
    got = [t for t, n in hits.get(part, []) if T0 <= t < T1]
    need(got == want, "the %s was stamped on %d ticks, the tune plays it on %d (first difference: %s)" % (part, len(got), len(want), sorted(set(got) ^ set(want))[:3]))
need([t for t, n in hits.get("pad", []) if T0 <= t < T1] == list(range(T0, T1, 384)), "the chord was not stamped once a bar")
for part in ("bass", "arp", "lead", "pad"):
    need(hits.get(part) and all(n % 12 in PENT for t, n in hits[part]), "a note of the %s is not of the tune's key" % part)
need(all(n == ROOT[t // 384 % 4] - 12 for t, n in hits["bass"] if t % 384 == 0), "the bass on a bar's first beat is not its chord's root")
need(len(hits.get("lead", [])) >= 20, "the lead was hardly stamped")
reads = [tuple(int(v) for v in re.search(r"kick env (-?\d+) age (\d+), beat (-?\d+), lead height (-?\d+)", ln).groups()) for ln in lg if "tap read" in ln]
need(len(reads) > 100, "the tap was not read")
for env, age, beat, height in reads[20:]:       # (past the first beats: the run starts inside a bar)
    need((age >= 48 and env == 0) or (age < 48 and abs(env - (256 - age * 256 / 48.0)) <= 8), "a kick %d ticks old reads as %d" % (age, env))
    need(env == beat, "the clock's beat (%d) is not the kick's (%d) on a tune with a kick on every beat" % (beat, env))
    need(0 <= height <= 256, "the lead's height %d" % height)
need(max(r[0] for r in reads) > 200 and len(set(r[3] for r in reads)) > 3, "the envelope never rose, or the lead's height never moved")

lg = log("mztrack")
i = next((j for j, ln in enumerate(lg) if "jukebox: track 1" in ln), -1)
need(i >= 0, "the jukebox was not turned on to SPORE DRIFT")
if i >= 0:
    after = [ln for ln in lg[i:] if "tap read" in ln]
    need(after and "kick env 0 age 4194304" in after[0], "another tune: the old tune's kick was still there (%s)" % (after[0] if after else "no reading"))
    need(any("tap place" in ln and "tune 1" in ln for ln in lg[i:]), "another tune: the tap's place does not say so")
    need(not any("tap kick" in ln or "tap snare" in ln for ln in lg[i:]), "SPORE DRIFT has no kick and no snare: one was stamped")
lg = log("mztake")
i = next((j for j, ln in enumerate(lg) if "jukebox: track 0" in ln), -1)
need(i >= 0 and sum("tap lead" in ln for ln in lg[i:]) >= 3, "YOUR SONG's notes were not stamped as the lead")

for b in bad:
    print("FAILED:", b)
print("mz_check: %s" % ("passed" if not bad else "%d failed" % len(bad)))
sys.exit(1 if bad else 0)
