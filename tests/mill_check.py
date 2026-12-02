# SPDX-License-Identifier: GPL-3.0-only
"""THE DRUM MILL (firmware/instruments/mill.c) held to what it does, from the "RH MILL" lines its host build writes
(INSID=23): tests/scripts/mill.txt played with the mill loaded into THE GEODE's place.
   python3 tests/mill_check.py build/host/mill.log      -> PASS / FAIL lines; exits 1 if anything failed
Its first 53 s are the approved prototype's film (docs/music-room-proposals/rhythm/proto/film-mill.txt), and those
checks are the prototype's own (proto/check.py, its MILL part); then the presets, SEQ (THE MILLER) and the layouts.
The clock: 24 ticks a sixteenth, 384 a bar, 176 a second at the room's 110 BPM; the script's millisecond m is about
tick 0.176 m + 10."""
import sys

T = lambda ms: 0.176 * ms + 10
ok_all = True


def say(ok, text):
    global ok_all
    ok_all &= bool(ok)
    print(("PASS  " if ok else "FAIL  ") + text)


L = [l.split() for l in open(sys.argv[1] if len(sys.argv) > 1 else "build/host/mill.log", errors="replace") if l.startswith("RH MILL ")]
RM = dict(FOUR=0x1111, BACK=0x1010, OFFS=0x4444, EIGHTHS=0x5555, SIXTEENS=0xFFFF, THREES=0x4949, FIVE=0x1249, CLAVE=0x1449)
on = lambda name: {p for p in range(16) if RM[name] >> p & 1}
weight = lambda pos: 5 if pos == 0 else 4 if pos == 8 else 3 if not pos & 3 else 2 if not pos & 1 else 1
mh, mev, mill, roll, lay = [], [], [], [], []
for l in L:
    if l[2] == "hit": mh.append(dict(place=int(l[4]), snd=l[6], rh=l[8], src=int(l[10]), pos=int(l[12]), t=int(l[14]), vel=int(l[16]), q=int(l[18]), sh=int(l[20]), g=int(l[22])))
    elif l[2] == "miller": mill.append(dict(place=int(l[4]), t=int(l[6]), vel=int(l[8])))
    elif l[2] == "roll": roll.append(dict(place=int(l[4]), t=int(l[6]), vel=int(l[8])))
    elif l[2] == "layout": lay.append((int(l[3]), int(l[5])))
    else: mev.append((l[2], int(l[-1]), l))
say(mh and mev, "the log has the mill's lines (%d hits, %d other events)" % (len(mh), len(mev)))


def mw(a, b): return [h for h in mh if T(a) <= h["t"] < T(b)]
def seen(w): return {p: {h["pos"] for h in w if h["place"] == p} for p in sorted({h["place"] for h in w})}


# ---------------------------------------------------------------- the approved film, 0-53 s (proto/check.py)
FILM = T(53000)
w = mw(2400, 6700); sn = seen(w)
say(sn == {0: on("FOUR"), 4: on("BACK"), 8: on("EIGHTHS")} and all(h["t"] % 384 == h["pos"] * 24 for h in w),
    "2.4-6.7 s: %d hits, only kick (the four beats), snare (beats 2 and 4) and hat (eighths), each exactly on its peg's sixteenth" % len(w))
say(not mw(7000, 14500), "7-14.5 s, EDIT open: the mill stands still, no disc strikes")
w = mw(14700, 16900); sn = seen(w)
say(sn.get(7) and sn[7] <= on("FIVE") and {h["snd"] for h in w if h["place"] == 7} == {"BL"},
    "14.7-16.9 s, after EDIT: the empty track 8 is a BELL with the disc FIVE (%d hits on sixteenths %s)" % (len([h for h in w if h["place"] == 7]), sorted(sn.get(7, []))))
w = mw(17300, 19750)
say({h["rh"] for h in w if h["place"] == 8} == {"SIXTEENS"} and len(seen(w).get(8, ())) == 16, "17.3-19.7 s, after EDIT: the hat's disc is SIXTEENS (it strikes on all 16 sixteenths)")
w = mw(20000, 21900); sn = seen(w)
say(not [h for h in w if h["g"]] and all(p in sn and len(sn[p]) <= n and sn[p] <= on(r) for p, n, r in ((0, 2, "FOUR"), (4, 1, "BACK"), (8, 8, "SIXTEENS"), (7, 3, "FIVE"))),
    "20-21.9 s, PEGS two under the middle: half of each disc's pegs are down")
w = mw(22400, 24300); gh = [h for h in w if h["g"]]
gp = {p: sorted({h["pos"] for h in gh if h["place"] == p}) for p in (0, 4, 7)}
say(gh and all(h["vel"] == 60 and h["pos"] not in on(h["rh"]) for h in gh) and all(h["pos"] in on(h["rh"]) and h["vel"] >= 110 for h in w if not h["g"]) and len({tuple(v) for v in gp.values()}) > 1,
    "22.4-24.3 s, PEGS two over the middle: %d ghost notes, all soft (60), all on places the disc has no peg, other places for each drum" % len(gh))
w = mw(24900, 28800); odd = [h for h in w if h["pos"] & 1]
say(odd and all((h["t"] - h["pos"] * 24) % 384 == (6 if h["pos"] & 1 else 0) for h in w),
    "24.9-28.8 s, SWING at 6: all %d hits on odd sixteenths come 6 ticks late, the %d others on time" % (len(odd), len(w) - len(odd)))
WIN = {0: 15, 2: 8, 4: 15, 6: 10, 8: 3, 10: 12, 12: 8, 14: 10, 7: 15}
w = mw(29200, 37900)
byq = [sorted({"%s%d" % (h["snd"], h["place"] + 1) for h in w if h["q"] == q}) for q in range(4)]
say(w and all(h["q"] == h["t"] % 768 // 192 and WIN[h["place"]] >> h["q"] & 1 for h in w) and {h["q"] for h in w if h["snd"] == "HH"} == {0, 1}
    and {h["q"] for h in w if h["snd"] == "OH"} == {2, 3} and {h["q"] for h in w if h["snd"] == "TM"} == {3} and len({tuple(b) for b in byq}) == 4,
    "29.2-37.9 s, TURNS at two bars: all %d hits fall in their track's part of the turn: %s" % (len(w), " | ".join(" ".join(b) for b in byq)))
LAY = {0: "FOUR", 2: "CLAVE", 4: "BACK", 6: "BACK", 8: "SIXTEENS", 10: "OFFS", 12: "FIVE", 14: "THREES", 7: "FIVE"}
OCC = sorted(LAY)
w = mw(38200, 46700); sw = [e for e in mev if e[0] == "swap"]
kr = []
for h in w:
    if h["place"] == 0 and h["rh"] not in kr: kr.append(h["rh"])
say(len(sw) == 4 and all(e[1] % 384 == 0 for e in sw) and w and all(h["src"] == OCC[(OCC.index(h["place"]) - h["sh"]) % 9] and h["rh"] == LAY[h["src"]] for h in w) and len(kr) >= 4,
    "38.2-46.7 s, SWAP every bar: the discs move on 4 times, each on a bar line; every hit is the disc that started that many drums back; the kick plays %s in turn" % ", ".join(kr))
home = [e[1] for e in mev if e[0] == "home"]; lift = [e for e in mev if e[0] == "lift"]
after = [h for h in mh if home and h["t"] > home[0]]
say(home and after and all(h["src"] == h["place"] and h["sh"] == 0 for h in after), "the top row's HOME: from then on all %d hits are each drum's own disc again" % len(after))
gap = [h for h in mh if len(lift) == 2 and h["place"] == 0 and lift[0][1] <= h["t"] < lift[1][1]]
say(len(lift) == 2 and not gap and (lift[1][1] - lift[0][1]) >= 384 and [h for h in mh if h["place"] == 0 and h["t"] >= lift[1][1]],
    "the kick's key: its disc is off the drum for %d ticks and no kick sounds; set down, it plays again" % (lift[1][1] - lift[0][1] if len(lift) == 2 else 0))
ch = [e[1] for e in mev if e[0] == "choke" and e[1] < FILM]
say(ch and all([h for h in mh if h["t"] == t and h["snd"] in ("HH", "OH")] for t in ch), "the open hat is a held note: shut %d times in the film, each at the tick of a hat's hit or its own next one" % len(ch))
say(len([e for e in mev if e[0] == "hand"]) == 3, "the top row: the tom played by hand 3 times")

# ---------------------------------------------------------------- PRESETS (from 53.5 s, one step a turn)
def base(h): return 60 if h["g"] else 80 + weight(h["pos"]) * 30
def pre(a, b): return [h for h in mw(a, b) if not h["g"]]
w = pre(53800, 55900)
say(w and all(h["vel"] == base(h) * 5 // 8 for h in w), "PRESET SOFT: all %d hits five eighths as hard (%s)" % (len(w), sorted({h["vel"] for h in w})))
w = pre(56300, 58400)
say(w and all(h["vel"] == weight(h["pos"]) * 50 + 5 for h in w) and min(h["vel"] for h in w) < 110 and max(h["vel"] for h in w) == 255,
    "PRESET HEAVY: all %d hits by the place's weight, 55 to 255 (%s)" % (len(w), sorted({h["vel"] for h in w})))
w = mw(58800, 60900); odd = [h for h in w if h["pos"] & 1]
say(odd and all((h["t"] - h["pos"] * 24) % 384 == (8 if h["pos"] & 1 else 0) for h in w),
    "PRESET SHUFFLE at SWING 0: all %d hits on odd sixteenths a triplet's swing (8 ticks) late, the %d others on time" % (len(odd), len(w) - len(odd)))
w = pre(61300, 63400)
say(w and all(abs(h["vel"] - base(h)) <= 30 for h in w) and len({h["vel"] - base(h) for h in w}) > 5,
    "PRESET LOOSE: all %d hits within 30 of MILL's, %d different nudges" % (len(w), len({h["vel"] - base(h) for h in w})))
w = pre(63800, 72000)
say(w and all(h["vel"] == base(h) for h in w), "PRESET MILL again (the approved), SEQ on or off: all %d hits as before" % len(w))

# ---------------------------------------------------------------- SEQ: THE MILLER (TRACK 4, EVERY half a bar, FORCE 6, ROLL 3; off at 72 s)
OCCM = [0, 2, 4, 6, 7, 8, 10, 12, 14]
seq_ok = len(mill) >= 6 and mill[0]["place"] == 4 and all(m["t"] % 192 == 0 and m["vel"] == 100 + 6 * 19 for m in mill)
seq_ok &= all(b["t"] - a["t"] == 192 and b["place"] == OCCM[(OCCM.index(a["place"]) + 1) % len(OCCM)] for a, b in zip(mill, mill[1:]))
ROLL = lambda m: [(m["place"], 12, 160), (m["place"], 24, 120), (m["place"], 36, 90)]
got = lambda m: [(r["place"], r["t"] - m["t"], r["vel"]) for r in roll if m["t"] < r["t"] < m["t"] + 192]
rl = all(got(m) == ROLL(m) for m in mill[:-1]) and mill and got(mill[-1]) == ROLL(mill[-1])[:len(got(mill[-1]))]   # (SEQ off cuts the last roll short)
off = T(72000)
say(seq_ok and rl and all(T(64300) <= m["t"] < off for m in mill) and all(T(64300) <= r["t"] < off + 4 for r in roll),
    "SEQ, THE MILLER: %d pushes from track 5 round the drums in order (%s ...), every half bar on its line, each at 214 and followed by a roll of 3 on thirty-seconds (160, 120, 90); none after SEQ is tapped off"
    % (len(mill), " ".join(str(m["place"] + 1) for m in mill[:10])))

# ---------------------------------------------------------------- ALGORITHM
say([n for n, _ in lay] == [1, 1, 2, 3, 4, 5], "ALGORITHM: FIRST BEAT at the start, then one step a turn: FIRST BEAT, BARE, CLATTER, TAKING TURNS, BROKEN BEAT (%s)" % [n for n, _ in lay])
tt = lay[4][1] if len(lay) > 4 else 0; bb = lay[5][1] if len(lay) > 5 else 0
TT = {0: ("KI", "FOUR", 15), 2: ("SN", "BACK", 3), 4: ("CL", "BACK", 12), 6: ("HH", "EIGHTHS", 5), 8: ("OH", "OFFS", 10), 10: ("HH", "SIXTEENS", 8), 12: ("TM", "FIVE", 8), 14: ("BL", "CLAVE", 1)}
w = [h for h in mh if tt < h["t"] < bb]
say(w and all(h["place"] in TT and (h["snd"], h["rh"]) == TT[h["place"]][:2] and TT[h["place"]][2] >> h["q"] & 1 and h["pos"] in on(h["rh"]) for h in w) and len({h["place"] for h in w}) >= 5,
    "TAKING TURNS: all %d hits are its tracks' sounds and discs, each in its part of the great wheel's turn (%d tracks heard)" % (len(w), len({h["place"] for h in w})))
BB = {0: ("KI", "THREES"), 3: ("SN", "BACK"), 6: ("HH", "SIXTEENS"), 8: ("OH", "OFFS"), 10: ("CL", "CLAVE"), 13: ("TM", "FIVE")}
w = [h for h in mh if bb < h["t"] < T(79000)]
say(w and all(h["place"] in BB and (h["snd"], h["rh"]) == BB[h["place"]] for h in w) and {h["pos"] for h in w if h["place"] == 0} == on("THREES"),
    "BROKEN BEAT: all %d hits are its tracks' sounds and discs, the kick in threes (%s)" % (len(w), sorted({h["pos"] for h in w if h["place"] == 0})))
print("ALL PASS" if ok_all else "SOMETHING FAILED")
sys.exit(0 if ok_all else 1)
