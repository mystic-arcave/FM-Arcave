// SPDX-License-Identifier: GPL-3.0-only
// The install page's one bar (web/lib/install_flow.js, web/install/index.html; docs/MACHINES.md "The installer") without
// an FM-1: the firmware's write is a made-up updater that reports its steps as fm1ota.js does; what comes after it runs
// on a copy of the browser build playing the FM-1's part over a made-up Web MIDI port (as tests/machines_test.mjs) or a
// made-up Bluetooth link (as tests/remote_ble_test.mjs). The browser build carries all three machines itself, so the
// FM-1 here is told to say it carries none (info.builtin 0, as an FM-1 image without them does): every ledge without a
// loaded machine is then an empty cabinet to fill. Until CRYSTAL ROAD, JUICE WORKS and NIGHT BLOOM have files of their
// own (stages M2-M4) stand-ins take their numbers in the catalogue: GLOW CAPS' file, a header the browser game knows.
//   node tests/install_flow_test.mjs        (after web/emu/build.sh; uses build/machines/glowcaps.mmach when built)
// A fresh FM-1: no question, the three on ledges 1-3, the bar at 100 only after the third is checked and never going
// back. An FM-1 with FM-ARCAVE 0.30 (GLOW CAPS loaded on ledge 1, NIGHT BLOOM chosen for ledge 2): KEEP fills the two
// built-in ledges and leaves GLOW CAPS; the places as they were. CHOOSE: GLOW CAPS on ledge 2, THE SPRING in place 2.
// A machine that comes through damaged twice: sent again by itself once, then on the player's TRY AGAIN; skipped when
// the player says so. The machines alone by Bluetooth, with the words saying it.
import { readFileSync, existsSync } from "node:fs";
import { parseFile, Fm1Bank, ST, MAGIC, MAGIC_INST, RELOC, HEAD } from "../web/emu/machines.js";
import { bleAccess } from "../web/emu/remote.js";
import { blePack, BleDecoder, Outbox } from "../web/link/ble.js";
import { crc32 } from "../web/emu/saves.js";
import { Bar, shares, plan, picksFrom, install, machinesIn, isArcave, words, UNPLUG } from "../web/lib/install_flow.js";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");

// ---------------------------------------------------------------- files
function file(img, rel = []) {
  const b = img.slice(), v = new DataView(b.buffer), t = new Uint8Array(b.length - 4);
  v.setUint32(12, b.length, true);
  t.set(b.subarray(0, 16)); t.set(b.subarray(HEAD), 16); v.setUint32(16, crc32(t), true);
  const out = new Uint8Array(b.length + 4 * rel.length + 12), o = new DataView(out.buffer);
  out.set(b);
  rel.forEach((w, i) => o.setUint32(b.length + 4 * i, w, true));
  o.setUint32(b.length + 4 * rel.length, rel.length, true); o.setUint32(b.length + 4 * rel.length + 4, RELOC, true); o.setUint32(b.length + 4 * rel.length + 8, b.length, true);
  return out;
}
function twin(id, name, n = 3000, magic = MAGIC) {
  const b = new Uint8Array(n), v = new DataView(b.buffer);
  v.setUint32(0, magic, true); v.setUint16(4, 1, true); v.setUint16(8, id, true); v.setUint16(10, 1, true);
  for (let i = 0; i < name.length; i++) b[20 + i] = name.charCodeAt(i);
  for (let i = 40; i < n; i++) b[i] = (i * 7 + id) & 255;
  return b;
}
const real = existsSync("build/machines/glowcaps.mmach") ? parseFile(readFileSync("build/machines/glowcaps.mmach")) : null;
const caps = parseFile(file(twin(16, "GLOW CAPS", 8000)));
const spring = parseFile(file(twin(16, "THE SPRING", 5000, MAGIC_INST)));
// the stand-ins for the three: GLOW CAPS' own bytes (the real file when built) under the numbers 0-2 of the catalogue
const standIn = real || caps;
const FILES = { "road.mmach": standIn, "juice.mmach": standIn, "bloom.mmach": standIn, "glowcaps.mmach": caps, "slingbells.mmach": caps, "spring.minst": spring };
const CAT = {
  machines: [{ id: 0, name: "CRYSTAL ROAD", ver: 1, file: "road.mmach", fm1: true }, { id: 1, name: "JUICE WORKS", ver: 1, file: "juice.mmach", fm1: true },
    { id: 2, name: "NIGHT BLOOM", ver: 1, file: "bloom.mmach", fm1: true }, { id: 16, name: "GLOW CAPS", ver: 1, file: "glowcaps.mmach", fm1: true },
    { id: 18, name: "SLING BELLS", ver: 1, file: "slingbells.mmach", fm1: true }],
  instruments: [{ id: 16, name: "THE SPRING", ver: 1, file: "spring.minst", fm1: true }],
};
let fetched = 0;
const fileOf = async (e) => { fetched++; return FILES[e.file]; };

// ---------------------------------------------------------------- an FM-1, by USB or by Bluetooth
async function fm(store, bank) {
  const ex = (await WebAssembly.instantiate(WASM, {})).instance.exports;
  if (ex._initialize) ex._initialize();
  if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
  if (bank) new Uint8Array(ex.memory.buffer, ex.web_bank(), bank.length).set(bank);
  ex.web_boot();
  return { ex };
}
const storeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_store(), f.ex.web_store_len()).slice();
const bankOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_bank(), f.ex.web_bank_len()).slice();
const ledge = (f, i) => { const v = f.ex.web_ledge(i); return { own: v & 3, loaded: !!(v & 0x80), st: v >> 8 & 255, id: v >>> 16 }; };
const place = (f, j) => { const v = f.ex.web_place(j); return { loaded: !!(v & 0x80), st: v >> 8 & 255, id: v >> 16 & 0x7fff, on: v >>> 31 }; };

let now = 0, F = null, spoil = false, banks = [];
let usb = null, bt = null;
function usbPort() {
  const toFm1 = [], input = { name: "FM-1 MIDI", onmidimessage: null };
  const output = { name: "FM-1 MIDI", send: (d, at) => {   // (in time order, each when the page asked: as tests/machines_test.mjs)
    for (let k = 0; k + 2 < d.length || k === 0; k += 3) {
      const t = at === undefined ? now : at, i = toFm1.findIndex((m) => m[0] > t);
      toFm1.splice(i < 0 ? toFm1.length : i, 0, [t, d[k], d[k + 1], d[k + 2]]);
    }
  } };
  return { toFm1, input, access: { inputs: new Map([["i", input]]), outputs: new Map([["o", output]]), onstatechange: null } };
}
function btLink() {                                // (one write an event from the page, two notifications from the FM-1)
  const q = [], writes = [], ring = [], toPage = new BleDecoder(), toFm1 = new BleDecoder();
  const port = { id: "ble:test", name: "FM-ARCAVE 3F2A", kind: "ble", state: "on" };
  port.out = new Outbox((pkt) => new Promise((res) => writes.push({ pkt, res })));
  port.send = (bytes) => { if (port.state === "on") port.out.send(bytes); };
  return { q, writes, ring, toPage, toFm1, access: bleAccess(port) };
}
const sp = (st, d1, d2) => F.ex.web_midi(st, d1, spoil && d1 === 76 ? d2 ^ 1 : d2);   // (spoil: every byte of a piece damaged on the way)
const yieldNow = () => new Promise((r) => setImmediate(r));
async function run(ms) {
  for (let t = 0; t < ms; t++) {
    now++;
    if (usb) while (usb.toFm1.length && usb.toFm1[0][0] <= now) { const [, a, b, c] = usb.toFm1.shift(); sp(a, b, c); }
    if (bt && now % 15 === 0) {
      for (let k = 0; k < 2; k++) { const pkt = blePack(bt.q, now, 20); if (!pkt) break; for (const m of bt.toPage.take(pkt)) bt.access.heard(m.d, now); }
      if (bt.writes.length) { const w = bt.writes.shift(); for (const m of bt.toFm1.take(w.pkt)) bt.ring.push(m.d); w.res(); }
    }
    if (bt && now % 4 === 0) for (const d of bt.ring.splice(0)) sp(d[0], d[1], d[2]);
    if (bt) F.ex.web_bt_room(64 - bt.q.length);
    F.ex.web_render(44);
    if (now % 10 === 0) F.ex.web_render(1);
    for (let v; (v = F.ex.web_midi_out()) >= 0;) {
      const m = [v & 255, v >> 8 & 127, v >> 16 & 127];
      if (usb) usb.input.onmidimessage?.({ data: m, target: usb.input });
      if (bt && bt.q.length < 64) bt.q.push([m]);
    }
    if (now % 20 === 0) for (const b of banks) b.tick();
    if (bt) await yieldNow();
  }
}
async function settle(p, what, ms = 600000) {
  let done = false, val, err;
  p.then((v) => { done = true; val = v; }, (e) => { done = true; err = e; });
  for (let t = 0; t < ms && !done; t += 5) { await run(5); await null; await null; await null; if (t % 500 === 0) await yieldNow(); }
  if (!done) fail(what + ": nothing after " + ms + " ms");
  if (err) throw err;
  return val;
}
// an FM-1 image without the three (info.builtin 0): the browser build carries them, so its answer is told so
class NoBuilt extends Fm1Bank {
  async open(ms) { const r = await super.open(ms); this.info.builtin = 0; r.info = this.info; return r; }
  async refresh() { await super.refresh(); this.info.builtin = 0; return this.info; }
}
let checked = 0;
function opener(Kind = NoBuilt) {                  // the page's open(): a link to the FM-1, its bank read; every check counted
  return async () => {
    const b = new Kind(usb ? usb.access : bt.access, { now: () => now, onState: (s, d) => quiet("link", s, d ?? "", now) });
    for (const k of ["load", "loadPlace"]) { const f = b[k].bind(b); b[k] = async (...a) => { const r = await f(...a); if (!r) checked++; return r; }; }
    banks.push(b);
    const close = b.close.bind(b);
    b.close = () => { close(); banks = banks.filter((x) => x !== b); };
    await b.open();
    return b;
  };
}
// the made-up updater: the steps fm1ota.js reports for an image of n bytes; meanwhile the FM-1 is gone, then back
// with the new firmware: the save and the slots are kept (the bank lies outside the image)
const IMG = new Uint8Array(4096 * 4);
function updater(after) {
  return {
    async install(img, product, step) {
      step("start", "FM-1_960");
      for (let n = 1; n <= 40; n++) { step("verify", n); await run(5); }
      step("loader");
      const n2 = Math.ceil(img.length / 512) + 8;
      for (let a = 1; a <= n2; a++) { step("write", a); await run(5); }
      step("reboot");
      F = await after(); await run(1500);
      step("done", product);
      return product;
    },
  };
}
function recorder() {
  const vals = [];
  return { vals, bar: new Bar((v) => vals.push({ v, checked }), shares({ fw: true, lang: false, machines: 3 })) };
}
function barRight(what, vals, need) {
  for (let i = 1; i < vals.length; i++) if (vals[i].v < vals[i - 1].v) fail(what + ": the bar went back from " + vals[i - 1].v + " to " + vals[i].v);
  const at100 = vals.findIndex((x) => x.v >= 100);
  if (at100 !== vals.length - 1) fail(what + ": the bar reached 100 before the end");
  if (vals[at100].checked < need) fail(what + `: the bar reached 100 with ${vals[at100].checked} of ${need} machines checked`);
  if (vals.slice(0, -1).some((x) => x.checked < need && x.v >= 100)) fail(what + ": 100 before the last check");
}
const quiet = process.env.DBG ? (...a) => console.log("..", ...a) : () => {};

// ---------------------------------------------------------------- 1. a fresh FM-1
if (!isArcave({ text: "FM-1_272283" }) || isArcave({ text: "FM-1_272284" }) || !isArcave({ text: "FM-1_960" }) || !isArcave({ text: "FM-1_989" }) || isArcave({ text: "FM-1_990" }) || isArcave({ text: "FM-1_102" }) || isArcave({ text: "ota-FM-1_960" }))
  fail("isArcave: FM-ARCAVE's identities are FM-1_272283 and FM-1_960 to FM-1_989");
{
  const { vals, bar } = recorder(), said = [];
  checked = 0;
  usb = usbPort(); bt = null;
  F = await fm(null, null); await run(1200);          // (the stock firmware's FM-1 in the meantime: never asked)
  const r = await settle(install({
    updater: updater(() => fm(null, null)), img: IMG, product: "FM-1_960", bar, say: (t) => { said.push(t); quiet(t); }, log: quiet,
    machines: { open: opener(), picks: null, fresh: true, cat: CAT, file: fileOf, fm1: false, bt: false, failed: async (x) => fail("a fresh FM-1: a machine failed: " + x.job.name + ": " + x.why) },
  }), "a fresh FM-1's install");
  if (r.jobs.length !== 3 || r.jobs.some((j, i) => j.kind !== "ledge" || j.i !== i || j.act !== "load" || j.name !== ["SLING BELLS", "JUICE WORKS", "NIGHT BLOOM"][i]))
    fail("a fresh FM-1's jobs: " + JSON.stringify(r.jobs.map((j) => [j.kind, j.i, j.act, j.name])));
  await run(1000);
  for (let i = 0; i < 3; i++) { const l = ledge(F, i); if (!l.loaded || l.st !== ST.OK || l.id !== standIn.id) fail("a fresh FM-1's ledge " + (i + 1) + ": " + JSON.stringify(l)); }
  barRight("a fresh FM-1", vals, 3);
  if (!said.includes("MACHINE 2 OF 3: JUICE WORKS. " + UNPLUG)) fail("the words under the bar: " + said.filter((s) => /MACHINE/.test(s)).join(" | "));
  if (!said.filter((s) => !/^DONE/.test(s)).every((s) => s.endsWith(UNPLUG))) fail("a line under the bar without the do-not-unplug words");
  ok(`a fresh FM-1: no question; firmware, restart, then SLING BELLS, JUICE WORKS, NIGHT BLOOM sent and checked on ledges 1-3; the bar ${vals.length} steps up, never back, 100 only after the third check; "${UNPLUG}" under it throughout`);
}

// ---------------------------------------------------------------- 2. an FM-1 with FM-ARCAVE 0.30, KEEP
let before = null, oldStore = null, oldBank = null;
{
  usb = usbPort(); bt = null; checked = 0;
  F = await fm(null, null); await run(1200);
  const b = await settle(opener(Fm1Bank)(), "the 0.30 FM-1's bank");
  if (await settle(b.load(0, caps), "GLOW CAPS onto ledge 1") || await settle(b.choose(1, 2), "NIGHT BLOOM onto ledge 2") || await settle(b.loadPlace(1, spring), "THE SPRING into place 2"))
    fail("the 0.30 FM-1 could not be made");
  b.close(); await run(800);
  oldStore = storeOf(F); oldBank = bankOf(F);
  // the page's first look (FIND MY FM-1): FM-ARCAVE answers, its ledges as the prompt shows them
  const look = await settle(opener(Fm1Bank)(), "the page's first look");
  before = look.info; look.close(); await run(800);
  if (before.slots.map((s) => s.title).join() !== "GLOW CAPS,NIGHT BLOOM,NIGHT BLOOM" || before.places[1].title !== "THE SPRING") fail("the 0.30 FM-1 as the page sees it: " + before.slots.map((s) => s.title).join());
  const p = picksFrom(before);
  if (p.ledges.join() !== "16,2,2" || p.places.join() !== "own,16,own,own") fail("CHOOSE's starting picks: " + JSON.stringify(p));

  const { vals, bar } = recorder();
  checked = 0;
  const r = await settle(install({
    updater: updater(() => fm(oldStore, oldBank)), img: IMG, product: "FM-1_960", bar, say: quiet, log: quiet,
    machines: { open: opener(), picks: null, fresh: false, cat: CAT, file: fileOf, fm1: false, bt: false, failed: async () => fail("KEEP: a machine failed") },
  }), "the 0.30 FM-1's install, KEEP");
  await run(1000);
  if (r.jobs.map((j) => j.i + ":" + j.name).join() !== "1:NIGHT BLOOM,2:NIGHT BLOOM") fail("KEEP's jobs: " + JSON.stringify(r.jobs.map((j) => [j.i, j.name, j.act])));
  const l0 = ledge(F, 0), l1 = ledge(F, 1), l2 = ledge(F, 2);
  if (!l0.loaded || l0.id !== 16 || !l1.loaded || l1.st !== ST.OK || !l2.loaded || l2.st !== ST.OK) fail("KEEP: the ledges after: " + JSON.stringify([l0, l1, l2]));
  if (!place(F, 1).on || place(F, 1).id !== 16 || place(F, 0).on) fail("KEEP: the music room's places were changed");
  barRight("KEEP", vals, 2);
  ok("an FM-1 with FM-ARCAVE 0.30: the page reads its ledges first (GLOW CAPS, NIGHT BLOOM, NIGHT BLOOM; THE SPRING in place 2); KEEP sends NIGHT BLOOM to the two ledges that showed a built-in machine, leaves GLOW CAPS and the room; the bar to 100 after the second check");
}

// ---------------------------------------------------------------- 3. CHOOSE: GLOW CAPS on ledge 2, THE SPRING in place 2
{
  usb = usbPort(); bt = null; checked = 0;
  F = await fm(null, null); await run(1200);          // (a fresh FM-1 whose player chose all the same: GLOW CAPS in the middle)
  const picks = { ledges: [0, 16, 2], places: ["own", 16, "own", "own"] };
  const { vals, bar } = recorder();
  const r = await settle(install({
    updater: updater(() => fm(null, null)), img: IMG, product: "FM-1_960", bar, say: quiet, log: quiet,
    machines: { open: opener(), picks, cat: CAT, file: fileOf, fm1: false, bt: false, failed: async () => fail("CHOOSE: a machine failed") },
  }), "CHOOSE");
  await run(1000);
  if (r.jobs.map((j) => j.kind[0] + j.i + ":" + j.name).join() !== "l0:CRYSTAL ROAD,l1:GLOW CAPS,l2:NIGHT BLOOM,p1:THE SPRING") fail("CHOOSE's jobs: " + r.jobs.map((j) => j.kind[0] + j.i + ":" + j.name).join());
  if (ledge(F, 1).id !== 16 || !ledge(F, 1).loaded || !place(F, 1).on || place(F, 1).id !== 16) fail("CHOOSE: GLOW CAPS on ledge 2 and THE SPRING in place 2: " + JSON.stringify([ledge(F, 1), place(F, 1)]));
  if (!r.jobs.every((j) => j.act === "load")) fail("CHOOSE: not every one sent");
  if (words(r.jobs, 3, false) !== "INSTRUMENT 1 OF 1: THE SPRING.") fail("the words for an instrument: " + words(r.jobs, 3, false));
  barRight("CHOOSE", vals, 4);
  // the same picks again on that FM-1: nothing to send
  const again = await settle(opener()().then(async (b) => { const j = await plan(b.info, picks, CAT, fileOf); b.close(); return j; }), "the plan again");
  if (again.length) fail("the same picks on an FM-1 that has them: " + JSON.stringify(again.map((j) => [j.i, j.name, j.act])));
  // the firmware's own instrument chosen back: chosen, nothing sent
  const own = await settle(opener()().then(async (b) => { const j = await plan(b.info, { ledges: [null, null, null], places: ["own", "own", "own", "own"] }, CAT, fileOf); b.close(); return j; }), "the plan for THE GEODE");
  if (own.map((j) => j.act + j.i).join() !== "own1") fail("THE GEODE chosen back: " + JSON.stringify(own));
  ok("CHOOSE: CRYSTAL ROAD, GLOW CAPS, NIGHT BLOOM on the ledges and THE SPRING in place 2, each sent and checked; the same picks again send nothing; a place's own instrument chosen back is chosen, not sent");
}

// ---------------------------------------------------------------- 4. a machine damaged on the way, twice; then skipped
{
  usb = usbPort(); bt = null; checked = 0;
  F = await fm(null, null); await run(1200);
  const asked = [];
  const { vals, bar } = recorder();
  let loads = 0;
  const open0 = opener();
  const open = async () => {
    const b = await open0();
    const f = b.load.bind(b);
    b.load = async (i, file, p) => { loads++; spoil = i === 1 && loads <= 3; const r = await f(i, file, p); spoil = false; return r; };
    return b;
  };
  const r = await settle(machinesIn({ open, picks: null, cat: CAT, file: fileOf, fm1: false, bt: false, bar, say: quiet,
    failed: async (x) => { asked.push(x.job.name + ": " + x.why); return "retry"; } }), "a damaged machine");
  bar.done();
  if (asked.length !== 1 || !/JUICE WORKS: it came through damaged/.test(asked[0])) fail("the player was asked: " + JSON.stringify(asked));
  if (loads !== 5 || r.skipped.length) fail(`the machines were sent ${loads} times (5 wanted: one, three of JUICE WORKS, one)`);
  for (let i = 0; i < 3; i++) if (!ledge(F, i).loaded || ledge(F, i).st !== ST.OK) fail("after TRY AGAIN, ledge " + (i + 1) + ": " + JSON.stringify(ledge(F, i)));
  barRight("a damaged machine", vals.map((x) => x), 3);
  ok("JUICE WORKS damaged on the way: sent again by itself once, then TRY AGAIN asked once (\"" + asked[0] + "\") and it went in; the bar held, never back");

  // a machine the player gives up on: the others still go in, the page says which did not
  usb = usbPort(); checked = 0;
  F = await fm(null, null); await run(1200);
  const open1 = async () => { const b = await open0(); const f = b.load.bind(b); b.load = async (i, file, p) => { spoil = i === 2; const x = await f(i, file, p); spoil = false; return x; }; return b; };
  const r2 = await settle(machinesIn({ open: open1, picks: null, cat: CAT, file: fileOf, fm1: false, bt: false, bar: new Bar(quiet, shares()), say: quiet,
    failed: async () => "skip" }), "a machine skipped");
  if (r2.skipped.join() !== "NIGHT BLOOM" || !ledge(F, 0).loaded || !ledge(F, 1).loaded || ledge(F, 2).st === ST.OK) fail("SKIP: " + JSON.stringify([r2.skipped, ledge(F, 2)]));
  ok("NIGHT BLOOM given up on: CRYSTAL ROAD and JUICE WORKS in, NIGHT BLOOM named as not sent, its ledge left empty");
  // a catalogue without a file for one of them (a site built before its stage): the player is told, not sent
  usb = usbPort(); checked = 0;
  F = await fm(null, null); await run(1200);
  const told = [];
  const r3 = await settle(machinesIn({ open: opener(), picks: null, cat: { machines: CAT.machines.filter((m) => m.id !== 0) }, file: fileOf, fm1: false, bt: false, bar: new Bar(quiet, shares()), say: quiet,
    failed: async (x) => { told.push(x.why); return "skip"; } }), "no file for CRYSTAL ROAD");
  if (told.join() !== "this site has no FM-1 file for CRYSTAL ROAD" || r3.skipped.join() !== "CRYSTAL ROAD") fail("no file for CRYSTAL ROAD: " + JSON.stringify(told));
  ok("a site without a file for CRYSTAL ROAD: asked at once (no second try by itself), the other two sent");
}

// ---------------------------------------------------------------- 5. the machines alone, by Bluetooth
{
  usb = null; bt = btLink(); checked = 0;
  F = await fm(null, null); await run(1200);
  const said = [], { vals, bar } = recorder(), t0 = now;
  const b = new Bar((v) => vals.push({ v, checked }), shares({ fw: false, machines: 3, bt: true }));
  const r = await settle(machinesIn({ open: opener(), picks: null, cat: CAT, file: fileOf, fm1: false, bt: true, bar: b, say: (t) => said.push(t),
    failed: async (x) => fail("Bluetooth: " + x.why) }), "the machines by Bluetooth", 3000000);
  b.done(); await run(500);
  for (let i = 0; i < 3; i++) if (!ledge(F, i).loaded || ledge(F, i).st !== ST.OK) fail("by Bluetooth, ledge " + (i + 1) + ": " + JSON.stringify(ledge(F, i)));
  if (!said.some((s) => /BY BLUETOOTH THIS TAKES A MINUTE OR TWO/.test(s))) fail("the words by Bluetooth: " + said.join(" | "));
  barRight("by Bluetooth", vals, 3);
  ok(`the three machines alone by Bluetooth (${r.jobs.reduce((a, j) => a + j.bytes, 0)} bytes in ${((now - t0) / 1000).toFixed(0)} s of the link's time), each checked; the words say Bluetooth is slower`);
}
console.log("install_flow_test: passed");
