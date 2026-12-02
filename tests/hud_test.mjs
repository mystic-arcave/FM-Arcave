// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's core (web/emu/hud.js, touch-hud-prompts.md H1) in a real browser: headless Chrome over its DevTools
// protocol, a page that mounts the panel alone (as tests/panel_test.mjs) and answers as the game would. It checks
//   (round 2, H9: knobs left and buttons right by default; a chip at rest is a called chip at its home, .hud-chip.called;
//   tests/hud_layout_test.mjs has the layouts, tips and OPACITY)
//   FULL SCREEN on a phone on its side (844 x 390, touch): the HUD comes, at rest only its two tabs; the tabs open the
//     rails; a chip presses its button for as long as it is held; dragged toward the middle it stays held (HELD) and a
//     tap lets it go; a knob strip turns its knob a detent every 9 px (up clockwise); a breathing light brings its chip
//     and takes it away; the context's offered buttons come on entering a screen and tuck away; a rail closes 4 s after
//     its last touch but never under a finger; a held chip and a turned knob at once; MORE shows all fourteen;
//   the three levels (AUTO, QUIET, HIDDEN), the settings sheet, the settings kept across a reload; EXIT FULL SCREEN;
//   nothing of the HUD outside FULL SCREEN, or with a mouse (there the old "peek" stays);
//   every control at least 44 px, nothing outside a (simulated) safe area; the upright layout.
//   node tests/hud_test.mjs               (after web/emu/build.sh; Chrome from $CHROME)
//   SHOTS=dir node tests/hud_test.mjs     also keeps pictures of each state at each window size there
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
const TYPES = { ".html": "text/html", ".js": "text/javascript" };
const server = createServer((q, r) => {
  const f = q.url.split("?")[0];
  if (f === "/") { r.writeHead(200, { "content-type": "text/html" }); r.end(PAGE); return; }
  if (!/^\/[\w.]+\.js$/.test(f)) { r.writeHead(404); r.end(); return; }
  try { const b = readFileSync("build/emu" + f); r.writeHead(200, { "content-type": TYPES[extname(f)] }); r.end(b); }
  catch { r.writeHead(404); r.end(); }
});
await new Promise((ok_) => server.listen(0, "127.0.0.1", ok_));
const url = `http://127.0.0.1:${server.address().port}/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-hud-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run",
  "--no-default-browser-check", "--disable-gpu", "--hide-scrollbars", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
const timer = setTimeout(() => fail("timed out"), 300000);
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
const H = "fm.hudObj()";
let shotN = 0;
failing = async () => { const r = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(process.env.SHOTS, "zz-fail.png"), Buffer.from(r.data, "base64"));
  console.error((await cdp("Runtime.evaluate", { expression: "(() => { const r = document.querySelector('.hud-rail.l'); return JSON.stringify([getComputedStyle(r).transform, getComputedStyle(r).width, r.getBoundingClientRect().left, r.getAnimations().map(a => a.playState + a.currentTime), document.visibilityState, document.timeline.currentTime]); })()", returnByValue: true })).result.value); };
async function shot(name) {
  if (!process.env.SHOTS) return;
  await wait(320);
  const r = await cdp("Page.captureScreenshot", { format: "png" });
  writeFileSync(join(process.env.SHOTS, `${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(r.data, "base64"));
}
// a context, as hud_ctx.js would describe the cave
const CAVE = { scene: "cave", id: "cave", modal: false, keys: 1, keysDrawn: false, oct: 0,
  buttons: { 7: { does: "SETTINGS", hold: "", prio: 2 }, 2: { does: "EFFECT", hold: "LATCH", prio: 1 }, 6: { does: "UPGRADES", prio: 1 },
    1: { does: "OCTAVE UP", prio: 1 }, 0: { does: "OCTAVE DOWN", prio: 1 }, 12: { does: "JUMP", prio: 1, drawn: true } },
  knobs: { 2: { does: "ROLL", prio: 2 }, 1: { does: "JUKEBOX SONG", prio: 1 } }, fx: null };
const COURSE = { ...CAVE, scene: "course", id: "course", buttons: { 8: { does: "LESSON", prio: 2 }, 7: { does: "SETTINGS", prio: 1 } } };

await view(844, 390);
await load();
await js("localStorage.clear(), 1");
await load();
async function goFull() { await js("fm.big(true), fm.full(true), 1"); await frame(); await js("document.querySelector('.fm1-fullnote')?.remove(), 1"); await frame(); }
await goFull();
if (!(await has(".hud", "on"))) fail("844 x 390, touch, FULL SCREEN: the HUD is not on");

// ---- at rest: two tabs, nothing else
{
  const vis = await js(`[...document.querySelectorAll(".hud-chip,.hud-knob,.hud-tool")].filter((n) => { const r = n.getBoundingClientRect(); return r.width && getComputedStyle(n.closest(".hud-rail") || n).visibility !== "hidden" && r.right > 0 && r.left < innerWidth; }).length`);
  if (vis) fail("at rest: " + vis + " controls show (want only the tabs)");
  if (!(await seen(".hud-tab.l i")) || !(await seen(".hud-tab.r i"))) fail("at rest: the tabs do not show");
  const t = await rect(".hud-tab.l i");
  if (t[2] > 8 || t[3] > 64) fail("at rest: the tab is " + t[2] + " x " + t[3] + ", not slim");
  const sr = await rect(".fm1-screen");
  if (sr[2] < 840 || sr[3] < 386) fail("844 x 390: the picture does not fill the window (" + sr + ")");
  ok("844 x 390 at rest: the picture fills the window, two slim tabs (" + t[2] + " x " + t[3] + "), no controls");
  await shot("844x390-rest");
}

// ---- the tabs open the rails; a tab on the open rail's handle closes it
await tap(".hud-tab.r");
if (!(await has(".hud-rail.r", "open"))) fail("a tap on the left tab did not open the left rail");
const gloChip = '.hud-rail.r .hud-chip[data-b="7"]';
if (!(await seen(gloChip))) fail("the left rail (no context yet) has no GLO");
const fallback = await js(`[...document.querySelectorAll(".hud-rail.r .hud-grid.two .hud-chip")].map((c) => +c.dataset.b)`);
if (fallback.join() !== "7,8,2,6,12,13") fail("the left rail with no context: " + fallback + " (want GLO HOME FX EDIT PLAY REC)");
if (!(await seen('.hud-rail.r .hud-oct .hud-chip[data-b="0"]')) || !(await seen('.hud-rail.r .hud-oct .hud-chip[data-b="1"]'))) fail("the left rail: no OCT- OCT+");
await shot("844x390-left-fallback");
await tap(".hud-tab.l");
if (!(await has(".hud-rail.l", "open"))) fail("a tap on the right tab did not open the right rail");
const nk = await js(`document.querySelectorAll(".hud-rail.l .hud-knob").length`);
if (nk !== 7) fail("the right rail with no context: " + nk + " knobs, not all seven");
await shot("844x390-right-fallback");
ok("the tabs open the rails: left GLO HOME FX EDIT PLAY REC and OCT- OCT+, right all seven knobs");

// ---- a chip held; a chip locked; a knob strip
{
  await clear();
  const c = centre(await rect(gloChip));
  await touch("touchStart", [c]); await wait(250);
  if (!((await btns()) >> 7 & 1)) fail("GLO's chip held: GLO is not down");
  await wait(300);
  if (!((await btns()) >> 7 & 1)) fail("GLO's chip held 550 ms: GLO let go early");
  await touch("touchEnd", []); await frame();
  if ((await btns()) >> 7 & 1) fail("GLO's chip let go: GLO still down");
  ok("a chip presses its button for as long as the finger is on it");
  // dragged toward the middle and let go: HELD
  const fx = centre(await rect('.hud-rail.r .hud-chip[data-b="2"]'));
  await touch("touchStart", [fx]);
  for (let i = 1; i <= 6; i++) { await touch("touchMove", [[fx[0] - i * 12, fx[1]]]); await wait(16); }   // (inward: the buttons are on the right)
  await touch("touchEnd", []); await frame();
  if (!((await btns()) >> 2 & 1)) fail("FX's chip dragged inward and let go: FX not held");
  if (!(await has('.hud-rail.r .hud-chip[data-b="2"]', "locked"))) fail("FX locked: its chip does not say so");
  const txt = await js(`document.querySelector('.hud-rail.r .hud-chip[data-b="2"] small').textContent`);
  if (txt !== "HELD") fail("FX locked: its chip says " + txt + ", not HELD");
  await shot("844x390-locked");
  await wait(700);
  if (!((await btns()) >> 2 & 1)) fail("FX locked: it let go by itself");
  // the rail closes: the locked chip waits at the edge
  await tap(".hud-rail.r .hud-handle");
  if (await has(".hud-rail.r", "open")) fail("a tap on the open rail's handle did not close it");
  if (!(await seen('.hud-chip.called[data-b="2"]'))) fail("FX locked, the rail closed: no FX chip at the edge");
  await shot("844x390-locked-rest");
  await tap('.hud-chip.called[data-b="2"]');
  await wait(300);
  if ((await btns()) >> 2 & 1) fail("a tap on the locked FX chip did not let it go");
  if (await seen('.hud-chip.called[data-b="2"]')) fail("FX let go: its chip stays at the edge");
  ok("a chip dragged inward stays held (HELD, pink), waits at the edge with the rail closed, and a tap lets it go");
  // a knob strip: up clockwise, a detent every 9 px
  await clear();
  const k = centre(await rect('.hud-rail.l .hud-knob[data-e="3"]'));
  await touch("touchStart", [k]);
  for (let i = 1; i <= 5; i++) { await touch("touchMove", [[k[0], k[1] - i * 9]]); await wait(16); }
  for (let i = 1; i <= 2; i++) { await touch("touchMove", [[k[0], k[1] - 45 + i * 9]]); await wait(16); }
  await touch("touchEnd", []); await frame();
  const n = await encs(3);
  if (n !== 3) fail("KNOB 2's strip: 45 px up and 18 down gave " + n + " detents, not 3");
  ok("a knob strip: 45 px up and 18 px down turn KNOB 2 by +5 and -2");
}

// ---- two fingers: a held chip and a turned knob
{
  await tap(".hud-tab.r"); await tap(".hud-tab.l");
  if (!(await has(".hud-rail.r", "open")) || !(await has(".hud-rail.l", "open"))) fail("both rails did not open together");
  await clear();
  const a = centre(await rect('.hud-rail.r .hud-chip[data-b="12"]')), k = centre(await rect('.hud-rail.l .hud-knob[data-e="2"]'));
  await touch("touchStart", [[...a, 0]]);
  await touch("touchStart", [[...a, 0], [...k, 1]]);
  for (let i = 1; i <= 4; i++) { await touch("touchMove", [[...a, 0], [k[0], k[1] - i * 9, 1]]); await wait(16); }
  const both = ((await btns()) >> 12 & 1) && (await encs(2)) === 4;
  await touch("touchEnd", [[k[0], k[1] - 36, 1]]); await touch("touchEnd", []); await frame();
  if (!both) fail("a held PLAY chip and KNOB 1 turned at once: PLAY " + ((await btns()) >> 12 & 1) + ", KNOB 1 " + (await encs(2)));
  if ((await btns()) >> 12 & 1) fail("both fingers up: PLAY still down");
  ok("two fingers at once: PLAY held on its chip while KNOB 1 turned 4 detents on its strip");
}

// ---- a rail closes 4 s after its last touch; never while a finger is on it
{
  await wait(4300);
  if ((await has(".hud-rail.r", "open")) || (await has(".hud-rail.l", "open"))) fail("the rails did not close 4 s after their last touch");
  await tap(".hud-tab.l");
  const k = centre(await rect('.hud-rail.l .hud-knob[data-e="4"]'));
  await touch("touchStart", [k]); await wait(4800);
  if (!(await has(".hud-rail.l", "open"))) fail("the right rail closed under a finger");
  await touch("touchEnd", []); await wait(4300);
  if (await has(".hud-rail.l", "open")) fail("the right rail did not close 4 s after the finger lifted");
  ok("a rail closes 4 s after its last touch, never while a finger is on it");
}

// ---- a light brings its chip and takes it away
{
  await js("fm.leds(0, 0, 0, 1 << 8), 1"); await wait(400);
  if (!(await seen('.hud-chip.called[data-b="8"]'))) fail("HOME's light breathing: no HOME chip came");
  if (!(await has('.hud-chip.called[data-b="8"]', "pulse"))) fail("HOME's chip does not breathe with its light");
  await shot("844x390-chip-breath");
  await js("fm.leds(0, 0, 0, 0), 1"); await wait(400);
  if (await seen('.hud-chip.called[data-b="8"]')) fail("HOME's light out: its chip stayed");
  await js("fm.leds(1 << 15, 0, 0, 0), 1"); await wait(400);
  if (!(await has('.hud-chip.called[data-b="12"]', "green"))) fail("PLAY breathing green: its chip is not green");
  await clear();
  await tap('.hud-chip.called[data-b="12"]', 120);
  if (!(await js("log.some((e) => e[0] === 'b' && e[1] >> 12 & 1)"))) fail("a tap on PLAY's chip at rest did not press PLAY");
  await js("fm.leds(0, 0, 0, 0), 1"); await wait(400);
  ok("a breathing light brings its chip (HOME, PLAY green), breathing; it presses; it goes when the light goes");
}

// ---- the game's context: chips offered on entering a screen, then tucked away; the rail as the context says
{
  await js(`${H}.ctx(${JSON.stringify(CAVE)}), 1`); await wait(400);
  if (!(await seen('.hud-chip.called[data-b="7"]'))) fail("the cave entered: GLO (offered) did not come");
  if ((await js(`document.querySelector('.hud-chip.called[data-b="7"] small').textContent`)) !== "SETTINGS") fail("GLO's chip does not say SETTINGS");
  if (await seen('.hud-chip.called[data-b="12"]')) fail("PLAY is drawn: its chip should not come");
  await shot("844x390-entry-chip");
  await wait(4300);
  if (await seen('.hud-chip.called[data-b="7"]')) fail("the entry chip did not tuck away after 4 s");
  await tap(".hud-tab.r");
  const here = await js(`[...document.querySelectorAll(".hud-rail.r .hud-grid.two .hud-chip")].map((c) => c.dataset.b + ":" + c.querySelector("small").textContent)`);
  if (here.join() !== "7:SETTINGS,2:EFFECT,6:UPGRADES,12:JUMP") fail("the cave's left rail: " + here);
  const oct = await js(`document.querySelector(".hud-rail.r .hud-octv").textContent`);
  if (oct !== "OCT0") fail("the cave's octave between OCT- and OCT+: " + oct);
  await shot("844x390-left-cave");
  await tap(".hud-rail.r .hud-more");
  const all = await js(`document.querySelectorAll(".hud-rail.r .hud-grid.all .hud-chip").length`);
  if (all !== 14) fail("MORE: " + all + " buttons, not fourteen");
  await shot("844x390-more");
  await tap(".hud-rail.r .hud-more");
  await tap(".hud-tab.l");
  const kn = await js(`[...document.querySelectorAll(".hud-rail.l .hud-knob")].map((k) => k.dataset.e + ":" + k.querySelector("b").textContent)`);
  if (kn.join() !== "2:ROLL,1:JUKEBOX SONG") fail("the cave's knobs: " + kn);
  await shot("844x390-right-cave");
  await tap(".hud-rail.l .hud-more");
  if ((await js(`document.querySelectorAll(".hud-rail.l .hud-knob").length`)) !== 7) fail("ALL KNOBS: not seven");
  await shot("844x390-allknobs");
  await tap(".hud-rail.l .hud-handle"); await tap(".hud-rail.r .hud-handle");
  ok("the cave's context: GLO offered for 4 s (SETTINGS), PLAY drawn so no chip; the rail GLO FX EDIT PLAY with what each does, OCT 0; MORE 14; knobs ROLL, JUKEBOX SONG; ALL KNOBS 7");
}

// ---- every control at least 44 px; nothing outside a safe area (simulated: 34 px at the sides, 12 at the bottom)
async function sizes(where) {
  const small = await js(`[...document.querySelectorAll(".hud-chip,.hud-knob,.hud-tool,.hud-more,.hud-opt,.hud-tab,.hud-handle")].filter((n) => {
    const r = n.getBoundingClientRect(); return r.width && r.height && getComputedStyle(n.closest(".hud-rail") || n).visibility !== "hidden" && Math.min(r.width, r.height) < 43.5;
  }).map((n) => n.className + " " + Math.round(n.getBoundingClientRect().width) + "x" + Math.round(n.getBoundingClientRect().height))`);
  if (small.length) fail(where + ": controls smaller than 44 px: " + small.join(", "));
}
async function safe(where) {
  await js(`document.querySelector(".hud").style.cssText = "--sal:34px;--sar:34px;--sat:0px;--sab:12px", 1`); await wait(300);
  const out = await js(`[...document.querySelectorAll(".hud-chip,.hud-knob,.hud-tool,.hud-more,.hud-tab i")].filter((n) => {
    const r = n.getBoundingClientRect(); if (!r.width || getComputedStyle(n.closest(".hud-rail") || n).visibility !== "hidden" === false) return false;
    return r.left < 34 - 0.5 || r.right > innerWidth - 34 + 0.5 || r.bottom > innerHeight - 12 + 0.5;
  }).map((n) => n.className + " @" + Math.round(n.getBoundingClientRect().left))`);
  await js(`document.querySelector(".hud").style.cssText = "", 1`);
  if (out.length) fail(where + ": outside the safe area: " + out.join(", "));
}
{
  await tap(".hud-tab.r"); await tap(".hud-tab.l"); await wait(250);
  await sizes("844 x 390, both rails");
  await safe("844 x 390, both rails");
  await tap(".hud-rail.r .hud-more"); await wait(150);
  await sizes("844 x 390, MORE"); await safe("844 x 390, MORE");
  await tap(".hud-rail.r .hud-more");
  ok("every control at least 44 px; with 34 px safe areas at the sides nothing is outside them");
}

// ---- the settings sheet, the levels, kept across a reload
{
  await tap('.hud-rail.r .hud-tool[data-tool="settings"]'); await wait(150);
  if (!(await has(".hud-sheet", "open"))) fail("the HUD tool did not open the settings");
  const rows = await js(`[...document.querySelectorAll(".hud-set .hud-setname")].map((n) => n.textContent).join()`);
  if (rows !== "HUD,HINTS,KEYBOARD,KNOBS,SIZE,OPACITY") fail("the settings: " + rows);
  await sizes("the settings sheet");
  await shot("844x390-settings");
  const prefs = [];
  await js(`${H}.on("pref", (p) => (window.prefsSeen = (window.prefsSeen || []).concat([p.key + "=" + p.value])))`);
  await tap('.hud-opt[data-key="level"][data-v="quiet"]');
  if ((await js(`document.querySelector(".hud").dataset.level`)) !== "quiet") fail("QUIET chosen: the HUD is not quiet");
  await tap('.hud-opt[data-key="hints"][data-v="off"]');
  await tap('.hud-opt[data-key="keyboard"][data-v="asked"]');
  if ((await js("(window.prefsSeen || []).join()")) !== "level=quiet,hints=off,keyboard=asked") fail("the settings announced: " + (await js("(window.prefsSeen || []).join()")));
  await tap(".hud-sheethead .hud-tool");
  if (await has(".hud-sheet", "open")) fail("DONE did not close the settings");
  await tap(".hud-rail.r .hud-handle"); await tap(".hud-rail.l .hud-handle");
  // QUIET: no entry chips, breathing lights still
  await js(`${H}.ctx(${JSON.stringify(COURSE)}), 1`); await wait(400);
  if (await seen('.hud-chip.called[data-b="8"]')) fail("QUIET: an entry chip came");
  await js("fm.leds(0, 0, 0, 1 << 8), 1"); await wait(400);
  if (!(await seen('.hud-chip.called[data-b="8"]'))) fail("QUIET: HOME breathing brought no chip");
  const qa = await js(`+getComputedStyle(document.querySelector(".hud-tab.r i")).backgroundColor.match(/[\\d.]+\\)$/)[0].slice(0, -1)`);
  if (!(qa < 0.2)) fail("QUIET: the tabs are not fainter (" + qa + ")");
  await shot("844x390-quiet");
  await js("fm.leds(0, 0, 0, 0), 1");
  // HIDDEN: nothing at rest, the note the first time; the edge still opens the rail
  await js(`${H}.setPref("level", "hidden"), 1`); await wait(300);
  if (await seen(".hud-tab.r i")) fail("HIDDEN: the tabs show");
  if (!(await has(".hud-note", "on")) || !/SWIPE IN FROM/.test(await js(`document.querySelector(".hud-note").textContent`))) fail("HIDDEN: no note on how to reach the controls");
  await shot("844x390-hidden-note");
  await js("fm.leds(0, 0, 0, 1 << 8), 1"); await wait(400);
  if (await seen('.hud-chip.called[data-b="8"]')) fail("HIDDEN: a breathing light brought a chip");
  await js("fm.leds(0, 0, 0, 0), 1");
  await touch("touchStart", [[3, 200]]);
  for (let i = 1; i <= 5; i++) { await touch("touchMove", [[3 + i * 10, 200]]); await wait(16); }
  await touch("touchEnd", []); await wait(250);
  if (!(await has(".hud-rail.l", "open"))) fail("HIDDEN: a drag in from the left edge did not open the rail");
  await tap(".hud-rail.l .hud-handle");
  ok("the settings: HUD HINTS KEYBOARD BUTTONS SIZE, each announced; QUIET fainter tabs, no entry chips, breathing chips still; HIDDEN nothing at rest, a note, the edge opens the rail");
  // kept across a reload
  await js(`${H}.setPref("knobs", "right"), ${H}.setPref("size", "l"), 1`);
  await load(); await goFull();
  const kept = await js(`[${H}.pref("level"), ${H}.pref("hints"), ${H}.pref("keyboard"), ${H}.pref("knobs"), ${H}.pref("size")].join()`);
  if (kept !== "hidden,off,asked,right,l") fail("after a reload the settings are " + kept);
  await tap(".hud-tab.l");
  if (!(await seen('.hud-rail.l .hud-chip[data-b="7"]'))) fail("KNOBS: RIGHT: the buttons are not on the left rail");
  await tap(".hud-tab.r");
  if (!(await seen('.hud-rail.r .hud-knob[data-e="2"]'))) fail("KNOBS: RIGHT: the knobs are not on the right rail");
  await sizes("BUTTONS: RIGHT, SIZE: L");
  await shot("844x390-swapped-L");
  await js(`${H}.setPref("knobs", "left"), ${H}.setPref("size", "m"), ${H}.setPref("level", "auto"), ${H}.setPref("hints", "on"), ${H}.setPref("keyboard", "offered"), 1`);
  await js(`${H}.rail("left", false), ${H}.rail("right", false), 1`);
  ok("the settings are kept across a reload; KNOBS: RIGHT puts the knobs right and the buttons left");
}

// ---- the modules' hooks: a tool, a zone, chipRect, used
{
  await js(`window.toolTaps = 0; window.kbTool = ${H}.tool("keyboard", '<rect x="3" y="7" width="18" height="10" rx="2"/>', () => window.toolTaps++); window.used = []; ${H}.on("used", (u) => used.push(u.what + u.id)), 1`);
  await tap(".hud-tab.r");
  if (!(await has(".hud-rail.r", "open"))) fail("the right tab did not open the rail: " + JSON.stringify(await js(`[${H}.railOpen("right"), document.querySelector(".hud-tab.r").className, document.elementFromPoint(22, 195)?.className, ${H}.state.active]`)));
  const order = await js(`[...document.querySelectorAll(".hud-rail.r .hud-tool")].map((t) => t.dataset.tool).filter((t) => ["keyboard", "settings", "exit"].includes(t)).join()`);   // (the real modules' own tools may be there too)
  if (order !== "keyboard,settings,exit") fail("the tools at the foot: " + order);
  await tap('.hud-rail.r .hud-tool[data-tool="keyboard"]');
  if ((await js("toolTaps")) !== 1) fail("a module's tool: its tap did not reach it");
  const cr = await js(`(() => { const r = ${H}.chipRect(7); return [r.left, r.top, r.width]; })()`);
  const gr = await rect('.hud-rail.r .hud-chip[data-b="7"]');
  if (Math.abs(cr[0] - gr[0]) > 1 || Math.abs(cr[1] - gr[1]) > 1) fail("chipRect(GLO) with the rail open is not GLO's chip");
  await tap('.hud-rail.r .hud-chip[data-b="7"]');
  if (!(await js("used.includes('btn7')"))) fail("GLO tapped: no 'used'");
  await js(`${H}.rail("right", false), 1`); await wait(250);
  const cr2 = await js(`(() => { const r = ${H}.chipRect(7); return [r.left, r.width]; })()`), tb = await rect(".hud-tab.r");
  if (Math.abs(cr2[0] - tb[0]) > 1) fail("chipRect(GLO), the rail closed: not the tab");
  const zones = await js(`["left", "right", "bl", "br", "over", "deck"].map((z) => !!${H}.zone(z)).join()`);
  if (zones !== "true,true,true,true,true,true") fail("zones: " + zones);
  await js(`window.kbTool.pulse(true), 1`);
  ok("the modules' hooks: a tool before the settings and EXIT, its tap; chipRect in the rail and at the tab; 'used'; the six zones");
}

// ---- other windows: pictures at rest, with a chip, each rail, MORE, the settings, HIDDEN
async function states(w, h) {
  await view(w, h); await wait(300);
  await js(`${H}.ctx(${JSON.stringify(CAVE)}), 1`); await wait(350);
  await shot(`${w}x${h}-entry`);
  await sizes(`${w} x ${h}, at rest`);
  await js(`${H}.ctx(${JSON.stringify(CAVE)}), fm.leds(0, 0, 0, 1 << 8), 1`); await wait(4300);
  await shot(`${w}x${h}-chip-breath`);
  await js("fm.leds(0, 0, 0, 0), 1"); await wait(300);
  await shot(`${w}x${h}-rest`);
  if (w > h) {
    await tap(".hud-tab.r"); await shot(`${w}x${h}-buttons`); await sizes(`${w} x ${h}, the buttons' side`);
    const over = await js(`(() => { const r = document.querySelector(".hud-rail.r").getBoundingClientRect(); return r.bottom <= innerHeight && r.top >= 0; })()`);
    if (!over) fail(`${w} x ${h}: the left rail goes off the window`);
    const clipped = await js(`(() => { const p = document.querySelector(".hud-rail.r .hud-pane"); return p.scrollHeight > p.clientHeight + 1; })()`);
    if (clipped) console.log(`note ${w} x ${h}: the left rail's buttons scroll`);
    await tap(".hud-rail.r .hud-more"); await shot(`${w}x${h}-more`); await sizes(`${w} x ${h}, MORE`);
    await tap(".hud-rail.r .hud-more");
    await tap(".hud-tab.l"); await shot(`${w}x${h}-knobs`); await sizes(`${w} x ${h}, the knobs' side`);
    await tap(".hud-rail.l .hud-more"); await shot(`${w}x${h}-allknobs`); await sizes(`${w} x ${h}, ALL KNOBS`);
    await tap(".hud-rail.l .hud-more");
    await tap('.hud-rail.r .hud-tool[data-tool="settings"]'); await shot(`${w}x${h}-settings`); await sizes(`${w} x ${h}, settings`);
    const fits = await js(`(() => { const r = document.querySelector(".hud-box").getBoundingClientRect(); return r.top >= 0 && r.bottom <= innerHeight; })()`);
    if (!fits) fail(`${w} x ${h}: the settings sheet goes off the window`);
    await tap(".hud-sheethead .hud-tool");
    await js(`${H}.rail("left", false), ${H}.rail("right", false), 1`);
    await js(`${H}.setPref("level", "hidden"), 1`); await shot(`${w}x${h}-hidden`); await js(`${H}.setPref("level", "auto"), 1`);
  } else {
    // upright: the controls under the square picture, no rails
    const sr = await rect(".fm1-screen"), rails = await rect(".hud-rails");
    if (sr[1] > 60) fail(`${w} x ${h}: the picture is not at the top (${sr[1]})`);
    if (rails[1] < sr[1] + sr[3] - 1) fail(`${w} x ${h}: the controls overlap the picture`);
    // (upright the buttons come first, in the left one of the two lists, the knobs after)
    if (!(await seen('.hud-rail.l .hud-chip[data-b="7"]')) || !(await seen('.hud-rail.r .hud-knob[data-e="2"]'))) fail(`${w} x ${h}: the buttons and knobs are not under the picture`);
    if (await seen(".hud-tab.l i")) fail(`${w} x ${h}: tabs upright`);
    await sizes(`${w} x ${h}, upright`);
    await clear();
    await tap('.hud-rail.l .hud-chip[data-b="7"]', 120);
    if (!(await js("log.some((e) => e[0] === 'b' && e[1] >> 7 & 1)"))) fail(`${w} x ${h}: GLO under the picture does not press`);
    await shot(`${w}x${h}-upright`);
    await tap(".hud-rail.l .hud-more"); await shot(`${w}x${h}-upright-more`); await tap(".hud-rail.l .hud-more");
  }
}
for (const [w, h] of [[844, 390], [932, 430], [667, 375], [1180, 820], [390, 844]]) {
  await states(w, h);
  ok(`${w} x ${h}: every state fits, every control at least 44 px` + (w < h ? "; upright, the buttons and knobs under the square picture" : ""));
}
await view(844, 390);

// ---- EXIT FULL SCREEN; nothing outside FULL SCREEN
{
  await tap(".hud-tab.r");
  await tap('.hud-rail.r .hud-tool[data-tool="exit"]');
  if (await js("document.getElementById('fm').classList.contains('full')")) fail("EXIT FULL SCREEN did not leave");
  if (await has(".hud", "on")) fail("FULL SCREEN left: the HUD stays");
  if (!(await js("document.getElementById('fm').classList.contains('big')"))) fail("EXIT FULL SCREEN: not back on the big screen");
  await js("fm.big(false), 1"); await frame();
  if (await has(".hud", "on")) fail("outside BIG SCREEN: the HUD shows");
  ok("EXIT FULL SCREEN leaves to the big screen; no HUD outside FULL SCREEN");
}

// ---- a mouse on a computer: no HUD, the old peek
{
  await cdp("Target.closeTarget", { targetId: P.id }).catch(() => {});
  P = await openPage();
  await view(1280, 800, false);
  await load();
  if (await js("matchMedia('(pointer: coarse)').matches")) console.log("note: this Chrome says pointer: coarse without touch");
  await goFull();
  if (await has(".hud", "on")) fail("a computer with a mouse, FULL SCREEN: the HUD came");
  const sr = await rect(".fm1-screen");
  await cdp("Input.dispatchMouseEvent", { type: "mousePressed", x: sr[0] + 40, y: sr[1] + 40, button: "left", buttons: 1, clickCount: 1 });
  const id = await js("log.filter((e) => e[0] === 't').at(-1)[1]");
  await js(`fm.touchHit(${id}, 0), 1`); await wait(800);
  await cdp("Input.dispatchMouseEvent", { type: "mouseReleased", x: sr[0] + 40, y: sr[1] + 40, button: "left", buttons: 0, clickCount: 1 });
  if (!(await js("document.getElementById('fm').classList.contains('peek')"))) fail("a computer with a mouse: the mouse held on nothing did not bring the controls (peek)");
  ok("a computer with a mouse: FULL SCREEN has no HUD, the mouse held on nothing still brings the controls back");
}
clearTimeout(timer);
cleanup();
console.log("hud: all passed");
process.exit(0);
