#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The ADVANCED recording at the jukebox, stage 1 (docs/ADVANCED.md; firmware/src/arcave/ac_adv.h), on the host:
#   advrec     the advanced dish, empty: REC counts a bar in, notes on track 1 (one held) and on the KIT, 3 bars, kept
#   advback    a start with that rock: the jukebox plays YOUR SONG, the ADVANCED one, and its notes are heard
#   advedit    that song opened again: SEL held with a key mutes a track and plays it again; REC held a second clears
#              the bar, held half a second gives it back; HOME asks, REC leaves it
#   advcards   NORMAL or ADVANCED with a YOUR SONG kept: KNOB 1 to ADVANCED, PRESETS: FROM YOUR SONG, PLAY: the take
#              as tracks (and the PLAY that opened it does not start it); a key with NORMAL in hand: the normal dish
#   advbig     16 bars, notes on all four tracks and the KIT, kept; read and written again: the same bytes
#   the fixture (tests/fixtures/advanced-song.bin) read and written again: the same bytes
# stage 2 (step editing on THE STEPS):
#   advstep    stopped: keys put notes and move on, two keys a chord, the same key again takes a note off (undo gives
#              it back); PRESETS the chord's pitch, KNOB 1-4 LENGTH, LEVEL, TONE, CHANCE, SEL held with KNOB 4 REPEATS,
#              EDIT held with SELECT three ticks late; PRESETS on an empty step; the KIT: a hit put and moved, KNOB 1 says
#              a hit has its own length; SELECT on into bar 2; SEL held with SELECT: TRIPLETS, and a note recorded at
#              about tick 40 lands on 32; played, kept, heard from the jukebox, read and written again: the same bytes
#   advtone0-3 a note's LEVEL and TONE heard (tests/adv_heard.py)
# stage 3 (the tabs VOICE and MIX, THE KIT):
#   advtabs    VOICE rows (SOUND, OCTAVE, MOVE), OCT the track; MIX: MUTED, ALONE, KNOB 1-4; THE KIT: a ready kit loaded
#              at once, CLOSED stops OPEN, a changed kit asks before another is loaded (HOME keeps it, PLAY loads);
#              kept: a track's settings and its mute, the changed kit, read back the same and written again byte for byte
#   advv1-5, advk0-4   a track's TONE, OCTAVE, TREMOLO, ATTACK, DRIVE and a hit's LEVEL and TUNE measured (tests/adv_voice_level.py)
# stage 4 (EUCLID and MORE):
#   EUTEST     every HITS in STEPS 2 to 32 against Bjorklund's, up to turning; LOOSE never changes the count; tresillo,
#              cinquillo, the 7-in-12 bell (tests/adv_euclid.py)
#   adveuclid  advstep's song: REC says STOP RECORDING TO USE EUCLID; a track's bar (YOUR NOTES) by HITS, STEPS, TURN,
#              LOOSE, OCT+ and OCT-, MORE and the three ways a cycle meets the bar; the KIT's ALL HITS, HOW FULL and MORE;
#              HITS 0 (and HOW FULL 0) give the pattern back: the song kept is advstep's, byte for byte
#   sh tests/adv_test.sh
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
H=build/host
f() { echo "adv_test: $*"; exit 1; }
rm -f $H/advrec.prof $H/advbig.prof
PROFOUT=$H/advrec.prof tests/run_arcave.sh advrec 4 13 > $H/advrec.log 2>&1 || f "advrec did not run"
[ "$(grep -c 'adv: recorded on track 1' $H/advrec.log)" = 4 ] && [ "$(grep -c 'adv: recorded on track 0' $H/advrec.log)" = 3 ] || f "advrec: not 4 notes on track 1 and 3 hits"
grep -q 'adv: KEEP: kept as YOUR SONG (224 B, 7 notes, 3 bars)' $H/advrec.log || f "advrec: not kept as 224 B, 7 notes, 3 bars"
grep -q 'adv: plays track 1 note 81 held' $H/advrec.log || f "advrec: the held note is not played held"
PROFIN=$H/advrec.prof AS=advback tests/run_arcave.sh lit 4 > $H/advback.log 2>&1 || f "advback did not run"
grep -q 'adv: the jukebox plays YOUR SONG (7 notes, 3 bars, 90 BPM)' $H/advback.log || f "advback: the jukebox does not play the ADVANCED YOUR SONG"
[ "$(grep -c 'adv: plays track' $H/advback.log)" -ge 5 ] || f "advback: its notes are not heard"
PROFIN=$H/advrec.prof tests/run_arcave.sh advedit 4 14 > $H/advedit.log 2>&1 || f "advedit did not run"
grep -q 'adv: track 2 muted' $H/advedit.log && grep -q 'adv: track 2 plays' $H/advedit.log || f "advedit: SEL and a key did not mute and play track 2"
grep -q 'adv: track 1 bar 1 cleared (3 notes)' $H/advedit.log && grep -q 'adv: undone (3 notes back)' $H/advedit.log || f "advedit: clear or undo"
! grep -q 'adv: KEEP' $H/advedit.log || f "advedit: REC at the ask kept it"
JUKESONG=1 tests/run_arcave.sh advcards 4 12 > $H/advcards.log 2>&1 || f "advcards did not run"
grep -q 'adv: the cards: ADVANCED, FROM YOUR SONG' $H/advcards.log && grep -q 'adv: from YOUR SONG: 3 notes on 1 tracks, 90 BPM' $H/advcards.log || f "advcards: FROM YOUR SONG"
! grep -q 'adv: plays$' $H/advcards.log || f "advcards: the PLAY that chose ADVANCED started the song"
JUKESONG=1 tests/run_arcave.sh advcardsn 4 12 > $H/advcardsn.log 2>&1 || f "advcardsn did not run"
grep -q 'adv: the cards: NORMAL' $H/advcardsn.log || f "advcardsn: a key did not pick NORMAL"
PROFOUT=$H/advbig.prof tests/run_arcave.sh advbig 4 13 > $H/advbig.log 2>&1 || f "advbig did not run"
grep -q 'adv: the song is 16 bars' $H/advbig.log || f "advbig: not 16 bars"
for t in 0 1 2 3 4; do grep -q "adv: recorded on track $t" $H/advbig.log || f "advbig: nothing on track $t"; done
grep -qE 'adv: KEEP: kept as YOUR SONG \([0-9]+ B, 9 notes, 16 bars\)' $H/advbig.log || f "advbig: not kept as 9 notes over 16 bars"
ADVROUND=1 PROFIN=$H/advbig.prof AS=advround1 tests/run_arcave.sh advlook 4 14 > $H/advround1.log 2>&1
grep -q 'adv: round trip: .* the same' $H/advround1.log || f "advbig read and written again: $(grep 'round trip' $H/advround1.log)"
node --input-type=module -e '
import { readFileSync, writeFileSync } from "node:fs";
import { MP, placeFrom } from "./web/emu/saves.js";
const w16 = (u, i, v) => { u[i] = v & 255; u[i + 1] = v >> 8 & 255; }, w32 = (u, i, v) => { w16(u, i, v & 0xffff); w16(u, i + 2, v >>> 16); };
const crc = (c, u) => { for (const b of u) { c ^= b; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xedb88320 : 0); } return c >>> 0; };
function record(kind, body, gen) {
  const r = new Uint8Array(24 + body.length);
  w32(r, 0, MP.MAGIC); r[4] = 1; r[5] = kind; r[7] = 24; w16(r, 8, body.length); w16(r, 10, 1); w16(r, 12, 1); w32(r, 16, gen);
  r.set(body, 24); w32(r, 20, (~crc(crc(0xffffffff, r.subarray(4, 20)), body)) >>> 0); return r;
}
const who = new Uint8Array(4 + 28); who[0] = 1; w16(who, 2, 28); who.set([9, 8, 7, 6, 5, 4, 3, 2], 4); who[28] = 1; w16(who, 29, 1);
const g = new Uint8Array(readFileSync("tests/fixtures/advanced-song.bin")), songs = new Uint8Array(4 + g.length);
w16(songs, 2, g.length); songs.set(g, 4);
writeFileSync("build/host/advfix.prof", placeFrom(record(1, who, 1), record(2, songs, 2)));
' || f "the fixture's place"
ADVROUND=1 PROFIN=$H/advfix.prof AS=advround2 tests/run_arcave.sh advlook 4 14 > $H/advround2.log 2>&1
grep -q 'adv: round trip: 364 B read and written again, the same' $H/advround2.log || f "the fixture read and written again: $(grep 'round trip' $H/advround2.log)"
rm -f $H/advstep.prof
PROFOUT=$H/advstep.prof tests/run_arcave.sh advstep 4 13 > $H/advstep.log 2>&1 || f "advstep did not run"
for w in 'put on track 1, bar 1, step 0: note 60' 'track 1 bar 1 step 0: note 60 taken off' 'undone (1 notes back)' 'track 1 bar 1 step 1: pitch 62' 'track 1 bar 1 step 1: LENGTH  3/64' \
         'track 1 bar 1 step 1: LEVEL  84' 'track 1 bar 1 step 1: TONE  4' 'track 1 bar 1 step 1: REPEATS  3' 'track 1 bar 1 step 1: TIMING  +3' 'put on track 1, bar 1, step 2: note 62' \
         'track 1 bar 1 step 3: CHANCE  50 %' 'put on track 0, bar 1, step 4: THUD 0' 'track 0 bar 1 step 4: hit 2' 'says A HIT HAS ITS OWN LENGTH' \
         'the step in hand: bar 2 step 0' 'track 0 bar 1 step 4: RECORDING SNAPS TO  TRIPLETS' 'plays track 1 note 67 (level 84, tone 4, 3 times)' \
         'plays track 1 note 67 again' 'track 1 note 62 left out (chance)' 'recorded on track 0, bar 1, step 1: THUD 0 (tick 32)' \
         'KEEP: kept as YOUR SONG (230 B, 7 notes, 2 bars)'; do
    grep -qF "adv: $w" $H/advstep.log || f "advstep: no \"$w\""
done
[ "$(grep -c 'adv: put on track 1, bar 1, step 1' $H/advstep.log)" = 2 ] || f "advstep: the chord is not two notes on step 1"
[ "$(sed -n '/KEEP: kept/,$p' $H/advstep.log | grep -c 'adv: plays track 1 note 62 (level 84, tone 4, 3 times)')" -ge 2 ] || f "advstep: the jukebox does not play the edited notes"
[ "$(grep -c 'adv: plays track 1 note 62 (level 84' $H/advstep.log)" -gt 3 ] || f "advstep: the 50 % note is never played"
ADVROUND=1 PROFIN=$H/advstep.prof AS=advround3 tests/run_arcave.sh advlook 4 14 > $H/advround3.log 2>&1
grep -q 'adv: round trip: 230 B read and written again, the same' $H/advround3.log || f "advstep's song read and written again: $(grep 'round trip' $H/advround3.log)"
for v in 0 1 2 3; do tests/run_arcave.sh advtone$v 4 13 > $H/advtone$v.log 2>&1 || f "advtone$v did not run"; done
python3 tests/adv_heard.py $H || f "a note's LEVEL or TONE is not heard"
rm -f $H/advtabs.prof
PROFOUT=$H/advtabs.prof tests/run_arcave.sh advtabs 4 13 > $H/advtabs.log 2>&1 || f "advtabs did not run"
for w in 'VOICE' 'track 1 SOUND CLANG' 'track 1 OCTAVE -1' 'track 2 MOVE TREMOLO' 'track 3 muted' 'track 3 alone' \
         'track 3 level 6 pan 11 echo 3 reverb 4' 'track 3 plays' 'THE KIT' 'the KIT is now MACHINE' 'hit 3 stops hit 4' \
         'the KIT: CLOSED PAN LEFT 2' 'the KIT is now SMALL STONES' 'the KIT: CLOSED PAN RIGHT 3' 'KEEP: kept as YOUR SONG (204 B, 3 notes, 2 bars)'; do
    grep -qF "adv: $w" $H/advtabs.log || f "advtabs: no \"$w\""
done
[ "$(grep -c 'adv: the KIT is now' $H/advtabs.log)" = 3 ] || f "advtabs: HOME at the ask loaded another kit"
ADVROUND=1 PROFIN=$H/advtabs.prof AS=advround4 tests/run_arcave.sh advlook 4 14 > $H/advround4.log 2>&1
grep -q 'adv: round trip: 204 B read and written again, the same' $H/advround4.log || f "advtabs' song read and written again: $(grep 'round trip' $H/advround4.log)"
grep -q 'adv: track 2: PLUCK, tone 1, octave 0, move 2/0, .*, muted$' $H/advround4.log && grep -q 'adv: the KIT: MACHINE, changed' $H/advround4.log || f "advtabs: track 2's settings or the changed kit not read back"
for n in advv1 advv2 advv3 advv4 advv5 advk0 advk1 advk2 advk3 advk4; do tests/run_arcave.sh $n 4 13 > $H/$n.log 2>&1 || f "$n did not run"; done
python3 tests/adv_voice_level.py $H || f "a track's or a hit's settings not as measured"
EUTEST=1 AS=eutest tests/run_arcave.sh advlook 4 13 > $H/eutest.log 2>&1 || f "EUTEST did not run"
python3 tests/adv_euclid.py $H/eutest.log || f "EUCLID's even spreading"
rm -f $H/adveuclid.prof
PROFIN=$H/advstep.prof PROFOUT=$H/adveuclid.prof tests/run_arcave.sh adveuclid 4 14 > $H/adveuclid.log 2>&1 || f "adveuclid did not run"
for w in 'says STOP RECORDING TO USE EUCLID' 'euclid: track 1 (your notes), hits 5 steps 8 turn 1 loose 4, more 0 0 0 0, stretched, variation 1: 5 notes' \
         'euclid: track 1 (your notes), hits 5 steps 8 turn 1 loose 4, more 0 0 2 4, run on, variation 0: 10 notes' \
         'euclid: your pattern is back (5 notes)' 'euclid: track 0 ALL HITS, hits 4 steps 16 turn 2 loose 0, more 4 3 0 0' \
         'euclid: your pattern is back (2 notes)' 'KEEP: kept as YOUR SONG (230 B, 7 notes, 2 bars)'; do
    grep -qF "adv: $w" $H/adveuclid.log || f "adveuclid: no \"$w\""
done
ADVROUND=1 PROFIN=$H/advstep.prof AS=eu_a tests/run_arcave.sh advlook 4 14 > $H/eu_a.log 2>&1
ADVROUND=1 PROFIN=$H/adveuclid.prof AS=eu_b tests/run_arcave.sh advlook 4 14 > $H/eu_b.log 2>&1
a=$(grep "YOUR SONG's bytes" $H/eu_a.log); b=$(grep "YOUR SONG's bytes" $H/eu_b.log)
[ -n "$a" ] && [ "$a" = "$b" ] || f "adveuclid: the pattern given back is not advstep's song byte for byte"
RHYTEST=1 AS=rhytest tests/run_arcave.sh advlook 4 13 > $H/rhytest.log 2>&1 || f "RHYTEST did not run"
python3 tests/adv_rhythms.py $H/rhytest.log || f "a rhythm is not laid as ADVANCED.md's table says"
rm -f $H/advrhythm.prof
PROFIN=$H/advstep.prof PROFOUT=$H/advrhythm.prof tests/run_arcave.sh advrhythm 4 14 > $H/advrhythm.log 2>&1 || f "advrhythm did not run"
[ "$(grep -c 'adv: the bar: .* (7 notes, sum 1585be25)' $H/advrhythm.log)" = 12 ] || f "advrhythm: a bar changed and changed back lost or moved a note"
for w in 'SONG' 'the bar: 10 EIGHTHS (7 notes' 'hears RUCHENITSA' 'hears track 1 note 60, step 4' 'asks: this rhythm is in 7, set the song'"'"'s bar to 7 EIGHTHS?' \
         'the bar: 7 EIGHTHS (7 notes' 'rhythm RUCHENITSA laid on track 1, bar 1: 3 notes, in time; euclid hits 3 steps 7 turn 4' \
         'asks: this rhythm suits the WOOD AND SKIN, load it?' 'rhythm SON CLAVE 3-2 laid on track 0, bar 1: 5 notes, stretched' 'undone (2 notes back)' \
         'the bar: 16 SIXTEENTHS (5 notes' 'rhythm SON CLAVE 3-2 laid on track 0, bar 1: 5 notes, in time' 'KEEP: kept as YOUR SONG (238 B, 10 notes, 2 bars)'; do
    grep -qF "adv: $w" $H/advrhythm.log || f "advrhythm: no \"$w\""
done
[ "$(grep -c 'adv: the KIT is now' $H/advrhythm.log)" = 0 ] || f "advrhythm: HOME at the kit's question loaded the kit"
[ "$(grep -c 'asks: this rhythm suits' $H/advrhythm.log)" = 1 ] || f "advrhythm: the kit offered more than once"
ADVROUND=1 PROFIN=$H/advrhythm.prof AS=advround5 tests/run_arcave.sh advlook 4 14 > $H/advround5.log 2>&1
grep -q 'adv: round trip: 238 B read and written again, the same' $H/advround5.log || f "advrhythm's song read and written again: $(grep 'round trip' $H/advround5.log)"
CRYSTALTEST=1 AS=crystal tests/run_arcave.sh advlook 4 13 > $H/crystal.log 2>&1 || f "CRYSTALTEST did not run"
for w in 'crystal: calm 3 s: blue-green' 'crystal: a spike of 95 %: red' 'red for' 'then blue-green' \
         'a spike (red), then the jukebox starts a song: blue-green' 'a spike (red), then the dish'"'"'s PLAY: blue-green'; do
    grep -qF "$w" $H/crystal.log || f "the crystal after a spike: no \"$w\" ($(grep 'crystal:' $H/crystal.log | head -4))"
done
ms=$(sed -n 's/.*red for \([0-9]*\) ms.*/\1/p' $H/crystal.log)
[ -n "$ms" ] && [ "$ms" -ge 1500 ] && [ "$ms" -le 3000 ] || f "the crystal stayed red ${ms:-?} ms after a spike, not 1.5 to 3 s"
grep -q 'the most since power-on 95 %' $H/crystal.log || f "the ABOUT page's most since power-on lost the spike"
rm -f $H/advbars.prof
PROFOUT=$H/advbars.prof tests/run_arcave.sh advbars 4 13 > $H/advbars.log 2>&1 || f "advbars did not run"
for w in 'THE BARS' 'track 1 bar 2 names pattern A' 'the song is 3 bars' 'track 1 bar 3 names pattern A' 'put on track 1, bar 3, step 1: note 64' \
         'track 1 bar 2 a copy of its own, bar 2: pattern B (2 notes)' 'track 1 bar 2 copied onto bar 3: pattern C (2 notes)' 'track 1 bar 3 is a rest' \
         'KEEP: kept as YOUR SONG (108 B, 6 notes, 3 bars)'; do
    grep -qF "adv: $w" $H/advbars.log || f "advbars: no \"$w\""
done
[ "$(sed -n '/adv: plays$/,/adv: stopped/p' $H/advbars.log | grep -c 'adv: plays track 1 note 64')" -ge 3 ] || f "advbars: pattern A changed is not heard in every bar that names it"
! grep -q 'adv: VOICE' $H/advbars.log || f "advbars: EDIT on THE BARS opened the tabs"
ADVROUND=1 PROFIN=$H/advbars.prof AS=advround6 tests/run_arcave.sh advlook 4 14 > $H/advround6.log 2>&1
grep -q 'adv: round trip: 108 B read and written again, the same' $H/advround6.log || f "advbars' song read and written again: $(grep 'round trip' $H/advround6.log)"
SAN=1 EFXPAIRS=1 AS=efxpairs tests/run_arcave.sh advlook 4 13 > $H/efxpairs.log 2>&1 || f "EFXPAIRS did not run"
grep -q 'efx pairs: 168 pairs sounded in order (28 ruled out)' $H/efxpairs.log && ! grep -qE 'runtime error|AddressSanitizer' $H/efxpairs.log ||
    f "the two chambers: a pair of EFFECTs wrote out of bounds or did not sound: $(grep -E 'efx pairs|runtime error|AddressSanitizer' $H/efxpairs.log | head -3)"
rm -f $H/advcham.prof
PROFIN=$H/advstep.prof PROFOUT=$H/advcham.prof tests/run_arcave.sh advcham 4 14 > $H/advcham.log 2>&1 || f "advcham did not run"
for w in 'adv: CHAMBERS' 'adv: chamber 1: FLANGE' 'adv: says @ IS OUT: IT NEEDS THE SHORT DELAY'"'"'S ROOM' 'adv: chamber 2: PHASER (stepped over one the other chamber rules out)' \
         'sound: the song'"'"'s second chamber now 3' 'adv: chambers: send 5 (track 1), 1 FLANGE 8, 2 PHASER 6, echo 4/16 back 5, reverb 3, drive 3' \
         'adv: KEEP: kept as YOUR SONG (230 B, 7 notes, 2 bars)'; do
    grep -qF "$w" $H/advcham.log || f "advcham: no \"$w\""
done
ADVROUND=1 PROFIN=$H/advcham.prof AS=advround7 tests/run_arcave.sh advlook 4 14 > $H/advround7.log 2>&1
grep -q 'adv: round trip: 230 B read and written again, the same' $H/advround7.log || f "advcham's song read and written again: $(grep 'round trip' $H/advround7.log)"
rm -f $H/advsong.prof
ADVHELP=1 PROFOUT=$H/advsong.prof tests/run_arcave.sh advsong 4 13 > $H/advsong.log 2>&1 || f "advsong did not run"
for w in 'card 2' 'card 4' 'the cards closed' 'song: tempo 91, swing 60 %, keys C MAJOR PENTA' 'song: tempo 91, swing 60 %, keys D MAJOR' \
         'put on track 1, bar 1, step 1: note 62' 'plays track 1 note 62 swung 4 ticks' 'song: tempo 91, swing 60 %, keys  ALL KEYS' \
         'put on track 1, bar 1, step 2: note 53' 'KEEP: kept as YOUR SONG (96 B, 3 notes, 2 bars)'; do
    grep -qF "adv: $w" $H/advsong.log || f "advsong: no \"$w\""
done
grep -q 'settings 0 saved' $H/advsong.log || f "advsong: the cards seen were not saved"
! grep -q 'plays track 1 note 60 swung' $H/advsong.log || f "advsong: a note on the beat was swung"
ADVROUND=1 PROFIN=$H/advsong.prof AS=advround8 tests/run_arcave.sh advlook 4 14 > $H/advround8.log 2>&1
grep -q 'adv: round trip: 96 B read and written again, the same' $H/advround8.log || f "advsong's song read and written again: $(grep 'round trip' $H/advround8.log)"
WIDE=160 AS=advbarswide tests/run_arcave.sh advbars 4 13 > $H/advbarswide.log 2>&1 || f "the advanced dish's pages in the wide build (docs/WIDE.md): $(tail -3 $H/advbarswide.log)"
rm -f $H/advheld.prof
PROFOUT=$H/advheld.prof tests/run_arcave.sh advheld 4 13 > $H/advheld.log 2>&1 || f "advheld did not run"
for w in 'track 1 bar 1 step 0: held for 3 steps' 'the step in hand: bar 1 step 3' \
         'euclid: track 1 (your notes), hits 2 steps 16 turn 0 loose 0, more 0 0 0 0, stretched, variation 0: 2 notes' \
         'track 1 bar 1 step 15: held for 6 steps' 'the step in hand: bar 2 step 5' 'plays track 1 note 60 held (72 ticks)' \
         'plays track 1 note 64 held (144 ticks)' 'track 1 lets a held note go, tick 504 of the song' \
         'track 1 bar 1 copied onto bar 2: pattern C (3 notes)' 'KEEP: kept as YOUR SONG (114 B, 6 notes, 2 bars)'; do
    grep -qF "adv: $w" $H/advheld.log || f "advheld: no \"$w\""
done
ADVROUND=1 PROFIN=$H/advheld.prof AS=advround9 tests/run_arcave.sh advlook 4 14 > $H/advround9.log 2>&1
grep -q 'adv: round trip: 114 B read and written again, the same' $H/advround9.log || f "advheld's song read and written again: $(grep 'round trip' $H/advround9.log)"
[ "$(sed -n '/KEEP: kept/,$p' $H/advheld.log | grep -c 'held (72 ticks)')" -ge 1 ] || f "advheld: the kept song's notes are not held at the jukebox"
echo "adv_test: passed"
