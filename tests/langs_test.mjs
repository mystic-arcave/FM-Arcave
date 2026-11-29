// SPDX-License-Identifier: GPL-3.0-only
// The language packs (docs/LANGUAGES.md; firmware/src/arcave/ac_lang.h, web/emu/langs.js) without an FM-1: a copy of the
// browser build with its built-in packs left out plays an FM-1 that has only English, over a made-up Web MIDI port on
// one clock (as tests/machines_test.mjs), and the page's own module sends it packs.
//   node tests/langs_test.mjs        (after web/emu/build.sh, which also writes build/lang; the test packs it makes itself)
// A new FM-1: English only, OCT's way opens the languages card. FRANÇAIS sent: kept, the game French, still so after
// the page lets go. A pack cut off halfway (the page gone): no pack, English, the save still wanting French and the card
// lighting it; sent again: French. A piece damaged on the way: sent again, kept. German made for an older firmware (its
// last texts in English), for a newer one (read), of a newer format (refused, English). A save from another FM-1 wanting
// Türkçe: English and the card. The place emptied: English. The page's own checks of a pack. And the browser game with
// its packs: all seven, in the order OCT always went, each by its own name.
import { readFileSync, existsSync } from "node:fs";
import { execFileSync } from "node:child_process";
import { Fm1Langs, parsePack, parseInfo, packChoice, ourPacks, fitNote, FIRMWARE } from "../web/emu/langs.js";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
if (!existsSync("build/lang/index.json")) fail("no build/lang (python3 tools/gen_lang.py)");
execFileSync("python3", ["tools/gen_lang.py", "--testpacks", "build/lang/test"]);
const INDEX = JSON.parse(readFileSync("build/lang/index.json", "utf8"));
const pack = (f) => new Uint8Array(readFileSync("build/lang/" + f));
const FR = pack("fr.fmlang"), DE_OLD = pack("test/de-old.fmlang"), DE_NEW = pack("test/de-new.fmlang"), DE_FMT2 = pack("test/de-fmt2.fmlang"),
  DE_OTHER = pack("test/de-other.fmlang");   // (German as made for firmware 2, GLOW THREAD)

async function fm(store, builtin) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
  ex.web_lang_builtin(builtin ? 1 : 0);
  ex.web_boot();
  return { ex };
}
const cstr = (F, p) => { const m = new Uint8Array(F.ex.memory.buffer); let e = p; while (m[e]) e++; return new TextDecoder().decode(m.subarray(p, e)); };
const tr = (F, id) => cstr(F, F.ex.web_tr(id));
const now_ = (F) => { const v = F.ex.web_lang_now(); return { shown: v & 255, want: v >> 8 & 255, here: v >> 16 }; };
const card = (F) => { const v = F.ex.web_lang_card(); return { up: !!(v & 1), want: v >> 8 & 255 }; };
// a save of 192 bytes (an old version's, which every newer firmware reads): the story at the mended jukebox, language n
const seed = (n) => { const b = new Uint8Array(192), v = new DataView(b.buffer); v.setUint32(0, 0x41434156, true); b[4] = n; b[6] = 4; b[10] = 90; b[11] = 2; return b; };
let now = 0, P = null, link = null, spoil = 0, cutAt = 0;
function port(F) {
  const toFm1 = [], input = { name: "FM-1 MIDI", onmidimessage: null };
  const output = { name: "FM-1 MIDI", send: (d, at) => {
    for (let k = 0; k + 2 < d.length || k === 0; k += 3) {
      const t = at === undefined ? now : at, i = toFm1.findIndex((m) => m[0] > t);
      toFm1.splice(i < 0 ? toFm1.length : i, 0, [t, d[k], d[k + 1], d[k + 2]]);
    }
  } };
  return { F, toFm1, input, access: { inputs: new Map([["i", input]]), outputs: new Map([["o", output]]), onstatechange: null } };
}
let data76 = 0, shows = null;   // (shows: a Set of the FM-1's screens seen, web_fmr_shows, while it is watched)
function run(ms) {
  for (let t = 0; t < ms; t++) {
    now++;
    if (shows && now % 50 === 0) shows.add(P.F.ex.web_fmr_shows());
    while (P.toFm1.length && P.toFm1[0][0] <= now) {
      const [, st, d1, d2] = P.toFm1.shift();
      if (d1 === 76) data76++;
      if (cutAt && d1 === 76 && data76 >= cutAt) continue;       // (the cable pulled: nothing more arrives)
      if (spoil && d1 === 76 && !--spoil) { P.F.ex.web_midi(st, d1, d2 ^ 1); continue; }
      P.F.ex.web_midi(st, d1, d2);
    }
    P.F.ex.web_render(44);
    if (now % 10 === 0) P.F.ex.web_render(1);
    for (let v; (v = P.F.ex.web_midi_out()) >= 0;) P.input.onmidimessage?.({ data: [v & 255, v >> 8 & 127, v >> 16 & 127], target: P.input });
    if (link && now % 20 === 0) link.tick();
  }
}
async function settle(p, what, ms = 90000) {
  let done = false, val, err;
  p.then((v) => { done = true; val = v; }, (e) => { done = true; err = e; });
  for (let t = 0; t < ms && !done; t += 5) { run(5); await null; await null; await null; }
  if (!done) fail(what + ": nothing after " + ms + " ms");
  if (err) throw err;
  return val;
}
const open = async (F) => { P = port(F); link = new Fm1Langs(P.access, { now: () => now }); return (await settle(link.open(), "opening the FM-1's language place")).info; };
const shut = () => { link.close(); run(4000); link = null; };   // (the goodbye; the FM-1 starts again as after a power-on)

// ---------------------------------------------------------------- the page's own checks
{
  const p = parsePack(FR);
  if (p.num !== 3 || p.tag !== "fr" || p.name !== "FRANÇAIS" || p.len !== FR.length || p.firmware !== 1 || FIRMWARE !== 1) fail("the French pack read: " + JSON.stringify(p));
  const bad = (what, b, re) => { try { parsePack(b); } catch (e) { if (re.test(e.message)) return; fail(what + ": " + e.message); } fail(what + " was taken"); };
  const d = FR.slice(); d[d.length >> 1] ^= 1; bad("a pack with a byte changed", d, /damaged/);
  bad("a pack cut short", FR.slice(0, FR.length >> 1), /damaged/);
  bad("a pack of a newer format", DE_FMT2, /newer/);
  bad("another firmware's pack", DE_OTHER, /another firmware/);
  bad("something else", new Uint8Array(100), /not a language pack/);
  if (packChoice(INDEX, ["fr-CA", "en"])?.tag !== "fr" || packChoice(INDEX, ["en-GB", "de"]) !== null || packChoice(INDEX, ["pt-BR"]) !== null || packChoice(INDEX, ["nl"])?.name !== "NEDERLANDS")
    fail("packChoice: the browser's language to a pack");
  if (INDEX.packs.length !== 6 || INDEX.packs.map((x) => x.number).join() !== "1,2,3,4,5,6" || ourPacks(INDEX).length !== 6) fail("index.json: " + JSON.stringify(INDEX.packs.map((x) => x.tag)));
  { // an index that also lists another firmware's packs (one site for several firmwares): those never offered
    const mixed = { ...INDEX, packs: [{ ...INDEX.packs[2], firmware: 2, file: "glow-fr.fmlang" }, ...INDEX.packs] };
    if (ourPacks(mixed).length !== 6 || packChoice(mixed, ["fr"])?.file !== "fr.fmlang") fail("another firmware's pack in the index was offered");
  }
  ok("the page's checks: the French pack read, a changed byte, a cut, a newer format, another firmware's pack, something else refused; another firmware's packs in the list not offered; the browser's language chosen (fr-CA: FRANÇAIS, en-GB: English)");
}

// ---------------------------------------------------------------- the browser game: all seven built in
{
  const B = await fm(seed(0), true);
  const seen = [now_(B).here];
  const names = [tr(B, 0)];
  for (let i = 0; i < 7; i++) { if (B.ex.web_lang_step(1) < 0) fail("the browser game opened the card"); names.push(tr(B, 0)); }
  if (seen[0] !== 7 || names.join() !== "ENGLISH,DEUTSCH,DANSK,FRANÇAIS,ESPAÑOL,TÜRKÇE,NEDERLANDS,ENGLISH" || card(B).up) fail("the browser game's languages: " + seen + " " + names);
  ok("the browser game: seven languages built in, none sent, stepped in the order OCT always went: " + names.slice(0, 7).join(" "));
}

// ---------------------------------------------------------------- an FM-1 with English only
const F = await fm(seed(0), false);
P = port(F); run(1500);
let st = now_(F);
if (st.shown !== 0 || st.here !== 1 || card(F).up) fail("a new FM-1: " + JSON.stringify(st) + " card " + JSON.stringify(card(F)));
if (F.ex.web_lang_step(1) !== -1 || !card(F).up || card(F).want !== 0) fail("OCT's way with English only did not open the card");
run(1000); F.ex.web_keys(1); run(100); F.ex.web_keys(0); run(100);
if (card(F).up) fail("a key did not close the languages card");
ok("a new FM-1 without packs: English, nothing else to step to: the languages card opens instead; a key closes it");

let info = await open(F);
const T = info.texts, ENGLISH = [], last = T - 1;
for (const id of [0, 1, last]) ENGLISH[id] = tr(F, id);
if (info.pack || info.format !== 1 || info.firmware !== 1 || info.placeBytes !== 6 * 4096 || T < 290) fail("an empty place: " + JSON.stringify(info));
ok(`the place read by the page: empty, 24 KiB, format 1, the firmware's ${T} numbered texts`);

// the FM-1's own screen: CONNECTED (a page with no game), never ON THE COMPUTER; LOADING while the pack comes, then LOADED
// (FMS_PAGE 1, FMS_LANG 2; | done << 8; | linked << 16)
run(1200);
if (F.ex.web_fmr_shows() !== (1 | 1 << 16)) fail("the FM-1's screen with the LANGUAGES page: " + F.ex.web_fmr_shows().toString(16) + " (CONNECTED wanted)");
shows = new Set();
let t0 = now, seenN = 0;
let r = await settle(link.send(FR, (n) => { seenN = n; }), "sending FRANÇAIS");
run(100); const after = F.ex.web_fmr_shows(); shows.add(after); run(3000); const later = F.ex.web_fmr_shows();
const seenShows = [...shows]; shows = null;
if (!seenShows.includes(2 | 1 << 16) || seenShows.some((v) => (v & 255) === 0) || after !== (2 | 2 << 8 | 1 << 16) || later !== (1 | 1 << 16))
  fail("the FM-1's screen while FRANÇAIS came: " + seenShows.map((v) => v.toString(16)) + ", after " + after.toString(16) + ", later " + later.toString(16));
ok("the FM-1's screen with the page: CONNECTED, LOADING while the pack comes (never ON THE COMPUTER), LOADED once kept, CONNECTED again");
info = link.info;
if (r !== 0 || seenN !== FR.length || !info.pack || info.pack.num !== 3 || info.shown !== 3 || info.want !== 3 || fitNote(info.pack, info.texts) !== "made for this firmware")
  fail(`FRANÇAIS sent: answer ${r}, ` + JSON.stringify(info));
const sendMs = now - t0;
shut();
if (now_(F).shown !== 3 || tr(F, 0) !== "FRANÇAIS" || tr(F, 1) !== "ARCADE ÉLECTRIQUE SOUTERRAINE" || card(F).up) fail("after the page let go: " + JSON.stringify(now_(F)) + " " + tr(F, 0));
st = now_(F);
if (st.here !== 2) fail("English and French here: " + st.here);
ok(`FRANÇAIS sent by USB in ${(sendMs / 1000).toFixed(1)} s (${FR.length} B in pieces of 1 KiB), checked and kept; the FM-1 starts again in French (FRANÇAIS, ARCADE ÉLECTRIQUE SOUTERRAINE)`);

// a piece damaged on the way: sent again
info = await open(F);
spoil = 3000;
r = await settle(link.send(FR), "sending FRANÇAIS with a byte spoiled");
if (r !== 0 || spoil !== 0 || link.info.pack?.num !== 3) fail("a damaged piece: answer " + r + ", spoil left " + spoil);
ok("a byte spoiled on the way: that piece refused and sent again, the pack kept");

// cut off halfway: the page gone mid-way
data76 = 0; cutAt = Math.floor(FR.length * 8 / 7 / 2);
const half = link.send(FR).catch((e) => e);
run(9000);
cutAt = 0;
link.r.stop(); link = null; run(4000);       // (the page closed: no more hellos; the FM-1 lets go by itself)
st = now_(F);
if (st.shown !== 0 || st.want !== 3 || !card(F).up || card(F).want !== 3 || tr(F, 0) !== "ENGLISH") fail("after a pack cut off: " + JSON.stringify(st) + " " + JSON.stringify(card(F)));
ok("a pack cut off halfway (the cable pulled): no pack, English shown, the save still wanting French and the card lighting FRANÇAIS");
F.ex.web_keys(1); run(100); F.ex.web_keys(0); run(100);
info = await open(F);
if (info.pack) fail("the place after a cut holds " + JSON.stringify(info.pack));
r = await settle(link.send(FR), "sending FRANÇAIS again");
shut();
if (r !== 0 || now_(F).shown !== 3 || card(F).up) fail("sent again after the cut: " + r);
ok("sent again: French");

// German for an older firmware, a newer one, and a newer format
info = await open(F);
r = await settle(link.send(DE_OLD), "German for an older firmware");
const oldNote = fitNote(link.info.pack, link.info.texts);
shut();
if (r !== 0 || now_(F).shown !== 1 || tr(F, 0) !== "DEUTSCH" || tr(F, last) !== ENGLISH[last] || !/older firmware: 10 newer texts/.test(oldNote)) fail(`German for an older firmware: ${r}, ${tr(F, 0)}, last text "${tr(F, last)}", ${oldNote}`);
ok(`German made for an older firmware: German, its 10 missing texts in English ("${ENGLISH[last].slice(0, 30)}..."); the page says "${oldNote}"`);
info = await open(F);
r = await settle(link.send(DE_NEW), "German for a newer firmware");
const newNote = fitNote(link.info.pack, link.info.texts);
shut();
if (r !== 0 || tr(F, 0) !== "DEUTSCH" || tr(F, last) === ENGLISH[last] || !/newer firmware/.test(newNote)) fail(`German for a newer firmware: ${r}, ${tr(F, last)}`);
ok(`German made for a newer firmware (25 texts more): read, every text this firmware has in German; "${newNote}"`);
info = await open(F);
{ // the page refuses a newer format itself; sent anyway (a page of an older site), the FM-1 refuses it too
  let r1 = await settle(link.r.bank(112, 15000), "emptying the place");
  for (let off = 0; off < DE_FMT2.length; off += 1024) await settle(link.r.sendPiece(64, DE_FMT2.subarray(off, Math.min(DE_FMT2.length, off + 1024))), "a piece");
  r = await settle(link.r.bank(113, 15000), "the newer format checked");
  if (r1 !== 0 || r !== 4) fail("a pack of a newer format: answer " + r);
}
shut();
if (now_(F).shown !== 0 || now_(F).want !== 1 || !card(F).up) fail("after a newer format: " + JSON.stringify(now_(F)));
ok("a pack of a newer format: refused by the FM-1 (answer 4), English, the card lighting DEUTSCH");
F.ex.web_keys(1); run(100); F.ex.web_keys(0); run(100);
info = await open(F);
{ // another firmware's pack: the page will not send it; sent anyway (a page of another firmware's site), the FM-1 refuses it
  let refused = "";
  try { await settle(link.send(DE_OTHER), "another firmware's pack"); } catch (e) { refused = e.message; }
  if (!/another firmware/.test(refused)) fail("the page sent another firmware's pack: " + refused);
  let r1 = await settle(link.r.bank(112, 15000), "emptying the place");
  for (let off = 0; off < DE_OTHER.length; off += 1024) await settle(link.r.sendPiece(64, DE_OTHER.subarray(off, Math.min(DE_OTHER.length, off + 1024))), "a piece");
  r = await settle(link.r.bank(113, 15000), "another firmware's pack checked");
  if (r1 !== 0 || r !== 6) fail("another firmware's pack: answer " + r);
  await settle(link.refresh(), "the place read");
  if (link.info.pack) fail("another firmware's pack shown to the page as " + JSON.stringify(link.info.pack));
}
shut();
if (now_(F).shown !== 0 || now_(F).want !== 1 || !card(F).up || tr(F, 0) !== "ENGLISH") fail("after another firmware's pack: " + JSON.stringify(now_(F)));
ok("another firmware's pack (German made for firmware 2): the page will not send it; sent anyway, the FM-1 refuses it (answer 6) and keeps none: English, the card lighting DEUTSCH");
F.ex.web_keys(1); run(100); F.ex.web_keys(0); run(100);

// emptied by the page
info = await open(F);
await settle(link.send(FR), "French once more");
r = await settle(link.empty(), "the place emptied");
shut();
if (r !== 0 || now_(F).shown !== 0 || now_(F).here !== 1) fail("the place emptied: " + JSON.stringify(now_(F)));
ok("the place emptied from the page: English only");

// a save from another FM-1, wanting Türkçe, where there is no Turkish pack
{
  const G = await fm(seed(5), false);
  P = port(G); run(1500);
  if (now_(G).shown !== 0 || now_(G).want !== 5 || !card(G).up || card(G).want !== 5 || tr(G, 0) !== "ENGLISH") fail("a save wanting Türkçe: " + JSON.stringify(now_(G)) + JSON.stringify(card(G)));
  ok("a save from another FM-1 wanting Türkçe, no Turkish pack here: English, the card at power-on lighting TÜRKÇE");
}
console.log("langs_test: all passed");
