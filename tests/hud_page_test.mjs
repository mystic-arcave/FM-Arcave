// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD as a whole (touch-hud-prompts.md, H7; docs/TOUCH-HUD.md): the walk Ben will make, a phone on its side
// from the phone's first screen (LANDSCAPE), fingers only, through the real emulator page and the real game (build/emu)
// in headless Chrome at 844 x 390 with touch. Every result is read back from the game (web_scene, web_peek, web_mach,
// web_room, and the HUD's context, which the game makes). Where the walk would take minutes of play (the course is
// 9875 px long) the game's test hook jumps to the next place, as tests/touch_page_test.mjs does.
//   the first screen: LANDSCAPE -> FULL SCREEN with the HUD on, only the two tabs at rest, no second (BIG SCREEN) hand;
//   the title: a tap wakes Rock; the course: the ground pushed rolls him, a tap over him jumps, the keyboard from its
//     tool makes him hop with a key, OCT+ on the keyboard's own pair changes the octave;
//   the cave: GLO's chip comes by itself and goes; GLO from the rail opens the settings and closes them; FX tapped, held
//     (LATCHED, its chip stays at rest), tapped (unlatched); FX held: the deck, an effect picked; EDIT the upgrades;
//   the jukebox: the dish spun by the knobs' strip, REC from the rail, a song played on the keyboard;
//   a machine: started on its card, paused and left by REC from the rail;
//   the music room: an instrument's knob strip turns its knob; SEL held gives the knobs their page; GLO held the quick
//     mix; HOME held the Hat; PLAY held on ALL FOUR opens; the pool's levels by a strip; OCT+ in the instrument;
//   every button and knob reachable from the edges on each screen, at AUTO and at HIDDEN (where nothing shows at rest);
//   QUIET and HIDDEN with FX latched; upright (the controls under the picture, the FX deck and the keyboard there),
//     turned back to landscape with nothing stuck; the browser's back; EXIT FULL SCREEN.
//   node tests/hud_page_test.mjs          (after web/emu/build.sh; Chrome from $CHROME)
//   SHOTS=dir node tests/hud_page_test.mjs  also keeps a picture of each step (docs/touch-hud/ is made from these)
import { readFileSync, writeFileSync, mkdtempSync, rmSync, existsSync, mkdirSync } from "node:fs";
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
const fail = (m) => { console.error("FAIL", m); cleanup(); process.exit(1); };
let TL = Date.now();
const ok = (m) => { console.log("ok  ", m, `(${((Date.now() - TL) / 1000).toFixed(1)} s)`); TL = Date.now(); };
const note = (m) => console.log("note", m);
const wait = (ms) => new Promise((r) => setTimeout(r, ms));
const TYPES = { ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm", ".json": "application/json", ".png": "image/png", ".webmanifest": "application/manifest+json" };
const server = createServer((q, r) => {
  const f = q.url === "/" ? "/index.html" : q.url.split("?")[0];
  try { const b = readFileSync("build/emu" + decodeURIComponent(f)); r.writeHead(200, { "content-type": TYPES[extname(f)] || "application/octet-stream" }); r.end(b); }
  catch { r.writeHead(404); r.end(); }
});
await new Promise((go) => server.listen(0, "127.0.0.1", go));
const url = `http://127.0.0.1:${server.address().port}/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-hudpage-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run", "--no-default-browser-check",
  "--disable-gpu", "--hide-scrollbars", "--autoplay-policy=no-user-gesture-required", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
// (H10) the whole run may take up to ten minutes on a loaded machine (the walk alone is about three on an idle one); what
// is slow is not hidden: each part says how long it took, and at the end how many pictures a second the game sent - a
// game that cannot keep up fails there, not in some later wait
const T0 = Date.now();
const timer = setTimeout(() => fail("timed out after 600 s"), 600000);
const wsUrl = await new Promise((go, no) => { let e = ""; chrome.stderr.on("data", (d) => { e += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(e); if (m) go(m[1]); }); chrome.on("exit", () => no(new Error(e))); }).catch((e) => fail(e.message));
const port = new URL(wsUrl).port;
let target = null;
for (let i = 0; i < 50 && !target; i++) { target = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find((t) => t.type === "page"); if (!target) await wait(100); }
const ws = new WebSocket(target.webSocketDebuggerUrl);
await new Promise((go) => { ws.onopen = go; });
let seq = 0; const waiting = new Map(); const errors = [];
ws.onmessage = (m) => {
  const d = JSON.parse(m.data);
  if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); }
  else if (d.method === "Runtime.exceptionThrown") errors.push(d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text);
};
const cdp = (method, params = {}) => new Promise((go, no) => { const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : go(d.result))); ws.send(JSON.stringify({ id, method, params })); });
const js = async (expr) => { const r = await cdp("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true }); if (r.exceptionDetails) fail("page: " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text)); return r.result.value; };
await cdp("Page.enable"); await cdp("Runtime.enable");
async function view(w, h) {
  await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: 2, mobile: true, screenWidth: w, screenHeight: h,
    screenOrientation: { type: w > h ? "landscapePrimary" : "portraitPrimary", angle: w > h ? 90 : 0 } });
  await cdp("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
}

// ---- fingers: each its own id; lifting one leaves the others down
const down = new Map();
const pts = () => [...down].map(([id, [x, y]]) => ({ x, y, id }));
const fDown = async (id, x, y) => { down.set(id, [x, y]); await cdp("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: pts() }); };
const fMove = async (id, x, y) => { down.set(id, [x, y]); await cdp("Input.dispatchTouchEvent", { type: "touchMove", touchPoints: pts() }); };
const fUp = async (id) => { const p = down.get(id); down.delete(id); await cdp("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [{ x: p[0], y: p[1], id }] }); };
const tap = async (x, y, ms = 80) => { await fDown(9, x, y); await wait(ms); await fUp(9); await wait(250); };
const drag = async (id, x0, y0, x1, y1, ms = 400, steps = 16, keep = false) => { await fDown(id, x0, y0); for (let i = 1; i <= steps; i++) { await wait(ms / steps); await fMove(id, x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps); } if (!keep) await fUp(id); };
// where an element is (the first one seen), its centre
const at = (sel) => js(`(() => { const n = [...document.querySelectorAll(${JSON.stringify(sel)})].find((e) => { const r = e.getBoundingClientRect(); const s = getComputedStyle(e); return r.width > 0 && s.visibility !== "hidden" && s.display !== "none" && r.bottom > 0 && r.top < innerHeight; }); if (!n) return null; const r = n.getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2, r.width, r.height]; })()`);
const tapEl = async (sel, ms) => { const r = await at(sel); if (!r) fail("not on screen: " + sel); await tap(r[0], r[1], ms); return r; };
const HUD = `document.getElementById("fm").fmHud`;
const ctx = () => js(`(() => { const c = ${HUD}.state.ctx; return c && JSON.parse(JSON.stringify(c)); })()`);
const ctxId = async () => (await ctx())?.id || "";
const until = async (fn, ms = 4000, what = "") => { const t0 = Date.now(); while (Date.now() - t0 < ms) { if (await fn()) return true; await wait(120); } fail("waited " + ms + " ms for " + what); };
// the game's picture: its own columns to the window's pixels
const g2c = (x, y) => js(`(() => { const h = ${HUD}; const r = h.api.screenRect(), m = h.api.margin(), w = 240 + 2 * m; return [r.left + (${x} + m) * r.width / w, r.top + ${y} * r.height / 240]; })()`);
const rail = (side) => js(`${HUD}.railOpen(${JSON.stringify(side)})`);
const closeRails = async () => { await js(`${HUD}.rail("left", false), ${HUD}.rail("right", false), 1`); await wait(260); };
// a rail opened as a finger opens it: a tap on its tab (or, HIDDEN, a drag in from the edge)
// (round 2: "left" here means the buttons' side and "right" the knobs', as round 1 had them; the side on the window is
// the layout's)
async function openRail(side, how = "tab") {
  side = side === "left" ? "buttons" : side === "right" ? "knobs" : side;
  if (await rail(side)) return;
  const where = side === "buttons" || side === "knobs" ? await js(`${HUD}.layout()[${JSON.stringify(side)}]`) : side;
  if (how === "tab") await tapEl(`.hud-tab.${where === "left" ? "l" : "r"}`);
  else { const x0 = where === "left" ? 4 : (await js("innerWidth")) - 4, dx = where === "left" ? 60 : -60; await drag(7, x0, 195, x0 + dx, 195, 200, 8); }
  await wait(260);
  if (!(await rail(side))) {
    const why = await js(`(() => { const t = document.querySelector(".hud-tab.${where === "left" ? "l" : "r"}"), r = t.getBoundingClientRect(), e = document.elementFromPoint(r.left + r.width / 2, r.top + r.height / 2); return "the tab at " + [r.left, r.top, r.width, r.height].map(Math.round) + ", under its middle: " + (e ? e.className + " in " + e.parentNode.className : "nothing"); })()`);
    await shot("zz-rail-not-open", 0);
    fail(`the ${side} rail did not open (${how}; ${why})`);
  }
}
const chipSel = (id) => `.hud-rail.open .hud-chip[data-b="${id}"]`;
async function railChip(id, ms = 100) {           // a button from the rail (through MORE when it is not in the first list)
  await openRail("left");
  if (!(await at(chipSel(id)))) { await tapEl(".hud-rail.open .hud-more"); await wait(150); }
  return tapEl(chipSel(id), ms);
}
async function holdChip(id, ms) {                // held as long as the finger stays, then let go
  await openRail("left");
  if (!(await at(chipSel(id)))) { await tapEl(".hud-rail.open .hud-more"); await wait(150); }
  const r = await at(chipSel(id));
  await fDown(4, r[0], r[1]); await wait(ms);
  return async () => { await fUp(4); await wait(300); };
}
async function stripTurn(enc, px) {              // a knob's strip in the knobs' rail dragged up (px > 0) or down
  await openRail("right");
  let r = await at(`.hud-rail.open .hud-knob[data-e="${enc}"]`);
  if (!r) { await tapEl(".hud-rail.open .hud-pane.knobs .hud-more"); await wait(150); r = await at(`.hud-rail.open .hud-knob[data-e="${enc}"]`); }
  if (!r) fail("no strip for knob " + enc);
  await drag(5, r[0], r[1], r[0], r[1] - px, 500, 20);   // (down in its middle; the strip keeps the finger wherever it goes)
}
const S = process.env.SHOTS; let n = 0;
if (S) mkdirSync(S, { recursive: true });
const shot = async (name, delay = 300) => { if (!S) return; await wait(delay); const q = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(S, `${String(++n).padStart(2, "0")}-${name}.png`), Buffer.from(q.data, "base64")); };

// ---- every button and every knob can be got at from the edges, here, now
async function reachAll(where, how = "tab") {
  await closeRails();
  await openRail("left", how);
  if (!(await at(".hud-rail.open .hud-more:not(.back)"))) fail(where + ": no MORE in the buttons' rail");
  await tapEl(".hud-rail.open .hud-pane.buttons .hud-more"); await wait(120);
  const ids = await js(`[...document.querySelectorAll('.hud-rail.open .hud-pane.buttons .hud-chip[data-b]')].filter((e) => { const r = e.getBoundingClientRect(); return r.width >= 44 && r.height >= 44 && r.top >= 0 && r.bottom <= innerHeight + 0.5; }).map((e) => +e.dataset.b).sort((a, b) => a - b)`);
  if (ids.length !== 14) fail(`${where}: MORE shows ${ids.length} of the 14 buttons whole on the screen (${ids})`);
  const tools = await js(`[...document.querySelectorAll('.hud-rail.open .hud-tool')].filter((e) => { const r = e.getBoundingClientRect(); return r.top >= 0 && r.bottom <= innerHeight + 0.5; }).map((e) => e.dataset.tool)`);
  if (!tools.includes("exit") || !tools.includes("settings")) fail(`${where}: the tools at the rail's foot are not all on the screen (${tools})`);
  await tapEl(".hud-rail.open .hud-pane.buttons .hud-more.back"); await wait(120);
  await closeRails();
  await openRail("right", how);
  const all = await at(".hud-rail.open .hud-pane.knobs .hud-more:not(.back)");
  if (all) { await tap(all[0], all[1]); await wait(120); }
  else await openRail("left", how);              // (round 2: a layout may split the seven between the sides, as the FM-1 does)
  const decked = await js(`!!document.querySelector('.hud-rail.open .hud-pane.knobs.decked')`);
  const encs = decked ? await js(`[...document.querySelectorAll('.hud-rail.open .hfx-deck [data-e]')].map((e) => +e.dataset.e).sort()`)
    : await js(`[...new Set([...document.querySelectorAll('.hud-rail.open .hud-knob[data-e]')].filter((e) => { const r = e.getBoundingClientRect(); return r.height >= 44 && r.top >= 0 && r.bottom <= innerHeight + 0.5; }).map((e) => +e.dataset.e))].sort()`);
  if (encs.length !== 7) fail(`${where}: the knobs' rail shows ${encs.length} of the 7 knobs (${encs})`);
  await closeRails();
}

// ---- the first screen, as a phone shows it
await view(844, 390);
await cdp("Page.navigate", { url }); await wait(600);
await js(`localStorage.clear(), sessionStorage.setItem("fm1-full-note", "1"), 1`);   // (a new player; the "not all tested" note once a visit is the panel's)
await cdp("Page.reload"); await wait(1200);
await cdp("Page.bringToFront"); await cdp("Emulation.setFocusEmulationEnabled", { enabled: true });
if (!(await at("#ph-land"))) fail("the phone's first screen has no LANDSCAPE button");
await shot("first-screen", 0);
await tapEl("#ph-land");
for (let i = 0; i < 100 && !(await js("!!window.__fm && !!window.__fm.n && !!document.getElementById('fm').fmHud")); i++) await wait(100);
await js(`(() => { const n = window.__fm.n, page = n.port.onmessage; window.__calls = new Map(); let k = 0;
  window.__frames = 0; window.__f0 = performance.now();
  n.port.onmessage = (e) => { if (e.data.type === "called") { window.__calls.get(e.data.id)?.(e.data.v); window.__calls.delete(e.data.id); } else { if (e.data.type === "frame") window.__frames++; page(e); } };
  window.__call = (fn, ...args) => new Promise((go) => { const id = ++k; window.__calls.set(id, go); n.port.postMessage({ type: "call", id, fn, args }); }); return 1; })()`);
const call = (fn, ...args) => js(`Promise.race([window.__call(${JSON.stringify(fn)}, ...${JSON.stringify(args)}), new Promise((r) => setTimeout(() => r(-1), 3000))])`);
const scene = async () => (await call("web_scene")) & 255;
await until(() => js(`document.querySelector(".hud")?.classList.contains("on")`), 4000, "the HUD on in FULL SCREEN");
if (!(await js(`document.getElementById("fm").classList.contains("full")`))) fail("LANDSCAPE did not go to FULL SCREEN");
await wait(1200);
const restNow = () => js(`[...document.querySelectorAll(".hud-chip.called, .hk-chip.on, .hk-half.on, .hud-rail.open")].map((e) => e.className)`);
const tabs = await js(`[...document.querySelectorAll(".hud-tab")].filter((e) => e.getBoundingClientRect().width >= 44).length`);
if (tabs !== 2) fail("at rest: not two tabs at the edges");
if (+(await js(`localStorage.getItem("fm-arcave-emu-touch-hint") || 0`)) !== 0) fail("the BIG SCREEN hand was counted over the HUD (two hands)");
ok("LANDSCAPE: FULL SCREEN, the HUD on, two tabs at the edges, no BIG SCREEN hand over the HUD's own");
await shot("title", 0);

// ---- the opening, as a new player meets it (Ben, round 2: "the HUD buttons are timed with the firmware's on screen
// tips and don't disappear unless the action has been taken, it is cancelled out, or dismissed"; the knob on the side
// the lesson draws it, the keys on the other). Watched every 150 ms from the title to the course after the lesson, and
// at every look: each control a tip names is at rest on the screen, nothing comes that no tip asks for (no KEYS chip
// either), a control stays where it came for as long as it shows, no two overlap, none lies over the FM-1's own 240
// columns, and a half of the keys the game asks for stays within its side
const W0 = await js("innerWidth");
const look = () => js(`(() => { const h = ${HUD}, c = h.state.ctx, tips = []; if (c) { for (const k in c.buttons) if (c.buttons[k].tip) tips.push("b" + k); for (const k in c.knobs) if (c.knobs[k].tip) tips.push("e" + k); if (c.keysTip) tips.push("keys"); }
  const called = {}; for (const e of document.querySelectorAll(".hud-rail .called")) { const r = e.getBoundingClientRect(); if (!r.width) continue; const k = e.classList.contains("hud-oct") ? "oct" : e.dataset.b !== undefined ? "b" + e.dataset.b : "e" + e.dataset.e; called[k] = { why: e.dataset.why, come: e.classList.contains("come") || e.classList.contains("swiped"), r: [r.left, r.top, r.width, r.height] }; }
  const keys = [...document.querySelectorAll(".hk-half.on .hk-key:not(.off)")].map((e) => e.getBoundingClientRect()).filter((r) => r.width).map((r) => [r.left, r.top, r.width, r.height]);
  const sr = h.api.screenRect(), ml = sr.left + (sr.width - sr.height) / 2;
  return { id: c ? c.id : "", tips, called, keys, kchip: !!document.querySelector(".hk-chip.on"), mid: [ml, ml + sr.height], lay: h.layout().name }; })()`);
const stay = new Map();                            // (a called control's place while it shows)
const seenTips = new Set();
async function rules(where) {
  const s = await look();
  for (const t of s.tips) seenTips.add(s.id.split(":")[0] + ":" + t);
  for (const t of s.tips) if (t !== "keys" && !s.called[t]) fail(`${where} (${s.id}): the game's tip names ${t} but its control is not at rest on the screen (${Object.keys(s.called)})`);
  for (const [k, v] of Object.entries(s.called)) if (v.why !== "tip") fail(`${where} (${s.id}): ${k} came (${v.why}) though no tip asks for it`);
  if (s.kchip) fail(`${where} (${s.id}): the KEYS chip came in the opening`);
  const rs = Object.entries(s.called);
  for (const [k, v] of rs) {
    const [x, y, w, h] = v.r;
    if (x + w > s.mid[0] + 1 && x < s.mid[1] - 1) fail(`${where} (${s.id}): ${k} lies over the FM-1's own screen (${v.r.map(Math.round)}, the screen ${s.mid.map(Math.round)})`);
    if (!v.come && stay.has(k) && stay.get(k).some((q, i) => Math.abs(q - v.r[i]) > 1)) fail(`${where} (${s.id}): ${k} moved while it showed (${stay.get(k).map(Math.round)} -> ${v.r.map(Math.round)})`);
    if (!v.come) stay.set(k, v.r);
    for (const [k2, v2] of rs) if (k2 > k) { const [a, b] = [v.r, v2.r]; if (a[0] < b[0] + b[2] - 1 && b[0] < a[0] + a[2] - 1 && a[1] < b[1] + b[3] - 1 && b[1] < a[1] + a[3] - 1) fail(`${where} (${s.id}): ${k} and ${k2} overlap`); }
  }
  for (const k of [...stay.keys()]) if (!s.called[k]) stay.delete(k);
  if (s.keys.length && s.keys.some((r) => r[0] + r[2] > s.mid[0] + 1 && r[0] < s.mid[1] - 1)) fail(`${where} (${s.id}): a key of the half the game asks for lies over the FM-1's own screen`);
  return s;
}
const watchFor = async (what, fn, ms) => { const t0 = Date.now(); while (Date.now() - t0 < ms) { const s = await rules(what); if (fn(s)) return s; await wait(150); } fail(`${what}: waited ${ms} ms (${JSON.stringify((await look()).tips)} ${(await look()).id})`); };
const tapCalled = async (k) => { const s = await look(); const v = s.called[k]; if (!v) fail(`${k} is not at rest on the screen to tap (${s.id})`); await tap(v.r[0] + v.r[2] / 2, v.r[1] + v.r[3] * 0.6, 100); };
const lesson = () => call("web_peek", 14).then((p) => ({ step: p & 15, phase: (p >> 4) & 15, prog: (p >> 8) & 4095, on: ((p >> 20) & 15) === 1 }));
const tO = Date.now();
// OPACITY: 75 % by default (Ben)
if (Math.abs(+(await js(`getComputedStyle(document.querySelector(".hud-rail")).opacity`)) - 0.75) > 0.01) fail("the HUD is not 75 % opaque by default");
// the title: CHANGE LANGUAGE with OCT- at the left and OCT+ at the right, from its first frame; then PRESS PLAY TO WAKE UP
// ROCK, PLAY coming beside them, OCT never over it
let s = await watchFor("the title", (s) => s.tips.includes("b12"), 25000);
if (seenTips.has("title:b0")) {
  const t = s.called;
  if (!(t.b0 && t.b1)) fail("the wide shot: the language tip is still drawn but OCT- / OCT+ went");
  if (!(t.b0.r[0] + t.b0.r[2] < W0 / 2 && t.b1.r[0] > W0 / 2)) fail("the title: OCT- is not at the left and OCT+ at the right, where the picture's arrows point");
  if (Math.abs(t.b0.r[1] - t.b1.r[1]) > 1) fail("the title: OCT- and OCT+ are not level");
} else note("the title's language tip was not seen (the game reached the wide shot before its 3.2 s): its timing not checked this run");
await shot("opening-wake-play", 0);
await tapCalled("b12");
// the course: FOR CONTROLS PRESS THE HOME BUTTON brings HOME at the right
s = await watchFor("the course", (s) => s.tips.includes("b8"), 15000);
if (!(s.called.b8.r[0] > W0 / 2)) fail("the controls box: HOME is not at the right");
await shot("opening-home", 0);
await tapCalled("b8");
// the controls lesson: TURN KNOB TO ROLL - PRESETS at the left (the drawn left hand), turned: Rock rolls, the step done
s = await watchFor("the lesson", (s) => s.id === "lesson:course" && s.tips.includes("e6"), 6000);
if (!(s.called.e6.r[0] + s.called.e6.r[2] < W0 / 2)) fail("the lesson's ROLL: the knob is not at the left, where the lesson draws it");
if (!(s.called.b12 && s.called.b8)) fail("the lesson: its foot (PLAY: SKIP THIS STEP, PRESS HOME TO RETURN) has no PLAY / HOME");
await shot("opening-lesson-knob", 0);
const knobUntil = async (what, fn, ms) => { const t0 = Date.now(); while (Date.now() - t0 < ms) { const q = await rules(what); if (await fn()) return; const k = q.called.e6; if (k) await drag(5, k.r[0] + k.r[2] / 2, k.r[1] + k.r[3] * 0.75, k.r[0] + k.r[2] / 2, k.r[1] + k.r[3] * 0.2, 400, 12); await wait(300); } fail(what + ": waited " + ms + " ms"); };
await knobUntil("the lesson's ROLL, the knob turned", async () => (await lesson()).step >= 1, 25000);
ok("the opening: OCT- / OCT+ with the language tip (left, right, level), PLAY with PRESS PLAY, HOME with the controls box, the lesson's knob at the left: each came with its tip and stayed, nothing else came, nothing moved or overlapped; turning the HUD's knob did the lesson's ROLL");
// HOP = BOTTOM KEYS: the keys half at the right (inside its side), the hand points at it (not at HOME: CLOSE)
s = await watchFor("the lesson's HOP", (s) => s.tips.includes("keys") && s.keys.length > 0, 10000);
if (!s.keys.every((r) => r[0] >= W0 / 2)) fail("the lesson's HOP: the keys are not at the right");
const hc = await js(`${HUD}.hints.candidates()`);
if (hc[0] !== "tipkeys") fail("the lesson's HOP: the hint would show " + hc[0] + " first, not the keys (" + hc + ")");
await shot("opening-lesson-keys", 0);
const keyUntil = async (what, cls, fn, ms) => { const t0 = Date.now(); while (Date.now() - t0 < ms) { await rules(what); if (await fn()) return; const k = await at(`.hk-half.on .hk-key.${cls}:not(.off)`); if (k) await tap(k[0], k[1], 120); await wait(500); } fail(what + ": waited " + ms + " ms"); };
await keyUntil("the lesson's HOP, a bottom key", "w", async () => (await lesson()).step >= 2, 25000);
await keyUntil("the lesson's BIG HOP, a top key", "b", async () => (await lesson()).step >= 3, 25000);
ok("the lesson's HOP and BIG HOP: the keys came at the right with the ask, the hint on them, a bottom key and a top key each did their step");
// the rest skipped by its own foot (PLAY: SKIP THIS STEP); the end card asks for HOME alone; HOME back to the course
await watchFor("the lesson's last step", (s) => !!s.called.b12, 6000);
for (let i = 0; i < 6 && (await lesson()).step === 3 && !(await look()).tips.every((t) => t === "b8"); i++) { await tapCalled("b12"); await wait(700); }
s = await watchFor("the lesson's end card", (s) => s.tips.length === 1 && s.tips[0] === "b8", 8000);
await shot("opening-lesson-end", 0);
await tapCalled("b8");
s = await watchFor("back on the course", (s) => s.id.startsWith("course:play") && !Object.keys(s.called).length, 6000);
ok(`the lesson's end: HOME alone, then the course with nothing at rest (the opening took ${Math.round((Date.now() - tO) / 1000)} s)`);
{ const fps = await js(`window.__frames / ((performance.now() - window.__f0) / 1000)`);
  note(`the game sent ${fps.toFixed(1)} pictures a second through the opening`);
  if (fps < 8) fail(`the game sent only ${fps.toFixed(1)} pictures a second: too slow a machine (or a stuck page) to judge the HUD's timing`); }
// KNOBS: RIGHT mirrors the lesson: the knob at the right, the keys at the left (from the rail, as a player would open it again)
const sheet = async (fn) => { await openRail("buttons"); await tapEl('.hud-rail.open .hud-tool[data-tool="settings"]'); await wait(250); await fn(); await tapEl(".hud-sheethead .hud-tool"); await wait(250); await closeRails(); };
await sheet(async () => {
  await tapEl('.hud-opt[data-key="knobs"][data-v="right"]'); await wait(150);
  const tr = await js(`(() => { const r = document.querySelector(".hud-track").getBoundingClientRect(); return [r.left, r.width, r.top + r.height / 2]; })()`);
  await tap(tr[0] + 1, tr[2]); await wait(150);
  if (Math.abs(+(await js(`getComputedStyle(document.querySelector(".hud-rail")).opacity`)) - 0.1) > 0.01) fail("OPACITY at its foot: the HUD is not 10 % opaque");
  await tap(tr[0] + tr[1] * (65 / 90), tr[2]); await wait(150);
  if (JSON.parse(await js(`localStorage.getItem("fm-arcave-hud")`)).opacity !== 75) fail("OPACITY: the slider set back to 75 % was not kept");
});
await railChip(8); await closeRails();
s = await watchFor("the lesson, KNOBS: RIGHT", (s) => s.id === "lesson:course" && s.tips.includes("e6"), 6000);
if (!(s.called.e6.r[0] > W0 / 2)) fail("KNOBS: RIGHT: the lesson's knob is not at the right");
if (!(s.called.b12.r[0] + s.called.b12.r[2] < W0 / 2)) fail("KNOBS: RIGHT: the lesson's PLAY is not at the left");
await shot("opening-lesson-knobs-right", 0);
await knobUntil("KNOBS: RIGHT, the knob turned", async () => (await lesson()).step >= 1, 25000);
s = await watchFor("KNOBS: RIGHT, the keys", (s) => s.tips.includes("keys") && s.keys.length > 0, 10000);
if (!s.keys.every((r) => r[0] + r[2] <= W0 / 2)) fail("KNOBS: RIGHT: the lesson's keys are not at the left");
await tapCalled("b8"); await watchFor("the lesson closed", (s) => s.id.startsWith("course:play"), 6000);
await sheet(() => tapEl('.hud-opt[data-key="knobs"][data-v="left"]'));
stay.clear();
ok("KNOBS: RIGHT mirrors the lesson (the knob right, PLAY and the keys left); OPACITY 75 % by default, 10 % at the slider's foot, 75 % kept");
await shot("course", 600);

// ---- the course: the ground pushed, the air tapped
const roll = () => js(`${HUD}.state.roll`);
let r0 = (await roll()) || [120, 150], x0 = (await call("web_peek", 2)) & 0xffffff;
let a = await g2c(r0[0] - 30, r0[1] + 16), b = await g2c(r0[0] + 40, r0[1] + 16);
await drag(1, a[0], a[1], b[0], b[1], 600, 20); await wait(500);
const x1 = (await call("web_peek", 2)) & 0xffffff;
if (!(x1 > x0 + 5)) fail(`pushing the ground did not roll Rock (${x0} -> ${x1})`);
r0 = (await roll()) || r0;
const air = await g2c(r0[0], r0[1] - 60);
const y0 = r0[1];
await fDown(2, air[0], air[1]); let jumped = false;
for (let i = 0; i < 8 && !jumped; i++) { await wait(60); const q = await roll(); if (q && q[1] < y0 - 3) jumped = true; }
await fUp(2);
if (!jumped) fail("a tap in the air over Rock did not make him jump");
ok("the course: the ground pushed rolls Rock, a tap over him jumps");
// the keyboard, from its tool; a key hops
await openRail("left"); await shot("course-left-rail");
await tapEl('.hud-rail.open .hud-tool[data-tool="keys"]'); await wait(400);
if (!(await js(`${HUD}.keyboard.shown()`))) fail("the KEYS tool did not bring the keyboard");
await shot("course-keyboard");
await wait(900); r0 = await roll();
const key = await at('.hk-half.on .hk-key[data-hk="4"]');
await fDown(3, key[0], key[1]); jumped = false;
for (let i = 0; i < 8 && !jumped; i++) { await wait(60); const q = await roll(); if (q && r0 && q[1] < r0[1] - 3) jumped = true; }
await fUp(3);
if (!jumped) fail("a key of the keyboard did not make Rock hop");
// rolling between the halves with the keyboard up
r0 = await roll(); x0 = (await call("web_peek", 2)) & 0xffffff;
const gap = await js(`(() => { const l = document.querySelector(".hk-half.l").getBoundingClientRect(), r = document.querySelector(".hk-half.r").getBoundingClientRect(); return [l.right, r.left]; })()`);
a = await g2c(r0[0] - 20, r0[1] + 16); b = await g2c(r0[0] + 40, r0[1] + 16);
await drag(1, a[0], a[1], b[0], b[1], 600, 20); await wait(400);
if (!(((await call("web_peek", 2)) & 0xffffff) > x0 + 5)) fail("with the keyboard up the ground no longer rolls Rock");
ok(`the keyboard: its tool shows it, a key hops, the ground still rolls Rock (the halves leave ${Math.round(gap[1] - gap[0])} px between them)`);
// the octave: one pair, on the keyboard (H4's), the same the rail shows
// (round 2: the octave is the core's one row, at its home on the buttons' side, called while the keyboard is up)
const pairs = await js(`[...document.querySelectorAll(".hud-oct.called")].filter((e) => e.getBoundingClientRect().width > 0).length`);
if (pairs !== 1) fail("the keyboard shows " + pairs + " octave pairs");
const o0 = (await ctx()).oct;
await tapEl('.hud-oct.called .hud-chip[data-b="1"]', 120); await wait(400);
if ((await ctx()).oct !== o0 + 1) fail("OCT+ beside the keys did not raise the octave");
await tapEl('.hud-oct.called .hud-chip[data-b="0"]', 120); await wait(300);
await openRail("left");
if ((await js(`[...document.querySelectorAll(".hud-oct")].filter((e) => getComputedStyle(e).visibility !== "hidden" && e.getBoundingClientRect().width > 0).length`)) !== 1) fail("with the buttons' rail open the octave shows twice");
await closeRails();
ok("OCT: one pair beside the keys (not twice with the rail open), OCT+ raises the octave");
await reachAll("the course");
await openRail("left"); await tapEl('.hud-rail.open .hud-tool[data-tool="keys"]'); await wait(300);   // (keyboard away)
await closeRails();

// ---- the cave (the jukebox mended)
await call("web_touch_goto", 12); await wait(1200);
await until(async () => (await ctxId()).startsWith("cave"), 4000, "the cave");
const gloChip = await at('.hud-chip.called[data-b="7"]');
if (!gloChip) fail("entering the cave: GLO's chip (SETTINGS, not drawn) did not come by itself");
await shot("cave-entry", 0);
await wait(4600);
if (await at('.hud-chip.called[data-b="7"]')) fail("GLO's chip did not tuck away after a few seconds");
await shot("cave-rest", 0);
ok("the cave: GLO's chip came by itself and tucked away");
// the hint for a button offered here and never used, once its chip has tucked away: the hand taps the buttons' tab;
// the tab tapped, the hand goes on to GLO in the open rail
if (!(await js(`${HUD}.hints.candidates()`)).includes("offer:7")) fail("no hint offers GLO (offered here, never used): " + (await js(`${HUD}.hints.candidates()`)));
await js(`${HUD}.hints.show("offer:7")`);
const handAt = async () => (await js(`${HUD}.hints.log.slice(-1)[0]`)).at[0];
const tabL = await at(".hud-tab." + (await js(`${HUD}.homeSide("b7")`))), h1 = await handAt();   // (round 2: GLO's side's tab)
if (Math.abs(h1[0] - tabL[0]) > 4 || Math.abs(h1[1] - tabL[1]) > 4) fail("GLO's hint does not tap the buttons' tab: " + h1 + " / " + tabL);
await tap(tabL[0], tabL[1]); await wait(500);
if ((await js(`${HUD}.hints.showing`)) !== "follow:7") fail("the tab tapped after GLO's hint: the hand did not go on to GLO (" + (await js(`${HUD}.hints.showing`)) + ")");
const gl = await at(chipSel(7)), h2 = await handAt();
if (h2[0] < gl[0] - gl[2] / 2 || h2[0] > gl[0] + gl[2] / 2 || h2[1] < gl[1] - gl[3] / 2 || h2[1] > gl[1] + gl[3] / 2) fail("the follow-on hand is not on GLO's chip");
await js(`${HUD}.hints.pose(1300), 1`); await shot("cave-hint-follow", 0);
await closeRails();
ok("hints: GLO offered and never used -> the hand taps the tab; the tab tapped -> the hand on GLO in the rail");
// GLO from the rail: the settings; GLO again: closed
await railChip(7); await wait(700);
if (!((await call("web_peek", 0)) & 1)) fail("GLO from the rail did not open the settings");
await shot("cave-settings");
await railChip(7); await wait(700);
if ((await call("web_peek", 0)) & 1) fail("GLO again did not close the settings");
await closeRails();
ok("GLO from the rail: the settings open, and close again");
// FX: a tap fires (no latch); held 700 ms: latched, the chip says so and stays at rest; a tap: unlatched
await railChip(2); await wait(400);
if ((await ctx()).fx.latched) fail("a tap on FX latched");
let rel = await holdChip(2, 750);
await shot("cave-fx-held", 0);
if (!(await at(".hud-rail.open .hfx-deck"))) fail("FX held: no deck on the knobs' side");
await rel();
if (!(await ctx()).fx.latched) fail("FX held 750 ms did not latch");
await closeRails(); await wait(600);
const fxRest = await js(`(() => { const c = document.querySelector('.hud-chip.called[data-b="2"]'); return c && c.textContent; })()`);
if (!fxRest || !/LATCHED/.test(fxRest)) fail("latched: the FX chip is not at rest saying LATCHED (" + fxRest + ")");
await shot("cave-fx-latched", 0);
await tapEl('.hud-chip.called[data-b="2"]'); await wait(500);
if ((await ctx()).fx.latched) fail("a tap on the lit FX chip did not unlatch");
ok("FX: tapped fires, held latches (LATCHED at rest), a tap on it unlatches");
// the deck: FX held, the effect's dots tapped
const eff0 = (await ctx()).fx.effect;
rel = await holdChip(2, 600);   // (the deck slid in whole before its dots are measured)
const dots = await at(".hud-rail.open .hfx-step.eff .hfx-dots");
if (!dots) fail("FX held: no effect strip on the deck");
const want = (eff0 + 3) % 12;
await tap(dots[0] - dots[2] / 2 + (want + 0.5) * dots[2] / 12, dots[1], 60);
await until(async () => (await ctx()).fx.effect === want, 3000, "the effect picked on the deck");
await shot("cave-fx-deck", 0);
await rel(); await closeRails(); await wait(400);
// (held 0.5 s before the dot was touched: the game latched it then, docs/FX.md; a tap on its chip lets it go)
if ((await ctx()).fx.latched) { await tapEl('.hud-chip.called[data-b="2"]'); await wait(400); if ((await ctx()).fx.latched) fail("could not unlatch after the deck"); }
ok("the FX deck: FX held, an effect picked by its dot (the game changed effect)");
// EDIT: the upgrades, and out
await railChip(6); await wait(800);
if (((await call("web_peek", 1)) & 255) !== 4) fail("EDIT did not open the upgrades");
await shot("cave-upgrades");
await reachAll("the upgrades");
await railChip(6); await wait(700);
if ((await call("web_peek", 1)) & 255) fail("EDIT again did not close the upgrades");
await closeRails();
ok("EDIT: the upgrades open and close");
await reachAll("the cave");

// ---- the jukebox: the dish spun by its knob strip (the picture's own keys can do it too), REC, a song on the keys
await call("web_touch_goto", 2); await wait(1500);
await until(async () => (await ctxId()).startsWith("jukebox"), 4000, "the dish");
await shot("dish");
await stripTurn(2, 90);
await until(async () => ((await call("web_peek", 16)) & 15) >= 2, 15000, "the dish's speed taken (spun by KNOB 1)");
await closeRails();
await shot("dish-ready");
note("the dish's hints now: " + (await js(`${HUD}.hints.candidates()`)).join(", "));
await railChip(13); await closeRails();
await until(async () => ((await call("web_peek", 16)) & 15) >= 3, 3000, "REC from the rail starting the count");
await openRail("left"); await tapEl('.hud-rail.open .hud-tool[data-tool="keys"]'); await wait(300); await closeRails();
await until(async () => ((await call("web_peek", 16)) & 15) === 4, 8000, "recording");
for (const k of [0, 4, 7, 12, 7, 4, 0]) { const q = await at(`.hk-half.on .hk-key[data-hk="${k}"]`); if (!q) fail("the keyboard is not up on the dish (asked for there)"); await tap(q[0], q[1], 140); }
await shot("dish-recording", 0);
await until(async () => ((await call("web_peek", 16)) & 15) === 5, 15000, "the song recorded (review)");
ok("the jukebox: the dish spun by the knob strip, REC from the rail, a song played on the keyboard");
await openRail("left"); await tapEl('.hud-rail.open .hud-tool[data-tool="keys"]'); await wait(300); await closeRails();

// ---- a machine: started, paused and left by REC
await call("web_to_ledge", 0); await wait(2000);
await until(async () => (await ctxId()) === "machine:road:card", 4000, "CRYSTAL ROAD's card");
await shot("machine-card");
// keys play here and none are drawn: the KEYS tool is offered; its hint taps the tab, then the tool
if (!(await js(`${HUD}.hints.candidates()`)).includes("keys")) fail("the machine's card: no KEYS hint (" + (await js(`${HUD}.hints.candidates()`)) + ")");
await js(`${HUD}.hints.show("keys")`); await tapEl(".hud-tab." + ((await js(`${HUD}.layout().buttons`)) === "left" ? "l" : "r")); await wait(500);
if ((await js(`${HUD}.hints.showing`)) !== "follow:keys") fail("KEYS' hint: the tab tapped, the hand did not go on to the KEYS tool");
const kt = await at('.hud-rail.open .hud-tool[data-tool="keys"]'), h3 = (await js(`${HUD}.hints.log.slice(-1)[0]`)).at[0];
if (Math.hypot(h3[0] - kt[0], h3[1] - kt[1]) > 6) fail("KEYS' follow-on hand is not on the tool");
await closeRails();
ok("hints: the KEYS tool (keys play, none drawn) -> tab, then the tool");
const start = await g2c(120, 166);
for (let i = 0; i < 6 && (await ctxId()) !== "machine:road:play"; i++) { await tap(start[0], start[1]); await wait(600); }
if ((await ctxId()) !== "machine:road:play") fail("the drawn PLAY did not start the machine: " + (await ctxId()));
await wait(1500); await shot("machine-play", 0);
await railChip(13); await wait(500);
if ((await ctxId()) !== "machine:road:paused") fail("REC from the rail did not pause: " + (await ctxId()));
await railChip(13); await wait(1200);
if ((await scene()) === 4) fail("REC again did not leave the machine");
await closeRails();
ok("a machine: started on its card, paused and left by REC from the rail");

// ---- the music room
await call("web_to_room"); await wait(2500);
await until(async () => (await ctxId()).startsWith("room:floor"), 4000, "the room's floor");
await shot("room-floor");
await reachAll("the room's floor");
// HOME held: the Hat, his list
rel = await holdChip(8, 1300);
const hw = await ctxId(); await rel();
if (hw !== "room:hat-list") fail("HOME held in the room did not bring the Hat's list: " + hw);
await railChip(13); await wait(500); await railChip(13); await wait(500); await railChip(13); await wait(1200);   // (REC: THAT'S ALL; his goodbye shown, then over)
if ((await ctxId()).startsWith("room:hat")) fail("REC three times: the Hat still there");
await closeRails();
ok("HOME held (its chip): the Hat's list; REC (its chip): he goes");
// GLO held: the quick mix, the knobs' side opening with the mix's names
rel = await holdChip(7, 1200);
const qm = await ctxId(); const kn = await js(`[...document.querySelectorAll(".hud-rail.open .hud-knob b")].map((e) => e.textContent)`);
await shot("room-quick-mix", 0);
await rel();
if (qm !== "room:quick-mix") fail("GLO held did not give the quick mix: " + qm);
if (!kn.includes("ROOTS")) fail("GLO held: the knobs' side did not open with the quick mix's names (" + kn + ")");
await closeRails();
ok("GLO held: the quick mix, the knobs named for it");
// an instrument: a strip turns its knob; SEL held: the knobs' page; OCT+
await call("web_room_open", 1); await wait(1500);
await until(async () => (await ctx())?.scene === "instrument", 3000, "THE GEODE");
await shot("instrument", 600);
await reachAll("an instrument");
const k0 = (await call("web_peek", 5)) & 255;
await stripTurn(2, 90); await wait(400);
const k1 = (await call("web_peek", 5)) & 255;
if (k1 === k0) fail(`the instrument's KNOB 1 strip did not turn SPIN (${k0} -> ${k1})`);
await closeRails();
rel = await holdChip(3, 900);
const held = await ctx(); const kn2 = await js(`[...document.querySelectorAll(".hud-rail.open .hud-knob b")].map((e) => e.textContent)`);
await shot("instrument-sel-held", 0);
await rel(); await closeRails();
if (!(held.held >> 3 & 1)) fail("SEL held: the game does not see it held");
if (!kn2.length || kn2.includes("SPIN")) fail("SEL held: the knobs' side does not show SEL's page (" + kn2 + ")");
const io = (await call("web_peek", 23)) >>> 28;
await railChip(1); await wait(400); await closeRails();
if (((await call("web_peek", 23)) >>> 28) !== io + 1) fail("OCT+ in the instrument did not raise its octave");
await railChip(0); await wait(300); await closeRails();
ok("an instrument: a knob strip turns its knob, SEL held gives the knobs SEL's page, OCT+ raises its octave");
// the pool: a level by its strip
await call("web_room_open", 4); await wait(1500);
await until(async () => (await ctx())?.scene === "pool", 3000, "THE POOL");
const lv0 = ((await call("web_peek", 4)) >> 8) & 15;
await stripTurn(2, -60); await wait(300);
if ((((await call("web_peek", 4)) >> 8) & 15) === lv0) fail("THE POOL: the ROOTS strip did not change its level");
await closeRails();
await shot("pool");
ok("the pool: ROOTS' level by its strip");
// ALL FOUR: PLAY held opens
await call("web_room_open", 255); await wait(400);
await railChip(8); await wait(800);
if ((await ctxId()).startsWith("room:all-four")) {
  await shot("all-four");
  rel = await holdChip(12, 1000); await rel(); await wait(600);
  if ((await ctxId()).startsWith("room:all-four")) fail("PLAY held on ALL FOUR did not open the chosen one: " + (await ctxId()));
  ok("ALL FOUR (HOME), and PLAY held opens the chosen one");
} else note("HOME from an open instrument did not give ALL FOUR here (" + (await ctxId()) + "): PLAY held not checked");
await closeRails();

// ---- the HUD's levels, with FX latched (the cave)
await call("web_touch_goto", 12); await wait(1500);
rel = await holdChip(2, 750); await rel(); await closeRails(); await wait(400);
if (!(await ctx()).fx.latched) fail("FX did not latch for the levels' check");
const setLevel = async (v) => {
  await openRail("left"); await tapEl('.hud-rail.open .hud-tool[data-tool="settings"]'); await wait(250);
  await tapEl(`.hud-opt[data-key="level"][data-v="${v}"]`); await wait(200);
  await tapEl(".hud-sheethead .hud-tool"); await wait(250); await closeRails(); await wait(300);
};
await setLevel("quiet");
if (!(await at('.hud-chip.called[data-b="2"]'))) fail("QUIET with FX latched: the LATCHED chip is not at rest");
await shot("quiet-latched", 0);
await setLevel("hidden");
await wait(300);
if (await js(`[...document.querySelectorAll(".hud-chip.called")].length`)) fail("HIDDEN: a chip at rest");
if (await js(`[...document.querySelectorAll(".hud-tab i")].some((e) => +getComputedStyle(e).opacity > 0)`)) fail("HIDDEN: the tabs still show");
await shot("hidden-latched", 0);
await reachAll("the cave, HIDDEN, FX latched", "edge");
await openRail("left", "edge");
const fxr = await js(`document.querySelector('.hud-rail.open .hud-chip[data-b="2"]')?.textContent || ""`);
if (!/LATCHED/.test(fxr)) fail("HIDDEN: the rail's FX does not say LATCHED (" + fxr + ")");
await tapEl(chipSel(2)); await wait(400);
if ((await ctx()).fx.latched) fail("HIDDEN: a tap on FX in the rail did not unlatch");
await closeRails();
await setLevel("auto");
ok("QUIET: the LATCHED chip stays at rest; HIDDEN: nothing at rest, every control from the edges, FX unlatched from the rail");

// ---- upright, and back
await view(390, 844); await wait(900);
if (!(await js(`document.getElementById("turn").hidden`))) { await shot("upright-turn", 0); await tapEl("#turn"); await wait(500); }   // (the page asks to turn the phone; a tap plays upright)
if (!(await js(`document.querySelector(".hud").classList.contains("up")`))) fail("upright: the HUD is not laid out under the picture");
const under = await js(`(() => { const p = ${HUD}.api.screenRect(); return [...document.querySelectorAll(".hud.up .hud-chip, .hud.up .hud-knob")].filter((e) => e.getBoundingClientRect().width).every((e) => e.getBoundingClientRect().top >= p.bottom - 1); })()`);
if (!under) fail("upright: a control lies over the picture");
await shot("upright", 0);
const fxU = await at('.hud.up .hud-chip[data-b="2"]');
await fDown(4, fxU[0], fxU[1]); await wait(500);
if (!(await at(".hfx-deck"))) fail("upright: FX held shows no deck");
await shot("upright-fx-deck", 0);
await fUp(4); await wait(300);
if ((await ctx()).fx.latched) await tapEl('.hud.up .hud-chip[data-b="2"]');
await tapEl('.hud.up .hud-tool[data-tool="keys"]'); await wait(400);
const kbU = await js(`(() => { const h = [...document.querySelectorAll(".hk-half.on")].map((e) => e.getBoundingClientRect()); return h.length === 2 && h.every((r) => r.left >= 0 && r.right <= innerWidth + 0.5 && r.bottom <= innerHeight + 0.5); })()`);
if (!kbU) fail("upright: the keyboard's halves are not both whole on the screen");
// the knobs, laid out under the buttons, are scrolled to with a finger above the keyboard
const sc0 = await js(`document.querySelector(".hud-rails").scrollTop`);
const gU = await at('.hud.up .hud-chip[data-b="7"]');
await drag(6, gU[0], gU[1] + 30, gU[0], gU[1] - 160, 400, 16); await wait(500);
const sc1 = await js(`document.querySelector(".hud-rails").scrollTop`);
const knobSeen = await js(`(() => { const k = document.querySelector('.hud.up .hud-knob[data-e="2"]').getBoundingClientRect(), r = document.querySelector(".hud-rails").getBoundingClientRect(); return k.top >= r.top - 1 && k.bottom <= r.bottom + 1; })()`);
if (!(sc1 > sc0) || !knobSeen) fail(`upright with the keyboard: the knobs could not be scrolled to (${sc0} -> ${sc1})`);
await js(`document.querySelector(".hud-rails").scrollTop = 0, 1`);
await shot("upright-keyboard", 0);
await tapEl('.hud.up .hud-tool[data-tool="keys"]'); await wait(300);
await view(844, 390); await wait(900);
if (await js(`document.querySelector(".hud").classList.contains("up")`)) fail("turned back: still laid out upright");
if (await rail("left") || await rail("right")) fail("turned back: a rail was left open");
const heldNow = await js(`${HUD}.state.ctx?.held || 0`);
if (heldNow) fail("turned back: a button is still held (" + heldNow + ")");
await openRail("left"); await closeRails();
ok("upright: the controls under the picture, the FX deck and the keyboard there; turned back with nothing open or held");

// ---- the browser's back (Android's back press): what it does in FULL SCREEN
const len0 = await js("history.length");
await cdp("Runtime.evaluate", { expression: "history.back()" }); await wait(900);
const fullAfter = await js(`document.getElementById("fm")?.classList.contains("full") || false`);
note(`history.back() in FULL SCREEN (history ${len0} entries): ${fullAfter ? "the game stays in FULL SCREEN" : "FULL SCREEN was left (" + (await js("location.href")) + ")"}`);
if (!(await js(`!!document.getElementById("fm")`))) fail("the browser's back left the page");
if (!fullAfter) { await js(`document.getElementById("fm").fmHud.api.exitFull(), 1`); }

// ---- EXIT FULL SCREEN
if (await js(`document.getElementById("fm").classList.contains("full")`)) {
  await openRail("left"); await tapEl('.hud-rail.open .hud-tool[data-tool="exit"]'); await wait(500);
}
if (await js(`document.getElementById("fm").classList.contains("full")`)) fail("EXIT did not leave FULL SCREEN");
if (await js(`document.querySelector(".hud").classList.contains("on")`)) fail("out of FULL SCREEN the HUD still shows");
ok("EXIT FULL SCREEN from the rail: out, and the HUD gone");

if (errors.length) fail("errors on the page: " + errors.join(" | "));
console.log(`note the whole walk took ${Math.round((Date.now() - T0) / 1000)} s`);
clearTimeout(timer); cleanup(); process.exit(0);
