// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's round 2 (touch-hud-prompts.md, H9): layouts, tips, opacity, in a real browser - headless Chrome over its
// DevTools protocol, a page that mounts the panel alone (as tests/hud_test.mjs) and is fed fake contexts of the round-2
// shape (ctx.layout, ctx.buttons[id].tip, ctx.knobs[id].tip, ctx.keysTip). It checks, at 844 x 390 (touch):
//   the default layout (no ctx.layout): knobs left, buttons right, the tools and OCT with the buttons; KNOBS: RIGHT mirrors;
//   tips: a tipped chip comes at once at its home with no rail opened, outlasts 10 s, never moves when a second tip
//     comes, goes when the game no longer asks, goes when flicked toward its edge (unpressed) and stays away for that tip,
//     comes back for the next; a tipped knob's wheel shows by itself; QUIET still shows tips, HIDDEN does not; a screen
//     with a tip offers no entry chips;
//   each layout shape: 1 knob left + keys right (the first lesson), 4 knobs right + buttons left, 7 knobs split 3 + 4,
//     and the first mirrored; every knob at least 44 px and on the window; the keys' side ends above the keys;
//   a layout switch under a held button: the chip stays under the finger and held, and lets go when the finger does;
//   OPACITY: 75 % by default, a slider in TOUCH CONTROLS from 10 % to 100 % (dragged to both ends), kept across a reload,
//     the sheet itself not dimmed.
//   node tests/hud_layout_test.mjs               (after web/emu/build.sh; Chrome from $CHROME)
//   SHOTS=dir node tests/hud_layout_test.mjs     also keeps pictures of each layout at 844 x 390 and 667 x 375 there
import { readFileSync, writeFileSync, mkdtempSync, rmSync, existsSync } from "node:fs";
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
const wait = (ms) => new Promise((r) => setTimeout(r, ms));

const PAGE = `<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<link href="https://fonts.googleapis.com/css2?family=Jersey+15&family=Jersey+20&family=Jersey+25&display=swap" rel="stylesheet">
<style>body{margin:0;background:#111;color:#ccc}</style></head><body><div id="fm"></div>
<script type="module">
import { mountFm1, FM1_CSS } from "./panel.js";
document.head.appendChild(Object.assign(document.createElement("style"), { textContent: FM1_CSS }));
window.log = [];
const rgb = (r, g, b) => (r >> 3) << 11 | (g >> 2) << 5 | b >> 3;
function scene(w) {                                // (a dusk sky, far hills, the ground, Rock in the middle: the course, roughly)
  const fb = new Uint16Array(w * 240), m = (w - 240) / 2;
  for (let y = 0; y < 240; y++) for (let x = 0; x < w; x++) {
    const hill = 150 + 18 * Math.sin(x / 23) + 9 * Math.sin(x / 7.3), ground = 196 + 4 * Math.sin(x / 31);
    let c;
    if (y > ground) c = ((x >> 3) + (y >> 3)) & 1 ? rgb(58, 40, 30) : rgb(70, 48, 34);
    else if (y > hill) c = rgb(28, 46, 52);
    else { const t = y / 160; c = rgb(20 + 40 * t, 14 + 20 * t, 40 + 30 * t); if ((x * 7 + y * 13) % 211 === 0) c = rgb(230, 230, 210); }
    if (x >= m && x < m + 240 && y > 172 && y < 196 && Math.hypot(x - m - 120, y - 184) < 12) c = rgb(150, 150, 160);   // (Rock)
    if (x >= m + 30 && x < m + 210 && y > 20 && y < 44) c = rgb(14, 14, 20);   // (a tip's box)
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
const server = createServer((q, r) => {
  const f = q.url.split("?")[0];
  if (f === "/") { r.writeHead(200, { "content-type": "text/html" }); r.end(PAGE); return; }
  if (!/^\/[\w.]+\.js$/.test(f)) { r.writeHead(404); r.end(); return; }
  try { const b = readFileSync("build/emu" + f); r.writeHead(200, { "content-type": "text/javascript" }); r.end(b); }
  catch { r.writeHead(404); r.end(); }
});
await new Promise((go) => server.listen(0, "127.0.0.1", go));
const url = `http://127.0.0.1:${server.address().port}/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-hudl-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run",
  "--no-default-browser-check", "--disable-gpu", "--hide-scrollbars", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
const timer = setTimeout(() => fail("timed out"), 240000);
const wsBrowser = await new Promise((go, no) => {
  let err = "";
  chrome.stderr.on("data", (d) => { err += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(err); if (m) go(m[1]); });
  chrome.on("exit", (c) => no(new Error("Chrome left with " + c)));
}).catch((e) => fail(e.message));
const port = new URL(wsBrowser).port;
const t = await (await fetch(`http://127.0.0.1:${port}/json/new?about:blank`, { method: "PUT" })).json();
const ws = new WebSocket(t.webSocketDebuggerUrl);
await new Promise((go, no) => { ws.onopen = go; ws.onerror = () => no(new Error("no DevTools socket")); });
let seq = 0; const waiting = new Map();
ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); } };
const cdp = (method, params = {}) => new Promise((go, no) => {
  const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : go(d.result)));
  ws.send(JSON.stringify({ id, method, params }));
});
await cdp("Page.enable"); await cdp("Runtime.enable"); await cdp("Page.bringToFront");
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
  await frame(); await wait(120);
}
async function load() {
  await cdp("Page.navigate", { url });
  for (let i = 0; i < 100 && !(await js("!!(window.ready && fm.hudObj() && fm.hudObj().keyboard && fm.hudObj().hints)")); i++) await wait(50);
  if (!(await js("!!(window.ready && fm.hudObj() && fm.hudObj().keyboard)"))) fail("the page did not mount the panel, its HUD and the keyboard");
  await js("document.fonts.ready.then(() => 1)");
  await js("fm.big(true), fm.full(true), 1"); await frame();
  await js("document.querySelector('.fm1-fullnote')?.remove(), fm.hudObj().hints.time(1e9, 2600), 1"); await frame(); await wait(200);
}
const touch = (type, pts) => cdp("Input.dispatchTouchEvent", { type, touchPoints: pts.map(([x, y, id]) => ({ x, y, id: id ?? 0, radiusX: 4, radiusY: 4, force: 1 })) });
async function tapAt(x, y, ms = 60) { await touch("touchStart", [[x, y]]); await wait(ms); await touch("touchEnd", []); await frame(); }
const rect = (sel) => js(`(() => { const n = document.querySelector(${JSON.stringify(sel)}); if (!n) return null; const r = n.getBoundingClientRect(); return [r.left, r.top, r.width, r.height]; })()`);
const centre = (r) => [r[0] + r[2] / 2, r[1] + r[3] / 2];
const tap = async (sel, ms) => { const r = await rect(sel); if (!r || !r[2]) fail("nothing to tap at " + sel); await tapAt(...centre(r), ms); await wait(260); };
const btns = () => js("log.filter((e) => e[0] === 'b').at(-1)?.[1] ?? 0");
const pressedEver = (id) => js(`log.some((e) => e[0] === 'b' && e[1] >> ${id} & 1)`);
const clear = () => js("log.length = 0, 1");
// seen: on the window, not hidden, not faded out
const seen = (sel) => js(`(() => { const n = document.querySelector(${JSON.stringify(sel)}); if (!n) return false; const r = n.getBoundingClientRect(), s = getComputedStyle(n);
  return r.width > 0 && r.height > 0 && s.visibility !== "hidden" && +s.opacity > 0.05 && r.right > 0 && r.left < innerWidth && r.bottom > 0 && r.top < innerHeight; })()`);
const has = (sel, cls) => js(`!!document.querySelector(${JSON.stringify(sel)})?.classList.contains(${JSON.stringify(cls)})`);
const H = "fm.hudObj()";
const setCtx = (c) => js(`${H}.ctx(${JSON.stringify(c)}), 1`);
let shotDir = process.env.SHOTS, shotN = 0;
async function shot(name) {
  if (!shotDir) return;
  await wait(320);
  const r = await cdp("Page.captureScreenshot", { format: "png" });
  writeFileSync(join(shotDir, `${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(r.data, "base64"));
}
// the controls on the window now (shown: visible and not faded), as "b7@l" / "e2@r"
const shownNow = () => js(`[...document.querySelectorAll(".hud-rail .hud-chip[data-b], .hud-rail .hud-knob[data-e]")].filter((n) => { const r = n.getBoundingClientRect(), s = getComputedStyle(n); return r.width && s.visibility !== "hidden" && +s.opacity > 0.05; })
  .map((n) => (n.dataset.b !== undefined ? "b" + n.dataset.b : "e" + n.dataset.e) + "@" + (n.closest(".hud-rail").classList.contains("l") ? "l" : "r"))`);

// ---- contexts (as hud_ctx.js will describe them, round 2)
const B = (does, prio = 1, more = {}) => ({ does, hold: "", prio, ...more });
const K = (does, prio = 1, more = {}) => ({ does, prio, ...more });
const CAVE = { scene: "cave", id: "cave", modal: false, keys: 1, keysDrawn: false, oct: 0,
  buttons: { 7: B("SETTINGS", 2), 2: B("EFFECT", 1, { hold: "LATCH" }), 6: B("UPGRADES"), 0: B("OCTAVE DOWN"), 1: B("OCTAVE UP"), 12: B("JUMP", 1, { drawn: true }) },
  knobs: { 2: K("ROLL", 2), 1: K("JUKEBOX SONG") }, fx: null };
const LESSON = (step) => ({ scene: "lesson", id: "lesson:" + step, modal: false, keys: 1, keysDrawn: false, keysBy: "", oct: 0,
  buttons: { 12: B("JUMP", 1, { tip: step === "play" }), 8: B("LESSON", 1, { tip: step === "home" }), 0: B("OCTAVE DOWN"), 1: B("OCTAVE UP") },
  knobs: { 2: K("ROLL", 2, { tip: step === "knob" }) }, keysTip: step === "keys",
  layout: { name: "course-lesson", left: { knobs: [2], under: "none", buttons: [] }, right: { knobs: [], under: "keys", buttons: [12, 8] } } });
const FOUR = { scene: "instrument", id: "instrument:x", modal: false, keys: 1, keysDrawn: false, oct: 1,
  buttons: { 3: B("SHAPE"), 4: B("ENVELOPE"), 5: B("LFO"), 2: B("EFFECT"), 7: B("SETTINGS"), 8: B("LEAVE"), 12: B("PLAY"), 13: B("RECORD") },
  knobs: { 2: K("CUTOFF"), 3: K("RESONANCE"), 4: K("ATTACK"), 5: K("RELEASE") },
  layout: { name: "instrument", left: { knobs: [], under: "buttons", buttons: [3, 4, 5, 2, 7, 8] }, right: { knobs: [2, 3, 4, 5], under: "none", buttons: [] } } };
const SEVEN = { scene: "machine", id: "machine:all", modal: false, keys: 0, keysDrawn: false, oct: null,
  buttons: { 12: B("START"), 13: B("LEAVE"), 7: B("SETTINGS") },
  knobs: { 0: K("SPEED"), 1: K("SHAPE"), 6: K("PRESET"), 2: K("PITCH"), 3: K("DRIVE"), 4: K("SPACE"), 5: K("LEVEL") },
  layout: { name: "machine-seven", left: { knobs: [0, 1, 6], under: "none", buttons: [] }, right: { knobs: [2, 3, 4, 5], under: "buttons", buttons: [12, 13, 7] } } };
const TITLE = (tip) => ({ scene: "title", id: "title", modal: false, keys: 0, keysDrawn: false, oct: null,
  buttons: { 0: B("LANGUAGE", 2, { tip }), 1: B("LANGUAGE", 2, { tip }), 12: B("WAKE ROCK", 2, { tip }) }, knobs: {} });

await view(844, 390);
await load();
await js("localStorage.clear(), 1");
await load();

// ---- the default layout: knobs left, buttons right; KNOBS: RIGHT mirrors
{
  await setCtx(CAVE); await wait(300);
  const L = await js(`${H}.layout()`);
  if (L.name !== "default" || L.knobs !== "left" || L.buttons !== "right") fail("no ctx.layout: " + JSON.stringify(L));
  if ((await js(`${H}.homeSide("e2")`)) !== "l" || (await js(`${H}.homeSide("b7")`)) !== "r") fail("the default layout: ROLL and GLO not left and right");
  await shot("844-default-entry");
  await tap(".hud-tab.r");
  if (!(await seen('.hud-rail.r .hud-tool[data-tool="settings"]')) || !(await seen('.hud-rail.r .hud-oct'))) fail("the buttons' side has no tools or no OCT");
  await tap(".hud-tab.l");
  await shot("844-default-both-open");
  await js(`${H}.rail("left", false), ${H}.rail("right", false), ${H}.setPref("knobs", "right"), 1`); await wait(260);
  if ((await js(`${H}.homeSide("e2")`)) !== "r" || (await js(`${H}.homeSide("b7")`)) !== "l") fail("KNOBS: RIGHT: not mirrored");
  await js(`${H}.setPref("knobs", "left"), 1`);
  ok("the default layout (no ctx.layout): knobs left, buttons right with OCT and the tools; KNOBS: RIGHT mirrors");
}

// ---- tips: at once, at home, no rail; outlast 10 s; no reshuffling; gone when no longer asked; swiped away
{
  await setCtx(LESSON("none")); await wait(4400);
  if ((await shownNow()).length) fail("the lesson with no tip: something shows at rest: " + (await shownNow()));
  await setCtx(LESSON("play")); await frame();
  if (!(await seen('.hud-rail.r .hud-chip.called[data-b="12"]'))) fail("PLAY tipped: its chip did not come at once on the right");
  if (await has(".hud-rail.r", "open")) fail("PLAY tipped: the rail opened");
  await wait(300);                               // (it fades in from its edge for 240 ms)
  const p0 = await rect('.hud-chip[data-b="12"]');
  await shot("844-lesson-tip-play");
  await wait(10500);
  if (!(await seen('.hud-chip.called[data-b="12"]'))) fail("PLAY tipped: its chip went before 10.5 s");
  // a second tip comes: the first does not move
  const both = LESSON("play"); both.buttons[8].tip = true;
  await setCtx(both); await wait(300);
  const p1 = await rect('.hud-chip[data-b="12"]');
  if (!(await seen('.hud-chip.called[data-b="8"]'))) fail("HOME tipped too: its chip did not come");
  if (Math.abs(p0[0] - p1[0]) > 0.5 || Math.abs(p0[1] - p1[1]) > 0.5) fail("HOME's tip came: PLAY moved from " + p0 + " to " + p1);
  await shot("844-lesson-two-tips");
  // the tabs are never under a called control (a tap on a tab must open its side)
  await wait(250);
  const under = await js(`[...document.querySelectorAll(".hud-tab")].filter((t) => { const a = t.getBoundingClientRect(); return [...document.querySelectorAll(".hud-chip.called, .hud-knob.called, .hud-oct.called")].some((c) => { const b = c.getBoundingClientRect(); return b.left < a.right && b.right > a.left && b.top < a.bottom && b.bottom > a.top; }); }).length`);
  if (under) fail("a tab lies under a called control");
  await tap(".hud-tab.r");
  if (!(await has(".hud-rail.r", "open"))) fail("two tips on the right: a tap on the right tab did not open the side");
  await js(`${H}.rail("right", false), 1`); await wait(260);
  // no longer asked: gone
  await setCtx(LESSON("home")); await wait(350);
  if (await seen('.hud-chip.called[data-b="12"]')) fail("PLAY no longer asked: its chip stays");
  const h1 = await rect('.hud-chip[data-b="8"]');
  if (Math.abs(h1[1] - (await rect('.hud-chip[data-b="8"]'))[1]) > 0.5) fail("HOME moved");
  // done: pressed, and the game takes its tip down (the game says when a thing is done; the chip never guesses)
  await clear();
  await tap('.hud-chip.called[data-b="8"]', 140);
  if (!(await pressedEver(8))) fail("a tap on HOME's tipped chip did not press HOME");
  if (!(await seen('.hud-chip.called[data-b="8"]'))) fail("HOME pressed but still asked for: its chip went (it must stay while the game asks)");
  await setCtx(LESSON("none")); await wait(350);
  if (await seen('.hud-chip.called[data-b="8"]')) fail("HOME done (the tip gone): its chip stays");
  ok("a tipped chip comes at once at its home with no rail, outlasts 10 s, does not move when a second tip comes, stays while asked, goes when done / no longer asked");
  // swiped away: unpressed, gone for that tip, back for the next
  await setCtx(LESSON("play")); await wait(300);
  await clear();
  const c = centre(await rect('.hud-chip.called[data-b="12"]'));
  await touch("touchStart", [c]);
  for (let i = 1; i <= 6; i++) { await touch("touchMove", [[c[0] + i * 9, c[1]]]); await wait(12); }
  await touch("touchEnd", []); await wait(400);
  if (await pressedEver(12)) fail("PLAY flicked toward its edge: it was pressed");
  if (await seen('.hud-chip.called[data-b="12"]')) fail("PLAY flicked toward its edge: it did not go");
  await setCtx({ ...LESSON("play"), id: "lesson:play2" }); await wait(300);
  if (await seen('.hud-chip.called[data-b="12"]')) fail("PLAY swiped away: it came back while the same tip stays");
  await tap(".hud-tab.r");
  if (!(await seen('.hud-rail.r .hud-chip[data-b="12"]'))) fail("PLAY swiped away: the tab does not reach it");
  await js(`${H}.rail("right", false), 1`); await wait(260);
  await setCtx(LESSON("none")); await wait(100); await setCtx(LESSON("play")); await wait(300);
  if (!(await seen('.hud-chip.called[data-b="12"]'))) fail("PLAY's tip again (after it fell): its chip did not come back");
  ok("a tipped chip flicked toward its edge goes unpressed and stays away for that tip (the tab still reaches it); the next tip brings it back");
  // a tapped chip at rest still presses (it waits 90 ms for a flick)
  await clear(); await tap('.hud-chip.called[data-b="12"]', 40); await wait(100);
  if (!(await pressedEver(12))) fail("a quick tap on a called chip did not press it");
  ok("a quick tap (40 ms) on a called chip still presses its button");
}

// ---- a tipped knob, the keys asked for; QUIET and HIDDEN; no entry chips beside a tip
{
  await setCtx(LESSON("knob")); await wait(300);
  if (!(await seen('.hud-rail.l .hud-knob.called[data-e="2"]'))) fail("KNOB 1 tipped: its wheel did not show on the left");
  const k = await rect('.hud-knob[data-e="2"]');
  if (k[3] < 100 || k[2] < 60) fail("the lesson's one knob is not a tall wheel: " + k);
  await shot("844-lesson-tip-knob");
  await clear();
  const kc = centre(k);
  await touch("touchStart", [kc]);
  for (let i = 1; i <= 4; i++) { await touch("touchMove", [[kc[0], kc[1] - i * 9]]); await wait(16); }
  await touch("touchEnd", []);
  if ((await js("log.filter((e) => e[0] === 'e' && e[1] === 2).reduce((a, e) => a + e[2], 0)")) !== 4) fail("the tipped wheel did not turn KNOB 1 by 4");
  await setCtx(LESSON("keys")); await wait(400);
  if (!(await has(".hk-half.r", "on")) || (await has(".hk-half.l", "on"))) fail("the keys asked for: the layout's right half did not come alone");
  if (await seen('.hud-knob.called[data-e="2"]')) fail("the knob's tip over: its wheel stays");
  await shot("844-lesson-tip-keys");
  await tap(".hud-tab.r");
  const rr = await rect(".hud-rail.r"), kr = await rect(".hk-half.r");
  if (rr[1] + rr[3] > kr[1] + 0.5) fail("the right side open over its keys: the panel reaches into the keys (" + (rr[1] + rr[3]) + " > " + kr[1] + ")");
  await shot("844-lesson-keys-rail-open");
  await js(`${H}.rail("right", false), 1`); await wait(260);
  await js(`${H}.setPref("level", "quiet"), 1`); await setCtx(LESSON("play")); await wait(300);
  if (!(await seen('.hud-chip.called[data-b="12"]'))) fail("QUIET: a tipped chip did not come");
  await js(`${H}.setPref("level", "hidden"), 1`); await wait(300);
  if (await seen('.hud-chip.called[data-b="12"]')) fail("HIDDEN: a tipped chip came");
  await js(`${H}.setPref("level", "auto"), 1`);
  const t2 = TITLE(true); t2.buttons[12] = B("WAKE ROCK", 1);   // (the language tip; PLAY lowered to prio 1 as hud_ctx.js does beside a tip)
  await setCtx(t2); await wait(300);
  if (!(await seen('.hud-oct.called'))) fail("the title's language tip: OCT- OCT+ did not come");
  if (await seen('.hud-chip.called[data-b="12"]')) fail("the title with a tip: PLAY (prio 1, not asked) came beside it");
  // H8's title layout: OCT- at the left, OCT+ and PLAY at the right, as the title draws them - two chips, one each side
  await setCtx({ ...t2, id: "title2", layout: { name: "title", left: { knobs: [], under: "buttons", buttons: [0] }, right: { knobs: [], under: "buttons", buttons: [1, 12] } } }); await wait(300);
  if ((await js(`[${H}.homeSide("b0"), ${H}.homeSide("b1")].join()`)) !== "l,r") fail("the title layout: OCT- / OCT+ not split left / right");
  if (!(await seen('.hud-rail.l .hud-chip.called[data-b="0"]')) || !(await seen('.hud-rail.r .hud-chip.called[data-b="1"]'))) fail("the title layout's language tip: OCT- left and OCT+ right did not both come");
  // a breathing light alone, on a button the context does not offer, brings no chip (H8: OCT breathes after the tip)
  await setCtx({ ...TITLE(false), id: "title3", buttons: { 0: B("LANGUAGE"), 1: B("LANGUAGE"), 12: B("WAKE ROCK", 2, { tip: true }) } });
  await js("fm.leds(0, 0, 0, 3), 1"); await wait(300);
  if (await seen('.hud-oct.called')) fail("OCT breathing, not offered and not tipped: its chips came");
  await js("fm.leds(0, 0, 0, 0), 1");
  await shot("844-title-language-tip");
  ok("a tipped knob's wheel (tall, alone on the left) turns; the keys asked for bring the layout's half; the side opened ends above its keys; QUIET shows tips, HIDDEN does not; prio 1 beside a tip does not come; the title layout splits OCT- left, OCT+ right; a breathing light alone on an unoffered button brings nothing");
}

// ---- the layout shapes: every knob at least 44 px and on the window, at two phone sizes
async function shapes(w, h) {
  await view(w, h);
  const knobsOk = async (where) => {
    const bad = await js(`[...document.querySelectorAll(".hud-rail.open .hud-knob")].map((n) => n.getBoundingClientRect()).filter((r) => Math.min(r.width, r.height) < 44 || r.top < 0 || r.bottom > innerHeight + 0.5 || r.left < 0 || r.right > innerWidth).length`);
    if (bad) fail(`${w} x ${h} ${where}: ${bad} knobs smaller than 44 px or off the window`);
    const chips = await js(`[...document.querySelectorAll(".hud-rail.open .hud-chip, .hud-rail.open .hud-tool, .hud-rail.open .hud-more")].map((n) => n.getBoundingClientRect()).filter((r) => r.width && (Math.min(r.width, r.height) < 43.5 || r.bottom > innerHeight + 0.5 || r.top < 0)).length`);
    if (chips) fail(`${w} x ${h} ${where}: ${chips} buttons smaller than 44 px or off the window`);
  };
  const both = async (name) => { await js(`${H}.rail("left", true), ${H}.rail("right", true), 1`); await wait(300); await knobsOk(name); await shot(`${w}-${name}`); await js(`${H}.rail("left", false), ${H}.rail("right", false), 1`); await wait(260); };
  await setCtx(LESSON("keys")); await wait(300); await both("lesson-1knob-keys");
  const s = await js(`[${H}.homeSide("e2"), ${H}.homeSide("b12")].join()`);
  if (s !== "l,r") fail(`${w} x ${h}: the lesson: KNOB 1 and PLAY on ` + s);
  await setCtx(FOUR); await wait(300); await both("four-knobs-right-buttons-left");
  if ((await js(`${H}.layout().knobs`)) !== "right" || (await js(`${H}.homeSide("b3")`)) !== "l") fail(`${w} x ${h}: 4 knobs right + buttons left came out as ` + JSON.stringify(await js(`${H}.layout()`)));
  await js(`${H}.rail("knobs", true), 1`); await wait(300);
  const n4 = await js(`document.querySelectorAll(".hud-rail.r.open .hud-knob").length`);
  if (n4 !== 4) fail(`${w} x ${h}: four knobs on the right: ` + n4);
  await js(`${H}.rail("knobs", false), 1`);
  await setCtx(SEVEN); await wait(300); await both("seven-knobs-3-4");
  const n = await js(`[document.querySelectorAll(".hud-rail.l .hud-knob").length, document.querySelectorAll(".hud-rail.r .hud-knob").length].join()`);
  if (n !== "3,4") fail(`${w} x ${h}: seven knobs split ` + n);
  await js(`${H}.setPref("knobs", "right"), 1`);
  await setCtx(LESSON("keys")); await wait(400); await both("lesson-mirrored");
  const m = await js(`[${H}.homeSide("e2"), ${H}.homeSide("b12"), document.querySelector(".hk-half.l").classList.contains("on")].join()`);
  if (m !== "r,l,true") fail(`${w} x ${h}: the lesson mirrored: KNOB 1, PLAY, left keys = ` + m);
  await js(`${H}.setPref("knobs", "left"), 1`);
  ok(`${w} x ${h}: the layouts 1 knob left + keys right, 4 knobs right + buttons left, 7 knobs 3 + 4 and the first mirrored: every knob and button at least 44 px and on the window`);
}
await shapes(844, 390);
await shapes(667, 375);
await view(844, 390);

// ---- a layout switch under a held button: the chip stays under the finger, held, and lets go with it
{
  await setCtx(FOUR); await wait(300);
  await js(`${H}.rail("buttons", true), 1`); await wait(300);
  await clear();
  const r0 = await rect('.hud-rail.open .hud-chip[data-b="2"]'), c = centre(r0);
  await touch("touchStart", [c]); await wait(150);
  if (!((await btns()) >> 2 & 1)) fail("FX held on its chip: not down");
  // the screen changes to one whose layout has FX's chip elsewhere
  await setCtx({ ...SEVEN, buttons: { ...SEVEN.buttons, 2: B("EFFECT") } }); await wait(300);
  const r1 = await js(`(() => { const e = document.elementFromPoint(${c[0]}, ${c[1]}); return e && e.closest(".hud-chip") ? e.closest(".hud-chip").dataset.b : null; })()`);
  if (r1 !== "2") fail("the layout switched under a held FX: the finger is no longer on FX's chip (" + r1 + ")");
  if (!((await btns()) >> 2 & 1)) fail("the layout switched under a held FX: FX let go");
  // (the new layout comes at once round the held chip - GLO held brings the quick mix, which lasts only while held)
  if ((await js(`${H}.layout().name`)) !== "machine-seven") fail("the new layout did not come while FX was held");
  // (the held side stays as it was; the other side has the new layout's knobs, for the other hand)
  if ((await js(`[...document.querySelectorAll(".hud-rail.r .hud-knob")].length`)) !== 7) fail("FX held through the switch: the other side does not have the new layout's seven knobs");
  await shot("844-switch-under-held");
  await touch("touchEnd", []); await wait(300);
  if ((await btns()) >> 2 & 1) fail("the finger lifted after the switch: FX stuck down");
  const n = await js(`[document.querySelectorAll(".hud-rail.l .hud-knob").length, document.querySelectorAll(".hud-rail.r .hud-knob").length].join()`);
  if (n !== "3,4") fail("after the finger lifted the whole new layout did not come (knobs " + n + ")");
  await js(`${H}.rail("left", false), ${H}.rail("right", false), 1`);
  ok("a layout switch under a held button: the held side stays as it is (the chip under the finger, held, letting go with it), the other side takes the new layout's knobs at once; on lift the whole new layout comes");
}

// ---- OPACITY: 75 % by default; the slider from 10 % to 100 %; kept; the sheet not dimmed
{
  const op = () => js(`+getComputedStyle(document.querySelector(".hud-rail.r")).opacity`);
  if (Math.abs((await op()) - 0.75) > 0.001) fail("the HUD's opacity by default: " + (await op()));
  await setCtx(CAVE); await wait(200);
  await js(`${H}.rail("buttons", true), 1`); await wait(260);
  await tap('.hud-rail.open .hud-tool[data-tool="settings"]');
  const sl = await rect(".hud-slider");
  if (!sl || sl[3] < 44) fail("TOUCH CONTROLS: no OPACITY slider 44 px high (" + sl + ")");
  const box = await js(`(() => { const r = document.querySelector(".hud-box").getBoundingClientRect(); return r.top >= 0 && r.bottom <= innerHeight; })()`);
  if (!box) fail("TOUCH CONTROLS with OPACITY does not fit 844 x 390");
  if ((await js(`document.querySelector(".hud-val").textContent`)) !== "75 %") fail("the slider does not show 75 %");
  await shot("844-settings-opacity-75");
  const tr = await rect(".hud-track");
  const drag = async (x) => { const y = tr[1] + tr[3] / 2, th = await rect(".hud-thumb"); await touch("touchStart", [centre(th)]); for (let i = 1; i <= 8; i++) { await touch("touchMove", [[th[0] + th[2] / 2 + (x - th[0] - th[2] / 2) * i / 8, y]]); await wait(16); } await touch("touchEnd", []); await wait(150); };
  await drag(tr[0] - 30);
  if ((await js(`${H}.pref("opacity")`)) !== 10 || Math.abs((await op()) - 0.1) > 0.001) fail("the slider dragged to its left end: " + (await js(`${H}.pref("opacity")`)) + " / " + (await op()));
  if (+(await js(`getComputedStyle(document.querySelector(".hud-sheet")).opacity`)) !== 1) fail("at 10 % the settings sheet is dimmed");
  await shot("844-settings-opacity-10");
  await drag(tr[0] + tr[2] + 30);
  if ((await js(`${H}.pref("opacity")`)) !== 100 || Math.abs((await op()) - 1) > 0.001) fail("the slider dragged to its right end: " + (await js(`${H}.pref("opacity")`)));
  await shot("844-settings-opacity-100");
  await tapAt(tr[0] + tr[2] * 0.5, tr[1] + tr[3] / 2); await wait(100);
  const mid = await js(`${H}.pref("opacity")`);
  if (mid !== 55) fail("a tap in the slider's middle: " + mid + " (want 55)");
  await tap(".hud-sheethead .hud-tool");
  await js(`${H}.rail("left", false), ${H}.rail("right", false), 1`); await wait(260);
  await setCtx(LESSON("play")); await wait(300);
  await shot("844-opacity-55-tip");
  await js(`${H}.setPref("opacity", 10), 1`); await wait(100); await shot("844-opacity-10-tip");
  await js(`${H}.setPref("opacity", 100), 1`); await wait(100); await shot("844-opacity-100-tip");
  await js(`${H}.setPref("opacity", 55), 1`);
  await load();
  if ((await js(`${H}.pref("opacity")`)) !== 55) fail("OPACITY not kept across a reload");
  ok("OPACITY: 75 % by default; the slider (44 px high, its value shown) reaches 10 % and 100 %, a tap sets it, kept across a reload; the sheet is not dimmed");
}

clearTimeout(timer);
cleanup();
console.log("hud_layout: all passed");
process.exit(0);
