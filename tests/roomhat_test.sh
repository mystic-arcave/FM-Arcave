#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The Hat in the music room (R1, 2026-12-03: firmware/src/arcave/ac_rhat.h; he replaced the room's lessons). ROOMHAT=1
# lets him come by himself, as the room tests otherwise meet a room he has already asked in.
#   the first visit: he drifts in and asks; PLAY: the opening, the list, and every page of every topic; THE
#   INSTRUMENTS goes in on ROOTS, THE POOL on the pool, ALL FOUR AT ONCE opens the four-way view; the buttons he names
#   blink; each topic heard is ticked; THAT'S ALL: he floats off, the instruments as they were; the QR code on the
#   screen is the manual's (tests/roomhat_qr.py); HOME held brings him back to his list
#   REC at the question: MAYBE LATER, he floats off, and the save he leaves has him not come again by himself
#   the settings: no LESSONS line, every other line as before
#   a save from before R1 (tests/fixtures/save-0.30-room-lessons-off.bin, LESSONS OFF set) loads, the bit ignored, and
#   meets the Hat once; so does 0.30's save with no room in it (tests/fixtures/save-0.30-bloom.bin)
#   a room come into with COMING IN: STOPPED: he goes in on ROOTS all the same and leaves everything stopped
#   THE DRUM MILL, THE CASCADE, MOTH LANTERN loaded: HOME held in them is the Hat (their own lessons never play)
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
say() { echo "roomhat_test: $1"; exit 1; }
H=build/host
L=$H/roomhat.log
ROOMHAT=1 tests/run_arcave.sh roomhat 4 11 > $L 2>&1 || say "the Hat's walk did not build or run"
[ "$(grep -c 'the Hat drifts in' $L)" = 1 ] || say "the Hat did not drift in once on the first visit"
grep -q 'the Hat: THERE YOU ARE, ROCK! THIS IS THE MUSIC ROOM. SHALL I SHOW YOU AROUND?' $L || say "he did not ask"
pages() { awk -v t="the Hat: topic $1" 'index($0, t) {on = 1; n = 1; next} on && /the Hat: page / {n = $NF} on && /the Hat: the list/ {print n; exit}' $L; }
[ "$(pages 'THE INSTRUMENTS')" = 7 ] || say "THE INSTRUMENTS did not show its 7 pages ($(pages 'THE INSTRUMENTS'))"
[ "$(pages 'THE POOL')" = 3 ] || say "THE POOL did not show its 3 pages"
[ "$(pages 'ALL FOUR AT ONCE')" = 2 ] || say "ALL FOUR AT ONCE did not show its 2 pages"
[ "$(pages 'MORE QUESTIONS?')" = 2 ] || say "MORE QUESTIONS? did not show its 2 pages"
grep -q 'the Hat: landed in ROOTS' $L || say "THE INSTRUMENTS did not go in on ROOTS"
grep -q 'the Hat: landed in THE POOL' $L || say "THE POOL did not go in on the pool"
grep -q 'ALL FOUR: open from the room' $L || say "ALL FOUR AT ONCE did not open the four-way view"
grep -q 'the Hat: blinking FX$' $L || say "FX did not blink on its page"
grep -q 'the Hat: blinking LFO ENV ARP$' $L || say "LFO, ENV, ARP did not blink on their page"
grep -q 'the Hat: blinking LFO$' $L || say "LFO did not blink on THE POOL's page"
for t in 'THE INSTRUMENTS' 'THE POOL' 'ALL FOUR AT ONCE' 'MORE QUESTIONS?'; do grep -q "the Hat: $t ticked" $L || say "$t was not ticked"; done
grep -q "the Hat: HAVE FUN! HOLD HOME IF YOU WANT ME AGAIN." $L || say "THAT'S ALL did not say goodbye"
grep -q 'the Hat floats off; instruments running 1111' $L || say "he did not float off with the room playing as it was"
python3 tests/roomhat_qr.py $H/roomhat-14325.ppm | grep -q "^PASS .* of 3 px" || say "the QR code on the screen is not the manual's at 3 px modules ($(python3 tests/roomhat_qr.py $H/roomhat-14325.ppm))"
awk '/the Hat floats off/ {gone = 1} gone && /the Hat: called \(HOME held\)/ {c = 1} c && /the Hat: the list, THE INSTRUMENTS chosen/ {ok = 1} END {exit !ok}' $L || say "HOME held after he left did not bring him back to his list"
L=$H/roomhatno.log
rm -f $H/rh-no.bin
ROOMHAT=1 SAVEOUT="$PWD/$H/rh-no.bin" tests/run_arcave.sh roomhatno 4 11 > $L 2>&1 || say "the NO run failed"
grep -q 'the Hat: MAYBE LATER! HOLD HOME IF YOU WANT ME.' $L || say "REC at the question was not MAYBE LATER"
awk '/MAYBE LATER/ {m = 1} m && /settings 0 saved/ {s = 1} s && /the Hat floats off/ {ok = 1} END {exit !ok}' $L || say "after NO the room was not saved before he floated off"
L=$H/roomhatback.log
ROOMHAT=1 SAVEIN="$PWD/$H/rh-no.bin" tests/run_arcave.sh roomhatback 4 11 > $L 2>&1 || say "the run after NO failed"
grep -q 'the Hat drifts in' $L && say "after NO he came again by himself"
grep -q 'the Hat: called (HOME held)' $L || say "after NO, HOME held did not bring him"
L=$H/roomsettings.log
tests/run_arcave.sh roomsettings 4 11 > $L 2>&1 || say "the settings run failed"
[ "$(grep 'room setting ' $L | sed 's/.*room setting \(.*\) -> .*/\1/' | uniq | tr '\n' ',')" = "COUNT-IN,WHEN TO SWITCH,VOLUME,COMING IN,TOGETHER,I HEAR," ] || say "the settings are not the six lines without LESSONS and METRONOME"
grep -qi 'lesson' $L && say "something of a lesson in the settings run"
L=$H/roomhatold.log
rm -f $H/rh-old.bin
ROOMHAT=1 SAVEIN="$PWD/tests/fixtures/save-0.30-room-lessons-off.bin" SAVEOUT="$PWD/$H/rh-old.bin" AS=roomhatold tests/run_arcave.sh roomhatno 4 11 > $L 2>&1 || say "the save from before R1 did not run"
grep -q 'room settings read, the old LESSONS OFF bit 1 (ignored)' $L || say "the save from before R1 was not read (its LESSONS OFF bit)"
[ "$(grep -c 'the Hat drifts in' $L)" = 1 ] || say "a player from before R1 did not meet the Hat"
ROOMHAT=1 SAVEIN="$PWD/$H/rh-old.bin" AS=roomhatold2 tests/run_arcave.sh roomhatback 4 11 > $H/roomhatold2.log 2>&1 || say "the second run from before R1 failed"
grep -q 'the Hat drifts in' $H/roomhatold2.log && say "a player from before R1 met the Hat twice"
L=$H/roomhat030.log
ROOMHAT=1 SAVEIN="$PWD/tests/fixtures/save-0.30-bloom.bin" AS=roomhat030 tests/run_arcave.sh roomhatno 4 11 > $L 2>&1 || say "0.30's save did not run"
[ "$(grep -c 'the Hat drifts in' $L)" = 1 ] || say "0.30's save did not meet the Hat"
L=$H/roomhatstop.log
rm -f $H/rh-stop.bin
ROOMHAT=1 SAVEOUT="$PWD/$H/rh-stop.bin" tests/run_arcave.sh roomhatstop 4 11 > $L 2>&1 || say "the COMING IN: STOPPED run failed"
grep -q 'room setting COMING IN -> STOPPED' $L || say "COMING IN: STOPPED was not set"
L=$H/roomhatstop2.log
ROOMHAT=1 SAVEIN="$PWD/$H/rh-stop.bin" tests/run_arcave.sh roomhatstop2 4 11 > $L 2>&1 || say "the stopped room run failed"
grep -q 'the Hat: landed in ROOTS' $L || say "in a stopped room he did not go in on ROOTS"
grep -q 'the Hat floats off; instruments running 0000' $L || say "in a stopped room he did not leave everything stopped"
for id in 23 24 25; do
    L=$H/roomhatins$id.log
    INS=2 INSID=$id AS=roomhatins$id tests/run_arcave.sh roomhatins 4 11 > $L 2>&1 || say "instrument $id loaded did not run"
    grep -q 'the Hat: called (HOME held)' $L || say "HOME held in instrument $id did not bring the Hat"
    grep -q 'the Hat: the list, THE INSTRUMENTS chosen' $L || say "the Hat over instrument $id did not choose THE INSTRUMENTS"
    grep -q 'the Hat floats off' $L || say "the Hat over instrument $id did not float off"
    grep -q 'lesson step' $L && say "instrument $id's own lesson played"
    grep -q '^sound' $L || say "instrument $id made no sound"
done
echo "roomhat_test: all pass"
