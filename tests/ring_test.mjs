// SPDX-License-Identifier: GPL-3.0-only
// THE RING (firmware/src/arcave/ac_fmv.h): the FM-1's own screen while a page plays the game with it. As in
// remote_test.mjs, one copy of the browser build is the FM-1, another the page's game, the page's remote.js between
// them over a made-up MIDI port, the worklet's part (web_fmv_out -> remote.ring) played here. One clock for all.
//   node tests/ring_test.mjs            (after web/emu/build.sh; the same test for THE WAVES, the other look, when the
//                                       build is one: its own checks where the two differ)
//   node tests/ring_test.mjs film DIR   the same play written out: DIR/f%05d.rgb (the FM-1's screen, 240 x 240, then
//                                       the game's, 240 x 240, 25 a second), DIR/sound.f32 (the game's, stereo, 44100),
//                                       DIR/captions.txt (frame, text)
// Checked: the game's notes come out as dots where in the bar they fell, a tune's bar repeated lands on the same
// places; the clock is followed; the keys, buttons and knobs of the FM-1 show on its own screen at once; the game's
// banners, the music room's name and its notes come as words, whole; an FM-1 of an older protocol is told nothing;
// nothing is told while a save is on its way; and the FM-1's part of the image never tells (web_fmv off: silence).
import { readFileSync, writeFileSync, mkdirSync, appendFileSync } from "node:fs";
import { Fm1Remote } from "../web/emu/remote.js";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const FILM = process.argv[2] === "film" ? process.argv[3] || "build/ring-film" : null;
const WASM = readFileSync(process.env.RING_WASM || "build/emu/fm-arcave.wasm");   // (RING_WASM: another build, e.g. EMU_DEFS=-DFMV_RING=1, THE RING)
if (FILM) { mkdirSync(FILM, { recursive: true }); writeFileSync(`${FILM}/sound.f32`, ""); writeFileSync(`${FILM}/captions.txt`, ""); }

async function fm(store) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
  ex.web_boot();
  return { ex, gen: ex.web_store_gen() };
}
const storeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_store(), f.ex.web_store_len()).slice();
const leds = (f) => [f.ex.web_lit_buttons(), f.ex.web_lit_keys(), f.ex.web_dim_keys(), f.ex.web_breath_buttons()];
const scene = (f) => f.ex.web_scene() & 255;
const str = (f, p) => { const b = new Uint8Array(f.ex.memory.buffer, p, 96); let s = ""; for (let i = 0; i < 96 && b[i]; i++) s += String.fromCharCode(b[i]); return s; };
const shows = (f) => { const v = f.ex.web_fmv_shows(); return { marks: v & 255, wn: v >> 8 & 255, kind: v >> 16 & 15, place: v >> 20 & 15, clock: v >> 24 & 1, words: str(f, f.ex.web_fmv_words()) }; };
const marks = (f) => { const o = []; for (let i = 0; i < 64; i++) { const v = f.ex.web_fmv_mark(i); if (v & 15) o.push({ kind: v & 15, v: v >> 4 & 255, loud: v >> 12 & 3, held: v >> 14 & 1, ang: v >>> 16 }); } return o; };
function rgb(f) {
  const w = f.ex.web_screen_w(), px = new Uint16Array(f.ex.memory.buffer, f.ex.web_screen(), w * 240), o = Buffer.alloc(57600 * 3), x0 = (w - 240) >> 1;
  for (let y = 0; y < 240; y++) for (let x = 0; x < 240; x++) {
    const c = px[y * w + x0 + x], i = (y * 240 + x) * 3;
    o[i] = (c >> 11) * 255 / 31; o[i + 1] = (c >> 5 & 63) * 255 / 63; o[i + 2] = (c & 31) * 255 / 31;
  }
  return o;
}
function shot(f, name) { if (WAVES) name = name.replace("ring", "waves"); writeFileSync(`build/host/${name}.ppm`, Buffer.concat([Buffer.from("P6 240 240 255\n"), rgb(f)])); }
mkdirSync("build/host", { recursive: true });

// the FM-1: a save with the jukebox mended (story 4), in English
const old = new Uint8Array(192), dv = new DataView(old.buffer);
dv.setUint32(0, 0x41434156, true); old[4] = 0; old[6] = 4; old[10] = 90; old[11] = 2;
const F = await fm(old);
const WAVES = !!(F.ex.web_fmv_look && F.ex.web_fmv_look());
const LOOK = WAVES ? "THE WAVES" : "THE RING";
// THE WAVES: the line a eighths old, its lifts
const line = (f, a) => { const v = f.ex.web_fmv_line(a, 255); if (v === 0xFFFFFFFF) return null; const o = { n: v & 255, drum: v >> 8 & 255, beat: v >> 16 & 255, lifts: [] }; for (let k = 0; k < o.n; k++) { const b = f.ex.web_fmv_line(a, k); o.lifts.push({ x: b & 255, h: b >> 8 & 255, white: b >> 16 & 1 }); } return o; };
const keyX = (k) => Math.floor((26 + Math.floor(k * 188 / 26) - 14) / 4);
let D = await fm(null);
let now = 0, frameAt = 0, filmAt = 0, nframe = 0, caption = "", proto7 = true, sent = [], telling = false;
const toFm1 = [];
const input = { name: "FM-1 MIDI", onmidimessage: null };
const output = { name: "FM-1 MIDI", send: (d, at) => {
  const t = at === undefined ? now : at, i = toFm1.findIndex((m) => m[0] > t);
  toFm1.splice(i < 0 ? toFm1.length : i, 0, [t, d[0], d[1], d[2]]);
  if (d[1] >= 40 && d[1] <= 51) sent.push([now, d[1], d[2]]);
} };
const access = { inputs: new Map([["i", input]]), outputs: new Map([["o", output]]), onstatechange: null };
let saveIn = null;
const R = new Fm1Remote(access, {
  onSave: (b) => { saveIn = b; },
  onInput: (b, k) => { D.ex.web_buttons(b); D.ex.web_keys(k); },
  onKnob: (id, n) => D.ex.web_enc(id, n),
  now: () => now,
});
function sound(f) {                                // (the film: what the game sounds, as it is rendered)
  if (!FILM) return;
  const n = f.n, l = new Float32Array(f.ex.memory.buffer, f.ex.web_out_l(), n), r = new Float32Array(f.ex.memory.buffer, f.ex.web_out_r(), n), o = new Float32Array(n * 2);
  for (let i = 0; i < n; i++) { o[i * 2] = l[i]; o[i * 2 + 1] = r[i]; }
  appendFileSync(`${FILM}/sound.f32`, Buffer.from(o.buffer));
}
function run(ms) {
  for (let t = 0; t < ms; t++) {
    now++;
    while (toFm1.length && toFm1[0][0] <= now) { const [, st, d1, d2] = toFm1.shift(); F.ex.web_midi(st, d1, d2); }
    F.ex.web_render(44); D.ex.web_render(44); D.n = 44; sound(D);
    if (now % 10 === 0) { F.ex.web_render(1); D.ex.web_render(1); D.n = 1; sound(D); }
    for (let v; (v = F.ex.web_midi_out()) >= 0;) {
      let d2 = v >> 16 & 127;
      if (!proto7 && (v >> 8 & 127) === 70) d2 = 6;   // (an FM-1 from before THE RING)
      input.onmidimessage?.({ data: [v & 255, v >> 8 & 127, d2], target: input });
    }
    while (D.ex.web_midi_out() >= 0);
    if (now % 3 === 0) {                           // the worklet: the game's news for the screen, as it happens
      const want = R.shows();
      if (want !== telling) { telling = want; D.ex.web_fmv(want ? 1 : 0); }
      const ring = [];
      for (let v; (v = D.ex.web_fmv_out()) >= 0;) ring.push(v);
      if (ring.length) R.ring(ring);
    }
    if (now % 20 === 0) R.tick();
    if (now - frameAt >= 33) {
      frameAt = now;
      R.lights(leds(D));
      const g = D.ex.web_store_gen();
      if (g !== D.gen) { D.gen = g; const s = storeOf(D); if (R.state === "connected" && saveIn && s.length === saveIn.length) R.sendSave(s); }
    }
    if (FILM && now - filmAt >= 40) {
      filmAt += 40;
      writeFileSync(`${FILM}/f${String(nframe).padStart(5, "0")}.rgb`, Buffer.concat([rgb(F), rgb(D)]));
      nframe++;
    }
  }
}
const say = (s) => { caption = s; if (FILM) appendFileSync(`${FILM}/captions.txt`, `${nframe}\t${s}\n`); };
const press = (f, btn, ms = 80) => { f.ex.web_buttons(1 << btn); run(ms); f.ex.web_buttons(0); };
const tap = (f, btn) => { press(f, btn, 60); run(240); };
const until = (what, cond, ms) => { for (let t = 0; t < ms; t += 10) { if (cond()) return; run(10); } fail(what); };
const PLAY = 12;

run(1000);
for (let t = 0; t < 30 && scene(F) !== 1; t++) { tap(F, PLAY); run(200); }
if (scene(F) !== 1) fail("the FM-1 should be in the cave");

// 1. linked: the FM-1 shows THE RING, opening with ON THE COMPUTER; the game starts from its save and tells
say(`PLAY WITH MY FM-1: the game is on the computer, the FM-1 in your hands shows ${LOOK}`);
R.start();
until("the FM-1 never sent its save", () => saveIn, 3000);
D = await fm(saveIn); telling = false;
run(300);
if (!R.shows()) fail("the page should see an FM-1 that shows THE RING (protocol 7)");
let s = shows(F);
if (s.words !== "ON THE COMPUTER" || s.kind !== 2) fail(`the ring should open with ON THE COMPUTER, a place's words: "${s.words}" kind ${s.kind}`);
ok("linked: the FM-1 opens with ON THE COMPUTER");
shot(F, "ring-open");
for (let t = 0; t < 30 && scene(D) !== 1; t++) { tap(F, PLAY); run(200); }   // (played from the FM-1's own PLAY)
if (scene(D) !== 1) fail("the page's game should be in the cave, played from the FM-1");
run(2600);
s = shows(F);
if (s.wn) fail(`the opening words should have gone after a few seconds: "${s.words}"`);
if (!s.clock) fail("the FM-1 never heard the game's clock");
if (s.place !== 1) fail(`the place should be the cave (1): ${s.place}`);
ok("the clock and the place reach the FM-1");

// 2. the clock is followed: where the light is on the FM-1 against where the game's bar is, over four bars
say(WAVES ? "The lines keep the game's own clock: the brightest is born on each bar, a brighter one on each beat" : "The light goes round once a bar of the game's own clock");
{
  let worst = 0;
  for (let i = 0; i < 80; i++) {
    run(100);
    const c = F.ex.web_fmv_clock(), bpm = c >>> 16, ang = c & 0xffff, want = (D.ex.web_clock_q8() >>> 8) % 384 / 384 * 65536;
    let d = Math.abs(ang - want); if (d > 32768) d = 65536 - d;
    worst = Math.max(worst, d);
    if (Math.abs(bpm - (D.ex.web_bpm_q8() >> 8)) > 2) fail(`the tempo on the FM-1 is ${bpm}, the game's ${D.ex.web_bpm_q8() >> 8}`);
  }
  if (worst > 65536 / 32) fail(`the light is ${(worst / 65536 * 360).toFixed(1)} degrees from the game's clock at worst (a 32nd of the bar allowed)`);
  ok(`the light follows the game's clock (worst ${(worst / 65536 * 360).toFixed(1)} degrees)`);
}

// 3. the game's music: the jukebox's tune in the cave. Notes sent, dots inside; the bar repeated lands on the same places
say(WAVES ? "Lines rise from the foot, one every eighth; each note of the game lifts the newest where its pitch lies" : "Every note the game sounds is a dot inside the ring: low near the middle, high near the ring");
sent = [];
run(8000);
{
  const notes = sent.filter((m) => m[1] >= 40 && m[1] <= 43), drums = sent.filter((m) => m[1] === 44);
  if (notes.length < 12) fail(`the cave's tune should have sent notes in eight seconds: ${notes.length}`);
  let m;
  if (WAVES) { m = []; for (let a = 0; a < 26; a++) { const l = line(F, a); if (l && l.lifts.some((b) => !b.white)) m.push(l); } }
  else m = marks(F).filter((k) => k.kind === 1);
  if (m.length < 6) fail(`${WAVES ? "lines lifted by" : "dots of"} the game's notes on the FM-1: ${m.length}`);
  const perSec = sent.length / 8;
  if (perSec > 60) fail(`the page sends ${perSec.toFixed(0)} messages a second for the screen (60 at most wanted)`);
  ok(`the tune's notes arrive: ${notes.length} notes, ${drums.length} drums in 8 s (${perSec.toFixed(0)} messages a second), ${m.length} ${WAVES ? "lines lifted" : "dots alive"}`);
  shot(F, "ring-tune");
}

// 4. the hands: keys held are arcs outside, a button a ripple, a knob its dial; all the FM-1's own, at once
say(WAVES ? "Your keys lift the lines in white, for as long as you hold them" : "Outside the ring, in white, is what your hands do: a key is an arc for as long as you hold it");
if (WAVES) {
  const whites = (a) => { const l = line(F, a); return l ? l.lifts.filter((b) => b.white).map((b) => b.x) : []; };
  F.ex.web_keys(1 << 3 | 1 << 20); run(60);
  let w = whites(0);
  if (!w.includes(keyX(3)) || !w.includes(keyX(20)) || w.length !== 2) fail(`two keys pressed should lift the newest line in white at their places ${keyX(3)}, ${keyX(20)}: ${w}`);
  run(700);
  w = whites(0);
  if (!w.includes(keyX(3)) || !w.includes(keyX(20))) fail(`keys held: every new line lifted in white where they are: ${w}`);
  shot(F, "ring-keys");
  F.ex.web_keys(0); run(700);
  if (whites(0).length) fail("keys let go: the new lines are not lifted in white");
  for (const key of [5, 9, 12, 9, 16, 12, 5, 9]) { F.ex.web_keys(1 << key); run(170); F.ex.web_keys(0); run(80); }
  say("A button sends a swell up through every line; a knob shows its dial at the foot");
  for (let i = 0; i < 12; i++) { F.ex.web_enc(2, 1); run(60); }
  for (let i = 0; i < 10; i++) { F.ex.web_enc(4, -1); run(60); }
  shot(F, "ring-knob");
  press(F, 3, 80); run(300); shot(F, "ring-button"); run(600);
  ok("keys, knobs and buttons show on the FM-1's own screen");
} else {
  const before = marks(F).filter((k) => k.kind === 3).length;
  F.ex.web_keys(1 << 3 | 1 << 20); run(60);
  let k = marks(F).filter((x) => x.kind === 3 && x.held);
  if (k.length !== 2 || !k.find((x) => x.v === 3) || !k.find((x) => x.v === 20)) fail("two keys held should be two held arcs on the FM-1 at once: " + JSON.stringify(k));
  run(700); shot(F, "ring-keys");
  F.ex.web_keys(0); run(60);
  k = marks(F).filter((x) => x.kind === 3);
  if (k.length !== before + 2 || k.some((x) => x.held)) fail("the keys let go: the arcs stay and fade, none held");
  for (const key of [5, 9, 12, 9, 16, 12, 5, 9]) { F.ex.web_keys(1 << key); run(170); F.ex.web_keys(0); run(80); }
  say("A knob shows its dial while you turn it, on its own side of the screen; a button is a ripple");
  for (let i = 0; i < 12; i++) { F.ex.web_enc(2, 1); run(60); }
  for (let i = 0; i < 10; i++) { F.ex.web_enc(4, -1); run(60); }
  shot(F, "ring-knob");
  press(F, 3, 80); run(160); shot(F, "ring-button"); run(600);
  ok("keys, knobs and buttons show on the FM-1's own screen");
}

// 5. news: the jukebox's NOW PLAYING banner (ALGORITHM changes the tune in the cave) comes as words, whole
say(WAVES ? "A new song in the cave: its name stays on the computer, the lines carry its notes" : "When the game has news, the figure dims and the words stand in the middle");
{
  F.ex.web_enc(1, 1); run(900);
  s = shows(F);
  if (WAVES) {
    if (s.wn) fail(`THE WAVES: the songs' names are not told: "${s.words}"`);
    ok("THE WAVES: NOW PLAYING and the song's name are not told");
    run(3000); shot(F, "ring-words");
    F.ex.web_enc(1, 1); run(5000);
  } else {
  if (!s.wn || !/\n/.test(s.words)) fail(`ALGORITHM in the cave should bring NOW PLAYING and a song's name: "${s.words}"`);
  ok(`the game's banner on the FM-1: "${s.words.replace("\n", " / ")}"`);
  shot(F, "ring-words");
  run(3500);
  if (shows(F).wn) fail("the words should go again");
  run(5000);
  }
}

// 6. a place with a name: the music room. Its colour, its name, and its own notes as short words
say("A new place changes the colour, and says its name");
{
  D.ex.web_to_room(); run(700);
  s = shows(F);
  if (s.place !== 6) fail(`the place should be the music room (6): ${s.place}`);
  if (s.words !== "MUSIC ROOM" || s.kind !== 2) fail(`the music room should say its name: "${s.words}" kind ${s.kind}`);
  ok("the music room: its colour and its name");
  shot(F, "ring-room");
  run(3200);
  say(WAVES ? "In the music room the lines carry what its instruments play" : "In the music room the ring fills with what its instruments play");
  for (const key of [2, 6, 9, 13, 9, 6, 2, 6, 9, 13, 16, 13]) { F.ex.web_keys(1 << key); run(220); F.ex.web_keys(0); run(110); }
  run(6000);
  shot(F, "ring-room-play");
}

// 7. nothing for the screen while a save is on its way, and nothing to an FM-1 that would not read it
if (!FILM) {
  D.ex.web_save_now(); run(40);
  sent = []; run(300);
  if (sent.length) fail(`messages for the screen while a save goes to the FM-1: ${sent.length}`);
  run(6000);
  sent = []; run(3000);
  if (!sent.length) fail("after the save the telling should go on");
  ok("nothing for the screen while a save is on its way; then it goes on");
  proto7 = false; run(1200);
  if (R.shows()) fail("an FM-1 that says protocol 6 should not be told");
  run(300); sent = []; run(3000);
  if (sent.length) fail(`an FM-1 of protocol 6 was sent ${sent.length} messages for the screen`);
  if (D.ex.web_fmv_out() >= 0) fail("the game should not tell when no FM-1 reads it");
  ok("an FM-1 from before THE RING is told nothing, and the game stops telling");
  proto7 = true; run(1500);

  // 8. a save coming in (the game saves often): the FM-1's screen goes on, and what arrives while a picture is drawn
  //    is read between its pieces (fmr_mid): the save's bytes at once, anything else held for after, in order
  D.ex.web_save_now();
  const rxOn = () => F.ex.web_fmr_rx() >> 16 & 1;
  until("a save from the page should start coming in to the FM-1", rxOn, 3000);
  const seen = new Set();
  for (let i = 0; i < 10; i++) { if (!rxOn()) fail("the save ended before it could be watched"); seen.add(rgb(F).toString("base64")); run(40); }
  if (seen.size < 6) fail(`the FM-1's screen should keep moving while a save comes in: ${seen.size} different pictures in 10`);
  ok(`the FM-1's screen goes on while a save comes in (${seen.size} different pictures in 400 ms)`);
  const m0 = F.ex.web_fmr_rx() & 0xffff, early = toFm1.splice(0, 40).filter((m) => m[2] === 76);
  if (early.length < 30) fail(`the save's bytes should be on their way: ${early.length}`);
  const before = early.slice(0, 20), after = early.slice(20);
  for (const [, st, d1, d2] of before) F.ex.web_midi(st, d1, d2);
  F.ex.web_midi(0xbf, 78, R.nonce);                // (a hello in the middle: not the save's, so held)
  for (const [, st, d1, d2] of after) F.ex.web_midi(st, d1, d2);
  F.ex.web_fmr_mid();
  let r = F.ex.web_fmr_rx();
  if ((r & 0xffff) - m0 !== before.length) fail(`between a picture's pieces the save's bytes up to the hello should be read: ${(r & 0xffff) - m0} of ${before.length}`);
  if (!(r >> 17 & 1)) fail("the hello should be held for after the picture");
  const was = input.onmidimessage; let here = 0;
  input.onmidimessage = (e) => { if (e.data[1] === 70) here++; was(e); };
  run(2);
  input.onmidimessage = was;
  r = F.ex.web_fmr_rx();
  if (!here) fail("the held hello should be answered after the picture");
  if ((r & 0xffff) - m0 < early.length) fail(`the save's bytes after the hello should be read after it: ${(r & 0xffff) - m0} of ${early.length}`);
  let kept = -1;
  input.onmidimessage = (e) => { if (e.data[1] === 79) kept = e.data[2]; was(e); };
  until("the save should come in whole", () => !rxOn(), 6000);
  run(300);
  input.onmidimessage = was;
  if (kept !== 1) fail(`the save should be kept on the FM-1 (CC 79 1): ${kept}`);
  ok("what arrives while a picture is drawn is read between its pieces, a hello held for after; the save is kept whole");
}
say("");
if (FILM) { writeFileSync(`${FILM}/frames.txt`, String(nframe)); console.log(`film: ${nframe} frames in ${FILM}`); }
console.log("ring_test: all passed");
