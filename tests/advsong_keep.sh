#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# KEEP of a normal song over an ADVANCED YOUR SONG asks first (F8 stage 0, docs/ADVANCED.md): the host game starts with a
# rock whose YOUR SONG is tests/fixtures/advanced-song.bin (PROFIN), records a new song at the dish as keepask.txt does,
# PLAY: KEEP asks (nothing kept, the ADVANCED song still there while REC says no), PLAY, PLAY: yes, kept.
#   sh tests/advsong_keep.sh
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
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
const who = new Uint8Array(4 + 28); who[0] = 1; w16(who, 2, 28);
who.set([9, 8, 7, 6, 5, 4, 3, 2], 4); [..."PEBBLE"].forEach((c, i) => { who[12 + i] = c.charCodeAt(0); }); who[28] = 1; w16(who, 29, 1);
const g = new Uint8Array(readFileSync("tests/fixtures/advanced-song.bin")), songs = new Uint8Array(4 + g.length);
w16(songs, 2, g.length); songs.set(g, 4);
writeFileSync("build/host/advkeep.prof", placeFrom(record(1, who, 1), record(2, songs, 2)));
' || exit 1
rm -f build/host/advkeep.out.prof
AS=advkeep PROFIN=build/host/advkeep.prof PROFOUT=build/host/advkeep.out.prof tests/run_arcave.sh keepask 4 2 > build/host/advkeep.log 2>&1 || exit 1
grep -q '^sound' build/host/advkeep.log || { echo "advsong_keep: the run did not finish"; exit 1; }
# asked first, about the ADVANCED song (made in 3), before 36 s; nothing kept before the second PLAY's yes (37 s), kept once then
grep -qE "^ *3[0-6][0-9]{3} ms  keep: asked before replacing YOUR SONG \(made in 3\)" build/host/advkeep.log || { echo "advsong_keep: KEEP did not ask about the ADVANCED song"; exit 1; }
n=$(grep -c "KEEP AS A SONG: the jukebox.s song as YOUR SONG: kept" build/host/advkeep.log)
[ "$n" = 1 ] || { echo "advsong_keep: kept $n times (want once, after asking)"; exit 1; }
grep -qE "^ *370[0-9]{2} ms  KEEP AS A SONG.*kept" build/host/advkeep.log || { echo "advsong_keep: not kept at the yes (37 s)"; exit 1; }
! grep -qE "^ *3[0-6][0-9]{3} ms  KEEP AS A SONG.*kept" build/host/advkeep.log || { echo "advsong_keep: kept without asking"; exit 1; }
echo "advsong_keep: KEEP asked before a normal song replaced the ADVANCED YOUR SONG; kept at the yes"
