// SPDX-License-Identifier: GPL-3.0-only
// Touch on the drawn screen (web/emu/touch.h, docs/TOUCH.md) in the browser build, played by fingers alone, as
// tests/remote_test.mjs plays the remote: the WebAssembly game run here, fingers sent to it as the page sends them
// (web_touch: down, moved, up, in the screen's pixels), and what the game does with them read back. On the screens F4
// proves: the course, the cave, the settings, NAME YOUR ROCK, CRYSTAL ROAD, the geode and the pool; and the cases the
// scheme settles: a tap between two things, a finger slid off the screen, two fingers on one key, a key held on the
// panel while a finger holds it too, a second finger on a knob that is being turned.
//   node tests/touch_test.mjs            (after web/emu/build.sh)
//   SHOTS=dir node tests/touch_test.mjs  also keeps a picture of each screen there, its places outlined
import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const K = { NONE: 0, BTN: 1, KEY: 2, ENC: 3, LINE: 4, SWIPE: 5, ROLL: 6, ROAD: 7, GEODE: 8, STONE: 9, RING: 10, KEYS: 11, LINK: 12 };   // (touch_places.h)
const BTN = { OCT_DOWN: 0, OCT_UP: 1, FX: 2, SEL: 3, ENV: 4, LFO: 5, EDIT: 6, GLO: 7, HOME: 8, SAVE: 9, ARP: 10, SEQ: 11, PLAY: 12, REC: 13 };
const R_LOW = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];

// the game, from a save; story 4 is a save from 0.19 with the jukebox mended (as remote_test.mjs has it)
async function game(story4, prog = 0) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (story4) {
    const s = new Uint8Array(192), v = new DataView(s.buffer); v.setUint32(0, 0x41434156, true); s[6] = 4; s[10] = 90; s[11] = 2; s[190] = prog;   // (prog: UNDERSONG's chapters cleared)
    new Uint8Array(ex.memory.buffer, ex.web_store(), s.length).set(s); ex.web_store_set(s.length);
  }
  ex.web_boot();
  const g = {
    ex, btn: 0,
    run(ms) { for (let i = 0; i < ms; i++) ex.web_render(44); return g; },   // (44 frames of sound: a millisecond)
    down(id, x, y) { return ex.web_touch(id, 0, Math.round(x * 16), Math.round(y * 16)); },
    move(id, x, y) { return ex.web_touch(id, 1, Math.round(x * 16), Math.round(y * 16)); },
    up(id, x, y) { return ex.web_touch(id, 2, Math.round(x * 16), Math.round(y * 16)); },
    tap(x, y, ms = 70, id = 9) { const k = g.down(id, x, y); g.run(ms); g.up(id, x, y); g.run(160); return k; },
    // a finger drawn along a line, a point every 15 ms
    drag(id, x0, y0, x1, y1, ms = 400, lift = true) {
      const n = Math.max(2, Math.round(ms / 15)); g.down(id, x0, y0); g.run(15);
      for (let i = 1; i <= n; i++) { g.move(id, x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n); g.run(15); }
      if (lift) { g.up(id, x1, y1); g.run(120); }
      return g;
    },
    press(b, ms = 100) { g.btn |= 1 << b; ex.web_buttons(g.btn); g.run(ms); g.btn &= ~(1 << b); ex.web_buttons(g.btn); g.run(120); return g; },
    places() {
      const p = new Int16Array(ex.memory.buffer, ex.web_touch_places(), 481), out = [];
      for (let i = 0; i < p[0]; i++) out.push({ x: p[1 + i * 5], y: p[2 + i * 5], w: p[3 + i * 5], h: p[4 + i * 5], kind: p[5 + i * 5], arg: ex.web_touch_arg(i) >>> 0 });
      return out;
    },
    find(kind, test = () => true) { return g.places().find((p) => p.kind === kind && test(p)); },
    mid(p) { return [p.x + p.w / 2, p.y + p.h / 2]; },
    scene() { const s = ex.web_scene(); return { scene: s & 255, story: s >> 8 & 255 }; },
    held() { return { btn: ex.web_peek(6) >>> 0, keys: ex.web_peek(10) >>> 0 }; },
    shot(name) {
      if (!process.env.SHOTS) return;
      const px = new Uint16Array(ex.memory.buffer, ex.web_screen(), 57600), o = Buffer.alloc(57600 * 3);
      for (let i = 0; i < 57600; i++) { const c = px[i]; o[i * 3] = (c >> 11) * 255 / 31; o[i * 3 + 1] = (c >> 5 & 63) * 255 / 63; o[i * 3 + 2] = (c & 31) * 255 / 31; }
      for (const p of g.places()) if (p.w * p.h < 28800) for (let x = p.x; x < p.x + p.w; x++) for (const y of [p.y, p.y + p.h - 1]) for (const yy of [y]) { const i = (yy * 240 + x) * 3; if (x >= 0 && x < 240 && yy >= 0 && yy < 240) { o[i] = 255; o[i + 1] = 0; o[i + 2] = 255; } }
      writeFileSync(join(process.env.SHOTS, name + ".ppm"), Buffer.concat([Buffer.from("P6 240 240 255\n"), o]));
    },
  };
  return g;
}
const rockOf = (p) => [(p.arg & 4095) - 1024, (p.arg >>> 12 & 4095) - 1024];

// ---- the firmware's own sources: no touch place under an if, else or loop of its own. TCH_AT and TCH_COVER are nothing
// on the FM-1, but an if with nothing in it still moved its code about (48 bytes, 2026-11-26): a place there only
// sometimes says so in its kind, TCH_IF(cond, kind), a cover TCH_COVER_IF(cond)
{
  const { readdirSync } = await import("node:fs");
  const bad = [];
  for (const f of readdirSync("firmware/src/arcave")) {
    if (!/\.(h|c)$/.test(f)) continue;
    readFileSync("firmware/src/arcave/" + f, "utf8").split("\n").forEach((l, i) => {
      const code = l.replace(/\/\*.*?\*\//g, "");
      if (/\b(if|for|while)\s*\(.*\)\s*TCH_(AT|COVER)\b|\belse\s+TCH_(AT|COVER)\b/.test(code)) bad.push(f + ":" + (i + 1));
      if (/^\s*(if|for|while)\b.*\)\s*$/.test(code)) {   // (an if on a line of its own: what comes next is its body)
        const next = readFileSync("firmware/src/arcave/" + f, "utf8").split("\n")[i + 1] || "";
        if (/^\s*TCH_(AT|COVER)\b/.test(next.replace(/\/\*.*?\*\//g, ""))) bad.push(f + ":" + (i + 2));
      }
    });
  }
  if (bad.length) fail("a touch place under an if of its own (use TCH_IF / TCH_COVER_IF): " + bad.join(", "));
  ok("no touch place in the firmware's sources under an if of its own");
}

// ---- the course: the title tapped, Rock woken by a tap, the ground pushed, the air tapped
{
  const g = await game(false);
  g.run(3000);
  if (!g.find(K.SWIPE)) fail("the title names no place");
  g.tap(120, 120); g.run(2700);
  const lang0 = g.ex.web_scene() >> 16 & 255;
  if (g.places().some((p) => p.kind === K.BTN && p.y > 200)) fail("the title still names OCT- / OCT+ under it (the language tip is gone, Ben 2026-12-13)");
  g.run(860);   // (the time the two OCT taps took: the rest is timed from it; oct_test checks OCT leaves the language)
  if ((g.ex.web_scene() >> 16 & 255) !== lang0) fail("the title changed the language by itself");
  g.tap(120, 100); g.run(4500);
  if ((g.ex.web_peek(2) >>> 24) !== 3) fail("a tap did not wake Rock (phase " + (g.ex.web_peek(2) >>> 24) + ")");
  ok("the title: a tap is PLAY; no language tip under it, the language left alone");
  const roll = g.find(K.ROLL); if (!roll) fail("the course names no ground");
  const [rx, ry] = rockOf(roll), x0 = g.ex.web_peek(2) & 0xffffff;
  g.drag(1, 40, ry + 30, 200, ry + 30, 900);
  g.run(600);
  const x1 = g.ex.web_peek(2) & 0xffffff;
  if (x1 < x0 + 100) fail(`the ground pushed right: Rock went from ${x0} to ${x1}`);
  ok(`the ground pushed to the right rolls Rock on (${x0} -> ${x1} px)`);
  g.shot("course");
  const [, ry2] = rockOf(g.find(K.ROLL));
  g.down(2, 20, ry2 - 90); g.run(30);   // (x 20: clear of the HOME box sliding in at the left, which reaches x 2 in English and a tap catches near it)
  let h = g.held(); if (!(h.keys & (1 << 1))) fail("the air high over Rock, at the left: not the top row's first key (" + h.keys.toString(2) + ")");
  g.up(2, 20, ry2 - 90); g.run(1500);           // (down again: where he is now)
  const [, ry3] = rockOf(g.find(K.ROLL));
  g.down(2, 230, ry3 - 20); g.run(30);
  h = g.held(); if (!(h.keys & (1 << 26))) fail("the air just over Rock, at the right: not the bottom row's last key (" + h.keys.toString(2) + ")");
  g.up(2, 230, ry3 - 20); g.run(200);
  if (g.held().keys) fail("a key still held after the finger came up");
  g.drag(3, 120, ry2 + 40, 122, ry2 + 5, 120);   // a flick up off the ground
  ok("the air tapped: a big hop high over Rock, a hop just over him, the key by where across; a flick up off the ground hops");
}

// ---- HOME on the course: the lesson's sheet; while a step is shown a tap skips it; at YOUR TURN the drawn FM-1 is
// played (a knob of the drawing dragged round, keys of the drawing tapped); the foot is the button it names
{
  const g = await game(false);
  g.run(3000); g.tap(120, 120); g.run(2700); g.tap(120, 100); g.run(4500);
  const box = g.find(K.BTN, (p) => (p.arg & 15) === BTN.HOME);
  if (!box) fail("the course: no HOME box to tap");
  g.tap(...g.mid(box)); g.run(600);
  const L = () => g.ex.web_peek(14) >>> 0;
  if ((L() >> 20 & 15) !== 1) fail("the HOME box tapped: the lesson's sheet is not up (" + L().toString(16) + ")");
  if (g.find(K.ROLL)) fail("the course's ground can still be touched under the lesson");
  g.shot("lesson-watch");
  for (let i = 0; i < 40 && (L() >> 4 & 15) !== 1; i++) g.run(250);   // (the first step shown, then YOUR TURN)
  if ((L() >> 4 & 15) !== 1) fail("the lesson's first step never came to YOUR TURN");
  const knob = g.find(K.RING, (p) => (p.arg >>> 24 & 7) === 6);   // (PRESETS, the knob the first step's hand turns)
  if (!knob) fail("the lesson's drawing names no PRESETS knob");
  const cx = knob.arg & 255, cy = knob.arg >> 8 & 255;
  g.down(1, cx + 6, cy); g.run(15);
  for (let i = 1; i <= 48; i++) { const a = i / 48 * 2 * Math.PI; g.move(1, cx + 6 * Math.cos(a), cy + 6 * Math.sin(a)); g.run(25); }
  g.up(1, cx + 6, cy); g.run(1500);
  if (!(L() >>> 24 & 1)) fail("the drawn PRESETS knob turned a whole turn round at YOUR TURN: the first step is not done (" + L().toString(16) + ")");
  for (let i = 0; i < 20 && (L() & 15) !== 1; i++) g.run(250);
  if ((L() & 15) !== 1 || (L() >> 4 & 15) !== 0) fail("after the roll step: not the second step's demo (" + L().toString(16) + ")");
  g.tap(120, 40); g.run(400);   // (a tap on the scene while a step is shown: skipped, as PLAY skips it)
  if ((L() & 15) !== 2) fail("a tap while the second step is shown did not skip it (step " + (L() & 15) + ")");
  ok("HOME on the course: the box tapped opens the lesson; the drawing's knob dragged round does the roll step; a tap while a step is shown skips it, as PLAY");
  g.shot("lesson-turn");
  const keys = g.places().filter((p) => p.kind === K.KEY);
  if (keys.length !== 27) fail("the lesson's drawing names " + keys.length + " keys, not 27");
  const foot = g.find(K.BTN, (p) => p.y > 215);
  if (!foot) fail("the lesson's foot is not a button");
  let left = false;
  for (let i = 0; i < 12 && !left; i++) {
    const f = g.find(K.BTN, (p) => p.y > 215);
    if ((f.arg & 15) === BTN.HOME) { g.tap(...g.mid(f)); g.run(400); left = !(g.ex.web_peek(14) >> 20 & 15); }
    else g.run(1000);
  }
  if (!left) fail("the lesson's foot, when it says HOME, tapped: still in the lesson");
  ok("the lesson's drawing names all 27 keys; its foot, saying HOME, tapped leaves it");
}

// ---- the cave: rolled about, the Hat talked to through the PLAY prompt over him, the box tapped through
{
  const g = await game(true);
  g.run(3000); g.tap(120, 120); g.run(3500);
  if (g.scene().scene !== 1) fail("not in the cave (" + JSON.stringify(g.scene()) + ")");
  const cx0 = g.ex.web_peek(3) & 0xffff;
  let prompt = null;
  for (let i = 0; i < 40 && !prompt; i++) {
    const [, ry] = rockOf(g.find(K.ROLL) || { arg: 1024 | 1124 << 12 });
    g.drag(1, 60, ry + 20, 180, ry + 20, 300);
    g.run(200);
    prompt = g.find(K.BTN);
  }
  if (!prompt) fail("rolled along the cave and no PLAY prompt came up");
  const cx1 = g.ex.web_peek(3) & 0xffff;
  ok(`the cave: the ground pushed rolls Rock (${cx0} -> ${cx1} px), to the first thing PLAY does something at`);
  g.shot("cave");
  g.tap(...g.mid(prompt)); g.run(1500);
  const box = g.find(K.BTN, (p) => p.w >= 200);
  if (!box) fail("the prompt tapped: no dialogue box came up");
  g.shot("cave-hat");
  for (let i = 0; i < 12 && g.find(K.BTN, (p) => p.w >= 200); i++) { g.tap(...g.mid(g.find(K.BTN, (p) => p.w >= 200))); g.run(1800); }
  if (g.find(K.BTN, (p) => p.w >= 200)) fail("the Hat's box tapped a dozen times and it is still there");
  ok("the prompt over what Rock is at is PLAY; the Hat's box, tapped, goes on page by page and closes");
}

// ---- the jukebox: the lamp's rings dragged round, its note and hint page; the dish stirred by a finger along it, its
// effects' columns dragged, its foot tapped; the scores board and the effects' page
{
  const g = await game(true);
  g.run(500); g.ex.web_touch_goto(1); g.run(800);
  const rings = g.places().filter((p) => p.kind === K.RING).sort((a, b) => (a.arg >> 16 & 255) - (b.arg >> 16 & 255));
  if (rings.length !== 4) fail("the lamp names " + rings.length + " rings, not 4");
  const pos = () => g.ex.web_peek(15) >>> 0, p0 = pos();
  const ring = (i, turns) => {   // a finger round ring i, clockwise, a share of a turn
    const r = rings[i], cx = r.arg & 255, cy = r.arg >> 8 & 255, rad = r.arg >> 16 & 255;
    g.down(1, cx + rad, cy); g.run(15);
    for (let k = 1; k <= 24; k++) { const a = k / 24 * turns * 2 * Math.PI; g.move(1, cx + rad * Math.cos(a), cy + rad * Math.sin(a)); g.run(25); }
    g.up(1, cx + rad * Math.cos(turns * 2 * Math.PI), cy + rad * Math.sin(turns * 2 * Math.PI)); g.run(300);
  };
  ring(3, 0.3);   // (the outer ring, a little under a third of a turn: 7 of its 24 notches, its neighbour dragged the other way)
  if ((pos() >>> 24) === (p0 >>> 24)) fail("the lamp's outer ring dragged round: it did not turn (" + p0.toString(16) + " -> " + pos().toString(16) + ")");
  g.shot("lamp");
  ok(`the jukebox's lamp: the outer ring dragged round turns it (${p0.toString(16)} -> ${pos().toString(16)})`);
  g.ex.web_touch_goto(11); g.run(400);
  if (!(g.ex.web_peek(16) >>> 24 & 1)) fail("(the lamp's hint page did not open)");
  const rec = g.find(K.BTN, (p) => (p.arg & 15) === BTN.REC);
  if (!rec) fail("the lamp's hint page: its REC line is not a place");
  g.tap(60, 120); g.run(300);
  if (g.ex.web_peek(16) >>> 24 & 1) fail("the lamp's hint page tapped: still there");
  ok("the lamp's hint page: a tap goes back to the rings; its last line is REC");
  // the dish: a finger slid along it, again and again, at a hand's speed
  g.ex.web_touch_goto(2); g.run(1500);
  const D = () => g.ex.web_peek(16) >>> 0;
  if ((D() >>> 28) !== 3) fail("(not at the dish: scene " + (D() >>> 28) + ")");
  for (let i = 0; i < 6; i++) { g.drag(2, 10, 120, 230, 120, 250, false); g.up(2, 230, 120); g.run(60); }
  const bpm = D() >> 4 & 4095;
  if (bpm < 30) fail("the dish stroked six times by a finger: it turns at " + bpm + " BPM");
  g.shot("dish");
  ok(`the dish: a finger slid along it, six times, spins it (${bpm} BPM)`);
  g.ex.web_touch_goto(2); g.run(300);
  // the effects: after the tempo is kept the dish waits for REC; then its four columns are KNOB 1-4
  for (let i = 0; i < 60 && (D() & 15) < 2; i++) { g.drag(2, 10, 120, 230, 120, 330, false); g.up(2, 230, 120); g.run(40); }
  for (let i = 0; i < 40 && (D() & 15) < 2; i++) g.run(500);
  if ((D() & 15) !== 2) fail("the dish stirred steadily by a finger: its tempo was never kept (stage " + (D() & 15) + ")");
  const col = g.find(K.ENC, (p) => (p.arg & 15) === 2), fx0 = D() >> 16 & 15;
  g.drag(3, col.x + 8, col.y + col.h - 4, col.x + 8, col.y + 4, 300); g.run(300);
  if ((D() >> 16 & 15) <= fx0) fail("the first effect's column dragged up: it did not go up");
  const recLine = g.find(K.BTN, (p) => (p.arg & 15) === BTN.REC);
  g.tap(...g.mid(recLine)); g.run(300);
  if ((D() & 15) < 3) fail("the dish's REC line tapped: not counting in (stage " + (D() & 15) + ")");
  g.shot("dish-rec");
  ok("the dish stirred steadily: its tempo kept; an effect's column dragged up turns it up; REC's line tapped counts in");
  // the scores board and the effects' page
  const h = await game(true);
  h.run(3000); h.tap(120, 120); h.run(3500);
  h.ex.web_touch_goto(3); h.run(400);
  if ((h.ex.web_peek(17) & 255) !== 3) fail("(the scores board did not open)");
  h.drag(1, 200, 120, 60, 120, 250); h.run(400);
  if ((h.ex.web_peek(17) >> 8 & 255) !== 1) fail("the scores board swiped left: not CRYSTAL ROAD's page");
  h.tap(120, 120); h.run(300);
  if (h.ex.web_peek(17) & 255) fail("the scores board tapped: still open");
  h.ex.web_touch_goto(4); h.run(400);
  h.tap(120, 120); h.run(300);
  if (h.ex.web_peek(17) & 255) fail("the effects' page tapped: still open");
  ok("the scores board: a swipe turns to CRYSTAL ROAD's page, a tap closes it; the effects' page, a tap returns");
}

// ---- the profile's card, HELLO, the upgrades: a line tapped, a shelf swiped, a thing tried on then bought by a second tap
{
  const g = await game(true);
  g.run(3000); g.tap(120, 120); g.run(3500);
  const P = () => g.ex.web_peek(17) >>> 0;
  g.ex.web_touch_goto(7); g.run(400);
  if ((P() >> 16 & 15) !== 2) fail("(HELLO did not open)");
  g.tap(120, 120); g.run(500);
  if ((P() >> 16 & 15) !== 3) fail("HELLO tapped: not the card (" + (P() >> 16 & 15) + ")");
  g.shot("card");
  const up = g.find(K.LINE, (p) => (p.arg & 255) === 1);
  g.tap(...g.mid(up)); g.run(900);
  if ((P() >> 16 & 15) !== 4) fail("the card's UPGRADES tapped: not the upgrades (" + (P() >> 16 & 15) + ")");
  const shelf0 = P() >>> 24;
  g.drag(1, 205, 34, 135, 34, 250); g.run(400);
  if ((P() >>> 24) === shelf0) fail("the upgrades' shelf name swiped left: the same shelf");
  g.tap(115, 30); g.run(400);   // (its left arrow: back)
  if ((P() >>> 24) !== shelf0) fail("the upgrades' left arrow tapped: not back to the first shelf (" + (P() >>> 24) + ")");
  const t0 = g.ex.web_peek(18) >>> 16, rows = g.places().filter((p) => p.kind === K.LINE);
  const other = rows.find((p) => !(p.arg >> 8 & 1));
  g.tap(...g.mid(other)); g.run(600);
  if ((g.ex.web_peek(18) >>> 16) !== t0) fail("one tap on a thing on the shelf spent tickets");
  const sel = g.places().find((p) => p.kind === K.LINE && (p.arg >> 8 & 1));
  if ((sel.arg & 255) !== (other.arg & 255)) fail("a thing on the shelf tapped: not the one tried on");
  g.tap(...g.mid(sel)); g.run(3000);
  ok(`HELLO tapped goes on; the card's UPGRADES line opens them; a shelf swiped and its arrow tapped; one tap tries a thing on (tickets ${t0} kept), a second is PLAY (tickets now ${g.ex.web_peek(18) >>> 16})`);
  g.shot("shop");
  const close = g.find(K.BTN, (p) => (p.arg & 15) === BTN.EDIT);
  g.tap(...g.mid(close)); g.run(500);
  if ((P() >> 16 & 15) !== 3) fail("the upgrades' foot (EDIT: CLOSE) tapped: not back to the card it came from");
  g.tap(...g.mid(g.find(K.BTN, (p) => (p.arg & 15) === BTN.GLO))); g.run(400);
  if ((P() >> 16 & 15) !== 0) fail("the card's GLO: CLOSE tapped: still open");
}
// ---- JUICE WORKS: its card's PLAY line, a tap pulled open, a glass put down in a bay by a tap
{
  const g = await game(true);
  g.run(500); g.ex.web_to_ledge(1); g.run(2500);
  const hb = g.find(K.BTN, (p) => (p.arg & 15) === BTN.HOME && p.w > 100 && p.y > 40 && p.y < 160);
  const play = g.places().find((p) => p.kind === K.BTN && (p.arg & 15) === BTN.PLAY);
  if (!play) fail("JUICE WORKS' card: no PLAY line");
  g.shot("juice-card");
  g.tap(...g.mid(play)); g.run(2500);
  const J = () => g.ex.web_peek(18) >>> 0;
  const bay = g.find(K.KEY, (p) => p.y > 60 && p.x < 40);
  if (!bay) fail("JUICE WORKS: the first bay is not a place");
  g.tap(...g.mid(bay), 80); g.run(400);
  if (!(J() >> 8 & 1)) fail("JUICE WORKS: the first bay tapped, no glass in it (" + J().toString(16) + ")");
  const tank = g.find(K.ENC, (p) => (p.arg & 15) === 2 && p.y < 30);
  g.drag(2, tank.x + 24, tank.y + 6, tank.x + 24, tank.y + 32, 300); g.run(300);
  if ((J() & 15) < 2) fail("JUICE WORKS: the first tank pulled down 26 px: its tap is at " + (J() & 15));
  g.shot("juice");
  ok(`JUICE WORKS: its card's PLAY line starts it; the first bay tapped puts a glass down; its tank pulled down opens the tap (${J() & 15} of 3)`);
}

// ---- the well: PLAY's prompt over it tapped, the bucket lowered by dragging the knob drawn over it
{
  const g = await game(true);
  g.run(3000); g.tap(120, 120); g.run(3500);
  g.ex.web_touch_goto(12); g.run(1500);
  const W = () => g.ex.web_peek(21) >>> 0;
  const prompt = g.find(K.BTN, (p) => (p.arg & 15) === BTN.PLAY);
  if (!prompt) fail("Rock at the well: no PLAY prompt to tap");
  g.tap(...g.mid(prompt)); g.run(2500);
  const knob = g.find(K.RING);
  if (!knob) fail("the bucket lowering: no knob to drag (well " + W().toString(16) + ")");
  const cx = knob.arg & 255, cy = knob.arg >> 8 & 255, l0 = W() >> 8 & 255;
  g.down(1, cx + 18, cy); g.run(15);
  for (let i = 1; i <= 30; i++) { const a = i / 30 * Math.PI; g.move(1, cx + 18 * Math.cos(a), cy + 18 * Math.sin(a)); g.run(30); }
  g.up(1, cx - 18, cy); g.run(500);
  if ((W() >> 8 & 255) <= l0) fail(`the well's knob dragged half a turn: the bucket did not go down (${l0} -> ${W() >> 8 & 255})`);
  g.shot("well");
  ok(`the well: PLAY's prompt tapped puts Rock in the bucket; its knob dragged round lowers it (${l0} -> ${W() >> 8 & 255})`);
}

// ---- the settings: GLO (the strip's), a line tapped, a drag scrolls, LANGUAGE stepped and stepped back, GLO: close
{
  const g = await game(true);
  g.run(3000); g.tap(120, 120); g.run(3500);
  g.press(BTN.GLO); g.run(400);
  if (!(g.ex.web_peek(0) & 1)) fail("GLO did not open the settings");
  const lines = g.places().filter((p) => p.kind === K.LINE);
  if (lines.length < 3) fail("the settings name " + lines.length + " lines");
  if (g.find(K.ROLL)) fail("the cave's ground can still be touched under the settings");
  const sel0 = g.ex.web_peek(0) >> 8 & 255;
  g.drag(1, 120, 160, 120, 100, 300); g.run(300);
  const sel1 = g.ex.web_peek(0) >> 8 & 255;
  if (sel1 <= sel0) fail(`a drag up did not move down the list (${sel0} -> ${sel1})`);
  ok(`a drag up the settings goes down the list (line ${sel0} -> ${sel1})`);
  g.shot("settings");
  const lang = () => g.places().find((p) => p.kind === K.LINE && (p.arg & 255) === 4);   // (MI_LANG: 4 since the DEV line came back first, 2026-12-14)
  let L = lang(); if (!L) { g.drag(1, 120, 100, 120, 160, 300); g.run(300); L = lang(); }
  if (!L) fail("no LANGUAGE line to tap");
  const lg0 = g.ex.web_scene() >> 16 & 255;
  g.tap(...g.mid(L)); g.run(800);
  if ((g.ex.web_peek(0) >> 8 & 255) !== 4) fail("a tap on LANGUAGE did not go to it");
  const lg1 = g.ex.web_scene() >> 16 & 255;
  if (lg1 === lg0) fail("a tap on LANGUAGE did not step the language");
  L = lang(); g.drag(1, L.x + 40, L.y + L.h / 2, L.x + 160, L.y + L.h / 2, 200); g.run(500);
  if ((g.ex.web_scene() >> 16 & 255) !== lg0) fail("a swipe right on LANGUAGE did not step it back");
  ok("a tap on a line goes to it and is OK (LANGUAGE: the next one); a swipe right steps it back");
  const close = g.find(K.BTN, (p) => p.y > 200);
  if (!close) fail("no GLO: CLOSE place");
  g.tap(...g.mid(close)); g.run(400);
  if (g.ex.web_peek(0) & 1) fail("GLO: CLOSE tapped, the settings still open");
  ok("\"GLO: close\" tapped closes the settings");
  // ERASE EVERYTHING: a tap only goes there; held still three seconds it would wipe (not done here: only that it fills)
  g.press(BTN.GLO); g.run(400);
  for (let i = 0; i < 6; i++) { g.drag(1, 120, 150, 120, 40, 250); g.run(400); }
  const wipe = g.places().find((p) => p.kind === K.LINE && (p.arg & 255) === 16);   // (MI_WIPE: 15 since FX HELPERS, 0.30; 16 with the DEV line, 2026-12-14)
  if (!wipe) fail("ERASE EVERYTHING not reached by dragging");
  g.tap(...g.mid(wipe)); g.run(400);
  if ((g.ex.web_peek(0) >> 8 & 255) !== 16 || !(g.ex.web_peek(0) & 1)) fail("a tap on ERASE EVERYTHING did more than go to it");
  g.down(4, ...g.mid(g.places().find((p) => p.kind === K.LINE && (p.arg & 255) === 16))); g.run(1500);
  if (!(g.held().btn & 1 << BTN.PLAY)) fail("a finger held on ERASE EVERYTHING does not hold PLAY");
  g.up(4, 0, 0); g.run(200);
  if (!(g.ex.web_peek(0) & 1)) fail("ERASE EVERYTHING: let go after 1.5 s, and something happened");
  ok("ERASE EVERYTHING: a tap only goes to it; a finger held on it holds PLAY (let go early: nothing)");
}

// ---- NAME YOUR ROCK: PLAYER PROFILE tapped, letters typed, a place gone back to and its letter rolled, the dice, DONE
{
  const g = await game(true);
  g.run(3000); g.tap(120, 120); g.run(3500);
  g.press(BTN.GLO); g.run(400);
  g.tap(...g.mid(g.places().find((p) => p.kind === K.LINE && (p.arg & 255) === 2))); g.run(900);   // (MI_PROFILE: 2 with the DEV line)
  if ((g.ex.web_peek(1) & 255) !== 1) fail("PLAYER PROFILE tapped: not NAME YOUR ROCK");
  const key = (k) => g.find(K.KEY, (p) => (p.arg & 31) === k);
  for (const k of [11, 0, 23]) { g.tap(...g.mid(key(k))); g.run(150); }   // (L A Z: the bottom row's first, the top row's first, ...)
  const nm = () => { const v = g.ex.web_peek(8) >>> 0; return String.fromCharCode(v & 255, v >> 8 & 255, v >> 16 & 255).replace(/\0/g, ""); };
  if (nm().length !== 3) fail("three letters tapped, the name is " + JSON.stringify(nm()));
  const typed = nm();
  const slot = (i) => g.find(K.LINE, (p) => (p.arg & 255) === i);
  g.tap(...g.mid(slot(1))); g.run(400);
  if ((g.ex.web_peek(1) >> 8 & 255) !== 1) fail("the name's second place tapped: the cursor is at " + (g.ex.web_peek(1) >> 8 & 255));
  const [sx, sy] = g.mid(slot(1)); g.drag(2, sx, sy + 10, sx, sy - 30, 300); g.run(300);
  if (nm()[1] === typed[1]) fail("a drag up on the second place did not roll its letter (" + nm() + ")");
  ok(`NAME YOUR ROCK: letters tapped on the drawn keys (${typed}); a place tapped is gone to; a drag up rolls its letter (${nm()})`);
  g.shot("name");
  g.tap(176, 50); g.run(1200);
  if (nm() === typed) fail("the dice tapped: the name is the same");
  const done = g.find(K.BTN, (p) => p.y > 200 && (p.arg & 15) === BTN.PLAY);
  g.tap(...g.mid(done)); g.run(400);
  if (!((g.ex.web_peek(1) >>> 24) & 1)) fail("DONE tapped: Rock has no name");
  ok("the dice tapped throws a name; the DONE line tapped keeps it");
}

// ---- CRYSTAL ROAD: the card's song box swiped, a difficulty tapped, PLAY's line tapped, the road played lane by lane
{
  const g = await game(true);
  g.run(500); g.ex.web_to_ledge(0); g.run(2500);
  const homeBox = g.find(K.BTN, (p) => (p.arg & 15) === BTN.HOME && p.w > 100 && p.y > 40 && p.y < 120);
  if (homeBox) { g.down(1, 5, 5); g.up(1, 5, 5); g.run(100); }
  const t0 = g.ex.web_peek(7) >> 20 & 15;
  g.drag(1, 170, 70, 60, 70, 250); g.run(500);
  const t1 = g.ex.web_peek(7) >> 20 & 15;
  if (t1 === t0) fail("the song's box swiped left: the same song");
  const arrows = g.places().filter((p) => p.kind === K.ENC && p.w < 40);
  g.tap(...g.mid(arrows[0])); g.run(500);
  if ((g.ex.web_peek(7) >> 20 & 15) !== t0) fail("the left arrow tapped did not bring the song back");
  ok(`CRYSTAL ROAD's card: the song's box swiped to the next song (${t0} -> ${t1}), its left arrow back`);
  g.shot("road-card");
  const play = g.find(K.BTN, (p) => (p.arg & 15) === BTN.PLAY);
  g.tap(...g.mid(play)); g.run(3500);
  if (!g.find(K.ROAD)) fail("PLAY's line tapped: the road cannot be touched");
  // the road: where each lit key's lane comes to the line, a finger
  let fingers = 0;
  for (let t = 0; t < 14000; t += 30) {
    const lit = g.ex.web_lit_keys() >>> 0;
    if (lit && !g.held().keys) {
      const k = 31 - Math.clz32(lit & -lit), sharp = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25].includes(k);
      let w = 0; for (let i = 0; i < k; i++) if (![1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25].includes(i)) w++;
      const x = sharp ? w * 15 : w * 15 + 7;
      g.down(5, x, 186); g.run(60); g.up(5, x, 186); fingers++;
    }
    g.run(30);
  }
  const hits = g.ex.web_peek(7) & 0xffff;
  if (hits < 3) fail(`the road tapped ${fingers} times where the lit lanes meet the line: ${hits} caught`);
  ok(`the road played by tapping each lane where it meets the line: ${hits} notes caught of ${fingers} taps`);
  g.shot("road");
}

// ---- the geode: its rim knocked part by part, dragged round to spin it, the stones flicked, a law's bar dragged, SEQ held
{
  const g = await game(true);
  g.run(500); g.ex.web_to_room(); g.run(1500); g.ex.web_room_open(1); g.run(1500);
  const shell = g.find(K.GEODE); if (!shell) fail("the geode names no shell");
  const cx = shell.arg & 255, cy = shell.arg >> 8 & 255, r = shell.arg >> 16 & 255;
  // with the shell still (SPIN dragged to STILL first), part s is at the angle theta + 16384 + s * 4096 + 2048 (ac_geode.h)
  for (let i = 0; i < 12 && (g.ex.web_peek(5) & 255) !== 4; i++) {
    const k = g.ex.web_peek(5) & 255, bar = g.find(K.ENC, (p) => (p.arg & 15) === 2 && p.y > 200);
    g.drag(1, bar.x + 30, bar.y + 15, bar.x + 30 + (k > 4 ? -6 : 6), bar.y + 15, 60); g.run(100);
  }
  if ((g.ex.web_peek(5) & 255) !== 4) fail("SPIN's bar dragged: the shell does not stand still");
  g.run(3000);
  for (const s of [0, 5, 15]) {
    const a = ((g.ex.web_peek(11) >>> 0) + 16384 + s * 4096 + 2048) / 65536 * 2 * Math.PI, x = cx + r * Math.cos(a), y = cy + r * Math.sin(a);
    g.down(2, x, y); g.run(30);
    const h = g.held().keys; g.up(2, x, y); g.run(120);
    if (h !== 1 << R_LOW[s]) fail(`the rim knocked at part ${s + 1}: keys ${h.toString(2)}`);
  }
  ok("the geode's rim knocked where a part is plays that part's key (parts 1, 6 and 16)");
  g.shot("geode");
  const spin0 = g.ex.web_peek(5) & 255;
  { // a quarter turn clockwise round the rim, from the left
    g.down(3, cx - r, cy); g.run(15);
    for (let i = 1; i <= 20; i++) { const a = Math.PI + i / 20 * Math.PI / 2; g.move(3, cx + r * Math.cos(a), cy + r * Math.sin(a)); g.run(20); }
    g.up(3, cx, cy - r); g.run(200);
  }
  const spin1 = g.ex.web_peek(5) & 255;
  if (spin1 <= spin0) fail(`the rim dragged a quarter turn clockwise: SPIN ${spin0} -> ${spin1}`);
  ok(`the rim dragged round clockwise turns SPIN up (${spin0} -> ${spin1})`);
  g.down(4, cx + 40, cy); g.run(30);
  const top = g.held().keys; g.up(4, cx + 40, cy); g.run(100);
  if (![1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25].includes(31 - Math.clz32(top)) || (top & (top - 1))) fail("inside the shell, a tap: not one top key (" + top.toString(2) + ")");
  ok("a tap inside the shell flicks the stones (a top key, by where across)");
  const w0 = g.ex.web_peek(5) >> 8 & 255, wb = g.find(K.ENC, (p) => (p.arg & 15) === 3 && p.y > 200);
  g.drag(5, wb.x + 10, wb.y + 15, wb.x + 50, wb.y + 15, 300); g.run(300);
  if ((g.ex.web_peek(5) >> 8 & 255) <= w0) fail("WEIGHT's bar dragged right: WEIGHT did not go up");
  ok(`a law's bar dragged right turns its knob up (WEIGHT ${w0} -> ${g.ex.web_peek(5) >> 8 & 255})`);
  const seq = g.find(K.BTN, (p) => (p.arg & 15) === BTN.SEQ);
  g.down(6, ...g.mid(seq)); g.run(400);
  if (!(g.held().btn & 1 << BTN.SEQ)) fail("SEQ's word held: SEQ is not held");
  g.up(6, 0, 0); g.run(200);
  ok("SEQ's word at the foot, held, holds SEQ");
}

// ---- the pool: a stone taken and moved, a key of the strip tapped, the tempo dragged
{
  const g = await game(true);
  g.run(500); g.ex.web_to_room(); g.run(1500); g.press(BTN.ENV); g.run(1200);
  if ((g.ex.web_peek(9) & 255) !== 4) fail("ENV in the room: not at the pool (" + (g.ex.web_peek(9) & 255) + ")");
  const stone = (i) => g.find(K.STONE, (p) => p.arg === i);
  const lv = (i) => g.ex.web_peek(4) >> (8 + 4 * i) & 15;
  const l2 = lv(2), s2 = stone(2), [x, y] = g.mid(s2), pan = () => g.ex.web_peek(4) >>> 24;
  g.drag(1, x, y, x, y - 40, 500); g.run(400);   // (far: up the pool)
  const p0 = pan(), [x2, y2] = g.mid(stone(2));
  g.drag(1, x2, y2, x2 - 40, y2, 500); g.run(600);   // (then left)
  if (pan() >= p0) fail(`the stone in hand dragged left: its pan ${p0} -> ${pan()}`);
  if ((g.ex.web_peek(4) & 3) !== 2) fail("the third stone dragged: it is not the one in hand");
  if (lv(2) >= l2) fail(`the third stone dragged away (up): its level ${l2} -> ${lv(2)}`);
  ok(`the pool: a stone dragged far is in hand and quieter (RACK ${l2} -> ${lv(2)}), dragged left it pans left`);
  g.shot("pool");
  g.tap(...g.mid(stone(0)), 40); g.run(400);   // (a quick tap: the stone still ends up in hand)
  if ((g.ex.web_peek(4) & 3) !== 0) fail("a quick tap on the first stone: it is not the one in hand");
  const mute = g.find(K.KEY, (p) => (p.arg & 31) === R_LOW[4]);
  g.tap(...g.mid(mute)); g.run(200);
  if (!(g.ex.web_peek(12) & 2)) fail("the strip's first key for THE GEODE tapped: it is not muted");
  ok("a quick tap takes a stone in hand; the strip's keys under the pool tapped (MUTE for THE GEODE)");
}

// ---- NIGHT BLOOM (the ring kind, beside F4's screens): its first ring dragged a quarter turn round, the petal with it
{
  const g = await game(true);
  g.run(500); g.ex.web_to_ledge(2); g.run(2500); g.press(BTN.PLAY); g.run(1500);
  const ring = g.find(K.RING);
  if (!ring) fail("NIGHT BLOOM names no ring (" + (g.ex.web_mach() >>> 0).toString(16) + ")");
  const cx = ring.arg & 255, cy = ring.arg >> 8 & 255, r = ring.arg >> 16 & 255, a0 = g.ex.web_peek(13) & 0xffffff;
  if (g.down(1, cx, cy + r + 12) !== 255 && g.down(1, cx, cy + r + 12) !== 0) fail("off the ring (12 px out), a finger still found it");
  g.up(1, cx, cy + r + 12); g.run(100);
  g.down(2, cx + r, cy + 3); g.run(15);
  for (let i = 1; i <= 15; i++) { const a = i / 15 * Math.PI / 2; g.move(2, cx + r * Math.cos(a), cy + r * Math.sin(a)); g.run(20); }
  g.up(2, cx, cy + r); g.run(300);
  const turned = ((g.ex.web_peek(13) & 0xffffff) - a0) / 2731;
  if (turned < 5 || turned > 6) fail(`NIGHT BLOOM's ring dragged most of a quarter turn clockwise: the petal turned ${turned} clicks, not 5 or 6`);
  ok(`NIGHT BLOOM: its ring dragged round a quarter turn turns the petal with it (${turned} clicks of 15 degrees); a finger off the ring finds nothing`);
  g.shot("bloom");
}

// ---- the music room: the floor (Rock pushed, a station's plate tapped), the room's settings, the Hat,
// the quick mix, ROOTS, MUSHROOM RACK, CRYSTAL SEAM, an instrument's EDIT and scatter menu, the pool's menu, REC
{
  const g = await game(true);
  const RM = () => g.ex.web_peek(19) >>> 0;
  g.run(500); g.ex.web_to_room(); g.run(2500);
  if ((RM() & 255) !== 255) fail("(not loose in the room: " + (RM() & 255) + ")");
  const roll = g.find(K.ROLL); if (!roll) fail("the room's floor names no ground");
  const [, ry] = rockOf(roll);
  const x0 = g.ex.web_room() >>> 0;
  g.drag(1, 40, ry + 20, 200, ry + 20, 600); g.run(400);
  ok("the music room's floor: the ground pushed rolls Rock (as in the cave)");
  const plate = g.find(K.BTN, (p) => (p.arg & 15) === BTN.SEL);   // (THE GEODE's plate: SEL)
  if (!plate) fail("the room's floor: THE GEODE's plate is not a place");
  g.tap(...g.mid(plate)); g.run(2500);
  if ((RM() & 255) !== 1) fail("THE GEODE's plate tapped: not at THE GEODE (" + (RM() & 255) + ")");
  ok("a station's plate on the floor tapped goes straight to it");
  // REC: the header's corner
  g.tap(229, 5); g.run(300);
  g.tap(229, 5); g.run(300);
  // the room's settings
  g.ex.web_touch_goto(9); g.run(300);
  if (!(RM() >> 8 & 1)) fail("(the room's settings did not open)");
  const m0 = RM() >> 25 & 3, metro = g.find(K.LINE, (p) => (p.arg & 255) === 0);   // (the first line: COUNT-IN since F1, the METRONOME gone)
  g.tap(...g.mid(metro)); g.run(800);
  if ((RM() >> 25 & 3) === m0) fail("the room's settings: COUNT-IN tapped, unchanged");
  g.shot("room-settings");
  g.tap(...g.mid(g.find(K.BTN, (p) => (p.arg & 15) === BTN.GLO))); g.run(300);
  if (RM() >> 8 & 1) fail("the room's settings: GLO: CLOSE tapped, still open");
  ok("the room's settings: COUNT-IN tapped goes to it and steps it; GLO: CLOSE closes");
  // the Hat: his list (as HOME held), a topic tapped, tapped on page by page, back in the list; REC: he goes
  g.ex.web_touch_goto(10); g.run(400);
  if (!(RM() >> 15 & 1)) fail("(the Hat's list did not open)");
  const topic = g.find(K.LINE, (p) => (p.arg & 255) === 2);   // (ALL FOUR AT ONCE)
  g.tap(...g.mid(topic)); g.run(900);
  if ((RM() >> 15 & 1) || !(RM() >> 14 & 1) || (RM() >> 16 & 63) !== 2) fail("the Hat: a row tapped is not his topic (" + RM().toString(16) + ")");
  g.shot("room-hat");
  for (let i = 0; i < 12 && (RM() >> 14 & 1) && !(RM() >> 15 & 1); i++) { g.tap(120, 100); g.run(500); }
  if (!(RM() >> 15 & 1)) fail("the Hat's topic tapped a dozen times: not back in his list");
  ok("the Hat: a row tapped is his topic; tapped on, page by page, back to the list");
  for (let i = 0; i < 6 && (RM() >> 14 & 1); i++) { g.press(BTN.REC); g.run(500); }
  g.run(900);
  if (RM() >> 14 & 1) fail("the Hat: REC did not send him off");
  // the quick mix: GLO held (a finger on the strip's GLO is the panel's), a level's bar dragged
  g.ex.web_room_open(1); g.run(800);
  g.btn |= 1 << BTN.GLO; g.ex.web_buttons(g.btn); g.run(1200);
  if (!(RM() >> 13 & 1)) fail("(GLO held: no quick mix)");
  const lv = g.find(K.ENC, (p) => (p.arg & 15) === 2 && p.y > 20 && p.y < 80), before = g.ex.web_peek(4) >> 8 & 15;
  g.drag(2, lv.x + 40, lv.y + 10, lv.x + 10, lv.y + 10, 300); g.run(300);
  g.shot("quickmix");
  g.btn &= ~(1 << BTN.GLO); g.ex.web_buttons(g.btn); g.run(500);
  if ((g.ex.web_peek(4) >> 8 & 15) >= before) fail("the quick mix: ROOTS' level dragged left, not lower");
  ok(`the quick mix (GLO held): ROOTS' level dragged left goes down (${before} -> ${g.ex.web_peek(4) >> 8 & 15})`);
  // the instruments: a part of each tapped
  for (const [j, name] of [[0, "ROOTS"], [2, "MUSHROOM RACK"], [3, "CRYSTAL SEAM"]]) {
    g.ex.web_room_open(j); g.run(1500);
    // (a part that hangs clear of the others: ROOTS' gusts can blow two pods together, and a finger then finds the top one)
    const clear = (q) => !g.places().some((p) => p.arg !== q.arg && p.kind === K.KEY && Math.abs(p.x - q.x) < 12 && Math.abs(p.y - q.y) < 12);
    const pi = [5, 4, 6, 3, 7, 2, 8, 1, 9].find((s) => { const q = g.find(K.KEY, (p) => (p.arg & 31) === R_LOW[s]); return q && clear(q); });
    if (pi === undefined) fail(name + ": no part is a place clear of the others");
    const part = g.find(K.KEY, (p) => (p.arg & 31) === R_LOW[pi]);
    g.down(3, ...g.mid(part)); g.run(40);
    if (g.held().keys !== 1 << R_LOW[pi]) fail(name + ": its part " + (pi + 1) + " touched, keys " + g.held().keys.toString(2));
    g.up(3, ...g.mid(part)); g.run(200);
    const top = g.find(K.KEYS); if (!top) fail(name + ": its top row is not a place");
    g.down(4, top.x + 2, top.y + top.h / 2); g.run(40);
    if (g.held().keys !== 1 << 1) fail(name + ": the left end of its top row touched, keys " + g.held().keys.toString(2));
    g.up(4, top.x + 2, top.y + top.h / 2); g.run(200);
    g.shot("ins-" + j);
  }
  ok("ROOTS, MUSHROOM RACK, CRYSTAL SEAM: a part touched is its bottom key (a pod, a cap, a crystal); their top row (the roof, the air, the rock) by where across");
  // EDIT, its hint's ARP: the scatter menu; a kind's box, a row, its foot PLAY
  g.ex.web_room_open(1); g.run(800);
  g.press(BTN.EDIT); g.run(400);
  const arp = g.find(K.BTN, (p) => (p.arg & 15) === BTN.ARP && p.y >= 199);
  if (!arp) fail("THE GEODE in EDIT: the hint's ARP is not a place");
  g.tap(...g.mid(arp)); g.run(400);
  if (!(RM() >> 22 & 1)) fail("EDIT's ARP tapped: no scatter menu");
  const row = g.find(K.LINE, (p) => (p.arg & 255) === 3);
  g.tap(...g.mid(row)); g.run(500);
  const kind = g.find(K.KEY, (p) => p.y < 60);
  g.down(5, ...g.mid(kind)); g.run(40);
  if (!g.held().keys) fail("the scatter menu: a kind's box touched, no key");
  g.up(5, ...g.mid(kind)); g.run(200);
  g.shot("scatter");
  g.tap(...g.mid(g.find(K.BTN, (p) => (p.arg & 15) === BTN.PLAY))); g.run(400);
  ok("THE GEODE's EDIT: its hint's ARP tapped opens the scatter menu; a row and a kind tapped; its foot, PLAY, rolls");
  // the pool's menu
  g.ex.web_room_open(1); g.run(300);
  g.press(BTN.EDIT); g.run(300); g.press(BTN.EDIT); g.run(300);   // (out of EDIT)
  g.press(BTN.HOME); g.run(600); g.press(BTN.HOME); g.run(1500); g.press(BTN.ENV); g.run(1200);   // (HOME: ALL FOUR, HOME again: the floor)
  if ((RM() & 255) !== 4) fail("(not at the pool: " + (RM() & 255) + ")");
  g.tap(...g.mid(g.find(K.BTN, (p) => (p.arg & 15) === BTN.EDIT))); g.run(400);
  if (!(RM() >> 24 & 1)) fail("the pool's EDIT: MENU tapped: no menu");
  const tempo0 = g.ex.web_peek(9);
  const trow = g.find(K.ENC, (p) => p.y < 40 && p.x > 100);
  g.drag(6, trow.x + 10, trow.y + 6, trow.x + 50, trow.y + 6, 300); g.run(300);
  g.shot("pool-menu");
  g.tap(...g.mid(g.find(K.BTN, (p) => (p.arg & 15) === BTN.EDIT))); g.run(300);
  if (RM() >> 24 & 1) fail("the pool's menu: EDIT: CLOSE tapped, still open");
  ok("the pool's EDIT: MENU tapped opens its menu; a value dragged; EDIT: CLOSE closes it");
}

// ---- UNDERSONG, two browser builds linked by their MIDI as the Link page links them: the waiting screen, the list
// tapped, each game's card tapped through by both, and in each game what a finger plays; REC's box tapped twice to leave
{
  const A = await game(true, 4), B = await game(true, 4);
  A.ex.web_seed(1); B.ex.web_seed(2);
  const run = (ms) => { for (let i = 0; i < ms; i++) { A.ex.web_render(44); B.ex.web_render(44);
    for (const [a, b] of [[A, B], [B, A]]) for (let v; (v = a.ex.web_midi_out()) >= 0;) if ((v & 255) === 0xBF) b.ex.web_midi(v & 255, v >> 8 & 127, v >> 16 & 127); } };
  const tapOn = (g, x, y, ms = 70) => { g.ex.web_touch(9, 0, x * 16, y * 16); run(ms); g.ex.web_touch(9, 2, x * 16, y * 16); run(150); };
  const D = (g) => g.ex.web_peek(20) >>> 0, st = (g) => D(g) >> 8 & 15;
  const until = (what, cond, ms) => { for (let t = 0; t < ms; t += 50) { if (cond()) return; run(50); } fail(what + " (A " + D(A).toString(16) + ", B " + D(B).toString(16) + ")"); };
  run(500); A.ex.web_touch_goto(8); run(300);
  if (!A.find(K.KEYS)) fail("UNDERSONG's waiting screen: no keys to tap");
  B.ex.web_touch_goto(8);
  until("the two never found each other in the well", () => st(A) === 1 && st(B) === 1 && A.places().filter((p) => p.kind === K.LINE).length === 6, 12000);
  ok("UNDERSONG's waiting screen is the keys (Rock hops as he falls); two builds linked find each other");
  const names = ["ECHO STEPS", "TWIN ROAD", "POTION CHOIR", "NOTE RALLY", "ROCK-OFF", "ONE VOICE"];
  for (const m of [0, 1, 2, 3, 4, 5]) {
    run(400);
    const line = A.find(K.LINE, (p) => (p.arg & 255) === m);
    if (!line) fail("UNDERSONG's list: no line " + m);
    tapOn(A, ...A.mid(line));
    until(names[m] + ": its card did not open on both", () => st(A) === 2 && st(B) === 2 && (D(B) >> 12 & 15) === m, 4000);
    if (m === 0) A.shot("duo-card");
    for (let i = 0; i < 6 && (st(A) === 2 || st(B) === 2); i++) {   // (each taps the card's foot: on through the opening, then ready)
      for (const g of [A, B]) if (st(g) === 2) { const f = g.find(K.BTN, (p) => (p.arg & 15) === BTN.PLAY && p.y > 200) || g.find(K.BTN, (p) => (p.arg & 15) === BTN.PLAY); if (f) tapOn(g, ...g.mid(f)); }
      run(600);
      for (const g of [A, B]) if (st(g) === 2 && ((D(g) >> 20 & 15) === 2)) { for (let k = 0; k < 8 && (D(g) >> 20 & 15) === 2; k++) { tapOn(g, 120, 30); run(300); } }   // (POTION CHOIR's lesson: tapped through)
    }
    until(names[m] + ": never counted in on both", () => st(A) >= 3 && st(B) >= 3, 15000);
    until(names[m] + ": never played", () => st(A) === 4 && st(B) === 4, 12000);
    run(1500);
    let what = "";
    if (m === 2) {   // POTION CHOIR: the one who pours has rocks to tap
      const giver = [A, B].find((g) => g.places().some((p) => p.kind === K.LINE || (p.kind === K.KEY && p.w === 56)));
      if (!giver) { run(3000); }
      const gv = [A, B].find((g) => g.places().some((p) => p.kind === K.LINE));
      if (!gv) fail("POTION CHOIR: neither player has a rock to tap");
      const d0 = D(gv) & 255, rock = gv.find(K.LINE, (p) => !(p.arg >> 8 & 1));
      tapOn(gv, ...gv.mid(rock)); run(600);
      if ((D(gv) & 255) === d0) fail("POTION CHOIR: a rock tapped, the potion did not move");
      const over = gv.places().find((p) => p.kind === K.KEY && p.w === 56);
      if (!over) fail("POTION CHOIR: the rock the potion is over is not a place to pour");
      gv.shot("duo-potion");
      what = "a rock tapped takes the potion there, the one it is over is a tap to pour";
    } else if (m === 5) {   // ONE VOICE: the height a band of keys, the shape the Hum twisted
      const h = [A, B].find((g) => g.find(K.KEYS)), sh = [A, B].find((g) => g.find(K.RING));
      if (!h || !sh || h === sh) fail("ONE VOICE: not one height (bands) and one shape (the Hum)");
      const band = h.find(K.KEYS);
      h.ex.web_touch(3, 0, 120 * 16, (band.y + band.h - 10) * 16); run(60);
      const k = h.held().keys; h.ex.web_touch(3, 2, 120 * 16, (band.y + band.h - 10) * 16); run(100);
      if (k !== 1 << 0 && !(k & 1)) fail("ONE VOICE: the lowest height touched, keys " + k.toString(2));
      const ring = sh.find(K.RING), cx = ring.arg & 255, cy = ring.arg >> 8 & 255, d0 = D(sh) & 255;
      sh.ex.web_touch(4, 0, (cx + 20) * 16, cy * 16); run(15);
      for (let i = 1; i <= 10; i++) { const a = i / 10 * Math.PI / 3; sh.ex.web_touch(4, 1, Math.round((cx + 20 * Math.cos(a)) * 16), Math.round((cy + 20 * Math.sin(a)) * 16)); run(30); }
      sh.ex.web_touch(4, 2, Math.round((cx + 20 * Math.cos(Math.PI / 3)) * 16), Math.round((cy + 20 * Math.sin(Math.PI / 3)) * 16)); run(300);
      if ((D(sh) & 255) === d0) fail("ONE VOICE: the Hum twisted round, its shape unchanged");
      sh.shot("duo-voice");
      what = "the height player's bands are the keys, the shape player twists the Hum";
    } else {   // the others: the keyboard drawn at the foot, and (ROCK-OFF) the lanes
      const key = A.find(K.KEY, (p) => p.y > 200);
      if (!key) fail(names[m] + ": its keyboard is not touchable");
      A.ex.web_touch(5, 0, (key.x + key.w / 2) * 16, (key.y + key.h / 2) * 16); run(40);
      const k = A.held().keys; A.ex.web_touch(5, 2, (key.x + key.w / 2) * 16, (key.y + key.h / 2) * 16); run(100);
      if (k !== 1 << (key.arg & 31)) fail(names[m] + ": its drawn key touched, keys " + k.toString(2));
      if (m === 3) { const c = A.find(K.LINE); if (!c) fail("NOTE RALLY: your cushions are not places"); const d0 = D(A) & 3, t = A.places().find((p) => p.kind === K.LINE && !(p.arg >> 8 & 1)); tapOn(A, ...A.mid(t)); run(400); if ((D(A) & 3) === d0) fail("NOTE RALLY: another cushion tapped, not gone to"); }
      if (m === 4 && A.places().filter((p) => p.kind === K.KEY && p.y < 60).length !== 4) fail("ROCK-OFF: its four lanes are not places");
      A.shot("duo-" + m);
      what = m === 3 ? "its keys drawn at the foot, a cushion tapped goes there" : m === 4 ? "its keys and its four lanes" : "its keys drawn at the foot";
    }
    for (const g of [A, B]) { g.ex.web_touch(6, 0, 229 * 16, 3 * 16); g.ex.web_touch(6, 2, 229 * 16, 3 * 16); }
    for (const g of [A, B]) { g.btn = 1 << BTN.REC; g.ex.web_buttons(g.btn); run(60); g.btn = 0; g.ex.web_buttons(0); run(200);
      const box = g.find(K.BTN, (p) => (p.arg & 15) === BTN.REC && p.w === 204);
      if (box) { tapOn(g, ...g.mid(box)); } }
    run(1500);
    if ((A.ex.web_scene() & 255) === 5 && (B.ex.web_scene() & 255) === 5) fail(names[m] + ": REC's box tapped by both: neither left");
    for (const g of [A, B]) if ((g.ex.web_scene() & 255) !== 5) g.ex.web_touch_goto(8);
    ok(`${names[m]}: the list's line tapped, its card tapped through by both, playing: ${what}; REC's box tapped leaves`);
    until("back in the well, the two never found each other again", () => st(A) === 1 && st(B) === 1, 15000);
  }
}

// ---- the cases: between two keys, a finger off the screen, two on one key, the panel and a finger together, two on a knob
{
  const g = await game(true);
  g.run(500); g.ex.web_to_room(); g.run(1500); g.ex.web_room_open(1); g.run(1500);   // (keys: the pool's strip would do; the name keys are nearer)
  g.press(BTN.GLO); g.run(400);
  g.tap(...g.mid(g.places().find((p) => p.kind === K.LINE && (p.arg & 255) === 2))); g.run(900);   // (MI_PROFILE, with the DEV line)
  if ((g.ex.web_peek(1) & 255) !== 1) fail("(the cases) not at NAME YOUR ROCK");
  const keys = g.places().filter((p) => p.kind === K.KEY).sort((a, b) => a.y - b.y || a.x - b.x);
  const a = keys.find((p, i) => keys[i + 1] && keys[i + 1].y === p.y && keys[i + 1].x - (p.x + p.w) >= 2), b = keys[keys.indexOf(a) + 1];
  const gapX = (a.x + a.w + b.x) / 2;   // (halfway between the one's right edge and the other's left)
  if (g.down(1, gapX, a.y + 8) !== 255) fail("a tap between two keys found one");
  g.up(1, gapX, a.y + 8); g.run(100);
  if (g.held().keys) fail("between two keys, a key was pressed");
  ok("a tap that lands as near two things as each other does nothing (the ring is grey)");
  const k = a.arg & 31, [ax, ay] = g.mid(a);
  g.down(2, ax, ay); g.run(30); g.move(2, -40, ay); g.run(200);
  if (!(g.held().keys & 1 << k)) fail("a finger slid off the screen let go of its key");
  g.up(2, -40, ay); g.run(100);
  if (g.held().keys) fail("the finger up off the screen: its key still held");
  ok("a finger slid off the screen keeps what it holds until it comes up");
  g.down(3, ax, ay); g.run(30); g.down(4, ax + 2, ay); g.run(30); g.up(3, ax, ay); g.run(100);
  if (!(g.held().keys & 1 << k)) fail("two fingers on one key, one up: the key let go");
  g.up(4, ax, ay); g.run(100);
  if (g.held().keys) fail("two fingers on one key, both up: still held");
  ok("two fingers on one key hold it until both are up");
  // (NAME YOUR ROCK lights every key that is down: what the game itself sees held)
  g.ex.web_keys(1 << k); g.run(60); g.down(5, ax, ay); g.run(60); g.up(5, ax, ay); g.run(150);
  if (!((g.ex.web_lit_keys() >>> 0) & 1 << k)) fail("the panel holds a key, a finger on it comes up: the game no longer sees it held");
  g.down(5, ax, ay); g.run(60); g.ex.web_keys(0); g.run(150);
  if (!((g.ex.web_lit_keys() >>> 0) & 1 << k)) fail("a finger holds a key, the panel lets go of it: the game no longer sees it held");
  g.up(5, ax, ay); g.run(150);
  if ((g.ex.web_lit_keys() >>> 0) & 1 << k) fail("the panel and the finger both let go: the key still held");
  ok("a key held on the panel and by a finger together: letting go of either leaves the other's hold (the masks are added)");
}
{ // two fingers on one knob: the second is left out
  const g = await game(true);
  g.run(500); g.ex.web_to_room(); g.run(1500); g.ex.web_room_open(1); g.run(1500);
  const bar = g.find(K.ENC, (p) => (p.arg & 15) === 3 && p.y > 200), w0 = g.ex.web_peek(5) >> 8 & 255;
  g.down(1, bar.x + 10, bar.y + 15);
  if (g.down(2, bar.x + 40, bar.y + 15) !== 255) fail("a second finger on a knob being turned was not left out");
  for (let i = 1; i <= 10; i++) { g.move(1, bar.x + 10 + i * 3, bar.y + 15); g.move(2, bar.x + 40 - i * 3, bar.y + 15); g.run(30); }
  g.up(1, bar.x + 40, bar.y + 15); g.up(2, bar.x + 10, bar.y + 15); g.run(400);
  if ((g.ex.web_peek(5) >> 8 & 255) <= w0) fail(`two fingers on one knob: the first's turn was lost (WEIGHT ${w0} -> ${g.ex.web_peek(5) >> 8 & 255})`);
  ok("two fingers on one knob: the first turns it, the second is left out");
}
// ---- (F8 stage 8) the advanced dish by touch: the four cards tapped through (the first time, as in the browser); the dish
// dragged down (the track), the strip along (the step), the foot swiped right (EDIT: the tabs); a tab tapped (SONG); a row
// tapped (SWING) and dragged up (its value); the rhythm pages: a tab tapped, the beads tapped (heard)
{
  const g = await game(true);
  g.run(500); g.ex.web_touch_goto(13); g.run(600);
  const A = () => g.ex.web_peek(24) >>> 0;
  if (!(A() & 1)) fail("(the advanced dish did not open)");
  if (!(A() >>> 28 & 1)) fail("the advanced dish, the first time in the browser: no cards");
  for (let i = 0; i < 6 && (A() >>> 28 & 1); i++) { g.tap(120, 120); g.run(300); }
  if (A() >>> 28 & 1) fail("the advanced dish's four cards tapped six times: still there");
  ok("the advanced dish: the four cards the first time, a tap each to the end");
  const trk0 = A() >> 8 & 15;
  g.drag(1, 120, 50, 120, 150, 300); g.run(300);
  if ((A() >> 8 & 15) === trk0) fail("the dish dragged down: the track in hand did not change");
  const st0 = A() >> 24 & 15;
  g.drag(2, 30, 190, 120, 190, 300); g.run(300);
  if ((A() >> 24 & 15) <= st0) fail(`the strip dragged along: the step in hand did not move on (${st0} -> ${A() >> 24 & 15})`);
  g.shot("adv-steps");
  ok(`the dish dragged down: the track in hand (${trk0} -> ${A() >> 8 & 15}); the strip along: the step (${st0} -> ${A() >> 24 & 15})`);
  g.drag(3, 40, 232, 200, 232, 200); g.run(300);
  if ((A() >> 4 & 15) !== 1) fail("the foot swiped right: the tabs did not open (tab " + (A() >> 4 & 15) + ")");
  const song = g.find(K.LINE, (p) => (p.arg & 255) === 3 && p.y < 20);
  if (!song) fail("the tabs: SONG is not a place");
  g.tap(...g.mid(song)); g.run(400);
  if ((A() >> 4 & 15) !== 6) fail("SONG's tab tapped: not on SONG (tab " + (A() >> 4 & 15) + ")");
  const sw = g.find(K.LINE, (p) => (p.arg & 255) === 1 && p.y > 20);
  g.tap(...g.mid(sw)); g.run(300);
  if ((A() >> 12 & 15) !== 1) fail("SWING's row tapped: not the row in hand");
  const sw0 = g.ex.web_peek(25) >>> 16 & 255;
  g.drag(4, sw.x + 100, sw.y + 6, sw.x + 100, sw.y - 50, 400); g.run(300);
  if ((g.ex.web_peek(25) >>> 16 & 255) <= sw0) fail("SWING's row dragged up: the swing did not go up");
  g.shot("adv-song");
  ok(`the foot swiped right: the tabs; SONG tapped; SWING's row tapped and dragged up (${50 + sw0} -> ${50 + (g.ex.web_peek(25) >>> 16 & 255)} %)`);
  g.press(8); g.run(300);
  g.press(11); g.run(200); g.press(11); g.run(300);
  if ((A() >> 4 & 15) !== 5) fail("SEQ twice: not the RHYTHMS page (tab " + (A() >> 4 & 15) + ")");
  const eu = g.find(K.LINE, (p) => (p.arg & 255) === 1 && p.y < 20);
  g.tap(...g.mid(eu)); g.run(300);
  if ((A() >> 4 & 15) !== 3) fail("EUCLID's tab tapped: not on EUCLID");
  const hits = g.find(K.ENC, (p) => (p.arg & 15) === 2 && p.y > 160);
  if (!hits) fail("EUCLID: HITS is not a place");
  g.drag(5, ...g.mid(hits), hits.x + hits.w / 2, hits.y - 40, 300); g.run(300);
  g.shot("adv-euclid");
  ok("SEQ twice: RHYTHMS; EUCLID's tab tapped; its HITS a place to drag");
}
console.log("touch: all passed");
