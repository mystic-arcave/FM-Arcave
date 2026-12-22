#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Stage M3 (docs/reports/ms-m3-REPORT.md): JUICE WORKS in a slot, as the FM-1 gets it (firmware/machines/juice.c).
#   loaded into the second ledge's slot by a build that no longer carries it (MOD=2 MJU=1 BUILT=1): PEBBLE (a drink
#     poured and served, a glass moved, a spill) and CRYSTAL are the games they were, order for order and point for
#     point (tests/juice_table.ref, tests/juice_crystal.ref: the build from before the move, f5f7c4c), and it sounds as
#     the browser's own copy does; HOME, its opening and lesson, step for step and note for note the browser's
#   a 0.30 save (tests/fixtures/save-0.30-juice.bin, written by that build: tests/scripts/juicesave.txt): JUICE WORKS,
#     loaded or the browser's copy, opens in the save's ROCK, keeps its bests 204 and 202 and its open modes, and a
#     game lost at once keeps them
#   no copy and nothing in the slot: the second ledge is an empty cabinet
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
O=build/host
F="$PWD/tests/fixtures/save-0.30-juice.bin"
env MOD=2 MJU=1 BUILT=1 CATCH=1 AS=m3table tests/run_arcave.sh table 4 4 > $O/m3table.log 2>&1 &
env MOD=2 MJU=1 BUILT=1 JMODE=2 CATCH=1 AS=m3crystal tests/run_arcave.sh juicecrystal 4 4 > $O/m3crystal.log 2>&1 &
env MOD=2 MJU=1 BUILT=1 AS=m3les tests/run_arcave.sh help 4 4 > $O/m3les.log 2>&1 &
env CATCH=1 AS=m3twintable tests/run_arcave.sh table 4 4 > $O/m3twintable.log 2>&1 &
env AS=m3twinles tests/run_arcave.sh help 4 4 > $O/m3twinles.log 2>&1 &
wait
env MOD=2 MJU=1 BUILT=1 DONE=7 SAVEIN="$F" AS=m3save tests/run_arcave.sh juiceold 4 4 > $O/m3save.log 2>&1 &
env DONE=7 SAVEIN="$F" AS=m3twinsave tests/run_arcave.sh juiceold 4 4 > $O/m3twinsave.log 2>&1 &
env BUILT=1 AT=440,242 AS=m3empty tests/run_arcave.sh mmempty 4 9 > $O/m3empty.log 2>&1 &
wait
bad=0
no() { echo "ms_m3_test: $*"; bad=1; }
for n in m3table m3crystal m3les m3twintable m3twinles m3save m3twinsave m3empty; do grep -q '^sound' $O/$n.log || no "$n did not run ($O/$n.log)"; done
game() { grep 'juice: \|machine 1: game over' "$1"; }
game $O/m3table.log | cmp -s - tests/juice_table.ref || no "JUICE WORKS in its slot, played by table.txt, is not the game it was"
game $O/m3crystal.log | cmp -s - tests/juice_crystal.ref || no "JUICE WORKS in its slot, in CRYSTAL, is not the game it was"
cmp -s $O/m3table.wav $O/m3twintable.wav || no "JUICE WORKS in its slot does not sound as the browser's copy"
les() { grep 'machine lesson' "$1"; }
les $O/m3les.log > $O/m3les.steps; les $O/m3twinles.log > $O/m3twinles.steps
grep -q 'step 2 YOUR TURN' $O/m3les.steps || no "the slot's lesson never got past its opening and first step"
cmp -s $O/m3les.steps $O/m3twinles.steps || no "the slot's lesson is not the browser's, step for step"
cmp -s $O/m3les.wav $O/m3twinles.wav || no "the slot's opening and lesson do not sound as the browser's"
for n in m3save m3twinsave; do
    grep -q 'mode ROCK (open), its best 202' $O/$n.log || no "$n: the card did not open in the 0.30 save's ROCK with its best (202)"
    grep -q 'mode CRYSTAL (open), its best 0' $O/$n.log || no "$n: CRYSTAL, open in the 0.30 save, was not"
    grep -q 'mode PEBBLE (open), its best 204' $O/$n.log || no "$n: the 0.30 save's PEBBLE best (204) was not JUICE WORKS'"
    grep -q 'game over in PEBBLE with 0, bests 204 202 0' $O/$n.log || no "$n: a game lost at once did not keep the save's bests (204 202 0)"
done
grep -q 'cave: ledge 2 is empty, its card: how to get a machine' $O/m3empty.log || no "no copy and an empty slot: the second ledge was not an empty cabinet"
[ $bad = 0 ] && echo "ms_m3_test: JUICE WORKS in its slot plays the games it did, sounds and teaches as the browser's copy; a 0.30 save keeps its bests; no copy and no slot, an empty cabinet"
exit $bad
