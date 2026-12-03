// SPDX-License-Identifier: GPL-3.0-only
// R3's screenshots (docs/reports/rh-r3/*.png), through the real emulator page (build/emu) in headless Chrome: the
// Hat's list, THE INSTRUMENTS' button pages and its last page after the zoom-out, THE POOL's fifth page, the room's
// PLAY IT box, MOTH LANTERN (version 2, put in ROOTS' place through the page's browser bank) with its moths' keys lit.
//   web/emu/build.sh 0.31 && python3 tools/mm_build.py && SHOTS=$PWD/docs/reports/rh-r3 node docs/reports/rh-r3/make_shots.mjs
// (run from the repository's top; its harness is tests/qr_link_page_test.mjs's)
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
  try { const b = readFileSync(f.startsWith("/m/") ? "build/machines/" + f.slice(3) : "build/emu" + f); r.writeHead(200, { "content-type": TYPES[extname(f)] || "application/octet-stream" }); r.end(b); }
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
const timer = setTimeout(() => fail("timed out"), 400000);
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


const OUT = process.env.SHOTS;
const shot = async (name) => { const r = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(OUT, name + ".png"), Buffer.from(r.data, "base64")); ok("shot " + name); };
const save = Buffer.alloc(192); save.writeUInt32LE(0x41434156, 0); save[6] = 4; save[10] = 90; save[11] = 2;
await view(1100, 760, false);
await cdp("Page.navigate", { url });
await wait(500);
await js(`localStorage.setItem("fm-arcave-emu-save", "${save.toString("base64")}"), localStorage.setItem("fm-arcave-emu-touch-hint", "9"), 1`);
// MOTH LANTERN (version 2) into ROOTS' place, through the page's own browser bank, before the game starts
const put = await js(`(async () => { const M = await import("./machines.js"); const b = new M.BrowserBank(await (await fetch("fm-arcave.wasm")).arrayBuffer(), localStorage);
  await b.open(); const f = M.parseFile(new Uint8Array(await (await fetch("/m/moths.minst")).arrayBuffer())); const r = await b.loadPlace(0, f); b.keep(); return r + " " + f.ver; })()`);
ok("moths into place 0: " + put);
await cdp("Page.reload"); await wait(800);
await js(`document.getElementById("big").click(), 1`);
for (let i = 0; i < 100 && !(await js("!!window.__fm")); i++) await wait(100);
await js(`(() => { const n = window.__fm.n, page = n.port.onmessage; window.__calls = new Map(); let k = 0;
  n.port.onmessage = (e) => { if (e.data.type === "called") { window.__calls.get(e.data.id)?.(e.data.v); window.__calls.delete(e.data.id); } else page(e); };
  window.__call = (fn, ...args) => new Promise((go) => { const id = ++k; window.__calls.set(id, go); n.port.postMessage({ type: "call", id, fn, args }); }); return 1; })()`);
const call = (fn, ...args) => js(`window.__call(${JSON.stringify(fn)}, ...${JSON.stringify(args)})`);
const peek = (i) => call("web_peek", i);
async function places() {
  const n = (await call("web_touch_pl", 0, 1)) >> 8, out = [];
  for (let i = 0; i < n; i++) { const g = await call("web_touch_pl", i, 0), k = await call("web_touch_pl", i, 1), a = await call("web_touch_pl", i, 2);
    out.push({ x: g & 255, y: g >> 8 & 255, w: g >> 16 & 255, h: g >>> 24, kind: k & 255, arg: a }); }
  return out;
}
const find = async (kind, f = () => true) => (await places()).find((p) => p.kind === kind && f(p));
const mid = (p) => [p.x + p.w / 2, p.y + p.h / 2];
const screenRect = () => js(`(() => { const c = document.querySelector(".fm1-screen"), r = c.getBoundingClientRect(); return [r.left, r.top, r.width, r.height, c.width]; })()`);
let SR = null;
const at = (x, y) => { const cw = SR[4] || 240, m = (cw - 240) / 2; return [SR[0] + (x + m) * SR[2] / cw, SR[1] + y * SR[3] / 240]; };
async function down(x, y) { const [cx, cy] = at(x, y); await cdp("Input.dispatchMouseEvent", { type: "mousePressed", x: cx, y: cy, button: "left", buttons: 1, clickCount: 1 }); }
async function up(x, y) { const [cx, cy] = at(x, y); await cdp("Input.dispatchMouseEvent", { type: "mouseReleased", x: cx, y: cy, button: "left", buttons: 0, clickCount: 1 }); }
async function tap(x, y, ms = 90) { await down(x, y); await wait(ms); await up(x, y); await wait(250); }
const RM = async () => (await peek(19)) >>> 0;
const page = async () => (await RM()) >> 27 & 15;
SR = await screenRect();
await call("web_to_room"); await wait(7000);
await call("web_touch_goto", 10); await wait(1200);
await shot("1-topic-list");
const row = async (k) => find(4, (p) => (p.arg & 255) === k);
await tap(...mid(await row(1))); await wait(300);
for (let i = 0; i < 30 && (await page()) < 4; i++) { await tap(120, 230); await wait(350); }
await wait(3000); await shot("3-pool-page-5-lfo");
for (let i = 0; i < 10 && !((await RM()) >> 15 & 1); i++) { await tap(120, 230); await wait(400); }
await tap(...mid(await row(0))); await wait(300);
// THE INSTRUMENTS: on to its fifth page (FX BUTTON), each page whole first
for (let i = 0; i < 30 && (await page()) < 4; i++) { await tap(120, 230); await wait(350); }
await wait(2500); await shot("2-instruments-fx-page");
for (let i = 0; i < 30 && (await page()) < 5; i++) { await tap(120, 230); await wait(350); }
await wait(2500); await shot("2b-instruments-lfo-env-arp-page");
for (let i = 0; i < 30 && (await page()) < 6; i++) { await tap(120, 230); await wait(400); }
await wait(2500); await shot("2c-instruments-home-twice-after-zoom-out");
for (let i = 0; i < 10 && !((await RM()) >> 15 & 1); i++) { await tap(120, 230); await wait(400); }
await tap(...mid(await row(4))); await wait(600);
for (let i = 0; i < 20 && ((await RM()) >> 14 & 1); i++) { await tap(120, 230); await wait(400); }
let box = null;
for (let i = 0; i < 40 && !(box = await find(1, (p) => p.arg === 12 && p.y < 80 && p.w < 200)); i++) await wait(250);
ok("hat " + ((await RM()) >> 14 & 1) + ", places " + JSON.stringify((await places()).filter((p) => p.y < 90)));
await shot("4-room-play-it-box");
// into the instrument the box is over (ROOTS' place, MOTH LANTERN), a lantern held
if (!box) fail("no PLAY IT box to tap");
await tap(...mid(box)); await wait(1500);
ok("open: " + ((await RM()) & 255));
await down(15 + 7 * 14, 120); await wait(9000);
let lit = 0; for (let i = 0; i < 40 && !lit; i++) { lit = ((await peek(23)) >>> 0) & 0x7FFFFFF; if (!lit) await wait(250); }
ok("keys now " + lit.toString(16));
await shot("5-moth-lantern-keys-lit");
await up(15 + 7 * 14, 120);
clearTimeout(timer); cleanup(); process.exit(0);
