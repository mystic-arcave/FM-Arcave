#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# SERPENTINE (firmware/machines/serpentine.c, machine 17), loaded into the first ledge's slot. Read from the game's own
# lines in the log ("serpentine: ..."), not from the pictures:
#   the controls: each of the three left knobs turns Rock up and down, each of the four right knobs left and right,
#   the four keys at each end of the keyboard the same; ALGORITHM turns no jukebox in a game; the steering keys lit;
#   a held game goes on after a count-in
#   the song knobs on the card (slowest first) and the four power-ups: each pulses its own button on the beat once
#   gathered, is used by that button and by no other, RELEASE refused while the line is too short
#   ROCK's walls: four hearts, the game over, one ticket
#   a firmware that does not read MMF_SONG (0.31): the jukebox turned by ALGORITHM in a game is put back, Rock turns
#   a song played to its end: three verses, ROCK and CRYSTAL open, kept in the save and there on the next start
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
say() { echo "serp_test: $1"; exit 1; }
run() { n=$1; shift; env MOD=1 MSN=1 "$@" tests/run_arcave.sh "$n" 4 3 > "build/host/$n.log" 2>&1 || say "$n did not build or run"; L="build/host/$n.log"; }
turns() { grep 'serpentine: turns' "$L" | sed 's/.*turns \([a-z]*\) at.*/\1/' | tr '\n' ' '; }

run serpentine
grep -q 'serpentine: tune 4, PEBBLE, 15 notes a verse of 64 steps, a cell every 48 ticks' $L || say "the first game was not OPAL TIDE (the slowest song) in PEBBLE"
[ "$(turns)" = "up left down right up left down right up left down right up left down right up " ] || say "the controls: wanted up left down right four times (knobs, then keys), then up after the held game; got: $(turns)"
grep -q 'jukebox:' $L && say "a knob turned the jukebox during a game"
grep -q 'its song put back' $L && say "the game had to put its song back, on a firmware that reads MMF_SONG"
grep -q '^ *25500 ms  lights: .*keys lit 7800017' $L || say "the four keys at each end were not lit in the game"
grep -q '^ *900 ms  lights: .*keys lit 0000000' $L || say "keys lit bright on the card"
grep -q 'serpentine: held for [0-9]* ticks, on again in [0-9]*$' $L || say "REC's question did not hold the game"
grep -q 'serpentine: .* used' $L && say "a button with no power-up in it used one"
grep -q '^ *38[0-9]* ms  serpentine: turns up' $L || say "no turn after the held game went on"

run serppower SNPLAY=2 SNMODE=1
grep -q 'serpentine: tune 3, ROCK, 42 notes a verse of 128 steps, a cell every 48 ticks' $L || say "SELECT, PRESETS and ALGORITHM on the card did not each turn the song one on (to MYCELIUM NIGHTS)"
grep -q 'jukebox:' $L && say "the song knobs on the card went the jukebox's way (its banner)"
for p in "ECHO FX 1 0 0 0" "HALF.TIME SEL 0 1 0 0" "RELEASE ENV 0 0 1 0" "SWEEP LFO 0 0 1 1"; do
    set -- $p
    t=$(grep "serpentine: $1 gathered, the $2 button pulses" $L | head -1 | sed 's/^ *\([0-9]*\) ms.*/\1/')
    [ -n "$t" ] || say "$1 was never gathered"
    awk -v t="$t" -v want="lights FX $3 SEL $4 ENV $5 LFO $6" '$1 + 0 >= t && $1 + 0 < t + 700 && index($0, want) { f = 1 } END { exit !f }' $L || say "$2 did not light within a beat of $1 being gathered"
    awk -v t="$t" -v b="$2" '$1 + 0 >= t + 700 && $1 + 0 < t + 1400 && $0 ~ "lights" { split($0, w, b " "); if (substr(w[2], 1, 1) == "0") f = 1 } END { exit !f }' $L || say "$2 did not go dark again within the next beat: it does not pulse"
    grep -q "serpentine: $1 used ($2)" $L || say "the $2 button did not use $1"
done
[ "$(grep -c 'serpentine: .* used' $L)" = 4 ] || say "wanted four power-ups used, one a button: $(grep -c 'serpentine: .* used' $L)"
[ "$(grep 'serpentine: RELEASE used' $L | sed 's/^ *\([0-9]*\) ms.*/\1/')" -gt 79000 ] || say "RELEASE was used on a line too short to halve"
grep -q 'serpentine: RELEASE used (ENV), the line halved' $L || say "RELEASE did not halve the line"

run serpwall SNMODE=1
[ "$(grep -c 'serpentine: rolled into the wall' $L)" = 4 ] || say "ROCK: wanted four hearts lost on the wall"
grep -q 'serpentine: over, no hearts left, 0 verses, 0 notes, 0 points, level 1$' $L || say "the game did not end with the fourth heart (or said NEW BEST for nothing)"
grep -q 'tickets: 1 paid out' $L || say "a game with no notes did not pay its one ticket"
[ "$(grep -c 'serpentine: tune 4, ROCK' $L)" = 2 ] || say "PLAY on the card after the game did not start another"

run serpold NOSONG=1
grep -q '^ *9[0-9][0-9] ms  jukebox: track' $L || say "0.31's ALGORITHM did not turn the jukebox on the card"
T=$(grep 'serpentine: tune' $L | sed 's/.*tune \([0-9]\).*/\1/')
[ -n "$T" ] && [ "$T" != 4 ] || say "the game was not the song the jukebox was turned to"
grep -q '^ *9001 ms  serpentine: its song put back' $L || say "the song was not put back when ALGORITHM turned the jukebox in the game"
# (the second turn brings the jukebox's own count back to the game's song: nothing to put back)
[ "$(turns)" = "up right down " ] || say "0.31: ALGORITHM did not turn Rock up, then down: $(turns)"
[ "$(grep -c 'serpentine: tune' $L)" = 1 ] || say "the game started again"

S="$PWD/build/host/serpclear.sav"; rm -f "$S"
run serpclear SNPLAY=1 SAVEOUT="$S"
[ "$(grep -c 'serpentine: verse [123] gathered' $L)" = 3 ] || say "the game did not gather three verses by itself"
grep -q 'serpentine: over, the song complete, 3 verses, 45 notes, [0-9]* points, level 7, a new best' $L || say "three verses did not end the game as complete"
grep -q 'tickets: 23 paid out' $L || say "45 notes, three verses and the song in PEBBLE: 1 + 7 + 12 + 3 tickets"
run serpkept SAVEIN="$S"
grep -q 'serpentine: kept for tune 4: PEBBLE 7, ROCK 0, CRYSTAL 0; 3 modes open' $L || say "the three verses, or ROCK and CRYSTAL open, were not in the save"
grep -q 'serpentine: tune 4, ROCK, 18 notes' $L || say "KNOB 1 on the card did not choose ROCK"
echo "serp_test: passed"
