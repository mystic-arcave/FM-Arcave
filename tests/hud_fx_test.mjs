// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's FX deck, held buttons and octave (web/emu/hud_fx.js, touch-hud-prompts.md H4) through the real emulator
// page with the real game (build/emu), in headless Chrome at 844 x 390 with touch, driven by fingers only (CDP touch
// events), every result read back from the game's own state (the HUD's context, made from the game's block):
//   the cave; FX held 700 ms on its chip: the ring runs, the deck comes on the knobs' side, the game latches and the chip
//   says LATCHED (and stays at the buttons' edge); FX held again with one finger while another scrubs the effect's dots
//   and drags STRENGTH: the effect's name changes on the deck and in the game, strength goes down, and the latch stays
//   (a hold where a knob turned neither latches nor unlatches); a tap on the lit chip: unlatched;
//   FX locked by dragging its chip inward: held, the deck stays with no finger, the game latches; a tap lets it go: the
//   deck goes, the chip tells the truth (LATCHED); OCT+ in the rail: the octave shown and the "oct" event change.
//   node tests/hud_fx_test.mjs            (after web/emu/build.sh; Chrome from $CHROME)
//   SHOTS=dir node tests/hud_fx_test.mjs  also keeps pictures of each state, and of the deck at the other window sizes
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
const profile = mkdtempSync(join(tmpdir(), "fm1-hudfx-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run", "--no-default-browser-check",
  "--disable-gpu", "--hide-scrollbars", "--autoplay-policy=no-user-gesture-required", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
function cleanup() { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } }
const timer = setTimeout(() => fail("timed out"), 150000);
const wsUrl = await new Promise((go, no) => { let e = ""; chrome.stderr.on("data", (d) => { e += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(e); if (m) go(m[1]); }); chrome.on("exit", () => no(new Error(e))); }).catch((e) => fail(e.message));
const port = new URL(wsUrl).port;
let target = null;
for (let i = 0; i < 50 && !target; i++) { target = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find((t) => t.type === "page"); if (!target) await wait(100); }
const ws = new WebSocket(target.webSocketDebuggerUrl);
await new Promise((go) => { ws.onopen = go; });
let seq = 0; const waiting = new Map();
ws.onmessage = (m) => { const d = JSON.parse(m.data); if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); } };
const cdp = (method, params = {}) => new Promise((go, no) => { const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : go(d.result))); ws.send(JSON.stringify({ id, method, params })); });
const js = async (expr) => { const r = await cdp("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true }); if (r.exceptionDetails) fail("page: " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text)); return r.result.value; };
await cdp("Page.enable"); await cdp("Runtime.enable");
async function view(w, h) {
  await cdp("Emulation.setDeviceMetricsOverride", { width: w, height: h, deviceScaleFactor: 2, mobile: true, screenWidth: w, screenHeight: h });
  await cdp("Emulation.setTouchEmulationEnabled", { enabled: true, maxTouchPoints: 5 });
}

// a save with the jukebox mended (as touch_page_test's), so the cave is the cave as players know it
const save = Buffer.alloc(192); save.writeUInt32LE(0x41434156, 0); save[6] = 4; save[10] = 90; save[11] = 2;
await view(844, 390);
await cdp("Page.navigate", { url }); await wait(600);
await js(`localStorage.setItem("fm-arcave-emu-save", "${save.toString("base64")}"), localStorage.setItem("fm-arcave-emu-touch-hint", "9"), sessionStorage.setItem("fm1-full-note", "1"), localStorage.removeItem("fm-arcave-hud"), 1`);
await cdp("Page.reload"); await wait(1200);

// fingers: CDP touch events with every finger down listed each time
const down = new Map();
const touch = (type) => cdp("Input.dispatchTouchEvent", { type, touchPoints: [...down].map(([id, [x, y]]) => ({ x, y, id })) });
const fDown = async (id, x, y) => { down.set(id, [x, y]); await touch("touchStart"); };
const fMove = async (id, x, y, steps = 8, ms = 120) => { const [x0, y0] = down.get(id); for (let i = 1; i <= steps; i++) { down.set(id, [x0 + (x - x0) * i / steps, y0 + (y - y0) * i / steps]); await touch("touchMove"); await wait(ms / steps); } };
// (a finger lifted: touchEnd naming only that finger; Chrome releases the points a touchEnd lists and keeps the others)
const fUp = async (id) => { const [x, y] = down.get(id); down.delete(id); await cdp("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [{ x, y, id }] }); };
const tapAt = async (x, y, ms = 90) => { await fDown(9, x, y); await wait(ms); await fUp(9); await wait(350); };
const mid = (sel) => js(`(() => { const e = document.querySelector(${JSON.stringify(sel)}); if (!e) return null; const r = e.getBoundingClientRect(); return r.width ? [r.left + r.width / 2, r.top + r.height / 2, r.left, r.top, r.width, r.height] : null; })()`);

const land = await mid("#ph-land");
if (!land) fail("no LANDSCAPE on the phone's first screen");
await tapAt(land[0], land[1]);
for (let i = 0; i < 100 && !(await js("!!window.__fm")); i++) await wait(100);
if (!(await js("!!window.__fm"))) fail("the game did not start");
await js(`(() => { const n = window.__fm.n, page = n.port.onmessage; window.__calls = new Map(); let k = 0;
  n.port.onmessage = (e) => { if (e.data.type === "called") { window.__calls.get(e.data.id)?.(e.data.v); window.__calls.delete(e.data.id); } else page(e); };
  window.__call = (fn, ...args) => new Promise((go) => { const id = ++k; window.__calls.set(id, go); n.port.postMessage({ type: "call", id, fn, args }); }); return 1; })()`);
const call = (fn, ...args) => js(`Promise.race([window.__call(${JSON.stringify(fn)}, ...${JSON.stringify(args)}), new Promise((r) => setTimeout(() => r("TIMEOUT"), 3000))])`);
const H = `document.getElementById("fm").fmHud`;
for (let i = 0; i < 50 && !(await js(`!!(${H} && ${H}.state.active)`)); i++) await wait(100);
if (!(await js(`!!(${H} && ${H}.state.active)`))) fail("the HUD is not on in FULL SCREEN");
ok("FULL SCREEN with the touch HUD on");
const fxs = () => js(`JSON.stringify(${H}.state.ctx && ${H}.state.ctx.fx)`).then((s) => JSON.parse(s));
const S = process.env.SHOTS; let shotN = 0;
const shot = async (name, ms = 250) => { if (!S) return; await wait(ms); const q = await cdp("Page.captureScreenshot", { format: "png" }); writeFileSync(join(S, `${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(q.data, "base64")); };
const rails = (l, r) => js(`${H}.rail("left", ${l}), ${H}.rail("right", ${r}), 1`);
// (round 2: a control's side is its layout's; the tab of the side it lives on)
const tabOf = async (key) => mid(".hud-tab." + ((await js(`${H}.homeSide(${JSON.stringify(key)})`)) || ((await js(`${H}.layout().buttons`)) === "left" ? "l" : "r")));
const until = async (expr, ms = 2000) => { for (let t = 0; t < ms; t += 50) { if (await js(expr)) return true; await wait(50); } return false; };

// ---- the cave
await call("web_touch_goto", 12); await wait(3000);
await rails(false, false); await wait(300);
const c0 = await js(`${H}.state.ctx && ${H}.state.ctx.scene`);
if (c0 !== "cave") fail("not in the cave: " + c0);
let f = await fxs();
if (!f.can || f.latched) fail("FX should be the effects' and unlatched in the cave: " + JSON.stringify(f));
ok("the cave: FX is the effects', unlatched");
await shot("cave-rest");

// ---- FX held 700 ms on its chip in the buttons' rail: the ring, the deck, latched
let tabL = await tabOf("b2");
await tapAt(tabL[0], tabL[1]); await wait(250);
let fxc = await mid('.hud-rail.open .hud-chip[data-b="2"]');
if (!fxc) fail("no FX chip in the buttons' rail");
if (!(await js(`document.querySelector('.hud-rail.open .hud-chip[data-b="2"]').classList.contains("hfx-hasHold")`))) fail("FX's chip has no hold mark");
await fDown(1, fxc[0], fxc[1]); await wait(260);
if (!(await js(`document.querySelector('.hud-rail.open .hud-chip[data-b="2"]').classList.contains("hfx-run")`))) fail("no ring running round the FX chip while held");
await shot("fx-ring", 0);
await wait(300);
if (!(await until(`!!document.querySelector(".hud-deck .hfx-deck") && ${H}.railOpen("knobs")`, 800))) fail("the FX deck did not come on the knobs' side while FX was held");
f = await fxs();
if (!f.held) fail("the game does not see FX held");
await wait(200);
await shot("fx-deck-latching", 0);
await fUp(1); await wait(400);
f = await fxs();
if (!f.latched) fail("held 760 ms with no knob turned, FX did not latch: " + JSON.stringify(f));
const lbl = await js(`document.querySelector('.hud-rail.open .hud-chip[data-b="2"] small').textContent`);
if (lbl !== "LATCHED") fail("the latched chip says " + lbl);
if (!(await until(`!document.querySelector(".hud-deck .hfx-deck")`, 800))) fail("the deck stayed after FX was let go");
ok("FX held on its chip: ring, deck on the knobs' side, latched, the chip says LATCHED, the deck goes on letting go");
await rails(false, false); await wait(400);
if (!(await until(`!!document.querySelector('.hud-chip.called.hfx-latched[data-b="2"]')`, 1500))) fail("the latched FX chip does not stay at the buttons' edge");
ok("latched, the FX chip stays at the buttons' edge, lit");
await shot("fx-latched-rest", 600);
// it flashes with the beat (the game's clock): at least one flash in two seconds at EVERY BEAT
const beats = await js(`new Promise((go) => { let n = 0; const o = new MutationObserver(() => { if (document.querySelector(".hud-chip.hfx-beat")) n++; }); o.observe(document.querySelector(".hud"), { subtree: true, attributes: true, attributeFilter: ["class"] }); setTimeout(() => { o.disconnect(); go(n); }, 2000); })`);
if (!beats) fail("the latched chip never flashed with the effect's beat");
ok("the latched chip flashes on the effect's firings (" + beats + " class changes in 2 s)");

// ---- FX held again (latched: no unlatch on a long hold) + a second finger on the deck: the effect scrubbed, STRENGTH dragged
fxc = await mid('.hud-chip.called[data-b="2"]');
await fDown(1, fxc[0], fxc[1]); await wait(650);
if (!(await until(`!!document.querySelector(".hud-deck .hfx-deck")`, 800))) fail("no deck with the latched FX held");
await shot("fx-deck-latched", 100);
const eff = await mid(".hfx-step.eff .hfx-dots");
const startK = (await fxs()).effect;
const dotX = (i) => eff[2] + eff[4] * (i + 0.5) / 12;
await fDown(2, dotX(startK), eff[1]);
await fMove(2, dotX(5), eff[1], 10, 300);
await wait(100);
const deckName = await js(`document.querySelector(".hfx-step.eff b").textContent`);
if (deckName !== "MIRROR") fail("the deck says " + deckName + " after scrubbing to the sixth dot");
await shot("fx-deck-scrub", 0);
await fUp(2);
if (!(await until(`${H}.state.ctx.fx.effect === 5`, 2000))) fail("the game's effect did not follow the deck: " + JSON.stringify(await fxs()));
ok("the effect scrubbed on the deck: MIRROR on the deck and in the game (from " + startK + ")");
const str = await mid('.hfx-fader[data-e="2"]');
const s0 = (await fxs()).strength;
await fDown(2, str[0], str[1]); await fMove(2, str[0], str[1] + 40, 8, 200); await fUp(2);
if (!(await until(`${H}.state.ctx.fx.strength === ${s0 - 20}`, 1500))) fail("STRENGTH dragged down 4 detents: " + (await fxs()).strength + ", wanted " + (s0 - 20));
const shownS = await js(`document.querySelector('.hfx-fader[data-e="2"] em').textContent`);
if (+shownS !== s0 - 20) fail("the deck shows strength " + shownS);
const q2name = await js(`document.querySelector('.hfx-fader[data-e="3"] b').textContent`);
if (q2name !== "WHICH WAY") fail("KNOB 2's name for MIRROR is " + q2name);
ok("STRENGTH dragged: " + s0 + " -> " + (s0 - 20) + " in the game and on the deck; KNOB 2 named WHICH WAY for MIRROR");
await shot("fx-deck-set", 100);
await fUp(1); await wait(400);
f = await fxs();
if (!f.latched) fail("a hold where knobs turned unlatched FX (it must neither latch nor unlatch)");
ok("a hold with knobs turned leaves the latch on");

// ---- a tap on the lit chip: unlatched
await rails(false, false); await wait(400);
fxc = await mid('.hud-chip.called[data-b="2"]');
if (!fxc) fail("no lit FX chip at rest to tap");
await fDown(1, fxc[0], fxc[1]); await wait(60);
const pressedSays = await js(`document.querySelector('.hud-chip.called[data-b="2"] small').textContent`);
if (pressedSays !== "UNLATCH") fail("pressed, the latched chip says " + pressedSays);
await fUp(1); await wait(500);
f = await fxs();
if (f.latched) fail("a tap on the lit chip did not unlatch");
if (!(await until(`!document.querySelector('.hud-chip.called[data-b="2"]')`, 1500))) fail("the FX chip stays at the edge after unlatching");
ok("a tap on the lit chip unlatches (it says UNLATCH while pressed); the chip goes");
await shot("fx-unlatched", 300);

// ---- lock FX (dragged inward) and unlock: held with no finger, the deck stays, the game latches; a tap lets go
await tapAt(tabL[0], tabL[1]); await wait(250);
fxc = await mid('.hud-rail.open .hud-chip[data-b="2"]');
const inw = fxc[0] > (await js("innerWidth")) / 2 ? -70 : 70;   // (toward the middle, from whichever side FX lives on)
await fDown(1, fxc[0], fxc[1]); await fMove(1, fxc[0] + inw, fxc[1], 6, 120); await fUp(1); await wait(800);
f = await fxs();
if (!f.held) fail("a locked FX chip does not hold FX");
if (!(await js(`!!document.querySelector(".hud-deck .hfx-deck") && ${H}.railOpen("knobs")`))) fail("the deck is not open with FX locked");
if (!f.latched) fail("locked with no knob turned for 500 ms, the game should have latched (docs/FX.md)");
await wait(4500);
if (!(await js(`!!document.querySelector(".hud-deck .hfx-deck") && ${H}.railOpen("knobs")`))) fail("the deck closed by itself while FX was locked");
ok("FX locked: held with no finger, the deck stays open (past the rails' 4 s), the game latched");
await shot("fx-locked", 0);
const lk = await mid('.hud-chip.locked[data-b="2"]');
if (!lk) fail("no locked FX chip to tap");
await tapAt(lk[0], lk[1]); await wait(400);
f = await fxs();
if (f.held) fail("a tap on the locked chip did not let FX go");
if (!(await until(`!document.querySelector(".hud-deck .hfx-deck")`, 1000))) fail("the deck stayed after FX was let go");
if (!f.latched) fail("let go after a long hold, FX should still be latched");
const says = await js(`[...document.querySelectorAll('.hud-chip[data-b="2"]')].filter((c) => c.getBoundingClientRect().width).map((c) => c.querySelector("small").textContent)`);
if (!says.length || says.some((s) => s !== "LATCHED")) fail("after unlocking the chip says " + JSON.stringify(says) + ", the game: latched");
ok("unlocked: FX let go, the deck gone, the chip tells the truth: LATCHED");
await rails(false, false); await wait(400);
fxc = await mid('.hud-chip.called[data-b="2"]');
await tapAt(fxc[0], fxc[1], 80); await wait(300);
if ((await fxs()).latched) fail("could not unlatch after the lock");

// ---- OCT+ in the rail: the octave shown and the event
await js(`window.__oct = []; ${H}.on("oct", (o) => window.__oct.push(o.oct)), 1`);
tabL = await tabOf("oct");
await tapAt(tabL[0], tabL[1]); await wait(250);
const o0 = await js(`${H}.state.oct && ${H}.state.oct.oct`);
const shown0 = await js(`document.querySelector(".hud-rail.open .hud-oct .hud-octv b")?.textContent ?? null`);
const up = await mid('.hud-rail.open .hud-chip[data-b="1"]');
if (!up) fail("no OCT+ in the buttons' rail");
await tapAt(up[0], up[1], 100); await wait(500);
const o1 = await js(`${H}.state.oct && ${H}.state.oct.oct`);
const shown1 = await js(`document.querySelector(".hud-rail.open .hud-oct .hud-octv b")?.textContent ?? null`);
if (o1 !== o0 + 1) fail(`OCT+ took the octave from ${o0} to ${o1}`);
if (shown1 === shown0 || shown1 !== (o1 > 0 ? "+" + o1 : String(o1))) fail(`the rail shows the octave ${shown0} -> ${shown1}`);
if (!(await js(`window.__oct.includes(${o1})`))) fail("no \"oct\" event with the new octave");
const pair = await js(`(() => { const p = ${H}.octPair(); document.body.appendChild(p); const t = p.querySelector(".hfx-octv b").textContent; p.remove(); return t; })()`);
if (pair !== shown1) fail("hud.octPair() shows " + pair);
ok(`OCT+: the octave ${o0} -> ${o1}, shown in the rail (${shown1}), by hud.octPair() and the "oct" event`);
await shot("oct-up", 200);
await tapAt(...(await mid('.hud-rail.open .hud-chip[data-b="0"]')).slice(0, 2), 100);

// ---- a held button that gives the knobs other work: an instrument's ENV held on its chip opens the knobs' side with
// the shape knobs' names, says what holding does, and closes it again on letting go
await call("web_to_room"); await wait(2500); await call("web_room_open", 1); await wait(1800);
await rails(false, false); await wait(400);
if ((await js(`${H}.state.ctx.scene`)) !== "instrument") fail("not in an instrument: " + (await js(`${H}.state.ctx.id`)));
await tapAt(...(await tabOf("b4")).slice(0, 2)); await wait(250);
const env = await mid('.hud-rail.open .hud-chip[data-b="4"]');
if (!env) fail("no ENV chip in the instrument's rail");
if (!(await js(`document.querySelector('.hud-rail.open .hud-chip[data-b="4"]').classList.contains("hfx-hasHold")`))) fail("ENV has no hold mark");
await fDown(1, env[0], env[1]);
if (!(await until(`${H}.railOpen("knobs") && [...document.querySelectorAll(".hud-rail .hud-knob b")].some((b) => b.textContent === "ATTACK")`, 2000))) fail("ENV held: the knobs' side did not open with ATTACK");
const envSays = await js(`document.querySelector('.hud-rail.open .hud-chip[data-b="4"] small').textContent`);
if (envSays !== "SHAPE KNOBS") fail("ENV held says " + envSays);
await shot("env-held", 100);
await fUp(1);
if (!(await until(`!${H}.railOpen("knobs")`, 1500))) fail("the knobs' side stayed open after ENV was let go");
ok("an instrument's ENV held: the knobs' side opens with ATTACK ..., the chip says SHAPE KNOBS, it closes on letting go");
await rails(false, false);

// ---- the deck at the other windows (pictures only): FX held by a lock, then let go
if (S) {
  for (const [w, h] of [[932, 430], [667, 375], [1180, 820], [390, 844]]) {
    await view(w, h); await wait(900);
    await rails(false, false); await wait(300);
    if (h > w) {
      await wait(1500); await js(`(() => { const t = document.getElementById("turn"); if (t && !t.hidden) t.click(); return 1; })()`); await wait(800);
      await shot(`rest-${w}x${h}-upright`, 300);
      const c = await mid('.hud-rail .hud-chip[data-b="2"]');
      if (c) { await fDown(1, c[0], c[1]); await wait(750); await shot(`deck-${w}x${h}-upright`, 0); await fUp(1); await wait(300); const r = await mid('.hud-rail .hud-chip[data-b="2"]'); if (r) await tapAt(r[0], r[1], 80); }
      continue;
    }
    await tapAt(...(await tabOf("b2")).slice(0, 2)); await wait(250);
    const c = await mid('.hud-rail.open .hud-chip[data-b="2"]');
    await fDown(1, c[0], c[1]); await wait(750);
    await shot(`deck-${w}x${h}`, 0);
    await fUp(1); await wait(300);
    await rails(false, false); await wait(500);
    await shot(`latched-${w}x${h}`, 200);
    const r = await mid('.hud-chip.called[data-b="2"]');
    if (r) await tapAt(r[0], r[1], 80);
  }
  await view(844, 390);
}
clearTimeout(timer); cleanup(); process.exit(0);
