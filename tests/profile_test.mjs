// SPDX-License-Identifier: GPL-3.0-only
// The Mystic Arcave profile in the game (firmware/src/arcave/ac_profrec.h; docs/PROFILE.md), with the browser build as
// the FM-1 and its place for the rock in memory as flash behaves (tests/profile_test.c tests the format itself):
//   node tests/profile_test.mjs            (after web/emu/build.sh)
// The move from real old saves (0.21-0.28, 0.29, this tree's), field by field, the jukebox's song and the room's loop
// as songs 1 and 2; the move again changes nothing; the move cut off by the power at each step, then started again; a
// profile a newer firmware wrote, rewritten here with everything this one does not know kept byte for byte; a damaged
// copy; a newer format (a guest rock, nothing written); a section it must understand; a third kind of record; the
// mirror played on by 0.29 (taken in; both changed: joined); the rock backed up and put back over the link (the
// SAVES page's code), a song ticked and one not; put back into the browser's game; a game backup put back leaving the
// rock as it is; a page's play kept into the rock once, not twice.
import { readFileSync } from "node:fs";
import { Game, Fm1Save, Backups, backupAll, MP, readPlace, sections, songsOf, songName, packRock, unpackRock, rockAbout, rockPieces, placeFrom, placeChanges } from "../web/emu/saves.js";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const same = (a, b) => !!a && !!b && a.length === b.length && a.every((v, i) => v === b[i]);
const le16 = (u, i) => u[i] | u[i + 1] << 8, le32 = (u, i) => (le16(u, i) | le16(u, i + 2) << 16) >>> 0;
const w16 = (u, i, v) => { u[i] = v & 255; u[i + 1] = v >> 8 & 255; }, w32 = (u, i, v) => { w16(u, i, v & 0xffff); w16(u, i + 2, v >>> 16); };
const crcRun = (c, u) => { for (const b of u) { c ^= b; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xedb88320 : 0); } return c >>> 0; };
const ERASED = () => new Uint8Array(MP.LEN).fill(255);

async function fm(store, place, cut) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
  new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).set(place || ERASED());
  if (cut !== undefined) ex.web_prof_cut(cut);
  ex.web_boot();
  return { ex };
}
const storeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_store(), f.ex.web_store_len()).slice();
const placeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_prof(), MP.LEN).slice();
const about = (f, i) => f.ex.web_prof_about(i);
function play(f, ms) { for (let t = 0; t < ms; t += 10) f.ex.web_render(441); }   // (10 ms of sound at a time: the game's clock)

// ---------------------------------------------------------------- an old save, as each version wrote it
const game = new Game(WASM);
const probe = await fm(null);
const PART = (i) => probe.ex.web_save_part(i);
const SIZE = probe.ex.web_save_size(), P = PART(3), R = PART(2), MACH = PART(0), INS = PART(1);
if (P + 84 !== MACH) fail(`prof_save_t is not 84 bytes before the ledges' slots (${P}, ${MACH})`);
const seed = () => { const b = new Uint8Array(192), v = new DataView(b.buffer); v.setUint32(0, 0x41434156, true); b[6] = 4; b[10] = 90; b[11] = 2; return b; };
const FULL = await game.upgrade(seed());
FULL.fill(0, P + 65, P + 84);                      // (FULL itself as a game backup from before: no stamp)
// the rock: PEBBLE, 345 tickets (900 won), the TOADSTOOL stone and the TOP HAT bought and worn, PINK on the yellow keys
function oldSave(len) {
  const s = FULL.slice(); s[4] = 3;                // (Français)
  s.fill(0, P + 65, P + 84); s[126] = s[127] = 0;  // (no stamp, no crystals counted in: no version before this one wrote them)
  s[11] = 3;                                       // (the text size: large, + 1)
  s[9] = 4; for (let k = 0; k < 4; k++) { s[12 + 2 * k] = 4 * k + 2; s[13 + 2 * k] = 3 + k; }   // (the jukebox's take: four notes)
  s[172] = 0b000111; s[173] = 0b010000;           // (CRYSTAL ROAD's crystals: 3 + 1 + 1)
  s[P] = 1; s[P + 1] = 1 | 8; s[P + 2] = 7; s[P + 3] = 1;
  [..."PEBBLE"].forEach((c, i) => { s[P + 4 + i] = c.charCodeAt(0); });
  w32(s, P + 20, 345); w32(s, P + 24, 900);
  s[P + 28] = 1 << 2; s[P + 30] = 1 << 6; s[P + 28 + 8] = 1 << 1;   // (stone 2, hat 6, key colour 1 owned)
  s[P + 44] = 2; s[P + 45] = 6; s[P + 48] = 1;    // (worn: the stone, the hat; the yellow keys' light)
  s[R] = len === SIZE ? 3 : 2; s[R + 1] = 1;   // (ROOM_VER: 3 since O28; older saves' rooms start as new, their loops still move)
  s[R + 2] = 9; s[R + 3] = 4; s[R + 7] = 110;   // (the room: minor pentatonic on A, 4 bars, 110 BPM)
  const L = R + PART(5), hits = [[0, 0, 3, 200], [96, 2 << 4 | 4, 5, 120], [192, 0 << 4 | 1, 0, 90], [384, 2 << 4 | 4, 7, 255], [0, 2 << 4, 2, 60]];
  hits.forEach(([t, ik, deg, vel], i) => { w16(s, L + 6 * i, t); s[L + 6 * i + 2] = ik; s[L + 6 * i + 3] = deg; s[L + 6 * i + 4] = vel; s[L + 6 * i + 5] = 0x23; });
  w16(s, R + PART(4), hits.length);
  for (let i = 0; i < 4; i++) { s[R + PART(8) + 8 * i] = 11 + i; s[R + PART(8) + 8 * i + 1] = 8; }
  return s.slice(0, len);
}
const OLD = { "0.21-0.28": oldSave(MACH), "0.29": oldSave(INS), "this tree's": oldSave(SIZE) };
const sec = (body, tag, fw) => { const s = sections(body) || []; const x = s.find((e) => e.tag === tag && (!fw || le16(e.data, 0) === fw)); return x ? x.data : null; };
function purse(body, cur) { const d = sec(body, 3); for (let i = 0; d && i + 12 <= d.length; i += 12) if (le16(d, i) === cur) return [le32(d, i + 4), le32(d, i + 8)]; return null; }
function owned(body, shelf) { const d = sec(body, 4); for (let i = 0; d && i + 2 <= d.length; i += 2 + d[i + 1]) if (d[i] === shelf) return [...d.subarray(i + 2, i + 2 + d[i + 1])]; return []; }
function worn(body, shelf) { const d = sec(body, 5); for (let i = 0; d && i + 2 <= d.length; i += 2) if (d[i] === shelf) return d[i + 1]; return -1; }

// ---------------------------------------------------------------- 1. the move, from each version's save
let MOVED = null;
for (const [ver, s] of Object.entries(OLD)) {
  const f = await fm(s);
  if (about(f, 3) || !about(f, 5)) fail(`${ver}: the place was not empty, or no songs to move`);
  play(f, 2500);
  const pl = readPlace(placeOf(f)), b = pl.prof && pl.prof.body;
  if (!b) fail(`${ver}: no profile written at the first save`);
  const who = sec(b, 1), name = String.fromCharCode(...who.subarray(8, 14));
  if (name !== "PEBBLE" || who[24] !== 1 || le16(who, 25) !== 1) fail(`${ver}: WHO: ${name}, named ${who[24]}, made by ${le16(who, 25)}`);
  if (!who.subarray(0, 8).some((x) => x)) fail(`${ver}: the profile has no id`);
  const t = purse(b, 1), c = purse(b, 2), pr = sec(b, 2);
  if (!t || t[0] !== 345 || t[1] !== 900) fail(`${ver}: tickets ${t}`);
  if (!c || c[0] !== 5 || c[1] !== 5) fail(`${ver}: crystals ${c}`);
  if (!pr || pr[0] !== 3 || pr[1] !== 2) fail(`${ver}: language and text size ${pr && [...pr]}`);
  if (owned(b, 0)[0] !== 4 || owned(b, 1)[0] !== 64 || owned(b, 4)[0] !== 2 || worn(b, 0) !== 2 || worn(b, 1) !== 6 || sec(b, 6)[0] !== 1)
    fail(`${ver}: owned, worn or keys: ${owned(b, 0)} ${owned(b, 1)} ${owned(b, 4)} ${worn(b, 0)} ${worn(b, 1)} ${sec(b, 6)[0]}`);
  const g = pl.songs && songsOf(pl.songs.body);
  if (!g || !g[0] || !g[1]) fail(`${ver}: the songs were not moved`);
  if (songName(g[0]) !== "" || g[0][1] !== 1 || le16(g[0], 24 + 4) !== 4 || g[0][21] !== 1 || le16(g[0], 14) !== 900) fail(`${ver}: song 1 (the jukebox's)`);
  if (songName(g[1]) !== "" || g[1][1] !== 2 || g[1][21] !== 2 || le16(g[1], 16) !== 4 * 384 || g[1][19] !== 9 || g[1][20] !== 1) fail(`${ver}: song 2 (the room's loop): ${[...g[1].subarray(0, 24)]}`);
  {   // the room's song: ROOTS' hits unpitched (128 + the sound), the RACK's the room's own notes, in time order, extras kept
    const p0 = 24, n0 = le16(g[1], p0 + 4), e0 = p0 + g[1][p0], p1 = e0 + n0 * 6, n1 = le16(g[1], p1 + 4), e1 = p1 + g[1][p1];
    if (g[1][p0 + 1] !== 2 || g[1][p1 + 1] !== 1 || le16(g[1], p1 + 2) !== 4 || n0 !== 2 || n1 !== 3) fail(`${ver}: the room's parts: roles, instrument, hits`);
    if (g[1][e0 + 2] !== 128 || g[1][e0 + 8] !== 129 || le16(g[1], e0 + 6) !== 192) fail(`${ver}: ROOTS' hits`);
    if (le16(g[1], e1) !== 0 || le16(g[1], e1 + 6) !== 96 || le16(g[1], e1 + 12) !== 384 || g[1][e1 + 3] !== 30 || g[1][e1 + 15] !== 127) fail(`${ver}: the RACK's hits in time order, velocities halved`);
    if (g[1][e1 + 2] !== 36 + 9 + 5 || (le16(g[1], e1 + 4) >> 4 & 63) !== 2) fail(`${ver}: a note of the room's scale, and its step kept in the extras: ${g[1][e1 + 2]}`);
  }
  const m = storeOf(f).subarray(P, P + 84);
  if (!m.subarray(65, 83).some((x) => x) || !same(m.subarray(75, 83), who.subarray(0, 8))) fail(`${ver}: the mirror has no stamp, or not the profile's id`);
  if (ver === "this tree's") MOVED = { store: storeOf(f), place: placeOf(f) };
}
ok("the move from saves of 0.21-0.28, 0.29 and this tree: name, tickets, crystals, language and text size, owned, worn, keys, field by field; the jukebox's song and the room's loop as songs 1 and 2; the mirror stamped with the profile's id");

// ---------------------------------------------------------------- 2. moved again: nothing changes
{
  const f = await fm(MOVED.store, MOVED.place), gen = f.ex.web_prof_gen();
  play(f, 3000); f.ex.web_save_now(); play(f, 200);
  if (!same(placeOf(f), MOVED.place) || f.ex.web_about(2) !== 345 || about(f, 5) || about(f, 7)) fail("a second start changed the place, or the rock, or said something");
  if (f.ex.web_prof_gen() !== gen) fail("a second start wrote to the place");
}
ok("started again from the moved save and place: nothing written, nothing said, the same rock");

// ---------------------------------------------------------------- 3. the move cut off by the power, then started again
{
  const s = OLD["0.29"];
  const f0 = await fm(s); play(f0, 2500);
  const want = readPlace(placeOf(f0));
  const n = want.prof.bytes.length + want.songs.bytes.length;
  for (const cut of [0, 5, 60, want.prof.bytes.length - 1, want.prof.bytes.length + 4, want.prof.bytes.length + 30, n - 1]) {
    const f = await fm(s, null, cut); play(f, 2500);
    const left = placeOf(f), half = readPlace(left);
    // the power gone at that moment: the game's save was never written either. Started again from the same save:
    const g = await fm(s, left); play(g, 2500);
    const p = readPlace(placeOf(g));
    if (!p.prof || !same(sec(p.prof.body, 3), sec(want.prof.body, 3)) || !same(sec(p.prof.body, 4), sec(want.prof.body, 4))) fail(`cut at ${cut}: the profile after starting again`);
    if (!p.songs || !same(p.songs.body, want.songs.body)) fail(`cut at ${cut}: the songs after starting again: ${p.songs ? p.songs.body.length : "none"} vs ${want.songs.body.length}; recs ${JSON.stringify(p.recs.map((r) => [r.st, r.kind, r.gen]))}; half ${JSON.stringify(half.recs.map((r) => [r.st, r.kind, r.gen]))}; move ${about(g, 5)}`);
    if (half.prof && !same(sec(half.prof.body, 1).subarray(0, 8), sec(p.prof.body, 1).subarray(0, 8))) fail(`cut at ${cut}: the rock's id changed though its profile was whole`);
    if (about(g, 7)) fail(`cut at ${cut}: a banner on the start after (${about(g, 7) - 1})`);
  }
}
ok("the move cut off by the power at the erase, in the body, in the head, before the magic, between the profile and the songs: started again, the same profile and songs, nothing said");

// ---------------------------------------------------------------- a record as another firmware writes it
function record(kind, body, gen, writer = 2, format = 1, hlen = 24) {
  const r = new Uint8Array(hlen + body.length);
  w32(r, 0, MP.MAGIC); r[4] = format; r[5] = kind; r[7] = hlen; w16(r, 8, body.length); w16(r, 10, writer); w16(r, 12, 1); w32(r, 16, gen);
  for (let i = 24; i < hlen; i++) r[i] = 0xC0 + i;
  r.set(body, hlen);
  let c = crcRun(0xffffffff, r.subarray(4, 20)); c = crcRun(c, r.subarray(24, hlen)); c = (~crcRun(c, body)) >>> 0;
  w32(r, 20, c);
  return r;
}
function body(parts) {
  const n = parts.reduce((a, [, d]) => a + 4 + d.length, 0), b = new Uint8Array(n);
  let at = 0;
  for (const [tag, d] of parts) { b[at] = tag; w16(b, at + 2, d.length); b.set(d, at + 4); at += 4 + d.length; }
  return b;
}
const U = (...a) => Uint8Array.from(a);
const ID = U(7, 7, 7, 7, 1, 2, 3, 4);
const who = (name, extra = []) => { const w = new Uint8Array(28 + extra.length); w.set(ID); [...name].forEach((c, i) => { w[8 + i] = c.charCodeAt(0); }); w[24] = 1; w16(w, 25, 2); w.set(extra, 28); return w; };
const purse12 = (...e) => { const d = new Uint8Array(12 * e.length); e.forEach(([c, p, wn], i) => { w16(d, 12 * i, c); w32(d, 12 * i + 4, p); w32(d, 12 * i + 8, wn); }); return d; };
const GLOW = body([
  [0x01, who("MOSS", [0xA1, 0xA2, 0xA3, 0xA4])],   // (WHO with four bytes of fields added later)
  [0x02, U(1, 1, 0, 0)],
  [0x20, U(9, 9, 9, 9, 9)],                          // (a shared section this firmware does not know)
  [0x03, purse12([1, 200, 500], [9, 77, 99], [2, 3, 3])],   // (tickets, a currency it does not know, crystals)
  [0x04, U(1, 4, 0x41, 0, 0x02, 0x80, 12, 1, 0x55)],  // (hats: kinds 0, 6, 17, 31; a shelf of its own, 12)
  [0x05, U(1, 25, 0, 3, 9, 1)],                      // (worn: hat 25 (unknown here), stone 3 (not owned), a shelf 9)
  [0x06, new Uint8Array(16)],
  [0x60, U(2, 0, 0x11, 0x22, 0x33)],                 // (GLOW THREAD's own)
  [0x60, U(3, 0, 0x44)],                             // (THE LONG ROLL's own, the same tag)
]);
const SONGS = (() => {   // (two songs a newer firmware made: a part of length extras, as GLOW THREAD would)
  const g = new Uint8Array(24 + 12 + 6 * 3); g[0] = 24; g[1] = 1; [..."THREAD"].forEach((c, i) => { g[2 + i] = c.charCodeAt(0); }); w16(g, 14, 1000); w16(g, 16, 384); g[18] = 4; g[21] = 7; g[22] = 1;
  g[24] = 12; g[25] = 0; w16(g, 26, 40); w16(g, 28, 3); g[30] = 6; g[31] = 2; g[32] = 12; g[33] = 8;
  [[0, 60], [96, 64], [192, 67]].forEach(([t, n], i) => { w16(g, 36 + 6 * i, t); g[38 + 6 * i] = n; g[39 + 6 * i] = 100; w16(g, 40 + 6 * i, 96); });
  const h = g.slice(); [..."ROAD  "].forEach((c, i) => { h[2 + i] = c.charCodeAt(0); });
  const out = new Uint8Array(8 + g.length + h.length); out[0] = 0; w16(out, 2, g.length); out.set(g, 4); out[4 + g.length] = 1; w16(out, 6 + g.length, h.length); out.set(h, 8 + g.length);
  return out;
})();

// ---------------------------------------------------------------- 4. a newer firmware's profile, read and rewritten here
{
  const place = placeFrom(record(1, GLOW, 41), record(2, SONGS, 42));
  const s = FULL.slice(); s[172] = 0b111111; s[173] = 0b111111;   // (a game backup's save, no stamp: eighteen crystals won here)
  const f = await fm(s, place); play(f, 500);   // (things from other games: a section, two firmwares' own, a currency, two hats, four on a shelf: 10)
  if (f.ex.web_about(2) !== 200 || about(f, 2) !== 10) fail(`the newer profile read: tickets ${f.ex.web_about(2)}, things from other games ${about(f, 2)}`);
  f.ex.web_save_now(); play(f, 100);
  const p = readPlace(placeOf(f)), b = p.prof.body;
  if (p.prof.gen !== 43 || p.prof.writer !== 1) fail(`rewritten: generation ${p.prof.gen}, writer ${p.prof.writer}`);
  const w = sec(b, 1);
  if (!same(w.subarray(28), U(0xA1, 0xA2, 0xA3, 0xA4)) || !same(w.subarray(0, 8), ID) || le16(w, 25) !== 2) fail("WHO's later fields, the id or who made it: not kept");
  if (!same(sec(b, 0x20), U(9, 9, 9, 9, 9)) || !same(sec(b, 0x60, 2), U(2, 0, 0x11, 0x22, 0x33)) || !same(sec(b, 0x60, 3), U(3, 0, 0x44))) fail("a section this firmware does not know: not kept");
  const t = purse(b, 1), x = purse(b, 9), c = purse(b, 2);
  if (t[0] !== 200 || x[0] !== 77 || x[1] !== 99 || c[0] !== 3 + 18 || c[1] !== 3 + 18) fail(`the purse: tickets ${t}, an unknown currency ${x}, crystals ${c} (eighteen won here added)`);
  if (!same(owned(b, 1), [0x41, 0, 0x02, 0x80]) || !same(owned(b, 12), [0x55])) fail(`owned: hats ${owned(b, 1)}, shelf 12 ${owned(b, 12)}`);
  if (worn(b, 1) !== 25 || worn(b, 0) !== 3 || worn(b, 9) !== 1) fail(`worn: hat ${worn(b, 1)}, stone ${worn(b, 0)}, shelf 9 ${worn(b, 9)} (kept until the player puts on something else)`);
  if (!same(p.songs.body, SONGS) || p.songs.gen !== 42) fail("the songs were rewritten");
  if (about(f, 7) - 1 >= 0) fail("something was said at the start");
}
ok("a profile written by a newer firmware (GLOW THREAD): rewritten here with its later fields, unknown sections (two firmwares' own under one tag), currency, hats, shelf and worn kinds kept byte for byte; the eighteen crystals won here added; its songs untouched");

// ---------------------------------------------------------------- 5. a damaged copy
{
  const old = body([[1, who("OLD")], [3, purse12([1, 10, 10])]]), nw = body([[1, who("NEW")], [3, purse12([1, 20, 20])]]);
  const place = placeFrom(record(1, old, 5), record(1, nw, 6));
  place[MP.SECT + 40] ^= 1;                        // (a bit of the newer copy gone wrong)
  const f = await fm(FULL, place); play(f, 300);
  if (f.ex.web_about(2) !== 10 || about(f, 3) !== 5) fail("the copy before the damaged one was not used");
  const said = about(f, 7) - 1;
  const g = await fm(FULL, (() => { const q = placeFrom(record(1, nw, 6), record(1, old, 5)); q[MP.SECT + 2] = 0; q[MP.SECT] = 0x4d; return q; })());
  play(g, 300);
  if (said < 0 || about(g, 7)) fail(`the banner: shown for a damaged newer copy (${said}), not for an old copy half erased (${about(g, 7) - 1})`);
  f.ex.web_save_now(); play(f, 100);
  const p = readPlace(placeOf(f));
  if (!p.recs.some((r) => r.st === "damaged")) fail("the damaged sector was written over though there was room elsewhere");
}
ok("a damaged copy: the one before it is the rock, YOUR ROCK WAS PUT BACK said once (not for an old copy half erased), the damaged sector kept for a backup");

// ---------------------------------------------------------------- 6. a newer format: a guest; a section it must understand; a third kind
{
  const place = placeFrom(record(1, GLOW, 9), record(7, U(1, 2, 3), 10, 2, 2, 32));
  const f = await fm(OLD["this tree's"], place); play(f, 300);
  if (!about(f, 0) || f.ex.web_about(2) !== 0 || about(f, 7) === 0) fail("a newer format: not a guest rock with no tickets, or nothing said");
  f.ex.web_save_now(); play(f, 100);
  if (!same(placeOf(f), place)) fail("a newer format: something was written in the place");
  if (!same(storeOf(f).subarray(P + 4, P + 64), OLD["this tree's"].subarray(P + 4, P + 64))) fail("a newer format: the mirror's rock was not kept as it was");
  const must = body([[1, who("HOLD")], [3, purse12([1, 50, 50])], [0x85, U(1, 2)]]), pl2 = placeFrom(record(1, must, 3));
  const g = await fm(FULL, pl2); play(g, 300);
  if (!about(g, 1) || g.ex.web_about(2) !== 50) fail("a section it must understand: not held, or not read");
  g.ex.web_save_now(); play(g, 100);
  if (!same(readPlace(placeOf(g)).prof.body, must)) fail("a section it must understand: the profile was rewritten");
  const pl3 = placeFrom(record(1, GLOW, 3), record(2, SONGS, 4), record(9, U(5, 5), 5));
  const h = await fm(OLD["this tree's"], pl3); play(h, 300); h.ex.web_save_now(); play(h, 100);
  if (!same(placeOf(h), pl3)) fail("a third kind of record: something was erased or written");
}
ok("a newer format in the place: a guest rock, nothing written, the mirror kept; a section it must understand: read, never rewritten; a third kind of record: no room, nothing erased");

// ---------------------------------------------------------------- 7. the mirror, played on by 0.29
{
  const st = MOVED.store.slice();
  w32(st, P + 20, le32(st, P + 20) + 55);        // (0.29: 55 tickets more, its rock in the mirror, the stamp kept, its check not)
  st[P + 30] |= 1 << 1;                            // (... and a hat bought: kind 1, bit 16 + 1)
  const f = await fm(st, MOVED.place); play(f, 2500);
  const b = readPlace(placeOf(f)).prof.body;
  if (purse(b, 1)[0] !== 345 + 55 || !(owned(b, 1)[0] & 2)) fail(`the mirror newer: tickets ${purse(b, 1)}, hats ${owned(b, 1)}`);
  // both changed: another firmware wrote the profile since (20 tickets spent there), 0.29 played on (55 won)
  const other = (() => { const x = readPlace(MOVED.place).prof.body.slice(), d = sec(x, 3); w32(d, 4, 345 - 20); return x; })();
  const pl = placeFrom(MOVED.place.subarray(0, MP.SECT), MOVED.place.subarray(MP.SECT, 2 * MP.SECT), record(1, other, readPlace(MOVED.place).prof.gen + 5));
  const g = await fm(st, pl); play(g, 2500);
  const b2 = readPlace(placeOf(g)).prof.body;
  if (purse(b2, 1)[0] !== 345 - 20 + 55 || !(owned(b2, 1)[0] & 2)) fail(`both changed: tickets ${purse(b2, 1)} (want ${345 - 20 + 55}), hats ${owned(b2, 1)}`);
  const h = await fm(storeOf(g), placeOf(g)); play(h, 2500);
  if (h.ex.web_about(2) !== 345 - 20 + 55 || h.ex.web_prof_gen() !== 0) fail("after joining, the next start joined again, or wrote");
}
ok("the mirror played on by 0.29: its tickets and hat taken into the profile; both changed (20 spent in another game, 55 won in 0.29): joined, 380; the next start leaves it");

// ---------------------------------------------------------------- an FM-1 on a made-up MIDI port (as tests/save_test.mjs)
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

// ---------------------------------------------------------------- 8. the rock backed up and put back over the link
let BACKUP;
{
  const F = await fm(MOVED.store, MOVED.place); run(1500);
  let f = open(F);
  await settle(f.read(), "reading the FM-1's save");
  if (f.r.proto < 5) fail("the FM-1 does not say protocol 5");
  const prof = await settle(f.r.blob(116), "the profile's record"), songs = await settle(f.r.blob(117), "the songs' record");
  f.close(); run(400);
  BACKUP = packRock(prof, songs);
  const a = rockAbout(BACKUP);
  if (!a.ok || a.name !== "PEBBLE" || a.tickets !== 345 || a.crystals !== 5 || a.songs[0] !== "YOUR SONG" || a.songs[1] !== "MUSIC ROOM LOOP" || a.owned !== 3) fail("BACK UP MY ROCK: " + JSON.stringify(a));
  if (!same(prof, readPlace(MOVED.place).prof.bytes) || unpackRock(BACKUP).length !== 2) fail("the profile's record did not come over as written");
  // another rock (GLOW THREAD's MOSS and its two songs) put back, song 1 ticked, song 2 not
  const other = packRock(record(1, GLOW, 3), record(2, SONGS, 4)), pieces = rockPieces(other, [true, false]);
  if (pieces.length !== 2 || pieces[0][0] !== 65 || pieces[1][0] !== 66) fail("the pieces of a put-back");
  f = open(F);
  await settle(f.read(), "reading before a put-back");
  for (const [k, x] of pieces) { const r = await settle(f.r.sendPiece(k, x), "piece " + k); if (r !== 1) fail(`piece ${k}: answered ${r}`); }
  f.close(); run(2500);
  const p = readPlace(placeOf(F)), g = songsOf(p.songs.body);
  if (!same(sec(p.prof.body, 0x60, 2), U(2, 0, 0x11, 0x22, 0x33)) || F.ex.web_about(2) !== 200) fail("PUT BACK: the FM-1's rock is not the backup's");
  if (songName(g[0]) !== "THREAD" || songName(g[1]) !== "" || g[1][21] !== 2) fail(`PUT BACK: song 1 ${songName(g[0])} (ticked), song 2 ${songName(g[1])} (not ticked: stays)`);
  // a game backup (no stamp) put back: the rock stays as it is (choice 9)
  f = open(F);
  await settle(f.read(), "reading before a game backup");
  const how = await settle(f.write(OLD["this tree's"]), "a game backup put back"); run(2500);
  if (how !== "kept" || F.ex.web_about(2) !== 200 || purse(readPlace(placeOf(F)).prof.body, 1)[0] !== 200) fail(`a game backup changed the rock: ${how}, tickets ${F.ex.web_about(2)}`);
  // a page's play (its mirror: 30 tickets won there, the stamp this rock's) kept into the rock once, not twice
  f = open(F);
  const cur = await settle(f.read(), "reading before the page's play");
  const played = cur.slice(); w32(played, P + 20, le32(cur, P + 20) + 30);
  const how2 = await settle(f.write(played), "the page's play"); run(2500);
  if (how2 !== "kept" || F.ex.web_about(2) !== 230 || purse(readPlace(placeOf(F)).prof.body, 1)[0] !== 230) fail(`a page's play: ${how2}, tickets ${F.ex.web_about(2)}`);
  const again = await fm(storeOf(F), placeOf(F)); play(again, 2500);
  if (again.ex.web_about(2) !== 230) fail(`a page's play counted twice at the next start: ${again.ex.web_about(2)}`);
  link = null;
}
ok("BACK UP MY ROCK over the link: its two records as written; PUT BACK another rock with song 1 ticked and song 2 not; a game backup put back after it leaves the rock; a page's play (30 tickets) kept once, not again at the next start");

// ---------------------------------------------------------------- 9. put back into the browser's game, and what PLAY sends back
{
  const r = await game.rockPut(MOVED.store, MOVED.place, rockPieces(packRock(record(1, GLOW, 3), record(2, SONGS, 4)), [false, true]));
  const p = readPlace(r.place), g = songsOf(p.songs.body);
  if (r.r !== 1 || !same(sec(p.prof.body, 0x20), U(9, 9, 9, 9, 9)) || songName(g[0]) !== "" || songName(g[1]).trim() !== "ROAD") fail("into the browser's game: " + r.r + " " + songName(g[0]) + "|" + songName(g[1]));
  const ch = placeChanges(MOVED.place, r.place);
  if (ch.length !== 2 || ch[0][0] !== 65 || ch[1][0] !== 67) fail("what changed, for the FM-1 at the end of PLAY: " + ch.map((x) => x[0]));
  if (placeChanges(r.place, r.place).length) fail("nothing changed, yet something to send");
}
ok("PUT BACK into the browser's game (by the game itself: song 2 ticked); what PLAY WITH MY FM-1 sends back at the end: the profile and the song that changed, nothing when nothing did");
// ---------------------------------------------------------------- 10. KEEP AS A SONG at the pool: the room's loop as song 2
{
  const f = await fm(MOVED.store, MOVED.place); play(f, 2500);
  const tap = (b) => { f.ex.web_buttons(1 << b); play(f, 60); f.ex.web_buttons(0); play(f, 60); };
  f.ex.web_to_room(); play(f, 300); f.ex.web_room_open(4); play(f, 300);   // (the pool)
  // THE PATH first (THE LAUNCHER, 2026-12-01: KEEP AS A SONG writes the path out; the old room's loop came in as a
  // slab in each instrument's slot 1): SEQ, ROOTS' slot 1 on bars 1-4 (PRESETS, EDIT copies on), ALGORITHM twice to
  // the MUSHROOM RACK, the first bottom key (bar 1), the same; HOME (ALL FOUR) and back to the pool
  tap(11); f.ex.web_enc(6, 1); play(f, 60); tap(6); tap(6); tap(6);
  f.ex.web_enc(1, 1); play(f, 60); f.ex.web_enc(1, 1); play(f, 60);
  f.ex.web_keys(1); play(f, 60); f.ex.web_keys(0); play(f, 60);
  f.ex.web_enc(6, 1); play(f, 60); tap(6); tap(6); tap(6);
  tap(8); play(f, 300); f.ex.web_room_open(4); play(f, 300);
  tap(6);                                          // EDIT: the pool's menu
  for (let i = 0; i < 25; i++) { f.ex.web_enc(0, 1); play(f, 50); }   // (SELECT down to its last rows)
  for (let i = 0; i < 2; i++) { f.ex.web_enc(0, -1); play(f, 50); }  // (up two: KEEP AS A SONG)
  tap(12);                                         // PLAY: the MUSIC ROOM LOOP is there already, so it asks first
  tap(12);                                         // PLAY: yes
  play(f, 300);
  const g = songsOf(readPlace(placeOf(f)).songs.body);
  if (g[0][21] !== 1 || g[1][21] !== 2 || g[1][1] !== 2) fail(`the pool's KEEP AS A SONG: ${songName(g[0])} from ${g[0][21]}, ${songName(g[1])} from ${g[1][21]}, ${g[1][1]} parts`);
  if (!same(g[0], songsOf(readPlace(MOVED.place).songs.body)[0])) fail("song 1 was not kept as it was");
  if (!(about(f, 6) > readPlace(MOVED.place).songs.gen)) fail("the songs' record was not written again");
}
ok("KEEP AS A SONG at the pool's menu: THE PATH laid on the old loop's slabs (two places that have hits) kept as the MUSIC ROOM LOOP after asking, YOUR SONG untouched");
// ---------------------------------------------------------------- 11. MY SONG in the jukebox: YOUR SONG, the MUSIC ROOM LOOP
{
  const roomBytes = (f) => storeOf(f).subarray(R, P);   // (the room as the save keeps it: never touched out of the room)
  const f = await fm(MOVED.store, MOVED.place); play(f, 2500);
  f.ex.web_to_cave(); play(f, 300);
  f.ex.web_enc(1, -1); play(f, 200);               // ALGORITHM back from the first tune: the last of the list in the cave, MUSIC ROOM LIVE (O22) ...
  f.ex.web_enc(1, -1); play(f, 200);               // ... and the one before it, the MUSIC ROOM LOOP
  f.ex.web_save_now(); play(f, 100);
  const roomBefore = roomBytes(f).slice();          // (MUSIC ROOM LIVE, passed on the way, is the room playing on: it may tend itself)
  if (about(f, 4) !== 2 || !about(f, 10)) fail(`ALGORITHM back: MY SONG ${about(f, 4)}, through the room's instruments ${about(f, 10)}`);
  play(f, 5000);
  if (about(f, 8) < 5) fail(`the MUSIC ROOM LOOP gave out ${about(f, 8)} hits to the room's instruments in 5 s (5 a loop)`);
  f.ex.web_enc(1, 1); play(f, 200); f.ex.web_enc(1, 1); play(f, 200);   // on from the MUSIC ROOM LOOP, past MUSIC ROOM LIVE: round to the first of the list, YOUR SONG
  if (about(f, 4) !== 0 || about(f, 10) || about(f, 14) !== (2 | 0 << 8)) fail(`ALGORITHM on: YOUR SONG as the jukebox's own first track (MUS_JUKE, track 0): ${about(f, 14).toString(16)}, MY SONG ${about(f, 4)}`);
  f.ex.web_save_now(); play(f, 100);
  if (!same(roomBytes(f), roomBefore)) fail("playing the MUSIC ROOM LOOP changed the room in the save");
  // a song whose loaded instrument (17) is in no place here: its hits played by the firmware's own instrument of that place
  const pl = readPlace(MOVED.place), body = pl.songs.body.slice();
  const off = 8 + songsOf(body)[0].length + 24;   // (song 2's first part's head in the songs' body)
  w16(body, off + 2, 17); body[off + 1] = 4;
  const place2 = placeFrom(pl.prof.bytes, record(2, body, pl.songs.gen + 1, 1));
  const h = await fm(MOVED.store, place2); play(h, 2500); h.ex.web_to_cave(); play(h, 300); h.ex.web_enc(1, -1); play(h, 200); h.ex.web_enc(1, -1); play(h, 4000);
  if (about(h, 9) !== 1 || about(h, 8) < 5) fail(`a missing instrument: ${about(h, 9)} part(s) played by the place's own, ${about(h, 8)} hits`);
  // no MUSIC ROOM LOOP kept: not in the list (ALGORITHM back from YOUR SONG: the last tune, ROLL ON)
  const only = placeFrom(pl.prof.bytes, record(2, (() => { const b = new Uint8Array(4 + songsOf(pl.songs.body)[0].length); b[0] = 0; w16(b, 2, b.length - 4); b.set(songsOf(pl.songs.body)[0], 4); return b; })(), pl.songs.gen + 1, 1));
  const j = await fm(MOVED.store, only); play(j, 2500); j.ex.web_to_cave(); play(j, 300); j.ex.web_enc(1, -1); play(j, 200); j.ex.web_enc(1, -1); play(j, 200);
  if (about(j, 4) !== 0 || about(j, 14) !== (2 | 5 << 8)) fail(`no MUSIC ROOM LOOP kept: ALGORITHM back gave ${about(j, 14).toString(16)}, MY SONG ${about(j, 4)}, not the last tune`);
  // (F3c) a YOUR SONG the rock brings (put back, another FM-1's) is the jukebox's take at the start: its notes, its tempo
  const jsong = (ticks, notes, tempo) => {
    const n = notes.length, g = new Uint8Array(24 + 16 + 4 * n); g[0] = 24; g[1] = 1; w16(g, 14, tempo); w16(g, 16, 768); g[18] = 4; g[21] = 1; g[22] = 1;
    g[24] = 16; g[25] = 0; w16(g, 26, 1); w16(g, 28, n); g[30] = 4; g[32] = 12; g[33] = 8; g[34] = 4; g[36] = 3;
    notes.forEach((nt, i) => { w16(g, 40 + 4 * i, ticks[i]); g[42 + 4 * i] = nt; g[43 + 4 * i] = 100; });
    const b = new Uint8Array(4 + g.length); w16(b, 2, g.length); b.set(g, 4); return b;
  };
  const conv = placeFrom(pl.prof.bytes, record(2, jsong([0, 96, 192, 288, 384, 480], [60, 62, 64, 67, 69, 72], 1230), pl.songs.gen + 1, 2));
  const k = await fm(MOVED.store, conv); play(k, 300);
  if (about(k, 12) !== 6 || about(k, 13) !== 123) fail(`a YOUR SONG from elsewhere is not the take at the start: ${about(k, 12)} notes at ${about(k, 13)} BPM`);
  const alien = placeFrom(pl.prof.bytes, record(2, jsong([0, 30, 192], [60, 61, 64], 1000), pl.songs.gen + 1, 2));   // (a tick off the take's steps, a note no key plays)
  const m = await fm(MOVED.store, alien); play(m, 2500); m.ex.web_to_cave(); play(m, 300); m.ex.web_enc(1, -1); play(m, 200); m.ex.web_enc(1, 1); play(m, 200);
  if (about(m, 12) !== 4 || about(m, 4) !== 1) fail(`a YOUR SONG the take cannot be: take ${about(m, 12)} notes (want the save's 4), played as it is ${about(m, 4)}`);
}
ok("the jukebox's list (F3c): the MUSIC ROOM LOOP through the room's own instruments (the room in the save untouched; a missing loaded instrument played by its place's own); YOUR SONG the list's first track, the take over the jukebox's tune; no MUSIC ROOM LOOP kept: not in the list; a YOUR SONG from elsewhere becomes the take at the start, one the take cannot be is played as it is");
// ---------------------------------------------------------------- 12. the install page: everything backed up before another firmware
{
  const F = await fm(MOVED.store, MOVED.place); run(1500);
  const mem = new Map(), storage = { getItem: (k) => (mem.has(k) ? mem.get(k) : null), setItem: (k, v) => mem.set(k, String(v)) };
  const list = new Backups(storage, () => 1764150000000);
  const f = open(F);
  const got = await settle(backupAll(f, list, game), "BACK UP BEFORE INSTALLING");
  run(500);
  const l = list.list();
  if (l.length !== 2 || !got.save || !got.rock || got.rock.kind !== "rock" || got.save.kind) fail("the install page's backup: " + JSON.stringify(l.map((b) => [b.kind, b.note])));
  if (!same(list.bytes(got.save.id), storeOf(F)) || got.rock.about.name !== "PEBBLE" || got.rock.about.songs[1] !== "MUSIC ROOM LOOP") fail("the install page's backup: not the FM-1's save and rock");
  if (got.save.note !== "before installing a firmware" || got.save.auto) fail("the install page's backup is not marked as made before installing, by hand");
  if (F.ex.web_remote() & 1) fail("the FM-1 was not let go after the backup");
  link = null;
}
ok("the install page's BACK UP FIRST: the FM-1's save and its rock with both songs, kept in the SAVES page's list, marked before installing; the FM-1 itself again");
console.log("profile_test: passed");
