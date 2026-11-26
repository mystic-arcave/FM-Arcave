// SPDX-License-Identifier: GPL-3.0-only
// OCT- and OCT+ outside the title (O7), in the browser build run here in Node, as tests/touch_test.mjs runs it:
//   the cave     OCT+ steps the keys' octave, the keys' quarter for it lit a moment, OCT+ lit while it is up; at either
//                end nothing more; the octave kept in the save (a second game from the first one's save has it)
//   kept         the title's language, the settings' OK, the music room's octave: OCT there as before, the keys' octave
//                untouched
//   UNDERSONG    two builds linked by their MIDI, as the Link page links them: OCT+ on one is a "yay!" on both, its Rock
//                bouncing on both screens; OCT- on the other a "hey!"; pressed fast, most are let go by
//   node tests/oct_test.mjs            (after web/emu/build.sh)
import { readFileSync } from "node:fs";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const BTN = { OCT_DOWN: 0, OCT_UP: 1, GLO: 7, PLAY: 12 };

// the game, from a save: none, or a 0.19 save with the jukebox mended (prog: UNDERSONG's chapters), or bytes kept
async function game(story4, prog = 0, bytes = null) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  let s = bytes;
  if (!s && story4) { s = new Uint8Array(192); const v = new DataView(s.buffer); v.setUint32(0, 0x41434156, true); s[6] = 4; s[10] = 90; s[11] = 2; s[190] = prog; }
  if (s) { new Uint8Array(ex.memory.buffer, ex.web_store(), s.length).set(s); ex.web_store_set(s.length); }
  ex.web_boot();
  const g = {
    ex, btn: 0,
    run(ms) { for (let i = 0; i < ms; i++) ex.web_render(44); return g; },
    press(b, ms = 80) { g.btn |= 1 << b; ex.web_buttons(g.btn); g.run(ms); g.btn &= ~(1 << b); ex.web_buttons(g.btn); g.run(60); return g; },
    oct() { return (ex.web_peek(22) & 15) - 1; },
    lit() { return ex.web_peek(23) & 0x7FFFFFF; },
    btnLit() { return ex.web_peek(22) >>> 16; },
    saved() { return new Uint8Array(ex.memory.buffer, ex.web_store(), ex.web_store_len()).slice(); },
  };
  return g;
}
const quarter = (o) => { const q = o + 1, lo = Math.floor(q * 27 / 4), hi = Math.floor((q + 1) * 27 / 4); return ((1 << hi) - 1) & ~((1 << lo) - 1); };

// ---- the cave: the keys' octave, its glow, its ends, kept in the save
{
  const g = await game(true);
  g.run(3000); g.press(BTN.PLAY); g.run(3500);
  g.ex.web_touch_goto(12); g.run(1500);
  if ((g.ex.web_scene() & 255) !== 1) fail("not in the cave (scene " + (g.ex.web_scene() & 255) + ")");
  if (g.oct() !== 0) fail("the keys' octave at the start: " + g.oct());
  g.press(BTN.OCT_UP); g.run(100);
  if (g.oct() !== 1) fail("OCT+ in the cave: the keys' octave " + g.oct());
  if (g.lit() !== quarter(1)) fail(`OCT+: the keys lit ${g.lit().toString(2)}, not the third quarter ${quarter(1).toString(2)}`);
  if (!(g.btnLit() & 1 << BTN.OCT_UP)) fail("OCT+: OCT+ not lit");
  g.run(900);
  if (g.lit() === quarter(1)) fail("the keys' glow still on a second later");
  if (!(g.btnLit() & 1 << BTN.OCT_UP)) fail("the keys an octave up: OCT+ no longer lit");
  g.press(BTN.OCT_UP); g.press(BTN.OCT_UP); g.press(BTN.OCT_UP); g.run(100);
  if (g.oct() !== 2) fail("OCT+ three times more: the keys' octave " + g.oct() + " (two up is the top)");
  if (g.lit() !== quarter(2)) fail("at the top: the last quarter not lit");
  for (let i = 0; i < 5; i++) { g.press(BTN.OCT_DOWN); g.run(150); }
  if (g.oct() !== -1) fail("OCT- five times: the keys' octave " + g.oct() + " (one down is the bottom)");
  if (!(g.btnLit() & 1 << BTN.OCT_DOWN) || (g.btnLit() & 1 << BTN.OCT_UP)) fail("the keys an octave down: OCT- not lit alone");
  ok("the cave: OCT+ an octave up (its quarter of the keys lit a moment, OCT+ lit while up), two up the top, one down the bottom (OCT- lit)");
  g.press(BTN.OCT_UP); g.press(BTN.OCT_UP); g.run(2500);   // (two up from one down: one up; saved 1.5 s later)
  if (g.oct() !== 1) fail("back up twice: " + g.oct());
  const h = await game(false, 0, g.saved());
  h.run(500);
  if (h.oct() !== 1) fail("a game started from that save: the keys' octave " + h.oct() + ", not 1");
  ok("the keys' octave is kept in the save: a game started from it has the keys an octave up");
}

// ---- where OCT keeps its old meaning: the title's language, the settings, the music room
{
  const g = await game(true);
  g.run(1500);
  const lang = () => g.ex.web_scene() >> 16 & 255;
  const l0 = lang();
  g.press(BTN.OCT_UP); g.run(300);
  if (lang() === l0) fail("OCT+ on the title: the language unchanged");
  if (g.oct() !== 0) fail("OCT+ on the title moved the keys' octave");
  g.press(BTN.OCT_DOWN); g.run(300);
  if (lang() !== l0) fail("OCT- on the title: not back to the language before");
  g.press(BTN.PLAY); g.run(3500); g.ex.web_touch_goto(12); g.run(1500);
  g.press(BTN.GLO); g.run(500);
  if (!(g.ex.web_peek(0) & 255)) fail("GLO in the cave: no settings");
  g.press(BTN.OCT_UP); g.run(500);   // (on the first line, PLAYER PROFILE: OK, its page)
  if (!(g.ex.web_peek(1) & 255)) fail("OCT+ on the settings' first line: the profile's page not opened");
  if (g.oct() !== 0) fail("OCT+ in the settings moved the keys' octave");
  ok("on the title OCT+ and OCT- are the language, in the settings OCT+ is OK (the profile's page); the keys' octave left alone");
  for (let i = 0; i < 4 && ((g.ex.web_peek(0) & 255) || (g.ex.web_peek(1) & 255)); i++) { g.press(BTN.GLO); g.run(500); }
  if ((g.ex.web_peek(0) & 255) || (g.ex.web_peek(1) & 255)) fail("GLO: the settings or the profile still open");
  g.ex.web_to_room(); g.run(1500); g.ex.web_room_open(1); g.run(1500);
  const ro = () => (g.ex.web_peek(23) >>> 28) - 2;
  const r0 = ro();
  g.press(BTN.OCT_UP); g.run(300);
  if (ro() !== r0 + 1) fail(`OCT+ at an instrument: its octave ${r0} -> ${ro()}`);
  if (g.oct() !== 0) fail("OCT+ in the music room moved the keys' octave");
  ok("in the music room OCT+ is the instrument's octave, as before; the keys' octave left alone");
}

// ---- UNDERSONG: two builds linked; an emote each way, its Rock bouncing on both; pressed fast, most let go by
{
  const A = await game(true, 4), B = await game(true, 4);
  A.ex.web_seed(1); B.ex.web_seed(2);
  let emotes = 0;
  const run = (ms) => { for (let i = 0; i < ms; i++) { A.ex.web_render(44); B.ex.web_render(44);
    for (const [a, b] of [[A, B], [B, A]]) for (let v; (v = a.ex.web_midi_out()) >= 0;) if ((v & 255) === 0xBF) {
      if (a === A && (v >> 8 & 127) === 117 && (v >> 16 & 15) === 0) emotes++;
      b.ex.web_midi(v & 255, v >> 8 & 127, v >> 16 & 127); } } };
  const D = (g) => g.ex.web_peek(20) >>> 0, st = (g) => D(g) >> 8 & 15, seat = (g) => D(g) >> 28 & 3;
  const E = (g) => g.ex.web_peek(22) >>> 0;
  const until = (what, cond, ms) => { for (let t = 0; t < ms; t += 50) { if (cond()) return; run(50); } fail(what); };
  const press = (g, b) => { g.ex.web_buttons(1 << b); run(80); g.ex.web_buttons(0); run(40); };
  run(500); A.ex.web_touch_goto(8); run(300); B.ex.web_touch_goto(8);
  until("the two never found each other in the well", () => st(A) === 1 && st(B) === 1, 12000);
  run(6500);   // (a full credit: three at once)
  const sa = seat(A), sb = seat(B);
  const o0 = A.oct();
  press(A, BTN.OCT_UP); run(60);
  if (!(E(B) >> (4 + sa) & 1) || !(E(B) >> (8 + sa) & 1)) fail(`OCT+ on A: no "yay!" from A's seat on B (${E(B).toString(16)})`);
  if (!(E(A) >> (4 + sa) & 1)) fail("OCT+ on A: A's own screen has no emote");
  run(100);
  if (!(E(A) >> (12 + sa) & 1) || !(E(B) >> (12 + sa) & 1)) fail("the emote: A's Rock not drawn bouncing on both screens");
  if (A.oct() !== o0) fail("OCT+ in UNDERSONG moved the keys' octave");
  if (st(A) !== 1 || st(B) !== 1) fail("an emote changed where the two are");
  run(1000);
  press(B, BTN.OCT_DOWN); run(60);
  if (!(E(A) >> (4 + sb) & 1) || (E(A) >> (8 + sb) & 1)) fail(`OCT- on B: no "hey!" from B's seat on A (${E(A).toString(16)})`);
  ok(`UNDERSONG: OCT+ on one build is a "yay!" on both, its Rock bouncing on both screens; OCT- on the other a "hey!"; the list stays as it was`);
  run(6500); emotes = 0;
  for (let i = 0; i < 10; i++) { press(A, i & 1 ? BTN.OCT_UP : BTN.OCT_DOWN); run(130); }   // (ten in 2.5 s)
  run(500);
  if (emotes < 3 || emotes > 4) fail(`ten emotes pressed in 2.5 s: ${emotes} sent (three at once, then one every two seconds)`);
  ok(`ten emotes pressed in 2.5 s: ${emotes} sent, the rest let go by`);
}
