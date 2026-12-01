#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# GLOW CAPS version 3 (firmware/machines/glowcaps.c: the holding game, for MM_API 2), as if loaded into the first
# ledge's slot. The machine says what happens on the host ("glow caps: ..."); GCPLAY lets it hold its own caps and
# GCMODE sets its mode (tests/run_arcave.sh).
#   by hand (tests/scripts/glowcaps.txt): a key a quarter of a second late still drinks the light full; REC's question
#   lets the held note go and PLAY holds it anew for the key still down; a cap held on in the dark falls asleep; KNOB 1,
#   a top key, FX and drinking itself each reach the tune as a nudge; the first eight lights cost nothing, the next
#   five a heart each; nothing is left held after the game
#   nobody playing: the game ends by itself in every mode, PEBBLE after thirteen lights, ROCK and CRYSTAL far sooner
#   every cap held exactly while its light pours, 75 s: no heart lost in any mode, the new things come (two at a time,
#   together, a long one, quick drops, a wandering light carried), ROCK is worth more than PEBBLE and CRYSTAL more
#   than ROCK, and the synth drops no note
#   every cap held for the second half of its light only (PEBBLE): no heart lost, about half the points
#   every cap held and never let go: asleep; in CRYSTAL that takes the hearts, in PEBBLE it does not
#   the modes for real: a PEBBLE game worth five tickets (160 points) opens ROCK and CRYSTAL, KNOB 1 chooses them and
#   c->mode reaches the game (ROCK and CRYSTAL are over sooner with nobody playing), a best for each
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
say() { echo "glow_test: $1"; exit 1; }
run() { # run NAME SCRIPT [settings]
    n=$1; sc=$2; shift 2
    env MOD=1 MZ=1 AS=$n "$@" tests/run_arcave.sh $sc 4 3 > build/host/$n.log 2>&1 || echo "FAILED" >> build/host/$n.log
}
run glowhand glowcaps &
for m in 0 1 2; do run glownone$m glowplay GCMODE=$m & run glowfull$m glowplay GCMODE=$m GCPLAY=1 & done
run glowlate glowplay GCMODE=0 GCPLAY=2 &
run glowstuck0 glowplay GCMODE=0 GCPLAY=3 & run glowstuck2 glowplay GCMODE=2 GCPLAY=3 &
run glowmodes glowmodes TSCORE=160 &
wait
for f in glowhand glownone0 glownone1 glownone2 glowfull0 glowfull1 glowfull2 glowlate glowstuck0 glowstuck2 glowmodes; do
    grep -q '^sound' build/host/$f.log && ! grep -q '^FAILED' build/host/$f.log || say "$f did not run"
done
pts() { grep 'ran dry' build/host/$1.log | tail -1 | sed 's/.*, \([0-9]*\) points.*/\1/'; }
over() { grep 'machine 3: game over' build/host/$1.log | head -1 | awk '{print $1}'; }
# ---- by hand
L=build/host/glowhand.log
grep -q 'light on cap 8 ran dry, 16 sixteenths of it drunk (full)' $L || say "a key a quarter of a second late did not drink the first light full"
awk '/let go by the firmware \(the game is held\)/ { w = 1; next } w && /machine: note 67 held \(handle [0-9]+, wave 17\)/ { ok = 1 } w && /ran dry/ { w = 0 } END { exit !ok }' $L || say "after REC's question the key still down did not hold its note anew"
grep -q 'cap 9 fell asleep' $L || say "a cap held on in the dark did not fall asleep"
grep -q 'nudge 1 up (level 44)' $L || say "KNOB 1 did not lean on the bass"
grep -q 'nudge 7 up (level 70)' $L || say "a top key did not scatter glints"
grep -q 'nudge 6 up (level 30)' $L || say "FX did not rest the drums"
grep -q 'nudge 5 up' $L || say "drinking did not open the tune"
grep -q 'wave 1)' $L || say "no cap hummed in the dark"
[ "$(grep -c 'drunk (free)' $L)" = 5 ] && [ "$(grep -c 'drunk (a heart)' $L)" = 5 ] || say "the first eight lights should cost nothing and the next five a heart each"
grep -q 'machine 3: game over in PEBBLE with 25, bests 25 0 0' $L || say "the game by hand should end with 25 points"
for f in glowhand glowstuck2; do   # every note held is let go, by the machine or by the firmware, and never twice
    awk '/machine: note [0-9]+ held \(handle/ { h = $8; sub(",", "", h); alive[h] = 1; n++ }
         /let go by the firmware/ { for (k in alive) delete alive[k] }
         /machine: handle [0-9]+ let go/ { if (!alive[$5]) bad = 1; delete alive[$5] }
         END { for (k in alive) left++; exit !(n && !bad && !left) }' build/host/$f.log || say "$f: a note was left held, or let go twice"
done
# ---- nobody playing
[ "$(grep -c 'ran dry' build/host/glownone0.log)" = 13 ] || say "PEBBLE with nobody playing should end after thirteen lights"
o0=$(over glownone0); o1=$(over glownone1); o2=$(over glownone2)
[ -n "$o0" ] && [ -n "$o1" ] && [ -n "$o2" ] || say "a game with nobody playing did not end ($o0 $o1 $o2)"
[ "$o0" -gt 25000 ] && [ "$o1" -lt 15000 ] && [ "$o2" -lt "$o1" ] || say "nobody playing: PEBBLE should last longest, then ROCK, then CRYSTAL ($o0 $o1 $o2 ms)"
grep -q 'machine: note' build/host/glownone0.log && say "a note was held with nobody playing"
# ---- held exactly
p0=$(pts glowfull0); p1=$(pts glowfull1); p2=$(pts glowfull2)
for m in 0 1 2; do
    [ -z "$(over glowfull$m)" ] || say "mode $m: a game played exactly was over"
    grep -q 'drunk (a heart)' build/host/glowfull$m.log && say "mode $m: a heart lost though every cap was held"
    grep -q 'synth: 0 notes dropped' build/host/glowfull$m.log || say "mode $m: the synth dropped notes"
    grep -q 'the light carried' build/host/glowfull$m.log || say "mode $m: no wandering light was carried"
done
[ "$p0" -ge 400 ] && [ "$p1" -gt $((p0 * 2)) ] && [ "$p2" -gt $((p1 * 3 / 2)) ] || say "75 s played exactly: PEBBLE $p0, ROCK $p1, CRYSTAL $p2 points (each should be worth clearly more)"
for x in 01 02 04 08 10 20; do grep -q "new 0x$x" build/host/glowfull0.log || say "PEBBLE: the new thing 0x$x never came"; done
[ "$(grep -c 'glow caps: light [0-9]* for' build/host/glowfull1.log)" -gt $(( $(grep -c 'glow caps: light [0-9]* for' build/host/glowfull0.log) * 3 / 2 )) ] || say "ROCK should send clearly more lights than PEBBLE"
# ---- late, and stuck
pl=$(pts glowlate)
[ -z "$(over glowlate)" ] && ! grep -q 'drunk (a heart)' build/host/glowlate.log || say "PEBBLE: holding only the second half of each light cost a heart"
[ "$pl" -gt $((p0 * 3 / 10)) ] && [ "$pl" -lt $((p0 * 8 / 10)) ] || say "PEBBLE: the second half of each light should be about half the points ($pl of $p0)"
grep -q 'fell asleep' build/host/glowstuck0.log && grep -q 'fell asleep' build/host/glowstuck2.log || say "a cap never let go did not fall asleep"
s2=$(over glowstuck2); s0=$(over glowstuck0)
[ -n "$s2" ] && [ "$s2" -lt 12000 ] || say "CRYSTAL: caps asleep in the hand should take the hearts ($s2)"
[ -z "$s0" ] || [ "$s0" -gt 20000 ] || say "PEBBLE: caps asleep in the hand took hearts ($s0)"
# ---- the modes for real
L=build/host/glowmodes.log
grep -q 'machine 3: game over in PEBBLE with 160, bests 160 0 0, ROCK and CRYSTAL open' $L || say "160 points in PEBBLE (five tickets) did not open ROCK and CRYSTAL"
grep -q 'machine 3: mode ROCK (open)' $L && grep -q 'machine 3: mode CRYSTAL (open)' $L || say "KNOB 1 did not choose ROCK, then CRYSTAL"
grep -q 'machine 3: game over in ROCK with 160, bests 160 160 0' $L || say "no game in ROCK, or its best not kept"
grep -q 'machine 3: game over in CRYSTAL with 160, bests 160 160 160' $L || say "no game in CRYSTAL, or its best not kept"
awk '/game over in PEBBLE/ { p = $1 } /mode ROCK/ { r0 = $1 } /game over in ROCK/ { r = $1 - r0 } END { exit !(p > 25000 && r < 12000) }' $L || say "the game in ROCK should be over far sooner than PEBBLE's (c->mode)"
echo "glow_test: passed (75 s held exactly: PEBBLE $p0, ROCK $p1, CRYSTAL $p2 points; late $pl; nobody: over after $o0, $o1, $o2 ms)"
