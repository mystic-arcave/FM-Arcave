// SPDX-License-Identifier: GPL-3.0-only
// The settings' SOUND MIXER (2026-12-01, Ben), in the browser build run here in Node (as tests/oct_test.mjs runs it):
//   kept      in the cave: GLO, four lines down, PLAY: the SOUND MIXER; KNOB 1-4 to 3, 0, 5 and 6, REC held two seconds
//             (CHILD EAR PROTECTION on); a game started from that save has the same
//   carried   a save from before it (no levels in it) whose music room had ROCK'S SOUNDS SOFT and UI SOUNDS OFF: the
//             SOUND MIXER has ROCK SOUNDS at 5 and UI SOUNDS at 0, JUKEBOX and MASTER LEVEL full, the protection as it was;
//             one whose room had both on: everything full
//   the room  its own settings have no ROCK'S SOUNDS or UI SOUNDS lines: the first is the COUNT-IN (the METRONOME went in F1)
//   node tests/mixer_test.mjs            (after web/emu/build.sh)
import { readFileSync } from "node:fs";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const BTN = { GLO: 7, PLAY: 12, REC: 13 }, ENC = { SELECT: 0, KNOB1: 2, PRESETS: 6 };

async function game(bytes = null) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  let s = bytes;
  if (!s) { s = new Uint8Array(192); const v = new DataView(s.buffer); v.setUint32(0, 0x41434156, true); s[6] = 4; s[10] = 90; s[11] = 2; }
  new Uint8Array(ex.memory.buffer, ex.web_store(), s.length).set(s); ex.web_store_set(s.length);
  ex.web_boot();
  const g = {
    ex, btn: 0,
    run(ms) { for (let i = 0; i < ms; i++) ex.web_render(44); return g; },
    press(b, ms = 80) { g.btn |= 1 << b; ex.web_buttons(g.btn); g.run(ms); g.btn &= ~(1 << b); ex.web_buttons(g.btn); g.run(60); return g; },
    enc(e, n) { ex.web_enc(e, n); g.run(60); return g; },
    mix() { const v = ex.web_peek(30); return { lv: [v & 15, v >> 4 & 15, v >> 8 & 15, v >> 12 & 15], ear: v >> 16 & 1, page: v >> 17 & 1 }; },
    saved() { return new Uint8Array(ex.memory.buffer, ex.web_store(), ex.web_store_len()).slice(); },
  };
  return g;
}
const same = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);

let base;
{
  const g = await game();
  g.run(1500); g.ex.web_to_room(); g.run(1500); g.ex.web_to_cave(); g.run(1500);   // (the room once: its part of the save is there)
  if (!same(g.mix().lv, [8, 8, 8, 8]) || g.mix().ear) fail("a new game's SOUND MIXER is not all full, protection off: " + JSON.stringify(g.mix()));
  g.press(BTN.GLO); g.run(300);
  for (let i = 0; i < 4; i++) g.enc(ENC.SELECT, 1);
  g.press(BTN.PLAY); g.run(200);
  if (!g.mix().page) fail("PLAY on the fifth line did not open the SOUND MIXER");
  g.enc(ENC.KNOB1, -5).enc(ENC.KNOB1 + 1, -8).enc(ENC.KNOB1 + 2, -3).enc(ENC.KNOB1 + 3, -2);
  g.btn |= 1 << BTN.REC; g.ex.web_buttons(g.btn); g.run(1500);
  if (g.mix().ear) fail("CHILD EAR PROTECTION on before REC was held two seconds");
  g.run(700); g.btn = 0; g.ex.web_buttons(0); g.run(100);
  if (!g.mix().ear) fail("REC held two seconds: CHILD EAR PROTECTION not on");
  g.press(BTN.PLAY); g.run(100);
  if (g.mix().page) fail("PLAY on the SOUND MIXER did not go back to the list");
  g.press(BTN.GLO); g.run(2500);
  if (!same(g.mix().lv, [3, 0, 5, 6])) fail("the levels are " + g.mix().lv);
  ok("the SOUND MIXER: the fifth line of the settings, KNOB 1-4 its four levels, REC held two seconds CHILD EAR PROTECTION (not sooner), PLAY back");
  base = g.saved();
  const h = await game(base); h.run(500);
  if (!same(h.mix().lv, [3, 0, 5, 6]) || !h.mix().ear) fail("a game from that save: " + JSON.stringify(h.mix()));
  ok("kept in the save: a game started from it has the levels 3 0 5 6 and the protection on");
}
{
  const g0 = await game(base); g0.run(200);
  const room = g0.ex.web_save_part(2), m8 = room + g0.ex.web_save_part(10) + 8, tq = g0.ex.web_save_part(11);
  const old = (bits) => { const s = base.slice(); s[tq + 1 + 24] = 0; s[tq + 1 + 25] = 0; s[tq + 1 + 26] = 0; s[m8] = (s[m8] & 0x7C) | bits; return s; };
  if (base[room] !== 4) fail("the save's room part is not there (ver " + base[room] + ")");
  let h = await game(old(1 | 0x80)); h.run(500);
  if (!same(h.mix().lv, [8, 0, 5, 8]) || !h.mix().ear) fail("an older save, its room ROCK'S SOUNDS SOFT and UI SOUNDS OFF: " + JSON.stringify(h.mix()));
  h = await game(old(2)); h.run(500);
  if (!same(h.mix().lv, [8, 8, 0, 8])) fail("an older save, its room ROCK'S SOUNDS OFF: " + JSON.stringify(h.mix()));
  h = await game(old(0)); h.run(500);
  if (!same(h.mix().lv, [8, 8, 8, 8])) fail("an older save, its room with both on: " + JSON.stringify(h.mix()));
  ok("a save from before the SOUND MIXER: the music room's ROCK'S SOUNDS SOFT, OFF and UI SOUNDS OFF carried into it (5, 0, 0), the rest full, the protection as it was");
  h.ex.web_to_room(); h.run(1500);
  h.press(BTN.GLO); h.run(300); h.press(BTN.PLAY); h.run(300);
  const r = h.ex.web_peek(19);
  if (!(r >> 8 & 1)) fail("the music room's own settings did not open");
  h.enc(ENC.PRESETS, 1); h.run(100);
  if ((h.ex.web_peek(19) >> 25 & 3) !== 1) fail("the room's first line is not the COUNT-IN (PRESETS there did not turn it on)");
  ok("the music room's own settings: the COUNT-IN is the first line (ROCK'S SOUNDS and UI SOUNDS are the SOUND MIXER's; no METRONOME since F1)");
}
