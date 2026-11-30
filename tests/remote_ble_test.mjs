// SPDX-License-Identifier: GPL-3.0-only
// PLAY WITH MY FM-1 (BLUETOOTH) without an FM-1: as tests/remote_test.mjs, but the two are joined by a made-up Bluetooth
// link as slow as a computer gives: a connection event every 15 ms, packets of 20 octets (the smallest MTU), two
// notifications an event from the FM-1 (firmware/bt/ble/ble_cfg.h, BLE_MIDI_PER_EVENT) out of its queue of 64 (a full
// queue drops, as bt_oq_put does), one write an event from the page. Both ways go through the real BLE-MIDI packets
// (web/link/ble.js), the page's side through the real write queue (Outbox) and remote.js's bleAccess.
//   node tests/remote_ble_test.mjs        (after web/emu/build.sh)
//   node tests/remote_ble_test.mjs mac    as a Mac does it: the page's writes taken at once into the computer's own
//                                         queue and six packets an event, the FM-1's ring of 64 coming in read every 4 ms
//                                         but now and then not for 40 ms (a picture, the sound): a full ring drops
// The FM-1's save comes over whole with nothing dropped, paced by the room in its queue (bt_tx_room); the panel and the
// lights; the page's save kept on the FM-1 with nothing dropped and no hello missed; goodbye. Then a language pack
// (the LANGUAGES page, web/emu/langs.js) sent the same way to the FM-1 with its built-in packs left out.
import { readFileSync } from "node:fs";
import { Fm1Remote, bleAccess } from "../web/emu/remote.js";
import { Game } from "../web/emu/saves.js";
import { blePack, BleDecoder, Outbox } from "../web/link/ble.js";
import { Fm1Langs } from "../web/emu/langs.js";
import { existsSync } from "node:fs";
const same0 = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const MAC = process.argv[2] === "mac";
const IV = 15, CAP = 20, NOTIFY = 2, WRITES = MAC ? 6 : 1, BT_OQ = 64, RING = 64;
const POLL = 4, STALL_EVERY = MAC ? 300 : 0, STALL = 40;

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
const lang = (f) => f.ex.web_scene() >> 16 & 255;
const remoteOn = (f) => f.ex.web_remote() & 1;
const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);

const old = new Uint8Array(192), dv = new DataView(old.buffer);   // the FM-1: a save from 0.19, the jukebox mended
dv.setUint32(0, 0x41434156, true); old[4] = 0; old[6] = 4; old[10] = 90; old[11] = 2;
const F = await fm(old);
let D = await fm(null);
let now = 0;

// the link. The FM-1's side: what midi_send gives Bluetooth waits in a queue of 64, two packets go each event
const btq = [];                                    // groups of one message, as blePack takes them
let btDropped = 0, btMax = 0;
const toPage = new BleDecoder(), toFm1 = new BleDecoder();
// the page's side: a BlePorts port as ble.js makes one, its writes taken one an event
const writes = [];
const port = { id: "ble:test", name: "FM-ARCAVE 3F2A", kind: "ble", state: "on" };
port.out = new Outbox((pkt) => MAC ? (writes.push({ pkt, res() {} }), Promise.resolve())   // (taken at once: the computer's queue)
  : new Promise((res) => writes.push({ pkt, res })));
port.send = (bytes) => { if (port.state === "on") port.out.send(bytes); };
const acc = bleAccess(port);
let fm1In = 0, ringDropped = 0, ringMax = 0;
const ring = [];                                   // the FM-1's MIDI input ring (usb.c MQ): Bluetooth's interrupt fills it

let saveIn = null, kept = [], states = [];
const R = new Fm1Remote(acc, {
  now: () => now,
  onState: (s, d) => states.push(d || s),
  onSave: (b) => { saveIn = b; },
  onInput: (b, k) => { D.ex.web_buttons(b); D.ex.web_keys(k); },
  onKnob: (id, n) => D.ex.web_enc(id, n),
  onKept: (r) => kept.push(r),
});
let frameAt = 0, pageLen = 0, extra = null;
const yieldNow = () => new Promise((r) => setImmediate(r));
async function run(ms) {
  for (let t = 0; t < ms; t++) {
    now++;
    if (now % IV === 0) {                          // a connection event
      for (let k = 0; k < NOTIFY; k++) {
        const pkt = blePack(btq, now, CAP);
        if (!pkt) break;
        for (const m of toPage.take(pkt)) acc.heard(m.d, now);
      }
      for (let k = 0; k < WRITES && writes.length; k++) {
        const w = writes.shift();
        for (const m of toFm1.take(w.pkt)) { if (ring.length < RING) ring.push(m.d); else ringDropped++; fm1In++; }
        w.res();
      }
    }
    ringMax = Math.max(ringMax, ring.length);
    const stalled = STALL_EVERY && now % STALL_EVERY < STALL;
    if (now % POLL === 0 && !stalled) for (const d of ring.splice(0)) F.ex.web_midi(d[0], d[1], d[2]);   // link_poll
    F.ex.web_bt_room(BT_OQ - btq.length);
    F.ex.web_render(44); D.ex.web_render(44);
    if (now % 10 === 0) { F.ex.web_render(1); D.ex.web_render(1); }
    for (let v; (v = F.ex.web_midi_out()) >= 0;) {
      if (btq.length < BT_OQ) btq.push([[v & 255, v >> 8 & 127, v >> 16 & 127]]); else btDropped++;
    }
    btMax = Math.max(btMax, btq.length);
    while (D.ex.web_midi_out() >= 0);
    if (now % 20 === 0) { R.tick(); if (extra) extra.tick(); }
    if (now - frameAt >= 33) {
      frameAt = now;
      R.lights(leds(D));
      const g = D.ex.web_store_gen();
      if (g !== D.gen) { D.gen = g; const s = storeOf(D); if (R.state === "connected" && !R.leaving && s.length === pageLen) R.sendSave(s); }
    }
    await yieldNow();                              // (the write queue's promises)
  }
}
const until = async (what, cond, ms) => { for (let t = 0; t < ms; t += 10) { if (cond()) return t; await run(10); } fail(what); };

await run(1000);
// 1. the FM-1's save, across a slow link, nothing dropped
const fBefore = storeOf(F);                        // (its flash as the link starts: nothing is written then, Ben 2026-11-30)
R.start();
const tSave = await until("the FM-1's save never came over Bluetooth", () => saveIn, 15000);
// (2026-11-30, Ben: nothing written as a link starts) the save that comes is the FM-1's game as it is, made in RAM (the
// rock's mirror in it as the FM-1 last wrote one): read by the game, the FM-1's own save, its time played as far on as it ran
const GM = new Game(WASM), UP = await GM.upgrade(old), aIn = await GM.about(saveIn), aUp = UP && await GM.about(UP);
if (!remoteOn(F)) fail("the FM-1 is not in remote mode");
if (!aUp || !aIn.ok || saveIn.length !== UP.length || ["story", "lang", "name", "tickets", "crystals", "well"].some((k) => aIn[k] !== aUp[k]) || aIn.played < aUp.played)
  fail("the save that came is not the FM-1's: " + JSON.stringify({ came: aIn, its: aUp }));
const fsave = storeOf(F);
if (!same0(fsave, fBefore)) fail("the FM-1 wrote its save as the link started");
if (btDropped) fail(`the FM-1's Bluetooth queue overflowed: ${btDropped} messages dropped (the most waiting: ${btMax})`);
ok(`the FM-1's save over Bluetooth (${saveIn.length} bytes in ${(tSave / 1000).toFixed(1)} s), its queue never full (at most ${btMax} of ${BT_OQ} waiting)`);

// 2. the page's game from it; the panel and the lights
D = await fm(saveIn); pageLen = saveIn.length; frameAt = now;
await run(1000);
// the next language, chosen as it is after the title: GLO, SELECT down to LANGUAGE, OCT+ (in the settings: on), GLO
const tapF = async (b) => { F.ex.web_buttons(1 << b); await run(60); F.ex.web_buttons(0); await run(250); };
const nextLang = async () => { await tapF(7); F.ex.web_enc(0, 1); await run(150); F.ex.web_enc(0, 1); await run(150); await tapF(1); await tapF(7); };
await nextLang(); await run(150);
if (lang(D) !== 1) fail("LANGUAGE in the settings, from the FM-1, did not change the page's language: " + lang(D));
F.ex.web_keys(1 << 5); await run(60);
if (R.keys !== 1 << 5) fail("a key held on the FM-1 is not held in the page: " + R.keys);
F.ex.web_keys(0); await run(60);
if (R.keys !== 0) fail("a key let go on the FM-1 is still held in the page");
await run(600);
if (leds(F).join() !== leds(D).join()) fail(`the FM-1's lights ${leds(F)} are not the page's ${leds(D)}`);
ok("buttons and keys from the FM-1 reach the page by Bluetooth; the page's lights reach the FM-1");

// 3. the page's save kept on the FM-1, nothing dropped, no hello missed while it went
const at = now;
await until("the page's save was never kept on the FM-1", () => kept.includes(1), 30000);
if (!same(storeOf(F), storeOf(D))) fail("the FM-1 does not hold the page's save");
if (port.out.dropped) fail(`the page's write queue dropped ${port.out.dropped} sends`);
if (ringDropped) fail(`the FM-1's ring coming in overflowed: ${ringDropped} messages dropped (the most waiting: ${ringMax})`);
if (states.includes("lost") || states.includes("damaged")) fail("the link was taken for lost, or a save for damaged: " + states.join(" "));
if (!remoteOn(F)) fail("the FM-1 left remote mode while the page's save came (a hello missed)");
if (btDropped) fail(`the FM-1's Bluetooth queue overflowed: ${btDropped} dropped`);
ok(`the page's save kept on the FM-1 by Bluetooth, byte for byte (${((now - at) / 1000).toFixed(1)} s, ${WRITES} 20-octet write${WRITES > 1 ? "s" : ""} an event, at most ${ringMax} of ${RING} waiting in the FM-1)`);

// 4. let go straight after playing (the page's button): the game saved at once, kept by Bluetooth, then the goodbye
await nextLang();                                                   // a third language, not yet saved
if (lang(D) !== 2) fail("LANGUAGE in the settings, from the FM-1, did not change the page's language again: " + lang(D));
D.ex.web_save_now(); D.gen = D.ex.web_store_gen();
const t0 = now, leaving = R.leave(storeOf(D));
await until("letting go never finished", () => !R.leaving, 30000);
const how = await leaving;
if (how !== "kept") fail("letting go: the last save was " + how);
await run(500);
if (remoteOn(F)) fail("the goodbye did not reach the FM-1");
if (lang(F) !== 2) fail("the FM-1 did not keep what was played just before letting go (language " + lang(F) + ")");
ok(`let go straight after playing: the last save kept by Bluetooth (${((now - t0) / 1000).toFixed(1)} s), then goodbye; the FM-1 is itself again`);
if (ringDropped) fail(`the FM-1's ring coming in overflowed: ${ringDropped} dropped`);

// 5. a language pack by Bluetooth: FRANÇAIS, 16 KB, to the FM-1 as one with only English (its built-in packs left out)
if (existsSync("build/lang/fr.fmlang")) {
  const FR = new Uint8Array(readFileSync("build/lang/fr.fmlang"));
  F.ex.web_lang_builtin(0);
  const L = new Fm1Langs(acc, { now: () => now }); extra = L;
  const done = (p) => { const o = { v: undefined, e: null, ok: false }; p.then((v) => { o.v = v; o.ok = true; }, (e) => { o.e = e; o.ok = true; }); return o; };
  const op = done(L.open(30000));
  await until("the language place was never read by Bluetooth", () => op.ok, 40000);
  if (op.e) fail("opening the language place by Bluetooth: " + op.e.message);
  const t1 = now, sp = done(L.send(FR));
  await until("FRANÇAIS was never kept by Bluetooth", () => sp.ok, 240000);
  if (sp.e || sp.v !== 0 || L.info.pack?.num !== 3) fail("FRANÇAIS by Bluetooth: " + (sp.e ? sp.e.message : "answer " + sp.v));
  const took = now - t1;
  L.close(); await run(4000); extra = null;
  if ((F.ex.web_lang_now() & 255) !== 3) fail("after the pack by Bluetooth the FM-1 is not in French");
  if (ringDropped || btDropped || port.out.dropped) fail(`a pack by Bluetooth: ${ringDropped} dropped coming in, ${btDropped} going out, ${port.out.dropped} in the page's queue`);
  ok(`a language pack by Bluetooth: FRANÇAIS (${FR.length} bytes) kept in ${(took / 1000).toFixed(1)} s, nothing dropped; the FM-1 starts again in French`);
}
console.log(`remote by Bluetooth${MAC ? " (as a Mac)" : ""}: all passed`);
