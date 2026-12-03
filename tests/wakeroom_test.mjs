// SPDX-License-Identifier: GPL-3.0-only
// Waking in the music room (2026-12-01, Ben: "If the player turns of their FM-1 or closes/refreshes the browser and the
// room they last were is was the music room, it should be in the music room you reappear in"), in the browser build run
// here in Node, as tests/oct_test.mjs runs it:
//   a new game   PLAY on the title, GLO held through the count: the beam into the music room, the jukebox not mended;
//                a game started from that save (the FM-1 off and on, the page reloaded): PLAY on its title, in the room;
//                out of its door: the Arcave's entrance (the story still 1), and a game from that save wakes in the cave
//   the story    the jukebox mended, into the room: a game from that save wakes in the room; out of the door, the
//                tunnel's end
//   node tests/wakeroom_test.mjs            (after web/emu/build.sh)
import { readFileSync } from "node:fs";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const BTN = { GLO: 7, PLAY: 12 }, SC_CAVE = 1, SC_ROOM = 6;

async function game(bytes = null) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (bytes) { new Uint8Array(ex.memory.buffer, ex.web_store(), bytes.length).set(bytes); ex.web_store_set(bytes.length); }
  ex.web_boot();
  const g = {
    ex, btn: 0,
    run(ms) { for (let i = 0; i < ms; i++) ex.web_render(44); return g; },
    press(b, ms = 80) { g.btn |= 1 << b; ex.web_buttons(g.btn); g.run(ms); g.btn &= ~(1 << b); ex.web_buttons(g.btn); g.run(60); return g; },
    scene() { return ex.web_scene() & 255; },
    story() { return ex.web_scene() >> 8 & 255; },
    x() { return ex.web_peek(3) & 0xFFFF; },
    cam() { return ex.web_peek(31); },
    door() {                                    // (rolled to the room's door, PLAY; until Rock is out of it, and where the camera is then)
      for (let i = 0; i < 8 && (ex.web_peek(19) >>> 14 & 1); i++) { g.press(13); g.run(400); }   // (the Hat, new to the room: REC, MAYBE LATER)
      g.run(900);
      for (let i = 0; i < 8; i++) { ex.web_enc(2, -6); g.run(150); } g.run(1200); g.press(BTN.PLAY);
      for (let i = 0; i < 150 && g.scene() === SC_ROOM; i++) g.run(20);
      g.cam0 = g.cam(); g.run(2500); return g;   // (the save 1.5 s after the room is left)
    },
    saved() { return new Uint8Array(ex.memory.buffer, ex.web_store(), ex.web_store_len()).slice(); },
  };
  return g;
}
const wake = async (bytes) => { const g = await game(bytes); g.run(3000); g.press(BTN.PLAY); g.run(3500); return g; };

{
  const g = await game();
  g.run(3000); g.press(BTN.PLAY); g.run(3000);
  g.btn = 1 << BTN.GLO; g.ex.web_buttons(g.btn); g.run(3700); g.btn = 0; g.ex.web_buttons(0); g.run(2500);
  if (g.scene() !== SC_ROOM) fail("a new game, GLO held through the count: not in the music room (scene " + g.scene() + ")");
  if (g.story() !== 1) fail("a new game teleported: the story at " + g.story() + ", not 1");
  ok("a new game: GLO held through the count, the beam into the music room (the jukebox not mended, the story at 1)");
  const h = await wake(g.saved());
  if (h.scene() !== SC_ROOM) fail("a game from that save: PLAY on its title, scene " + h.scene() + ", not the music room");
  ok("off and on in there (or the page reloaded): PLAY on the title, back in the music room");
  h.door();
  if (h.scene() !== SC_CAVE || h.story() !== 1) fail(`out of its door: scene ${h.scene()}, story ${h.story()}`);
  if (h.x() > 400 || h.cam0 > 200) fail(`out of the music room's door before the jukebox is mended: at x ${h.x()}, the camera at ${h.cam0}, not the Arcave's entrance`);
  const k = await wake(h.saved());
  if (k.scene() !== SC_CAVE) fail("a game from the save made outside the room: scene " + k.scene());
  ok(`out of its door: the Arcave's entrance (x ${h.x()}), the story still 1; a game from then on wakes in the cave`);
}
{
  const s = new Uint8Array(192); const v = new DataView(s.buffer); v.setUint32(0, 0x41434156, true); s[6] = 4; s[10] = 90; s[11] = 2;
  const g = await game(s);
  g.run(1500); g.ex.web_to_room(); g.ex.web_save_now(); g.run(200);
  const h = await wake(g.saved());
  if (h.scene() !== SC_ROOM || h.story() !== 4) fail(`the story told, off in the music room: scene ${h.scene()}, story ${h.story()}`);
  h.door();
  if (h.scene() !== SC_CAVE || h.x() < 400 || h.cam0 < 400) fail(`the story told, out of the room's door: scene ${h.scene()}, x ${h.x()}`);
  ok(`the jukebox mended: off in the music room, on in it; out of its door, the tunnel's end (x ${h.x()})`);
}
