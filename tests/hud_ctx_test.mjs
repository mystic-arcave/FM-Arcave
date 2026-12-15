// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's view of the game (web_hud in web/emu/web_host.c, describe() in web/emu/hud_ctx.js): the browser build
// run here in Node, as tests/touch_test.mjs runs it, walked through the screens with the FM-1's own buttons, and what
// describe() makes of each checked: the scene, the buttons and knobs that matter there, what is drawn, the keys, the
// octave, FX held and latched; and that the block's generation stays put while nothing changes.
//   node tests/hud_ctx_test.mjs            (after web/emu/build.sh)
//   TABLE=1 node tests/hud_ctx_test.mjs    also prints each screen's context, as the report's table has it
//   TIMELINE=1 node tests/hud_ctx_test.mjs also prints the opening second by second: what the picture asks for, what
//                                         describe() says
// Round 2 (H8): the tips (buttons[id].tip, knobs[id].tip, keysTip) and the layouts. A tip's flag is checked against the
// picture itself, never against the flag's own condition: a second copy of the game run in lockstep in another language
// draws every word of the picture differently, so the rows where the two pictures differ are where words are; and the
// picture's own touchable places (a box that is HOME has a HOME place exactly while it is drawn).
import { readFileSync } from "node:fs";
import { describe, BTN_NAMES, ENC_NAMES, HUD, LAYOUTS } from "../web/emu/hud_ctx.js";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const BTN = { OCT_DOWN: 0, OCT_UP: 1, FX: 2, SEL: 3, ENV: 4, LFO: 5, EDIT: 6, GLO: 7, HOME: 8, SAVE: 9, ARP: 10, SEQ: 11, PLAY: 12, REC: 13 };
const ENC = { SELECT: 0, ALGORITHM: 1, K1: 2, K2: 3, K3: 4, K4: 5, PRESETS: 6 };

async function game(story4, lang = 0) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (story4) {   // (a save from 0.19 with the jukebox mended, as touch_test.mjs has it)
    const s = new Uint8Array(192), v = new DataView(s.buffer); v.setUint32(0, 0x41434156, true); s[6] = 4; s[10] = 90; s[11] = 2;
    new Uint8Array(ex.memory.buffer, ex.web_store(), s.length).set(s); ex.web_store_set(s.length);
  }
  ex.web_boot();
  if (lang) ex.web_lang_step(lang);   // (the picture's words in another language, nothing else changed)
  const g = {
    ex, btn: 0,
    run(ms) { for (let i = 0; i < ms; i++) ex.web_render(44); return g; },
    hold(b) { g.btn |= 1 << b; ex.web_buttons(g.btn); return g; },
    let(b) { g.btn &= ~(1 << b); ex.web_buttons(g.btn); return g; },
    press(b, ms = 100) { g.hold(b).run(ms); g.let(b).run(160); return g; },
    turn(e, n) { ex.web_enc(e, n); g.run(120); return g; },
    // a finger slid along the screen (web_touch, as the page sends it), a point every 15 ms; not lifted
    slide(id, x0, y0, x1, y1, ms) {
      const n = Math.max(2, Math.round(ms / 15)), t = (ph, x, y) => ex.web_touch(id, ph, Math.round(x * 16), Math.round(y * 16));
      t(0, x0, y0); g.run(15);
      for (let i = 1; i <= n; i++) { t(1, x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n); g.run(15); }
      t(2, x1, y1); return g;
    },
    // what the worklet sends: the block when web_hud_gen changed, read as describe() reads it
    raw() { ex.web_hud_gen(); return new Uint8Array(ex.memory.buffer, ex.web_hud(), ex.web_hud_len()).slice(); },
    ctx() { return describe(g.raw()); },
    // the picture's touchable places: [kind, argument] of each
    places() { const p = new Int16Array(ex.memory.buffer, ex.web_touch_places(), 481), out = []; for (let i = 0; i < p[0]; i++) out.push([p[5 + i * 5], ex.web_touch_arg(i)]); return out; },
    btnPlace(b) { return g.places().some(([k, a]) => k === 1 && (a & 15) === b); },
    screen() { const w = ex.web_screen_w(); return { w, px: new Uint16Array(ex.memory.buffer, ex.web_screen(), w * 240).slice() }; },
  };
  return g;
}
const table = [], layouts = new Set();
const tipsOf = (c) => [...Object.entries(c.buttons).filter(([, v]) => v.tip).map(([id]) => BTN_NAMES[id]),
  ...Object.entries(c.knobs).filter(([, v]) => v.tip).map(([id]) => ENC_NAMES[id]), ...(c.keysTip ? ["KEYS"] : [])];
function show(name, c) {
  if (!process.env.TABLE) return;
  const bs = Object.entries(c.buttons).sort((a, b) => b[1].prio - a[1].prio || a[0] - b[0])
    .map(([id, v]) => `${BTN_NAMES[id]} ${v.does}${v.hold ? " (held: " + v.hold + ")" : ""}${v.prio === 2 ? " *" : ""}${v.drawn ? " [drawn]" : ""}`);
  const ks = Object.entries(c.knobs).sort((a, b) => b[1].prio - a[1].prio || a[0] - b[0])
    .map(([id, v]) => `${ENC_NAMES[id]} ${v.does}${v.prio === 2 ? " *" : ""}`);
  const lay = (sd) => [...sd.knobs.map((id) => ENC_NAMES[id]), sd.under, ...sd.buttons.map((id) => BTN_NAMES[id])].join(" ");
  table.push(`| ${name} | \`${c.id}\` | ${c.scene}${c.modal ? ", modal" : ""} | ${bs.join("; ") || "-"} | ${ks.join("; ") || "-"} | ${["no", "play", "type"][c.keys]}${c.keysDrawn ? ", drawn" : ""}${c.keysBy ? " (" + c.keysBy + ")" : ""} | ${c.oct === null ? "-" : c.oct} | ${tipsOf(c).join(" ") || "-"} | ${c.layout.name}: ${lay(c.layout.left)} / ${lay(c.layout.right)} |`);
}
const want = (cond, m) => { if (!cond) fail(m); };
const has = (c, id, does) => c.buttons[id] && (does === undefined || c.buttons[id].does === does);
const kn = (c, id, does) => c.knobs[id] && (does === undefined || c.knobs[id].does === does);
const offered = (c, id) => c.buttons[id] && c.buttons[id].prio === 2;
const check = (c, name) => {   // every context: the contract's shape, words at most 14 letters, upper case
  for (const k of ["scene", "id", "modal", "buttons", "knobs", "keys", "keysDrawn", "oct", "fx"]) want(k in c, `${name}: ${k} missing`);
  for (const [id, v] of Object.entries(c.buttons)) {
    want(id >= 0 && id < 14, `${name}: button ${id}`);
    for (const s of [v.does, v.hold]) want(s.length <= 14 && s === s.toUpperCase(), `${name}: ${BTN_NAMES[id]} says "${s}"`);
    want(v.does || v.hold, `${name}: ${BTN_NAMES[id]} does nothing`);
  }
  for (const [id, v] of Object.entries(c.knobs)) want(id >= 0 && id < 7 && v.does && v.does.length <= 14 && v.does === v.does.toUpperCase(), `${name}: knob ${id} says "${v.does}"`);
  // round 2: every screen has a layout from the table; what it places does something here; every tipped control has a
  // home in it; a tipped control is offered; each control has one home
  const L = c.layout;
  want(L && LAYOUTS[L.name] && L.left && L.right, `${name}: no layout`);
  const seen = new Set();
  for (const sd of [L.left, L.right]) {
    want(["buttons", "keys", "none"].includes(sd.under), `${name}: layout ${L.name} under "${sd.under}"`);
    for (const id of sd.knobs) { want(c.knobs[id], `${name}: layout ${L.name} places ${ENC_NAMES[id]}, which does nothing here`); want(!seen.has("k" + id), `${name}: ${ENC_NAMES[id]} has two homes`); seen.add("k" + id); }
    for (const id of sd.buttons) { want(c.buttons[id], `${name}: layout ${L.name} places ${BTN_NAMES[id]}, which does nothing here`); want(!seen.has("b" + id), `${name}: ${BTN_NAMES[id]} has two homes`); seen.add("b" + id); }
    if (sd.under === "keys") want(c.keys, `${name}: layout ${L.name} brings keys that do nothing here`);
  }
  for (const [id, v] of Object.entries(c.buttons)) if (v.tip) want(seen.has("b" + id) && v.prio === 2, `${name}: ${BTN_NAMES[id]} tipped, not placed or not offered`);
  for (const [id, v] of Object.entries(c.knobs)) if (v.tip) want(seen.has("k" + id) && v.prio === 2, `${name}: ${ENC_NAMES[id]} tipped, not placed or not offered`);
  layouts.add(L.name);
  show(name, c);
  return c;
};

// ---- the title, the course: a fresh game
{
  const g = await game(false);
  g.run(600);
  let c = check(g.ctx(), "the title");
  want(c.scene === "title" && has(c, BTN.PLAY, "SKIP") && !offered(c, BTN.PLAY) && c.keys === 0, "the title: PLAY skips (not offered: no tip asks for it), no keys");
  want(!has(c, BTN.OCT_DOWN, "LANGUAGE") && !has(c, BTN.OCT_UP, "LANGUAGE"), "the title: OCT is still the language (Ben, 2026-12-13: not in play any more)");
  want(c.buttons[BTN.PLAY].drawn, "the title: PLAY is drawn (the whole title is its tap)");
  ok("the title: PLAY skips (drawn), OCT- OCT+ not the language, no keys");
  g.press(BTN.PLAY); g.run(1500);
  c = check(g.ctx(), "the wide shot");
  want(c.id === "title:wake" && has(c, BTN.PLAY, "WAKE ROCK"), "the wide shot: PLAY wakes Rock " + c.id);
  g.press(BTN.PLAY); g.run(4200);
  c = check(g.ctx(), "the course");
  want(c.scene === "course" && c.id === "course:play", "the course: " + c.id);
  want(c.keys === 1 && !c.keysDrawn && c.keysBy === "air", "the course: the keys play, none drawn, the air is them");
  want(kn(c, ENC.PRESETS, "ROLL") && has(c, BTN.HOME, "LESSON") && has(c, BTN.GLO, "SETTINGS") && !offered(c, BTN.GLO) && !c.buttons[BTN.GLO].drawn, "the course: ROLL (PRESETS), HOME the lesson, GLO there but not offered (the opening offers only what its tips ask)");
  want(c.oct === 0 && has(c, BTN.OCT_UP, "OCTAVE UP"), "the course: the octave 0");
  g.press(BTN.OCT_UP); c = check(g.ctx(), "the course, OCT+");
  want(c.oct === 1, "OCT+: the octave 1, is " + c.oct);
  g.press(BTN.OCT_DOWN);
  ok("the course: keys play (the air), PRESETS rolls, HOME the lesson, GLO in the rail (not offered), OCT+ makes the octave 1");
  // FX: held 600 ms (frames of it) latches; while held the knobs are the effect's
  g.hold(BTN.FX).run(300);
  c = check(g.ctx(), "the course, FX held");
  want(c.fx.can && c.fx.held && !c.fx.latched, "FX held: held, not latched yet");
  want(kn(c, ENC.PRESETS, "EFFECT") && kn(c, ENC.SELECT, "HOW OFTEN") && kn(c, ENC.K1, "STRENGTH") && kn(c, ENC.K4, "VOLUME") && kn(c, ENC.ALGORITHM, "GLITCH"), "FX held: the deck's knobs");
  want(c.fx.name === "BANDS" && kn(c, ENC.K3, "WIDTH") && kn(c, ENC.K2, "SPEED") && c.fx.q1Name === "WIDTH" && c.fx.q2Name === "SPEED", "FX held: BANDS, WIDTH and SPEED");
  g.run(300); g.let(BTN.FX).run(200);
  c = check(g.ctx(), "the course, FX latched");
  want(c.fx.latched && !c.fx.held && has(c, BTN.FX, "UNLATCH") && offered(c, BTN.FX), "FX latched: the chip says UNLATCH");
  g.hold(BTN.FX).run(80); g.turn(ENC.PRESETS, 1); c = g.ctx();
  want(c.fx.name === "SHAKE" && kn(c, ENC.K3, "DISTANCE") && kn(c, ENC.K2, "JUMPS"), "FX held, PRESETS turned: SHAKE with its qualities, " + c.fx.name);
  g.turn(ENC.PRESETS, -1).let(BTN.FX).run(200);
  want(g.ctx().fx.latched, "FX: a hold with a knob turned leaves the latch on");
  g.press(BTN.FX, 80); c = g.ctx();
  want(!c.fx.latched && has(c, BTN.FX, "EFFECT"), "FX tapped: unlatched");
  ok("FX: held, the deck's names (BANDS: WIDTH, SPEED; SHAKE: DISTANCE, JUMPS); latched after 600 ms; a tap unlatches");
  // the settings over the course
  g.press(BTN.GLO); c = check(g.ctx(), "the settings");
  want(c.scene === "settings" && c.modal && has(c, BTN.GLO, "CLOSE") && kn(c, ENC.ALGORITHM, "MOVE") && c.keys === 0, "the settings: modal, GLO closes, ALGORITHM moves");
  want(!c.fx.can && !has(c, BTN.FX), "the settings: FX does nothing there");
  g.turn(ENC.ALGORITHM, 3); c = check(g.ctx(), "the settings, a line down");
  want(c.id !== "settings:line:1", "the settings: the line moved");
  g.press(BTN.GLO); c = g.ctx();
  want(c.scene === "course", "GLO closes the settings");
  ok("the settings: a modal, GLO closes, ALGORITHM moves the line, FX nothing");
  // HOME: the controls lesson
  g.press(BTN.HOME); g.run(300); c = check(g.ctx(), "the course's lesson");
  want(c.scene === "lesson" && c.modal && has(c, BTN.PLAY, "SKIP STEP") && has(c, BTN.HOME, "CLOSE"), "HOME on the course: the lesson");
  g.press(BTN.HOME);
  ok("HOME on the course: the lesson (PLAY the next step, HOME closes)");
  // the generation does not change while nothing does
  g.run(1500);
  const g0 = g.ex.web_hud_gen(); g.run(2000);
  want(g.ex.web_hud_gen() === g0, "the course standing still: the generation moved");
  ok("the course standing still 2 s: the block's generation stays put");
}

// ---- the cave and everything off it: a save with the jukebox mended
{
  const g = await game(true);
  g.run(500); g.ex.web_to_cave(); g.run(1500);
  let c = check(g.ctx(), "the cave");
  want(c.scene === "cave" && has(c, BTN.GLO, "SETTINGS") && offered(c, BTN.GLO) && !c.buttons[BTN.GLO].drawn, "the cave: GLO offered, not drawn");
  want(c.buttons[BTN.GLO].hold === "MUSIC ROOM", "the cave: GLO held is the teleport");
  want(kn(c, ENC.ALGORITHM, "JUKEBOX SONG") && kn(c, ENC.PRESETS, "ROLL") && has(c, BTN.EDIT, "UPGRADES") && has(c, BTN.FX, "EFFECT") && c.keys === 1, "the cave: ALGORITHM the song, ROLL, EDIT the upgrades, FX");
  const g0 = g.ex.web_hud_gen(); g.run(2000);
  want(g.ex.web_hud_gen() === g0, "the cave standing still: the generation moved");
  ok("the cave: GLO offered (held: MUSIC ROOM) and not drawn, ALGORITHM the jukebox's song, EDIT the upgrades; the generation still");
  g.ex.web_touch_goto(12); g.run(1500); c = check(g.ctx(), "the cave, at the well");
  want(has(c, BTN.PLAY, "THE WELL") && offered(c, BTN.PLAY), "at the well: PLAY says THE WELL, " + JSON.stringify(c.buttons[BTN.PLAY]));
  g.press(BTN.PLAY); g.run(1500); c = check(g.ctx(), "the well, lowering");
  want(kn(c, ENC.PRESETS, "LOWER BUCKET") && has(c, BTN.REC, "OUT"), "the well: a knob (PRESETS) lowers the bucket");
  ok("the cave at the well: PLAY THE WELL; in it a knob (PRESETS) lowers the bucket, REC out");
  g.press(BTN.EDIT); g.run(300); c = check(g.ctx(), "the upgrades");
  want(c.scene === "profile" && c.id === "profile:shop" && has(c, BTN.PLAY, "BUY OR WEAR") && kn(c, ENC.SELECT, "SHELF"), "EDIT: the upgrades");
  g.press(BTN.EDIT); g.run(300);
  ok("EDIT: the upgrades (PLAY BUY OR WEAR, SELECT the shelf), EDIT again closes");
  // the jukebox
  g.ex.web_touch_goto(1); g.run(800); c = check(g.ctx(), "the jukebox's lamp");
  want(c.scene === "jukebox" && kn(c, ENC.K1, "RING 1") && kn(c, ENC.K4, "RING 4") && has(c, BTN.HOME, "LEAVE"), "the lamp: four rings, HOME leaves");
  g.ex.web_touch_goto(2); g.run(1500); c = check(g.ctx(), "the dish, stirring");
  want(c.id === "jukebox:stir" && kn(c, ENC.K1, "SPIN DISH") && has(c, BTN.HOME, "LEAVE") && c.keys === 1 && c.keysDrawn, "the dish stirring: " + c.id);
  const stage = () => g.ex.web_peek(16) & 15;   // (stirred steadily by a finger until its tempo is kept, as touch_test.mjs does)
  for (let i = 0; i < 60 && stage() < 2; i++) { g.slide(2, 10, 120, 230, 120, 330); g.run(40); }
  for (let i = 0; i < 40 && stage() < 2; i++) g.run(500);
  c = check(g.ctx(), "the dish, recording");
  want(c.id === "jukebox:dish:wait" && has(c, BTN.REC, "RECORD") && offered(c, BTN.REC) && kn(c, ENC.ALGORITHM, "SOUND") && kn(c, ENC.PRESETS, "VOLUME"), "the dish: REC records, ALGORITHM the SOUND, " + c.id);
  want(kn(c, ENC.K1, "ECHO") && kn(c, ENC.K4, "SHIMMER") && c.oct === 0, "the dish: KNOB 1-4 the SONG FX at first");
  g.turn(ENC.SELECT, -1); c = check(g.ctx(), "the dish, SOUND QUALITIES");
  want(kn(c, ENC.K1, "SWELL") && kn(c, ENC.K4, "SHIVER"), "SELECT: KNOB 1-4 the GLASS's qualities");
  g.press(BTN.OCT_UP); want(g.ctx().oct === 1, "the dish: OCT+ the octave 1 (when let go)");
  ok("the jukebox: the lamp's four rings; the dish: REC, SOUND, VOLUME, SONG FX then the SOUND's qualities, the octave");
  // the scores, the effects page (sheets)
  g.ex.web_to_cave(); g.run(800); g.ex.web_touch_goto(3); g.run(400); c = check(g.ctx(), "the scores board");
  want(c.id === "sheet:scores" && c.modal && has(c, BTN.PLAY, "CLOSE"), "the scores: a sheet, PLAY closes");
  g.press(BTN.PLAY);
  // a machine's card and its game
  g.ex.web_to_ledge(0); g.run(2500); c = check(g.ctx(), "CRYSTAL ROAD's card");
  want(c.id === "machine:road:card" && has(c, BTN.PLAY, "START") && c.buttons[BTN.PLAY].drawn && has(c, BTN.REC, "LEAVE") && kn(c, ENC.SELECT, "SONG") && kn(c, ENC.K1, "DIFFICULTY"), "CRYSTAL ROAD's card: " + c.id);
  g.press(BTN.PLAY); g.run(1500); c = check(g.ctx(), "CRYSTAL ROAD, played");
  want(c.id === "machine:road:play" && c.keys === 1 && c.keysDrawn && has(c, BTN.REC, "PAUSE") && c.oct === 0, "CRYSTAL ROAD in play: the keys drawn, REC pauses");
  g.press(BTN.REC); c = check(g.ctx(), "CRYSTAL ROAD, REC's box");
  want(c.modal && has(c, BTN.PLAY, "PLAY ON") && has(c, BTN.REC, "LEAVE"), "REC's box: PLAY on, REC leaves");
  g.press(BTN.REC); g.run(800);
  ok("CRYSTAL ROAD: the card (PLAY drawn, SELECT the song, KNOB 1 the mode), the road (keys drawn), REC's box");
  g.ex.web_to_ledge(1); g.run(2500); g.press(BTN.PLAY); g.run(1500); c = check(g.ctx(), "JUICE WORKS, played");
  want(kn(c, ENC.K1, "TAP 1") && kn(c, ENC.K4, "TAP 4") && has(c, BTN.ARP, "SHAKE"), "JUICE WORKS: the taps, ARP shakes");
  g.press(BTN.REC); g.press(BTN.REC); g.run(800);
  g.ex.web_to_ledge(2); g.run(2500); c = check(g.ctx(), "NIGHT BLOOM's card");
  g.press(BTN.PLAY); g.run(1500); c = check(g.ctx(), "NIGHT BLOOM, played");
  want(kn(c, ENC.K1, "RING 1") && kn(c, ENC.ALGORITHM, "RING 3") && !kn(c, ENC.ALGORITHM, "JUKEBOX SONG"), "NIGHT BLOOM: ALGORITHM is a ring");
  g.press(BTN.REC); g.press(BTN.REC); g.run(800);
  ok("JUICE WORKS: the four taps; NIGHT BLOOM: the rings (ALGORITHM the third, not the jukebox)");
  // UNDERSONG
  g.ex.web_touch_goto(8); g.run(600); c = check(g.ctx(), "UNDERSONG, waiting");
  want(c.scene === "undersong" && has(c, BTN.OCT_DOWN, "HEY!") && has(c, BTN.OCT_UP, "YAY!") && has(c, BTN.REC, "LEAVE") && !has(c, BTN.EDIT), "UNDERSONG: the emotes, REC leaves, no EDIT");
  ok("UNDERSONG's well: OCT- HEY!, OCT+ YAY!, REC leaves, EDIT nothing");
}

// ---- the music room
{
  const g = await game(true);
  g.run(500); g.ex.web_to_room(); g.run(2500);
  let c = check(g.ctx(), "the music room's floor");
  want(c.scene === "room" && c.id.startsWith("room:floor") && kn(c, ENC.PRESETS, "ROLL"), "the floor: " + c.id);
  want(has(c, BTN.SEL, "THE GEODE") && has(c, BTN.ENV, "THE POOL") && has(c, BTN.FX, "ROOTS") && has(c, BTN.HOME, "ALL FOUR") && c.buttons[BTN.HOME].hold === "HOW TO PLAY", "the floor: the stations' buttons, HOME ALL FOUR");
  want(c.buttons[BTN.GLO].hold === "QUICK MIX" && !kn(c, ENC.ALGORITHM, "JUKEBOX SONG") && !c.fx.can, "the room: GLO held the quick mix, ALGORITHM and FX the room's");
  ok("the room's floor: ROLL, each station's button, HOME ALL FOUR (held HOW TO PLAY: the Hat), GLO held the quick mix");
  g.ex.web_room_open(1); g.run(1500);
  c = check(g.ctx(), "THE GEODE");
  if (c.modal) { g.press(BTN.HOME); g.run(600); c = check(g.ctx(), "THE GEODE"); }   // (its first lesson, if it came)
  want(c.scene === "instrument" && kn(c, ENC.K1, "SPIN") && kn(c, ENC.K2, "WEIGHT") && kn(c, ENC.ALGORITHM, "LAYOUT") && has(c, BTN.PLAY, "STOP / START"), "THE GEODE: its knobs by name, " + JSON.stringify(c.knobs));
  want(c.oct === 0 && c.keys === 1 && c.keysDrawn, "THE GEODE: the octave, the keys drawn (the rim)");
  g.hold(BTN.ENV).run(200); c = check(g.ctx(), "THE GEODE, ENV held");
  want(kn(c, ENC.K1, "ATTACK") && kn(c, ENC.K4, "BRIGHT"), "ENV held: the knobs are the shape's");
  g.let(BTN.ENV).run(200);
  want(kn(g.ctx(), ENC.SELECT, "INSTRUMENTS"), "SELECT: the next instrument");
  g.hold(BTN.ARP).run(200); want(kn(g.ctx(), ENC.SELECT, "TILT"), "ARP held: SELECT is TILT");
  g.ex.web_enc(0, 1); g.run(100); g.let(BTN.ARP).run(200);
  g.press(BTN.OCT_UP); want(g.ctx().oct === 1, "the instrument's octave after OCT+");
  g.press(BTN.EDIT); c = check(g.ctx(), "THE GEODE, EDIT");
  want(kn(c, ENC.K1, "WHAT") && kn(c, ENC.SELECT, "PART IN HAND") && has(c, BTN.EDIT, "CLOSE EDIT"), "EDIT: the parts");
  g.press(BTN.EDIT);
  ok("THE GEODE: SPIN, WEIGHT ... by its own names; ENV held ATTACK ... BRIGHT; OCT+ its octave 1; EDIT the parts");
  g.ex.web_room_open(4); g.run(1500); c = check(g.ctx(), "THE POOL");
  if (c.modal) { g.press(BTN.HOME); g.run(600); c = check(g.ctx(), "THE POOL"); }
  want(c.scene === "pool" && kn(c, ENC.K1, "ROOTS") && kn(c, ENC.ALGORITHM, "TEMPO") && has(c, BTN.EDIT, "MENU") && c.keys === 2, "THE POOL: the levels, the tempo, EDIT the menu, typed keys");
  ok("THE POOL: KNOB 1-4 the four levels, ALGORITHM the tempo, EDIT its menu, the keys typed");
  want(has(c, BTN.HOME, "THE ROOM"), "THE POOL: HOME is the room");
  g.press(BTN.HOME); g.run(600); want(g.ctx().id.startsWith("room:floor"), "HOME at THE POOL: the room, " + g.ctx().id);
  g.press(BTN.HOME); g.run(600); c = check(g.ctx(), "ALL FOUR");
  want(has(c, BTN.HOME, "THE POOL"), "ALL FOUR: HOME is THE POOL");
  want(c.id.startsWith("room:all-four") && kn(c, ENC.SELECT, "CHOOSE") && c.buttons[BTN.PLAY].hold === "OPEN", "ALL FOUR: SELECT chooses, PLAY held opens, " + c.id);
  ok("ALL FOUR: SELECT chooses, PLAY a tap starts or stops (held: OPEN)");
  g.press(BTN.HOME); g.run(400); g.press(BTN.HOME); g.run(400);   // (THE POOL, the room)
  g.hold(BTN.GLO).run(600); c = check(g.ctx(), "the quick mix");
  want(c.id === "room:quick-mix" && kn(c, ENC.K1) && has(c, BTN.PLAY, "STOP / START"), "GLO held in the room: the quick mix, " + c.id);
  g.let(BTN.GLO).run(300);
  ok("GLO held in the room: the quick mix (KNOB 1-4 the levels, PLAY all stop or start)");
}

// ---- the screens reached straight (web_touch_goto, as touch_test.mjs reaches them): each its own context
{
  const g = await game(true);
  g.run(500); g.ex.web_to_cave(); g.run(800);
  const at = (n, ms = 500) => { g.ex.web_touch_goto(n); g.run(ms); return g.ctx(); };
  let c = check(at(11), "the lamp's hint page");
  want(c.id === "jukebox:lamp:hint" && has(c, BTN.HOME, "BACK TO RINGS") && has(c, BTN.REC, "LEAVE"), "the lamp's hint: " + c.id);
  g.ex.web_to_cave(); g.run(500);
  c = check(at(4), "the dish's effects page");
  want(c.id === "sheet:effects" && has(c, BTN.HOME, "BACK") && has(c, BTN.REC, "LEAVE"), "the effects page: " + c.id);
  g.press(BTN.HOME); g.ex.web_to_cave(); g.run(500);
  c = check(at(5), "the profile's card");
  want(c.id === "profile:card" && has(c, BTN.EDIT, "UPGRADES") && kn(c, ENC.ALGORITHM, "MOVE"), "the card: " + c.id);
  g.press(BTN.PLAY); g.run(400); c = check(g.ctx(), "NAME YOUR ROCK");
  want(c.id === "profile:name" && c.keys === 2 && c.keysDrawn && has(c, BTN.FX, "DICE") && has(c, BTN.OCT_DOWN, "RUB OUT"), "NAME YOUR ROCK: " + c.id);
  g.press(BTN.GLO); g.run(300); g.press(BTN.GLO); g.run(300);
  c = check(at(7), "HELLO");
  want(c.id === "profile:hello" && has(c, BTN.PLAY, "ON"), "HELLO: " + c.id);
  g.press(BTN.PLAY); g.run(300); g.press(BTN.GLO); g.run(300);
  g.ex.web_to_cave(); g.run(500);
  c = check(at(13, 800), "the advanced dish");
  if (c.id === "jukebox:adv:cards") { for (let i = 0; i < 5 && g.ctx().id === "jukebox:adv:cards"; i++) g.press(BTN.PLAY); c = check(g.ctx(), "the advanced dish"); }
  want(c.id === "jukebox:adv:steps" && kn(c, ENC.ALGORITHM, "TRACK") && kn(c, ENC.K1, "LENGTH") && has(c, BTN.REC, "RECORD"), "the advanced dish: " + c.id);
  g.press(BTN.SEL); c = check(g.ctx(), "the advanced dish, SONG");
  want(c.id === "jukebox:adv:song" && has(c, BTN.HOME, "BACK TO DISH"), "SEL: the SONG tab, " + c.id);
  g.press(BTN.HOME);
  ok("straight to: the lamp's hint, the effects page, the profile's card, NAME YOUR ROCK, HELLO, the advanced dish and its SONG tab");
  g.ex.web_to_room(); g.run(1500);
  c = check(at(9, 300), "the room's settings");
  want(c.id === "room:settings" && c.modal && has(c, BTN.GLO, "CLOSE"), "the room's settings: " + c.id);
  g.press(BTN.GLO); g.run(300);
  c = check(at(10, 400), "the Hat's list");
  want(c.id === "room:hat-list" && has(c, BTN.PLAY, "PICK") && has(c, BTN.REC, "THAT'S ALL"), "the Hat's list: " + c.id);
  g.press(BTN.PLAY); g.run(600);
  c = check(g.ctx(), "the Hat's topic");
  want(c.id === "room:hat" && has(c, BTN.PLAY, "ON") && !has(c, BTN.HOME, "ALL FOUR"), "the Hat's topic: " + c.id);
  want(has(c, BTN.OCT_DOWN, "PAGE BACK") && has(c, BTN.OCT_UP, "ON"), "the Hat's topic: OCT- PAGE BACK, OCT+ ON (R3)");
  g.press(BTN.REC); g.run(300); g.press(BTN.REC); g.run(300); g.press(BTN.REC); g.run(300); g.press(BTN.REC); g.run(1200);
  ok("straight to: the room's settings, the Hat's list (PLAY: a topic; REC: back, THAT'S ALL)");
}

// ---- round 2: the opening, picture by picture, from power-on to the cave's mouth. Two copies of the game in lockstep,
// the second in another language: the rows where their pictures differ are the picture's words. For each tip, the
// rows where its words are drawn (or the place that is its button) against what describe() says, frame by frame: each
// rise and fall within two pictures of the other, and nothing offered in between that no tip asks for
{
  const A = await game(false), Bg = await game(false, 1);
  A.ex.web_wide(160); Bg.ex.web_wide(160);
  const frames = [];                                 // a picture each: t, phase, the context, what the picture shows
  let t = 0, draws = A.ex.web_screen_draws(), rollX = 0, stuck = 0;
  const rows = () => {                               // the rows where the two pictures differ
    const a = A.screen(), b = Bg.screen(), out = [];
    for (let y = 0; y < 240; y++) for (let x = 0; x < a.w; x++) if (a.px[y * a.w + x] !== b.px[y * a.w + x]) { out.push(y); break; }
    return out;
  };
  const step = (ms, each) => {
    for (let i = 0; i < ms; i++) {
      A.ex.web_render(44); Bg.ex.web_render(44); t++;
      const d = A.ex.web_screen_draws();
      if (d === draws) continue;
      draws = d;
      const c = A.ctx(), ph = A.ex.web_peek(2) >>> 24, r = rows();
      frames.push({ t, ph, c, r, home: A.btnPlace(BTN.HOME), play: A.btnPlace(BTN.PLAY) });
      if (each) each();
    }
  };
  const both = (f) => { f(A); f(Bg); };
  step(7000);                                        // the title (no language tip since 2026-12-13), into the wide shot
  step(3000);                                        // PRESS PLAY TO WAKE UP ROCK
  both((g) => g.hold(BTN.PLAY)); step(100); both((g) => g.let(BTN.PLAY));
  step(6000);                                        // Rock wakes; the course, the controls box by the start
  for (let n = 0; n < 2000 && !(frames.length && frames[frames.length - 1].c.buttons[BTN.PLAY]?.tip); n++) {   // rolled to the cave's mouth
    both((g) => g.ex.web_enc(ENC.PRESETS, 3)); step(40);
    const x = A.ex.web_peek(2) & 0xFFFFFF;
    stuck = x <= rollX + 1 ? stuck + 40 : 0; rollX = Math.max(rollX, x);
    if (stuck > 1500) { both((g) => g.ex.web_keys(1 << 1)); step(60); both((g) => g.ex.web_keys(0)); stuck = 0; }   // (a top key: out of a hollow)
  }
  step(1500);
  // the channels: [name, the flag, what the picture shows]
  const lo = (f, a, b) => f.r.some((y) => y >= a && y <= b);
  // at the cave's mouth ENTER ARCAVE comes first (and its place, PLAY, once it is half in); PRESS PLAY under it 0.6 s
  // later. ENTER's rows: the words in the first picture with that place; PRESS PLAY: words below them, from a little
  // before (the course's own words, BONUS and the like, are left out: the mouth only)
  const firstPlay = frames.findIndex((f) => f.ph === 3 && f.play);
  want(firstPlay > 0, "the opening: never at the cave's mouth");
  const enterMax = Math.max(-1, ...frames[firstPlay].r.filter((y) => y < 120));
  const atMouth = (f) => frames.indexOf(f) >= firstPlay - 12;
  const CH = [
    ["PRESS PLAY TO WAKE UP ROCK", (f) => f.ph === 1 && !!f.c.buttons[BTN.PLAY]?.tip, (f) => f.ph === 1 && lo(f, 0, 100)],
    ["FOR CONTROLS PRESS THE HOME BUTTON", (f) => f.ph === 3 && !!f.c.buttons[BTN.HOME]?.tip, (f) => f.ph === 3 && f.home],
    ["ENTER ARCAVE / PRESS PLAY", (f) => f.ph === 3 && !!f.c.buttons[BTN.PLAY]?.tip, (f) => f.ph === 3 && atMouth(f) && f.r.some((y) => y > enterMax + 1 && y < 120)],
  ];
  const edges = (fn) => { const e = []; let v = false; frames.forEach((f, i) => { const n = fn(f); if (n !== v) { e.push([i, n]); v = n; } }); return e; };
  for (const [name, flag, pic] of CH) {
    const ef = edges(flag), ep = edges(pic);
    want(ep.length > 0, `the opening: "${name}" never drawn`);
    want(ef.length === ep.length, `the opening: "${name}": the picture ${JSON.stringify(ep.map(([i, v]) => [frames[i].t, v]))}, the flag ${JSON.stringify(ef.map(([i, v]) => [frames[i].t, v]))}`);
    for (let k = 0; k < ef.length; k++) want(ef[k][1] === ep[k][1] && Math.abs(ef[k][0] - ep[k][0]) <= 2,
      `the opening: "${name}" ${ep[k][1] ? "came" : "went"} at ${frames[ep[k][0]].t} ms, the flag at ${frames[ef[k][0]].t} ms`);
  }
  // nothing offered that no tip asks for (a button or a knob with prio 2 and no tip), in any picture of the opening
  for (const f of frames) {
    if (f.ph > 3 || f.c === null) continue;
    for (const [id, v] of Object.entries(f.c.buttons)) want(v.prio < 2 || v.tip, `the opening at ${f.t} ms (${f.c.id}): ${BTN_NAMES[id]} offered, no tip asks for it`);
    for (const [id, v] of Object.entries(f.c.knobs)) want(v.prio < 2 || v.tip, `the opening at ${f.t} ms (${f.c.id}): ${ENC_NAMES[id]} offered, no tip asks for it`);
    check(f.c, "the opening at " + f.t);
  }
  // no language on OCT anywhere in the opening (Ben, 2026-12-13: the language is not changed in play)
  want(!frames.some((f) => f.c && (has(f.c, BTN.OCT_DOWN, "LANGUAGE") || has(f.c, BTN.OCT_UP, "LANGUAGE"))), "the opening: OCT- / OCT+ offered as the language");
  const playOn = frames.filter((f) => f.ph === 1 && f.c.buttons[BTN.PLAY]?.tip);
  want(playOn.every((f) => f.c.layout.right.buttons.includes(BTN.PLAY)), "PRESS PLAY: PLAY at the right");
  ok(`the opening (${frames.length} pictures, ${(t / 1000).toFixed(1)} s): each tip's flag rises and falls with its words on the picture, within two pictures: ` + CH.map(([n]) => n).join("; ") + "; nothing else offered");
  if (process.env.TIMELINE) {                        // second by second: what the picture asks for; what describe() says
    console.log("\n| s | phase | the picture asks for | describe(): tips | offered | layout |\n|---|---|---|---|---|---|");
    let lastS = -1, lastLine = "";
    for (const f of frames) {
      const sec = Math.floor(f.t / 1000), asks = CH.filter(([, , pic]) => pic(f)).map(([n]) => n).join(", ") || "-";
      const off = [...Object.entries(f.c.buttons).filter(([, v]) => v.prio === 2).map(([id]) => BTN_NAMES[id]), ...Object.entries(f.c.knobs).filter(([, v]) => v.prio === 2).map(([id]) => ENC_NAMES[id])].join(" ") || "-";
      const line = `${["TITLE", "WIDE", "WAKE", "PLAY", "OUT"][f.ph]} | ${asks} | ${tipsOf(f.c).join(" ") || "-"} | ${off} | ${f.c.layout.name}`;
      if (line !== lastLine || (sec !== lastS && sec % 5 === 0)) console.log(`| ${(f.t / 1000).toFixed(2)} | ${line} |`);   // (every change; every 5 s)
      lastS = sec; lastLine = line;
    }
  }
  // the controls lesson: HOME at the box opens it; each step's tips, read against the lesson's own state (its step)
  const g = await game(false);
  g.run(600); g.press(BTN.PLAY); g.run(1500); g.press(BTN.PLAY); g.run(4200);   // (a new game: the course, Rock by the box)
  want(g.btnPlace(BTN.HOME) && g.ctx().buttons[BTN.HOME].tip, "the course's start: the controls box (HOME's place) and HOME tipped");
  g.press(BTN.HOME); g.run(300);
  const ACT = ["ROLL", "HOP", "HOP", "JUMP", "SWAP"];
  for (let k = 0; k < 5; k++) {
    const st = g.ex.web_peek(14), c = check(g.ctx(), "the lesson, step " + (st & 15));
    want((st & 15) === k && c.id === "lesson:course", `the lesson: step ${st & 15}, not ${k}`);
    const a = ACT[k], knob = !!c.knobs[ENC.PRESETS]?.tip, keys = c.keysTip;
    want(knob === (a === "ROLL" || a === "JUMP") && keys === (a === "HOP" || a === "JUMP"), `the lesson's ${a} step: knob tip ${knob}, keys tip ${keys}`);
    want(c.buttons[BTN.HOME].tip && c.buttons[BTN.PLAY].tip, `the lesson's ${a} step: HOME and PLAY (its foot) not tipped`);
    want(c.layout.name === "roll-keys" && c.layout.left.knobs[0] === ENC.PRESETS && c.layout.right.under === "keys", `the lesson: the knob left, the keys right (${JSON.stringify(c.layout)})`);
    g.press(BTN.PLAY); g.run(200);                    // (PLAY: the next step)
  }
  let c = check(g.ctx(), "the lesson, all done");
  want(c.buttons[BTN.HOME].tip && !c.buttons[BTN.PLAY].tip && !c.keysTip && !c.knobs[ENC.PRESETS]?.tip, "the lesson's end: only HOME (PRESS HOME TO RETURN)");
  g.press(BTN.HOME); g.run(400); c = g.ctx();
  g.run(300); c = g.ctx();
  want(c.scene === "course" && g.btnPlace(BTN.HOME) && !c.buttons[BTN.HOME].tip, `back from the lesson: the sign ROLL TO ARCAVE by the start is HOME's place, and names no button: no tip (${c.id})`);
  ok("the controls lesson: ROLL the knob (PRESETS, at the left), HOP and BIG HOP the keys (at the right), the jump both, SWAP neither; HOME and PLAY its foot; at the end HOME alone");
}

// ---- DOUBLE JUMP's cutscene (ac_dj.h): while TURN A KNOB / TO POWER UP is drawn its knob is offered and tipped (PRESETS:
// POWER UP), no keys are (a key skips it) and the ground is not pushed; the knob drawn by Rock is a ring a finger turns,
// and turned round it charges him to the burst; then the cave as ever
{
  const g = await game(true);
  g.run(500); g.ex.web_to_cave(); g.ex.web_dj_due(); g.run(1500);
  let c = check(g.ctx(), "DOUBLE JUMP's cue");
  want(c.id === "cave:double-jump" && kn(c, ENC.PRESETS, "POWER UP") && c.knobs[ENC.PRESETS].prio === 2 && c.knobs[ENC.PRESETS].tip && c.keys === 0 && has(c, BTN.PLAY, "SKIP"),
    "DOUBLE JUMP's cue: PRESETS POWER UP offered and tipped, PLAY SKIP, no keys: " + JSON.stringify(c.knobs) + " keys " + c.keys);
  const ring = g.places().find(([k]) => k === 10);
  want(ring && !g.places().some(([k]) => k === 6), "DOUBLE JUMP's cue: the drawn knob a ring, and no ground to push (a tap would skip it)");
  const cx = ring[1] & 255, cy = ring[1] >> 8 & 255, r = ring[1] >> 16 & 255;
  g.ex.web_touch(1, 0, (cx + r) * 16, cy * 16); g.run(15);
  for (let i = 1; i <= 24 * 4; i++) { const a = i * 2 * Math.PI / 24; g.ex.web_touch(1, 1, Math.round((cx + r * Math.cos(a)) * 16), Math.round((cy + r * Math.sin(a)) * 16)); g.run(30); }
  g.ex.web_touch(1, 2, (cx + r) * 16, cy * 16); g.run(15);
  c = g.ctx();
  want(c.id === "cave:double-jump" && !c.knobs[ENC.PRESETS].tip, "DOUBLE JUMP: the ring turned, the cue gone and its tip with it: " + c.id);
  g.run(2500); c = check(g.ctx(), "DOUBLE JUMP's burst");
  want(c.id === "cave:double-jump:burst" && has(c, BTN.PLAY, "SKIP"), "DOUBLE JUMP: a finger round the ring charged him to the burst: " + c.id);
  g.run(6000); c = check(g.ctx(), "the cave after DOUBLE JUMP");
  want(/^cave(:near:\d+)?$/.test(c.id) && kn(c, ENC.PRESETS, "ROLL") && c.keys === 1,   // (wherever he landed)
    "after DOUBLE JUMP: the cave as ever: " + c.id);
  ok("DOUBLE JUMP's cutscene: its cue's knob offered and tipped (PRESETS: POWER UP), no keys, no ground; a finger round its drawn knob charges him to the burst; then the cave");
}

// ---- round 2: the tips elsewhere, each against the picture's own place for it
{
  const g = await game(true);
  g.run(500); g.ex.web_to_cave(); g.run(1500);
  let c = check(g.ctx(), "the cave, nothing near");
  want(!c.buttons[BTN.PLAY]?.tip && !g.btnPlace(BTN.PLAY), "the cave with nothing near: no PLAY prompt, no PLAY tip");
  g.ex.web_touch_goto(12); g.run(1500); c = check(g.ctx(), "the cave, at the well");
  want(c.buttons[BTN.PLAY].tip && g.btnPlace(BTN.PLAY), "at the well: PLAY: START drawn (its place) and tipped");
  for (let n = 0; n < 60 && g.btnPlace(BTN.PLAY); n++) { g.ex.web_enc(ENC.PRESETS, -3); g.run(40); }
  c = g.ctx();
  want(!g.btnPlace(BTN.PLAY) && !c.buttons[BTN.PLAY]?.tip, "rolled away from the well: the prompt and its tip gone together");
  for (let n = 0; n < 80 && !g.btnPlace(BTN.PLAY); n++) { g.ex.web_enc(ENC.PRESETS, 3); g.run(40); }
  g.run(300); g.press(BTN.PLAY); g.run(1500); c = check(g.ctx(), "the well, lowering");
  want(c.knobs[ENC.PRESETS].tip, "the well: TURN A KNOB TO GO DOWN: the knob tipped");
  g.turn(ENC.PRESETS, 2); g.run(200); c = g.ctx();
  want(!c.knobs[ENC.PRESETS].tip, "the well: a knob turned, the tip done");
  g.press(BTN.REC); g.run(500);
  ok("the cave: PLAY's prompt tipped exactly while it is drawn (near the well, and rolled away); the well's TURN A KNOB until a knob turns");
  g.ex.web_touch_goto(1); g.run(800); c = check(g.ctx(), "the lamp, tips");
  want([ENC.K1, ENC.K2, ENC.K3, ENC.K4].every((k) => c.knobs[k].tip) && c.layout.name === "rings" && c.layout.right.knobs.length === 4, "the lamp: KNOB 1 2 3 4 tipped, at the right (TURN 4 KNOBS ON RIGHT)");
  g.ex.web_touch_goto(11); g.run(500); c = check(g.ctx(), "the lamp's hint, tips");
  want(c.buttons[BTN.HOME].tip && c.buttons[BTN.REC].tip && g.btnPlace(BTN.HOME) && g.btnPlace(BTN.REC) && !c.knobs[ENC.K1]?.tip, "the lamp's hint page: HOME and REC (its two lines), no knobs");
  ok("the lamp: the four knobs at the right; its hint page HOME and REC");
  g.ex.web_to_ledge(0); g.run(2500); c = check(g.ctx(), "CRYSTAL ROAD's card, tips");
  for (const b of [BTN.REC, BTN.HOME]) want(c.buttons[b].tip === g.btnPlace(b), `CRYSTAL ROAD's card: ${BTN_NAMES[b]} tip ${c.buttons[b].tip}, its line ${g.btnPlace(b)}`);
  want(c.buttons[BTN.PLAY].tip === g.btnPlace(BTN.PLAY), "CRYSTAL ROAD's card: PLAY's tip as its line");
  want(c.knobs[ENC.ALGORITHM].tip && c.knobs[ENC.K1].tip && c.layout.name === "card", "CRYSTAL ROAD's card: ALGO KNOB: CHOOSE SONG, KNOB 1: DIFFICULTY");
  g.press(BTN.PLAY); g.run(1500); g.press(BTN.REC); c = check(g.ctx(), "REC's box, tips");
  want(c.buttons[BTN.REC].tip && c.buttons[BTN.PLAY].tip && g.btnPlace(BTN.REC) && g.btnPlace(BTN.PLAY), "REC's box: REC and PLAY, as its places");
  g.press(BTN.REC); g.run(800);
  ok("a machine's card: PLAY, HOME, REC as their lines; ALGORITHM and KNOB 1 as its words; REC's box REC and PLAY");
  g.ex.web_to_cave(); g.run(500); g.ex.web_touch_goto(2); g.run(1500);
  const stage = () => g.ex.web_peek(16) & 15;
  for (let i = 0; i < 60 && stage() < 2; i++) { g.slide(2, 10, 120, 230, 120, 330); g.run(40); }
  for (let i = 0; i < 40 && stage() < 2; i++) g.run(500);
  c = check(g.ctx(), "the dish, waiting, tips");
  want(c.buttons[BTN.REC].tip && g.btnPlace(BTN.REC), "the dish: PRESS REC, THEN PLAY THE KEYS: REC tipped, its line");
  const pairs = new Set();
  for (let i = 0; i < 23; i++) { const cc = g.ctx(); pairs.add(cc.knobs[ENC.PRESETS]?.tip ? "presets" : cc.knobs[ENC.K1]?.tip ? "knobs" : cc.buttons[BTN.OCT_UP]?.tip ? "oct" : "none"); g.run(1000); }
  want(pairs.has("presets") && pairs.has("knobs") && pairs.has("oct") && !pairs.has("none"), "the dish's helper pairs: each pair tipped in turn, " + [...pairs]);
  ok("the dish: REC as its line; the helper lines' pairs in turn (PRESETS + ALGORITHM, SELECT + KNOB 1-4, OCT- OCT+)");
  want(layouts.size >= 10, "layouts seen: " + [...layouts]);
  ok("layouts used on the screens walked: " + [...layouts].sort().join(", "));
}

// ---- the worklet (web/emu/worklet.js, run here with a stand-in for the browser's audio): frame.hud in the first frame,
// then only when the block changed
{
  let Proc = null;
  const sent = [];
  globalThis.AudioWorkletProcessor = class { constructor() { this.port = { postMessage: (m) => sent.push(m) }; } };
  globalThis.registerProcessor = (name, C) => { Proc = C; };
  await import("../web/emu/worklet.js");
  const w = new Proc();
  await w.on({ type: "load", wasm: WASM, big: 0, wide: 160 });
  want(sent.some((m) => m.type === "ready"), "the worklet: not ready");
  const out = [[new Float32Array(128), new Float32Array(128)]];
  const frames = () => sent.filter((m) => m.type === "frame");
  for (let i = 0; i < 12; i++) w.process([], out);   // (1536 frames of sound: the first picture's message)
  want(frames().length >= 1 && frames()[0].hud && frames()[0].hud.length === HUD.N, "the worklet: the first frame carries hud");
  for (let i = 0; i < 345 * 3; i++) w.process([], out);   // (3 s of the title)
  const withHud = frames().filter((m) => m.hud).length, all = frames().length;
  want(withHud >= 1 && withHud < all / 3, `the worklet: hud in ${withHud} of ${all} frames`);
  want(describe(frames().filter((m) => m.hud).pop().hud).scene === "title", "the worklet's block: the title");
  ok(`the worklet: frame.hud in the first frame and then only when it changed (${withHud} of ${all} frames in 3 s of the title)`);
}

if (process.env.TABLE) {
  console.log("\n| screen | id | scene | buttons (* offered) | knobs (* offered) | keys | octave | tips | layout (left / right) |\n|---|---|---|---|---|---|---|---|---|");
  for (const l of table) console.log(l);
}
console.log("hud_ctx_test: all passed");
