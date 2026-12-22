#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Stage M4 (docs/reports/ms-m4-REPORT.md): CRYSTAL ROAD in a slot, as the FM-1 gets it (firmware/machines/road.c).
#   loaded into the first ledge's slot by a build that no longer carries it (MOD=1 MRD=1 BUILT=2): its cards, a song with
#     every note caught, the song turned, the demo, nobody playing, and its lesson look and sound as the browser's own
#     copy does, screen for screen and sample for sample
#   a 0.30 save (tests/fixtures/save-0.30-road.bin, written by 0.30's own build, f5f7c4c): the card opens in the save's
#     CRYSTAL with SPORE DRIFT's bests and crystals in each mode, every screen as 0.30 drew it (tests/ms_m4_030.sha)
#   no copy and nothing in the slot: the first ledge is an empty cabinet
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
O=build/host
SAVE="$PWD/tests/fixtures/save-0.30-road.bin"
L="MOD=1 MRD=1 BUILT=2"
env $L CATCH=1 AS=m4road tests/run_arcave.sh road 4 3 > $O/m4road.log 2>&1 &
env CATCH=1 AS=m4twinroad tests/run_arcave.sh road 4 3 > $O/m4twinroad.log 2>&1 &
env $L AS=m4road2 tests/run_arcave.sh road2 4 3 > $O/m4road2.log 2>&1 &
env AS=m4twinroad2 tests/run_arcave.sh road2 4 3 > $O/m4twinroad2.log 2>&1 &
wait
env $L AS=m4les tests/run_arcave.sh helprun 4 3 > $O/m4les.log 2>&1 &
env AS=m4twinles tests/run_arcave.sh helprun 4 3 > $O/m4twinles.log 2>&1 &
env $L AS=m4demo tests/run_arcave.sh roaddemo 4 3 > $O/m4demo.log 2>&1 &
env AS=m4twindemo tests/run_arcave.sh roaddemo 4 3 > $O/m4twindemo.log 2>&1 &
wait
env $L SAVEIN="$SAVE" AS=m4save tests/run_arcave.sh roadold 4 3 > $O/m4save.log 2>&1 &
env SAVEIN="$SAVE" AS=m4twinsave tests/run_arcave.sh roadold 4 3 > $O/m4twinsave.log 2>&1 &
env BUILT=2 AT=750,314 AS=m4empty tests/run_arcave.sh mmempty 4 9 > $O/m4empty.log 2>&1 &
wait
bad=0
no() { echo "ms_m4_test: $*"; bad=1; }
for n in m4road m4twinroad m4road2 m4twinroad2 m4les m4twinles m4demo m4twindemo m4save m4twinsave m4empty; do grep -q '^sound' $O/$n.log || no "$n did not run ($O/$n.log)"; done
same() {   # same A B what: every screen and the sound of run A are run B's
    for f in $O/$1-[0-9]*.ppm; do
        [ -f "$f" ] || { no "$3: no screens"; return; }
        cmp -s "$f" "$O/$2-${f##*/$1-}" || { no "$3: screen ${f##*/} is not the browser's"; return; }
    done
    cmp -s $O/$1.wav $O/$2.wav || no "$3: does not sound as the browser's copy"
}
same m4road m4twinroad "a song, every note caught"
same m4road2 m4twinroad2 "nobody playing, practice, GAME OVER"
same m4les m4twinles "the lesson"
same m4demo m4twindemo "the start card's demo"
same m4save m4twinsave "a 0.30 save's bests"
grep -q 'CRYSTAL ROAD tune 1 mode 2: 23 notes' $O/m4road.log || no "in its slot, CRYSTAL ROAD did not open CRYSTAL and play SPORE DRIFT in it"
grep -q 'settings 0 saved' $O/m4road.log || no "in its slot, its bests were never saved"
grep -q 'lesson step 1 (demo)' $O/m4les.log || no "the slot's lesson never reached its second step"
# the 0.30 save, as 0.30 itself drew it (tests/ms_m4_030.sha: the same script played by 0.30's build, f5f7c4c)
while read -r sum f; do
    [ "$(shasum "$O/m4save-$f" 2>/dev/null | cut -d' ' -f1)" = "$sum" ] || no "a 0.30 save: screen $f is not as 0.30 drew it"
done < tests/ms_m4_030.sha
grep -q 'cave: ledge 1 is empty, its card: how to get a machine' $O/m4empty.log || no "no copy and an empty slot: the first ledge was not an empty cabinet"
[ $bad = 0 ] && echo "ms_m4_test: CRYSTAL ROAD in its slot plays, sounds and teaches as the browser's copy; a 0.30 save keeps its bests and crystals; no copy and no slot, an empty cabinet"
exit $bad
