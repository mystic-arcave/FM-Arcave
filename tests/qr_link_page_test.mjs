// SPDX-License-Identifier: GPL-3.0-only
// The Hat's QR code in the browser (R1, 2026-12-03, Ben: "In the browser version you can click the QR code and it takes
// you to the manual in your browser."), through the real emulator page (build/emu) in headless Chrome: in the music
// room, the Hat's MORE QUESTIONS? turned to its QR page by taps on the screen; a click on the code opens the site's own
// machines page at #manual in a new tab (window.open, watched), the Hat's page staying as it was; the page outside
// the site (no MACHINES link) opens the manual online; a click elsewhere still turns his page.
//   node tests/qr_link_page_test.mjs        (after web/emu/build.sh; Chrome from $CHROME, or found where it usually is)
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

const fail = (m) => { console.error("FAIL", m); cleanup(); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const TYPES = { ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm" };
const server = createServer((q, r) => {
  const f = q.url === "/" ? "/index.html" : q.url.split("?")[0];
  try { const b = readFileSync("build/emu" + f); r.writeHead(200, { "content-type": TYPES[extname(f)] || "application/octet-stream" }); r.end(b); }
  catch { r.writeHead(404); r.end(); }
});
await new Promise((go) => server.listen(0, "127.0.0.1", go));
const url = `http://127.0.0.1:${server.address().port}/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-touchpage-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run", "--no-default-browser-check",
  "--disable-gpu", "--hide-scrollbars", "--autoplay-policy=no-user-gesture-required", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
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
await cdp("Page.enable"); await cdp("Runtime.enable");
async function view(w, h, mobile) {
  await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: mobile ? 2 : 1, mobile: !!mobile });
  await cdp("Emulation.setTouchEmulationEnabled", { enabled: !!mobile, maxTouchPoints: 5 });
}

// a save: the jukebox mended (story 4), English
const save = Buffer.alloc(192); save.writeUInt32LE(0x41434156, 0); save[6] = 4; save[10] = 90; save[11] = 2;
await view(1280, 800, false);
await cdp("Page.navigate", { url });
await wait(500);
await js(`localStorage.setItem("fm-arcave-emu-save", "${save.toString("base64")}"), localStorage.setItem("fm-arcave-emu-touch-hint", "9"), 1`);
await cdp("Page.reload"); await wait(800);
await js(`document.getElementById("big").click(), 1`);
for (let i = 0; i < 100 && !(await js("!!window.__fm")); i++) await wait(100);
if (!(await js("!!window.__fm"))) fail("the game did not start in the page (" + (await js("document.getElementById('status').textContent")) + ")");
// the test hook: call one of the game's test exports in the worklet, its answer back
await js(`(() => { const n = window.__fm.n, page = n.port.onmessage; window.__calls = new Map(); let k = 0;
  n.port.onmessage = (e) => { if (e.data.type === "called") { window.__calls.get(e.data.id)?.(e.data.v); window.__calls.delete(e.data.id); } else page(e); };
  window.__call = (fn, ...args) => new Promise((go) => { const id = ++k; window.__calls.set(id, go); n.port.postMessage({ type: "call", id, fn, args }); }); return 1; })()`);
const call = (fn, ...args) => js(`window.__call(${JSON.stringify(fn)}, ...${JSON.stringify(args)})`);
const peek = (i) => call("web_peek", i);
// the places of the game's last picture: { x, y, w, h, kind, arg }
async function places() {
  const n = (await call("web_touch_pl", 0, 1)) >> 8, out = [];
  for (let i = 0; i < n; i++) { const g = await call("web_touch_pl", i, 0), k = await call("web_touch_pl", i, 1), a = await call("web_touch_pl", i, 2);
    out.push({ x: g & 255, y: g >> 8 & 255, w: g >> 16 & 255, h: g >>> 24, kind: k & 255, arg: a }); }
  return out;
}
const find = async (kind, f = () => true) => (await places()).find((p) => p.kind === kind && f(p));
const mid = (p) => [p.x + p.w / 2, p.y + p.h / 2];

// where a point of the game's 240 pixels is on the window
// (BIG SCREEN's wide picture, docs/WIDE.md: the canvas is 240 + 2 * margin wide, the game's 240 in its middle)
const screenRect = () => js(`(() => { const c = document.querySelector(".fm1-screen"), r = c.getBoundingClientRect(); return [r.left, r.top, r.width, r.height, c.width]; })()`);
let SR = null, touchMode = false;
const at = (x, y) => { const cw = SR[4] || 240, m = (cw - 240) / 2; return [SR[0] + (x + m) * SR[2] / cw, SR[1] + y * SR[3] / 240]; };
async function down(x, y) { const [cx, cy] = at(x, y); if (touchMode) await cdp("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x: cx, y: cy, id: 1 }] }); else await cdp("Input.dispatchMouseEvent", { type: "mousePressed", x: cx, y: cy, button: "left", buttons: 1, clickCount: 1 }); }
async function move(x, y) { const [cx, cy] = at(x, y); if (touchMode) await cdp("Input.dispatchTouchEvent", { type: "touchMove", touchPoints: [{ x: cx, y: cy, id: 1 }] }); else await cdp("Input.dispatchMouseEvent", { type: "mouseMoved", x: cx, y: cy, button: "left", buttons: 1 }); }
async function up(x, y) { const [cx, cy] = at(x, y); if (touchMode) await cdp("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] }); else await cdp("Input.dispatchMouseEvent", { type: "mouseReleased", x: cx, y: cy, button: "left", buttons: 0, clickCount: 1 }); }
async function tap(x, y, ms = 90) { await down(x, y); await wait(ms); await up(x, y); await wait(250); }
async function drag(x0, y0, x1, y1, ms = 500, steps = 20) { await down(x0, y0); for (let i = 1; i <= steps; i++) { await move(x0 + (x1 - x0) * i / steps, y0 + (y1 - y0) * i / steps); await wait(ms / steps); } await up(x1, y1); await wait(250); }
async function round(cx, cy, r, from, turn, ms = 600) { const p = (a) => [cx + r * Math.cos(a), cy + r * Math.sin(a)]; await down(...p(from)); for (let i = 1; i <= 24; i++) { await move(...p(from + turn * i / 24)); await wait(ms / 24); } await up(...p(from + turn)); await wait(300); }
// the strip's own buttons (a screen that draws no GLO, ENV ...): pressed as a player presses them, by the mouse or a finger
async function strip(id, ms = 120) { const b = await js(`(() => { const n = document.querySelectorAll(".fm1-sb")[${id}]; const r = n.getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2]; })()`);
  if (touchMode) { await cdp("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x: b[0], y: b[1], id: 2 }] }); await wait(ms); await cdp("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] }); }
  else { await cdp("Input.dispatchMouseEvent", { type: "mousePressed", x: b[0], y: b[1], button: "left", buttons: 1, clickCount: 1 }); await wait(ms); await cdp("Input.dispatchMouseEvent", { type: "mouseReleased", x: b[0], y: b[1], button: "left", buttons: 0, clickCount: 1 }); }
  await wait(300); }
let shotN = 0;
const shot = async (name) => { if (!process.env.SHOTS) return; const r = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(process.env.SHOTS, `${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(r.data, "base64")); };

const K = { LINE: 4, LINK: 12 };                 // (touch_places.h)
const RM = async () => (await peek(19)) >>> 0;  // (touch.h web_peek 19: bit 14 the Hat on, 15 his list, 16.. the row, 27.. his page)
SR = await screenRect();
await call("web_to_room"); await wait(1500);
await call("web_touch_goto", 10); await wait(600);
if (!((await RM()) >> 15 & 1)) fail("(the Hat's list did not open)");
const row = await find(K.LINE, (p) => (p.arg & 255) === 3);
if (!row) fail("the Hat's list has no MORE QUESTIONS? row");
await tap(...mid(row)); await wait(600);
let link = null;
for (let i = 0; i < 12 && !(link = await find(K.LINK)); i++) { await tap(120, 200); await wait(500); }
if (!link) fail("MORE QUESTIONS? tapped on: no QR code to click (" + (await RM()).toString(16) + ")");
if (link.w !== 111) fail("the QR code's place is " + link.w + " px, not 3 px modules (99 px and its white)");
await shot("qr");
ok(`the Hat's QR page reached by taps; the code is a link place (${link.w} px square at ${link.x}, ${link.y})`);
await js(`window.__opened = []; window.open = (u, t, f) => { window.__opened.push([String(u), t, f]); return null; }, 1`);
const before = await RM();
await tap(...mid(link)); await wait(700);
let o = await js("window.__opened");
const local = new URL("machines/#manual", url).href;
if (o.length !== 1 || o[0][0] !== local || o[0][1] !== "_blank") fail("a click on the QR code opened " + JSON.stringify(o) + ", not " + local + " in a new tab");
if ((await RM()) !== before || !(await find(K.LINK))) fail("a click on the QR code turned the Hat's page (" + before.toString(16) + " -> " + (await RM()).toString(16) + ")");
ok("a click on the QR code opens the site's own manual (" + local + ") in a new tab; the Hat's page stays");
await js(`document.querySelectorAll('a[href="../machines/"]').forEach((a) => a.remove()), 1`);
await tap(...mid(link)); await wait(500);
o = await js("window.__opened");
if (o.length !== 2 || o[1][0] !== "https://mystic-arcave.github.io/FM-Arcave/machines/#manual") fail("outside the site the QR code opened " + JSON.stringify(o[1]));
ok("a page without the site's MACHINES link: the manual online");
for (let i = 0; i < 4 && (await find(K.LINK)); i++) { await tap(120, 200); await wait(500); }
if (await find(K.LINK)) fail("taps beside the QR code did not turn the Hat's page");
if ((await js("window.__opened")).length !== 2) fail("a tap beside the QR code opened a page");
ok("a tap beside the code still turns the Hat's page, and opens nothing");
clearTimeout(timer); cleanup();
console.log("qr link page: all passed");
process.exit(0);
