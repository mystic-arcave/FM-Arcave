// SPDX-License-Identifier: GPL-3.0-only
// F8 stage 8: a song goes from one rock to another by a link (docs/ADVANCED.md, "Sharing a piece"). Rock A's YOUR SONG
// (tests/fixtures/advanced-song.bin, an ADVANCED one) shared as a file and as a link; the link read back is the same bytes;
// a damaged link and a foreign file are refused; rock B (its own YOUR SONG, a profile) takes it: B's YOUR SONG is A's,
// byte for byte, B's profile is as it was, and B as it was is kept in the backups list first; the song page's sound: the
// game plays the shared song alone, and it is not silence.
//   node tests/song_share_test.mjs   (after web/emu/build.sh)
import { readFileSync } from "node:fs";
import { Game, Backups, MP, readPlace, songsOf, songFile, songFrom, songLink, songFromLink, songFileName, putSongInPlace, ASONG, unpackRock } from "../web/emu/saves.js";
const fail = (m) => { console.log("FAIL " + m); process.exit(1); };
const ok = (m) => console.log("ok   " + m);
const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
const game = new Game(readFileSync("build/emu/fm-arcave.wasm"));
const songA = new Uint8Array(readFileSync("tests/fixtures/advanced-song.bin"));

// rock B: a profile and a song of its own (A's at another tempo), made by the game itself
const songB = songA.slice(); songB[14] = 0x84; songB[15] = 0x03;   // (90.0 BPM)
const WASM = readFileSync("build/emu/fm-arcave.wasm"), { instance } = await WebAssembly.instantiate(WASM, {}), ex = instance.exports;
if (ex._initialize) ex._initialize();
const b0 = new Uint8Array(192), dv = new DataView(b0.buffer); dv.setUint32(0, 0x41434156, true); b0[6] = 4; b0[10] = 90; b0[11] = 2;
const save = await game.upgrade(b0);
new Uint8Array(ex.memory.buffer, ex.web_store(), save.length).set(save); ex.web_store_set(save.length);
new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).fill(255);
ex.web_boot(); ex.web_save_now();                 // (the game makes its rock: a profile)
let place = (await game.rockPut(save, new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).slice(), [[66, songB]])).place;
const pB = readPlace(place);
if (!pB.prof || !pB.songs || !same(songsOf(pB.songs.body)[0], songB)) fail("rock B could not be given a profile and a song of its own (the test's own setup)");

// shared: the file, the link, back
const file = songFile(songA, "Pebbles", "0.30");
if (file.length > ASONG.MAX) fail("the shared file is " + file.length + " bytes, more than the format's " + ASONG.MAX);
if (songFileName("Pebbles") !== "pebbles-song.arcsong") fail("the file's name: " + songFileName("Pebbles"));
const link = songLink(file, "https://example.invalid/song/");
const back = songFrom(songFromLink(link));
if (!back.ok || !same(back.song, songA) || back.name !== "PEBBLES" || back.version !== "0.30") fail("the link read back: " + JSON.stringify({ ok: back.ok, name: back.name, version: back.version }));
ok(`rock A's song shared: a file of ${file.length} B, a link of ${link.length} characters; read back the same, by PEBBLES, FM-ARCAVE 0.30`);
const bad = songFromLink(link); bad[40] ^= 1;
if (songFrom(bad).ok) fail("a link with a byte changed was taken");
if (songFrom(new Uint8Array(40)).ok || songFromLink("https://example.invalid/song/#hello") !== null) fail("something that is not a shared song was taken");
ok("a damaged link and something not a shared song are refused");

// put on rock B
const mem = new Map(), storage = { getItem: (k) => (mem.has(k) ? mem.get(k) : null), setItem: (k, v) => mem.set(k, String(v)) };
const store = new Backups(storage);
const r = await putSongInPlace(game, store, save, place, back.song);
if (r.r !== 1) fail("the song put on rock B: the game answered " + r.r);
const pB2 = readPlace(r.place);
if (!same(songsOf(pB2.songs.body)[0], songA)) fail("rock B's YOUR SONG is not rock A's, byte for byte");
if (!same(pB2.prof.body, pB.prof.body)) fail("rock B's profile changed when a song was put on it");
const kept = store.list();
if (kept.length !== 1 || kept[0].kind !== "rock" || !kept[0].auto) fail("rock B as it was is not in the backups list first");
const was = unpackRock(Uint8Array.from(atob(kept[0].data), (c) => c.charCodeAt(0)));
if (!same(songsOf(was.find((x) => x.kind === MP.SONGS).body)[0], songB)) fail("the backup kept first does not hold rock B's own song");
ok("rock B takes it: its YOUR SONG is rock A's byte for byte, its profile as it was; B as it was is in the list first (automatic)");

// the song page's sound
const snd = await game.songSound(back.song, 8);
if (!snd || !snd.ms) fail("the shared song does not play alone in the game");
let rms = 0; for (const v of snd.l) rms += v * v; rms = Math.sqrt(rms / snd.l.length);
if (rms < 0.005) fail("the shared song played alone is silence (rms " + rms.toFixed(4) + ")");
ok(`the song page plays it alone: ${snd.ms} ms a time round, rms ${rms.toFixed(3)}`);
console.log("song_share: all passed");
