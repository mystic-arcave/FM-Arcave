#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# SLING BELLS (firmware/machines/slingbells.c, machine 18, MM_API 3), as if loaded into the first ledge's slot
# (MOD=1 MSB=1). The machine says what happens on the host ("sling bells: ..."); SBPLAY=1 lets it aim for itself (it
# tries every pull on a copy of the reef and lets go of the best), SBPLAY=2 lets go straight up every time so that
# nobody is ever woken, SBMODE sets its mode (tests/run_arcave.sh).
#   by hand (tests/scripts/slingbells.txt): KNOB 1-4 drag Rock back and forth, SELECT up and PRESETS down, ALGORITHM
#   is the jukebox's and does not move him; a key lets go with its own note held and its own colour; under way a key
#   is a hop and a knob spins him; that sling wakes both sleepers of the first reef; REC's question; a sling that wakes
#   nobody costs nothing twice in PEBBLE, then a heart each; the game ends with the hearts; no note is left held
#   aiming for itself: every reef woken in every mode, ROCK worth more than PEBBLE and CRYSTAL more than ROCK, nothing
#   ever lying inside anything else or outside the water, and the synth drops no note
#   never waking anybody: the game ends in every mode, PEBBLE last, CRYSTAL first, with no points
#   the modes for real: a PEBBLE game worth five tickets (320 points) opens ROCK and CRYSTAL, KNOB 1 chooses them, the
#   mode reaches the game (hearts and free misses), a best for each
#   the wide picture (WIDE=160): the game by hand is the same game, its middle the same picture
#   its own cabinet in the cave: lit and moving, dark and still before the mending, the plain one on 0.31 (NOSONG=1)
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
say() { echo "sling_test: $1"; exit 1; }
run() { # run NAME SCRIPT [settings]
    n=$1; sc=$2; shift 2
    env MOD=1 MSB=1 MZ=1 AS=$n "$@" tests/run_arcave.sh $sc 4 3 > build/host/$n.log 2>&1 || echo "FAILED" >> build/host/$n.log
}
run slinghand slingbells &
run slingwide slingbells WIDE=160 &
for m in 0 1 2; do run slingnone$m slingplay SBMODE=$m SBPLAY=2 & run slingfull$m slingplay SBMODE=$m SBPLAY=1 & done
run slingmodes slingmodes TSCORE=320 SBPLAY=2 &
wait
ALL="slinghand slingwide slingnone0 slingnone1 slingnone2 slingfull0 slingfull1 slingfull2 slingmodes"
for f in $ALL; do
    grep -q '^sound' build/host/$f.log && ! grep -q '^FAILED' build/host/$f.log || say "$f did not run"
    grep -q 'sling bells: WRONG' build/host/$f.log && say "$f: $(grep 'sling bells: WRONG' build/host/$f.log | head -1)"
    grep -q 'synth: 0 notes dropped' build/host/$f.log || say "$f: the synth dropped notes"
done
over() { grep 'machine 3: game over' build/host/$1.log | head -1 | awk '{print $1}'; }
pts() { grep 'machine 3: game over' build/host/$1.log | head -1 | sed 's/.* with \([0-9]*\),.*/\1/'; }
# ---- by hand
L=build/host/slinghand.log
grep -q 'sling bells: PEBBLE, 6 reefs, 5 hearts; reef 1: 2 sleepers' $L || say "the game by hand did not start in PEBBLE with six reefs and five hearts"
awk '/sling bells: pulled to/ { n++; p[n] = $NF } END { exit !(n >= 4 && p[1] == "-84,36" && p[2] == "-102,36" && p[3] == "-102,24" && p[4] == "-102,60") }' $L \
    || say "KNOB 1 and KNOB 4 should drag Rock back from -60,36 (6 a click), SELECT up, PRESETS down: $(grep 'pulled to' $L | head -4 | awk '{print $NF}' | tr '\n' ' ')"
grep -q 'jukebox: track 1' $L || say "ALGORITHM did not turn the jukebox"
[ "$(awk '/jukebox: track 1/ { w = 1; next } w && /pulled to/ { n++ } w && /let go/ { exit } END { print n + 0 }' $L)" = 0 ] || say "ALGORITHM moved Rock"
grep -q 'sling bells: let go, pulled -26,15, speed 240,-142, key 12 (colour 1)' $L || say "key 12 did not let Rock go as he was pulled, in its own colour"
awk '/machine: note 74 held \(handle [0-9]+, wave 17\)/ { h = 1 } h && /sling bells: let go/ { ok = 1 } END { exit !ok }' $L || say "letting go did not hold the key's own note"
grep -q 'sling bells: a hop at .* (1 left)' $L || say "a key under way was not a hop (PEBBLE has two)"
grep -q 'sling bells: spun 5 (25 left)' $L || say "KNOB 2 under way did not spin him (PEBBLE has thirty clicks)"
grep -q 'sling bells: reef 1 awake in 1 sling (2 sleepers), 91 points, 5 hearts' $L || say "the first sling by hand should wake both sleepers of the first reef, for 91 points"
grep -q 'its own colour' $L || say "no sleeper was woken in its own colour"
[ "$(grep -c 'nobody woken, free' $L)" = 2 ] && [ "$(grep -c 'nobody woken, a heart' $L)" = 5 ] || say "PEBBLE: two slings that wake nobody should cost nothing and the next five a heart each"
grep -q 'machine 3: game over in PEBBLE with 91, bests 91 0 0' $L || say "the game by hand should end with 91 points"
grep -q 'tickets: 2 paid out' $L || say "91 points should pay two tickets"
awk '/machine: note [0-9]+ held \(handle/ { h = $8; sub(",", "", h); alive[h] = 1; n++ }
     /let go by the firmware/ { for (k in alive) delete alive[k] }
     /machine: handle [0-9]+ let go/ { if (!alive[$5]) bad = 1; delete alive[$5] }
     END { for (k in alive) left++; exit !(n && !bad && !left) }' $L || say "a note was left held, or let go twice"
grep -q "wide check: .* the same at margin 0 and 160" build/host/slingwide.log || say "the wide picture is not the same game ($(grep 'wide check' build/host/slingwide.log | head -1))"
# ---- aiming for itself
for m in 0 1 2; do
    L=build/host/slingfull$m.log
    grep -q 'sling bells: every reef awake' $L || say "mode $m: aiming for itself did not wake every reef ($(grep -c 'reef [0-9] awake' $L) woken)"
    [ "$(grep -c 'reef [0-9] awake' $L)" = "$( [ $m = 0 ] && echo 6 || echo 8 )" ] || say "mode $m: the wrong number of reefs"
    grep -q 'Rock off bell' $L || say "mode $m: Rock never bounced off a bell"
    grep -q 'woken by a stone or its perch gone' $L || say "mode $m: no sleeper was woken by a stone knocked over"
done
p0=$(pts slingfull0); p1=$(pts slingfull1); p2=$(pts slingfull2)
[ "$p0" -ge 500 ] && [ "$p1" -gt $((p0 * 3 / 2)) ] && [ "$p2" -gt $((p1 * 5 / 4)) ] || say "aiming for itself: PEBBLE $p0, ROCK $p1, CRYSTAL $p2 points (each should be worth clearly more)"
grep -q 'in 1 sling (.*hearts' build/host/slingfull0.log || say "PEBBLE: no reef woken with one sling"
# ---- never waking anybody
o0=$(over slingnone0); o1=$(over slingnone1); o2=$(over slingnone2)
[ -n "$o0" ] && [ -n "$o1" ] && [ -n "$o2" ] || say "a game that wakes nobody did not end ($o0 $o1 $o2)"
[ "$o2" -lt "$o1" ] && [ "$o1" -lt "$o0" ] || say "waking nobody: PEBBLE should last longest, then ROCK, then CRYSTAL ($o0 $o1 $o2 ms)"
for m in 0 1 2; do
    [ "$(pts slingnone$m)" = 0 ] || say "mode $m: points for waking nobody"
    [ "$(grep -c 'nobody woken, free' build/host/slingnone$m.log)" = $((2 - m)) ] || say "mode $m: the wrong number of free misses"
    [ "$(grep -c 'nobody woken, a heart' build/host/slingnone$m.log)" = $((5 - m)) ] || say "mode $m: the wrong number of hearts"
done
# ---- the modes for real
L=build/host/slingmodes.log
grep -q 'machine 3: game over in PEBBLE with 320, bests 320 0 0, ROCK and CRYSTAL open' $L || say "320 points in PEBBLE (five tickets) did not open ROCK and CRYSTAL"
grep -q 'machine 3: mode ROCK (open)' $L && grep -q 'machine 3: mode CRYSTAL (open)' $L || say "KNOB 1 did not choose ROCK, then CRYSTAL"
grep -q 'machine 3: game over in ROCK with 320, bests 320 320 0' $L || say "no game in ROCK, or its best not kept"
grep -q 'machine 3: game over in CRYSTAL with 320, bests 320 320 320' $L || say "no game in CRYSTAL, or its best not kept"
grep -q 'sling bells: ROCK, 8 reefs, 4 hearts' $L && grep -q 'sling bells: CRYSTAL, 8 reefs, 3 hearts' $L || say "the mode chosen did not reach the game"
# ---- its own cabinet in the cave (MMF_CAB): drawn by the machine, lit and dark; a firmware without the bit (0.31,
#      NOSONG=1) stands it in the plain one, and the two are not the same picture
env MOD=1 MSB=1 AT=722,316 AS=slingcab tests/run_arcave.sh slingcab 4 9 > build/host/slingcab.log 2>&1 || say "slingcab did not build or run"
grep -q 'cave: SLING BELLS draws its own cabinet (lit)' build/host/slingcab.log || say "the cave did not have SLING BELLS draw its own cabinet"
env MOD=1 MSB=1 AT=722,316 AS=slingcabdark tests/run_arcave.sh slingcab 3 9 > build/host/slingcabdark.log 2>&1 || say "slingcab (dark) did not build or run"
grep -q 'cave: SLING BELLS draws its own cabinet (dark)' build/host/slingcabdark.log || say "before the mending the cabinet was not drawn dark"
env MOD=1 MSB=1 NOSONG=1 AT=722,316 AS=slingcabold tests/run_arcave.sh slingcab 4 9 > build/host/slingcabold.log 2>&1 || say "slingcab (0.31) did not build or run"
grep -q 'draws its own cabinet' build/host/slingcabold.log && say "a firmware that does not read MMF_CAB had the machine draw its cabinet"
cmp -s build/host/slingcab-2400.ppm build/host/slingcabold-2400.ppm && say "its own cabinet and the plain one are the same picture"
# (only the cabinet's own patch of the screen, x 116-165 and y 120-185: the cave round it moves either way)
cabpatch() { python3 -c 'import sys
d = open(sys.argv[1], "rb").read(); i = d.index(b"\n") + 1; w = int(d[:i].split()[1]); p = d[i:]
sys.stdout.write(b"".join(p[(y * w + 116) * 3:(y * w + 166) * 3] for y in range(120, 186)).hex())' "$1" | cksum; }
[ "$(cabpatch build/host/slingcab-2400.ppm)" = "$(cabpatch build/host/slingcab-3000.ppm)" ] && say "the lit cabinet does not move"
[ "$(cabpatch build/host/slingcabdark-2400.ppm)" = "$(cabpatch build/host/slingcabdark-3000.ppm)" ] || say "the dark cabinet moves"
echo "sling_test: passed (aiming for itself: PEBBLE $p0, ROCK $p1, CRYSTAL $p2 points; waking nobody: over after $o0, $o1, $o2 ms)"
