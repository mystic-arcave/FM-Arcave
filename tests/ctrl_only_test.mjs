// SPDX-License-Identifier: GPL-3.0-only
// PLAY WITH MY FM-1, THIS BROWSER'S SAVE (the first screen's "THE FM-1 IS ONLY THE CONTROLLER: NOTHING ON IT CHANGES"),
// by Bluetooth, without an FM-1: does the FM-1's save stay as it was? One copy of the browser build plays the FM-1 (the
// same code), another the page's own game; web/emu/remote.js between them as web/emu/index.html uses it with ctrlOnly
// (the save the FM-1 sends as it connects left unread, no save ever sent to it, remote.stop() to let it go), over the
// made-up Bluetooth link of tests/remote_ble_test.mjs. The FM-1's save and its rock's place (profile and songs) are taken
// byte for byte before the link, as it joins, after a minute played on it, and after the FM-1 has run its own game for a
// while once let go. What it shows (2026-11-30): nothing played in the browser ever reaches the FM-1, but the FM-1 itself
// writes its own save once as any link starts (arcave.c fmr_game_enter: save_now, so the page gets it fresh): its time
// played (save_t.play_s) is the only thing in it that differs from before. Byte for byte untouched would need that write
// left out for a controller, a firmware change not made here.
//   node tests/ctrl_only_test.mjs        (after web/emu/build.sh)
import { readFileSync } from "node:fs";
import { Fm1Remote, bleAccess } from "../web/emu/remote.js";
import { blePack, BleDecoder, Outbox } from "../web/link/ble.js";
import { MP } from "../web/emu/saves.js";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const IV = 15, CAP = 20, NOTIFY = 2, BT_OQ = 64, RING = 64, POLL = 4;

async function fm(store) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
  new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).fill(255);
  ex.web_boot();
  return { ex };
}
const storeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_store(), f.ex.web_store_len()).slice();
const placeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_prof(), MP.LEN).slice();
const leds = (f) => [f.ex.web_lit_buttons(), f.ex.web_lit_keys(), f.ex.web_dim_keys(), f.ex.web_breath_buttons()];
const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
const diff = (a, b) => { for (let i = 0; i < Math.max(a.length, b.length); i++) if (a[i] !== b[i]) return i; return -1; };

// the FM-1: a save with the jukebox mended, which has made its rock (a profile) as an FM-1 does when it saves
const old = new Uint8Array(192), dv = new DataView(old.buffer);
dv.setUint32(0, 0x41434156, true); old[6] = 4; old[10] = 90; old[11] = 2;
const F = await fm(old);
const D = await fm(null);                          // (the page's own game: this browser's save)
let now = 0;
const btq = [], toPage = new BleDecoder(), toFm1 = new BleDecoder(), writes = [], ring = [];
const port = { id: "ble:test", name: "FM-ARCAVE 3F2A", kind: "ble", state: "on" };
port.out = new Outbox((pkt) => new Promise((res) => writes.push({ pkt, res })));
port.send = (bytes) => { if (port.state === "on") port.out.send(bytes); };
const acc = bleAccess(port);
let saveSeen = 0, inputs = 0;
const R = new Fm1Remote(acc, {
  now: () => now,
  onState: () => {},
  onSave: () => { saveSeen++; },                   // (ctrlOnly: the FM-1's save left unread, the game here goes on)
  onInput: (b, k) => { inputs++; D.ex.web_buttons(b); D.ex.web_keys(k); },
  onKnob: (id, n) => D.ex.web_enc(id, n),
  onKept: () => fail("the FM-1 said it kept a save: none was sent"),
});
const yieldNow = () => new Promise((r) => setImmediate(r));
async function run(ms, linked = true) {
  for (let t = 0; t < ms; t++) {
    now++;
    if (linked && now % IV === 0) {
      for (let k = 0; k < NOTIFY; k++) { const pkt = blePack(btq, now, CAP); if (!pkt) break; for (const m of toPage.take(pkt)) acc.heard(m.d, now); }
      if (writes.length) { const w = writes.shift(); for (const m of toFm1.take(w.pkt)) if (ring.length < RING) ring.push(m.d); w.res(); }
    }
    if (now % POLL === 0) for (const d of ring.splice(0)) F.ex.web_midi(d[0], d[1], d[2]);
    F.ex.web_bt_room(BT_OQ - btq.length);
    F.ex.web_render(44); D.ex.web_render(44);
    if (now % 10 === 0) { F.ex.web_render(1); D.ex.web_render(1); }
    for (let v; (v = F.ex.web_midi_out()) >= 0;) if (linked && btq.length < BT_OQ) btq.push([[v & 255, v >> 8 & 127, v >> 16 & 127]]);
    while (D.ex.web_midi_out() >= 0);
    if (now % 20 === 0) R.tick();
    if (now % 33 === 0 && R.state === "connected") R.lights(leds(D));   // (the page's lights on the FM-1; never a save)
    await yieldNow();
  }
}
await run(1500, false);
F.ex.web_save_now(); await run(1500, false);       // (the FM-1 as it stands before the link: its save and its rock written)
const store0 = storeOf(F), place0 = placeOf(F);
if (!store0.length) fail("(the FM-1's save is empty: the test's own setup)");
R.start();
for (let t = 0; t < 20000 && R.state !== "connected"; t += 10) await run(10);
if (R.state !== "connected") fail("the page and the FM-1 never linked (state " + R.state + ")");
for (let t = 0; t < 15000 && !saveSeen; t += 10) await run(10);
const PLAY_S = 120;                                // (save_t.play_s: after save1_t's 120 bytes)
const store1 = storeOf(F), place1 = placeOf(F), d1 = [];
for (let i = 0; i < store1.length; i++) if (store1[i] !== store0[i]) d1.push(i);
if (d1.some((i) => i < PLAY_S || i > PLAY_S + 3)) fail("as the link started the FM-1's save changed in more than its time played: bytes " + d1.join(", "));
ok(`linked by Bluetooth as a controller only: the FM-1 sent its save as it joined (${saveSeen}), the page left it unread; the FM-1 wrote its own save once as it joined, only its time played different (${d1.length ? "bytes " + d1.join(", ") : "nothing"})`);
// a minute of play on the FM-1's own keys, buttons and knobs: the page's game runs on them
const P = (b, ms = 120) => { F.ex.web_buttons(1 << b); return run(ms).then(() => { F.ex.web_buttons(0); return run(200); }); };
for (let i = 0; i < 20; i++) {
  await P(12);                                     // PLAY
  F.ex.web_keys(1 << (i % 27)); await run(150); F.ex.web_keys(0); await run(150);
  F.ex.web_enc(2, i & 1 ? 1 : -1); await run(100);
  await P(i % 3 ? 9 : 7, 200);                     // SAVE, GLO
  await run(1800);
}
if (!inputs) fail("the FM-1's keys and buttons never reached the page");
const mid = storeOf(F), midPlace = placeOf(F);
if (!same(mid, store1)) fail("the FM-1's save changed while it was the controller (first byte that differs: " + diff(mid, store1) + ")");
if (!same(midPlace, place1)) fail("the FM-1's rock's place changed while it was the controller (first byte that differs: " + diff(midPlace, place1) + ")");
ok(`a minute played on the FM-1's keys, buttons and knobs (${inputs} inputs reached the page's game): its save (${store0.length} B) and its rock's place (${MP.LEN} B) the same as it joined, byte for byte`);
R.stop();
await run(3000, false);
await run(20000, false);                            // (the FM-1 itself again, its own game running)
const after = storeOf(F), afterPlace = placeOf(F);
if (!same(after, store1)) fail("the FM-1's save changed after it was let go (first byte that differs: " + diff(after, store1) + ")");
if (!same(afterPlace, place1)) fail("the FM-1's rock's place changed after it was let go");
ok("let go (as the page does it for a controller: no goodbye save) and its own game run 23 s: its save and its place still the same, byte for byte");
console.log("ctrl_only: all passed");
