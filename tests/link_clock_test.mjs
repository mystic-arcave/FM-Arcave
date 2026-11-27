// SPDX-License-Identifier: GPL-3.0-only
// The LINK page's clock source (Ben, 2026-11-27): INTERNAL, MIDI CLOCK IN, or ABLETON LINK as MIDI clock. The LOCAL
// page's own script runs here behind a made-up document and Web MIDI: a made-up clock on one input (24 to a beat, with
// START and STOP), a made-up FM-1 with LINK on on another. The FM-1 is sent the clock's tempo and its bars; the clock
// stopped, the link runs on at that tempo from where it was; START again: bar one; INTERNAL again: the page leads.
//   node tests/link_clock_test.mjs
import { readFileSync, writeFileSync, mkdirSync } from "node:fs";
import { fileURLToPath, pathToFileURL } from "node:url";
import { dirname, join } from "node:path";
const ROOT = join(dirname(fileURLToPath(import.meta.url)), ".."), OUT = join(ROOT, "build", "host");
mkdirSync(OUT, { recursive: true });
let bad = 0;
const ok = (m, c, more = "") => { console.log((c ? "ok   " : "FAIL ") + m + (c ? "" : "  " + more)); if (!c) bad++; };
const wait = (ms) => new Promise((r) => setTimeout(r, ms));
const MOD = 1 << 21, wrap = (x) => ((x % MOD) + MOD + MOD / 2) % MOD - MOD / 2, rate = (bpm) => bpm * 384 / 60000;
function fakeDocument() {
  const byId = new Map();
  const el = (id) => {
    const kids = new Map(), e = {
      id, textContent: "", value: id === "leader" ? "page" : "", hidden: false, disabled: false, className: "", children: [], on: {}, html: "",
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

// Web MIDI: the clock's input; the FM-1's input and output (one name)
const port = (id, name, type) => ({ id, name, type, state: "connected", onmidimessage: null, sent: [], send(b) { this.sent.push({ t: performance.now(), b: [...b] }); } });
const clk = port("clk", "IAC Driver Bus 1", "input"), fin = port("fin", "FM-1 USB", "input"), fout = port("fout", "FM-1 USB", "output");
const midiAccess = { inputs: new Map([["clk", clk], ["fin", fin]]), outputs: new Map([["fout", fout]]), onstatechange: null };
const hear = (p, bytes) => p.onmidimessage?.({ data: Uint8Array.from(bytes), timeStamp: performance.now() });
globalThis.window = globalThis; globalThis.addEventListener = () => {}; globalThis.history = { replaceState() {} };
globalThis.localStorage = { getItem: () => null, setItem() {} };
Object.defineProperty(globalThis, "navigator", { configurable: true, value: { requestMIDIAccess: async () => midiAccess } });
const html = readFileSync(join(ROOT, "web", "link", "index.html"), "utf8"), dir = join(ROOT, "web", "link");
const src = html.slice(html.indexOf('<script type="module">') + 22, html.lastIndexOf("</script>")).replace(/from "(\.[^"]+)"/g, (_, rel) => 'from "' + pathToFileURL(join(dir, rel)).href + '"');
const file = join(OUT, "link_clock_page.mjs"); writeFileSync(file, src);
globalThis.document = fakeDocument();
globalThis.location = { search: "", hash: "", origin: "http://test", pathname: "/link/" };
await import(pathToFileURL(file).href + "?" + Date.now());
const $ = (id) => document.getElementById(id), L = globalThis.__link;
// the made-up FM-1: LINK on, number 1, at 100 BPM, saying where its clock is twice a second
let fpos = 0, ft = performance.now();
const report = setInterval(() => { const n = performance.now(); fpos = (fpos + (n - ft) * rate(100)) % MOD; ft = n; const t = 3200, p = Math.round(fpos);
  for (const [c, v] of [[102, t >> 7], [103, t & 127], [104, p >> 14], [105, (p >> 7) & 127], [106, p & 127], [107, 1]]) hear(fin, [0xBF, c, v]); }, 500);   // (Web MIDI hands over one message at a time)
// what the FM-1 was last told: tempo and position, read from the hub's follow messages
function told(since = 0) {
  const m = fout.sent.filter((x) => x.t >= since && x.b.length >= 18 && x.b[1] === 102 && x.b[16] === 107 && x.b[17] === 8);
  if (!m.length) return null;
  const b = m.at(-1).b; return { t: m.at(-1).t, bpm: ((b[2] << 7) | b[5]) / 32, pos: (b[8] << 14) | (b[11] << 7) | b[14], n: m.length };
}
// the made-up clock: 24 to a beat at bpm, by its own times
let clockOn = null;
function clock(bpm) { if (clockOn) clearInterval(clockOn); const iv = 60000 / (24 * bpm); let next = performance.now();
  clockOn = setInterval(() => { while (performance.now() >= next) { hear(clk, [0xF8]); next += iv; } }, 2); }
const stopClock = () => { clearInterval(clockOn); clockOn = null; };

$("clk").value = "midi";
await $("go").click();
$("clkin").value = "clk";
ok("the hub runs", $("go").textContent === "STOP THE HUB");
await wait(1200);
ok("the FM-1 is in the link", L.devs.size === 1);
hear(clk, [0xFA]); clock(120);
await wait(1600);
let a = told(performance.now() - 600);
ok("MIDI CLOCK IN at 120 BPM: the FM-1 is told 120", a && Math.abs(a.bpm - 120) < 0.5, JSON.stringify(a));
ok("the page says what it follows", /Following 1(19|2[01])(\.\d)? BPM from IAC Driver Bus 1/.test($("clksay").textContent), $("clksay").textContent);
ok("no FM-1 leads: the leader and the tempo are greyed", $("leader").disabled && $("bpm").disabled);
const t0 = performance.now(), want = (L.ext.pos + (t0 - L.ext.t) * rate(120)) % MOD;
await wait(300);
a = told(t0);
ok("the FM-1 is told the clock's bars (its position from START, moved ahead by the FM-1's delay)", a && Math.abs(wrap(a.pos - ((want + (a.t - t0) * rate(120)) % MOD))) < 384 / 4, JSON.stringify(a));
hear(clk, [0xFC]); stopClock();
await wait(900);
const s1 = told(performance.now() - 300); await wait(600); const s2 = told(performance.now() - 300);
ok("STOP: the page says the clock stopped and the link runs on", /clock stopped: the link runs on at 1(19|2[01])/.test($("clksay").textContent), $("clksay").textContent);
ok("stopped: the FM-1 is still told 120, and its position goes on", s1 && s2 && Math.abs(s2.bpm - 120) < 0.5 && Math.abs(wrap(s2.pos - s1.pos) - (s2.t - s1.t) * rate(120)) < 200, JSON.stringify([s1, s2]));
hear(clk, [0xFA]); const tStart = performance.now(); clock(90);
await wait(1500);
a = told(performance.now() - 400);
ok("START again at 90 BPM: the FM-1 is told 90", a && Math.abs(a.bpm - 90) < 0.6, JSON.stringify(a));
ok("and bar one again: its position counted from the START", a && Math.abs(a.pos - (a.t - tStart) * rate(90)) < 384, JSON.stringify(a) + " since " + (a && a.t - tStart));
stopClock();
$("clk").value = "int"; for (const f of $("clk").on.change || []) f({});
await wait(800);
ok("INTERNAL again: the page leads at its tempo (the clock's last), the leader and tempo free", !$("leader").disabled && !$("bpm").disabled && Math.abs(told(performance.now() - 400).bpm - 90) < 1);
$("clk").value = "link"; for (const f of $("clk").on.change || []) f({});
$("clkin").value = "clk";
await wait(600);
ok("ABLETON LINK with no clock yet: waiting, and how to bring Link in by MIDI clock", /Waiting for a MIDI clock.*cannot join Ableton Link itself.*IAC Driver.*loopMIDI/.test($("clksay").textContent), $("clksay").textContent);
clearInterval(report); await $("go").click();
console.log(bad ? bad + " failed" : "link clock: all passed");
process.exit(bad ? 1 : 0);
