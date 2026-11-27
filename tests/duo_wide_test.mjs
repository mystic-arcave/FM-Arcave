// SPDX-License-Identifier: GPL-3.0-only
// UNDERSONG with one player in a wide BIG SCREEN and the other square (docs/WIDE.md, rule 2: the margin changes what is
// drawn, never what happens). Four copies of the browser build whose notes play themselves (build/emu-catch, as
// tests/duo_test.mjs part 3), in two pairs wired as the Link page wires FM-1s, each pair only to itself:
//   the pair under test     A at margin 160 (21:9), B at margin 0 (an FM-1's square picture)
//   the pair to compare      A' and B', both at margin 0, given every press, turn and moment A and B are given
// The story is told (save: chapters 4), so the list has every game. Each of the five co-op games is played through
// one whole round: POTION CHOIR, TWIN ROAD, ECHO STEPS, NOTE RALLY, ONE VOICE (its opening and POTION CHOIR's lesson as
// they come, PLAY through them). After each: A and B end with the same score, stars and state (as two FM-1s must); and
// A ends exactly as A' did, B as B': the same score and state, every MIDI message sent in the same order, the same
// sound sample for sample, the same save bytes. Pictures of A (560 x 240) in build/host/duowide-*.ppm.
//   node tests/duo_wide_test.mjs        (after web/emu/build.sh, which makes build/emu-catch)
import { readFileSync, writeFileSync, mkdirSync } from "node:fs";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const OUT = "build/host"; mkdirSync(OUT, { recursive: true });
const save = (prog) => {                                    // a save with the jukebox mended and `prog` chapters cleared
  const b = new Uint8Array(192), v = new DataView(b.buffer);
  v.setUint32(0, 0x41434156, true); b[6] = 4; b[10] = 90; b[11] = 2; b[190] = prog;
  return b;
};
async function fm(name, m) {
  const { instance } = await WebAssembly.instantiate(readFileSync("build/emu-catch/fm-arcave.wasm"), {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  const s = save(4);
  new Uint8Array(ex.memory.buffer, ex.web_store(), s.length).set(s); ex.web_store_set(s.length);
  ex.web_wide(m);
  ex.web_boot();
  return { ex, name, m, midi: [], snd: 0, sndn: 0 };
}
// the two pairs; a role ("A" or "B") stands for its copy in both
const W = { A: await fm("A", 160), B: await fm("B", 0) }, R = { A: await fm("A'", 0), B: await fm("B'", 0) };
const PAIRS = [W, R], ALL = [W.A, W.B, R.A, R.B];
if (W.A.ex.web_screen_w() !== 560 || W.B.ex.web_screen_w() !== 240) fail("the margins were not taken (" + W.A.ex.web_screen_w() + ", " + W.B.ex.web_screen_w() + ")");
const pump = (a, b) => {
  for (let v; (v = a.ex.web_midi_out()) >= 0;) { a.midi.push(v); if ((v & 255) === 0xBF) b.ex.web_midi(v & 255, v >> 8 & 127, v >> 16 & 127); }
};
function tick(f, n) {                                       // n frames of sound, folded into a running sum of every sample
  f.ex.web_render(n);
  const l = new Float32Array(f.ex.memory.buffer, f.ex.web_out_l(), n), r = new Float32Array(f.ex.memory.buffer, f.ex.web_out_r(), n);
  let h = f.snd;
  for (let i = 0; i < n; i++) h = (Math.imul(h, 31) + Math.round(l[i] * 32768) * 7 + Math.round(r[i] * 32768)) | 0;
  f.snd = h; f.sndn += n;
}
function run(ms, only) {                                    // only: a role, run alone (both its copies), nothing passed
  for (let i = 0; i < ms * 441 / 1280; i++) {
    for (const P of PAIRS) for (const role of only ? [only] : ["A", "B"]) tick(P[role], 128);
    if (!only) for (const P of PAIRS) { pump(P.A, P.B); pump(P.B, P.A); }
  }
}
const each = (role, fn) => { for (const P of PAIRS) fn(P[role].ex); };
const tap = (role, btn, ms = 120) => { each(role, (ex) => ex.web_buttons(1 << btn)); run(60); each(role, (ex) => ex.web_buttons(0)); run(ms); };
const turn = (role) => { each(role, (ex) => ex.web_enc(3, 1)); run(150); };
const st = (f) => { const d = f.ex.web_duo(); return { state: d & 15, seat: d >> 4 & 3, peer: d >> 6 & 1, game: d >> 8 & 15, prog: d >> 12 & 15, done: d >> 16 & 1, stars: d >> 17 & 3, np: d >> 20 & 3 }; };
const scene = (f) => f.ex.web_scene() & 255;
const both = (cond) => cond(st(W.A)) && cond(st(W.B));
const until = (what, cond, ms) => { for (let t = 0; t < ms; t += 100) { if (cond()) return; run(100); } fail(what + " (A " + JSON.stringify(st(W.A)) + ", B " + JSON.stringify(st(W.B)) + ")"); };
let shots = 0;
function shot(f, label) {                                   // the picture as wide as it is drawn
  const w = f.ex.web_screen_w(), px = new Uint16Array(f.ex.memory.buffer, f.ex.web_screen(), w * 240), o = Buffer.alloc(w * 240 * 3);
  for (let i = 0; i < w * 240; i++) { const c = px[i]; o[i * 3] = (c >> 11) * 255 / 31; o[i * 3 + 1] = (c >> 5 & 63) * 255 / 63; o[i * 3 + 2] = (c & 31) * 255 / 31; }
  writeFileSync(`${OUT}/duowide-${String(shots++).padStart(2, "0")}-${label}.ppm`, Buffer.concat([Buffer.from(`P6 ${w} 240 255\n`), o]));
}
function same(what, a, b) {                                 // a copy and the copy it is compared with: everything that happened
  const sa = st(a), sb = st(b);
  if (JSON.stringify(sa) !== JSON.stringify(sb)) fail(`${what}: ${a.name} and ${b.name} are in different states (${JSON.stringify(sa)}, ${JSON.stringify(sb)})`);
  if (a.ex.web_duo_score(-1) !== b.ex.web_duo_score(-1)) fail(`${what}: ${a.name} scored ${a.ex.web_duo_score(-1)}, ${b.name} ${b.ex.web_duo_score(-1)}`);
  if (a.ex.web_tick() !== b.ex.web_tick() || a.ex.web_clock_q8() !== b.ex.web_clock_q8()) fail(`${what}: ${a.name} and ${b.name} have different clocks`);
  if (a.midi.length !== b.midi.length || a.midi.some((v, i) => v !== b.midi[i])) {
    const i = a.midi.findIndex((v, k) => v !== b.midi[k]);
    fail(`${what}: ${a.name} and ${b.name} sent different MIDI (${a.midi.length} and ${b.midi.length} messages; first difference at ${i})`);
  }
  if (a.snd !== b.snd || a.sndn !== b.sndn) fail(`${what}: ${a.name} and ${b.name} sounded different`);
  a.ex.web_save_now(); b.ex.web_save_now();
  const n = a.ex.web_store_len(), sa2 = new Uint8Array(a.ex.memory.buffer, a.ex.web_store(), n), sb2 = new Uint8Array(b.ex.memory.buffer, b.ex.web_store(), b.ex.web_store_len());
  if (n !== sb2.length || sa2.some((v, i) => v !== sb2[i])) fail(`${what}: ${a.name} and ${b.name} saved different bytes`);
}

// ---- into the well, both pairs alike: A has been on a while longer than B
run(3000, "A"); run(1500, "B");
for (const role of ["A", "B"]) {                            // PLAY past the title, then roll right, pressing PLAY, until the well takes Rock
  const f = W[role];
  for (let t = 0; t < 40000 && scene(f) !== 1; t += 500) { each(role, (ex) => ex.web_buttons(1 << 12)); run(80, role); each(role, (ex) => ex.web_buttons(0)); run(420, role); }
  if (scene(f) !== 1) fail(role + " never reached the cave");
  for (let t = 0; t < 30000 && scene(f) !== 5; t += 160) { each(role, (ex) => ex.web_enc(2, 1)); run(80, role); each(role, (ex) => ex.web_buttons(1 << 12)); run(40, role); each(role, (ex) => ex.web_buttons(0)); run(40, role); }
  if (scene(f) !== 5) fail(role + " never found the well");
}
shot(W.A, "lobby");
until("the two did not find each other", () => both((s) => s.state === 1 && s.peer), 5000);
if (st(W.A).seat === st(W.B).seat) fail("both took the same seat");
run(2500); shot(W.A, "menu");
same("in the list", W.A, R.A); same("in the list", W.B, R.B);
console.log(`found each other: A (margin 160) seat ${st(W.A).seat}, B (margin 0) seat ${st(W.B).seat}`);

// ---- the five, each a whole round
const GAMES = [[2, "POTION CHOIR"], [1, "TWIN ROAD"], [0, "ECHO STEPS"], [3, "NOTE RALLY"], [5, "ONE VOICE"]];
for (const [g, nm] of GAMES) {
  for (let i = 0; i < g; i++) turn("A");                   // the list starts at its top each time
  tap("A", 12, 400);
  until(nm + "'s card did not open on both", () => both((s) => s.state === 2 && s.game === g), 3000);
  shot(W.A, `card-${g}`);
  let k = 0;                                               // PLAY on both through what the card has (an opening, a lesson), to ready
  for (; k < 60 && !both((s) => s.state >= 3); k++) {
    if (k === 2) shot(W.A, `opening-${g}`);
    if (st(W.A).state === 2) tap("A", 12, 250);
    if (st(W.B).state === 2) tap("B", 12, 250);
    run(300);
  }
  if (!both((s) => s.state >= 3)) fail(nm + " never started on both");
  until(nm + " did not start on both", () => both((s) => s.state === 4), 12000);
  const d = Math.abs(W.A.ex.web_tick() - W.B.ex.web_tick());
  if (d > 3) fail(`clocks ${d} ticks apart in ${nm}`);
  run(6000); shot(W.A, `play-${g}`); run(6000); shot(W.A, `play2-${g}`);
  until("no result on both in " + nm, () => both((s) => s.done), 120000);
  run(300); shot(W.A, `result-${g}`);
  const a = W.A.ex.web_duo_score(-1), b = W.B.ex.web_duo_score(-1), sa = st(W.A), sb = st(W.B);
  console.log(`  ${nm}: A ${a} (${sa.stars} stars), B ${b} (${sb.stars} stars); A' ${R.A.ex.web_duo_score(-1)}, B' ${R.B.ex.web_duo_score(-1)}; ${W.A.midi.length} and ${W.B.midi.length} messages so far`);
  if (a !== b) fail(`${nm}: A (margin 160) scored ${a}, B (margin 0) ${b}`);
  if (sa.stars !== sb.stars || sa.done !== sb.done || sa.game !== sb.game || sa.state !== sb.state || sa.prog !== sb.prog) fail(`${nm}: A and B ended in different states (${JSON.stringify(sa)}, ${JSON.stringify(sb)})`);
  if (sa.stars < 3) fail(`${nm}: ${sa.stars} stars for two who never miss`);
  same(nm, W.A, R.A); same(nm, W.B, R.B);
  tap("A", 12, 300); tap("B", 12, 300);
  until("not back at the list after " + nm, () => both((s) => s.state === 1), 3000);
}
same("at the end", W.A, R.A); same("at the end", W.B, R.B);
console.log(`ok: margin 160 and margin 0 stayed in step through all five (${W.A.midi.length} + ${W.B.midi.length} messages, ${shots} pictures in ${OUT}/duowide-*.ppm)`);
