#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Stage F1, the room and machine fixes Ben decided on 2026-12-03 (fm-1 arcave/room-fixes-plan/PLAN.md). Pixel-free: the
# game's own lines. One part per item:
#   1  CLEAR ALL SLOTS and ROOM AS NEW at the pool: a tap and an early let-go do nothing, PLAY held 3 s does it
#   2  ALL FOUR, a box chosen: OCT moves its octave; SEL held shows the scales (SELECT a scale, KNOB 1 the root)
#   3  OCT in GLOW CAPS (loaded) moves the keys' octave; 4  its EDIT nudges the bass and opens no UPGRADES, while the
#      same file without MMF_EDIT (TVER=1) still opens them
#   5  FX held, KNOB 4: the send into THE WATER, 0-8; the pool's WET key gives 0 or the last; kept in the save; a save
#      from before F1 with a wet stone reads 4
#   6  THE CASCADE, EDIT with a stone's key held: KNOB 3 NOTE and KNOB 4 RING make it ring its note (STILL: never),
#      KNOB 2 THROW sends the water two columns aside or lets it fall past; all three kept in the save
#   7  the room's settings have no METRONOME (COUNT-IN first); COUNT-IN still clicks REC in; a save made with the old
#      METRONOME ON (F1OLDMETRO) loads, and nothing clicks
#   8  Ben's 0.30 save loads (the four 0.30 saves in tests/fixtures)
cd "$(dirname "$0")/.." && mkdir -p build/host/f1 || exit 1
say() { echo "FAIL fx_f1: $1"; exit 1; }
H=build/host/f1
has() { grep -q "$2" "$H/$1.log" || say "$3"; }
hasnt() { ! grep -q "$2" "$H/$1.log" || say "$3"; }
cnt() { [ "$(grep -c "$2" "$H/$1.log")" = "$3" ] || say "$4"; }

# 1. hold to confirm
tests/run_arcave.sh f1hold 4 11 > $H/hold.log 2>&1 || say "the hold run failed"
cnt hold 'pool: CLEAR ALL SLOTS, PLAY let go after' 2 "a tap and a 1 s hold on CLEAR ALL SLOTS were not both refused"
cnt hold 'pool: CLEAR ALL SLOTS, PLAY held 3 s: done' 1 "CLEAR ALL SLOTS did not act once on PLAY held 3 s"
cnt hold 'pool: ROOM AS NEW, PLAY let go after' 1 "a tap on ROOM AS NEW was not refused"
cnt hold 'pool: ROOM AS NEW, PLAY held 3 s: done' 1 "ROOM AS NEW did not act once on PLAY held 3 s"
awk '/PLAY let go after/ && /CLEAR/ {n++} /CLEAR ALL SLOTS, PLAY held 3 s: done/ && n < 2 {bad=1} END {exit bad}' $H/hold.log || say "CLEAR ALL SLOTS acted before it was held"
# 2. ALL FOUR: OCT and SEL held
tests/run_arcave.sh f1four 4 11 > $H/four.log 2>&1 || say "the ALL FOUR run failed"
has four 'ALL FOUR: OCT, ROOTS octave 1' "OCT+ in ALL FOUR did not move ROOTS' octave"
has four 'ALL FOUR: OCT, ROOTS octave 2' "a second OCT+ did not move it again"
grep 'ALL FOUR: OCT,' $H/four.log | tail -1 | grep -q 'octave 1' || say "OCT- in ALL FOUR did not move it back"
has four 'ALL FOUR: SEL held, the scales up' "SEL held did not bring up the scales"
has four 'ALL FOUR: SEL let go, the scales gone (A# MINOR)' "SELECT and KNOB 1 with SEL held did not pick the scale two on and the root one up"
awk '/SEL held, the scales up/ {h=1} /SEL let go/ {h=0} h && /ALL FOUR: SELECT, / {bad=1} END {exit bad}' $H/four.log || say "SELECT moved the box while SEL was held"
awk '/SEL let go/ {g=1} g && /ALL FOUR: SELECT, / {ok=1} END {exit !ok}' $H/four.log || say "SELECT did not move the box again after SEL was let go"
# 3, 4. GLOW CAPS: OCT and EDIT
MOD=1 MZ=1 tests/run_arcave.sh f1glow 4 3 > $H/glow.log 2>&1 || say "the GLOW CAPS run failed"
has glow "the keys' octave 1" "OCT+ in GLOW CAPS did not move the keys' octave"
has glow 'nudge 1 up (level' "EDIT in GLOW CAPS did not nudge the bass"
hasnt glow 'EDIT: UPGRADES open' "EDIT in GLOW CAPS opened UPGRADES"
MOD=1 MZ=1 TVER=1 AS=f1glowold tests/run_arcave.sh f1glow 4 3 > $H/glowold.log 2>&1 || say "the old GLOW CAPS run failed"
has glowold 'EDIT: UPGRADES open' "EDIT in a machine without MMF_EDIT did not open UPGRADES"
hasnt glowold 'nudge 1 up (level' "a machine without MMF_EDIT saw EDIT"
# 5. the send into THE WATER
rm -f $H/w1.bin $H/w0.bin
SAVEOUT="$PWD/$H/w1.bin" tests/run_arcave.sh f1water 4 11 > $H/water.log 2>&1 || say "the water run failed"
has water 'water send: ROOTS 4 (last 4)' "the pool's key did not put ROOTS under at the middle"
has water 'water send: ROOTS 6 (last 6)' "FX held, KNOB 4 did not raise ROOTS' send"
has water 'water send: ROOTS 0 (last 6)' "KNOB 4 down did not take ROOTS to DRY"
grep 'water send: ROOTS' $H/water.log | tail -1 | grep -q 'ROOTS 6 (last 6)' || say "the pool's key did not give ROOTS its last send back"
WATERSAVE=1 SAVEIN="$PWD/$H/w1.bin" AS=f1water2 tests/run_arcave.sh f1still 4 11 > $H/water2.log 2>&1 || say "the run from the water save failed"
has water2 'water sends: 6 0 0 0 (last 6 4 4 4)' "the save did not keep ROOTS' send"
F1OLDSAVE=1 SAVEOUT="$PWD/$H/w0.bin" AS=f1waterold tests/run_arcave.sh f1water 4 11 > $H/waterold.log 2>&1 || say "the old-save run failed"
WATERSAVE=1 SAVEIN="$PWD/$H/w0.bin" AS=f1water3 tests/run_arcave.sh f1still 4 11 > $H/water3.log 2>&1 || say "the run from the old save failed"
has water3 'water sends: 4 0 0 0 (last 4 4 4 4)' "a save from before F1 with ROOTS wet did not read as the middle"
# 6. THE CASCADE's EDIT KNOB 2-4: THROW, NOTE, RING (INS=2 INSID=24: the cascade in THE GEODE's place, its "DR" lines)
rm -f $H/c1.bin
INS=2 INSID=24 SAVEOUT="$PWD/$H/c1.bin" tests/run_arcave.sh f1casc 4 11 > $H/casc.log 2>&1 || say "the cascade run failed"
awk '/^DR/ && $2 < 9000 && /ring stone/ {f=1} END {exit f}' $H/casc.log || say "a stone rang before RING was turned up (RING STILL must be silent)"
has casc 'ring stone 1  note 5  ring 7' "KNOB 3 NOTE and KNOB 4 RING did not make stone 1 ring its note"
awk '/^DR/ && /flows/ && $2 > 14000 && $2 < 16100 {n++; if ($7 < 2000 || $4 + $5 + $6 > 100) bad=1} END {exit !(n && !bad)}' $H/casc.log || say "THROW ALL FAR did not send the CHOIR's water two columns aside into bowl 4"
awk '/^DR/ && /flows/ && $2 > 21000 && $2 < 24000 {n++; if ($5 < 1500 || $5 < 3 * ($4 + $6)) bad=1} END {exit !(n && !bad)}' $H/casc.log || say "THROW 3/4 PAST did not let most of the water fall straight on into bowl 2"
INS=2 INSID=24 SAVEIN="$PWD/$H/c1.bin" AS=f1casc2 tests/run_arcave.sh f1casc2 4 11 > $H/casc2.log 2>&1 || say "the cascade run from the save failed"
has casc2 'ring stone 1  note 5  ring 7' "the save did not keep stone 1's NOTE and RING"
awk '/^DR/ && /flows/ && $2 > 8000 {n++; if ($5 < 3 * ($4 + $6)) bad=1} END {exit !(n && !bad)}' $H/casc2.log || say "the save did not keep stone 1's THROW"
# 7. no METRONOME: the room's settings without it, COUNT-IN still clicks REC in, an old save with it ON loads quiet
tests/run_arcave.sh roomsettings 4 11 > $H/settings.log 2>&1 || say "the settings run failed"
hasnt settings 'METRONOME' "the room's settings still have a METRONOME line"
grep 'room setting ' $H/settings.log | head -1 | grep -q 'room setting COUNT-IN' || say "COUNT-IN is not the settings' first line"
rm -f $H/m0.bin
F1OLDMETRO=1 SAVEOUT="$PWD/$H/m0.bin" tests/run_arcave.sh f1count 4 11 > $H/count.log 2>&1 || say "the count-in run failed"
has count 'room setting COUNT-IN -> ON' "COUNT-IN was not turned on"
awk '/count-in click/ && $1 > 6600 {n++} END {exit !(n >= 2)}' $H/count.log || say "COUNT-IN did not click REC in"
awk '/count-in click/ && $1 < 6600 {f=1} END {exit f}' $H/count.log || say "a click before REC: something still clicks as the METRONOME did"
SAVEIN="$PWD/$H/m0.bin" AS=f1metroold tests/run_arcave.sh f1still 4 11 > $H/metroold.log 2>&1 || say "a save with the old METRONOME ON did not load"
has metroold '^sound' "the run from a save with the old METRONOME ON did not finish"
hasnt metroold 'count-in click' "a save with the old METRONOME ON clicks"
# 8. Ben's 0.30 save loads: the four 0.30 saves in tests/fixtures (his kind: a room, NIGHT BLOOM, JUICE WORKS, CRYSTAL
#    ROAD) come in, the room read again from the save at 5 s (WATERSAVE): no send (they had no stone in the water),
#    the last level the middle, nothing clicking (their METRONOME bits are left); the bests: the machines' own tests
for f in room-lessons-off bloom juice road; do
    WATERSAVE=1 SAVEIN="$PWD/tests/fixtures/save-0.30-$f.bin" AS=f1ben$f tests/run_arcave.sh f1still 4 11 > $H/ben$f.log 2>&1 || say "the 0.30 save $f did not load"
    has ben$f '^sound' "the run from the 0.30 save $f did not finish"
    has ben$f 'water sends: 0 0 0 0 (last 4 4 4 4)' "the 0.30 save $f: the room's water sends not as a save from before F1 reads"
    hasnt ben$f 'count-in click' "the 0.30 save $f clicks"
done
echo "ok   fx_f1: (1) the pool's CLEAR ALL SLOTS and ROOM AS NEW act only on PLAY held 3 s; (2) OCT and SEL held work in ALL FOUR; (3) OCT is the keys' octave in GLOW CAPS; (4) its EDIT is its own, an old file's is UPGRADES; (5) FX KNOB 4 is the send into THE WATER, kept, old saves the middle; (6) THE CASCADE's THROW, NOTE and RING change what is heard and are kept; (7) no METRONOME, COUNT-IN clicks, an old save's METRONOME ON reads off; (8) Ben's 0.30 saves load"
