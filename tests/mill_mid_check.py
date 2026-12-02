# SPDX-License-Identifier: GPL-3.0-only
"""THE DRUM MILL (firmware/instruments/mill.c) with its settings moved under it: tests/scripts/millmid.txt played with the
mill loaded into THE GEODE's place (INS=2 INSID=23), its "RH MILL" lines held to what must stay true.
   python3 tests/mill_mid_check.py build/host/millmid.log   -> PASS / FAIL lines; exits 1 if anything failed
 - every line of the clock (a sixteenth at SELECT 1) sounds exactly once on each track that is down and has a peg
   there, while SWING is thrown between 0 and 8 every 173 ms, SELECT moves and the PRESETS (SHUFFLE among them) turn;
   no line twice, none left out (a stretch is a run at one speed; the lines checked are those inside it)
 - where the speed changes ("RH MILL speed"), the first hit at the new speed is its first line after the change
 - a FILL is over at its bar's end, and at once if the clock goes back (a MIDI Start): no ghost peg after it
 - a topic of the firmware's (LFO: SWINGS) played on the mill's lesson scene keeps that scene's own cogs (its kick on key
   5 plays, though the player had key 5's cog lifted) until the topic ends; then the player's lifted cog is back"""
import sys

ok_all = True


def say(ok, text):
    global ok_all
    ok_all &= bool(ok)
    print(("PASS  " if ok else "FAIL  ") + text)


RM = dict(FOUR=0x1111, BACK=0x1010, OFFS=0x4444, EIGHTHS=0x5555, SIXTEENS=0xFFFF, THREES=0x4949, FIVE=0x1249, CLAVE=0x1449)
rows = [l.rstrip("\n") for l in open(sys.argv[1] if len(sys.argv) > 1 else "build/host/millmid.log", errors="replace")]
ev, ms = [], 0                                    # (kind, fields, ms of the last timed line before it, epoch)
epoch, last_t = 0, None
for r in rows:
    w = r.split()
    if len(w) > 2 and w[1] == "ms" and w[0].isdigit(): ms = int(w[0])
    if r.startswith("RH MILL "):
        if w[2] == "hit":
            h = dict(place=int(w[4]), snd=w[6], rh=w[8], pos=int(w[12]), t=int(w[14]), g=int(w[22]), per=int(w[24]) if len(w) > 24 else 24)
            if last_t is not None and h["t"] < last_t - 1000: epoch += 1      # (the clock went back)
            last_t = h["t"]; h["ep"] = epoch; h["ms"] = ms
            ev.append(("hit", h))
        else:
            ev.append((w[2], dict(w=w, ms=ms, ep=epoch)))
    elif "topic: " in r: ev.append(("topic", dict(w=w, ms=ms, ep=epoch)))
hits = [e[1] for e in ev if e[0] == "hit"]
say(hits, "the log has the mill's lines (%d hits)" % len(hits))
idx = lambda kind: [i for i, e in enumerate(ev) if e[0] == kind]
lay3 = [i for i, e in enumerate(ev) if e[0] == "layout" and e[1]["w"][3] == "3"]
lift = [i for i, e in enumerate(ev) if e[0] == "lift"]
say(lay3 and lift, "the layout CLATTER is up, and key 5's cog is lifted later")
a, b = (lay3[0], lift[0]) if lay3 and lift else (0, 0)
W = [e[1] for e in ev[a:b] if e[0] == "hit"]                      # CLATTER played, everything moving under it
speeds = [e[1] for e in ev[a:b] if e[0] == "speed"]

# the tracks of CLATTER that are down with TURNS standing still (PLAYS ALWAYS, FIRST HALF, 1ST AND 3RD, NOT THE END)
DOWN = {0: "THREES", 1: "FIVE", 3: "OFFS", 4: "SIXTEENS", 9: "THREES"}
# stretches: runs of the hat on key 5 (every peg up) at one speed in one epoch
st, cur = [], None
for h in W:
    if h["place"] != 4: continue
    k = (h["ep"], h["per"])
    if cur and cur["k"] == k: cur["last"] = h["t"] // h["per"]
    else: cur = dict(k=k, first=h["t"] // h["per"], last=h["t"] // h["per"]); st.append(cur)
bad, n_lines, n_hits = [], 0, 0
for s in st:
    ep, per = s["k"]
    for p, rh in DOWN.items():
        cnt = {}
        for h in W:
            if h["place"] == p and h["ep"] == ep and h["per"] == per and not h["g"] and s["first"] <= h["t"] // per <= s["last"]:
                cnt[h["t"] // per] = cnt.get(h["t"] // per, 0) + 1
        for L in range(s["first"], s["last"] + 1):
            want = (RM[rh] >> (L & 15)) & 1
            n_lines += want; n_hits += cnt.get(L, 0)
            if cnt.get(L, 0) != want: bad.append((p + 1, per, L, cnt.get(L, 0), want))
dbl = [x for x in bad if x[3] > x[4]]; miss = [x for x in bad if x[3] < x[4]]
say(len(st) >= 10 and n_lines > 600 and not bad,
    "SWING thrown 0..8 every 173 ms, SELECT and PRESETS moving: in %d stretches at one speed, %d lines owed a hit on the five tracks that are down, %d hits; doubled %d, left out %d%s"
    % (len(st), n_lines, n_hits, len(dbl), len(miss), (" (key, ticks a line, line, hits, owed: %s)" % (dbl[:3] + miss[:3])) if bad else ""))
ok_sp = bool(speeds)
for sp in speeds:
    ts, per = int(sp["w"][-1]), int(sp["w"][4])
    before = [h for h in W if h["place"] == 4 and h["ep"] == sp["ep"] and h["t"] <= ts]
    after = [h for h in W if h["place"] == 4 and h["ep"] == sp["ep"] and h["t"] > ts]
    if not before or not after or after[0]["per"] != per or after[0]["t"] - ts > per * 3 // 2 + 2: ok_sp = False
say(ok_sp, "SELECT moved %d times: each time the hat's next hit is at the new speed, on its first line after the change" % len(speeds))

# FILL, then the clock back
fill = [e[1] for e in ev if e[0] == "fill"]
gh = [h for h in hits if h["g"]]
ep_fill = fill[0]["ep"] if fill else 0
f_ok = fill and gh and all(h["ep"] == ep_fill and int(fill[0]["w"][-1]) <= h["t"] < int(fill[0]["w"][4]) for h in gh)
say(f_ok and len({h["ep"] for h in hits}) == 2,
    "a FILL, then a MIDI Start 0.4 s later (the clock back to bar one): %d ghost hits, all inside the FILL's bar before the clock went back, none after (%s)"
    % (len(gh), sorted({(h["ep"], h["t"]) for h in gh})[-3:]))

# a topic of the firmware's on the lesson's scene
top = [i for i, e in enumerate(ev) if e[0] == "topic"]
over = [i for i, e in enumerate(ev) if e[0] == "lesson"]
kick = [e[1] for e in ev[top[0]:over[0]] if e[0] == "hit" and e[1]["place"] == 4 and e[1]["snd"] == "KI"] if top and over else []
late = [e[1] for e in ev[over[0]:] if e[0] == "hit" and e[1]["place"] == 4] if over else []
say(top and over and over[0] > top[0] and ev[over[0]][1]["ms"] >= 59400 and len(kick) >= 5 and ev[over[0]][1]["w"][5] == "0010" and not late,
    "the topic LFO: SWINGS: the lesson scene's kick on key 5 plays %d times while it is up, though the player had key 5 lifted; the player's lift given back only after HOME (%s ms, lifted %s); key 5 silent after"
    % (len(kick), ev[over[0]][1]["ms"] if over else "-", ev[over[0]][1]["w"][5] if over else "-"))
print("ALL PASS" if ok_all else "SOMETHING FAILED")
sys.exit(0 if ok_all else 1)
