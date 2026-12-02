// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's keyboard (web/emu/hud_keys.js, touch-hud-prompts.md H5) in a real browser: headless Chrome over its
// DevTools protocol. First a page that mounts the panel alone (as tests/hud_test.mjs) and answers as the game would:
//   the halves and their sizes at each window (844 x 390, 932 x 430, 667 x 375, 1180 x 820, 390 x 844): keys wide
//     enough, rows at least 44 px, the middle left free, nothing outside the window;
//   offered: the tool pulses and the KEYS chip comes where the keys play and none are drawn; not with WHEN ASKED;
//   a key sounds at touch-down; a stroke across eight keys presses and lets go each in turn, then between the rows;
//   two fingers on the two halves at once; a finger on a key never reaches the picture; nothing stays down;
//   the lights (lit, dim); typed mode (no stroking); the choice remembered per kind of screen and across a reload;
//   (round 2, H9) the side over a half ends above it, so the keys never cover a control; OCT- [octave] OCT+ is the
//   core's row on the buttons' side (right by default), called while the keyboard is up.
// Then one pass through the real page (build/emu, the game in its worklet): the course, the keyboard up, a key played
// on it makes Rock hop (the picture above him changes while the course's ground is left alone).
//   node tests/hud_keys_test.mjs            (after web/emu/build.sh; Chrome from $CHROME)
//   SHOTS=dir node tests/hud_keys_test.mjs  also keeps pictures there
import { readFileSync, writeFileSync, mkdtempSync, rmSync, existsSync } from "node:fs";
import { createServer } from "node:http";
import { spawn, execFileSync } from "node:child_process";
import { tmpdir } from "node:os";
import { join, extname } from "node:path";

function findChrome() {                          // (as tests/panel_test.mjs finds it)
  if (process.env.CHROME) return process.env.CHROME;
  for (const p of ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/Applications/Chromium.app/Contents/MacOS/Chromium"]) if (existsSync(p)) return p;
  for (const n of ["google-chrome", "google-chrome-stable", "chromium", "chromium-browser"]) {
    try { return execFileSync("sh", ["-c", "command -v " + n]).toString().trim() || null; } catch { /* not this one */ }
  }
  return null;
}
let failing = null;
const fail = async (m) => {
  if (failing === 0) return;
  console.error("FAIL", m);
  const f = failing; failing = 0;
  if (f && process.env.SHOTS) { try { await f(); } catch { /* none */ } }
  cleanup(); process.exit(1);
};
const ok = (m) => console.log("ok  ", m);
const wait = (ms) => new Promise((r) => setTimeout(r, ms));

// the page: the panel alone; a picture like the course (sky, hills, ground) so the screenshots can be judged
const PAGE = `<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<link href="https://fonts.googleapis.com/css2?family=Jersey+15&family=Jersey+20&family=Jersey+25&display=swap" rel="stylesheet">
<style>body{margin:0;background:#111;color:#ccc}</style></head><body><div id="fm"></div>
<script type="module">
import { mountFm1, FM1_CSS } from "./panel.js";
document.head.appendChild(Object.assign(document.createElement("style"), { textContent: FM1_CSS }));
window.log = [];
const rgb = (r, g, b) => (r >> 3) << 11 | (g >> 2) << 5 | b >> 3;
function scene(w) {                                // (a dusk sky, far hills, a lit middle, the ground: the course, roughly)
  const fb = new Uint16Array(w * 240), m = (w - 240) / 2;
  for (let y = 0; y < 240; y++) for (let x = 0; x < w; x++) {
    const hill = 150 + 18 * Math.sin(x / 23) + 9 * Math.sin(x / 7.3), ground = 196 + 4 * Math.sin(x / 31);
    let c;
    if (y > ground) c = ((x >> 3) + (y >> 3)) & 1 ? rgb(58, 40, 30) : rgb(70, 48, 34);
    else if (y > hill) c = rgb(28, 46, 52);
    else { const t = y / 160; c = rgb(20 + 40 * t, 14 + 20 * t, 40 + 30 * t); if ((x * 7 + y * 13) % 211 === 0) c = rgb(230, 230, 210); }
    if (x >= m && x < m + 240 && y > 120 && y < 140 && Math.abs(x - m - 120) < 10) c = rgb(150, 150, 160);   // (Rock)
    fb[y * w + x] = c;
  }
  return fb;
}
window.fm = mountFm1(document.getElementById("fm"), { buttons: (m) => log.push(["b", m]), keys: (m) => log.push(["k", m]),
  enc: (id, n) => log.push(["e", id, n]), touch: (id, ph, x, y) => log.push(["t", id, ph, x, y]), bigOff() {},
  wide: (m) => { fm.screen(scene(240 + 2 * m), 240 + 2 * m); } });
fm.screen(scene(240));
window.ready = true;
</script></body></html>`;
const TYPES = { ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm", ".json": "application/json", ".png": "image/png", ".svg": "image/svg+xml" };
// (/ is the panel alone; /emu/... the real page as built)
const server = createServer((q, r) => {
  let f = q.url.split("?")[0];
  if (f === "/") { r.writeHead(200, { "content-type": "text/html" }); r.end(PAGE); return; }
  if (f.startsWith("/emu/")) { f = f.slice(4); if (f === "/") f = "/index.html"; }
  else if (!/^\/[\w.]+\.js$/.test(f)) { r.writeHead(404); r.end(); return; }
  try { const b = readFileSync("build/emu" + f); r.writeHead(200, { "content-type": TYPES[extname(f)] || "application/octet-stream" }); r.end(b); }
  catch { r.writeHead(404); r.end(); }
});
await new Promise((ok_) => server.listen(0, "127.0.0.1", ok_));
const url = `http://127.0.0.1:${server.address().port}/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-hudkeys-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run",
  "--no-default-browser-check", "--disable-gpu", "--hide-scrollbars", "--autoplay-policy=no-user-gesture-required", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
const timer = setTimeout(() => fail("timed out"), 300000);
const wsBrowser = await new Promise((go, no) => {
  let err = "";
  chrome.stderr.on("data", (d) => { err += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(err); if (m) go(m[1]); });
  chrome.on("exit", (c) => no(new Error("Chrome left with " + c + ": " + err.slice(0, 400))));
}).catch((e) => fail(e.message));
const port = new URL(wsBrowser).port;

const t0 = await (await fetch(`http://127.0.0.1:${port}/json/new?about:blank`, { method: "PUT" })).json();
const ws = new WebSocket(t0.webSocketDebuggerUrl);
await new Promise((go, no) => { ws.onopen = go; ws.onerror = () => no(new Error("no DevTools socket")); });
let seq = 0; const waiting = new Map();
ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); } };
const cdp = (method, params = {}) => new Promise((go, no) => {
  const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : go(d.result)));
  ws.send(JSON.stringify({ id, method, params }));
});
await cdp("Page.enable"); await cdp("Runtime.enable");
await cdp("Page.bringToFront");
await cdp("Emulation.setFocusEmulationEnabled", { enabled: true });
const js = async (expr) => {
  const r = await cdp("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true });
  if (r.exceptionDetails) fail("page: " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text));
  return r.result.value;
};
const frame = () => js("new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(() => r(1))))");
async function view(w, h) {
  await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: 2, mobile: true, screenWidth: w, screenHeight: h });
  await cdp("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
  await cdp("Emulation.setEmitTouchEventsForMouse", { enabled: false });
  await frame(); await wait(120);
}
async function load() {
  await cdp("Page.navigate", { url });
  for (let i = 0; i < 100 && !(await js("!!(window.ready && fm.hudObj() && fm.hudObj().keyboard)")); i++) await wait(50);
  if (!(await js("!!(window.ready && fm.hudObj() && fm.hudObj().keyboard)"))) fail("the page did not mount the panel, its HUD and the keyboard");
  await js("document.fonts.ready.then(() => 1)");
}
const touch = (type, pts) => cdp("Input.dispatchTouchEvent", { type, touchPoints: pts.map(([x, y, id]) => ({ x, y, id: id ?? 0, radiusX: 4, radiusY: 4, force: 1 })) });
async function tapAt(x, y, ms = 60) { await touch("touchStart", [[x, y]]); await wait(ms); await touch("touchEnd", []); await frame(); }
const rect = (sel) => js(`(() => { const n = document.querySelector(${JSON.stringify(sel)}); if (!n) return null; const r = n.getBoundingClientRect(); return [r.left, r.top, r.width, r.height]; })()`);
const centre = (r) => [r[0] + r[2] / 2, r[1] + r[3] / 2];
const tap = async (sel, ms) => { const r = await rect(sel); if (!r || !r[2]) fail("nothing to tap at " + sel); await tapAt(...centre(r), ms); await wait(260); };
const keyR = (k) => rect(`.hk-key[data-hk="${k}"]`);
const keys = () => js("log.filter((e) => e[0] === 'k').at(-1)?.[1] ?? 0");
const keyLog = () => js("log.filter((e) => e[0] === 'k').map((e) => e[1])");
const btns = () => js("log.filter((e) => e[0] === 'b').at(-1)?.[1] ?? 0");
const clear = () => js("log.length = 0, 1");
const has = (sel, cls) => js(`!!document.querySelector(${JSON.stringify(sel)})?.classList.contains(${JSON.stringify(cls)})`);
const H = "fm.hudObj()";
let shotN = 0;
failing = async () => { const r = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(process.env.SHOTS, "zz-fail.png"), Buffer.from(r.data, "base64")); };
async function shot(name) {
  if (!process.env.SHOTS) return;
  await wait(360);
  const r = await cdp("Page.captureScreenshot", { format: "png" });
  writeFileSync(join(process.env.SHOTS, `${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(r.data, "base64"));
}
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];
// contexts, as hud_ctx.js describes them
const COURSE = { scene: "course", id: "course", modal: false, keys: 1, keysDrawn: false, oct: 0, keysBy: "",
  buttons: { 8: { does: "LESSON", prio: 1 }, 7: { does: "SETTINGS", prio: 1 }, 0: { does: "OCTAVE DOWN", prio: 1 }, 1: { does: "OCTAVE UP", prio: 1 } },
  knobs: { 2: { does: "ROLL", prio: 2 } }, fx: null };
const CAVE = { ...COURSE, scene: "cave", id: "cave", buttons: { 7: { does: "SETTINGS", prio: 2 }, 2: { does: "EFFECT", prio: 1 } } };
const MACHINE = { ...COURSE, scene: "machine", id: "machine:road:play", oct: null, keysBy: "road", keysDrawn: true,
  buttons: { 13: { does: "PAUSE", prio: 1 } }, knobs: {} };
const TYPING = { ...COURSE, scene: "profile", id: "profile:name", keys: 2, oct: null, buttons: { 12: { does: "DONE", prio: 2 } } };
const NOKEYS = { ...COURSE, scene: "settings", id: "settings", keys: 0, oct: null, modal: true, buttons: { 7: { does: "CLOSE", prio: 2 } } };
const setCtx = async (c) => { await js(`${H}.ctx(${JSON.stringify(c)}), 1`); await frame(); await wait(260); };
async function goFull() { await js("fm.big(true), fm.full(true), 1"); await frame(); await js("document.querySelector('.fm1-fullnote')?.remove(), 1"); await frame(); await wait(100); }

await view(844, 390);
await load();
await js("localStorage.clear(), 1");
await load();
await goFull();
if (!(await has(".hud", "on"))) fail("844 x 390, touch, FULL SCREEN: the HUD is not on");

// ---- with no context: nothing of the keyboard shows; the tool is there in the rail, quiet
if (await has(".hk-half.l", "on")) fail("no context: the keyboard shows by itself");
if (await has('.hud-tool[data-tool="keys"]', "pulse")) fail("no context: the keyboard tool pulses");

// ---- offered on the course: the tool pulses, the KEYS chip comes and goes
await setCtx(COURSE);
if (!(await has('.hud-tool[data-tool="keys"]', "pulse"))) fail("the course (keys play, none drawn): the keyboard tool does not pulse");
if (await has(".hk-chip", "on")) fail("the KEYS chip came before the screen settled (H7: 1.2 s)");
await wait(1400);   // (H7: the chip waits for a screen to settle)
if (!(await has(".hk-chip", "on"))) fail("the course, first time: no KEYS chip");
{
  const c = await rect(".hk-chip"), t = await rect(".hud-tab.r");   // (round 2: at the buttons' side, the right)
  if (c[0] + c[2] > t[0] + 0.5) fail("the KEYS chip lies over the buttons' tab");
  if (c[3] < 44) fail("the KEYS chip is " + c[3] + " px high");
}
await shot("844x390-course-offered");
ok("the course: the keyboard is offered (the tool pulses, the KEYS chip comes clear of the tab)");
await wait(5400);
if (await has(".hk-chip", "on")) fail("the KEYS chip stayed more than 5 s");
ok("the KEYS chip goes by itself after 5 s");
// WHEN ASKED: no offer
await js(`${H}.setPref("keyboard", "asked"), 1`); await frame();
if (await has('.hud-tool[data-tool="keys"]', "pulse")) fail("KEYBOARD: WHEN ASKED, and still the tool pulses");
await js(`${H}.setPref("keyboard", "offered"), 1`); await frame();
// a machine whose picture draws its own lanes: not offered
await setCtx(MACHINE);
if (await has('.hud-tool[data-tool="keys"]', "pulse")) fail("a machine that draws its keys: the keyboard is offered");
await setCtx(COURSE);
ok("not offered with KEYBOARD: WHEN ASKED, nor where the picture draws keys");

// ---- the tool: up; the halves where they should be
await tap(".hud-tab.r");
await tap('.hud-tool[data-tool="keys"]');
await wait(300);
if (!(await has(".hk-half.l", "on")) || !(await has(".hk-half.r", "on"))) fail("the keyboard tool tapped: the keyboard did not come");
if (await has(".hud-rail.r", "open")) fail("the keyboard tool tapped: the buttons' rail stayed open");
if (!(await has('.hud-tool[data-tool="keys"]', "lit"))) fail("the keyboard up: its tool is not lit");

async function geometry(where, minW) {
  const g = await js(`(() => {
    const ks = [...document.querySelectorAll(".hk-key")].map((n) => { const r = n.getBoundingClientRect(); return [+n.dataset.hk, r.left, r.top, r.width, r.height]; });
    const l = document.querySelector(".hk-half.l").getBoundingClientRect(), r = document.querySelector(".hk-half.r").getBoundingClientRect();
    return { ks, l: [l.left, l.top, l.right, l.bottom], r: [r.left, r.top, r.right, r.bottom], W: innerWidth, H: innerHeight, up: innerHeight > innerWidth };
  })()`);
  if (g.ks.length !== 27) fail(where + ": " + g.ks.length + " keys");
  const w = Math.min(...g.ks.map((k) => k[3])), h = Math.min(...g.ks.map((k) => k[4]));
  const out = g.ks.filter((k) => k[1] < 0 || k[2] < 0 || k[1] + k[3] > g.W + 0.5 || k[2] + k[4] > g.H + 0.5);
  if (out.length) fail(where + ": keys outside the window: " + out.map((k) => k[0]));
  if (h < 44) fail(where + ": the rows are " + h + " px high");
  if (w < minW) fail(where + ": the keys are " + w.toFixed(1) + " px wide (want " + minW + ")");
  // the rows: the sixteen below, the eleven above, each top key between its neighbours below
  const at = (k) => g.ks.find((q) => q[0] === k);
  for (const k of [1, 3, 5, 8, 10, 15, 17, 20, 22, 25]) {
    const a = at(k - 1), b = at(k + 1), c = at(k);
    if (!(c[2] + c[4] <= a[2] + 1) || !(c[1] + c[3] / 2 > a[1] + a[3] / 2 && c[1] + c[3] / 2 < b[1] + b[3] / 2)) fail(where + ": key " + k + " is not above and between " + (k - 1) + " and " + (k + 1));
  }
  const free = g.up ? null : g.r[0] - g.l[2];
  if (!g.up && free < 96) fail(where + ": the middle left free is " + free + " px");
  if (g.up && g.l[3] > g.r[1] + 1) fail(where + ": upright, the halves overlap");
  ok(`${where}: keys ${w.toFixed(0)} x ${h.toFixed(0)} px, ${g.up ? "upright, one half above the other" : "the middle " + free.toFixed(0) + " px free"}, all in the window`);
  return g;
}
await geometry("844 x 390", 40);
await shot("844x390-course-keys");

// ---- a key at touch-down; a stroke across eight keys; between the rows; nothing left down
{
  await clear();
  const a = centre(await keyR(0));
  await touch("touchStart", [a]); await wait(30);
  if ((await keys()) !== 1) fail("a finger down on F3: the key is not down at once (" + (await keys()) + ")");
  ok("a key sounds at touch-down");
  // slide along the bottom row of the left half: F3 to F4 (eight keys)
  const b = centre(await keyR(12));
  for (let i = 1; i <= 20; i++) { await touch("touchMove", [[a[0] + (b[0] - a[0]) * i / 20, a[1]]]); await wait(12); }
  const seqK = await keyLog();
  const pressed = []; let prev = 0;
  for (const m of seqK) { const on = m & ~prev; for (let k = 0; k < 27; k++) if (on >> k & 1) pressed.push(k); prev = m; }
  if (pressed.join() !== WHITE.slice(0, 8).join()) fail("a stroke along the left half's bottom row pressed " + pressed + " (want " + WHITE.slice(0, 8) + ")");
  if (seqK.some((m) => (m & (m - 1)) !== 0)) fail("a stroke held two keys at once");
  // up into the top row: the key above
  const c = centre(await keyR(10));
  await touch("touchMove", [[c[0], c[1]]]); await wait(30);
  if ((await keys()) !== 1 << 10) fail("slid up into the top row: D#4 is not the key held (" + (await keys()).toString(2) + ")");
  await touch("touchEnd", []); await frame();
  if ((await keys()) !== 0) fail("the finger lifted: keys still down " + (await keys()).toString(2));
  if (await js("log.some((e) => e[0] === 't')")) fail("a finger on the keyboard reached the picture");
  ok("a stroke across eight keys presses and lets go each in turn, then between the rows; nothing stays down; the picture never hears it");
  // from one half to the other
  await clear();
  const d = centre(await keyR(12)), e = centre(await keyR(16));
  await touch("touchStart", [d]);
  for (let i = 1; i <= 24; i++) { await touch("touchMove", [[d[0] + (e[0] - d[0]) * i / 24, d[1]]]); await wait(12); }
  if ((await keys()) !== 1 << 16) fail("slid from the left half to the right: A4 not held (" + (await keys()).toString(2) + ")");
  await touch("touchEnd", []); await frame();
  if ((await keys()) !== 0) fail("lifted: keys still down");
  ok("a stroke goes on from one half to the other");
}

// ---- two fingers, one on each half
{
  await clear();
  const a = centre(await keyR(4)), b = centre(await keyR(21));
  await touch("touchStart", [[...a, 1]]); await wait(30);
  await touch("touchStart", [[...a, 1], [...b, 2]]); await wait(30);
  if ((await keys()) !== ((1 << 4) | (1 << 21))) fail("two fingers on the two halves: keys " + (await keys()).toString(2));
  await shot("844x390-two-fingers");
  await touch("touchEnd", [[...a, 1]]); await wait(30);   // (CDP: the points named end)
  if ((await keys()) !== 1 << 21) fail("the first finger lifted: keys " + (await keys()).toString(2));
  await touch("touchEnd", [[...b, 2]]); await frame();
  if ((await keys()) !== 0) fail("both lifted: keys still down");
  ok("two fingers on the two halves at once, each let go on its own");
}
// ---- "used" for the hints
{
  await js(`window.used = []; ${H}.on("used", (u) => used.push(u)), 1`);
  await tapAt(...centre(await keyR(7)));
  const u = await js("used");
  if (!u.some((x) => x.what === "key" && x.id === 7)) fail("a key played: no \"used\" key 7 (" + JSON.stringify(u) + ")");
  ok("a key played tells the HUD (\"used\": key)");
}

// ---- the lights
{
  await js("fm.leds(0, 1 << 4, 1 << 6, 0), 1"); await frame();
  if (!(await has('.hk-key[data-hk="4"]', "lit"))) fail("key 4's light on: not lit on the keyboard");
  if (!(await has('.hk-key[data-hk="6"]', "dim"))) fail("key 6 dim: not dim on the keyboard");
  const op = await js(`getComputedStyle(document.querySelector('.hk-key[data-hk="4"] i')).opacity`);
  if (+op < 0.99) fail("a lit key's light at rest is see-through (" + op + ")");
  await wait(2200);
  const body = await js(`getComputedStyle(document.querySelector('.hk-key[data-hk="2"]'), "::before").opacity`);
  if (+body > 0.4) fail("at rest the keys are not see-through (" + body + ")");
  await shot("844x390-lights-rest");
  await js("fm.leds(0, 0, 0, 0), 1");
  ok("the keys' lights (lit, dim) show bright on see-through keys");
}

// ---- typed: a finger holds the key it landed on, no stroking
{
  await setCtx(TYPING);
  await tap(".hud-tab.r"); await tap('.hud-tool[data-tool="keys"]');   // (a new kind of screen: asked for again)
  await wait(300);
  if (!(await has(".hk-half.l", "on"))) fail("the name's screen: the keyboard did not come");
  await clear();
  const a = centre(await keyR(0)), b = centre(await keyR(7));
  await touch("touchStart", [a]);
  for (let i = 1; i <= 10; i++) { await touch("touchMove", [[a[0] + (b[0] - a[0]) * i / 10, a[1]]]); await wait(12); }
  const l = await keyLog();
  if (l.join() !== "1") fail("typing: a slid finger pressed " + l + " (want only F3)");
  await touch("touchEnd", []); await frame();
  if ((await keys()) !== 0) fail("typing: lifted, keys still down");
  ok("where the keys type, a finger holds the key it landed on and strokes nothing");
}

// ---- remembered per kind of screen, and across a reload; hidden where the keys do nothing
{
  await setCtx(CAVE);
  if (await has(".hk-half.l", "on")) fail("the cave (never chosen): the keyboard came");
  await setCtx(COURSE);
  if (!(await has(".hk-half.l", "on"))) fail("back on the course: the keyboard did not come back");
  await setCtx(NOKEYS);
  if (await has(".hk-half.l", "on")) fail("the settings (the keys do nothing): the keyboard stayed");
  await setCtx(COURSE);
  await load(); await goFull(); await setCtx(COURSE);
  if (!(await has(".hk-half.l", "on"))) fail("after a reload the course's keyboard did not come");
  if (await has(".hk-chip", "on")) fail("after a reload, chosen already: the KEYS chip came again");
  // hidden by the tool: kept hidden
  await tap(".hud-tab.r"); await tap('.hud-tool[data-tool="keys"]'); await wait(300);
  if (await has(".hk-half.l", "on")) fail("the keyboard tool tapped again: the keyboard stayed");
  await setCtx(CAVE); await setCtx(COURSE);
  if (await has(".hk-half.l", "on")) fail("hidden on the course, back again: it came");
  await js(`${H}.keyboard.set(true), 1`); await wait(300);
  ok("the choice is kept per kind of screen and across a reload; where the keys do nothing it goes");
}

// ---- (round 2) a side opened over a half ends above it; the halves stay; the chips called stay above the keys
{
  const above = (side) => js(`(() => { const r = document.querySelector(".hud-rail.${side}").getBoundingClientRect(), k = document.querySelector(".hk-half.${side}").getBoundingClientRect(); return r.bottom <= k.top - 6 + 0.5; })()`);
  await tap(".hud-tab.r");
  if (!(await has(".hk-half.l", "on")) || !(await has(".hk-half.r", "on"))) fail("the buttons' side open: a half went");
  if (!(await above("r"))) fail("the buttons' side open with the keys up: it reaches into the keys");
  await shot("844x390-right-side-over-keys");
  await js(`${H}.rail("right", false), 1`); await wait(300);
  await tap(".hud-tab.l");
  if (!(await above("l"))) fail("the knobs' side open with the keys up: it reaches into the keys");
  await shot("844x390-left-side-over-keys");
  await js(`${H}.rail("left", false), 1`); await wait(300);
  // four chips called (breathing lights): all above the keyboard
  await js("fm.leds(0, 0, 0, (1 << 7) | (1 << 8) | (1 << 9) | (1 << 13)), 1"); await wait(500);
  const clash = await js(`(() => { const ks = [...document.querySelectorAll(".hk-half.on")].map((h) => h.getBoundingClientRect());
    return [...document.querySelectorAll(".hud-chip.called, .hud-oct.called")].filter((c) => { const r = c.getBoundingClientRect(); return ks.some((k) => r.bottom > k.top - 2 && r.right > k.left && r.left < k.right); }).length; })()`);
  await shot("844x390-called-chips-above");
  if (clash) fail(clash + " called chips under the keyboard");
  await js("fm.leds(0, 0, 0, 0), 1"); await wait(300);
  ok("a side opened over the keys ends above them (both halves stay); four called chips stay above the keyboard");
}

// ---- OCT- OCT+ with the octave between: the core's row, called while the keyboard is up (round 2)
{
  if (!(await js(`!!document.querySelector(".hud-oct.called")`))) fail("the course (an octave) with the keyboard up: no OCT- OCT+");
  await clear();
  await tap('.hud-oct.called .hud-chip[data-b="1"]', 120);
  const b = await js("log.filter((e) => e[0] === 'b').map((e) => e[1])");
  if (b.join() !== "2,0") fail("OCT+ by the keyboard tapped: buttons " + b);
  await setCtx({ ...COURSE, oct: 1 });
  if ((await js(`document.querySelector(".hud-oct.called .hud-octv b").textContent`)) !== "+1") fail("the octave +1: not shown by the keyboard");
  const t = await rect(".hud-tab.r"), o = await rect(".hud-oct.called");
  if (o[0] + o[2] > t[0] + 0.5 && o[1] + o[3] > t[1] && o[1] < t[1] + t[3]) console.log("note: the octave row lies over the buttons' tab (a chip over the tab is above it and takes the tap)");
  await setCtx(MACHINE);   // (no octave there)
  if (await js(`!!document.querySelector(".hud-oct.called")`)) fail("no octave on this screen, yet OCT- OCT+ by the keyboard");
  await setCtx(COURSE);
  ok("OCT- OCT+ (the core's row) come with the keyboard, press their buttons; the octave between them; only where it means something");
}

// ---- every window size: the halves' sizes, pictures over the course, the cave and a machine
const SIZES = [[844, 390, 40], [932, 430, 40], [667, 375, 28], [1180, 820, 40], [390, 844, 36]];
for (const [w, h, minW] of SIZES) {
  await view(w, h); await wait(300);
  await setCtx(COURSE);
  await geometry(`${w} x ${h}`, minW);
  await shot(`${w}x${h}-course`);
  await setCtx({ ...CAVE }); await js(`${H}.keyboard.set(true), 1`); await wait(300);
  await js("fm.leds(1 << 7, (1 << 0) | (1 << 7) | (1 << 12), (1 << 2) | (1 << 4), 0), 1");
  await shot(`${w}x${h}-cave`);
  await js("fm.leds(0, 0, 0, 0), 1");
  await setCtx({ ...MACHINE, keysDrawn: false, id: "machine:bloom:play" }); await js(`${H}.keyboard.set(true), 1`); await wait(300);
  await touch("touchStart", [centre(await keyR(9))]); await wait(120);
  await shot(`${w}x${h}-machine-touched`);
  await touch("touchEnd", []); await frame();
}
await view(844, 390); await wait(300);
await setCtx(COURSE);

// ---- the real page: the course, the keyboard up, a key makes Rock hop
{
  const save = Buffer.alloc(192); save.writeUInt32LE(0x41434156, 0); save[6] = 4; save[10] = 90; save[11] = 2;
  await cdp("Page.navigate", { url: url + "emu/" }); await wait(800);
  await js(`localStorage.clear(), localStorage.setItem("fm-arcave-emu-touch-hint", "9"), sessionStorage.setItem("fm1-full-note", "1"), 1`);
  await cdp("Page.reload"); await wait(1500);
  const land = await rect("#ph-land");
  if (!land) fail("the real page: no LANDSCAPE on the phone's first screen");
  await tapAt(...centre(land)); await wait(400);
  for (let i = 0; i < 100 && !(await js("!!window.__fm && !!document.getElementById('fm').fmHud?.keyboard")); i++) await wait(100);
  if (!(await js("!!document.getElementById('fm').fmHud?.keyboard"))) fail("the real page: the HUD's keyboard did not load");
  await js(`(() => { const n = window.__fm.n, page = n.port.onmessage; window.__calls = new Map(); let k = 0;
    n.port.onmessage = (e) => { if (e.data.type === "called") { window.__calls.get(e.data.id)?.(e.data.v); window.__calls.delete(e.data.id); } else page(e); };
    window.__call = (fn, ...args) => new Promise((go) => { const id = ++k; window.__calls.set(id, go); n.port.postMessage({ type: "call", id, fn, args }); }); return 1; })()`);
  const call = (fn, ...args) => js(`Promise.race([window.__call(${JSON.stringify(fn)}, ...${JSON.stringify(args)}), new Promise((r) => setTimeout(() => r(-1), 3000))])`);
  const peek = (i) => call("web_peek", i);
  const SR = await rect(".fm1-screen");
  const toWin = (x, y) => { const m = (SR[2] / SR[3] * 240 - 240) / 2; return [SR[0] + (x + m) * SR[3] / 240, SR[1] + y * SR[3] / 240]; };
  // wake Rock on the title (taps), as touch_page_test does
  await call("web_touch_goto", 0);
  for (let i = 0; i < 60 && ((await peek(2)) >>> 24) === 0 && (await call("web_scene")) % 256 === 0; i++) { await tapAt(...toWin(120, 120)); await wait(300); }
  for (let i = 0; i < 40 && ((await peek(2)) >>> 24) !== 3 && (await call("web_scene")) % 256 === 0; i++) { await tapAt(...toWin(120, 100)); await wait(400); }
  if ((await call("web_scene")) % 256 !== 0) fail("the real page: not on the course (scene " + ((await call("web_scene")) % 256) + ")");
  for (let i = 0; i < 60 && ((await peek(2)) >>> 24) !== 3; i++) await wait(100);   // (Rock awake: before that a key only sounds)
  if (((await peek(2)) >>> 24) !== 3) fail("the real page: Rock did not wake on the course (phase " + ((await peek(2)) >>> 24) + ")");
  await wait(1500);
  const K = "document.getElementById('fm').fmHud";
  const ctx = await js(`${K}.state.ctx && ${K}.state.ctx.scene`);
  await js(`${K}.keyboard.set(true), 1`); await wait(400);
  if (!(await js("document.querySelector('.hk-half.l').classList.contains('on')"))) fail("the real page: the keyboard did not come");
  // (H10) the hop read from the game itself: where Rock is on the picture (frame.roll, TCH_ROLL's argument, as the hints
  // read it). The flake H9 saw: this used to hash the picture's columns 80-160 before and 180 ms into the key, but the
  // camera puts Rock anywhere from about column 60 to 90 in the first seconds of the course, so a hop could happen
  // wholly outside the columns looked at (in the game a key hops Rock within 35 ms every time: scratch hop.mjs)
  const roll = () => js(`${K}.state.roll`);
  const x0 = (await peek(2)) & 0xffffff;
  let r0 = null;
  for (let i = 0; i < 20 && !(r0 = await roll()); i++) await wait(100);
  if (!r0) fail("the real page, the course: the game does not say where Rock is (frame.roll)");
  await shot("real-course-keys");
  const kc = centre(await keyR(7));
  await touch("touchStart", [kc]);
  let top = r0[1];
  for (let i = 0; i < 12; i++) { await wait(50); const q = await roll(); if (q) top = Math.min(top, q[1]); if (top < r0[1] - 3) break; }
  await shot("real-course-key-held");
  await wait(150);
  await touch("touchEnd", []); await wait(500);
  const x1 = (await peek(2)) & 0xffffff;
  console.log("     (the course: ctx " + ctx + ", Rock x " + x0 + " -> " + x1 + ", on the picture y " + r0[1] + " -> highest " + top + " with the key)");
  if (!(top < r0[1] - 3)) fail("the real page, the course: a key on the keyboard did not make Rock hop (his place on the picture did not rise)");
  ok("the real page, the course: the keyboard up, a key played on it moves Rock");
}

clearTimeout(timer); cleanup(); process.exit(0);
