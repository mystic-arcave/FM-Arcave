// SPDX-License-Identifier: GPL-3.0-only
// The emulator page's first screen (Ben, 2026-11-27): how to play, in up to three steps. Keyboard, mouse or touch; or the
// FM-1 as the controller, then whose save (this browser's, or the FM-1's), then USB or Bluetooth. A choice this browser
// cannot make is greyed with why. In headless Chrome, driven as a player would: the mouse, then a finger on a phone.
//   node tests/choose_page_test.mjs        (after web/emu/build.sh; Chrome from $CHROME, or found where it usually is)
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
const TYPES = { ".css": "text/css", ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm" };
const server = createServer((q, r) => {
  const f = q.url === "/" ? "/index.html" : q.url.split("?")[0];
  try { const b = readFileSync(f === "/site.css" || f === "/winter.css" ? "web/site" + f : "build/emu" + f);   /* (the site's look too: the page asks for ../site.css) */ r.writeHead(200, { "content-type": TYPES[extname(f)] || "application/octet-stream" }); r.end(b); }
  catch { r.writeHead(404); r.end(); }
});
await new Promise((go) => server.listen(0, "127.0.0.1", go));
const url = `http://127.0.0.1:${server.address().port}/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-choose-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run", "--no-default-browser-check",
  "--disable-gpu", "--hide-scrollbars", "--autoplay-policy=no-user-gesture-required", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
const timer = setTimeout(() => fail("timed out"), 90000);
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


const shown = (id) => js(`!document.getElementById("${id}").closest("[hidden]")`);
const why = (id) => js(`document.getElementById("${id}").textContent`);
async function click(id) {                       // the mouse on a button's middle, or a finger (touchMode)
  // (scrolled into view first: a button below the window's edge would be clicked at a point outside it)
  const [x, y] = await js(`(() => { const e = document.getElementById("${id}"); e.scrollIntoView({ block: "center", behavior: "instant" }); const r = e.getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2]; })()`);
  if (touchMode) { await cdp("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x, y, id: 1 }] }); await wait(60); await cdp("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] }); }
  else { await cdp("Input.dispatchMouseEvent", { type: "mousePressed", x, y, button: "left", buttons: 1, clickCount: 1 }); await cdp("Input.dispatchMouseEvent", { type: "mouseReleased", x, y, button: "left", clickCount: 1 }); }
  await wait(250);
}
let touchMode = false, shotN = 0;
const shot = async (name) => { if (!process.env.SHOTS) return; const r = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(process.env.SHOTS, `${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(r.data, "base64")); };
const save = Buffer.alloc(192); save.writeUInt32LE(0x41434156, 0); save[6] = 4; save[10] = 90; save[11] = 2;
await view(1280, 800, false);
await cdp("Page.navigate", { url }); await wait(500);
await js(`localStorage.setItem("fm-arcave-emu-save", "${save.toString("base64")}"), 1`);
await cdp("Page.reload"); await wait(800);
if (!(await shown("step1")) || await shown("step2") || await shown("step3")) fail("the first screen is not up on its own");
await shot("step1");
if (await js(`document.getElementById("ch-fm1").disabled`)) fail("Chrome: PLAY USING YOUR FM-1 greyed");
await click("ch-fm1");
if (!(await shown("step2")) || await shown("step1")) fail("the FM-1 chosen: not on to the save question");
await shot("step2");
await click("ch-browser");
await shot("step3");
if (!(await shown("step3"))) fail("this browser's save chosen: not on to USB or Bluetooth");
const usbOff = await js(`document.getElementById("ch-usb").disabled`), btOff = await js(`document.getElementById("ch-bt").disabled`);
if (usbOff) fail("Chrome has Web MIDI: CONNECT OVER USB greyed");
ok("the mouse: the FM-1, this browser's save, then USB or Bluetooth (Bluetooth here " + (btOff ? "greyed: " + (await why("ch-bt-why")) : "offered") + ")");
await click(await js(`document.querySelector("#step3 .back").id || (document.querySelector("#step3 .back").id = "b3")`));
if (!(await shown("step2"))) fail("BACK from the connection: not the save question again");
await click(await js(`document.querySelector("#step2 .back").id || (document.querySelector("#step2 .back").id = "b2")`));
if (!(await shown("step1"))) fail("BACK from the save question: not the first choice again");
await click("on");
for (let i = 0; i < 100 && !(await js("!!window.__fm")); i++) await wait(100);
if (!(await js("!!window.__fm"))) fail("PLAY USING KEYBOARD, MOUSE OR TOUCH: the game did not start");
if (await shown("choose")) fail("the game started under the first screen");
ok("BACK, BACK; then keyboard, mouse or touch: the game starts, the first screen gone");
// (2026-12-01, Ben) one PLAY WITH MY FM-1 button, opening the first screen at its save question; no Bluetooth button, no
// FORGET THE SAVE
if (await js(`!!document.getElementById("fm1bt") || !!document.getElementById("wipe")`)) fail("PLAY WITH MY FM-1 (BLUETOOTH) or FORGET THE SAVE is still on the page");
if (await js(`[...document.querySelectorAll("button")].some((b) => /FORGET THE SAVE|\\(BLUETOOTH\\)/.test(b.textContent))`)) fail("a button still says FORGET THE SAVE or (BLUETOOTH)");
await click("fm1");
if (!(await shown("choose")) || !(await shown("step2")) || await shown("step1")) fail("PLAY WITH MY FM-1: not the first screen at WHICH SAVE DO YOU WANT TO PLAY?");
await shot("fm1-button-step2");
await click("ch-mine");
if (!(await shown("step3"))) fail("PLAY WITH MY FM-1, your FM-1's save: not on to USB or Bluetooth");
await click("b3");
await click("b2");
if (await shown("choose")) fail("PLAY WITH MY FM-1 over a game: BACK from the save question did not close the first screen");
if (!(await js("!!window.__fm"))) fail("the game went away");
ok("PLAY WITH MY FM-1 (the one button; no BLUETOOTH one, no FORGET THE SAVE): the first screen at the save question, then USB or Bluetooth; BACK from the save question closes it over the game");

// a browser with neither Web MIDI nor Web Bluetooth (Safari, or Firefox without its MIDI permission): greyed, with why
const noApis = await cdp("Page.addScriptToEvaluateOnNewDocument", { source: "delete Navigator.prototype.requestMIDIAccess; Object.defineProperty(Navigator.prototype, 'bluetooth', { get: () => undefined });" });
await cdp("Page.reload"); await wait(800);
if (!(await js(`document.getElementById("ch-fm1").disabled`))) fail("no Web MIDI, no Web Bluetooth: the FM-1 choice is not greyed");
if (!/NO WEB MIDI/.test(await why("ch-fm1-why"))) fail("the FM-1 choice greyed without saying why");
if (!(await js(`document.getElementById("ch-usb").disabled && document.getElementById("ch-bt").disabled`))) fail("USB and Bluetooth not greyed");
if (!/WEB MIDI/.test(await why("ch-usb-why")) || !/WEB BLUETOOTH/.test(await why("ch-bt-why"))) fail("USB or Bluetooth greyed without saying why");
await click("ch-fm1"); await shot("greyed-step1");
ok("no Web MIDI, no Web Bluetooth: the FM-1 choice, USB and Bluetooth greyed, each saying why");

// a phone, by touch: this browser's save, USB: the game starts at once from it (the FM-1 then only its controller)
await cdp("Page.removeScriptToEvaluateOnNewDocument", { identifier: noApis.identifier });
await view(375, 740, true); touchMode = true;
await cdp("Page.navigate", { url: url + "index.html?phone" }); await wait(900);
// (Ben, 2026-12-02) a phone's first screen: landscape full screen, or the synth drawn to fit; the page no wider than it
if (!(await shown("step0")) || await shown("step1")) fail("phone: the first screen is not the phone's (landscape or synth view)");
if (await js("document.documentElement.scrollWidth") > 376) fail("phone: the page is wider than the phone (" + await js("document.documentElement.scrollWidth") + " px)");
ok("a phone: its own first screen (BEST ENJOYED IN LANDSCAPE, USE VIRTUAL SYNTH VIEW), the page as wide as the phone");
const midiThere = await js("!!navigator.requestMIDIAccess");
if (midiThere) {
  await shot("phone-step1"); await click("ph-fm1"); await click("ch-browser"); await shot("phone-step3");
  if (!(await shown("step3"))) fail("phone: a finger did not reach the connection step");
  await click("ch-usb");
  for (let i = 0; i < 100 && !(await js("!!window.__fm")); i++) await wait(100);
  if (!(await js("!!window.__fm"))) fail("this browser's save, USB: its game did not start");
  ok("a phone, by finger: the FM-1, this browser's save, USB: the game here starts from this browser's save, the FM-1 to be its controller");
} else {
  await click("ph-synth");
  for (let i = 0; i < 100 && !(await js("!!window.__fm")); i++) await wait(100);
  if (!(await js("!!window.__fm"))) fail("phone: keyboard, mouse or touch did not start the game");
  ok("a phone, by finger (this page with no Web MIDI): keyboard, mouse or touch starts the game");
}
// landscape: the game's own screen, full, and (upright) a picture asking to turn the phone, tapped away to play upright
await cdp("Page.navigate", { url: url + "index.html?phone2" }); await wait(900);
await click("ph-land");
for (let i = 0; i < 100 && !(await js("!!window.__fm")); i++) await wait(100);
if (!(await js(`document.getElementById("fm").classList.contains("full")`))) fail("phone, landscape: not the full screen");
if (!(await shown("turn"))) fail("phone held upright in full screen: no TURN YOUR PHONE SIDEWAYS");
await click("turn");
if (await shown("turn")) fail("phone: TURN YOUR PHONE SIDEWAYS not tapped away");
ok("a phone, BEST ENJOYED IN LANDSCAPE: the game full screen; held upright, TURN YOUR PHONE SIDEWAYS, tapped away to play upright");
clearTimeout(timer); cleanup(); process.exit(0);
