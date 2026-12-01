// SPDX-License-Identifier: GPL-3.0-only
// The emulator's panel (web/emu/panel.js) in a real browser: headless Chrome, driven over its DevTools protocol, with
// a page that mounts the panel alone and writes down what it reports. It checks
//   the BIG SCREEN's knobs: all but MASTER, SELECT PRESETS ALGORITHM left of the screen and KNOB 1-4 right of it, a drag
//     and a wheel turn them as the panel's do; in a narrow upright window and a low wide one they are all still on the
//     screen, uncovered, and a finger turns one;
//   stirring the plate: the mouse held and moved along the keys presses each key it comes onto and lets go the one it
//     leaves, on the panel and on the big screen's strip; two fingers stroke on their own at once; the page neither
//     scrolls nor selects text while a finger is on the keys;
//   the drawn screen touched (docs/TOUCH.md): in BIG SCREEN and FULL SCREEN, the mouse and fingers on the picture reach
//     the game in its own 240 pixels, several at once, a finger slid off the picture still its own until it comes up;
//     a ring where a finger is, teal on something and grey on nothing; a double click on the picture plays, on the black
//     at the sides leaves FULL SCREEN; a finger held on nothing there brings the controls back; the finger drawn
//     tapping the first times BIG SCREEN opens.
//   the wide picture (docs/WIDE.md): BIG SCREEN in a 1600 x 900 window asks the game for a margin and shows a picture
//     wider than 240 (the page here answers as the game does), as wide as the room it has; a finger in a side is told
//     below 0; at 375 x 740 (an upright phone) and outside BIG SCREEN the picture stays 240 square.
//   node tests/panel_test.mjs            (after web/emu/build.sh; Chrome from $CHROME, or found where it usually is)
//   SHOTS=dir node tests/panel_test.mjs  also keeps a picture of the big screen in each window size there
import { readFileSync, writeFileSync, mkdtempSync, rmSync, existsSync } from "node:fs";
import { createServer } from "node:http";
import { spawn, execFileSync } from "node:child_process";
import { tmpdir } from "node:os";
import { join } from "node:path";

const fail = (m) => { console.error("FAIL", m); cleanup(); process.exit(1); };
export function findChrome() {
  if (process.env.CHROME) return process.env.CHROME;
  for (const p of ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/Applications/Chromium.app/Contents/MacOS/Chromium"]) if (existsSync(p)) return p;
  for (const n of ["google-chrome", "google-chrome-stable", "chromium", "chromium-browser"]) {
    try { return execFileSync("sh", ["-c", "command -v " + n]).toString().trim() || null; } catch { /* not this one */ }
  }
  return null;
}
if (process.argv[2] === "--find") { const c = findChrome(); if (c) console.log(c); process.exit(c ? 0 : 1); }

const PAGE = `<!doctype html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<style>body{margin:0;background:#111;color:#ccc;height:3000px}</style></head><body>
<p id="words">Some words a finger could select, and a page long enough to scroll.</p><div id="fm"></div>
<script type="module">
import { mountFm1, FM1_CSS } from "./panel.js";
document.head.appendChild(Object.assign(document.createElement("style"), { textContent: FM1_CSS }));
window.log = [];
const board = (w) => Uint16Array.from({ length: w * 240 }, (_, i) => ((i % w >> 4) + (i / (16 * w) | 0)) & 1 ? 0x18e7 : 0x3a2c);   // (a board, to see the screen by)
window.fm = mountFm1(document.getElementById("fm"), { buttons: (m) => log.push(["b", m]), keys: (m) => log.push(["k", m]),
  enc: (id, n) => log.push(["e", id, n]), touch: (id, ph, x, y) => log.push(["t", id, ph, x, y]), bigOff() {},
  wide: (m) => { log.push(["w", m]); fm.screen(board(240 + 2 * m), 240 + 2 * m); } });   // (as the game answers: a picture that wide)
fm.screen(board(240));
window.ready = true;
</script></body></html>`;
const panelJs = readFileSync("build/emu/panel.js");
const server = createServer((q, r) => {
  if (q.url === "/" || q.url.startsWith("/?")) { r.writeHead(200, { "content-type": "text/html" }); r.end(PAGE); }
  else if (q.url === "/panel.js") { r.writeHead(200, { "content-type": "text/javascript" }); r.end(panelJs); }
  else { r.writeHead(404); r.end(); }
});
await new Promise((ok) => server.listen(0, "127.0.0.1", ok));
const url = `http://127.0.0.1:${server.address().port}/`;

const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-panel-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run",
  "--no-default-browser-check", "--disable-gpu", "--hide-scrollbars", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
const timer = setTimeout(() => fail("timed out"), 60000);
const wsBrowser = await new Promise((ok, no) => {
  let err = "";
  chrome.stderr.on("data", (d) => { err += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(err); if (m) ok(m[1]); });
  chrome.on("exit", (c) => no(new Error("Chrome left with " + c + ": " + err.slice(0, 400))));
}).catch((e) => fail(e.message));
const port = new URL(wsBrowser).port;
let target = null;
for (let i = 0; i < 50 && !target; i++) {
  const list = await (await fetch(`http://127.0.0.1:${port}/json/list`)).json();
  target = list.find((t) => t.type === "page");
  if (!target) await new Promise((r) => setTimeout(r, 100));
}
if (!target) fail("no page in Chrome");

// the DevTools protocol, a call at a time
const ws = new WebSocket(target.webSocketDebuggerUrl);
await new Promise((ok, no) => { ws.onopen = ok; ws.onerror = () => no(new Error("no DevTools socket")); });
let seq = 0; const waiting = new Map();
ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); } };
const cdp = (method, params = {}) => new Promise((ok, no) => {
  const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : ok(d.result)));
  ws.send(JSON.stringify({ id, method, params }));
});
const js = async (expr) => {
  const r = await cdp("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true });
  if (r.exceptionDetails) fail("page: " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text));
  return r.result.value;
};
const frame = () => js("new Promise((r) => requestAnimationFrame(() => requestAnimationFrame(() => r(1))))");
async function view(w, h, mobile) {
  await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: mobile ? 2 : 1, mobile: !!mobile });
  await cdp("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
  await frame();
}
await cdp("Page.enable"); await cdp("Runtime.enable");
await view(1280, 800);
await cdp("Page.navigate", { url });
for (let i = 0; i < 100 && !(await js("!!window.ready")); i++) await new Promise((r) => setTimeout(r, 50));
if (!(await js("!!window.ready"))) fail("the page did not mount the panel");

const mouse = (type, x, y, extra = {}) => cdp("Input.dispatchMouseEvent", { type, x, y, button: "left", buttons: type === "mouseReleased" ? 0 : 1, clickCount: 1, pointerType: "mouse", ...extra });
const touch = (type, pts) => cdp("Input.dispatchTouchEvent", { type, touchPoints: pts.map(([x, y], i) => ({ x, y, id: i, radiusX: 4, radiusY: 4, force: 1 })) });
const clear = () => js("log.length = 0, 1");
const rect = (sel) => js(`(() => { const r = document.querySelector(${JSON.stringify(sel)}).getBoundingClientRect(); return [r.left, r.top, r.width, r.height]; })()`);
const centre = (r) => [r[0] + r[2] / 2, r[1] + r[3] / 2];
// the keys pressed, in order, from the masks the panel reported (a key counts when its bit comes on)
const pressed = async () => { const log = await js("log.filter((e) => e[0] === 'k').map((e) => e[1])"); const out = []; let was = 0;
  for (const m of log) { for (let k = 0; k < 27; k++) if ((m >> k & 1) && !(was >> k & 1)) out.push(k); was = m; } return { out, last: was, log }; };
const encs = async (id) => (await js(`log.filter((e) => e[0] === 'e' && e[1] === ${id}).reduce((a, e) => a + e[2], 0)`));
const shot = async (name) => { if (!process.env.SHOTS) return; const r = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(process.env.SHOTS, name + ".png"), Buffer.from(r.data, "base64")); };
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];
const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);

// ---- the big screen's knobs, a wide window
async function knobsReachable(where) {
  const r = await js(`(() => {
    const scr = document.querySelector(".fm1-screen").getBoundingClientRect(), strip = document.querySelector(".fm1-strip").getBoundingClientRect();
    const over = (a, b) => a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom;
    return [...document.querySelectorAll(".fm1-bk")].map((n) => { const d = n.firstChild.getBoundingClientRect(), x = d.left + d.width / 2, y = d.top + d.height / 2;
      const hit = document.elementFromPoint(x, y)?.closest(".fm1-bk");
      return { id: +n.dataset.knob, name: n.textContent, x, y, w: d.width, inside: d.left >= 0 && d.top >= 0 && d.right <= innerWidth && d.bottom <= innerHeight,
        clear: !over(d, scr) && !over(d, strip), hit: hit === n, left: x < scr.left, right: x > scr.right, below: y > scr.bottom }; });
  })()`);
  if (r.length !== 7) fail(where + ": " + r.length + " knobs, not 7");
  if (!same(r.map((k) => k.id).sort(), [0, 1, 2, 3, 4, 5, 6])) fail(where + ": the knobs are " + r.map((k) => k.name).join(", "));
  for (const k of r) {
    if (!k.inside || !k.clear || !k.hit) fail(where + ": " + JSON.stringify(k));
    if (k.w < 28) fail(where + ": " + k.name + " is only " + k.w + " px across");
  }
  return r;
}
await js("fm.big(true), 1"); await frame();
let ks = await knobsReachable("1280 x 800");
await shot("big-1280x800");
for (const k of ks) if ([0, 6, 1].includes(k.id) ? !k.left : !k.right) fail("1280 x 800: " + k.name + " is on the wrong side of the screen");
console.log("big screen, 1280 x 800: SELECT, PRESETS, ALGO at the left; KNOB 1-4 at the right; no MASTER");
const k2 = ks.find((k) => k.id === 3), sel = ks.find((k) => k.id === 0);
await clear();
await mouse("mousePressed", k2.x, k2.y);
for (let i = 1; i <= 5; i++) await mouse("mouseMoved", k2.x + i * 9, k2.y);
await mouse("mouseReleased", k2.x + 45, k2.y);
if ((await encs(3)) !== 5) fail("dragging KNOB 2 right by 45 px gave " + (await encs(3)) + " detents, not 5");
if (!(await js("document.querySelector('.fm1-bk[data-knob=\"3\"]').classList.contains('on')"))) fail("KNOB 2 is not the arrows' knob after being turned");
await cdp("Input.dispatchMouseEvent", { type: "mouseWheel", x: sel.x, y: sel.y, deltaX: 0, deltaY: -100 });
await cdp("Input.dispatchMouseEvent", { type: "mouseWheel", x: sel.x, y: sel.y, deltaX: 0, deltaY: -100 });
await frame();
if ((await encs(0)) !== 2) fail("two wheel turns up on SELECT gave " + (await encs(0)));
await js("fm.layout('computer'), 1"); await frame();
const caps = await js("[...document.querySelectorAll('.fm1-bk b')].map((b) => getComputedStyle(b).display !== 'none' && b.textContent)");
if (caps.some((c) => !c)) fail("COMPUTER KEYS: a big-screen knob shows no key");
await js("fm.layout('fm1'), 1");
console.log("big screen: a drag (5 detents) and the wheel (2) turn the knobs; their computer keys show with COMPUTER KEYS");

// ---- stirring the plate with the mouse, the big screen's strip
async function strokeMouse(keys, where) {
  const pts = []; for (const k of keys) pts.push(centre(await rect(`.fm1-strip [data-k="${k}"]`)));
  await clear();
  await mouse("mousePressed", ...pts[0]);
  for (let i = 1; i < pts.length; i++) await mouse("mouseMoved", ...pts[i]);   // (one jump a key: the line between is walked)
  await mouse("mouseReleased", ...pts[pts.length - 1]);
  return pressed();
}
{
  const want = WHITE.slice(0, 6);
  const a = await js(`(() => { const r0 = document.querySelector('.fm1-strip [data-k="0"]').getBoundingClientRect(), r1 = document.querySelector('.fm1-strip [data-k="9"]').getBoundingClientRect(); return [r0.left + r0.width / 2, r0.top + r0.height / 2, r1.left + r1.width / 2]; })()`);
  await clear();
  await mouse("mousePressed", a[0], a[1]); await mouse("mouseMoved", a[2], a[1]); await mouse("mouseReleased", a[2], a[1]);   // one long jump
  const p = await pressed();
  if (!same(p.out, want) || p.last !== 0) fail("the big screen's strip, the mouse from the first white key to the sixth in one move: pressed " + p.out + " (want " + want + "), left " + p.last);
  if (p.log.some((m) => m & (m - 1))) fail("the strip: two keys down at once under one mouse");
  const q = await strokeMouse([0, 1, 2, 3, 4], "the strip");
  if (!same(q.out.filter((k) => [0, 1, 2, 3, 4].includes(k)), [0, 1, 2, 3, 4]) || q.last !== 0) fail("the strip, up and down the two rows: " + q.out);
  console.log("big screen's strip: the mouse held across six keys pressed and let go each in turn (" + p.out.join(" ") + "), across both rows too");
}

// ---- two fingers on the strip, each on its own
{
  const r = async (k) => centre(await rect(`.fm1-strip [data-k="${k}"]`));
  const a0 = await r(0), a1 = await r(6), b0 = await r(16), b1 = await r(11);
  await clear();
  await touch("touchStart", [a0, b0]);
  let both = false;
  for (let i = 1; i <= 12; i++) {
    const t = i / 12;
    await touch("touchMove", [[a0[0] + (a1[0] - a0[0]) * t, a0[1]], [b0[0] + (b1[0] - b0[0]) * t, b0[1]]]);
    const m = await js("fm1last = log.filter((e) => e[0] === 'k').at(-1)?.[1] ?? 0");
    if (m && (m & (m - 1))) both = true;
  }
  await touch("touchEnd", []);
  const p = await pressed();
  const A = p.out.filter((k) => k <= 6), B = p.out.filter((k) => k >= 11);
  if (!same(A, [0, 2, 4, 6]) || !same(B, [16, 14, 12, 11])) fail("two fingers on the strip: " + p.out + " (want 0 2 4 6 and 16 14 12 11)");
  if (!both) fail("two fingers on the strip: never two keys down at once");
  if (p.last !== 0) fail("two fingers lifted, keys still down: " + p.last);
  console.log("two fingers on the strip: one stroked 0 2 4 6 while the other stroked 16 14 12 11, both down at once");
}

// ---- the panel itself: the mouse, and a finger that must not scroll the page
await js("fm.big(false), 1"); await frame();
{
  const pt = async (k) => js(`(() => { const r = document.querySelector('svg [data-k="${k}"] rect').getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height * 0.8]; })()`);
  const s = await pt(0), e = await pt(7);
  await clear();
  await mouse("mousePressed", ...s); await mouse("mouseMoved", (s[0] + e[0]) / 2, s[1]); await mouse("mouseMoved", ...e); await mouse("mouseReleased", ...e);
  let p = await pressed();
  if (!same(p.out, [0, 2, 4, 6, 7]) || p.last !== 0) fail("the panel, the mouse along the white keys: " + p.out);
  await mouse("mousePressed", ...s); await mouse("mouseMoved", s[0], s[1] - 400); await mouse("mouseMoved", ...e); await mouse("mouseReleased", ...e);
  p = await pressed();
  if (p.out.at(-1) !== 7 || p.last !== 0) fail("the panel, off the keys and back on: " + p.out);
  const y0 = await js("scrollY");
  await clear();
  await touch("touchStart", [s]);
  for (let i = 1; i <= 10; i++) await touch("touchMove", [[s[0] + (e[0] - s[0]) * i / 10, s[1] - i * 30]]);
  await touch("touchEnd", []);
  await frame();
  const after = await js("[scrollY, getSelection().toString()]");
  if (after[0] !== y0) fail("a finger stroking the panel's keys scrolled the page by " + (after[0] - y0));
  if (after[1]) fail("a finger stroking the panel's keys selected text: " + after[1]);
  p = await pressed();
  if (p.out[0] !== 0 || p.last !== 0) fail("the panel, a finger: " + p.out);
  console.log("panel: the mouse stroked 0 2 4 6 7, off the keys and back on; a finger stroked " + p.out.join(" ") + " up the page without scrolling it or selecting text");
}

// ---- the drawn screen, touched: the big screen, then FULL SCREEN
async function screenTouch(where) {
  const cw = await js("document.querySelector('.fm1-screen').width"), m = (cw - 240) / 2;   // (the wide picture: its margin)
  const sr = await rect(".fm1-screen"), at = (x, y) => [sr[0] + (x + m) * sr[2] / cw, sr[1] + y * sr[3] / 240];
  const ts = async () => js("log.filter((e) => e[0] === 't')");
  const near = (e, ph, x, y) => e && e[2] === ph && Math.abs(e[3] - x) < 1.2 && Math.abs(e[4] - y) < 1.2;
  await clear();
  await mouse("mousePressed", ...at(60, 120)); await mouse("mouseMoved", ...at(100, 130));
  await mouse("mouseMoved", sr[0] - 40, ...at(0, 130).slice(1));   // (off the picture, the button still down)
  await mouse("mouseReleased", sr[0] - 40, at(0, 130)[1]);
  let t = await ts();
  if (!near(t[0], 0, 60, 120) || !near(t[1], 1, 100, 130) || t.at(-1)?.[2] !== 2 || !(t.at(-1)[3] < 0)) fail(where + ": the mouse on the picture: " + JSON.stringify(t));
  if (new Set(t.map((e) => e[1])).size !== 1) fail(where + ": one mouse, several fingers: " + JSON.stringify(t));
  // two fingers at once, each its own; one slides off the picture and is still its own until it comes up
  await clear();
  await touch("touchStart", [at(40, 200), at(200, 60)]);
  for (let i = 1; i <= 6; i++) await touch("touchMove", [at(40 + i * 10, 200), [sr[0] + sr[2] + i * 20, at(0, 60)[1]]]);
  await touch("touchEnd", []);
  t = await ts();
  const ids = [...new Set(t.map((e) => e[1]))];
  if (ids.length !== 2) fail(where + ": two fingers reached the game as " + ids.length);
  const [fa, fb] = ids.map((id) => t.filter((e) => e[1] === id));
  if (fa[0][2] !== 0 || fb[0][2] !== 0 || fa.at(-1)[2] !== 2 || fb.at(-1)[2] !== 2) fail(where + ": the two fingers' phases: " + JSON.stringify(t));
  const off = [fa, fb].find((f) => f.some((e) => e[3] > 240));
  if (!off) fail(where + ": the finger slid off the picture to the right stopped being reported");
  // the ring: teal where the game says the finger landed on something, grey where on nothing
  await js("window.__fm1test = 1");
  await touch("touchStart", [at(120, 120)]);
  const id = (await ts()).at(-1)[1];
  await js(`fm.touchHit(${id}, 6), 1`); await frame();
  const px = await js("(() => { const c = document.querySelector('.fm1-screen').getContext('2d').getImageData(" + (129 + m) + ", 120, 1, 1).data; return [c[0], c[1], c[2]]; })()");
  if (!(px[1] > 150 && px[2] > 150 && px[0] < 180)) fail(where + ": no teal ring round a finger on something (" + px + ")");
  await js(`fm.touchHit(${id}, 0), 1`); await frame();
  const grey = await js("(() => { const d = document.querySelector('.fm1-screen').getContext('2d').getImageData(" + (110 + m) + ", 110, 21, 21).data; let n = 0; for (let i = 0; i < d.length; i += 4) if (Math.abs(d[i] - 0x8a) < 30 && Math.abs(d[i + 1] - 0x91) < 30 && Math.abs(d[i + 2] - 0x9c) < 30) n++; return n; })()");
  if (grey < 6) fail(where + ": no grey ring round a finger on nothing");
  await touch("touchEnd", []);
  return t;
}
{
  const n0 = await js("+localStorage.getItem('fm-arcave-emu-touch-hint') || 0");
  await js("fm.big(false), fm.big(true), 1"); await frame();
  if ((await js("+localStorage.getItem('fm-arcave-emu-touch-hint') || 0")) !== n0 + 1) fail("BIG SCREEN opened: the finger drawn tapping was not counted");
  await screenTouch("big screen");
  await shot("touch-big");
  // O21 (Ben): the hint's hand is the pointing hand of his reference, drawn on a blank canvas and looked at: its
  // fingertip light with the dark outline over it and the light halo over that; nothing beside the raised finger
  // over the curled ones; the curled fingers and the tucked thumb light; the palm's flat base outlined
  const hand = await js(`(async () => { const m = await import("./panel.js"); const c = document.createElement("canvas"); c.width = c.height = 80;
    const g = c.getContext("2d"); m.pointingHand(g, 30, 10, 1); const px = (x, y) => Array.from(g.getImageData(x, y, 1, 1).data);
    return { tip: px(30, 13), above: px(30, 9), halo: px(30, 7), beside: px(40, 12), curled: px(38, 33), thumb: px(21, 44), base: px(40, 58), under: px(40, 63) }; })()`);
  const hLight = (p) => p[3] > 200 && p[0] > 200, hDark = (p) => p[3] > 200 && p[0] < 60, hClear = (p) => p[3] < 20;
  if (!hLight(hand.tip) || !hDark(hand.above) || !(hand.halo[3] > 60 && hand.halo[0] > 120) || !hClear(hand.beside) || !hLight(hand.curled) || !hLight(hand.thumb) || !hDark(hand.base) || !hClear(hand.under))
    fail("the touch hint's hand is not the pointing hand: " + JSON.stringify(hand));
  console.log("the touch hint's hand (O21): Ben's pointing hand, light inside a thick dark outline with a light halo, first finger up, three curled, the thumb tucked");
  console.log("the drawn screen, big screen: the mouse and two fingers at once reach the game in its 240 pixels; slid off it, still the same finger until up; teal and grey rings");
  await js("document.querySelector('.fm1-full').click(), 1"); await frame();
  if (!(await js("document.getElementById('fm').classList.contains('full')"))) fail("FULL SCREEN did not come on");
  {   // (2026-12-01, Ben) the note on going in: touch not all tested, report on the Patreon; a tap takes it away, once a visit
    const note = await js("(() => { const n = document.querySelector('.fm1-fullnote'); return n ? n.textContent + ' | ' + n.querySelector('a').getAttribute('href') : ''; })()");
    if (!/NOT ALL TESTED/.test(note) || !/MYSTIC ARCAVE PATREON/.test(note)) fail("FULL SCREEN: no note that touch is not all tested, with the Patreon: " + note);
    await shot("full-note");
    await js("document.querySelector('.fm1-fullnote').click(), 1"); await frame();
    if (await js("!!document.querySelector('.fm1-fullnote')")) fail("FULL SCREEN's note: a tap on it did not take it away");
    await js("document.querySelector('.fm1-full').click(), 1"); await frame(); await js("document.querySelector('.fm1-full').click(), 1"); await frame();
    if (await js("!!document.querySelector('.fm1-fullnote')")) fail("FULL SCREEN's note came again in the same visit");
    if (!(await js("document.getElementById('fm').classList.contains('full')"))) fail("FULL SCREEN off and on again: not on");
    console.log("FULL SCREEN: a note that touch there is not all tested and to report on the Patreon (" + note.split(" | ")[1] + "); a tap takes it away; once a visit");
  }
  await screenTouch("full screen");
  const sr = await rect(".fm1-screen");
  await cdp("Input.dispatchMouseEvent", { type: "mousePressed", x: sr[0] + 50, y: sr[1] + 50, button: "left", clickCount: 2 });
  await cdp("Input.dispatchMouseEvent", { type: "mouseReleased", x: sr[0] + 50, y: sr[1] + 50, button: "left", clickCount: 2 });
  await frame();
  if (!(await js("document.getElementById('fm').classList.contains('full')"))) fail("a double click on the picture left FULL SCREEN (it should play)");
  await clear();
  await touch("touchStart", [[sr[0] + 30, sr[1] + 30]]);
  const id = (await js("log.filter((e) => e[0] === 't')")).at(-1)[1];
  await js(`fm.touchHit(${id}, 0), 1`);
  await new Promise((r) => setTimeout(r, 800));
  if (!(await js("document.getElementById('fm').classList.contains('peek')"))) fail("FULL SCREEN: a finger held still on nothing did not bring the controls back");
  await touch("touchEnd", []);
  const stripIn = await js("(() => { const r = document.querySelector('.fm1-strip').getBoundingClientRect(); return r.width > 100 && r.bottom <= innerHeight && getComputedStyle(document.querySelector('.fm1-strip')).display !== 'none'; })()");
  if (!stripIn) fail("FULL SCREEN, the controls brought back: the strip is not on the window");
  await shot("touch-full-peek");
  if (sr[0] > 30) {
    await js("document.getElementById('fm').classList.remove('peek'), 1"); await frame();   // (as five seconds later)
    await cdp("Input.dispatchMouseEvent", { type: "mousePressed", x: 10, y: 400, button: "left", clickCount: 2 });
    await cdp("Input.dispatchMouseEvent", { type: "mouseReleased", x: 10, y: 400, button: "left", clickCount: 2 });
    await frame();
    if (await js("document.getElementById('fm').classList.contains('full')")) fail("a double click on the black at the side did not leave FULL SCREEN");
  }
  console.log("the drawn screen, FULL SCREEN: the same; a double click on the picture plays, on the black at the side leaves; a finger held on nothing brings the controls back");
  await js("document.getElementById('fm').classList.remove('full', 'peek'), fm.big(false), 1");
}

// ---- the wide picture: BIG SCREEN as wide as the room it has; an upright phone stays square
{
  await view(1600, 900);
  await clear();
  await js("fm.big(true), 1"); await frame();
  const cw = await js("document.querySelector('.fm1-screen').width"), sr = await rect(".fm1-screen"), m = (cw - 240) / 2;
  const asked = await js("log.filter((e) => e[0] === 'w').map((e) => e[1])");
  if (!(cw > 240)) fail("1600 x 900, BIG SCREEN: the picture is " + cw + " wide, not wider than 240 (margins asked: " + asked + ")");
  if (Math.abs(sr[2] / sr[3] - cw / 240) > 0.02) fail("1600 x 900: the picture is drawn " + sr[2] + " x " + sr[3] + ", not in its own proportions " + cw + " x 240");
  if (sr[0] < 0 || sr[0] + sr[2] > 1600 || sr[3] > 900) fail("1600 x 900: the wide picture goes off the window: " + sr);
  const free = 1600 - 196 - sr[2];             // (the room between the knob columns it leaves)
  if (free > 40) fail("1600 x 900: the wide picture leaves " + free + " px of the room unused");
  await clear();
  await mouse("mousePressed", sr[0] + 10 * sr[2] / cw, sr[1] + sr[3] / 2); await mouse("mouseReleased", sr[0] + 10 * sr[2] / cw, sr[1] + sr[3] / 2);
  const t = (await js("log.filter((e) => e[0] === 't')"))[0];
  if (!t || Math.abs(t[3] - (10 - m)) > 1.2) fail("1600 x 900: a click 10 px into the left side reached the game at " + JSON.stringify(t) + ", not x " + (10 - m));
  await shot("wide-1600x900");
  await js("fm.big(false), 1"); await frame();
  if ((await js("log.filter((e) => e[0] === 'w').at(-1)[1]")) !== 0) fail("BIG SCREEN left: the margin was not given back as 0");
  await view(375, 740, true);
  await js("fm.big(true), 1"); await frame();
  if ((await js("document.querySelector('.fm1-screen').width")) !== 240) fail("375 x 740, BIG SCREEN: an upright phone's picture is not 240 square");
  await js("fm.big(false), 1"); await frame();
  console.log("the wide picture: BIG SCREEN at 1600 x 900 is " + cw + " x 240 (margin " + m + "), drawn " + Math.round(sr[2]) + " x " + Math.round(sr[3]) + "; a click in the left side reaches the game at x " + (10 - m) + "; 375 x 740 stays 240");
}

// ---- small windows: an upright phone, a low wide one
for (const [w, h, name] of [[375, 740, "upright phone, 375 x 740"], [360, 640, "small upright phone, 360 x 640"], [844, 390, "phone on its side, 844 x 390"]]) {
  await view(w, h, true);
  await js("fm.big(true), 1"); await frame();
  ks = await knobsReachable(name);
  await shot("big-" + w + "x" + h);
  const k4 = ks.find((k) => k.id === 5), alg = ks.find((k) => k.id === 1);
  const keysIn = await js("[...document.querySelectorAll('.fm1-strip [data-k]')].every((n) => { const r = n.getBoundingClientRect(); return r.left >= 0 && r.right <= innerWidth && r.bottom <= innerHeight; })");
  if (!keysIn) fail(name + ": the strip's keys go off the window");
  const btnsIn = await js("[...document.querySelectorAll('.fm1-sb')].every((n) => { const r = n.getBoundingClientRect(); return r.left >= 0 && r.right <= innerWidth && r.bottom <= innerHeight; })");
  if (!btnsIn) fail(name + ": the strip's buttons go off the window");
  await clear();
  await touch("touchStart", [[k4.x, k4.y]]);
  for (let i = 1; i <= 4; i++) await touch("touchMove", [[k4.x, k4.y - i * 9]]);
  await touch("touchEnd", []);
  if ((await encs(5)) !== 4) fail(name + ": a finger up 36 px on KNOB 4 gave " + (await encs(5)));
  await touch("touchStart", [[alg.x, alg.y]]); await touch("touchMove", [[alg.x - 18, alg.y]]); await touch("touchEnd", []);
  if ((await encs(1)) !== -2) fail(name + ": a finger left 18 px on ALGO gave " + (await encs(1)));
  console.log(name + ": all seven knobs on the window and uncovered, a finger turns KNOB 4 and ALGO; the strip fits");
  await js("fm.big(false), 1");
}
clearTimeout(timer);
cleanup();
console.log("ok");
process.exit(0);
