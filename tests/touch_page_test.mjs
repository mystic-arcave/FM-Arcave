// SPDX-License-Identifier: GPL-3.0-only
// Touch on the drawn screen through the real emulator page (build/emu: index.html, panel.js, the worklet and the game
// in it), in headless Chrome: every kind of screen played with the mouse alone in BIG SCREEN, then with a finger in a
// phone-sized upright window. The page is driven only as a player would drive it: the mouse or a finger on the drawn
// picture (and, where a screen draws no such thing, the big screen's own strip: GLO, ENV). A test hook in the worklet
// ("call") jumps to a screen and reads the game's state back, as tests/touch_test.mjs does in Node.
//   node tests/touch_page_test.mjs        (after web/emu/build.sh; Chrome from $CHROME, or found where it usually is)
//   SHOTS=dir node ...                     also keeps a picture of each screen there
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
const BTN = { GLO: 7, ENV: 4, PLAY: 12 };

async function play(where) {
  SR = await screenRect();
  // the title and the course: a tap wakes Rock, the ground pushed rolls him
  await call("web_touch_goto", 0);
  for (let i = 0; i < 60 && ((await peek(2)) >>> 24) === 0 && (await call("web_scene")) % 256 === 0; i++) { await tap(120, 120); await wait(300); }
  for (let i = 0; i < 40 && ((await peek(2)) >>> 24) !== 3 && (await call("web_scene")) % 256 === 0; i++) { await tap(120, 100); await wait(400); }
  const scene0 = (await call("web_scene")) & 255;
  if (scene0 === 0) {
    const x0 = (await peek(2)) & 0xffffff;
    await drag(30, 200, 210, 200, 900); await wait(600);
    if (((await peek(2)) & 0xffffff) <= x0 + 40) fail(where + ": the course's ground pushed: Rock did not roll on");
    await shot(where + "-course");
    ok(where + ": the title and the wake-up tapped, the course's ground pushed: Rock rolls");
  } else ok(where + ": (the save goes straight to the cave: the course is played in touch_test)");
  // the cave and the well: PLAY's prompt tapped, the knob drawn over the well dragged round
  await call("web_touch_goto", 12); await wait(1500);
  await tap(120, 60); await wait(300);
  const wl0 = (await peek(21)) & 255;
  for (let y = 40; y < 140 && ((await peek(21)) & 255) === wl0; y += 12) { await tap(120, y); await wait(200); }
  if (((await peek(21)) & 255) === wl0) fail(where + ": the cave, Rock at the well: tapping where PLAY's words float did not put him in the bucket");
  await wait(2500);
  const l0 = (await peek(21)) >> 8 & 255;
  await round(120, 186, 18, 0, Math.PI, 900); await wait(400);
  if (((await peek(21)) >> 8 & 255) <= l0) fail(where + ": the well's knob dragged round: the bucket did not go down");
  await shot(where + "-well");
  ok(where + ": the cave: PLAY's words over the well tapped, the bucket's knob dragged round lowers it");
  // the settings: GLO is the strip's; a line tapped; GLO: CLOSE tapped
  await call("web_touch_goto", 12); await wait(800);
  await strip(BTN.GLO); await wait(300);
  if (!((await peek(0)) & 1)) fail(where + ": GLO on the strip did not open the settings");
  const lang0 = (await call("web_scene")) >> 16 & 255;
  for (let i = 0; i < 8 && !(await find(4, (p) => (p.arg & 255) === 3)); i++) { await drag(120, 150, 120, 110, 250); await wait(300); }   // (scrolled to LANGUAGE)
  const L = await find(4, (p) => (p.arg & 255) === 3);
  if (!L) fail(where + ": the settings: no LANGUAGE line to tap");
  await tap(...mid(L)); await wait(900);
  if (((await call("web_scene")) >> 16 & 255) === lang0) fail(where + ": the settings: LANGUAGE tapped, the language did not step");
  await shot(where + "-settings");
  for (let y = 236; y > 200 && ((await peek(0)) & 1); y -= 6) { await tap(120, y); await wait(300); }
  if ((await peek(0)) & 1) fail(where + ": the settings: tapping their foot did not close them");
  ok(where + ": the settings (GLO from the strip): a line tapped goes to it, LANGUAGE stepped; GLO: CLOSE at the foot closes them");
  // the jukebox's lamp: its outer ring dragged round
  await call("web_touch_goto", 1); await wait(800);
  const p0 = await peek(15);
  await round(120, 116, 82, 0, Math.PI / 2, 700);
  if ((await peek(15)) === p0) { await shot(where + "-lamp-fail"); fail(where + ": the lamp's outer ring dragged round: no ring turned (scene " + ((await call("web_scene")) & 255) + ", " + p0.toString(16) + ")"); }
  await shot(where + "-lamp");
  ok(where + ": the jukebox's lamp: a ring dragged round turns");
  // the dish: stirred along by the finger or the mouse
  await call("web_touch_goto", 2); await wait(1200);
  for (let i = 0; i < 5; i++) await drag(10, 120, 230, 120, 250, 10);
  if ((((await peek(16)) >> 4) & 4095) < 30) fail(where + ": the dish stirred five times: it hardly turns");
  await shot(where + "-dish");
  ok(where + ": the dish stirred along: it spins");
  // CRYSTAL ROAD: its card's song box swiped, PLAY's line tapped, the road tapped
  await call("web_to_ledge", 0); await wait(2500);
  const t0 = (await peek(7)) >> 20 & 15;
  await drag(170, 70, 60, 70, 300); await wait(400);
  if ((((await peek(7)) >> 20) & 15) === t0) fail(where + ": CRYSTAL ROAD's song box swiped: the same song");
  await shot(where + "-road-card");
  await tap(...mid(await find(1, (p) => (p.arg & 15) === BTN.PLAY)));
  await wait(3000);
  if ((((await call("web_mach")) >> 4) & 15) !== 1) fail(where + ": CRYSTAL ROAD: tapping its PLAY line did not start it");
  await down(120, 180); await wait(40);
  const held = await peek(10); await up(120, 180);
  if (!held) fail(where + ": CRYSTAL ROAD: a finger on the road holds no key");
  await shot(where + "-road");
  ok(where + ": CRYSTAL ROAD: its song box swiped, its PLAY line tapped, the road played by a finger");
  // NIGHT BLOOM: its card's PLAY, a ring dragged
  await call("web_to_ledge", 2); await wait(2500);
  const bplay = await find(1, (p) => (p.arg & 15) === BTN.PLAY);
  if (!bplay) fail(where + ": NIGHT BLOOM's card: no PLAY line");
  await tap(...mid(bplay));
  await wait(1500);
  const a0 = (await peek(13)) & 0xffffff;
  await round(120, 126, 26, 0, Math.PI / 2, 600);
  if (((await peek(13)) & 0xffffff) === a0) fail(where + ": NIGHT BLOOM's ring dragged: its petal stayed");
  await shot(where + "-bloom");
  ok(where + ": NIGHT BLOOM: its card's PLAY tapped, its ring dragged round turns the petal");
  // the music room: the geode's plate tapped on the floor, its lesson tapped through, its rim knocked and spun; the pool
  await call("web_to_room"); await wait(2500);
  for (let x = 20; x < 240 && ((await call("web_room")) >> 12 & 255) === 255; x += 14) { await tap(x, 211); await wait(150); }
  await wait(2000);
  for (let i = 0; i < 12 && ((await peek(19)) >> 14 & 1); i++) { await tap(120, 100); await wait(350); }
  const foc = (await call("web_room")) >> 12 & 255;
  if (foc === 255) fail(where + ": the music room: no station's plate on the floor opened anything");
  await call("web_room_open", 1); await wait(1200);
  const k0 = (await peek(5)) & 255;
  await round(120, 106, 80, Math.PI, k0 >= 5 ? -Math.PI / 2 : Math.PI / 2, 700);   // (clockwise up, or back down from near the top)
  if (((await peek(5)) & 255) === k0) fail(where + ": THE GEODE's rim dragged round: SPIN unchanged");
  await shot(where + "-geode");
  ok(where + ": the music room: a station's plate on the floor tapped opens it, its lesson tapped through; THE GEODE's rim dragged round spins it");
  await strip(8); await wait(600); await strip(8); await wait(1500);   // (HOME: ALL FOUR, HOME again: back to the floor)
  await strip(BTN.ENV); await wait(1200);
  if ((((await call("web_room")) >> 12) & 255) !== 4) fail(where + ": ENV from the strip: not at the pool");
  const lv0 = (await peek(4)) >> 16 & 15;
  const stone = await find(9, (p) => p.arg === 2);   // (RACK's stone: far if it is loud, near if it is quiet)
  if (!stone) fail(where + ": the pool: RACK's stone is not a place");
  const [sx, sy] = mid(stone);
  await drag(sx, sy, sx, sy + (lv0 > 8 ? -40 : 40), 500); await wait(400);
  const lv1 = (await peek(4)) >> 16 & 15;
  if (lv1 === lv0) fail(where + ": the pool: RACK's stone dragged, its level unchanged");
  await shot(where + "-pool");
  ok(where + ": the pool (ENV from the strip): RACK's stone dragged " + (lv0 > 8 ? "far, quieter" : "near, louder") + " (" + lv0 + " -> " + lv1 + ")");
}

await js(`document.getElementById("fm").classList.contains("big") ? 1 : 0`) || fail("BIG SCREEN is not on");
await play("BIG SCREEN, the mouse");
// a phone held upright: the page as a phone shows it, BIG SCREEN, a finger
await view(375, 740, true); await wait(800);
touchMode = true;
await play("a phone upright (375 x 740), a finger");
clearTimeout(timer);
cleanup();
console.log("touch page: all passed");
process.exit(0);
