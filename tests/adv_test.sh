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
echo "adv_test: passed"
