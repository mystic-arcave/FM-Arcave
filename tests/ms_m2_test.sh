#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Stage M2 (docs/reports/ms-m2-REPORT.md): NIGHT BLOOM in a slot, as the FM-1 gets it (firmware/machines/bloom.c).
#   loaded into the third ledge's slot by a build that no longer carries it (MOD=3 MBL=1 BUILT=3): PEBBLE is the game it
#     was, catch for catch (tests/bloom_pebble_*.ref), and sounds as the browser's own copy does; its lesson, step for
#     step and note for note, the same as the browser's
#   a 0.30 save (tests/fixtures/save-0.30-bloom.bin): NIGHT BLOOM loaded opens in the save's ROCK, keeps its bests and
#     its open modes (tests/scripts/mm3old.txt turns KNOB 1 through them), and a game nobody plays keeps them
#   no copy and nothing in the slot: the third ledge is an empty cabinet
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
O=build/host
env MOD=3 MBL=1 BUILT=3 AS=m2play tests/run_arcave.sh bloom 4 5 > $O/m2play.log 2>&1 &
env MOD=3 MBL=1 BUILT=3 CATCH=1 AS=m2catch tests/run_arcave.sh bloom4 4 5 > $O/m2catch.log 2>&1 &
env MOD=3 MBL=1 BUILT=3 AS=m2les tests/run_arcave.sh helpbloom 4 5 > $O/m2les.log 2>&1 &
env AS=m2twinplay tests/run_arcave.sh bloom 4 5 > $O/m2twinplay.log 2>&1 &
env AS=m2twinles tests/run_arcave.sh helpbloom 4 5 > $O/m2twinles.log 2>&1 &
wait
env MOD=3 MBL=1 BUILT=3 SAVEIN="$PWD/tests/fixtures/save-0.30-bloom.bin" AS=m2save tests/run_arcave.sh bloomstill 4 5 > $O/m2save.log 2>&1 &
env MOD=3 MBL=1 BUILT=3 SAVEIN="$PWD/tests/fixtures/save-0.30-bloom.bin" AS=m2modes tests/run_arcave.sh mm3old 4 5 > $O/m2modes.log 2>&1 &
env BUILT=3 AT=656,170 AS=m2empty tests/run_arcave.sh mmempty 4 9 > $O/m2empty.log 2>&1 &
wait
bad=0
no() { echo "ms_m2_test: $*"; bad=1; }
for n in m2play m2catch m2les m2twinplay m2twinles m2save m2modes m2empty; do grep -q '^sound' $O/$n.log || no "$n did not run ($O/$n.log)"; done
game() { grep 'bloom: caught\|bloom: a spore reached' "$1"; }
game $O/m2play.log | cmp -s - tests/bloom_pebble_played.ref || no "NIGHT BLOOM in its slot, played by bloom.txt, is not the game it was"
game $O/m2catch.log | cmp -s - tests/bloom_pebble_caught.ref || no "NIGHT BLOOM in its slot, every spore caught, is not the game it was"
cmp -s $O/m2play.wav $O/m2twinplay.wav || no "NIGHT BLOOM in its slot does not sound as the browser's copy"
les() { grep 'machine lesson' "$1"; }
les $O/m2les.log > $O/m2les.steps; les $O/m2twinles.log > $O/m2twinles.steps
[ -s $O/m2les.steps ] || no "the slot's lesson never ran"
cmp -s $O/m2les.steps $O/m2twinles.steps || no "the slot's lesson is not the browser's, step for step"
cmp -s $O/m2les.wav $O/m2twinles.wav || no "the slot's lesson does not sound as the browser's"
grep -q 'mode CRYSTAL (open), its best 0' $O/m2modes.log || no "CRYSTAL, open in the 0.30 save, was not"
grep -q 'mode ROCK (open), its best 202' $O/m2modes.log || no "the 0.30 save's ROCK best (202) was not NIGHT BLOOM's"
grep -q 'mode PEBBLE (open), its best 204' $O/m2modes.log || no "the 0.30 save's PEBBLE best (204) was not NIGHT BLOOM's"
grep -q 'game over in ROCK with 0, bests 204 202 0' $O/m2save.log || no "a game over in the save's own mode (ROCK) did not keep its bests (204 202 0)"
grep -q 'cave: ledge 3 is empty, its card: how to get a machine' $O/m2empty.log || no "no copy and an empty slot: the third ledge was not an empty cabinet"
[ $bad = 0 ] && echo "ms_m2_test: NIGHT BLOOM in its slot plays, sounds and teaches as the browser's copy; a 0.30 save keeps its bests; no copy and no slot, an empty cabinet"
exit $bad
