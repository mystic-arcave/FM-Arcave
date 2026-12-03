// SPDX-License-Identifier: GPL-3.0-only
// The emulator page "like an app" (web/emu/appshell.js, the manifest and icons in web/emu/app/, tools/serve_https.py).
// In headless Chrome with touch emulation, a phone on its side (844 x 390):
//   the manifest and its icons load, the viewport is full-bleed; in FULL SCREEN a pinch and a double tap do not zoom,
//   the page does not scroll, the wake lock is asked for, the variables are set, a long press opens no menu, the sound
//   comes back with the page, back stays in the game; out of FULL SCREEN all of it is undone.
//   An iPhone: the ADD TO HOME SCREEN line on the first screen, dismissed for good; started from the home screen, the
//   game straight away (and TAP TO PLAY where the sound waits for a touch).
//   tools/serve_https.py: serves build/emu over HTTPS, and the game starts from it.
//   node tests/appshell_test.mjs     (after web/emu/build.sh; SHOTS=dir for screenshots)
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
let https = null;
const fail = (m) => { console.error("FAIL", m); cleanup(); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const TYPES = { ".css": "text/css", ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm", ".png": "image/png", ".webmanifest": "application/manifest+json" };
const server = createServer((q, r) => {
  const f = q.url.split("?")[0].replace(/\/$/, "/index.html");
  try { const b = readFileSync(f === "/site.css" ? "web/site/site.css" : "build/emu" + f); r.writeHead(200, { "content-type": TYPES[extname(f)] || "application/octet-stream" }); r.end(b); }
  catch { r.writeHead(404); r.end(); }
});
await new Promise((go) => server.listen(0, "127.0.0.1", go));
const url = `http://127.0.0.1:${server.address().port}/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-app-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run", "--no-default-browser-check",
  "--disable-gpu", "--hide-scrollbars", "--autoplay-policy=no-user-gesture-required", "--ignore-certificate-errors", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() {
  try { chrome.kill("SIGKILL"); } catch { /* gone */ }
  try { if (https) https.kill("SIGINT"); } catch { /* gone */ }
  server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ }
}
const timer = setTimeout(() => fail("timed out"), 150000);
const wsUrl = await new Promise((go, no) => { let e = ""; chrome.stderr.on("data", (d) => { e += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(e); if (m) go(m[1]); }); chrome.on("exit", () => no(new Error(e))); }).catch((e) => fail(e.message));
const port = new URL(wsUrl).port;
let target = null;
for (let i = 0; i < 50 && !target; i++) { target = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find((t) => t.type === "page"); if (!target) await new Promise((r) => setTimeout(r, 100)); }
const ws = new WebSocket(target.webSocketDebuggerUrl);
await new Promise((go) => { ws.onopen = go; });
let seq = 0; const waiting = new Map();
ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); } };
const cdp = (method, params = {}) => new Promise((go, no) => { const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : go(d.result))); ws.send(JSON.stringify({ id, method, params })); });
const js = async (expr) => { const r = await cdp("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true, userGesture: false }); if (r.exceptionDetails) fail("page: " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text)); return r.result.value; };
const wait = (ms) => new Promise((r) => setTimeout(r, ms));
await cdp("Page.enable"); await cdp("Runtime.enable");
async function view(w, h) {
  await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: 2, mobile: true, screenWidth: w, screenHeight: h });
  await cdp("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
}
const shown = (id) => js(`!!document.getElementById("${id}") && !document.getElementById("${id}").closest("[hidden]")`);
async function tap(x, y) { await cdp("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x, y, id: 1 }] }); await wait(50); await cdp("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] }); }
async function tapId(sel) {
  const r = await js(`(() => { const e = document.querySelector(${JSON.stringify(sel)}); if (!e) return null; const r = e.getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2]; })()`);
  if (!r) fail("nothing to tap at " + sel);
  await tap(r[0], r[1]); await wait(250);
}
let shotN = 0;
const shot = async (name) => { if (!process.env.SHOTS) return; const r = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(process.env.SHOTS, `app-${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(r.data, "base64")); };
const until = async (expr, ms = 10000) => { for (let t = 0; t < ms; t += 100) { if (await js(expr)) return true; await wait(100); } return false; };
const scale = () => js("visualViewport.scale");
// (the wake lock, counted: headless Chrome may have none of its own)
await cdp("Page.addScriptToEvaluateOnNewDocument", { source: `window.__wl = 0; Object.defineProperty(Navigator.prototype, "wakeLock", { configurable: true, get: () => ({ request: async (t) => { window.__wl++; const l = new EventTarget(); l.type = t; l.released = false; l.release = async () => { l.released = true; l.dispatchEvent(new Event("release")); }; return l; } }) });` });

// ---- a phone on its side ----
await view(844, 390);
await cdp("Page.navigate", { url }); await wait(900);
const vpc = await js(`document.querySelector('meta[name="viewport"]').content`);
if (!/viewport-fit=cover/.test(vpc) || !/width=device-width/.test(vpc)) fail("viewport: " + vpc);
const man = await js(`(async () => { const l = document.querySelector('link[rel="manifest"]'); const r = await fetch(l.href); return { ct: r.headers.get("content-type"), j: await r.json(), href: l.href }; })()`);
if (man.j.name !== "FM-ARCAVE" || man.j.display !== "fullscreen" || man.j.orientation !== "landscape" || man.j.theme_color !== "#000000" || man.j.background_color !== "#000000") fail("manifest: " + JSON.stringify(man.j));
if (new URL(man.j.start_url, man.href).href !== url) fail("manifest's start_url is not the emulator's page: " + new URL(man.j.start_url, man.href).href);
const icons = await js(`Promise.all(${JSON.stringify(man.j.icons.map((i) => [new URL(i.src, man.href).href, i.sizes, i.purpose]))}.concat([[document.querySelector('link[rel="apple-touch-icon"]').href, "180x180", "apple"]]).map(([src, sizes, p]) => new Promise((go) => { const im = new Image(); im.onload = () => go([src, sizes, p, im.naturalWidth + "x" + im.naturalHeight]); im.onerror = () => go([src, sizes, p, "none"]); im.src = src; })))`);
for (const [src, sizes, p, got] of icons) if (got !== sizes) fail(`icon ${src} (${p}) is ${got}, not ${sizes}`);
if (!icons.some((i) => i[2] === "maskable")) fail("no maskable icon");
const meta = await js(`["apple-mobile-web-app-capable", "mobile-web-app-capable", "theme-color", "apple-mobile-web-app-title"].map((n) => document.querySelector('meta[name="' + n + '"]')?.content)`);
if (meta[0] !== "yes" || meta[1] !== "yes" || meta[2] !== "#000000" || meta[3] !== "FM-ARCAVE") fail("home-screen <head> lines: " + meta);
ok("the manifest (FM-ARCAVE, fullscreen, landscape, black, starts at the emulator) and its icons load: " + icons.map((i) => i[3] + (i[2] === "maskable" ? " maskable" : i[2] === "apple" ? " apple-touch" : "")).join(", "));
if (!(await shown("step0"))) fail("not the phone's first screen");
if (await shown("app-tip")) fail("ADD TO HOME SCREEN shown in a browser with full screen (not an iPhone)");
// a pinch before the game: the page zooms (so the checks below can see a zoom); then the page afresh
await cdp("Input.synthesizePinchGesture", { x: 422, y: 195, scaleFactor: 2, relativeSpeed: 800, gestureSourceType: "touch" });
await wait(400);
const zoomBefore = await scale();
// (GitHub's Chrome on Linux does not zoom on a synthesized pinch at all: there the two zoom checks below prove
//  nothing and are left out, said in a note; the viewport's user-scalable=no is still checked)
const canZoom = zoomBefore >= 1.5;
if (!canZoom) console.log("note this browser does not zoom the first screen on a pinch (" + zoomBefore + "): the pinch and double tap checks in FULL SCREEN are left out");
await cdp("Emulation.resetPageScaleFactor");
await cdp("Page.navigate", { url: url + "index.html?again" }); await wait(900);
if (!(await shown("step0"))) fail("not the phone's first screen again");
await shot("first-screen");
await tapId("#ph-land");
if (!(await until("!!window.__fm"))) fail("BEST ENJOYED IN LANDSCAPE: the game did not start");
await wait(600);
if (!(await js(`document.getElementById("fm").classList.contains("full") && document.documentElement.classList.contains("app-full")`))) fail("FULL SCREEN: html.app-full not set: " + JSON.stringify(await js(`[document.getElementById("fm").className, document.documentElement.className, JSON.stringify(window.__appshell || null)]`)));
if (!/user-scalable=no/.test(await js(`document.querySelector('meta[name="viewport"]').content`))) fail("FULL SCREEN: the viewport still lets the page zoom");
await shot("full");
await cdp("Input.synthesizePinchGesture", { x: 422, y: 195, scaleFactor: 2.2, relativeSpeed: 800, gestureSourceType: "touch" });
await wait(300);
if (canZoom && await scale() > 1.01) fail("FULL SCREEN: a pinch zoomed the page to " + (await scale()));
await tap(422, 120); await wait(90); await tap(422, 120); await wait(400);
if (canZoom && await scale() > 1.01) fail("FULL SCREEN: a double tap zoomed the page");
if (!(await js(`document.getElementById("fm").classList.contains("full")`))) fail("a double tap on the picture left FULL SCREEN");
if (canZoom) ok(`no zoom in FULL SCREEN: a pinch and a double tap leave it at 1 (the same pinch on the first screen: ${zoomBefore.toFixed(2)})`);
else ok("FULL SCREEN: the viewport says user-scalable=no, and a double tap on the picture stays in FULL SCREEN (no zoom to try in this browser)");
await cdp("Input.synthesizeScrollGesture", { x: 422, y: 300, yDistance: -400, xDistance: 0, gestureSourceType: "touch", speed: 1200 });
await cdp("Input.synthesizeScrollGesture", { x: 422, y: 100, yDistance: 400, xDistance: 0, gestureSourceType: "touch", speed: 1200 });   // (down: pull-to-refresh, were it allowed)
await cdp("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [{ x: 600, y: 300, id: 2 }] });
for (let i = 1; i <= 8; i++) await cdp("Input.dispatchTouchEvent", { type: "touchMove", touchPoints: [{ x: 600, y: 300 - i * 30, id: 2 }] });
await cdp("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
await wait(300);
const scr = await js(`[scrollX, scrollY, document.scrollingElement.scrollTop, Math.round(document.getElementById("fm").getBoundingClientRect().top)]`);
if (scr.some((v) => v !== 0)) fail("FULL SCREEN: the page scrolled: " + scr);
if (await js("performance.getEntriesByType('navigation').length !== 1 || !window.__fm")) fail("the page reloaded");
ok("the page does not scroll in FULL SCREEN (a swipe up, a pull down, a finger dragged): scroll 0, the picture at the top");
const vars = await js(`(() => { const s = document.documentElement.style; return { h: s.getPropertyValue("--app-h"), w: s.getPropertyValue("--app-w"), l: s.getPropertyValue("--sal"), r: s.getPropertyValue("--sar"), t: s.getPropertyValue("--sat"), b: s.getPropertyValue("--sab"), ih: innerHeight, iw: innerWidth }; })()`);
if (vars.h !== vars.ih + "px" || vars.w !== vars.iw + "px") fail("--app-h / --app-w not the window: " + JSON.stringify(vars));
for (const k of "lrtb") if (!/^\d+(\.\d+)?px$/.test(vars[k])) fail("safe area variable not set: " + JSON.stringify(vars));
const pic = await js(`(() => { const r = document.querySelector(".fm1-screen").getBoundingClientRect(); return [r.width, r.height]; })()`);
if (pic[1] > vars.ih + 0.5 || pic[0] < vars.iw - 1) fail("the picture does not fit the window: " + pic + " in " + vars.iw + "x" + vars.ih);
ok(`the variables: --app-h ${vars.h}, --app-w ${vars.w}, --sal ${vars.l} --sar ${vars.r} --sat ${vars.t} --sab ${vars.b}; the picture ${pic.map(Math.round).join(" x ")}`);
// (a phone with a notch on its side: the safe areas, where this Chrome can pretend them)
let insets = "";
try { await cdp("Emulation.setSafeAreaInsetsOverride", { insets: { left: 47, right: 47, top: 0, bottom: 21 } }); insets = "ok"; } catch (e) { insets = e.message; }
if (insets === "ok") {
  await js(`dispatchEvent(new Event("resize")), 1`); await wait(200);
  const sa = await js(`["--sal", "--sar", "--sat", "--sab"].map((k) => document.documentElement.style.getPropertyValue(k))`);
  if (sa.join() !== "47px,47px,0px,21px") fail("safe areas 47/47/0/21 read as " + sa);
  await cdp("Emulation.setSafeAreaInsetsOverride", { insets: {} }); await js(`dispatchEvent(new Event("resize")), 1`);
  ok("a notch at the side (insets 47, 47, 0, 21): --sal --sar --sat --sab " + sa.join(" "));
} else console.log("note: this Chrome cannot pretend safe areas (" + insets + "): checked as 0 only");
if (!(await until("window.__wl > 0", 4000))) fail("the wake lock was not asked for");
ok("the wake lock asked for (" + (await js("window.__wl")) + "x)");
if (!(await js(`(() => { const e = new MouseEvent("contextmenu", { bubbles: true, cancelable: true }); document.querySelector(".fm1-screen").dispatchEvent(e); return e.defaultPrevented; })()`))) fail("a long press opens a menu in FULL SCREEN");
if (await js(`getComputedStyle(document.body).userSelect !== "none" && getComputedStyle(document.body).webkitUserSelect !== "none"`)) fail("text can be selected in FULL SCREEN");
ok("no long-press menu, no selection in FULL SCREEN");
// the sound: away and back
await js("window.__fm.n.context.suspend()");
if ((await js("window.__fm.n.context.state")) !== "suspended") fail("could not suspend the sound for the check");
await cdp("Emulation.setFocusEmulationEnabled", { enabled: true });
await js(`document.dispatchEvent(new Event("visibilitychange")), 1`);
if (!(await until(`window.__fm.n.context.state === "running"`, 3000))) fail("the sound did not come back with the page");
ok("the sound comes back with the page (suspended, then visibilitychange: running)");
// back: stays in the game
await js("history.back(), 1"); await wait(500);
if (!(await js(`document.getElementById("fm").classList.contains("full") && !!history.state && !!history.state.fmArcaveFull`))) fail("back left FULL SCREEN or the guard is gone");
ok("a back swipe (history back) stays in the game, in FULL SCREEN");
// out of FULL SCREEN: all undone
await js(`document.fullscreenElement ? document.exitFullscreen() : document.getElementById("fm").classList.remove("full"), 1`);
await wait(600);
if (await js(`document.getElementById("fm").classList.contains("full")`)) await js(`document.getElementById("fm").classList.remove("full"), 1`), await wait(300);
if (await js(`document.documentElement.classList.contains("app-full")`)) fail("out of FULL SCREEN: html.app-full still set");
if (/user-scalable=no/.test(await js(`document.querySelector('meta[name="viewport"]').content`))) fail("out of FULL SCREEN: the page still cannot zoom");
if (await js(`!!(history.state && history.state.fmArcaveFull)`)) fail("out of FULL SCREEN: the back guard left in the history");
ok("out of FULL SCREEN: the viewport (zoom allowed), the page and the history as they were");

// ---- an iPhone (no full screen for pages) ----
const IPHONE = "Mozilla/5.0 (iPhone; CPU iPhone OS 18_1 like Mac OS X) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/18.1 Mobile/15E148 Safari/604.1";
await cdp("Emulation.setUserAgentOverride", { userAgent: IPHONE, platform: "iPhone" });
const noFs = await cdp("Page.addScriptToEvaluateOnNewDocument", { source: "delete Element.prototype.requestFullscreen; delete Element.prototype.webkitRequestFullscreen; delete Document.prototype.exitFullscreen;" });
for (const [w, h] of [[844, 390], [390, 844], [667, 375]]) {
  await view(w, h);
  await cdp("Page.navigate", { url: url + "index.html?ios" + w }); await wait(900);
  if (!(await shown("app-tip"))) fail(`iPhone ${w}x${h}: no ADD TO HOME SCREEN FOR FULL SCREEN on the first screen`);
  const t = await js(`(() => { const e = document.getElementById("app-tip"), r = e.getBoundingClientRect(), b = e.querySelector("button").getBoundingClientRect(); return { text: e.textContent, svg: !!e.querySelector("svg[aria-label=Share]"), inside: r.top >= 0 && r.bottom <= innerHeight + document.getElementById("choose").scrollHeight && r.left >= 0 && r.right <= innerWidth, bw: b.width, bh: b.height }; })()`);
  if (!/ADD TO HOME SCREEN FOR FULL SCREEN/.test(t.text) || !t.svg || !t.inside || t.bw < 44 || t.bh < 44) fail("the iPhone line: " + JSON.stringify(t));
  await js(`document.getElementById("app-tip").scrollIntoView({ block: "center" }), 1`);
  await shot(`iphone-tip-${w}x${h}`);
}
ok("an iPhone: ADD TO HOME SCREEN FOR FULL SCREEN, the share icon drawn, on the phone's first screen at 844x390, 390x844, 667x375 (its close button 44 px)");
await tapId("#app-tip button");
if (await shown("app-tip")) fail("the iPhone line not dismissed");
await cdp("Page.reload"); await wait(900);
if (await shown("app-tip")) fail("the iPhone line came back after it was dismissed");
ok("dismissed, and not shown again");
await view(844, 390);
await js(`localStorage.removeItem("fm-arcave-app-tip"), 1`);
await cdp("Page.navigate", { url: url + "index.html?ios-full" }); await wait(900);
await tapId("#ph-land");
if (!(await until("!!window.__fm"))) fail("iPhone: the game did not start");
await wait(500);
const ip = await js(`(() => { const r = document.querySelector(".fm1-screen").getBoundingClientRect(); return [r.left, r.top, r.width, r.height, innerWidth, innerHeight, document.documentElement.classList.contains("app-full")]; })()`);
if (!ip[6] || !(ip[2] > ip[4] - 1.5 || ip[3] > ip[5] - 1.5) || ip[0] < -0.5 || ip[1] < -0.5 || ip[0] + ip[2] > ip[4] + 0.5 || ip[1] + ip[3] > ip[5] + 0.5) fail("iPhone FULL SCREEN: the picture is not as large as the window: " + ip);
await shot("iphone-full");
ok(`an iPhone's FULL SCREEN: the picture ${Math.round(ip[2])} x ${Math.round(ip[3])} in a ${ip[4]} x ${ip[5]} window`);
// started from the home screen
await cdp("Page.removeScriptToEvaluateOnNewDocument", { identifier: noFs.identifier });
const home = await cdp("Page.addScriptToEvaluateOnNewDocument", { source: "Object.defineProperty(Navigator.prototype, 'standalone', { configurable: true, get: () => true });" });
await cdp("Page.navigate", { url: url + "index.html?home" }); await wait(300);
if (!(await until("!!window.__fm"))) fail("started from the home screen: the game did not start by itself");
await wait(800);
if (await shown("choose") || !(await js(`document.getElementById("fm").classList.contains("full")`))) fail("started from the home screen: not straight into the game in FULL SCREEN");
if (await shown("app-tip")) fail("started from the home screen: still asks to add it to the home screen");
if (await shown("app-go")) fail("started from the home screen with the sound allowed: TAP TO PLAY shown all the same");
await shot("home-start");
ok("started from the home screen: straight into the game, FULL SCREEN, no question, no tip");
// (the sound held back until a touch: TAP TO PLAY, and one tap starts it)
const held = await cdp("Page.addScriptToEvaluateOnNewDocument", { source: `{ const A = window.AudioContext, r = A.prototype.resume; window.AudioContext = class extends A { constructor(o) { super(o); if (!window.__allow) super.suspend(); } }; A.prototype.resume = function () { return window.__allow ? r.call(this) : Promise.resolve(); }; addEventListener("pointerdown", () => { window.__allow = true; }, true); }` });
await cdp("Page.navigate", { url: url + "index.html?home2" }); await wait(1500);
if (!(await shown("app-go"))) fail("started from the home screen, the sound waiting for a touch: no TAP TO PLAY");
await shot("home-tap-to-play");
await tapId("#app-go");
if (await shown("app-go")) fail("TAP TO PLAY not gone at a tap");
if (!(await until(`!!window.__fm && window.__fm.n.context.state === "running"`))) fail("TAP TO PLAY: the sound did not start");
ok("started from the home screen, the sound waiting for a touch: TAP TO PLAY, one tap and the game plays");
for (const s of [home, held]) await cdp("Page.removeScriptToEvaluateOnNewDocument", { identifier: s.identifier });
await cdp("Emulation.setUserAgentOverride", { userAgent: "" });

// ---- tools/serve_https.py ----
const hp = 20000 + Math.floor(Math.random() * 20000);
https = spawn("python3", ["tools/serve_https.py", "build/emu", String(hp), "--host", "127.0.0.1"], { stdio: ["ignore", "pipe", "pipe"] });
let said = "";
https.stdout.on("data", (d) => { said += d; }); https.stderr.on("data", (d) => { said += d; });
for (let i = 0; i < 100 && !/https:\/\//.test(said); i++) await wait(100);
const m = /(https:\/\/\S+)/.exec(said);
if (!m) fail("serve_https.py printed no address: " + said);
await cdp("Page.navigate", { url: m[1] }); await wait(1200);
if (!(await js("isSecureContext && location.protocol === 'https:'"))) fail("serve_https: not a secure page");
await tapId("#ph-land");
if (!(await until("!!window.__fm && !!window.__fm.last", 15000))) fail("serve_https: the game did not start over HTTPS");
await shot("https");
ok("tools/serve_https.py serves build/emu over HTTPS (" + m[1] + "): a secure page, the game starts and plays");
clearTimeout(timer); cleanup(); process.exit(0);
