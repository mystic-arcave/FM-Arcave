#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# MM_API 3 (firmware/src/arcave/mm.h, docs/MACHINES.md "MM_API 3"), with LESSON TEST (firmware/machines/test_api3.c):
#   its own lesson: HOME on its card opens it; step 1's demo, YOUR TURN, two keys: DONE; step 2 only shown, on by
#   itself; the lesson's end; its game after it
#   a save 0.30 wrote (tests/fixtures/save-0.30-bloom.bin) with LESSON TEST loaded as number 2: NIGHT BLOOM's mode,
#   bests in each mode and ROCK and CRYSTAL open are its, and kept after a smaller game
#   no install lock since 0.33.2 (NOBUILT=1: no machine built in, as on the FM-1): the title at once, also as a machine
#   is sent in
#   an empty cabinet: PLAY there enters nothing and opens its card, how to get a machine; at the large text size
#   (0.33.3) in pages, PLAY through them, the last closes it
#   as on an FM-1 since 0.33.3 (BUILT=4: only NIGHT BLOOM built in, nothing loaded): ledge 3 plays NIGHT BLOOM
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
say() { echo "mm3_test: $1"; exit 1; }
L=build/host/mm3.log
MOD=1 MM3=1 tests/run_arcave.sh mm3 4 3 > $L 2>&1 || say "LESSON TEST did not build or run"
grep -q 'machine lesson: step 1 WATCH' $L || say "HOME did not open LESSON TEST's own lesson"
grep -q 'machine lesson: step 1 YOUR TURN, 0 of 2' $L || say "step 1 never came to YOUR TURN with its goal of two"
grep -q 'machine lesson: step 1 DONE, 2 of 2, done 1' $L || say "two white keys did not finish step 1"
grep -q 'machine lesson: step 2 WATCH' $L || say "step 2 did not follow"
grep -q 'machine lesson: step 2 END, 0 of 1, done 3' $L || say "step 2 (only shown) did not end the lesson by itself"
grep -q 'machine 3: game over in PEBBLE with 1, bests 1 0 0' $L || say "LESSON TEST's game did not follow its lesson"
L=build/host/mm3old.log
MOD=3 MM3=1 TID=2 SAVEIN="$PWD/tests/fixtures/save-0.30-bloom.bin" tests/run_arcave.sh mm3old 4 5 > $L 2>&1 || say "the old save run failed"
grep -q 'mode CRYSTAL (open), its best 0' $L || say "ROCK and CRYSTAL, open in the 0.30 save, were not"
grep -q 'mode ROCK (open), its best 202' $L || say "NIGHT BLOOM's ROCK best (202) was not number 2's"
grep -q 'mode PEBBLE (open), its best 204' $L || say "NIGHT BLOOM's PEBBLE best (204) was not number 2's"
grep -q 'game over in PEBBLE with 1, bests 204 202 0' $L || say "a smaller game did not keep NIGHT BLOOM's bests"
L=build/host/ilock.log
NOBUILT=1 tests/run_arcave.sh ilock > $L 2>&1 || say "the no-machine run failed"
grep -q '^ *1 ms  no ledge has a machine: the title all the same' $L || say "a fresh start with no machine did not go to the title"
grep -q 'install lock\|FINISHING' $L && say "a fresh start with no machine was locked (0.33.2: never)"
L=build/host/ilockin.log
NOBUILT=1 MOD=1 MODAT=2000 tests/run_arcave.sh ilockin > $L 2>&1 || say "the machine-sent-in run failed"
grep -q 'install lock' $L && say "a machine sent in at 2 s, yet a lock"
L=build/host/mmempty.log
NOBUILT=1 MOD=1 AT=440,242 tests/run_arcave.sh mmempty 4 9 > $L 2>&1 || say "the empty cabinet run failed"
grep -q 'cave: ledge 2 is empty, its card: how to get a machine' $L || say "PLAY at an empty cabinet did not open its card"
grep -q 'install lock' $L && say "one machine loaded, yet locked"
L=build/host/mmcard.log
NOBUILT=1 MOD=1 AT=440,242 TSIZE=2 tests/run_arcave.sh mmcard 4 9 > $L 2>&1 || say "the large-text card run failed"
[ "$(grep -c 'cave: the card, the next page' $L)" -ge 3 ] || say "at the large text size the card was not split into pages"
grep -q 'cave: the card, closed' $L || say "PLAY on the card's last page did not close it"
L=build/host/fm1bloom.log
BUILT=4 AT=656,170 tests/run_arcave.sh fm1bloom 4 9 > $L 2>&1 || say "the FM-1's NIGHT BLOOM run failed"
grep -q 'machine 2 started' $L || say "as on an FM-1 with nothing loaded, NIGHT BLOOM (built in since 0.33.3) did not start from ledge 3"
echo "mm3_test: passed"
