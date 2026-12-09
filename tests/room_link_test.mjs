// SPDX-License-Identifier: GPL-3.0-only
// The music room together THROUGH the Link pages' own scripts (web/link/index.html, web/link/online/index.html, run
// here behind a made-up document, Web MIDI and clock, as tests/link_clock_test.mjs does), with copies of the browser
// build as the FM-1s, each on a made-up USB port of its own. tests/room_test.mjs wires the FM-1s straight to each
// other; here every message goes through the page's door: it passes a message only to an FM-1 heard saying CC 110 or
// CC 20 in the last 3 s, except the music room's hello alone (CC 20), which goes to every FM-1 on the hub. An FM-1
// coming into its room listens 600 ms before it says anything, to draw a number above the ones it heard; without that
// bell it hears nobody, draws blind, and with a lower number takes seat 0: the first player's room is lost.
//   node tests/room_link_test.mjs [DELAY]            (after web/emu/build.sh; both pages, each in its own node)
//   node tests/room_link_test.mjs link|online [DELAY]
//   node tests/room_link_test.mjs undersong          two players find each other in UNDERSONG and play a game through
//                                                     the LOCAL page; every send the page makes is written to
//                                                     build/host/room_link_undersong.txt (to compare two pages' sends)
// LINK_DIR=<a folder with index.html, online/index.html, undersong.js, ble.js> runs another copy of the pages (main's).
// LOCAL: A is in its room first and changes it; B comes in later and must be sent A's room, then C and D: four in one
// room, seats in the order they came. An IAC-like port that sends back all it is sent is on the hub all along: the
// bell's echo must not be taken for an FM-1. ONLINE: A is far away (through a made-up lobby, its own page passing
// everything to it), B and C come in later by USB on this computer's ONLINE page.
import { readFileSync, writeFileSync, mkdirSync } from "node:fs";
import { spawnSync } from "node:child_process";
import { fileURLToPath, pathToFileURL } from "node:url";
import { dirname, join, resolve } from "node:path";
import { createHash } from "node:crypto";
const ROOT = join(dirname(fileURLToPath(import.meta.url)), ".."), OUT = join(ROOT, "build", "host");
mkdirSync(OUT, { recursive: true });
const MODES = ["link", "online", "undersong"];
const MODE = MODES.includes(process.argv[2]) ? process.argv[2] : null;
const DELAY = +((MODE ? process.argv[3] : process.argv[2]) || 0);   // ms from the page to each FM-1
const DIR = process.env.LINK_DIR ? resolve(process.env.LINK_DIR) : join(ROOT, "web", "link");
if (!MODE) {                                                // both pages, each in a node of its own (each page holds the globals)
  let bad = 0;
  for (const m of ["link", "online"]) {
    const r = spawnSync(process.execPath, [fileURLToPath(import.meta.url), m, String(DELAY)], { stdio: "inherit", cwd: ROOT, env: process.env });
    if (r.status !== 0) bad++;
  }
  console.log(bad ? "room_link_test: FAILED" : `room_link_test: passed (both pages, ${DELAY} ms each way)`);
  process.exit(bad ? 1 : 0);
}
const fail = (m) => { console.error("FAIL", m); process.exit(1); };

// ---- one made-up time line: the page's timers run between the FM-1s' blocks of 128 samples
let now = 0, seqN = 0;
const timers = [];
const at = (t, fn, every = 0) => { const x = { t, fn, every, id: ++seqN, seq: seqN }; timers.push(x); return x.id; };
const cancel = (id) => { const i = timers.findIndex((x) => x.id === id); if (i >= 0) timers.splice(i, 1); };
Object.defineProperty(globalThis, "performance", { configurable: true, value: { now: () => now } });
globalThis.setInterval = (fn, ms) => at(now + ms, fn, ms);
globalThis.clearInterval = cancel;
globalThis.setTimeout = (fn, ms) => at(now + (ms || 0), fn);
globalThis.clearTimeout = cancel;
function timersDue() {
  for (;;) {
    timers.sort((a, b) => a.t - b.t || a.seq - b.seq);
    const x = timers[0];
    if (!x || x.t > now) return;
    if (x.every) { x.t += x.every; x.seq = ++seqN; } else timers.shift();
    x.fn();
  }
}
const settle = async () => { for (let k = 0; k < 20; k++) await new Promise((r) => setImmediate(r)); };

// ---- a page's document and Web MIDI: port i is input "in<i>" and output "out<i>", one name each
function fakeDocument() {
  const byId = new Map();
  const el = (id) => {
    const kids = new Map(), e = {
      id, textContent: "", value: id === "leader" ? "page" : id === "clk" ? "int" : "", hidden: false, disabled: false, className: "", children: [], on: {}, html: "",
      classList: { add() {}, remove() {}, toggle() {} },
      addEventListener(t, f) { (e.on[t] ||= []).push(f); }, setAttribute() {}, focus() {}, insertAdjacentHTML() {},
      querySelector(s) { if (!kids.has(s)) kids.set(s, el(s)); return kids.get(s); }, querySelectorAll() { return []; },
      appendChild(c) { e.children.push(c); return c; },
      click() { return Promise.all((e.on.click || []).map((f) => f({}))); },
    };
    Object.defineProperty(e, "innerHTML", { get: () => e.html, set: (v) => { e.html = v; e.children.length = 0; } });
    return e;
  };
  return { getElementById(id) { if (!byId.has(id)) byId.set(id, el(id)); return byId.get(id); }, createElement: (t) => el(t) };
}
const sends = [];                                           // every send the page made: port, time, bytes
const ins = new Map(), outs = new Map(), ports = [];
function addPort(name, to) {                                // to(bytes): where what the page sends this port goes
  const i = ports.length, inp = { id: "in" + i, name, type: "input", state: "connected", onmidimessage: null };
  const out = { id: "out" + i, name, type: "output", state: "connected", send(b) { sends.push(`${i} ${now.toFixed(3)} ${[...b].join(" ")}`); to(b); } };
  ins.set(inp.id, inp); outs.set(out.id, out); ports.push({ inp, out });
  return i;
}
const hear = (i, b0, b1, b2) => ports[i].inp.onmidimessage?.({ data: Uint8Array.from([b0, b1, b2]), timeStamp: now });
const midiAccess = { inputs: ins, outputs: outs, onstatechange: null };
globalThis.window = globalThis; globalThis.addEventListener = () => {}; globalThis.history = { replaceState() {} };
globalThis.localStorage = { getItem: () => null, setItem() {} };
delete globalThis.BroadcastChannel;                         // (no emulator windows in this browser)
Object.defineProperty(globalThis, "navigator", { configurable: true, value: { requestMIDIAccess: async () => midiAccess } });
async function loadPage(file, fake = {}) {                  // the page's module script, its imports pointed at the files beside it
  const html = readFileSync(join(DIR, file), "utf8"), dir = dirname(join(DIR, file));
  const src = html.slice(html.indexOf('<script type="module">') + 22, html.lastIndexOf("</script>"))
    .replace(/from "(\.[^"]+)"/g, (_, rel) => 'from "' + (fake[rel] || pathToFileURL(join(dir, rel)).href) + '"');
  const out = join(OUT, "room_link_" + file.replace(/\W+/g, "_") + ".mjs");
  writeFileSync(out, src);
  globalThis.document = fakeDocument();
  globalThis.location = { search: "", hash: "", origin: "http://test", pathname: "/link/" };
  await import(pathToFileURL(out).href + "?" + Date.now());
  return (id) => document.getElementById(id);
}

// ---- the FM-1s: copies of the browser build (tests/room_test.mjs), each on its own port
const save = (prog = 0) => { const b = new Uint8Array(192), v = new DataView(b.buffer); v.setUint32(0, 0x41434156, true); b[6] = 4; b[10] = 90; b[11] = 2; b[190] = prog; return b; };
const fms = [];
async function fm(name, warm, { wasm = "build/emu/fm-arcave.wasm", prog = 0, room = true, port = null, far = null } = {}) {
  const { instance } = await WebAssembly.instantiate(readFileSync(join(ROOT, wasm)), {});
  const ex = instance.exports, st = save(prog);
  if (ex._initialize) ex._initialize();
  new Uint8Array(ex.memory.buffer, ex.web_store(), st.length).set(st); ex.web_store_set(st.length);
  ex.web_boot();
  if (ex.web_seed) ex.web_seed(fms.length + 1);
  const f = { ex, name, q: [], on: true, port, far };
  for (let i = 0; i < warm * 441 / 1280; i++) ex.web_render(128);   // (each has been on for a different while)
  for (let v; (v = ex.web_midi_out()) >= 0;);               // (what it said before it was plugged in: nobody heard it)
  if (room) ex.web_to_room();
  fms.push(f);
  return f;
}
const toFm = (f) => (b) => { for (let i = 0; i + 2 < b.length; i += 3) f.q.push([now + DELAY, b[i], b[i + 1], b[i + 2]]); };
function step() {                                           // 128 samples: about 2.9 ms
  now += 128000 / 44100;
  timersDue();
  for (const f of fms) if (f.on) f.ex.web_render(128);
  for (const f of fms) if (f.on) for (let v; (v = f.ex.web_midi_out()) >= 0;) {
    if (f.far) f.far(v & 255, v >> 8 & 127, v >> 16 & 127);
    else if (f.port != null) hear(f.port, v & 255, v >> 8 & 127, v >> 16 & 127);
  }
  for (const f of fms) while (f.q.length && f.q[0][0] <= now) { const [, a, b, c] = f.q.shift(); if (f.on) f.ex.web_midi(a, b, c); }
}
const run = (ms) => { for (let i = 0; i < ms * 441 / 1280; i++) step(); };
const tap = (f, btn, ms = 200) => { f.ex.web_buttons(1 << btn); run(80); f.ex.web_buttons(0); run(ms); };
const st = (f) => { const d = f.ex.web_room(); return { seat: d & 7, np: d >> 3 & 7, tuning: d >> 6 & 3, st: d >> 8 & 15, focus: d >> 12 & 255, guest: d >> 20 & 1, tag: d >> 21 & 127, vw: d >>> 28 & 7 }; };
const sum = (f) => f.ex.web_room_sum() >>> 0, byte = (f, i) => f.ex.web_room_byte(i);
const live = () => fms.filter((f) => f.on);
const same = () => live().every((f) => sum(f) === sum(live()[0]));
const until = (what, cond, ms) => { for (let t = 0; t < ms; t += 50) { if (cond()) return t; run(50); } fail(what + "  " + live().map((f) => f.name + JSON.stringify(st(f)) + " " + sum(f).toString(16)).join("  ")); };
function firstInRoom(A) {                                   // A, alone: ROOTS, the wind up: its own room, changed
  run(2500);
  if (st(A).np !== 1 || st(A).tuning || st(A).guest) fail("alone, A is not simply in its own room: " + JSON.stringify(st(A)));
  tap(A, 2, 600);
  if (st(A).focus !== 0) fail("A did not get ROOTS: " + JSON.stringify(st(A)));
  A.ex.web_enc(2, 3); run(300);
  tap(A, 8, 500); tap(A, 8, 500);                           // (HOME: ALL FOUR; HOME again: the room, loose)
  return { wind: byte(A, 128), s0: sum(A) };
}
function cameIn(A, B, a, who) {                             // B, later: sent A's room, as a guest, above A
  until(`${who} was not sent A's room`, () => st(B).tag === st(A).tag && !st(B).tuning && st(B).guest === 1 && same(), 15000);
  if (sum(A) !== a.s0) fail(`A's own room changed when ${who} came in`);
  if (st(A).seat !== 0 || st(B).seat !== 1 || byte(B, 128) !== a.wind) fail(`${who} has not A's room: ` + JSON.stringify([st(A), st(B)]));
}

if (MODE === "link") {
  // ---- the LOCAL page: four FM-1s by USB, and an IAC-like bus that sends back all it is sent (a DAW's clock port)
  const $ = await loadPage("index.html"), L = globalThis.__link;
  const slot = {}; for (const n of ["A", "B", "C", "D"]) addPort("FM-1 USB " + n, (b) => slot[n]?.(b));
  let echoed = 0;
  const iac = addPort("IAC Driver Bus 1", (b) => { for (let i = 0; i + 2 < b.length; i += 3) { echoed++; at(now + 0.5, () => hear(iac, b[i], b[i + 1], b[i + 2])); } });
  await $("go").click(); await settle();
  if ($("go").textContent !== "STOP THE HUB") fail("the page's hub did not start");
  const plug = async (k, name, warm) => { const f = await fm(name, warm, { port: k }); slot["ABCD"[k]] = toFm(f); return f; };
  const A = await plug(0, "A", 5000);
  const a = firstInRoom(A);
  const B = await plug(1, "B", 9000);
  cameIn(A, B, a, "B");
  console.log(`LOCAL: B came in after A and was sent A's room (seats ${st(A).seat}, ${st(B).seat})`);
  const C = await plug(2, "C", 14000);
  run(700);
  const D = await plug(3, "D", 20000);
  const tIn = until("C and D were not sent the room", () => live().every((f) => st(f).np === 4 && !st(f).tuning && st(f).tag === st(A).tag) && same(), 25000);
  if ([A, B, C, D].map((f) => st(f).seat).join("") !== "0123") fail("seats: " + [A, B, C, D].map((f) => st(f).seat));
  const w0 = byte(A, 128);
  tap(D, 2, 600); D.ex.web_enc(2, -2); run(300);            // D's knob on ROOTS: everyone has it
  until("not the same room after D's knob", same, 4000);
  if (byte(A, 128) === w0) fail("D's knob did not reach A");
  if (L.duo.has("in4")) fail("the IAC bus's echo of the bell was taken for an FM-1 in the room");
  console.log(`LOCAL: four in one room through the page (C and D tuned in ${tIn} ms after D came in), D's knob on all four; the IAC bus sent back ${echoed} messages, none taken for an FM-1`);
  console.log(`room_link_test link: passed (${sends.length} sends by the page, ${DELAY} ms each way)`);
  process.exit(0);
}

if (MODE === "online") {
  // ---- the ONLINE page: A far away (a made-up lobby; A's own page passes it everything), B and C here by USB
  let far = null;                                           // the far side: what the lobby brings A
  const fakeLobby = join(OUT, "room_link_fake_lobby.mjs");
  writeFileSync(fakeLobby, `export const SERVER = "ws://made-up";
export class LobbyClient {
  constructor(server, on) { this.on = on; this.code = null; this.you = 1; this.members = []; this.rtt = 0; this.status = "out"; this.info = () => ({}); globalThis.__fakeLobby = this; }
  create(name) { this.code = "ABC123"; this.members = [{ id: 1, name, rtt: 0 }, { id: 2, name: "FAR", rtt: 0 }]; this.status = "in"; this.on.state?.("in"); }
  join(code, name) { this.create(name); }
  leave() { this.status = "out"; this.on.state?.("out"); }
  send(d) { globalThis.__toFar?.(d); return true; }
}
`);
  const $ = await loadPage("online/index.html", { "../lobby.js": pathToFileURL(fakeLobby).href }), O = globalThis.__online;
  const { Gather } = await import(pathToFileURL(join(DIR, "undersong.js")).href);
  const slot = {}; for (const n of ["B", "C"]) addPort("FM-1 USB " + n, (b) => slot[n]?.(b));
  let echoed = 0;
  const iac = addPort("IAC Driver Bus 1", (b) => { for (let i = 0; i + 2 < b.length; i += 3) { echoed++; at(now + 0.5, () => hear(iac, b[i], b[i + 1], b[i + 2])); } });
  await $("usb").click(); await settle();
  await $("make").click(); await settle();
  if (O.lobby.status !== "in") fail("the ONLINE page is not in its lobby");
  const ga = new Gather();
  const A = await fm("A", 5000, { far: (s, c, v) => { if (s !== 0xBF) return; const d = ga.take(c, v); if (d) { const t = now + DELAY; at(t, () => O.lobby.on.message(2, d)); } } });
  globalThis.__toFar = (d) => { for (let i = 0; i + 1 < d.length; i += 2) A.q.push([now + DELAY, 0xBF, d[i], d[i + 1]]); };
  const a = firstInRoom(A);
  const plug = async (k, name, warm) => { const f = await fm(name, warm, { port: k }); slot["BC"[k]] = toFm(f); return f; };
  const B = await plug(0, "B", 9000);
  cameIn(A, B, a, "B");
  console.log(`ONLINE: B (here, by USB) came in after A (far away) and was sent A's room (seats ${st(A).seat}, ${st(B).seat})`);
  const C = await plug(1, "C", 14000);
  const tIn = until("C was not sent the room", () => live().every((f) => st(f).np === 3 && !st(f).tuning && st(f).tag === st(A).tag) && same(), 20000);
  if ([A, B, C].map((f) => st(f).seat).join("") !== "012") fail("seats: " + [A, B, C].map((f) => st(f).seat));
  if ((O.here.get("in" + iac)?.hello ?? -1e9) > 0) fail("the IAC bus's echo of the bell was taken for an FM-1 in the room");
  console.log(`ONLINE: C (here) came in last: three in one room (tuned in ${tIn} ms), seats in the order they came; the IAC bus sent back ${echoed} messages, none taken for an FM-1`);
  console.log(`room_link_test online: passed (${sends.length} sends by the page, ${DELAY} ms each way)`);
  process.exit(0);
}

if (MODE === "undersong") {
  // ---- UNDERSONG for two through the LOCAL page (tests/duo_test.mjs's way to the well): every send the page makes is
  // kept, to compare two pages' sends. No music room here, so no CC 20 at all
  const $ = await loadPage("index.html");
  const slot = {}; for (const n of ["A", "B"]) addPort("FM-1 USB " + n, (b) => slot[n]?.(b));
  await $("go").click(); await settle();
  const A = await fm("A", 1000, { wasm: "build/emu-catch/fm-arcave.wasm", prog: 1, room: false, port: 0 }); slot.A = toFm(A);
  const B = await fm("B", 3000, { wasm: "build/emu-catch/fm-arcave.wasm", prog: 1, room: false, port: 1 }); slot.B = toFm(B);
  const scene = (f) => f.ex.web_scene() & 255, du = (f) => { const d = f.ex.web_duo(); return { state: d & 15, seat: d >> 4 & 3, game: d >> 8 & 15, done: d >> 16 & 1 }; };
  for (const f of [A, B]) {                                 // PLAY past the title, then roll right, pressing PLAY, until the well takes Rock
    for (let t = 0; t < 40000 && scene(f) !== 1; t += 500) { f.ex.web_buttons(1 << 12); run(80); f.ex.web_buttons(0); run(420); }
    for (let t = 0; t < 30000 && scene(f) !== 5; t += 160) { f.ex.web_enc(2, 1); run(80); f.ex.web_buttons(1 << 12); run(40); f.ex.web_buttons(0); run(40); }
    if (scene(f) !== 5) fail(f.name + " never found the well");
  }
  const u2 = (what, c, ms) => { for (let t = 0; t < ms; t += 100) { if (c()) return; run(100); } fail(what + " " + JSON.stringify([du(A), du(B)])); };
  u2("the two did not find each other", () => du(A).seat !== du(B).seat && du(A).state >= 1 && du(B).state >= 1, 20000);
  tap(A, 12, 400);
  u2("the card did not open on both", () => du(A).state === 2 && du(B).state === 2, 3000);
  tap(A, 12); tap(B, 12); tap(A, 12, 300); tap(B, 12, 300);
  u2("the game did not start on both", () => du(A).state === 4 && du(B).state === 4, 15000);
  u2("no result on both", () => du(A).done && du(B).done, 90000);
  const sa = A.ex.web_duo_score(-1), sb = B.ex.web_duo_score(-1);
  if (sa !== sb) fail("the two disagree on the score: " + sa + " " + sb);
  writeFileSync(join(OUT, "room_link_undersong.txt"), sends.join("\n") + "\n");
  const cc20 = sends.filter((s) => / 191 20 \d+/.test(s)).length;
  console.log(`room_link_test undersong: game ${du(A).game} played, ${sa} on both; ${sends.length} sends by the page (${cc20} with CC 20), sha256 ${createHash("sha256").update(sends.join("\n")).digest("hex").slice(0, 16)}`);
  process.exit(0);
}
