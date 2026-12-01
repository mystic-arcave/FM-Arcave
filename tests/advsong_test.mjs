// SPDX-License-Identifier: GPL-3.0-only
// An ADVANCED song in YOUR SONG's place (F8 stage 0, docs/ADVANCED.md, "Decisions that must be fixed before the first
// public release", 3): this firmware cannot play one yet, so it must keep it, never take it for the jukebox's take, and
// say so. With the browser build as the FM-1 (as tests/profile_test.mjs) and tests/fixtures/advanced-song.bin (written
// by tests/fixtures/make-advanced-song.mjs from ADVANCED.md's tables), the song survives byte for byte:
//   a start; a save (and the start after it); the jukebox playing it as it is, NOW PLAYING saying MADE WITH A NEWER
//   FM-ARCAVE; KEEP AS A SONG of the MUSIC ROOM LOOP at the pool; PLAY WITH MY FM-1 there and back (the rock read over
//   the link, played in the page's game, what changed sent back); a SAVES backup (BACK UP MY ROCK) and its put-back onto
//   another FM-1 and into the browser's game; the install page's BACK UP FIRST.
// And the take is never it: the save's take stays the take. (KEEP of a normal song over it asking first: the host,
// tests/advsong_keep.sh.)
//   node tests/advsong_test.mjs            (after web/emu/build.sh)
import { readFileSync } from "node:fs";
import { Game, Fm1Save, Backups, backupAll, MP, readPlace, songsOf, packRock, unpackRock, rockAbout, rockPieces, placeFrom, placeChanges } from "../web/emu/saves.js";
import { advancedSong } from "./fixtures/make-advanced-song.mjs";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const same = (a, b) => !!a && !!b && a.length === b.length && a.every((v, i) => v === b[i]);
const le16 = (u, i) => u[i] | u[i + 1] << 8;
const w16 = (u, i, v) => { u[i] = v & 255; u[i + 1] = v >> 8 & 255; }, w32 = (u, i, v) => { w16(u, i, v & 0xffff); w16(u, i + 2, v >>> 16); };
const crcRun = (c, u) => { for (const b of u) { c ^= b; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xedb88320 : 0); } return c >>> 0; };
const ERASED = () => new Uint8Array(MP.LEN).fill(255);

// ---------------------------------------------------------------- the fixture
const ADV = new Uint8Array(readFileSync("tests/fixtures/advanced-song.bin"));
if (!same(ADV, advancedSong())) fail("tests/fixtures/advanced-song.bin is not what make-advanced-song.mjs writes");
if (ADV[0] !== 40 || ADV[21] !== 3 || ADV.length > MP.SONG_MAX) fail("the fixture: not a 40-byte head, made in 3, within 1,904 bytes");
for (let at = ADV[0], k = 0; k < ADV[1]; k++) { if (ADV[at + 11] !== 1) fail(`the fixture: part ${k} not in layout 1`); at += ADV[at] + le16(ADV, at + 4) * ADV[at + 6]; }

async function fm(store, place) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
  new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).set(place || ERASED());
  ex.web_boot();
  return { ex };
}
const storeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_store(), f.ex.web_store_len()).slice();
const placeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_prof(), MP.LEN).slice();
const about = (f, i) => f.ex.web_prof_about(i);
function play(f, ms) { for (let t = 0; t < ms; t += 10) f.ex.web_render(441); }
const song0 = (place) => { const p = readPlace(place); return p.songs ? songsOf(p.songs.body)[0] : null; };
const song1 = (place) => { const p = readPlace(place); return p.songs ? songsOf(p.songs.body)[1] : null; };
function record(kind, body, gen, writer = 1) {
  const r = new Uint8Array(24 + body.length);
  w32(r, 0, MP.MAGIC); r[4] = 1; r[5] = kind; r[7] = 24; w16(r, 8, body.length); w16(r, 10, writer); w16(r, 12, 1); w32(r, 16, gen);
  r.set(body, 24);
  w32(r, 20, (~crcRun(crcRun(0xffffffff, r.subarray(4, 20)), body)) >>> 0);
  return r;
}
function songsBody(a, b) {   // [song][0][length][bytes] for each, song 1 first
  const out = new Uint8Array((a ? 4 + a.length : 0) + (b ? 4 + b.length : 0));
  let at = 0;
  for (const [s, g] of [[0, a], [1, b]]) if (g) { out[at] = s; w16(out, at + 2, g.length); out.set(g, at + 4); at += 4 + g.length; }
  return out;
}

// ---------------------------------------------------------------- a rock that has played: its save and place (as profile_test's move)
const game = new Game(WASM);
const probe = await fm(null);
const PART = (i) => probe.ex.web_save_part(i);
const SIZE = probe.ex.web_save_size(), P = PART(3), R = PART(2);
const seed = () => { const b = new Uint8Array(192), v = new DataView(b.buffer); v.setUint32(0, 0x41434156, true); b[6] = 4; b[10] = 90; b[11] = 2; return b; };
const S = (await game.upgrade(seed())).slice(0, SIZE);
S.fill(0, P + 65, P + 84);
S[9] = 4; for (let k = 0; k < 4; k++) { S[12 + 2 * k] = 4 * k + 2; S[13 + 2 * k] = 3 + k; }   // (the jukebox's take: four notes)
S[P] = 1; S[P + 1] = 1 | 8; S[P + 2] = 7; S[P + 3] = 1; [..."PEBBLE"].forEach((c, i) => { S[P + 4 + i] = c.charCodeAt(0); });
S[R] = 3; S[R + 1] = 1; S[R + 2] = 9; S[R + 3] = 4; S[R + 7] = 110;   // (the room: 4 bars, 110 BPM, hits below)
{
  const L = R + PART(5), hits = [[0, 0, 3, 200], [96, 2 << 4 | 4, 5, 120], [192, 0 << 4 | 1, 0, 90], [384, 2 << 4 | 4, 7, 255]];
  hits.forEach(([t, ik, deg, vel], i) => { w16(S, L + 6 * i, t); S[L + 6 * i + 2] = ik; S[L + 6 * i + 3] = deg; S[L + 6 * i + 4] = vel; S[L + 6 * i + 5] = 0x23; });
  w16(S, R + PART(4), hits.length);
  for (let i = 0; i < 4; i++) { S[R + PART(8) + 8 * i] = 11 + i; S[R + PART(8) + 8 * i + 1] = 8; }
}
let BASE;
{
  const f = await fm(S); play(f, 2500); f.ex.web_save_now(); play(f, 200);
  const pl = readPlace(placeOf(f));
  if (!pl.prof || !pl.songs || !song0(placeOf(f)) || !song1(placeOf(f))) fail("the rock's move: no profile or no songs");
  // the same rock, its YOUR SONG an ADVANCED one (as if made by a newer FM-ARCAVE, kept, the FM-1 since updated back)
  BASE = { store: storeOf(f), normal: placeOf(f), place: placeFrom(pl.prof.bytes, record(2, songsBody(ADV, song1(placeOf(f))), pl.songs.gen + 1)) };
  if (!same(song0(BASE.place), ADV)) fail("the place made for the test does not hold the fixture");
}

// ---------------------------------------------------------------- 1. a start, a save, the start after it; never the take
{
  const f = await fm(BASE.store, BASE.place); play(f, 2500);
  if (!same(song0(placeOf(f)), ADV)) fail("a start: YOUR SONG is not the ADVANCED song any more");
  if (about(f, 12) !== 4) fail(`a start: the take is ${about(f, 12)} notes, not the save's 4 (pr_take_from took the ADVANCED song?)`);
  f.ex.web_save_now(); play(f, 300);
  if (!same(song0(placeOf(f)), ADV)) fail("a save: YOUR SONG changed");
  const g = await fm(storeOf(f), placeOf(f)); play(g, 2500); g.ex.web_save_now(); play(g, 300);
  if (!same(song0(placeOf(g)), ADV) || about(g, 12) !== 4) fail("the start after the save: YOUR SONG changed, or the take did");
  // an ADVANCED song whose bytes would pass for a take if layout 1 were read as 0 (one track, pattern 0 only, notes on the
  // take's steps and keys): only the layout keeps it from becoming the take (pr_take_from's own check, held here)
  const one = new Uint8Array(40 + 44 + 3 * 4);
  one.set(ADV.subarray(0, 40)); one[1] = 1;
  one[40] = 44; w16(one, 42, 1); w16(one, 44, 3); one[46] = 4; one[48] = 12; one[49] = 8; one[50] = 32; one[51] = 1;   // (a melody track in layout 1)
  one[52 + 14] = 1; for (let b = 0; b < 16; b++) one[52 + 16 + b] = b < 4 ? 0 : 255;
  [[0, 72], [96, 74], [192, 76]].forEach(([t, n], i) => { w16(one, 84 + 4 * i, t); one[86 + 4 * i] = 100; one[87 + 4 * i] = n; });
  const h = await fm(BASE.store, placeFrom(readPlace(BASE.place).prof.bytes, record(2, songsBody(one, song1(BASE.place)), 7))); play(h, 2500);
  h.ex.web_save_now(); play(h, 300);
  if (about(h, 12) !== 4 || !same(song0(placeOf(h)), one)) fail(`a take-shaped ADVANCED song: the take is ${about(h, 12)} notes (want the save's 4), or the song changed`);
}
ok("an ADVANCED YOUR SONG through a start, a save and the start after it: byte for byte; the take stays the save's four notes (never the ADVANCED song, not even one shaped like a take)");

// ---------------------------------------------------------------- 2. the jukebox plays it as it is, and says so
{
  const f = await fm(BASE.store, BASE.place); play(f, 2500);
  f.ex.web_to_cave(); play(f, 300); f.ex.web_enc(1, -1); play(f, 200); f.ex.web_enc(1, 1); play(f, 100);
  if (about(f, 4) !== 1) fail(`the jukebox: YOUR SONG not played as it is (MY SONG ${about(f, 4)})`);
  if (about(f, 15) !== 0) fail("the jukebox: NOW PLAYING says MADE WITH A NEWER FM-ARCAVE for a song this firmware plays (stage 1)");
  if (about(f, 12) !== 4) fail("the jukebox: the take changed");
  const h0 = about(f, 16);
  play(f, 3000);
  if (!(about(f, 17) & 1) || about(f, 16) - h0 < 10) fail(`the jukebox: the ADVANCED song is not heard (${about(f, 16) - h0} notes in 3 s)`);
  f.ex.web_save_now(); play(f, 300);
  if (!same(song0(placeOf(f)), ADV)) fail("the jukebox: YOUR SONG changed after playing it");
  // a song in a layout newer still (2): kept, silence, and the second line says so
  const nw = ADV.slice(); for (let at = nw[0], k = 0; k < nw[1]; k++) { nw[at + 11] = 2; at += nw[at] + le16(nw, at + 4) * nw[at + 6]; }
  const z = await fm(BASE.store, placeFrom(readPlace(BASE.place).prof.bytes, record(2, songsBody(nw, song1(BASE.place)), 8))); play(z, 2500);
  z.ex.web_to_cave(); play(z, 300); z.ex.web_enc(1, -1); play(z, 200); z.ex.web_enc(1, 1); play(z, 100);
  if (about(z, 4) !== 1 || about(z, 15) !== 1) fail(`a song in layout 2: played as it is ${about(z, 4)}, the second line ${about(z, 15)}`);
  z.ex.web_save_now(); play(z, 300);
  if (!same(song0(placeOf(z)), nw)) fail("a song in layout 2 changed");
  // the same rock with its own normal YOUR SONG: the take, no second line
  const n = await fm(BASE.store, BASE.normal); play(n, 2500);
  n.ex.web_to_cave(); play(n, 300); n.ex.web_enc(1, -1); play(n, 200); n.ex.web_enc(1, 1); play(n, 100);
  if (about(n, 4) !== 0 || about(n, 15) !== 0) fail(`a normal YOUR SONG: played as it is ${about(n, 4)}, the second line ${about(n, 15)}`);
}
ok("the jukebox's list: the ADVANCED YOUR SONG played (stage 1: heard, no second line), kept after; a song in a layout newer still: silence and MADE WITH A NEWER FM-ARCAVE, kept; a normal YOUR SONG: the take, no second line");

// ---------------------------------------------------------------- 3. KEEP AS A SONG of the MUSIC ROOM LOOP at the pool
{
  const f = await fm(BASE.store, BASE.place); play(f, 2500);
  const tap = (b) => { f.ex.web_buttons(1 << b); play(f, 60); f.ex.web_buttons(0); play(f, 60); };
  const gen = about(f, 6);
  f.ex.web_to_room(); play(f, 300); f.ex.web_room_open(4); play(f, 300);
  // THE PATH first (THE LAUNCHER, 2026-12-01: KEEP AS A SONG writes the path out; the old room's loop came in as a
  // slab in each instrument's slot 1): SEQ, ROOTS' slot 1 on bars 1-4 (PRESETS, EDIT copies on), ALGORITHM twice to
  // the MUSHROOM RACK, the first bottom key (bar 1), the same; HOME (ALL FOUR) and back to the pool
  tap(11); f.ex.web_enc(6, 1); play(f, 60); tap(6); tap(6); tap(6);
  f.ex.web_enc(1, 1); play(f, 60); f.ex.web_enc(1, 1); play(f, 60);
  f.ex.web_keys(1); play(f, 60); f.ex.web_keys(0); play(f, 60);
  f.ex.web_enc(6, 1); play(f, 60); tap(6); tap(6); tap(6);
  tap(8); play(f, 300); f.ex.web_room_open(4); play(f, 300);
  tap(6);
  for (let i = 0; i < 25; i++) { f.ex.web_enc(0, 1); play(f, 50); }
  for (let i = 0; i < 2; i++) { f.ex.web_enc(0, -1); play(f, 50); }
  tap(12); tap(12); play(f, 300);
  if (!(about(f, 6) > gen)) fail("KEEP AS A SONG at the pool: the songs' record was not written");
  if (!same(song0(placeOf(f)), ADV)) fail("KEEP AS A SONG at the pool: the ADVANCED YOUR SONG changed");
  if (song1(placeOf(f))[21] !== 2) fail("KEEP AS A SONG at the pool: the MUSIC ROOM LOOP is not the room's");
}
ok("KEEP AS A SONG of the MUSIC ROOM LOOP at the pool: the songs' record written again, the ADVANCED YOUR SONG in it byte for byte");

// ---------------------------------------------------------------- an FM-1 on a made-up MIDI port (as tests/profile_test.mjs)
let now = 0, Pt = null, link = null;
function port(F) {
  const toFm1 = [], input = { name: "FM-1 MIDI", onmidimessage: null };
  const output = { name: "FM-1 MIDI", send: (d, at) => {
    for (let k = 0; k + 2 < d.length || k === 0; k += 3) {
      const t = at === undefined ? now : at, i = toFm1.findIndex((x) => x[0] > t);
      toFm1.splice(i < 0 ? toFm1.length : i, 0, [t, d[k], d[k + 1], d[k + 2]]);
    }
  } };
  return { F, toFm1, input, access: { inputs: new Map([["i", input]]), outputs: new Map([["o", output]]), onstatechange: null } };
}
function run(ms) {
  for (let t = 0; t < ms; t++) {
    now++;
    if (Pt && Pt.F) {
      while (Pt.toFm1.length && Pt.toFm1[0][0] <= now) { const [, st, d1, d2] = Pt.toFm1.shift(); Pt.F.ex.web_midi(st, d1, d2); }
      Pt.F.ex.web_render(44);
      if (now % 10 === 0) Pt.F.ex.web_render(1);
      for (let v; (v = Pt.F.ex.web_midi_out()) >= 0;) Pt.input.onmidimessage?.({ data: [v & 255, v >> 8 & 127, v >> 16 & 127], target: Pt.input });
    }
    if (link && now % 20 === 0) link.tick();
  }
}
async function settle(p, what, ms = 60000) {
  let done = false, val, err;
  p.then((v) => { done = true; val = v; }, (e) => { done = true; err = e; });
  for (let t = 0; t < ms && !done; t += 5) { run(5); await null; await null; await null; }
  if (!done) fail(what + ": nothing after " + ms + " ms");
  if (err) throw err;
  return val;
}
const open = (F) => { Pt = port(F); link = new Fm1Save(Pt.access, { now: () => now }); return link; };

// ---------------------------------------------------------------- 4. PLAY WITH MY FM-1, there and back
{
  const F = await fm(BASE.store, BASE.place); run(1500);
  let f = open(F);
  const save = await settle(f.read(), "reading the FM-1's save");
  const prof = await settle(f.r.blob(116), "the profile's record"), songs = await settle(f.r.blob(117), "the songs' record");
  f.close(); run(400);
  const there = placeFrom(prof, songs);
  if (!same(song0(there), ADV)) fail("PLAY WITH MY FM-1: the songs' record did not come over as written");
  const page = await fm(save, there); play(page, 3000);                 // (the page's game, played a while)
  page.ex.web_to_cave(); play(page, 300); page.ex.web_enc(1, -1); play(page, 200); page.ex.web_enc(1, 1); play(page, 2000);
  page.ex.web_save_now(); play(page, 300);
  if (!same(song0(placeOf(page)), ADV)) fail("PLAY WITH MY FM-1: the page's game changed YOUR SONG");
  const back = placeChanges(there, placeOf(page));
  f = open(F);
  await settle(f.read(), "reading before sending back");
  for (const [k, x] of back) { const r = await settle(f.r.sendPiece(k, x), "piece " + k); if (r !== 1) fail(`sending back piece ${k}: answered ${r}`); }
  f.close(); run(2500);
  if (!same(song0(placeOf(F)), ADV)) fail("PLAY WITH MY FM-1: back on the FM-1, YOUR SONG is not the ADVANCED song");
  link = null;
}
ok("PLAY WITH MY FM-1: the rock read over the link, played in the page's game (the jukebox on it), what changed sent back; the ADVANCED YOUR SONG byte for byte on both");

// ---------------------------------------------------------------- 5. a SAVES backup, and its put-back
{
  const F = await fm(BASE.store, BASE.place); run(1500);
  let f = open(F);
  await settle(f.read(), "reading the FM-1's save");
  const prof = await settle(f.r.blob(116), "the profile's record"), songs = await settle(f.r.blob(117), "the songs' record");
  f.close(); run(400);
  const BACKUP = packRock(prof, songs), a = rockAbout(BACKUP);
  if (!a.ok || a.songs[0] !== "YOUR SONG") fail("BACK UP MY ROCK: " + JSON.stringify(a));
  const songsRec = unpackRock(BACKUP).find((r) => r.kind === MP.SONGS);
  if (!songsRec || !same(songsOf(songsRec.body)[0], ADV)) fail("BACK UP MY ROCK: the backup's YOUR SONG is not the ADVANCED song");
  // put back onto another FM-1 (its own rock, a normal YOUR SONG), both songs ticked
  const other = await fm(S); play(other, 2500); other.ex.web_save_now(); play(other, 200);
  if (same(song0(placeOf(other)), ADV)) fail("the other FM-1 already has the ADVANCED song");
  f = open(other);
  await settle(f.read(), "reading the other FM-1");
  for (const [k, x] of rockPieces(BACKUP, [true, true])) { const r = await settle(f.r.sendPiece(k, x), "piece " + k); if (r !== 1) fail(`PUT BACK piece ${k}: answered ${r}`); }
  f.close(); run(2500);
  if (!same(song0(placeOf(other)), ADV)) fail("PUT BACK onto another FM-1: YOUR SONG is not the ADVANCED song");
  const again = await fm(storeOf(other), placeOf(other)); play(again, 2500); again.ex.web_save_now(); play(again, 300);
  if (!same(song0(placeOf(again)), ADV) || about(again, 12) !== 4) fail("PUT BACK, then a start: YOUR SONG or the take changed");
  // and into the browser's game
  const r = await game.rockPut(storeOf(other), placeOf(other), rockPieces(BACKUP, [true, false]));
  if (r.r !== 1 || !same(song0(r.place), ADV)) fail("PUT BACK into the browser's game: YOUR SONG is not the ADVANCED song");
  link = null;
}
ok("BACK UP MY ROCK (the SAVES page's code): the ADVANCED YOUR SONG in the backup byte for byte; put back onto another FM-1 and into the browser's game, the same, and after a start there");

// ---------------------------------------------------------------- 6. the install page's BACK UP FIRST
{
  const F = await fm(BASE.store, BASE.place); run(1500);
  const mem = new Map(), storage = { getItem: (k) => (mem.has(k) ? mem.get(k) : null), setItem: (k, v) => mem.set(k, String(v)) };
  const list = new Backups(storage, () => 1764150000000);
  const f = open(F);
  const got = await settle(backupAll(f, list, game), "BACK UP BEFORE INSTALLING");
  run(500);
  if (!got.rock || got.rock.kind !== "rock") fail("the install page's backup: no rock");
  const songsRec = unpackRock(list.bytes(got.rock.id)).find((x) => x.kind === MP.SONGS);
  if (!songsRec || !same(songsOf(songsRec.body)[0], ADV)) fail("the install page's backup: its YOUR SONG is not the ADVANCED song");
  if (!same(song0(placeOf(F)), ADV)) fail("the install page's backup changed the FM-1's YOUR SONG");
  link = null;
}
ok("the install page's BACK UP FIRST: the rock kept in the SAVES list holds the ADVANCED YOUR SONG byte for byte; the FM-1's own untouched");
console.log("advsong_test: passed");
