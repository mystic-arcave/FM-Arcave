# SPDX-License-Identifier: GPL-3.0-only
"""MOTH LANTERN (firmware/instruments/moths.c) held to what it does, from the "RH MOTH" lines its host build writes
(INSID=25): tests/scripts/moths.txt played with the lantern loaded into THE GEODE's place.
   python3 tests/moths_check.py build/host/moths.log      -> PASS / FAIL lines; exits 1 if anything failed
Its first 112 s are the approved preview's film (docs/music-room-proposals/drones/proto/film-moths3.txt): every event
of it must be the preview's own (tests/moths_film.ref, the preview's trace, its "DR" lines), so what Ben approved is
what was built. Then the rules the page and the code promise, over the whole run, and PRESETS, SEQ, PLAY, ALGORITHM."""
import re, sys, os

ok_all = True


def say(ok, text):
    global ok_all
    ok_all &= bool(ok)
    print(("PASS  " if ok else "FAIL  ") + text)


log = sys.argv[1] if len(sys.argv) > 1 else "build/host/moths.log"
ev = []
for l in open(log, errors="replace"):
    m = re.match(r"RH MOTH\s+(\d+) (.*)", l.rstrip("\n"))
    if m: ev.append((int(m.group(1)), m.group(2)))
say(len(ev) > 100, "the log has the lantern's lines (%d events)" % len(ev))

# ---------------------------------------------------------------- the approved film, 0-112 s, event for event
ref = [l.rstrip("\n") for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "moths_film.ref")) if l.startswith("DR ")]
film = ["DR %6u %s" % (t, re.sub(r"  swell \d+$", "", e)) for t, e in ev if t < 112000 and not e.startswith("layout")]
diff = [(a, b) for a, b in zip(ref, film) if a != b]
say(len(ref) == len(film) and not diff,
    "0-112 s: the %d events of the approved preview's film, each at the same moment (%d here%s)" % (len(ref), len(film), "; first difference: %r / %r" % diff[0] if diff else ""))

# ---------------------------------------------------------------- the rules, over the whole run
ON = re.compile(r"on\s+moth\s+(\d+) (BIG|SMALL)\s+lamp\s+(\d+)\s+(.{11}) (\S+)\s+(.+?) note (\d+) of (\d+)\s+midi (\d+)\s+attack\s+(\d+) ms\s+release\s+(\d+) ms\s+swell (\d+)")
sing, peak, notes, pairs, swell_bad, swell_n, order_bad = {}, 0, [], [], [], 0, []
first = {}                                       # a lantern's swell counted from its first singer (on_ms in moths.c)
RATE = {"GLOW-CAP": 3, "PAPER LAMP": 2, "GLASS LAMP": 5, "CANDLE": 7, "FIREFLY JAR": 4, "MOON LAMP": 1}
for t, e in ev:
    m = ON.match(e)
    if m:
        moth, lamp, kind, tone, midi, sw = int(m.group(1)), int(m.group(3)), m.group(4).strip(), int(m.group(7)), int(m.group(9)), int(m.group(12))
        if not any(v[0] == lamp for v in sing.values()): first[lamp] = t
        want = (t - first[lamp]) % 100000 * RATE[kind] * 256 // 10000 % 256
        swell_n += 1
        if sw != want: swell_bad.append((t, lamp, sw, want))
        same = [v for v in sing.values() if v[0] == lamp]
        if tone > 1 and not any(v[1] == tone - 1 for v in same) and len(same) < tone - 1: order_bad.append((t, lamp, tone))
        sing[moth] = (lamp, tone); notes.append(midi); peak = max(peak, len(sing))
        continue
    m = re.match(r"off\s+moth\s+(\d+)", e)
    if m: sing.pop(int(m.group(1)), None); continue
    m = re.match(r"way\s+moth\s+(\d+)", e)
    if m: sing.pop(int(m.group(1)), None)
say(notes and peak <= 6, "never more than six moths sing at once (the room's eight held oscillators): at most %d, %d notes in all" % (peak, len(notes)))
say(notes and 33 <= min(notes) and max(notes) <= 81, "no note under midi 33 or over 81 (nothing piercing): %d..%d" % (min(notes), max(notes)))
say(not order_bad, "a chord fills in order: a moth takes note n only when the notes before it have a singer (%s)" % (order_bad[:3] or "all %d in order" % len(notes)))
say(swell_n and not swell_bad, "every note starts its swell where its lantern's light stands, counted from the lantern's first singer at its kind's pace (%d notes%s)" % (swell_n, "; wrong: %s" % swell_bad[:3] if swell_bad else ""))

# ---------------------------------------------------------------- after the film: PRESETS, SEQ, PLAY, ALGORITHM
def when(a, b, pat): return [(t, e) for t, e in ev if a <= t < b and re.search(pat, e)]
say(when(112400, 113000, r"lamp  7 lit") and not when(112700, 118400, r"lamp  7 out") and when(118500, 119500, r"lamp  7 out"),
    "112-119 s, STAY LIT: a press lights lantern 7, it stays lit with its key let go, a second press puts it out")
moon = when(122000, 136000, r"lit .*\(the moon\)")
say(len({e.split()[1] for t, e in moon}) >= 3, "122-136 s, SEQ: THE MOON lights %d lanterns by itself (%s)" % (len({e.split()[1] for t, e in moon}), " ".join(sorted({e.split()[1] for t, e in moon}, key=int))))
day = when(140000, 144000, r"off .*\(day\)")
say(day and not when(140200, 144000, r"^on ") and not [v for t, e in ev if 140000 <= t < 144000 for v in [e] if v.startswith("on ")],
    "140-144 s, PLAY: day. %d singing moths let go and fly up, none sings until night" % len(day))
say(when(144000, 150000, r"^on "), "144-150 s, night again: moths sing")
say(when(146000, 147000, r"^layout 2$"), "146 s, ALGORITHM two on: the layout ALL CHORDS")
print("ALL PASS" if ok_all else "SOMETHING FAILED")
sys.exit(0 if ok_all else 1)
