# SPDX-License-Identifier: GPL-3.0-only
"""THE CASCADE (firmware/instruments/cascade.c) held to what it does, from the "DR" lines its host build writes
(INSID=24).
   python3 tests/cascade_check.py build/host/cascade.log              tests/scripts/cascade.txt played
   python3 tests/cascade_check.py --lesson build/host/cascadelesson.log  tests/scripts/cascadelesson.txt played
-> PASS / FAIL lines; exits 1 if anything failed.
The first 94 s of cascade.txt are the approved preview's film (docs/music-room-proposals/drones/proto/film-cascade3.txt),
and must make exactly the events the preview made (tests/cascade_film.ref, its trace). Then what that film never
showed: ALGORITHM's ramps, a leaf, PRESETS, the turning stone and WIND. The "flows" lines say how much water falls into
each of the nine bowls, once a second of running water."""
import os, re, sys

ok_all = True


def say(ok, text):
    global ok_all
    ok_all &= bool(ok)
    print(("PASS  " if ok else "FAIL  ") + text)


args = [a for a in sys.argv[1:] if not a.startswith("--")]
lesson = "--lesson" in sys.argv
path = args[0] if args else ("build/host/cascadelesson.log" if lesson else "build/host/cascade.log")
EV = []                                          # (ms, text)
for l in open(path, errors="replace"):
    m = re.match(r"DR\s+(\d+) (.*)", l.rstrip("\n"))
    if m: EV.append((int(m.group(1)), m.group(2)))
say(EV, "the log has the cascade's lines (%d)" % len(EV))
FLOWS = [(t, [int(v) for v in e.split()[1:]]) for t, e in EV if e.startswith("flows ")]


def flows(a, b): return [f for t, f in FLOWS if a <= t < b]
def ev(a, b, pat): return [(t, e) for t, e in EV if a <= t < b and re.search(pat, e)]


# ---------------------------------------------------------------- held notes, all through
def held_rules(end):
    on, most, longest, bad = {}, 0, 0, []
    for t, e in EV:
        m = re.match(r"(on|off)\s+bowl (\d+)", e); g = re.match(r"way\s+bowl (\d+)", e)
        if g: on.pop(g.group(1), None); continue
        if not m: continue
        if m.group(1) == "on":
            if m.group(2) in on: bad.append((t, e))
            on[m.group(2)] = t
        else:
            if m.group(2) not in on: bad.append((t, e))
            else: longest = max(longest, t - on.pop(m.group(2)))
        most = max(most, len(on))
    say(most <= 6 and not bad, "six bowls sing at once at most (most: %d), and each bowl is begun and ended in turn%s" % (most, "" if not bad else ": " + repr(bad[:3])))
    say(longest <= 18100, "no bowl is held past 18 s (the room lets a held note go at 20 s): longest %.2f s" % (longest / 1000))


if not lesson:
    # ------------------------------------------------------------ the approved film, 0-94 s, event for event
    here = os.path.dirname(os.path.abspath(__file__))
    ref = [l.rstrip("\n") for l in open(os.path.join(here, "cascade_film.ref")) if l.startswith("DR ")]
    got = ["DR %6d %s" % (t, e) for t, e in EV if t < 94000 and not re.match(r"(layout|bowls|flows|lesson)", e)]
    diff = next((i for i, (x, y) in enumerate(zip(ref, got)) if x != y), None)
    say(len(ref) > 400 and got == ref, "0-94 s, the approved film: all %d events as the preview made them (its bowls, stones, drips, bells, freeze)%s"
        % (len(ref), "" if got == ref else "; first difference at line %s: %r against %r" % (diff, got[diff] if diff is not None else got[len(ref):][:1], ref[diff] if diff is not None else ref[len(got):][:1])))
    held_rules(153000)
    # ------------------------------------------------------------ ALGORITHM: RAMPS AND SPLITTERS
    say(ev(96000, 97000, r"^layout RAMPS AND SPLITTERS$"), "96 s, ALGORITHM two steps on: the layout RAMPS AND SPLITTERS")
    s5 = ev(100000, 100100, r"stone  5 in .*RIGHT RAMP")
    f = flows(102500, 109000)
    say(s5 and f and all(x[0] == 0 for x in f) and all(x[1] > 500 for x in f),
        "100 s, stone 5 (row 2, column 1) a RIGHT RAMP pushed in: the water the CHOIR's splitter sent left all goes right again; bowl 1 gets nothing (%s), bowl 2 sings" % [x[0] for x in f])
    s4 = ev(103000, 103100, r"stone  4 in .*LEFT RAMP")
    f = flows(107000, 109000)
    say(s4 and f and all(x[7] == 0 and x[6] > 1000 for x in f) and ev(103000, 107000, r"^off\s+bowl 8\s+DEEP") and ev(103000, 107000, r"^on\s+bowl 7\s+DEEP"),
        "103 s, stone 4 a LEFT RAMP under DEEP: every drop of it goes left, bowl 8 dries and bowl 7 sings DEEP (flows 7/8: %s)" % [(x[6], x[7]) for x in f])
    # ------------------------------------------------------------ a leaf
    f = flows(111500, 115000)
    say(ev(109000, 109100, r"^leaf over bowl 7$") and f and all(x[6] < 100 for x in f) and all(x[7] > 500 for x in f) and min(x[5] for x in f) > 2800,
        "109 s, a leaf over bowl 7: its water runs off to bowls 6 and 8 (flows 6/7/8: %s)" % [(x[5], x[6], x[7]) for x in f])
    f = flows(117000, 118000)
    say(ev(115000, 115100, r"^leaf off\s+bowl 7$") and f and all(x[6] > 1000 for x in f), "115 s, the leaf off: bowl 7 is filled again")
    # ------------------------------------------------------------ PRESETS: the bowls sung again in the new notes
    names = [e.split()[1] for t, e in ev(117000, 131000, r"^bowls ")]
    say(names == ["FIFTHS", "CLOSE", "FIFTHS", "OPEN"], "118-128 s, PRESETS: %s" % " ".join(names))
    good = True
    for t, e in ev(117000, 131000, r"^bowls "):
        offs = [x for x in ev(t, t + 1, r"^off .*\(retuned\)")]
        ons = [x for x in ev(t, t + 1, r"^on ")]
        good &= len(offs) >= 3 and len(offs) == len(ons)
    say(good, "each change of PRESETS lets every singing bowl go and sings it again at once in the new notes (the step it was held on is let go)")
    # ------------------------------------------------------------ SEQ: THE TURNING STONE, WIND
    turn = [t for t, e in ev(133000, 153000, r"stone  6 (in|out) .*the turning stone")]
    gaps = [b - a for a, b in zip(turn, turn[1:])]
    say(len(turn) >= 3 and all(4200 <= g <= 4600 for g in gaps) and not [t for t in turn if t > 146100],
        "133-146 s, SEQ held: THE TURNING STONE takes stone 6 in and out by itself every two bars (%s ms apart), and stops when SEQ is tapped" % gaps)
    f = flows(137000, 146000)
    l, rgt = sum(x[1] for x in f), sum(x[2] + x[3] for x in f)
    say(f and rgt > 4 * l, "WIND to the right (SEQ held, KNOB 3 at 8): the CHOIR splitter's drops lean right, bowls 3 and 4 get %d %% of them" % (100 * rgt // max(1, l + rgt)))
else:
    # ------------------------------------------------------------ the lesson
    steps = [int(e.split()[2]) for t, e in EV if e.startswith("lesson step")]
    say(sorted(set(steps)) == list(range(1, 10)), "the lesson's nine steps all played (%s)" % sorted(set(steps)))
    held_rules(10 ** 9)

    def step_at(n):
        return [t for t, e in EV if e == "lesson step %d" % n]
    t2 = step_at(2)[0]
    say(ev(t2, t2 + 11000, r"^on\s+bowl 4\s+GLASS") and ev(t2 + 7000, t2 + 11000, r"stone  2 in") and len(ev(t2 + 8000, t2 + 11000, r"^drip bowl (3|5)$")) >= 6,
        "step 2: GLASS at one click sings softly in bowl 4; split by its stone it is too few drops, and bowls 3 and 5 drip")
    t4 = step_at(4)[0]
    fl, fr = flows(t4 + 5000, t4 + 6600), flows(t4 + 10500, t4 + 12000)
    say(ev(t4, t4 + 2000, r"stone  1 is a LEFT RAMP") and fl and all(x[0] > 1500 and x[2] < 100 for x in fl),
        "step 4: EDIT makes stone 1 a LEFT RAMP, and all the CHOIR's water falls into bowl 1 (flows 1/3: %s)" % [(x[0], x[2]) for x in fl])
    say(ev(t4 + 7000, t4 + 8000, r"stone  1 is a RIGHT RAMP") and fr and all(x[2] > 1500 and x[0] < 300 for x in fr),
        "step 4: then a RIGHT RAMP, and it all falls into bowl 3 (flows 1/3: %s)" % [(x[0], x[2]) for x in fr])
    t5 = step_at(5)[0]
    say(ev(t5, t5 + 9500, r"^leaf over bowl 1$") and ev(t5, t5 + 9500, r"shake\)$") and ev(t5, t5 + 9500, r"all out\)$"), "step 5: a leaf, SHAKE, every stone out")
    t6 = step_at(6)[0]
    say([e for t, e in ev(t6, t6 + 8000, r"^sparkle")] == ["sparkle 3 of 8", "sparkle 8 of 8"] and len(ev(t6 + 4500, t6 + 8000, r"^glint")) >= 8,
        "step 6: SPARKLE 3, then 8, and bells ring (%d in its last 3.5 s)" % len(ev(t6 + 4500, t6 + 8000, r"^glint")))
    t7 = step_at(7)[0]
    say([e.split()[1] for t, e in ev(t7, t7 + 9000, r"^bowls ")] == ["FIFTHS", "CLOSE", "OPEN"], "step 7: PRESETS FIFTHS, CLOSE, OPEN")
    t8 = step_at(8)[0]
    say([e for t, e in ev(t8, t8 + 7500, r"^(freeze|thaw)$")] == ["freeze", "thaw"] and not flows(t8 + 2100, t8 + 5400), "step 8: FREEZE (no water runs) and thaw")
    t9 = step_at(9)[0]
    say(len(ev(t9, t9 + 9500, r"turning stone")) >= 3, "step 9: SEQ, the turning stone goes in and out")
    over = [e for t, e in EV if e.startswith("lesson over")]
    say(over == ["lesson over: stones 0000000000000000 leaves 000000000", "lesson over: stones 1000000000000000 leaves 000000000"],
        "after the lesson and after a topic, the player's own stones come back as they were (%s)" % over)
sys.exit(0 if ok_all else 1)
