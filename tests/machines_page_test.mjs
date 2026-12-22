// SPDX-License-Identifier: GPL-3.0-only
// The MACHINES page as a catalogue, and its manual (web/site/machines/index.html; W1, 2026-12-03), in headless Chrome,
// clicked as a player would. The page is served as the site serves it: the page and its pictures from web/site, the
// catalogue and the files from build/machines (tools/mm_build.py), the browser build's modules from build/emu.
//   node tests/machines_page_test.mjs     (after web/emu/build.sh and tools/mm_build.py; Chrome from $CHROME)
//   SHOTS=dir node ...                    also keeps pictures of the page there (the catalogue, a blurb, the manual, a phone)
// The page loads with no error; a card for each machine and instrument (the firmware's own and every one in
// catalog.json), each with its picture; a card opens its blurb (name, how you play, its buttons, its numbers, a link to
// its manual entry); with no Arcave connected the blurb offers to connect; THE BROWSER'S GAME connected, the blurb's
// load buttons load THE SPRING into a place and GLOW CAPS onto a ledge, the pressed button filling to LOADED, the ledges
// and places above showing it; #manual with its contents, every link of it and of the manual landing on an entry,
// #manual-machines, #manual-room and #manual-<name> for every catalogue entry; the manual is what docs/manual/*.md make
// (tools/manual_html.py --check); and a phone-wide window has nothing wider than itself.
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
let cleanup = () => {};
const fail = (m) => { console.error("FAIL", m); cleanup(); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
if (!existsSync("build/machines/catalog.json") || !existsSync("build/emu/fm-arcave.wasm")) { console.error("FAIL run web/emu/build.sh and tools/mm_build.py first"); process.exit(1); }

// ---------------------------------------------------------------- the manual is what docs/manual/*.md make
try { execFileSync(process.env.PYTHON || "python3", ["tools/manual_html.py", "--check"], { stdio: "pipe" }); }
catch (e) { fail(String(e.stderr || e.message).trim()); }
ok("the page's manual is what docs/manual/*.md make (tools/manual_html.py --check)");

const catalog = JSON.parse(readFileSync("build/machines/catalog.json", "utf8"));
const TYPES = { ".css": "text/css", ".html": "text/html", ".js": "text/javascript", ".wasm": "application/wasm", ".json": "application/json", ".png": "image/png" };
const errors = [];
const server = createServer((q, r) => {
  const f = q.url.split("?")[0];
  let body = null;
  try {
    if (f === "/machines/" || f === "/machines/index.html") body = readFileSync("web/site/machines/index.html");
    else if (f === "/site.css") body = readFileSync("web/site/site.css");
    else if (f === "/winter.css") body = readFileSync("web/site/winter.css");   // (the site in winter)
    else if (f === "/i18n.js") body = readFileSync("web/site/i18n.js");   // (the site's language menu, 2026-12-13)
    else if (f.startsWith("/i18n/")) body = readFileSync("web/site/i18n/" + f.slice(6));
    else if (f.startsWith("/machines/img/")) body = readFileSync("web/site/machines/img/" + f.slice(14));
    else if (f.startsWith("/machines/")) body = readFileSync("build/machines/" + f.slice(10));
    else if (f.startsWith("/emu/")) body = readFileSync("build/emu/" + f.slice(5));
    else if (f.startsWith("/home/")) body = readFileSync("web/site/home/" + f.slice(6));
  } catch { body = null; }
  if (body === null) { if (!/favicon|fonts|home\//.test(f)) errors.push("404 " + f); r.writeHead(404); r.end(); return; }
  r.writeHead(200, { "content-type": TYPES[extname(f)] || (f.endsWith("/") ? "text/html" : "application/octet-stream") }); r.end(body);
});
await new Promise((go) => server.listen(0, "127.0.0.1", go));
const url = `http://127.0.0.1:${server.address().port}/machines/`;
const chromePath = findChrome();
if (!chromePath) { console.error("FAIL no Chrome (set CHROME)"); process.exit(1); }
const profile = mkdtempSync(join(tmpdir(), "fm1-machpage-"));
const chrome = spawn(chromePath, ["--headless=new", "--remote-debugging-port=0", "--user-data-dir=" + profile, "--no-first-run", "--no-default-browser-check",
  "--disable-gpu", "--hide-scrollbars", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
cleanup = () => { try { chrome.kill("SIGKILL"); } catch { /* gone */ } server.close(); try { rmSync(profile, { recursive: true, force: true }); } catch { /* left */ } };
const timer = setTimeout(() => fail("timed out"), 180000);
const wsUrl = await new Promise((go, no) => { let e = ""; chrome.stderr.on("data", (d) => { e += d; const m = /DevTools listening on (ws:\/\/\S+)/.exec(e); if (m) go(m[1]); }); chrome.on("exit", () => no(new Error(e))); }).catch((e) => fail(e.message));
const port = new URL(wsUrl).port;
let target = null;
for (let i = 0; i < 50 && !target; i++) { target = (await (await fetch(`http://127.0.0.1:${port}/json/list`)).json()).find((t) => t.type === "page"); if (!target) await new Promise((r) => setTimeout(r, 100)); }
const ws = new WebSocket(target.webSocketDebuggerUrl);
await new Promise((go) => { ws.onopen = go; });
let seq = 0; const waiting = new Map();
ws.onmessage = (m) => {
  const d = JSON.parse(m.data);
  if (d.id && waiting.has(d.id)) { waiting.get(d.id)(d); waiting.delete(d.id); }
  if (d.method === "Runtime.exceptionThrown") errors.push("page: " + (d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text));
  if (d.method === "Runtime.consoleAPICalled" && d.params.type === "error") errors.push("console: " + d.params.args.map((a) => a.value ?? a.description).join(" "));
};
const cdp = (method, params = {}) => new Promise((go, no) => { const id = ++seq; waiting.set(id, (d) => (d.error ? no(new Error(method + ": " + d.error.message)) : go(d.result))); ws.send(JSON.stringify({ id, method, params })); });
const js = async (expr) => { const r = await cdp("Runtime.evaluate", { expression: expr, returnByValue: true, awaitPromise: true }); if (r.exceptionDetails) fail("page: " + (r.exceptionDetails.exception?.description || r.exceptionDetails.text)); return r.result.value; };
const wait = (ms) => new Promise((r) => setTimeout(r, ms));
let shotN = 0;
const shot = async (name, sel) => {
  if (!process.env.SHOTS) return;
  if (sel) await js(`document.querySelector(${JSON.stringify(sel)}).scrollIntoView({ block: "start", behavior: "instant" })`);
  await wait(250);
  const r = await cdp("Page.captureScreenshot", { format: "png" });
  writeFileSync(join(process.env.SHOTS, `${String(++shotN).padStart(2, "0")}-${name}.png`), Buffer.from(r.data, "base64"));
};
async function until(what, expr, ms = 20000) { for (let t = 0; t < ms; t += 100) { if (await js(expr)) return; await wait(100); } fail(what); }
await cdp("Page.enable"); await cdp("Runtime.enable");
await cdp("Emulation.setDeviceMetricsOverride", { width: 1280, height: 860, deviceScaleFactor: 1, mobile: false });
await cdp("Page.navigate", { url });

// ---------------------------------------------------------------- the cards
const own = ["CRYSTAL ROAD", "JUICE WORKS", "NIGHT BLOOM"], ownInst = ["ROOTS", "THE GEODE", "MUSHROOM RACK", "CRYSTAL SEAM"];
const wantM = [...own, ...catalog.machines.filter((m) => m.id > 2).map((m) => m.name)];
const wantI = [...ownInst, ...catalog.instruments.map((m) => m.name)];
await until("the catalogue was not drawn", `document.querySelectorAll("#cat article").length === ${wantM.length} && document.querySelectorAll("#cat2 article").length === ${wantI.length}`);
const names = await js(`[["#cat"], ["#cat2"]].map(([s]) => [...document.querySelectorAll(s + " article h3")].map((h) => h.textContent))`);
if (names[0].join() !== wantM.join()) fail("the machines' cards: " + names[0].join(", ") + " (wanted " + wantM.join(", ") + ")");
if (names[1].join() !== wantI.join()) fail("the instruments' cards: " + names[1].join(", ") + " (wanted " + wantI.join(", ") + ")");
// (the pictures load as they come near the window: with five machines the last instruments' are a long way down, so each
// one not yet loaded is brought into the window first)
await until("a card's picture did not load", `[...document.querySelectorAll(".cat article img")].every((i) => { if (!i.complete || !i.naturalWidth) i.scrollIntoView({ block: "center", behavior: "instant" }); return i.complete && i.naturalWidth === 240; })`);
await js(`window.scrollTo(0, 0)`);
await shot("top", "body"); await shot("catalogue", "#catalogue"); await shot("instruments", "#cat2");
ok("a card for each of the " + wantM.length + " machines and " + wantI.length + " instruments (the firmware's own and catalog.json's), in order, each with its picture of the game's screen");

// ---------------------------------------------------------------- the manual: an entry for every one of them, every link landing
const slug = (n) => n.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "");
const man = await js(`(() => ({
  manual: !!document.getElementById("manual"), parts: ["manual-machines", "manual-room", "manual-instruments"].filter((id) => !document.getElementById(id)),
  toc: document.querySelectorAll("#manual .toc a").length,
  dead: [...document.querySelectorAll("a[href^='#']")].map((a) => a.getAttribute("href").slice(1)).filter((id) => id && !document.getElementById(id)),
  ids: [...document.querySelectorAll("#manual [id]")].map((e) => e.id),
  cards: [...document.querySelectorAll(".cat article")].map((a) => a.dataset.manual).filter((id) => !document.getElementById(id)) }))()`);
if (!man.manual) fail("no #manual on the page");
if (man.parts.length) fail("the manual has no " + man.parts.join(", "));
if (man.dead.length) fail("links to nothing on the page: #" + man.dead.join(", #"));
if (man.cards.length) fail("cards with no manual entry: " + man.cards.join(", "));
const missing = [...wantM, ...wantI, "GLOW CAPS"].map((n) => "manual-" + slug(n)).filter((id) => !man.ids.includes(id));
if (missing.length) fail("catalogue entries with no manual entry: " + missing.join(", "));
const dup = man.ids.filter((id, k) => man.ids.indexOf(id) !== k);
if (dup.length) fail("ids twice in the manual: " + dup.join(", "));
if (man.toc < wantM.length + wantI.length + 3) fail("the contents list has only " + man.toc + " links");
ok("#manual, #manual-machines, #manual-room, #manual-instruments; an entry #manual-<name> for every card and every catalog.json entry; " + man.toc + " contents links and every # link on the page landing on something");

// ---------------------------------------------------------------- a blurb, with nothing connected
const openCard = (name) => js(`[...document.querySelectorAll(".cat article h3 button")].find((b) => b.textContent === ${JSON.stringify(name)}).click()`);
await openCard("NIGHT BLOOM");
await until("NIGHT BLOOM's card did not open its blurb", `document.getElementById("blurb").open`);
const b1 = await js(`(() => ({ name: document.getElementById("b-name").textContent, play: document.getElementById("b-play").textContent,
  buttons: document.querySelectorAll("#b-buttons dt").length, href: document.getElementById("b-manual").getAttribute("href"),
  loads: [...document.querySelectorAll("#b-loads .btn")].map((b) => b.textContent), pic: document.getElementById("b-pic").naturalWidth }))()`);
if (b1.name !== "NIGHT BLOOM" || b1.play.length < 40 || b1.buttons < 3 || b1.href !== "#manual-night-bloom" || b1.pic !== 240) fail("NIGHT BLOOM's blurb: " + JSON.stringify(b1));
await shot("blurb");
if (b1.loads.length !== 3 || !/BROWSER/.test(b1.loads[2])) fail("the blurb with nothing connected should offer to connect: " + b1.loads.join(" / "));
await js(`document.getElementById("b-manual").click()`);
await until("the manual link did not close the blurb and go to the entry", `!document.getElementById("blurb").open && location.hash === "#manual-night-bloom"`);
await shot("manual-entry"); await shot("manual", "#manual");
ok("NIGHT BLOOM's card opens its blurb: how you play, " + b1.buttons + " buttons, its picture; nothing connected, it offers MY FM-1 (USB, Bluetooth) and THE BROWSER'S GAME; its manual link closes it and lands on #manual-night-bloom");

// ---------------------------------------------------------------- THE BROWSER'S GAME: loads from a blurb
await js(`localStorage.clear()`);
await openCard("THE SPRING");
await until("THE SPRING's blurb", `document.getElementById("blurb").open && document.getElementById("b-name").textContent === "THE SPRING"`);
await js(`[...document.querySelectorAll("#b-loads .btn")].find((b) => /BROWSER/.test(b.textContent)).click()`);
for (let t = 0; t < 300 && !(await js(`!document.getElementById("arcave").hidden && document.querySelectorAll("#b-loads .btn").length === 4`)); t++) await wait(100);
if (await js(`document.getElementById("arcave").hidden || document.querySelectorAll("#b-loads .btn").length !== 4`))
  fail("THE BROWSER'S GAME did not connect: " + await js(`document.getElementById("status").textContent + " | " + [...document.querySelectorAll("#b-loads .btn")].map((b) => b.textContent).join(" / ")`) + " | open " + await js(`document.getElementById("blurb").open + " " + document.getElementById("b-load-p").textContent + " places " + document.querySelectorAll("#places .ledge").length`) + " | " + errors.join(" | "));
const springBtns = await js(`[...document.querySelectorAll("#b-loads .btn")].map((b) => b.textContent + "|" + (b.dataset.key || ""))`);
if (!springBtns.every((t) => /^PLACE \d/.test(t) && /\|place:\d:16$/.test(t))) fail("THE SPRING's load buttons: " + springBtns.join(" / "));
await js(`document.querySelector('#b-loads [data-key="place:1:16"]').click()`);
await until("THE SPRING was not loaded from its blurb", `/is loaded/.test(document.getElementById("status").textContent)`, 30000);
await wait(300);
const sp = await js(`(() => { const b = document.querySelector('#b-loads [data-key="place:1:16"]');
  return { open: document.getElementById("blurb").open, c: b.className, w: b.querySelector("small").textContent, f: b.style.getPropertyValue("--fill"),
    place: [...document.querySelectorAll("#places .ledge")][1].querySelector("h3").textContent, status: document.getElementById("status").textContent }; })()`);
await shot("blurb-loaded");
if (!sp.open || !/\bfill\b/.test(sp.c) || !/\bdone\b/.test(sp.c) || sp.w !== "LOADED" || sp.f !== "100%") fail("THE SPRING's button after loading: " + JSON.stringify(sp));
if (sp.place !== "THE SPRING") fail("place 2 above after loading THE SPRING: " + sp.place);
ok("THE BROWSER'S GAME connected from the blurb: THE SPRING offered for the four places; PLACE 2's button filled to LOADED (100%), the blurb still open, place 2 above showing THE SPRING");
await js(`document.getElementById("b-close").click()`);
await until("CLOSE did not close the blurb", `!document.getElementById("blurb").open`);
await openCard("GLOW CAPS");
await until("GLOW CAPS' blurb", `document.getElementById("blurb").open && document.querySelectorAll("#b-loads .btn").length === 3`);
const g = await js(`(() => ({ facts: document.getElementById("b-facts").textContent, keys: [...document.querySelectorAll("#b-loads .btn")].map((b) => b.dataset.key) }))()`);
if (!/VERSION \d/.test(g.facts) || !/SIZE \d/.test(g.facts) || g.keys.join() !== "ledge:2:16,ledge:1:16,ledge:0:16") fail("GLOW CAPS' blurb: " + JSON.stringify(g));
await js(`document.querySelector('#b-loads [data-key="ledge:0:16"]').click()`);
await until("GLOW CAPS was not loaded from its blurb", `/GLOW CAPS is loaded/.test(document.getElementById("status").textContent)`, 30000);
await wait(300);
const gc = await js(`(() => ({ w: document.querySelector('#b-loads [data-key="ledge:0:16"] small').textContent, ledge: [...document.querySelectorAll("#ledges .ledge")][2].querySelector("h3").textContent }))()`);
if (gc.w !== "LOADED" || gc.ledge !== "GLOW CAPS") fail("GLOW CAPS onto ledge 1: " + JSON.stringify(gc));
await openCard("ROOTS");
await until("ROOTS' blurb", `document.getElementById("b-name").textContent === "ROOTS"`);
const rt = await js(`[...document.querySelectorAll("#b-loads .btn")].map((b) => b.textContent)`);
if (rt.length !== 1 || !/^PLACE 1/.test(rt[0])) fail("ROOTS (the firmware's own of place 1) should offer only place 1: " + rt.join(" / "));
await js(`document.getElementById("blurb").close()`);
ok("GLOW CAPS' blurb: its version and size, a button for each ledge (the high one first); ledge 1's filled to LOADED and the ledge above shows it; ROOTS, the firmware's own, offers only its own place");

// ---------------------------------------------------------------- a phone
await cdp("Emulation.setDeviceMetricsOverride", { width: 390, height: 844, deviceScaleFactor: 2, mobile: true });
await wait(400);
const wide = await js(`(() => { const w = document.documentElement.clientWidth; return [...document.querySelectorAll("body *")].filter((e) => { const r = e.getBoundingClientRect(); return r.width && r.right > w + 1 && !e.closest(".mt"); }).slice(0, 5).map((e) => e.tagName + "." + e.className + " " + Math.round(e.getBoundingClientRect().right)); })()`);
if (wide.length) fail("wider than a phone (390 px): " + wide.join(", "));
await openCard("MOTH LANTERN");
await until("MOTH LANTERN's blurb on a phone", `document.getElementById("blurb").open`);
const dlg = await js(`(() => { const r = document.getElementById("blurb").getBoundingClientRect(); return [r.left, r.right]; })()`);
await shot("phone-blurb"); await js(`document.getElementById("blurb").close()`); await shot("phone-catalogue", "#catalogue"); await shot("phone-manual", "#manual-roots");
if (dlg[0] < 0 || dlg[1] > 390) fail("the blurb on a phone: " + dlg.join(" .. "));
ok("a phone-wide window (390 px): nothing wider than it (the manual's tables scroll in their own box), a blurb inside it");

if (errors.length) fail("the page said: " + errors.slice(0, 5).join(" | "));
ok("no page error, no console error, nothing asked for that is not there");
clearTimeout(timer);
cleanup();
