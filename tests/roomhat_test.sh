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
[ "$(pages 'THE POOL')" = 6 ] || say "THE POOL did not show its 6 pages (R3: each split in two)"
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
qr=0; for f in $H/roomhat-*.ppm; do python3 tests/roomhat_qr.py "$f" | grep -q "^PASS .* of 3 px" && qr=1; done
[ $qr = 1 ] || say "no shot of the walk has the manual's QR code at 3 px modules"
awk '/the Hat floats off/ {gone = 1} gone && /the Hat: called \(HOME held\)/ {c = 1} c && /the Hat: the list, THE INSTRUMENTS chosen/ {ok = 1} END {exit !ok}' $L || say "HOME held after he left did not bring him back to his list"
# R3 (Ben, 2026-12-03): the box see-through, the list alone, THE INSTRUMENTS' box on top and its new pages, the picture
# out before HOME THREE TIMES, OCT+ and OCT-, the room's PLAY IT boxes, MOTH LANTERN's keys, the ARCAVE line
grep -q 'the Hat: FOUR INSTRUMENTS, EACH IN ITS OWN LITTLE WORLD.|YOU CAN ROLL UP TO ONE AND PRESS PLAY.|WHAT THE KEYS AND KNOBS DO IS FOR YOU TO DISCOVER.|BUT THE BUTTONS ARE THE SAME IN EACH:|FX BUTTON$' $L || say "THE INSTRUMENTS' pages are not Ben's R3 words"
grep -q '^TAP TO MUTE/UNMUTE$' $L && grep -q '^HOLD + KNOB 1-4 ADJUST SENDS|LFO, ENV, ARP$' $L && grep -q '^HOLD + KNOB 1-4 ADJUST VALUES|HOME THREE TIMES BRINGS YOU BACK HERE.$' $L || say "THE INSTRUMENTS' button pages are not three lines each"
L=$H/roomhatoct.log
ROOMHAT=1 RHFIT=1 tests/run_arcave.sh roomhatoct 4 11 > $L 2>&1 || say "the OCT run failed"
ev() { grep -E 'the Hat: (page|box|in on|back out|the list|topic|blinking)|top keys' $L | sed 's/^ *[0-9]* ms  //'; }
awk '/the Hat: the list, THE INSTRUMENTS chosen/ {l = 1} l && /the Hat: box hidden \(the list alone\)/ {ok = 1} END {exit !ok}' $L || say "his box did not go while the list shows"
awk '/the Hat: the list/ {l = 1} /the Hat: (topic|HAVE FUN)/ {l = 0} l && /the Hat: box at/ {bad = 1} END {exit bad}' $L || say "his box came back while the list showed"
awk '/the Hat: topic THE INSTRUMENTS/ {i = 1} /the Hat: THE INSTRUMENTS ticked/ {i = 0} i && /the Hat: box at y/ {n++; if ($8 + 0 != 4 || $10 + 0 > 120) bad = 1} END {exit bad || !n}' $L || say "THE INSTRUMENTS' box is not in the top half"
[ "$(ev | sed -n '/topic THE INSTRUMENTS/,/the list, THE POOL/p' | grep -E '^the Hat: (page|in on|back out)' | tr '
' ',')" = \
  "the Hat: page 2,the Hat: page 1,the Hat: page 2,the Hat: page 3,the Hat: in on ROOTS,the Hat: page 2,the Hat: back out of what he showed,the Hat: page 3,the Hat: in on ROOTS,the Hat: page 4,the Hat: page 5,the Hat: page 6,the Hat: back out of what he showed,the Hat: back out in the room before the last page,the Hat: page 7,the Hat: page 6,the Hat: in on ROOTS,the Hat: back out of what he showed,the Hat: back out in the room before the last page,the Hat: page 7," ] \
  || say "OCT+/OCT- did not page THE INSTRUMENTS as written ($(ev | sed -n '/topic THE INSTRUMENTS/,/the list, THE POOL/p' | tr '
' ','))"
awk '/the Hat: topic THE INSTRUMENTS/ {t = 1} t && /the Hat: page/ {exit} t && /the Hat: page 0/ {bad = 1} END {exit bad}' $L || say "OCT- on the first page did something"
awk '/back out in the room before the last page/ {w = 1; next} w && /the Hat: box at/ {bad = 1} w && /the Hat: page 7/ {w = 0} END {exit bad}' $L || say "HOME TWICE showed before the picture was back out"
ev | sed -n '/topic THE POOL/,$p' | grep -q 'the Hat: page 5' || say "OCT+ did not page THE POOL to its fifth page"
awk '/topic THE POOL/ {p = 1} p && /the Hat: page 5/ {f = 1} f && /blinking LFO$/ {b = 1} b && /the Hat: page 4/ {k = 1} k && /blinking nothing/ {ok = 1} END {exit !ok}' $L || say "THE POOL's LFO part did not start on page 5 and stop on OCT- back"
grep -q 'room: the box over ROOTS, 133 x 40 (with HOLD HOME: HOW TO PLAY it was 236 wide)' $L || say "ROOTS' PLAY IT box is not as wide as its words without the HOW line"
# R4 (Ben, 2026-12-03): the list a little see-through with PICK A TOPIC over it, the Hat right by it. 0.32 (Ben: "Leave
# it at the small size (2)"): his words at ts(1, 2) again, as before R4 (R4's 2 and a half is gone). RHFIT=1: every
# page in every language at every text size and on BIG SCREEN laid out at his size (tests/../ac_rhat.h rhat_fit): no
# box past y 130 at the top (R4 had 120 for its own size) or taller than 130 at the bottom, no word wider than the line
grep -q 'the Hat fit: size 0 lang 0 scale 1: ' $L || say "his words are not at 1 at the small size"
grep -q 'the Hat fit: size 1 lang 0 scale 2: ' $L || say "his words are not at 2 at the medium size"
grep -q 'the Hat fit: size 2 lang 0 scale 2: ' $L || say "his words are not at 2 at the large size"
grep -q 'the Hat fit: size 3 lang 0 scale 1: ' $L || say "his words are not at 1 on BIG SCREEN"
[ "$(grep -c 'the Hat fit: size . lang . scale' $L)" = 28 ] || say "the fit check did not go through 4 sizes x 7 languages"
grep 'the Hat fit: TOO LONG' $L && say "a page of his does not fit"
grep -q 'the Hat fit: size 1 lang 0 text .* boxfuls' $L && say "an English page at the medium size needs more than one boxful (before R4 none did)"
grep -q 'the Hat: heading PICK A TOPIC at ' $L || say "no PICK A TOPIC over the list"
awk '/the Hat: heading PICK A TOPIC/ {hy = $13; hh = $17} /the Hat: by the list/ {ly = $23 + 0; x = $10; y = $12; b = $25; if (hy + hh != ly + 1 || b != 208 || x < 196 || x > 206 || y + 7 > ly + 3 || y < ly - 10) bad = 1; n++}
     END {exit bad || !n}' $L || say "the heading, the list's blend (208) or the Hat's place by the list's top right is not as R4 has it"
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
[ "$(grep 'room setting ' $L | sed 's/.*room setting \(.*\) -> .*/\1/' | uniq | tr '\n' ',')" = "COUNT-IN,WHEN TO SWITCH,VOLUME,COMING IN,TOGETHER,I HEAR,SOUND ENGINE,MUTABLE VOICE,ROOTS," ] || say "the settings are not the eight lines without LESSONS and METRONOME (the last two: the MUTABLE engine), then on CHOOSE ROOTS's"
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
