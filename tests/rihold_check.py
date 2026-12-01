# SPDX-License-Identifier: GPL-3.0-only
# THE GROUNDS stage 3 (O28): the instruments' own held sounds, read from a HOLDTEST run's log (tests/rihold_test.sh).
#   rihold_check.py rack|geode|seam|seamkin|roots LOG
# Since THE LAUNCHER (2026-12-01) the room has no shared loop: in ALL FOUR the running instrument's last 2 bars are kept
# as a slab ("LP slab I 1: ... len N", N ticks a held sound was held, 0 a hit), launched, played once through, and live
# again. Each held sound kept is played back held exactly as long ("the loop holds a sound for N ticks", rm_play_ev's line)
import re, sys
inst, log = sys.argv[1], open(sys.argv[2]).read().splitlines()
bad = []
def say(ok, what):
    print(("ok   " if ok else "FAIL ") + what)
    if not ok: bad.append(what)
def lines(p): return [l for l in log if re.search(p, l)]
def num(p, l): return int(re.search(p, l).group(1))
NAME = {"rack": "MUSHROOM RACK", "geode": "THE GEODE", "seam": "CRYSTAL SEAM", "seamkin": "CRYSTAL SEAM", "roots": "ROOTS"}[inst]
I = {"ROOTS": 0, "THE GEODE": 1, "MUSHROOM RACK": 2, "CRYSTAL SEAM": 3}[NAME]
running = lines(r"hold test: .* running")
stop = lines(r"hold test: .* stopped with (\d+) held")
left = lines(r"hold test: (\d+) of the instrument's own still held")
say(running and stop and left, "the run went through (running, stopped, after)")
if bad: sys.exit(1)
def before_stop(p):
    out = []
    for l in log:
        if "stopped with" in l: break
        if re.search(p, l): out.append(l)
    return out
# (THE SLAB EDITOR, 2026-12-02: a slab also keeps a beat either side, off at or past its length, never played)
kl = lines(r"LP kept %s slot 1 at tick \d+: \d+ bars, ticks (\d+)\.\.(\d+)" % NAME)
L = (lambda m: int(m.group(2)) - int(m.group(1)))(re.search(r"ticks (\d+)\.\.(\d+)", kl[0])) if kl else 1 << 30
kept = [int(m.group(2)) for m in (re.search(r"LP slab %d 1: off (\d+) .* len (\d+)$" % I, l) for l in log) if m and int(m.group(1)) < L]
kheld = sorted(n for n in kept if n)              # (the held sounds kept, their lengths in ticks)
played = sorted(num(r"holds a sound for (\d+) ticks", l) for l in before_stop(r"the loop holds a sound for \d+ ticks, %s" % NAME))
st = [num(r"at tick (\d+)", l) for l in lines(r"LP state: %s (plays slab|live) at tick" % NAME)]
stone = (st[0], st[1]) if len(st) >= 2 else (0, 0)   # (its world still while the slab plays: a rest that spans it is longer)
def thawed(t0, t1): return not (t0 < stone[1] and t1 > stone[0])
def slab_said():
    say(lines(r"LP kept %s slot 1 at tick \d+: 2 bars" % NAME) and lines(r"LP state: %s plays slab" % NAME) and lines(r"LP state: %s live" % NAME),
        "in ALL FOUR its last 2 bars kept as a slab, launched, and live again")
    say(kheld and played == kheld, "the slab, launched, plays each held sound back once, held as long as kept (kept %s, played %s)" % (kheld, played))
if inst == "rack":
    held, gone, pairs = {}, {}, []
    for l in log:
        if "stopped with" in l: break             # (the one the stop lets go is not counted: it was cut short)
        m = re.search(r"rack: pod (\d+) held on the sticky cap (\d+) for (\d+) sixteenths, tick (\d+)", l)
        if m: held[m.group(1)] = (int(m.group(3)), int(m.group(4))); continue
        m = re.search(r"rack: pod (\d+) off the sticky cap (\d+), tick (\d+)", l)
        if m and m.group(1) in held:
            n, t0 = held.pop(m.group(1))
            if thawed(t0, int(m.group(3))): pairs.append((n, int(m.group(3)) - t0))
    say(len(pairs) >= 8, "a pod held on a STICKY cap, and let go: %d times" % len(pairs))
    say(all(n * 24 <= d <= n * 24 + 6 for n, d in pairs), "each let go SIZE + 1 sixteenths after it landed (%s)" % sorted(set(d for n, d in pairs)))
    say(kheld.count(72) >= 5 and all(n <= 72 for n in kheld), "each kept in the slab with its length, 3 sixteenths (72 ticks; one cut at the slab's end shorter): %s" % kheld)
    slab_said()
    say(num(r"with (\d+) held", stop[0]) >= 1, "stopped while a pod sat on a STICKY cap")
    say(num(r"test: (\d+) of", left[0]) == 0, "stopping let its note go (none of the rack's own still held)")
if inst == "geode":
    held, pairs = {}, []
    for l in log:
        if "stopped with" in l: break
        m = re.search(r"geode: stone (\d+) at rest in the ooze (\d+), its chord held, tick (\d+)", l)
        if m: held[m.group(1)] = int(m.group(3)); continue
        m = re.search(r"geode: stone (\d+) out of the ooze (\d+), tick (\d+)", l)
        if m and m.group(1) in held:
            t0 = held.pop(m.group(1))
            if thawed(t0, int(m.group(3))): pairs.append(int(m.group(3)) - t0)
    say(len(pairs) >= 4, "a stone at rest in an ooze held its chord, and fell out (not counted: a rest its slab's still world spans): %d times" % len(pairs))
    say(all(48 <= d <= 96 for d in pairs), "each held while the shell turned 3/16 on, at this speed 3 sixteenths (%s ticks)" % sorted(set(pairs)))
    say(sum(48 <= n <= 96 for n in kheld) >= 3 and all(n <= 96 for n in kheld), "each kept in the slab with its length, 2-4 sixteenths (one cut at the slab's end shorter): %s" % kheld)
    slab_said()
    say(num(r"with (\d+) held", stop[0]) >= 1, "stopped while a stone lay in an ooze")
    say(num(r"test: (\d+) of", left[0]) == 0, "stopping let its chord go (none of the geode's own still held)")
if inst == "seam":
    sings = lines(r"seam: crystal \d+ sings, (\d+) ms from its break")
    stops = lines(r"seam: crystal \d+ stops singing")
    say(len(sings) >= 10 and len(stops) >= 5, "full-grown crystals over half their breaking stress sing (%d), and stop (%d)" % (len(sings), len(stops)))
    say(all(200 <= num(r"sings, (\d+) ms", l) <= 8000 for l in sings), "each told how long it has until its break, for the TONE's climb")
    say(len(kheld) >= 5, "each song kept in the slab with its length (%d: %s)" % (len(kheld), kheld))
    slab_said()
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
    say(len(kheld) >= 3, "each hum kept in the slab with its length (%d: %s)" % (len(kheld), kheld))
    slab_said()
    say(num(r"with (\d+) held", stop[0]) >= 1, "stopped while roots hummed")
    say(num(r"test: (\d+) of", left[0]) == 0, "stopping let every hum go (none of the roots' own still held)")
sys.exit(1 if bad else 0)
