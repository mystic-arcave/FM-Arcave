#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# NIGHT BLOOM and the music (docs/MACHINE-MUSIC.md 6): its three modes and the player's hands on the tune.
#   PEBBLE is the game it was: every catch and every miss of two games (one played by tests/scripts/bloom.txt, one with
#     every spore caught) at the very millisecond they came before the modes (tests/bloom_pebble_*.ref, kept from 1fde805)
#   ROCK and CRYSTAL differ: their rings join sooner, a catch scores two and three times, CRYSTAL's spores come in
#     disguise (never ROCK's or PEBBLE's), a game nobody plays is over sooner, and only their wind turns a petal
#   nothing hangs: a game nobody plays ends by itself in every mode
#   the picture follows the tune: drawn on the beat alone it is another picture (and the same game)
#   the nudges arrive: each knob its own part, the keys, SEQ and LFO theirs, and all are back to nothing afterwards
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
O=build/host
tests/run_arcave.sh bloom 4 5 > $O/bloompeb.log 2>&1 &
CATCH=1 AS=bloompeb4 tests/run_arcave.sh bloom4 4 5 > $O/bloompeb4.log 2>&1 &
BMODE=1 CATCH=1 AS=bloomrock tests/run_arcave.sh bloom4 4 5 > $O/bloomrock.log 2>&1 &
BMODE=2 CATCH=1 tests/run_arcave.sh bloomcrystal 4 5 > $O/bloomcrystal.log 2>&1 &
wait
tests/run_arcave.sh bloomstill 4 5 > $O/bloomstill.log 2>&1 &
BMODE=1 AS=bloomstill1 tests/run_arcave.sh bloomstill 4 5 > $O/bloomstill1.log 2>&1 &
BMODE=2 AS=bloomstill2 tests/run_arcave.sh bloomstill 4 5 > $O/bloomstill2.log 2>&1 &
MZ=1 tests/run_arcave.sh bloomtune 4 5 > $O/bloomtune.log 2>&1 &
BDEAF=1 AS=bloomdeaf tests/run_arcave.sh bloomstill 4 5 > $O/bloomdeaf.log 2>&1 &
wait
bad=0
no() { echo "bloom_test: $*"; bad=1; }
for n in bloompeb bloompeb4 bloomrock bloomcrystal bloomstill bloomstill1 bloomstill2 bloomtune bloomdeaf; do grep -q '^sound' $O/$n.log || no "$n did not run ($O/$n.log)"; done
game() { grep 'bloom: caught\|bloom: a spore reached' "$1"; }
game $O/bloompeb.log | cmp -s - tests/bloom_pebble_played.ref || no "PEBBLE, played by bloom.txt, is not the game it was (tests/bloom_pebble_played.ref)"
game $O/bloompeb4.log | cmp -s - tests/bloom_pebble_caught.ref || no "PEBBLE, every spore caught, is not the game it was (tests/bloom_pebble_caught.ref)"
grep -q 'comes in ring' $O/bloompeb4.log $O/bloomrock.log && no "a spore in disguise outside CRYSTAL"
has() { grep -q "$2" "$O/$1.log" || no "$1: no \"$2\""; }
has bloompeb4 'ring 1 joins at 6 caught'; has bloompeb4 'ring 2 joins at 28 caught'; has bloompeb4 'ring 3 joins at 58 caught'
has bloomrock 'caught 1 on ring 0, score 2$'; has bloomrock 'ring 1 joins at 4 caught'; has bloomrock 'ring 2 joins at 14 caught'; has bloomrock 'ring 3 joins at 30 caught'
has bloomcrystal 'caught 1 on ring 0, score 3$'; has bloomcrystal 'ring 1 joins at 3 caught'; has bloomcrystal 'ring 2 joins at 9 caught'; has bloomcrystal 'ring 3 joins at 20 caught'
[ "$(grep -c 'comes in ring' $O/bloomcrystal.log)" -ge 5 ] || no "CRYSTAL: fewer than five spores in disguise in 45 s"
# nobody playing: over by itself, sooner the harder the mode; the wind only in ROCK and CRYSTAL (stronger in CRYSTAL)
over() { grep "game over in $2" "$O/$1.log" | head -1 | awk '{print $1}'; }
wind() { grep "bloom: over, KNOB 1's petal is" "$O/$1.log" | head -1 | awk '{print $(NF-4)}'; }
t0=$(over bloomstill PEBBLE); t1=$(over bloomstill1 ROCK); t2=$(over bloomstill2 CRYSTAL)
w0=$(wind bloomstill); w1=$(wind bloomstill1); w2=$(wind bloomstill2)
[ -n "$t0" ] && [ -n "$t1" ] && [ -n "$t2" ] || no "a game nobody plays does not end in every mode (PEBBLE '$t0', ROCK '$t1', CRYSTAL '$t2')"
[ "${t1:-0}" -lt "${t0:-0}" ] && [ "${t2:-0}" -lt "${t1:-0}" ] || no "nobody playing: not over sooner the harder the mode ($t0, $t1, $t2 ms)"
[ "$w0" = 0 ] || no "PEBBLE: a petal nobody turned moved ($w0)"
[ "${w1:-0}" -gt 3000 ] && [ "${w2:-0}" -gt "${w1:-0}" ] || no "the wind: ROCK $w1, CRYSTAL $w2 (angle units; ROCK over 3000, CRYSTAL more)"
# drawn on the beat alone (another player's song on: BDEAF=1): the same game, and not the same picture
[ "$(over bloomdeaf PEBBLE)" = "$t0" ] || no "drawn on the beat alone, the game is another game"
cmp -s $O/bloomdeaf-6000.ppm $O/bloomstill-6000.ppm && no "the picture on the beat alone is the picture with the tune: nothing follows the tune"
# the hands on the tune (MZ=1: nudge 1 bass, 2 arpeggio, 3 drums, 4 lead, 5 open, 6 hush, 7 spark)
has bloomtune ' 21[0-9][0-9] ms  nudge 1 up'; has bloomtune ' 30[0-9][0-9] ms  nudge 3 up'; has bloomtune ' 40[0-9][0-9] ms  nudge 7 up'
has bloomtune ' 50[0-9][0-9] ms  nudge 6 up (level 128)'; has bloomtune ' 7[56][0-9][0-9] ms  nudge 5 up'; has bloomtune ' 90[0-9][0-9] ms  nudge 2 up'; has bloomtune ' 9[12][0-9][0-9] ms  nudge 4 up'
for k in 1 2 3 4 5 6 7; do has bloomtune "nudge $k back to nothing"; done
[ "$(grep 'nudges: all back to nothing' $O/bloomtune.log | tail -1 | awk '{print $(NF-2)}')" -ge 10 ] 2>/dev/null || no "the nudges added fewer than ten notes to the tune"
[ $bad = 0 ] && echo "bloom_test: PEBBLE as it was, ROCK and CRYSTAL harder (over at $t0, $t1, $t2 ms with nobody playing; wind 0, $w1, $w2), the seven nudges arrive and fall back"
exit $bad
