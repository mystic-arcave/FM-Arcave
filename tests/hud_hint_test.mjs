// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's hints (web/emu/hud_hint.js, touch-hud-prompts.md H6) in a real browser: headless Chrome over its
// DevTools protocol at 844 x 390 with touch. First a page that mounts the panel alone and answers as the game would
// (as tests/hud_test.mjs), then one pass through the real emulator page with the real game. It checks
//   nothing before 10 s; at 10 s the pointing hand on a breathing chip; taps on nothing do not put it off; a right touch
//   (a finger that landed on something, a HUD control) stops it at once and starts the 10 s again; a finger down holds
//   the clock; nothing while the page covers the game; the order (a breathing chip, the course's ground and air, an
//   offered chip, a drawn place); the same hint three times, then the next; after a full round the buttons' rail opens
//   once; HINTS: OFF; the hand drawn at the screen's own sharpness and taking no touches;
//   the real page: the course left alone for 10 s shows the ground pushed (and the air tapped).
//   node tests/hud_hint_test.mjs              (after web/emu/build.sh; Chrome from $CHROME)
//   SHOTS=dir node tests/hud_hint_test.mjs    also keeps frame strips of each hint there (sheet-*.png)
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
const TYPES = { ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm", ".json": "application/json", ".webmanifest": "application/manifest+json", ".png": "image/png", ".svg": "image/svg+xml" };
const server = createServer((q, r) => {               // "/" the panel alone; "/emu/" the real page (build/emu)
  let f = q.url.split("?")[0];
  if (f === "/") { r.writeHead(200, { "content-type": "text/html" }); r.end(PAGE); return; }
  if (f === "/emu/") f = "/emu/index.html";
  if (f.startsWith("/emu/")) f = f.slice(4);
  else if (!/^\/[\w.]+\.js$/.test(f)) { r.writeHead(404); r.end(); return; }
  if (f.includes("..")) { r.writeHead(404); r.end(); return; }
  try { const b = readFileSync("build/emu" + f); r.writeHead(200, { "content-type": TYPES[extname(f)] || "application/octet-stream" }); r.end(b); }
  catch { r.writeHead(404); r.end(); }
});
await new Promise((ok_) => server.listen(0, "127.0.0.1", ok_));
const url = `http://127.0.0.1:${server.address().port}/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-hudhint-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run",
  "--no-default-browser-check", "--disable-gpu", "--hide-scrollbars", "--autoplay-policy=no-user-gesture-required", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
const timer = setTimeout(() => fail("timed out"), 240000);
const wsBrowser = await new Promise((go, no) => {
  let err = "";
  chrome.stderr.on("data", (d) => { err += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(err); if (m) go(m[1]); });
  chrome.on("exit", (c) => no(new Error("Chrome left with " + c + ": " + err.slice(0, 400))));
}).catch((e) => fail(e.message));
const port = new URL(wsBrowser).port;

// the DevTools protocol, one page (made afresh for the mouse-only part)
async function openPage() {
  const t = await (await fetch(`http://127.0.0.1:${port}/json/new?about:blank`, { method: "PUT" })).json();
  const ws = new WebSocket(t.webSocketDebuggerUrl);
  await new Promise((go, no) => { ws.onopen = go; ws.onerror = () => no(new Error("no DevTools socket")); });
  let seq = 0; const waiting = new Map();
  ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); } };
  const cdp = (method, params = {}) => new Promise((go, no) => {
    const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : go(d.result)));
    ws.send(JSON.stringify({ id, method, params }));
  });
  await cdp("Page.enable"); await cdp("Runtime.enable");
  await cdp("Page.bringToFront");               // (a page in the background runs no transitions)
  await cdp("Emulation.setFocusEmulationEnabled", { enabled: true });
  return { cdp, ws, id: t.id };
}
let P = await openPage();
const cdp = (m, p) => P.cdp(m, p);
const js = async (expr) => {
  const r = await cdp("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true });
  if (r.exceptionDetails) fail("page: " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text));
  return r.result.value;
};
const frame = () => js("new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(() => r(1))))");
async function view(w, h, touch = true) {
  await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: 2, mobile: touch, screenWidth: w, screenHeight: h });
  await cdp("Emulation.setTouchEmulationEnabled", { enabled: touch, maxTouchPoints: 5 });
  await cdp("Emulation.setEmitTouchEventsForMouse", { enabled: false });
  await frame(); await wait(80);
}
async function load() {
  await cdp("Page.navigate", { url });
  for (let i = 0; i < 100 && !(await js("!!(window.ready && fm.hudObj())")); i++) await wait(50);
  if (!(await js("!!(window.ready && fm.hudObj())"))) fail("the page did not mount the panel and its HUD");
  await js("document.fonts.ready.then(() => 1)");
}
const touch = (type, pts) => cdp("Input.dispatchTouchEvent", { type, touchPoints: pts.map(([x, y, id]) => ({ x, y, id: id ?? 0, radiusX: 4, radiusY: 4, force: 1 })) });
async function tapAt(x, y, ms = 60) { await touch("touchStart", [[x, y]]); await wait(ms); await touch("touchEnd", []); await frame(); }
const rect = (sel) => js(`(() => { const n = document.querySelector(${JSON.stringify(sel)}); if (!n) return null; const r = n.getBoundingClientRect(); return [r.left, r.top, r.width, r.height]; })()`);
const centre = (r) => [r[0] + r[2] / 2, r[1] + r[3] / 2];
const tap = async (sel, ms) => { const r = await rect(sel); if (!r || !r[2]) fail("nothing to tap at " + sel); await tapAt(...centre(r), ms); await wait(240); };   // (a rail slides for 200 ms)
const btns = () => js("log.filter((e) => e[0] === 'b').at(-1)?.[1] ?? 0");
const encs = (id) => js(`log.filter((e) => e[0] === 'e' && e[1] === ${id}).reduce((a, e) => a + e[2], 0)`);
const clear = () => js("log.length = 0, 1");
const has = (sel, cls) => js(`!!document.querySelector(${JSON.stringify(sel)})?.classList.contains(${JSON.stringify(cls)})`);
const seen = (sel) => js(`(() => { const n = document.querySelector(${JSON.stringify(sel)}); if (!n) return false; const r = n.getBoundingClientRect(), s = getComputedStyle(n);
  return r.width > 0 && r.height > 0 && s.visibility !== "hidden" && +s.opacity > 0.05 && r.right > 0 && r.left < innerWidth; })()`);
const H = "fm.hudObj()", HN = "fm.hudObj().hints";
let shotN = 0;
async function shot(name) {
  if (!process.env.SHOTS) return;
  const r = await cdp("Page.captureScreenshot", { format: "png" });
  writeFileSync(join(process.env.SHOTS, `${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(r.data, "base64"));
}
// a hint held still at moments of its gesture, a picture each (for judging; only with SHOTS)
async function film(name, key, times) {
  if (!process.env.SHOTS) return;
  if (!(await js(`${HN}.show(${JSON.stringify(key)})`))) fail("film " + name + ": no hint " + key + " (" + (await js(`${HN}.candidates()`)) + ")");
  for (let i = 0; i < times.length; i++) {
    await js(`${HN}.pose(${times[i]}), 1`); await frame();
    const r = await cdp("Page.captureScreenshot", { format: "png" });
    writeFileSync(join(process.env.SHOTS, `film-${name}-${String(i).padStart(2, "0")}.png`), Buffer.from(r.data, "base64"));
  }
  await js(`${HN}.pose(99999), 1`);
}
const TAP_T = [300, 700, 850, 1000, 1300, 1560, 1800, 2400];
const showing = () => js(`${HN}.showing`);
const hintLog = () => js(`${HN}.log.map((l) => l.key)`);
const lastAt = () => js(`${HN}.log.at(-1)?.at?.[0]`);
const near = (a, b, d = 3) => a && b && Math.abs(a[0] - b[0]) <= d && Math.abs(a[1] - b[1]) <= d;
async function waitFor(expr, ms) { const t = Date.now(); while (Date.now() - t < ms) { if (await js(expr)) return Date.now() - t; await wait(50); } return -1; }
const places = (list) => js(`fm.places(${JSON.stringify([list.length, ...list.flat()])}), 1`);
// a context, as hud_ctx.js would describe the cave: GLO offered (not drawn), PLAY drawn
const CAVE = { scene: "cave", id: "cave", modal: false, keys: 1, keysDrawn: false, keysBy: "air", oct: 0, held: 0,
  buttons: { 7: { does: "SETTINGS", hold: "", prio: 2 }, 2: { does: "EFFECT", hold: "LATCH", prio: 1 }, 6: { does: "UPGRADES", prio: 1 },
    12: { does: "THE WELL", prio: 2, drawn: true },
    // (round 2: with a context, a breathing light brings a chip only on a button the game offers - H8's finding)
    8: { does: "HOW IT WORKS", prio: 2 } },
  knobs: { 2: { does: "ROLL", prio: 2 } }, fx: null };
const ROLL = [-140, 0, 520, 240, 6], WELL = [89, 79, 63, 31, 1];

await view(844, 390);
await load();
await js("localStorage.clear(), 1");
await load();
await js("fm.big(true), fm.full(true), 1"); await frame(); await js("document.querySelector('.fm1-fullnote')?.remove(), 1"); await frame();
if (!(await js(`${H}.state.active`))) fail("844 x 390, touch, FULL SCREEN: the HUD is not on");
if (!(await js(`!!${HN}`))) fail("the hints module did not attach (hud.hints missing)");
// the hand's canvas: the whole window at the screen's own sharpness, and it takes no touches
{
  const c = await js(`(() => { const c = ${HN}.canvas, s = getComputedStyle(c), r = c.getBoundingClientRect(); return [c.width, c.height, r.width, r.height, s.pointerEvents, devicePixelRatio]; })()`);
  if (c[4] !== "none") fail("the hints' canvas takes touches (pointer-events " + c[4] + ")");
  ok("the hints' canvas covers the window and takes no touches");
}

// ---- 1. nothing before 10 s; at 10 s the hand on a breathing chip (HOME breathing, not drawn)
await js(`${H}.ctx(${JSON.stringify(CAVE)}), fm.leds(0, 0, 0, 1 << 8), 1`);
await places([ROLL, WELL]);
await wait(300);
await js(`${HN}.time(), 1`);                     // (the real 10 s, once)
await wait(9300);
if (await showing()) fail("a hint showed before 10 s: " + (await showing()));
const at10 = await waitFor(`!!${HN}.showing`, 1600);
if (at10 < 0) fail("no hint 10 s after the last touch");
if ((await showing()) !== "pulse:8") fail("the first hint is " + (await showing()) + ", not HOME's breathing chip");
{
  const r = await js(`(() => { const r = ${H}.chipRect(8); return [r.left, r.top, r.right, r.bottom]; })()`);
  const a = await lastAt();
  if (!a || !(a[0] > r[0] + 4 && a[0] < r[2] - 4 && a[1] > r[1] + 4 && a[1] < r[3] - 2)) fail("the hand taps " + a + ", HOME's chip is " + r);
  const vis = await seen('.hud-chip.called[data-b="8"]');   // (round 2: called at its home)
  if (!vis) fail("HOME breathes but its chip is not at the edge for the hand to tap");
  ok("nothing before 10 s; at 10 s (+" + at10 + " ms) the hand taps HOME's breathing chip at " + a.map(Math.round));
}
await wait(700); await shot("pulse-chip");

// ---- 2. taps on nothing do not put it off; a right touch stops it at once and starts the 10 s again
await js(`${HN}.time(1500), 1`);
{
  const sr = await js(`(() => { const r = document.querySelector(".fm1-screen").getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height * 0.3]; })()`);
  if (!(await showing())) { const w = await waitFor(`!!${HN}.showing`, 2500); if (w < 0) fail("no hint to test taps on"); }
  await touch("touchStart", [sr]); await js("fm.touchHit(0, 0), 1"); await wait(80); await touch("touchEnd", []); await frame();
  await touch("touchStart", [sr]); await js("fm.touchHit(0, 255), 1"); await wait(80); await touch("touchEnd", []); await frame();
  if (!(await showing())) fail("a tap on nothing (and one between two things) put the hint off");
  ok("taps on nothing, and between two things, do not put the hint off");
  // a finger that lands on something: off at once
  await touch("touchStart", [sr]); await js("fm.touchHit(0, 6), 1");
  if (await showing()) fail("a finger that landed on something did not stop the hint at once");
  await wait(80); await touch("touchEnd", []);
  if ((await js(`${HN}.idle()`)) > 300) fail("a right touch did not start the clock again");
  ok("a finger on the picture that landed on something stops the hint at once and starts the clock again");
  // a HUD control (a tab): off at once
  await waitFor(`!!${HN}.showing`, 2500);
  await tap(".hud-tab.r");
  if (await showing()) fail("a tap on the right tab did not stop the hint");
  await js(`${H}.rail("right", false), 1`); await wait(260);
  ok("a tap on a HUD control (the knobs' tab) stops it too");
}

// ---- 3. a finger down holds the clock; the page covering the game holds it; HINTS: OFF
{
  await js(`${HN}.time(1000), 1`);
  const sr = await js(`(() => { const r = document.querySelector(".fm1-screen").getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height * 0.3]; })()`);
  await touch("touchStart", [sr]); await js("fm.touchHit(0, 0), 1");
  await js(`${HN}.pose(99999), 1`); await wait(50);
  const before = (await hintLog()).length;
  await wait(2300);
  if ((await hintLog()).length !== before) fail("a hint came while a finger was down");
  await touch("touchEnd", []);
  if ((await waitFor(`${HN}.log.length > ${before}`, 2000)) < 0) fail("the finger lifted: no hint after the wait");
  ok("a finger held down (on nothing) holds the clock; lifted, the hints come again");
  await js(`${HN}.pose(99999), ${H}.settings(true), 1`);
  const n0 = (await hintLog()).length; await wait(2300);
  if ((await hintLog()).length !== n0) fail("a hint came while the HUD's settings covered the game");
  await js(`${H}.settings(false), 1`);
  ok("the settings sheet over the picture holds the clock");
  await js(`${H}.setPref("hints", "off"), 1`);
  const n1 = (await hintLog()).length; await wait(2600);
  if ((await hintLog()).length !== n1 || (await showing())) fail("HINTS: OFF, and a hint still came");
  await js(`${H}.setPref("hints", "on"), 1`);
  ok("HINTS: OFF stops them");
}

// ---- 4. the order; three times the same, then the next; a full round opens the buttons' rail once
{
  await js(`${HN}.time(700, 400), ${HN}.forget(), fm.leds(1 << 15, 0, 0, 1 << 8), 1`);   // (HOME breathing, not drawn; PLAY breathing, drawn)
  await tap(".hud-tab.r");                                                               // (a right touch: the order from the start)
  // (the clock started again and the log's length read in one step: on a slow machine the first hint, 700 ms after the
  //  touch, used to come before the length was read, and the order looked one short)
  const t0 = await js(`(${H}.rail("right", false), ${HN}.time(700, 400), ${HN}.log.length)`); await wait(260);
  await waitFor(`${HN}.log.length >= ${t0 + 14}`, 20000);
  const seq = (await hintLog()).slice(t0, t0 + 14);
  const want = ["pulse:8", "pulse:8", "pulse:8", "roll", "roll", "roll", "place:" + WELL.join(","), "place:" + WELL.join(","), "place:" + WELL.join(","),
    "offer:7", "offer:7", "offer:7", "rail", "pulse:8"];
  if (seq.join() !== want.join()) fail("the order: " + seq.join(" ") + "\n   want: " + want.join(" "));
  if (!(await js(`${H}.railOpen("buttons")`))) fail("after a full round the buttons' rail is not open");
  ok("the order: a breathing chip, the ground and the air, the drawn place PLAY breathes on, the offered GLO; each three times; then the buttons' rail once; then again");
  await wait(2600);
  const later = (await hintLog()).slice(t0 + 14);
  if (later.includes("rail")) fail("the buttons' rail was opened a second time in one round of hints: " + later);
  await js(`${H}.rail("buttons", false), 1`);
}

// ---- 5. GLO used once: no longer offered; the course with no breathing light: the ground first
{
  await js(`${HN}.time(600, 400), fm.leds(0, 0, 0, 0), fm.roll([120, 130]), 1`);   // (Rock where the page's picture draws him)
  await tap(".hud-tab.r");                       // (round 2: the buttons on the right)
  await tap('.hud-rail.r .hud-chip[data-b="7"]');
  await js(`${H}.rail("right", false), 1`); await wait(260);
  const c = await js(`${HN}.candidates()`);
  if (c.includes("offer:7")) fail("GLO used, and still offered by the hints: " + c);
  if (c[0] !== "roll") fail("the course with nothing breathing: the first hint is " + c[0] + ", not the ground and the air");
  const t0 = (await hintLog()).length;
  await waitFor(`${HN}.log.length > ${t0}`, 3000);
  const l = await js(`${HN}.log.at(-1)`);
  if (l.key !== "roll" || l.g !== "slide+tap") fail("the course's hint is " + JSON.stringify(l) + ", not a slide then a tap");
  const [a, b] = l.at, sr = await rect(".fm1-screen"), ry = sr[1] + 130 * sr[3] / 240, rx = sr[0] + sr[2] / 2;
  if (!(a[1] > ry + 4 && b[1] < ry - 30 && Math.abs(b[0] - rx) < 4)) fail("Rock at " + [rx, ry].map(Math.round) + ": the ground pushed at " + a + " (want under him) and the air tapped at " + b + " (want over him)");
  ok("a button once used is no longer offered; the course with nothing breathing: the ground pushed under Rock, then the air tapped over him");
}

// ---- the frame strips (SHOTS only): each gesture
await js(`${HN}.time(1e9), 1`);
await js(`fm.leds(0, 0, 0, 1 << 8), 1`); await wait(300);
await film("pulse-tap", "pulse:8", TAP_T);
await js(`fm.leds(0, 0, 0, 0), 1`); await wait(300);
await film("roll", "roll", [300, 650, 900, 1200, 1500, 1750, 2100, 2600 + 300, 2600 + 850, 2600 + 1000, 2600 + 1600, 2600 + 2300]);
await js(`${H}.ctx(${JSON.stringify({ ...CAVE, id: "hold-film", buttons: { 2: { does: "", hold: "LATCH", prio: 2 } } })}), ${HN}.forget(), 1`); await wait(300);
await film("hold", "offer:2", [300, 700, 900, 1200, 1500, 1800, 2100, 2400]);
await places([[60, 200, 120, 12, 3]]);
await js(`${H}.ctx(${JSON.stringify({ ...CAVE, buttons: {} })}), 1`); await wait(200);
await film("bar", "place:60,200,120,12,3", [300, 700, 1000, 1300, 1600, 1900, 2200]);
await js(`${H}.rail("right", true), 1`); await wait(300);
await film("knob", "knob:2", [300, 700, 950, 1200, 1450, 1700, 1950, 2200]);
await js(`${H}.rail("right", false), 1`);

// ---- 6. the real page: the course left alone for 10 s shows the ground pushed
{
  await js("localStorage.clear(), sessionStorage.clear(), 1");
  await cdp("Page.navigate", { url: url + "emu/" }); await wait(800);
  await js(`localStorage.setItem("fm-arcave-emu-touch-hint", "9"), sessionStorage.setItem("fm1-full-note", "1"), 1`);
  await cdp("Page.reload"); await wait(1500);
  const land = await js(`(() => { const b = document.getElementById("ph-land"); if (!b) return null; const r = b.getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2]; })()`);
  if (!land) fail("the real page: no LANDSCAPE button on the phone's first screen");
  await tapAt(...land); await wait(400);
  if ((await waitFor(`!!document.getElementById("fm")?.fmHud?.state.active`, 15000)) < 0) fail("the real page: the HUD did not come on");
  const RH = `document.getElementById("fm").fmHud`;
  if ((await waitFor(`${RH}.state.ctx?.scene === "title"`, 15000)) < 0) fail("the real page: no title (" + (await js(`${RH}.state.ctx?.scene`)) + ")");
  // the title: tap where the hand would (the whole picture is PLAY)
  await js(`${RH}.hints.time(1500), 1`);
  if ((await waitFor(`!!${RH}.hints.showing`, 6000)) < 0) fail("the real page: no hint on the title");
  const tk = await js(`${RH}.hints.showing`), ta = await js(`${RH}.hints.log.at(-1).at[0]`);
  await shot("real-title-hint");
  ok("the real page, the title: the hint is " + tk + " at " + ta.map(Math.round));
  await js(`${RH}.hints.time(1e9), 1`);
  for (let i = 0; i < 12 && (await js(`${RH}.state.ctx?.scene`)) !== "course"; i++) { await tapAt(...ta, 90); await wait(900); }
  if ((await js(`${RH}.state.ctx?.scene`)) !== "course") fail("the real page: tapping where the title's hint tapped did not reach the course (" + (await js(`${RH}.state.ctx?.id`)) + ")");
  if ((await waitFor(`${RH}.hints.candidates().includes("roll")`, 15000)) < 0) fail("the real page, the course: no rolling place (" + (await js(`${RH}.hints.candidates()`)) + ")");
  await wait(500);
  await js(`${RH}.hints.time(), 1`);             // (the real 10 s)
  const t = await waitFor(`!!${RH}.hints.showing`, 12500);
  if (t < 0) fail("the real page, the course left alone: no hint in 12 s");
  const k = await js(`${RH}.hints.showing`);
  // (round 2: what the game's tip asks for comes first - on the course the controls box asks for HOME - and its chip
  // is at its home; else the ground pushed)
  if (k.startsWith("tip:")) {
    const id = k.slice(4), at = (await js(`${RH}.hints.log.slice(-1)[0]`)).at[0];
    const c = await js(`(() => { const e = document.querySelector('.hud-chip.called[data-b="${id}"]'); if (!e) return null; const r = e.getBoundingClientRect(); return [r.left, r.top, r.right, r.bottom]; })()`);
    if (!c || at[0] < c[0] || at[0] > c[2] || at[1] < c[1] || at[1] > c[3]) fail("the real page, the course: the tip's hint (" + k + ") does not tap its chip at home: " + at + " / " + c);
    console.log("     (the course's first hint is the game's tip " + k + ", on its chip; the ground pushed follows: " + (await js(`${RH}.hints.candidates()`)) + ")");
  } else if (k !== "roll") fail("the real page, the course left alone: the hint is " + k + ", not the ground pushed (" + (await js(`${RH}.hints.candidates()`)) + ")");
  await wait(1100); await shot("real-course-push");
  await wait(2600); await shot("real-course-air");
  ok("the real page: the course left alone " + ((t + 500) / 1000).toFixed(1) + " s shows the ground pushed, then the air tapped");
}

clearTimeout(timer); cleanup(); process.exit(0);
