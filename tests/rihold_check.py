# SPDX-License-Identifier: GPL-3.0-only
# THE GROUNDS stage 3 (O28): the instruments' own held sounds, read from a HOLDTEST run's log (tests/rihold_test.sh).
#   rihold_check.py rack|geode|seam|roots LOG
import re, sys
inst, log = sys.argv[1], open(sys.argv[2]).read().splitlines()
bad = []
def say(ok, what):
    print(("ok   " if ok else "FAIL ") + what)
    if not ok: bad.append(what)
def lines(p): return [l for l in log if re.search(p, l)]
def num(p, l): return int(re.search(p, l).group(1))
rec_on = lines(r"hold test: .* REC on")
off = lines(r"hold test: REC off, (\d+) on the loop")
stop = lines(r"hold test: .* stopped with (\d+) held")
left = lines(r"hold test: (\d+) of the instrument's own still held")
say(rec_on and off and stop and left, "the run went through (REC on, off, stopped, after)")
if bad: sys.exit(1)
if inst == "rack":
    held, gone, pairs = {}, {}, []
    for l in log:
        if "stopped with" in l: break             # (the one the stop lets go is not counted: it was cut short)
        m = re.search(r"rack: pod (\d+) held on the sticky cap (\d+) for (\d+) sixteenths, tick (\d+)", l)
        if m: held[m.group(1)] = (int(m.group(3)), int(m.group(4))); continue
        m = re.search(r"rack: pod (\d+) off the sticky cap (\d+), tick (\d+)", l)
        if m and m.group(1) in held:
            n, t0 = held.pop(m.group(1)); pairs.append((n, int(m.group(3)) - t0))
    say(len(pairs) >= 8, "a pod held on a STICKY cap, and let go: %d times" % len(pairs))
    say(all(n * 24 <= d <= n * 24 + 6 for n, d in pairs), "each let go SIZE + 1 sixteenths after it landed (%s)" % sorted(set(d for n, d in pairs)))
    ontoloop = lines(r"onto the loop: a held sound, 3 sixteenths")
    say(len(ontoloop) >= num(r"(\d+) on the loop", off[0]) >= 5, "with REC on each went onto the loop with its length (%d held sounds, %s)" % (len(ontoloop), off[0].split("test: ")[1]))
    say(len(lines(r"the loop holds a sound for 72 ticks")) >= 4, "the loop plays them back held as long (72 ticks)")
    say(num(r"with (\d+) held", stop[0]) >= 1, "stopped while a pod sat on a STICKY cap")
    say(num(r"test: (\d+) of", left[0]) == 0, "stopping let its note go (none of the rack's own still held)")
if inst == "geode":
    held, pairs = {}, []
    for l in log:
        if "stopped with" in l: break
        m = re.search(r"geode: stone (\d+) at rest in the ooze (\d+), its chord held, tick (\d+)", l)
        if m: held[m.group(1)] = int(m.group(3)); continue
        m = re.search(r"geode: stone (\d+) out of the ooze (\d+), tick (\d+)", l)
        if m and m.group(1) in held: pairs.append(int(m.group(3)) - held.pop(m.group(1)))
    say(len(pairs) >= 5, "a stone at rest in an ooze held its chord, and fell out: %d times" % len(pairs))
    say(all(48 <= d <= 96 for d in pairs), "each held while the shell turned 3/16 on, at this speed 3 sixteenths (%s ticks)" % sorted(set(pairs)))
    ontoloop = lines(r"onto the loop: a held sound, \d+ sixteenths, THE GEODE")
    say(len(ontoloop) >= 5 and all(re.search(r"(2|3|4) sixteenths", l) for l in ontoloop), "with REC on each went onto the loop with its length (%d)" % len(ontoloop))
    say(len(lines(r"the loop holds a sound for (48|72|96) ticks, THE GEODE")) >= 3, "the loop plays them back held as long")
    say(num(r"with (\d+) held", stop[0]) >= 1, "stopped while a stone lay in an ooze")
    say(num(r"test: (\d+) of", left[0]) == 0, "stopping let its chord go (none of the geode's own still held)")
if inst == "seam":
    sings = lines(r"seam: crystal \d+ sings, (\d+) ms from its break")
    stops = lines(r"seam: crystal \d+ stops singing")
    say(len(sings) >= 10 and len(stops) >= 5, "full-grown crystals over half their breaking stress sing (%d), and stop (%d)" % (len(sings), len(stops)))
    say(all(200 <= num(r"sings, (\d+) ms", l) <= 8000 for l in sings), "each told how long it has until its break, for the TONE's climb")
    ontoloop = lines(r"onto the loop: a held sound, \d+ sixteenths, CRYSTAL SEAM")
    say(len(ontoloop) >= 5, "with REC on each song went onto the loop with its length (%d)" % len(ontoloop))
    say(len(lines(r"the loop holds a sound for \d+ ticks, CRYSTAL SEAM")) >= 3, "the loop plays them back held as long")
    say(num(r"with (\d+) held", stop[0]) >= 1, "stopped while crystals sang")
    say(num(r"test: (\d+) of", left[0]) == 0, "stopping let every song go (none of the seam's own still held)")
if inst == "seamkin":
    kin = lines(r"seam: crystal \d+ answers its kin on a string")
    say(len(kin) >= 5, "a ringing crystal's kin answer on a string (%d)" % len(kin))
    share = lines(r"strings: (\d+) of (\d+) sounding")
    say(share and all(re.search(r"strings: 2 of 2 sounding", l) for l in share), "never more than the seam's share of two strings: past it, the old voice (%d times)" % len(share))
if inst == "roots":
    on, most, refused_full, gusted_early, gust_stops, hums = set(), 0, 0, 0, 0, 0
    gust_on = False
    for l in log:
        if "stopped with" in l: break
        if "hold test: GUST every bar" in l: gust_on = True
        m = re.search(r"roots: root (\d+) hums", l)
        if m: on.add(m.group(1)); hums += 1; most = max(most, len(on)); continue
        m = re.search(r"roots: root (\d+) stops humming \((.*?)\)", l)
        if m:
            on.discard(m.group(1))
            if m.group(2) == "a gust": gust_stops += 1; gusted_early += not gust_on
            continue
        if re.search(r"roots: root \d+ would hum: ROOTS' strings are all sounding, refused", l) and len(on) == 3: refused_full += 1
    say(hums >= 3, "long roots leaning past a third of their reach in a steady wind for half a beat hum (%d)" % hums)
    say(most == 3 and refused_full >= 1, "never more than ROOTS' share of three: a fourth that would hum is refused (%d refused with three humming)" % refused_full)
    say(gust_stops >= 3 and not gusted_early, "with GUST every bar each hum stops at a gust (%d), and none before" % gust_stops)
    ontoloop = lines(r"onto the loop: a held sound, \d+ sixteenths, ROOTS")
    say(len(ontoloop) >= 3, "with REC on each hum went onto the loop with its length (%d)" % len(ontoloop))
    say(len(lines(r"the loop holds a sound for \d+ ticks, ROOTS")) >= 3, "the loop plays them back held as long")
    say(num(r"with (\d+) held", stop[0]) >= 1, "stopped while roots hummed")
    say(num(r"test: (\d+) of", left[0]) == 0, "stopping let every hum go (none of the roots' own still held)")
sys.exit(1 if bad else 0)
