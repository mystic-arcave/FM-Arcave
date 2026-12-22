// SPDX-License-Identifier: GPL-3.0-only
// The install page itself (web/install/index.html) in headless Chrome, clicked as a player would. The FM-1 is the
// browser build running inside the page behind a made-up Web MIDI port (a 10 ms clock); the firmware's write is a
// made-up updater served in place of web/lib/fm1ota.js (its steps as fm1ota.js reports them; the FM-1 "restarts" with
// its save and slots), the package a made-up one. machines.js is served with info.builtin 0 (an FM-1 image without
// the three, as tests/install_flow_test.mjs's NoBuilt), and a catalogue whose CRYSTAL ROAD, JUICE WORKS and NIGHT BLOOM
// are GLOW CAPS' file (in place of the catalogue's own, so a site without CRYSTAL ROAD's file can be made).
//   node tests/install_page_test.mjs     (after web/emu/build.sh and tools/mm_build.py; Chrome from $CHROME)
// FIND MY FM-1 on an FM-1 with FM-ARCAVE: the question, INSTALL waiting for its answer; CHOOSE's picker as the FM-1
// stands; GLOW CAPS picked for ledge 2; INSTALL: the bar up to 100 never back, DONE only after the third machine is in,
// the do-not-unplug line meanwhile; then THE MACHINES ALONE by USB on an FM-1 with empty ledges where the site has no
// file for CRYSTAL ROAD: TRY AGAIN, then LEAVE IT OUT, the page naming it. The MACHINES page (web/site/machines) on an
// FM-1 that carries none of the three: empty cabinets, the three offered from the catalogue (four machines for three
// ledges), one loaded.
import { readFileSync, mkdtempSync, rmSync, existsSync } from "node:fs";
import { createServer } from "node:http";
import { spawn, execFileSync } from "node:child_process";
import { tmpdir } from "node:os";
import { join, extname } from "node:path";
function findChrome() {
  if (process.env.CHROME) return process.env.CHROME;
  for (const p of ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/Applications/Chromium.app/Contents/MacOS/Chromium"]) if (existsSync(p)) return p;
  for (const n of ["google-chrome", "google-chrome-stable", "chromium", "chromium-browser"]) {
    try { return execFileSync("sh", ["-c", "command -v " + n]).toString().trim() || null; } catch { /* not this one */ }
  }
  return null;
}
const fail = (m) => { console.error("FAIL", m); cleanup(); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
if (!existsSync("build/machines/glowcaps.mmach") || !existsSync("build/emu/fm-arcave.wasm")) { console.error("FAIL run web/emu/build.sh and tools/mm_build.py first"); process.exit(1); }

// ---------------------------------------------------------------- what the server gives
const FAKE_OTA = `export class Updater {
  constructor(access, log) { this.log = log || (() => {}); }
  async find(filter) { const id = { text: "FM-1_960", model: "FM-1", version: 960 }; if (filter && !filter(id)) return null; return { link: { close() {} }, id, name: "FM-1 MIDI" }; }
  async install(img, product, step) {
    const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
    step("start", "FM-1_960"); for (let n = 1; n <= 40; n++) { step("verify", n); await sleep(2); }
    step("loader"); const n2 = Math.ceil(img.length / 512) + 8;
    for (let a = 1; a <= n2; a++) { step("write", a); await sleep(2); }
    step("reboot"); await window.__fm1.restart(); await sleep(800); step("done", product); return product;
  }
  async resume() { return false; }
}`;
const FAKE_PKG = `export const productOf = () => "FM-1_960"; export const logicalImage = (b) => b;`;
let catalog = null;
function catalogFor(withRoad) {
  const c = JSON.parse(readFileSync("build/machines/catalog.json", "utf8"));
  const three = [[0, "CRYSTAL ROAD"], [1, "JUICE WORKS"], [2, "NIGHT BLOOM"]].filter(([k]) => withRoad || k).map(([id, name]) => ({ id, name, ver: 1, api: 2, file: "glowcaps.mmach", bytes: 8360, fm1: true, about: "" }));
  c.machines = [...three, ...c.machines.filter((m) => m.id > 2)];   // (the stand-ins in place of the catalogue's own 0-2: road.mmach, bloom.mmach)
  return JSON.stringify(c);
}
const TYPES = { ".css": "text/css", ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm", ".json": "application/json" };
const server = createServer((q, r) => {
  const f = q.url.split("?")[0];
  let body = null;
  try {
    if (f === "/install/" || f === "/install/index.html") body = readFileSync("web/install/index.html");
    else if (f === "/site.css") body = readFileSync("web/site/site.css");
    else if (f === "/winter.css") body = readFileSync("web/site/winter.css");   // (the site in winter)
    else if (f === "/lib/fm1ota.js") body = FAKE_OTA;
    else if (f === "/lib/fm1pkg.js") body = FAKE_PKG;
    else if (f.startsWith("/lib/")) body = readFileSync("web/lib/" + f.slice(5));
    else if (f === "/emu/machines.js") body = readFileSync("web/emu/machines.js", "utf8").replace("builtin: u[10] & 8 ? u[10] & 7 : 7", "builtin: 0");
    else if (f.startsWith("/emu/")) body = readFileSync("build/emu/" + f.slice(5));
    else if (f === "/machines/" || f === "/machines/index.html") body = readFileSync("web/site/machines/index.html");
    else if (f === "/machines/catalog.json") body = catalog;
    else if (f.startsWith("/machines/")) body = readFileSync("build/machines/" + f.slice(10));
    else if (f === "/firmware/fm-arcave.fwsc") body = new Uint8Array(8192);
    else if (f === "/languages/index.json") body = JSON.stringify({ packs: [] });
  } catch { body = null; }
  if (body === null) { r.writeHead(404); r.end(); return; }
  r.writeHead(200, { "content-type": TYPES[extname(f)] || (f.endsWith("/") ? "text/html" : "application/octet-stream") }); r.end(body);
});
await new Promise((go) => server.listen(0, "127.0.0.1", go));
const url = `http://127.0.0.1:${server.address().port}/install/`;

// ---------------------------------------------------------------- the FM-1 in the page: the browser build behind Web MIDI
const FM1 = `(() => {
  const st = { ex: null, q: [], input: { name: "FM-1 MIDI", onmidimessage: null, state: "connected", open: async () => {} }, ready: null, store: null, bank: null };
  const output = { name: "FM-1 MIDI", state: "connected", open: async () => {}, send: (d, at) => {
    const t = at === undefined ? performance.now() : at;
    for (let k = 0; k + 2 < d.length || k === 0; k += 3) { const i = st.q.findIndex((m) => m[0] > t); st.q.splice(i < 0 ? st.q.length : i, 0, [t, d[k], d[k + 1], d[k + 2]]); }
  } };
  async function boot(store, bank) {
    const ex = (await WebAssembly.instantiate(await (await fetch("/emu/fm-arcave.wasm")).arrayBuffer(), {})).instance.exports;
    if (ex._initialize) ex._initialize();
    if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
    if (bank) new Uint8Array(ex.memory.buffer, ex.web_bank(), bank.length).set(bank);
    ex.web_boot(); st.ex = ex;
  }
  st.ready = boot(null, null);
  setInterval(() => {
    const ex = st.ex; if (!ex) return;
    const now = performance.now();
    for (let ms = 0; ms < 10; ms++) {
      while (st.q.length && st.q[0][0] <= now) { const [, a, b, c] = st.q.shift(); ex.web_midi(a, b, c); }
      ex.web_render(44);
    }
    ex.web_render(1);
    for (let v; (v = ex.web_midi_out()) >= 0;) st.input.onmidimessage?.({ data: new Uint8Array([v & 255, v >> 8 & 127, v >> 16 & 127]), target: st.input });
  }, 10);
  st.restart = async () => {             // the new firmware: the save and the slots kept
    const ex = st.ex; st.ex = null;
    const store = new Uint8Array(ex.memory.buffer, ex.web_store(), ex.web_store_len()).slice(), bank = new Uint8Array(ex.memory.buffer, ex.web_bank(), ex.web_bank_len()).slice();
    st.q.length = 0; await boot(store, bank);
  };
  st.fresh = async () => { st.ex = null; st.q.length = 0; await boot(null, null); };
  st.ledge = (i) => { const v = st.ex.web_ledge(i); return { own: v & 3, loaded: !!(v & 0x80), st: v >> 8 & 255, id: v >>> 16 }; };
  const access = { inputs: new Map([["i", st.input]]), outputs: new Map([["o", output]]), onstatechange: null };
  Object.defineProperty(Navigator.prototype, "requestMIDIAccess", { value: async () => { await st.ready; return access; } });
  window.__fm1 = st;
  window.__bar = [];
  addEventListener("DOMContentLoaded", () => setInterval(() => { const b = document.getElementById("bar"); if (b && b.value !== window.__bar[window.__bar.length - 1]) window.__bar.push(b.value); }, 5));
})();`;

// ---------------------------------------------------------------- Chrome
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-install-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run", "--no-default-browser-check",
  "--disable-gpu", "--hide-scrollbars", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
const timer = setTimeout(() => fail("timed out"), 240000);
const wsUrl = await new Promise((go, no) => { let e = ""; chrome.stderr.on("data", (d) => { e += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(e); if (m) go(m[1]); }); chrome.on("exit", () => no(new Error(e))); }).catch((e) => fail(e.message));
const port = new URL(wsUrl).port;
let target = null;
for (let i = 0; i < 50 && !target; i++) { target = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find((t) => t.type === "page"); if (!target) await new Promise((r) => setTimeout(r, 100)); }
const ws = new WebSocket(target.webSocketDebuggerUrl);
await new Promise((go) => { ws.onopen = go; });
let seq = 0; const waiting = new Map();
ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); } };
const cdp = (method, params = {}) => new Promise((go, no) => { const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : go(d.result))); ws.send(JSON.stringify({ id, method, params })); });
const js = async (expr) => { const r = await cdp("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true }); if (r.exceptionDetails) fail("page: " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text)); return r.result.value; };
const wait = (ms) => new Promise((r) => setTimeout(r, ms));
async function until(what, expr, ms = 60000) { for (let t = 0; t < ms; t += 100) { if (await js(expr)) return t; await wait(100); } fail(what + " (the page says: " + await js(`document.getElementById("say").textContent`) + ")"); }
const click = (id) => js(`document.getElementById("${id}").click()`);
const shown = (id) => js(`!document.getElementById("${id}").closest("[hidden]")`);
const text = (id) => js(`document.getElementById("${id}").textContent`);
await cdp("Page.enable"); await cdp("Runtime.enable");
await cdp("Page.addScriptToEvaluateOnNewDocument", { source: FM1 });

// ---------------------------------------------------------------- 1. FIND, the question, CHOOSE, INSTALL
catalog = catalogFor(true);
await cdp("Page.navigate", { url }); await wait(800);
await until("the page did not load", `!!document.getElementById("find")`);
if (await shown("has")) fail("the question shows before FIND");
await click("find");
await until("FIND MY FM-1 did not finish", `!document.getElementById("has").hidden`);
const q = await text("has-q");
if (!/^YOUR FM-1 HAS FM-ARCAVE .*\. CHANGE ITS MYSTIC MACHINES OR INSTRUMENTS\?$/.test(q)) fail("the question: " + q);
await click("ok");
if (!(await js(`document.getElementById("go").disabled`))) fail("INSTALL can be pressed before the question is answered");
await click("choose");
if (await js(`document.getElementById("go").disabled`)) fail("INSTALL cannot be pressed after CHOOSE");
if (!(await shown("pick"))) fail("CHOOSE did not show the picker");
const picks = await js(`[0,1,2].map((i) => document.getElementById("pl" + i).value).join() + "/" + [0,1,2,3].map((j) => document.getElementById("pp" + j).value).join()`);
if (picks !== "0,1,2/own,own,own,own") fail("the picker as the FM-1 stands: " + picks);
const offered = await js(`[...document.getElementById("pl1").options].map((o) => o.textContent).join()`);
if (!/^CRYSTAL ROAD,JUICE WORKS,NIGHT BLOOM,GLOW CAPS/.test(offered)) fail("ledge 2 offers: " + offered);
const offeredI = await js(`[...document.getElementById("pp1").options].map((o) => o.textContent).join()`);
if (!/^THE GEODE,THE SPRING/.test(offeredI)) fail("place 2 offers: " + offeredI);
await js(`(() => { const s = document.getElementById("pl1"); s.value = "16"; s.dispatchEvent(new Event("change")); })()`);
await click("keep");
if (await shown("pick")) fail("KEEP THEM left the picker showing");
await click("choose");
if (await js(`document.getElementById("pl1").value`) !== "1") fail("CHOOSE again did not start from the FM-1 as it stands");
await js(`(() => { const s = document.getElementById("pl1"); s.value = "16"; s.dispatchEvent(new Event("change")); })()`);
ok("FIND MY FM-1 on an FM-1 with FM-ARCAVE: \"" + q + "\"; INSTALL waits for KEEP THEM or CHOOSE; CHOOSE's picker starts from the FM-1's ledges and places, offering the three, GLOW CAPS and the catalogue's instruments");

await js(`window.__bar = []`);
await click("go");
if (!(await shown("unplug"))) fail("the do-not-unplug line is not shown while installing");
const midway = [];
const t = await until("INSTALL never said DONE", `(() => { const s = document.getElementById("say").textContent; window.__said = (window.__said || []); if (window.__said[window.__said.length - 1] !== s) window.__said.push(s); return /^DONE/.test(s); })()`, 180000);
const said = await js(`window.__said`), bar = await js(`window.__bar`);
for (let i = 1; i < bar.length; i++) if (bar[i] < bar[i - 1]) fail("the bar went back: " + bar[i - 1] + " to " + bar[i]);
if (bar[bar.length - 1] !== 100 || bar.slice(0, -1).some((v) => v >= 100)) fail("the bar's end: " + bar.slice(-5).join());
const third = said.findIndex((s) => /^MACHINE 3 OF 3: NIGHT BLOOM/.test(s)), last = said.findIndex((s) => /^DONE/.test(s));
if (third < 0 || last < third || !said.some((s) => /^MACHINE 2 OF 3: GLOW CAPS/.test(s))) fail("the words under the bar: " + said.filter((s) => /MACHINE|DONE/.test(s)).join(" | "));
if (!said.slice(0, last).filter((s) => s).every((s) => /DO NOT UNPLUG UNTIL THIS PAGE SAYS DONE/.test(s))) fail("a line before DONE without the do-not-unplug words: " + said.slice(0, last).find((s) => s && !/DO NOT UNPLUG/.test(s)));
await wait(500);
const ledges = await js(`[0,1,2].map((i) => window.__fm1.ledge(i))`);
if (ledges.some((l) => !l.loaded || l.st !== 1 || l.id !== 16)) fail("the FM-1's ledges after INSTALL: " + JSON.stringify(ledges));
if (await shown("unplug")) fail("the do-not-unplug line stays after DONE");
ok(`INSTALL with GLOW CAPS chosen for ledge 2: ${bar.length} bar steps, never back, 100 with DONE after MACHINE 3 OF 3 (${(t / 1000).toFixed(1)} s); every line before it says do not unplug; the three ledges loaded`);

// ---------------------------------------------------------------- 2. THE MACHINES ALONE, a site with no file for CRYSTAL ROAD
catalog = catalogFor(false);
await cdp("Page.navigate", { url: url + "?alone" }); await wait(800);
await until("the page did not load again", `!!(window.__fm1 && window.__fm1.ex)`);
await click("alone-usb");
await until("TRY AGAIN was not offered", `!document.getElementById("again").hidden`);
if (!/^CRYSTAL ROAD DID NOT GO IN: THIS SITE HAS NO FM-1 FILE FOR CRYSTAL ROAD/.test(await text("say"))) fail("the words for a machine that did not go in: " + await text("say"));
await click("again-go");
await until("TRY AGAIN did not ask again", `!document.getElementById("again").hidden && /CRYSTAL ROAD DID NOT GO IN/.test(document.getElementById("say").textContent)`);
await click("again-skip");
await until("THE MACHINES ALONE did not finish", `/^DONE/.test(document.getElementById("say").textContent)`, 120000);
const end = await text("say");
if (!/LEFT OUT: CRYSTAL ROAD/.test(end)) fail("the end words name what was left out: " + end);
const l2 = await js(`[0,1,2].map((i) => window.__fm1.ledge(i))`);
if (l2[0].loaded || !l2[1].loaded || !l2[2].loaded) fail("the ledges after THE MACHINES ALONE: " + JSON.stringify(l2));
ok("THE MACHINES ALONE by USB with no file for CRYSTAL ROAD: TRY AGAIN offered and asked again, LEAVE IT OUT, JUICE WORKS and NIGHT BLOOM in, the end words name CRYSTAL ROAD");
// ---------------------------------------------------------------- 3. the MACHINES page: the three offered from the catalogue
catalog = catalogFor(true);
await cdp("Page.navigate", { url: url.replace("/install/", "/machines/") }); await wait(800);
await until("the MACHINES page did not load", `!!(window.__fm1 && window.__fm1.ex) && document.querySelectorAll("#cat article").length > 0`);
await js(`window.__fm1.fresh()`); await wait(300);
const catRows = await js(`[...document.querySelectorAll("#cat article")].map((a) => a.querySelector("h3").textContent + "|" + a.querySelector(".tag").textContent)`);
if (catRows.length !== 6 || !catRows.slice(0, 3).every((r) => /LOADED INTO A SLOT/.test(r)) || !/^GLOW CAPS\|/.test(catRows[3]) || !/^SERPENTINE\|/.test(catRows[4]) || !/^SLING BELLS\|/.test(catRows[5])) fail("the MACHINES page's catalogue: " + catRows.join(" / "));
await click("d-usb");
await until("the MACHINES page did not read the FM-1's ledges", `!document.getElementById("arcave").hidden`);
const cards = await js(`[...document.querySelectorAll("#ledges .ledge")].map((c) => c.querySelector("h3").textContent + "|" + [...c.querySelectorAll(".pick .btn")].map((b) => b.textContent).join(";"))`);
if (cards.length !== 3 || !cards.every((c) => /^AN EMPTY CABINET\|CRYSTAL ROADLOAD VERSION 1 · 8\.2 KB;JUICE WORKSLOAD VERSION 1/.test(c) && /GLOW CAPS/.test(c))) fail("the ledges on the MACHINES page: " + cards.join(" / "));
// the pressed button as the load's bar (Ben, 2026-12-03): recorded every 5 ms, its fill, its words, the others' state
const watch = (key) => js(`(() => { window.__fill = []; clearInterval(window.__fillT); window.__fillT = setInterval(() => {
  const b = document.querySelector('[data-key="${key}"]'); if (!b) return;
  const others = [...document.querySelectorAll(".pick .btn")].filter((x) => x !== b && !x.disabled).length;
  window.__fill.push({ f: parseInt(b.style.getPropertyValue("--fill") || "-1", 10), c: b.className, w: b.querySelector("small").textContent, others, busy: b.getAttribute("aria-busy") });
}, 5); })()`);
async function filled(what) {
  await wait(200);
  const h = await js(`(() => { clearInterval(window.__fillT); return window.__fill; })()`);
  const going = h.filter((x) => x.busy === "true");
  if (going.length < 3) fail(what + ": the button was seen filling only " + going.length + " times");
  for (let k = 1; k < h.length; k++) if (h[k].f >= 0 && h[k - 1].f >= 0 && h[k].f < h[k - 1].f) fail(what + ": the button's fill went back from " + h[k - 1].f + " to " + h[k].f);
  if (going[0].f > 20) fail(what + ": the fill started at " + going[0].f + "%");
  if (going.some((x) => x.others)) fail(what + ": other buttons could be pressed while it loaded");
  if (!going.some((x) => /^SENDING \d+%$/.test(x.w))) fail(what + ": the button's words while sending: " + going.map((x) => x.w).join());
  const last = h[h.length - 1];
  if (last.f !== 100 || !/\bfill\b/.test(last.c) || !/\bdone\b/.test(last.c) || last.w !== "LOADED") fail(what + ": the button at the end: " + JSON.stringify(last));
  return going.length;
}
// CRYSTAL ROAD onto ledge 1 (the last card: the high ledge is drawn first)
await watch("ledge:0:0");
await js(`[...document.querySelectorAll("#ledges .ledge")][2].querySelector(".pick .btn").click()`);
await until("CRYSTAL ROAD was not loaded from the MACHINES page", `/is loaded/.test(document.getElementById("status").textContent)`);
const nRoad = await filled("CRYSTAL ROAD's button");
if (!(await js(`window.__fm1.ledge(0).loaded && window.__fm1.ledge(0).st === 1`))) fail("ledge 1 after loading CRYSTAL ROAD: " + JSON.stringify(await js(`window.__fm1.ledge(0)`)));
const card1 = await js(`[...document.querySelectorAll("#ledges .ledge")][2].textContent`);
// (the stand-in's file is GLOW CAPS' own, number 16: the card shows what the slot holds; with road.mmach it is CRYSTAL ROAD)
if (!/LOADED INTO THIS LEDGE'S SLOT/.test(card1) || !/GLOW CAPSIN ITS SLOT/.test(card1) || /AN EMPTY CABINET/.test(card1)) fail("ledge 1's card after the load: " + card1);
// an instrument far down the page: THE SPRING into place 2, its own button the bar
await watch("place:1:16");
await js(`document.querySelector('[data-key="place:1:16"]').click()`);
await until("THE SPRING was not loaded from the MACHINES page", `/THE SPRING is loaded/.test(document.getElementById("status").textContent)`);
const nSpring = await filled("THE SPRING's button");
ok(`the pressed load button is the load's bar: CRYSTAL ROAD's (${nRoad} looks) and THE SPRING's in the music room (${nSpring}) fill from 0 to 100, never back, SENDING n% then LOADED in place, every other button disabled meanwhile`);
await click("d-done");
ok("the MACHINES page on an FM-1 without the three: the catalogue lists them as loaded into a slot beside GLOW CAPS; each ledge an empty cabinet offering all four; CRYSTAL ROAD (its stand-in) loaded onto ledge 1, the cabinet no longer empty");
clearTimeout(timer);
cleanup();
console.log("install_page_test: passed");
