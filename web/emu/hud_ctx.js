// SPDX-License-Identifier: GPL-3.0-only
// FM-ARCAVE's touch HUD: the game's context. describe(raw) turns the block the game sends (frame.hud: web_hud in
// web/emu/web_host.c, made in the worklet whenever it changes) into what the HUD offers on this screen: which buttons and
// knobs do something here and what (short English, upper case, at most 14 letters), whether the keys play or type, the
// keys' octave, and the FX latch's state. The shape is fixed by fm-1 arcave/touch-hud-prompts.md, "The contract":
//   { scene, id, modal, buttons: { id: { does, hold, prio, drawn } }, knobs: { id: { does, prio } }, keys, keysDrawn,
//     oct, fx: { can, held, latched, effect, name, rate, rateName, glitch, volume, q1, q2, strength, q1Name, q2Name } }
// plus two fields of its own that the contract does not name: keysBy (what on the picture plays the keys: "keys",
// "road", "air", "geode", "" none) and held (the buttons held now, a bit each).
// describe() answers null for a block it cannot read (the first frame, sent before the game has started, is all 0).
// prio 2: offer it (a chip when the screen is entered); 1: in the rail. Every entry is taken from the screen's input code
// in firmware/src/arcave (the function is named beside each block); where a knob or button does nothing on a screen it is
// left out, so the HUD never offers a control that does nothing.

export const BTN_NAMES = ["OCT-", "OCT+", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"];
export const ENC_NAMES = ["SELECT", "ALGORITHM", "KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4", "PRESETS"];

const B = { OCTD: 0, OCTU: 1, FX: 2, SEL: 3, ENV: 4, LFO: 5, EDIT: 6, GLO: 7, HOME: 8, SAVE: 9, ARP: 10, SEQ: 11, PLAY: 12, REC: 13 };
const E = { SELECT: 0, ALGO: 1, K1: 2, K2: 3, K3: 4, K4: 5, PRESETS: 6 };
// the block's layout: the same numbers as the HUD_* enum in web/emu/web_host.c
export const HUD = {
  VER: 0, SCENE: 1, STORY: 2, PHASE: 3, OVER: 4, MNSEL: 5, MNFL: 6, PU: 7, SH: 8, NEAR: 9, CAVE: 10, INTRO: 11, LAMP: 12,
  DISH: 13, DSOCT: 14, SND: 15, CARDS: 16, ADVTAB: 17, ADV: 18, MACH: 19, MST: 20, DUST: 21, DUMIS: 22, DU: 23, FOCUS: 24,
  RM: 25, RM2: 26, FWSEL: 27, RNEAR: 28, RIOCT: 29, KBOCT: 30, FX: 31, FXK: 32, FXDIV: 33, FXGL: 34, FXVOL: 35, FXQ3: 36,
  FXQ2: 37, FXSTR: 38, BTN_LO: 39, BTN_HI: 40, DRAWN: 41, HELD_LO: 42, HELD_HI: 43, INST: 44, TIPB_LO: 45, TIPB_HI: 46,
  TIPK: 47, TXT: 48, N: 48 + 14 * 16,
};
const SC = { INTRO: 0, CAVE: 1, LAMP: 2, DISH: 3, MACH: 4, DUO: 5, ROOM: 6, CARDS: 7, ADV: 8 };
const IP = { TITLE: 0, WIDE: 1, WAKE: 2, PLAY: 3, OUT: 4, DONE: 5 };
const PU = { OFF: 0, NAME: 1, HELLO: 2, CARD: 3, SHOP: 4 };
const SH = { NONE: 0, INTRO: 1, MACH: 2, SCORES: 3, FX: 4 };
const DS = { STIR: 0, LOCKED: 1, WAIT: 2, COUNT: 3, REC: 4, REVIEW: 5 };
const MS = { TITLE: 0, PLAY: 1, OVER: 2 };
const DUS = { LOBBY: 0, MENU: 1, CARD: 2, COUNT: 3, PLAY: 4, RESULT: 5, FINALE: 6, ERROR: 7 };
const DM = { ECHO: 0, ROAD: 1, PIPE: 2, DRUM: 3, DUEL: 4, HUM: 5 };
const MI = { ROOM: 0, PROFILE: 1, TELE: 2, LANG: 3, TEXT: 4, MIX: 5, LOOK: 6, LINK: 7, BT: 8, ABOUT: 9, REPLAY: 10, SKIP: 11, DUORESET: 12, FXH: 13, VER: 14, WIPE: 15 };
const RI_N = 4, RI_MIX = 4, RI_WALK = 255;
const RH_WHO = [0, 1, RI_MIX, 2, 3];               // the room's five stations, left to right (ac_hall.h)
const RH_BTN = [B.FX, B.SEL, B.ENV, B.LFO, B.EDIT]; // ... and the button that takes Rock to each

// FX (docs/FX.md; ac_sheet.h FX_NAME, FX_DIV_NAME): the twelve effects, KNOB 3's and KNOB 2's quality for each (q1, q2)
export const FX_NAMES = ["INVERTED", "WAVE", "MOSAIC", "BANDS", "SHAKE", "MIRROR", "TINT", "BURST", "GLOW", "SLIDE", "RINGS", "CONFETTI"];
export const FX_QUAL = [["FLASHES", "SPREAD"], ["SWING", "WAVES"], ["BLOCK SIZE", "PACE"], ["WIDTH", "SPEED"], ["DISTANCE", "JUMPS"],
  ["AMOUNT", "WHICH WAY"], ["WASH", "COLOURS"], ["REACH", "SPARKS"], ["BRIGHTNESS", "SWELLS"], ["DISTANCE", "SPEED"],
  ["WIDTH", "RINGS"], ["SIZE", "PIECES"]];
export const FX_RATES = ["EVERY 2 BARS", "EVERY BAR", "EVERY HALF", "EVERY BEAT", "EVERY 8TH", "EVERY 16TH"];
// the jukebox's dish (ac_music.h TK_SND_NAME, TK_Q; docs/KNOBS.md): its twelve SOUNDs and the four SOUND QUALITIES of each
const SOUNDS = ["GLASS", "BELL", "KEYS", "PLUCK", "TEAR", "HOLLOW", "CLANG", "BUZZ", "STRING", "PIPE", "CHOIR", "SWARM"];
const SOUND_Q = [["SWELL", "LENGTH", "WOBBLE", "SHIVER"], ["BRIGHT", "RING", "METAL", "SWELL"], ["BRIGHT", "BITE", "LENGTH", "WOBBLE"],
  ["SNAP", "BRIGHT", "LENGTH", "WOBBLE"], ["TEAR", "SWEEP", "SWELL", "LENGTH"], ["FOLD", "CLOSE", "LENGTH", "WOBBLE"],
  ["METAL", "RING", "SWELL", "SHIVER"], ["GROWL", "SWELL", "LENGTH", "WOBBLE"], ["BRIGHT", "BOW", "LENGTH", "WOBBLE"],
  ["REED", "BREATH", "LENGTH", "SHIVER"], ["VOWEL", "MOUTH", "SWELL", "WOBBLE"], ["SPREAD", "SWELL", "LENGTH", "SHIVER"]];
const MACH_ID = ["road", "juice", "bloom", "loaded"];
const DU_ID = ["echo", "road", "potion", "rally", "rockoff", "onevoice"];

const fit = (s) => String(s || "").toUpperCase().slice(0, 14).trim();

// a context with nothing in it (the HUD's own fallback covers the rest while the game says nothing)
function blank(scene = "other", id = "other") {
  return { scene, id, modal: false, buttons: {}, knobs: {}, keys: 0, keysDrawn: false, oct: null, keysBy: "", held: 0,
           fx: { can: false, held: false, latched: false, effect: 3, name: "BANDS", rate: 3, rateName: "EVERY BEAT", glitch: 0,
                 volume: 100, q1: 50, q2: 50, strength: 100, q1Name: "WIDTH", q2Name: "SPEED" } };
}

export function describe(raw) {
  if (!raw || raw.length < HUD.TXT || raw[HUD.VER] !== 1) return null;   // (before the game has started, or another layout:
                                                    // no context, and the HUD keeps to what the lights and places say)
  const r = raw, s8 = (i) => (r[i] << 24) >> 24;
  const txt = (i) => { let s = ""; for (let k = 0; k < 15; k++) { const c = r[HUD.TXT + i * 16 + k]; if (!c) break; s += String.fromCharCode(c); } return s; };
  const scene = r[HUD.SCENE], story = r[HUD.STORY], phase = r[HUD.PHASE], over = r[HUD.OVER], fxb = r[HUD.FX];
  const c = blank();
  const btn = (id, does, prio = 1, hold = "") => { c.buttons[id] = { does: fit(does), hold: fit(hold), prio, drawn: false }; };
  const knob = (id, does, prio = 1) => { c.knobs[id] = { does: fit(does), prio }; };
  const set = (sc, id, modal = false) => { c.scene = sc; c.id = id; c.modal = modal; };
  c.held = r[HUD.HELD_LO] | r[HUD.HELD_HI] << 8;
  const held = (b) => (c.held >> b & 1) !== 0;

  // FX's state (ac_sheet.h fx_input): kept in the save, so known everywhere; FX is the effects' only where fx_input runs
  const k = r[HUD.FXK] % 12, q = FX_QUAL[k];
  c.fx = { can: !!(fxb & 2), held: !!(fxb & 4), latched: !!(fxb & 8), turned: !!(fxb & 16), effect: k, name: FX_NAMES[k], rate: r[HUD.FXDIV] % 6,
           rateName: FX_RATES[r[HUD.FXDIV] % 6], glitch: r[HUD.FXGL], volume: r[HUD.FXVOL], q1: r[HUD.FXQ3], q2: r[HUD.FXQ2],
           strength: r[HUD.FXSTR], q1Name: q[0], q2Name: q[1] };

  // what every screen outside the music room shares (arcave.c arcave_frame): GLO a tap the settings, held (outside the
  // room, the title, the jukebox's cards and advanced dish, a loaded machine) the teleport to the music room; EDIT the
  // upgrades; ALGORITHM the jukebox's song; FX the effect; OCT- OCT+ the keys' octave where kb_live
  const glo = (prio = 1, hold = true) => btn(B.GLO, "SETTINGS", prio, hold ? "MUSIC ROOM" : "");
  const fxbtn = () => { if (c.fx.can) btn(B.FX, c.fx.latched ? "UNLATCH" : "EFFECT", c.fx.latched ? 2 : 1, c.fx.latched ? "SET EFFECT" : "LATCH"); };
  const octave = () => { if (fxb & 1) { btn(B.OCTD, "OCTAVE DOWN"); btn(B.OCTU, "OCTAVE UP"); c.oct = s8(HUD.KBOCT); } };
  const jukebox = () => { if (story >= 4) knob(E.ALGO, "JUKEBOX SONG"); };
  const upgrades = () => btn(B.EDIT, "UPGRADES");

  if (over & 128) { set("other", "fm1:remote", true); return c; }   // (a page plays a linked FM-1: its own screen)
  if (over & 2) { set("other", "languages-card", true); btn(B.PLAY, "CLOSE", 2); return finish(c, r); }   // (ac_menu.h lang_card_input: any press closes)
  if (over & 1) { settings(c, r, btn, knob, set); return finish(c, r); }
  if (over & 4) { set("other", "teleport", true); return finish(c, r); }   // (the beam: the scene holds still)
  if (over & 8) { set(scene === SC.ROOM ? "room" : "other", "glo-count", true); btn(B.GLO, "SETTINGS", 2, "MUSIC ROOM"); return finish(c, r); }

  const pu = r[HUD.PU], sh = r[HUD.SH];
  if (pu) {                                         // the profile's screens and the upgrades (ac_shop.h)
    if (pu === PU.NAME) {                           // name_tick
      set("profile", "profile:name", true);
      c.keys = 2;
      btn(B.PLAY, "DONE", 2); btn(B.OCTD, "RUB OUT", 2); btn(B.OCTU, "DONE"); btn(B.FX, "DICE", 1);
      btn(B.GLO, "CANCEL"); btn(B.HOME, "CANCEL"); btn(B.REC, "CANCEL");
      knob(E.SELECT, "MOVE", 2); knob(E.ALGO, "LETTER", 2); knob(E.PRESETS, "LETTER"); knob(E.K1, "MOVE"); knob(E.K2, "LETTER");
    } else if (pu === PU.HELLO) {                   // hello_draw's tick: on after 2.4 s, or PLAY / GLO
      set("profile", "profile:hello", true); btn(B.PLAY, "ON", 2); btn(B.GLO, "ON");
    } else if (pu === PU.CARD) {                    // card_tick
      set("profile", "profile:card", true);
      btn(B.PLAY, "OK", 2); btn(B.OCTU, "OK"); btn(B.EDIT, "UPGRADES", 1); btn(B.GLO, "CLOSE", 2); btn(B.HOME, "CLOSE");
      knob(E.ALGO, "MOVE", 2); knob(E.SELECT, "MOVE"); knob(E.K1, "MOVE");
    } else {                                        // shop_tick: the upgrades
      set("profile", "profile:shop", true);
      c.keys = 1;
      btn(B.PLAY, "BUY OR WEAR", 2); btn(B.EDIT, "CLOSE", 2); btn(B.HOME, "CLOSE"); btn(B.GLO, "CLOSE"); btn(B.REC, "CLOSE");
      btn(B.OCTD, "SHELF BACK"); btn(B.OCTU, "NEXT SHELF");
      knob(E.SELECT, "SHELF", 2); knob(E.ALGO, "DOWN A SHELF", 2); knob(E.PRESETS, "SHELF"); knob(E.K1, "DOWN A SHELF"); knob(E.K2, "SHELF");
    }
    return finish(c, r);
  }
  if (sh) {                                         // the sheets (ac_sheet.h sheet_tick); GLO still opens the settings over them
    if (sh === SH.SCORES) {
      set("other", "sheet:scores", true);
      btn(B.PLAY, "CLOSE", 2); btn(B.HOME, "CLOSE"); btn(B.EDIT, "CLOSE"); knob(E.K1, "TURN PAGE", 1);
    } else if (sh === SH.FX) {
      set("jukebox", "sheet:effects", true);
      btn(B.HOME, "BACK", 2); btn(B.REC, "LEAVE"); knob(E.K1, "SCROLL", 1);
    } else if (sh === SH.INTRO) {                   // the course's controls lesson (ac_tutor.h): PLAY the next step, the
      set("lesson", "lesson:course", true);         // keys hop and every knob but ALGORITHM rolls where a step asks
      btn(B.PLAY, "SKIP STEP", 2); btn(B.HOME, "CLOSE", 1); c.keys = 1; knob(E.PRESETS, "ROLL", 1);   // (PLAY: SKIP THIS STEP, its foot)
    } else {                                        // a machine's HOME lesson (ac_mtutor.h): the drawn FM-1's own controls
      set("lesson", "lesson:machine:" + MACH_ID[r[HUD.MACH] & 3], true);
      btn(B.PLAY, "NEXT STEP", 2); btn(B.HOME, "CLOSE", 1); btn(B.REC, "LEAVE"); c.keys = 1;
    }
    glo(1, false);
    return finish(c, r);
  }

  switch (scene) {
  case SC.INTRO: {                                  // ac_intro.h intro_tick; arcave.c (HOME: the lesson)
    const fl = r[HUD.INTRO];
    if (phase === IP.TITLE) {
      set("title", "title");
      btn(B.PLAY, "SKIP", 2); glo(1, false); fxbtn();
      return finish(c, r);
    }
    if (phase === IP.WIDE) {
      set("title", "title:wake");
      btn(B.PLAY, "WAKE ROCK", 2);
      octave();
      glo(1); upgrades(); fxbtn(); c.keys = 1; c.keysBy = "";
      return finish(c, r);
    }
    set("course", phase === IP.PLAY ? "course:play" : "course:" + (phase === IP.WAKE ? "wake" : "out"));
    if (phase === IP.PLAY) {
      knob(E.PRESETS, "ROLL", 2);                    // (every knob rolls: PRESETS, the one the lesson's left hand turns)
      if (fl & 1 || tipB(r, B.PLAY)) btn(B.PLAY, "GO IN", 2);   // (and while ENTER ARCAVE / PRESS PLAY fades)
      btn(B.HOME, "LESSON", 1);
    }
    c.keys = 1; glo(2); upgrades(); fxbtn(); octave();
    return finish(c, r);
  }
  case SC.CAVE: {                                   // ac_cave.h cave_tick
    const near = r[HUD.NEAR], well = r[HUD.CAVE] & 7;
    glo(2); upgrades(); fxbtn(); octave(); c.keys = 1;
    if (over & 16) {                                // the Hat's words: PLAY on (dlg_tick holds the rest)
      set("cave", "cave:hat-talks", true); btn(B.PLAY, "NEXT", 2); return finish(c, r);
    }
    if (well) {                                     // the well: the bucket lowered by the knobs (all but ALGORITHM), REC out
      set("cave", "cave:well:" + well);
      if (well === 2) { knob(E.PRESETS, "LOWER BUCKET", 2); btn(B.REC, "OUT", 1); }   // (TURN A KNOB: the left one)
      return finish(c, r);
    }
    if (r[HUD.CAVE] & 8) { set("cave", "cave:door"); return finish(c, r); }
    if (r[HUD.CAVE] & 16) {                         // DOUBLE JUMP's cue and charge (ac_dj.h): any knob but ALGORITHM charges
      set("cave", "cave:double-jump"); knob(E.PRESETS, "POWER UP", 2); btn(B.PLAY, "SKIP", 1); c.keys = 0;   // Rock (TURN A KNOB:
      // the left one; no keys offered: a key would skip it)
      return finish(c, r);
    }
    if (r[HUD.CAVE] & 32) { set("cave", "cave:double-jump:burst"); btn(B.PLAY, "SKIP", 1); return finish(c, r); }
    set("cave", "cave" + (near ? ":near:" + near : ""));
    knob(E.PRESETS, "ROLL", 2); jukebox();
    const NEAR = { 1: "TALK", 2: story < 4 ? "MEND JUKEBOX" : "NEW SONG", 6: "SCORES", 7: "GO OUT", 9: "MUSIC ROOM" };
    if (story >= 4) Object.assign(NEAR, { 3: "PLAY GAME", 4: "PLAY GAME", 5: "PLAY GAME", 8: "THE WELL", 10: "GIFT SHOP" });
    if (NEAR[near]) btn(B.PLAY, NEAR[near], 2);
    return finish(c, r);
  }
  case SC.LAMP: {                                   // ac_juke.h lamp_tick: the four rings
    const l = r[HUD.LAMP];
    set("jukebox", l & 1 ? "jukebox:lamp:hint" : "jukebox:lamp");
    glo(1); upgrades(); fxbtn();
    if (l & 1) { btn(B.HOME, "BACK TO RINGS", 2); btn(B.REC, "LEAVE", 1); }
    else if (!(l & 6)) btn(B.HOME, l & 8 ? "HINT" : "LEAVE", l & 8 ? 2 : 1, l & 16 ? "SKIP" : "");
    if (!(l & 6)) for (let i = 0; i < 4; i++) knob(E.K1 + i, "RING " + (i + 1), 2);
    return finish(c, r);
  }
  case SC.DISH: return dish(c, r, btn, knob, set, glo, upgrades, fxbtn, finish);
  case SC.CARDS: {                                  // ac_adv.h cards_tick: NORMAL or ADVANCED
    const a = r[HUD.CARDS];
    set("jukebox", "jukebox:cards", true);
    btn(B.PLAY, "OPEN", 2); btn(B.HOME, "BACK", 1); glo(1, false);
    knob(E.SELECT, "NORMAL / ADV", 2); knob(E.K1, "NORMAL / ADV");
    if ((a & 3) === 3) knob(E.PRESETS, "FROM YOUR SONG");
    return finish(c, r);
  }
  case SC.ADV: return advanced(c, r, btn, knob, set, glo, held, finish);
  case SC.MACH: return machine(c, r, btn, knob, set, glo, upgrades, fxbtn, octave, finish);
  case SC.DUO: return undersong(c, r, btn, knob, set, glo, fxbtn, finish);
  case SC.ROOM: return room(c, r, btn, knob, set, held, txt, s8, finish);
  }
  return finish(c, r);
}

// the settings (ac_menu.h menu_tick): ALGORITHM, SELECT or KNOB 1 the lines; PRESETS or KNOB 2 the value; PLAY or
// OCT+ OK or the next value, OCT- the value back; GLO or HOME close
function settings(c, r, btn, knob, set) {
  const sel = r[HUD.MNSEL], fl = r[HUD.MNFL];
  if (fl & 1) {                                     // ABOUT: pages
    set("settings", "settings:about", true);
    btn(B.PLAY, "NEXT PAGE", 2); btn(B.OCTU, "NEXT PAGE"); btn(B.OCTD, "PAGE BACK"); btn(B.GLO, "BACK", 2);
    knob(E.SELECT, "TURN PAGE", 2); knob(E.PRESETS, "TURN PAGE"); knob(E.K2, "TURN PAGE");
    return;
  }
  if (fl & 2) {                                     // START UNDERSONG OVER: OCT- the story, OCT+ its scores too
    set("settings", "settings:undersong-over", true);
    btn(B.OCTD, "STORY ONLY", 2); btn(B.OCTU, "AND SCORES", 2); btn(B.GLO, "NO"); btn(B.HOME, "NO");
    return;
  }
  if (fl & 4) {                                     // the SOUND MIXER: KNOB 1-4 its levels (MXL_JUKE, MXL_UI, MXL_ROCK, MXL_MAIN)
    set("settings", "settings:mixer", true);
    knob(E.K1, "JUKEBOX", 2); knob(E.K2, "UI SOUNDS", 2); knob(E.K3, "ROCK SOUNDS", 2); knob(E.K4, "MASTER LEVEL", 2);
    btn(B.PLAY, "BACK", 2); btn(B.OCTD, "BACK"); btn(B.GLO, "CLOSE"); btn(B.HOME, "CLOSE"); btn(B.REC, "", 1, "EAR PROTECT");
    return;
  }
  set("settings", "settings:line:" + sel, true);
  btn(B.GLO, "CLOSE", 2); btn(B.HOME, "CLOSE");
  knob(E.ALGO, "MOVE", 2); knob(E.SELECT, "MOVE"); knob(E.K1, "MOVE");
  if (sel === MI.WIPE) { btn(B.PLAY, "", 2, "ERASE ALL"); return; }   // (only held three seconds)
  const OK = { [MI.ROOM]: "OPEN", [MI.PROFILE]: "OPEN", [MI.TELE]: "TELEPORT", [MI.MIX]: "OPEN", [MI.ABOUT]: "OPEN", [MI.REPLAY]: "OK", [MI.SKIP]: "OK", [MI.DUORESET]: "ASK" };
  btn(B.PLAY, OK[sel] || "CHANGE", 2); btn(B.OCTU, OK[sel] || "NEXT VALUE");
  if (!OK[sel]) { btn(B.OCTD, "VALUE BACK"); knob(E.PRESETS, "CHANGE", 2); knob(E.K2, "CHANGE"); }
}

// the jukebox's dish (ac_juke.h dish_tick): the stirring, then the recorder
function dish(c, r, btn, knob, set, glo, upgrades, fxbtn, finish) {
  const d = r[HUD.DISH], st = d & 7, over = r[HUD.OVER];
  glo(1); fxbtn(); c.keys = 1;
  if (over & 32) {                                  // KEEP YOUR SONG? (ac_profrec.h ks_tick): every button its own
    set("jukebox", "jukebox:keep-ask", true);
    btn(B.PLAY, "YES, KEEP", 2); btn(B.SAVE, "YES, KEEP"); btn(B.HOME, "NO", 2); btn(B.REC, "NO");
    return finish(c, r);
  }
  if (d & 8) { set("jukebox", "jukebox:welcome"); btn(B.PLAY, "START", 2); return finish(c, r); }
  if (st === DS.STIR) {
    set("jukebox", "jukebox:stir");
    btn(B.HOME, "LEAVE", 1); upgrades(); knob(E.K1, "SPIN DISH", 2);
    return finish(c, r);
  }
  set("jukebox", "jukebox:dish:" + ["stir", "locked", "wait", "count", "rec", "review"][st]);
  const idle = st === DS.WAIT || st === DS.REVIEW;
  btn(B.HOME, "EFFECTS PAGE", 1);
  if (idle) btn(B.REC, "RECORD", 2);
  if (d & 32) btn(B.EDIT, "ADD A PART", 2);
  if (st === DS.REVIEW) btn(B.PLAY, "KEEP SONG", 2);
  btn(B.OCTD, "OCTAVE DOWN", 1, idle ? "UNDO" : ""); btn(B.OCTU, "OCTAVE UP", 1, idle ? "REDO" : "");
  c.oct = (r[HUD.DSOCT] << 24) >> 24;
  const snd = r[HUD.SND] % 12, names = d & 16 ? ["ECHO", "REVERB", "DISTORTION", "SHIMMER"] : SOUND_Q[snd];
  for (let i = 0; i < 4; i++) knob(E.K1 + i, names[i], 2);
  knob(E.ALGO, "SOUND", 1); knob(E.PRESETS, "VOLUME", 1); knob(E.SELECT, d & 16 ? "SOUND QUALITY" : "SONG FX", 1);
  return finish(c, r);
}

// the ADVANCED recording (ac_adv.h adv_tick; docs/ADVANCED.md). Its tabs are many and deep: what is offered here is
// what moves round the dish (THE STEPS) and between the tabs; on a tab the knobs are named only where they are plain
function advanced(c, r, btn, knob, set, glo, held, finish) {
  const tab = r[HUD.ADVTAB], a = r[HUD.ADV];
  glo(1, false); c.keys = 1;
  if (a & 2) { set("jukebox", "jukebox:adv:keep-ask", true); btn(B.PLAY, "KEEP", 2); btn(B.REC, "LEAVE IT", 2); btn(B.HOME, "STAY"); return finish(c, r); }
  if (a & 16) { set("jukebox", "jukebox:adv:kit-ask", true); btn(B.PLAY, "LOAD IT", 2); btn(B.HOME, "KEEP THIS ONE", 2); return finish(c, r); }
  if (a & 4) { set("jukebox", "jukebox:adv:cards", true); btn(B.PLAY, "NEXT", 2); btn(B.HOME, "CLOSE"); return finish(c, r); }
  if (a & 32) { set("jukebox", "jukebox:adv:rhythm-ask", true); btn(B.PLAY, "SET IT", 2); btn(B.REC, "STRETCH IT", 2); btn(B.HOME, "LEAVE IT"); return finish(c, r); }
  const TAB = ["steps", "voice", "mix", "euclid", "more", "rhythms", "song", "bars", "chambers"];
  set("jukebox", "jukebox:adv:" + (TAB[tab] || tab));
  btn(B.PLAY, a & 8 ? "STOP" : "PLAY", 2);
  btn(B.REC, a & 1 ? "STOP RECORDING" : tab === 5 ? "LAY RHYTHM" : "RECORD", 2, "CLEAR BAR");
  btn(B.HOME, tab ? "BACK TO DISH" : "LEAVE", 1);
  if (!(a & 1)) {
    btn(B.EDIT, tab === 1 ? "BACK TO DISH" : "VOICE TABS", 1);
    btn(B.SEQ, tab === 7 ? "RHYTHMS" : tab >= 3 && tab <= 5 ? "BACK TO DISH" : "THE BARS", 1);
    btn(B.FX, tab === 8 ? "BACK TO DISH" : "CHAMBERS", 1);
    btn(B.SEL, tab === 6 ? "BACK TO DISH" : "SONG TAB", 1, "MUTE TRACKS");
  }
  if (tab === 0) {                                  // THE STEPS
    knob(E.ALGO, "TRACK", 2); knob(E.SELECT, held(B.SEL) ? "SNAP" : held(B.EDIT) ? "MICRO TIMING" : "STEP", 2);
    knob(E.PRESETS, "PITCH", 1);
    const kn = ["LENGTH", "LEVEL", "TONE", held(B.SEL) ? "REPEATS" : "CHANCE"];   // (adv_knob, line "what")
    for (let i = 0; i < 4; i++) knob(E.K1 + i, kn[i], 1);
    btn(B.OCTD, "FEWER BARS"); btn(B.OCTU, "MORE BARS");
  } else if (tab === 7) {                           // THE BARS
    btn(B.OCTD, "FEWER BARS"); btn(B.OCTU, "MORE BARS"); btn(B.EDIT, "OWN COPY", 1, "COPY ON");
  } else if (tab === 1) { btn(B.OCTD, "TRACK BACK"); btn(B.OCTU, "NEXT TRACK"); }
  else if (tab === 8) { knob(E.ALGO, "ROW", 2); knob(E.PRESETS, "VALUE", 2); knob(E.K1, "LEVEL"); btn(B.OCTD, "TRACK BACK"); btn(B.OCTU, "NEXT TRACK"); }
  else if (tab === 3 || tab === 4) { btn(B.OCTD, "VARIATION BACK"); btn(B.OCTU, "NEXT VARIATION"); }
  return finish(c, r);
}

// the machines (ac_mach.h mach_tick and each game's tick)
function machine(c, r, btn, knob, set, glo, upgrades, fxbtn, octave, finish) {
  const w = r[HUD.MACH], m = r[HUD.MST], st = m & 3, over = r[HUD.OVER], mm = w === 3, id = "machine:" + MACH_ID[w & 3];
  glo(1, !mm); upgrades(); fxbtn(); octave();
  const jukebox = () => { if (r[HUD.STORY] >= 4) knob(E.ALGO, "JUKEBOX SONG"); };
  if (mm && (m & 8)) {                              // a loaded machine's HOME page
    set("machine", id + ":help", true); btn(B.PLAY, "BACK", 2); btn(B.HOME, "BACK"); btn(B.REC, "LEAVE", 1);
    return finish(c, r);
  }
  if (st !== MS.PLAY) {
    set("machine", id + (st === MS.OVER ? ":over" : ":card"));
    if (over & 64) { btn(B.PLAY, "SKIP", 2); btn(B.REC, "SKIP"); return finish(c, r); }   // (the tickets coming out)
    btn(B.PLAY, "START", 2); btn(B.REC, "LEAVE", 2); btn(B.HOME, "HOW TO PLAY", m & 16 ? 2 : 1);
    if (w === 0) {                                  // CRYSTAL ROAD's card: the song, the mode; a key plays the tune
      knob(E.SELECT, "SONG", 2); knob(E.ALGO, "SONG"); knob(E.PRESETS, "SONG"); knob(E.K1, "DIFFICULTY", 2); c.keys = 1;
    } else {
      if (m & 32) knob(E.K1, "DIFFICULTY", 2);
      jukebox();
    }
    return finish(c, r);
  }
  set("machine", id + (m & 4 ? ":paused" : ":play"), !!(m & 4));
  if (m & 4) { btn(B.PLAY, "PLAY ON", 2); btn(B.REC, "LEAVE", 2); return finish(c, r); }   // REC's box
  btn(B.REC, "PAUSE", 1); c.keys = 1;
  if (w === 0) { c.keysBy = "road"; }               // CRYSTAL ROAD: the lanes; its knobs do nothing in play
  else if (w === 1) {                               // JUICE WORKS: the taps, the bays; SELECT stirs, ARP shakes, SEQ hushes
    for (let i = 0; i < 4; i++) knob(E.K1 + i, "TAP " + (i + 1), 2);
    knob(E.SELECT, "STIR THE TUNE"); btn(B.ARP, "SHAKE"); btn(B.SEQ, "", 1, "HUSH DRUMS"); jukebox();
  } else if (w === 2) {                             // NIGHT BLOOM: four rings on KNOB 1, SELECT, ALGORITHM, KNOB 2 (NB_ENC)
    knob(E.K1, "RING 1", 2); knob(E.SELECT, "RING 2", 2); knob(E.ALGO, "RING 3", 2); knob(E.K2, "RING 4", 2);
    btn(B.SEQ, "HUSH DRUMS"); btn(B.LFO, "", 1, "OPEN THE TUNE");
  } else {                                          // a loaded machine: every button and knob is its own (mm.h)
    btn(B.HOME, "HOW TO PLAY", 1); jukebox();
  }
  return finish(c, r);
}

// UNDERSONG (ac_duo.h duo_tick): OCT- and OCT+ are the emotes everywhere; ALGORITHM and EDIT are not the Arcave's here
function undersong(c, r, btn, knob, set, glo, fxbtn, finish) {
  const st = r[HUD.DUST], mis = r[HUD.DUMIS], du = r[HUD.DU], page = du & 3, id = "undersong:" + (DU_ID[mis] || mis);
  glo(1); fxbtn(); c.keys = 1;
  btn(B.OCTD, "HEY!"); btn(B.OCTU, "YAY!");
  switch (st) {
  case DUS.LOBBY: set("undersong", "undersong:waiting"); btn(B.REC, "LEAVE", 2); break;
  case DUS.MENU: set("undersong", "undersong:list"); knob(E.K1, "CHOOSE GAME", 2); btn(B.PLAY, "OPEN", 2); btn(B.REC, "LEAVE"); break;
  case DUS.CARD:
    if (page === 2) {                               // POTION CHOIR's lesson (ac_potlesson.h)
      set("undersong", id + ":lesson"); knob(E.K1, "CHOOSE ROCK", 2); btn(B.PLAY, "ON", 2); btn(B.REC, "BACK");
      break;
    }
    set("undersong", id + (page === 0 ? ":opening" : ":card"));
    if (page === 0) btn(B.PLAY, "SKIP", 2);
    else if (!(du & 64)) btn(B.PLAY, "READY", 2);
    btn(B.REC, "BACK", 1);
    if (mis === DM.ROAD && page) knob(E.K1, "SONG", 2);   // (TWIN ROAD, the story told: a knob is another song)
    break;
  case DUS.COUNT: case DUS.PLAY:
    set("undersong", id + (du & 32 ? ":paused" : ":play"), !!(du & 32));
    if (du & 32) { btn(B.PLAY, "PLAY ON", 2); btn(B.REC, "LEAVE", 2); break; }
    btn(B.REC, "PAUSE", 1);
    if (mis === DM.PIPE) knob(E.K1, "MOVE POTION", 2);
    else if (mis === DM.DRUM) knob(E.K1, "CUSHION", 2);
    else if (mis === DM.HUM) knob(E.K1, "SHAPE", 2);
    break;
  case DUS.RESULT: set("undersong", id + ":result"); btn(B.PLAY, "ON", 2); break;
  case DUS.FINALE: set("undersong", "undersong:finale"); btn(B.PLAY, "ON", 2); break;
  default: set("undersong", "undersong:someone-gone"); btn(B.PLAY, "ON", 2); btn(B.REC, "LEAVE"); break;
  }
  return finish(c, r);
}

// the music room (ac_hall.h room_tick, ac_room.h ri_tick / ri_playing, mix_tick / mix_playing, fw_tick, arr_tick,
// rq_tick, rsm_tick; ac_rhat.h, the Hat; ac_launch.h). FX, ALGORITHM, EDIT are the room's own here: never the Arcave's
function room(c, r, btn, knob, set, held, txt, s8, finish) {
  const focus = r[HUD.FOCUS], rm = r[HUD.RM], rm2 = r[HUD.RM2], inst = r[HUD.INST], over = r[HUD.OVER];
  const NAME = [txt(0), txt(1), txt(2), txt(3)];
  const short = ["ROOTS", "GEODE", "RACK", "SEAM"];  // (the pool's own short names, mix_knobs_draw)
  const glo = () => btn(B.GLO, "SETTINGS", 1, "QUICK MIX");
  const home = (tap = "ALL FOUR") => btn(B.HOME, tap, 1, "HOW TO PLAY");   // (held: the Hat, ac_rhat.h)
  const save = () => btn(B.SAVE, "SAVE ROOM");
  if (rm & 4) {                                     // the room's settings
    set("settings", "room:settings", true);
    btn(B.GLO, "CLOSE", 2); btn(B.HOME, "CLOSE"); btn(B.PLAY, "CHANGE", 2); btn(B.OCTU, "NEXT VALUE"); btn(B.OCTD, "VALUE BACK");
    knob(E.ALGO, "MOVE", 2); knob(E.SELECT, "MOVE"); knob(E.K1, "MOVE"); knob(E.PRESETS, "CHANGE", 2); knob(E.K2, "CHANGE");
    return finish(c, r);
  }
  if (rm & 16) {                                    // the Hat talking (ac_rhat.h): only PLAY and REC act; in his list SELECT and the knobs move
    if (rm & 32) { set("lesson", "room:hat-list", true); knob(E.SELECT, "MOVE", 2); knob(E.K1, "MOVE"); btn(B.PLAY, "PICK", 2); btn(B.REC, "THAT'S ALL"); }
    else { set("lesson", "room:hat", true); btn(B.PLAY, "ON", 2); btn(B.REC, "NO / BACK"); btn(B.OCTD, "PAGE BACK"); btn(B.OCTU, "ON"); }   /* (R3: OCT- a page back, OCT+ on) */
    return finish(c, r);
  }
  if (rm & 8) {                                     // the quick mix: GLO held
    set("room", "room:quick-mix");
    btn(B.GLO, "QUICK MIX", 2); btn(B.PLAY, "STOP / START", 2);
    for (let i = 0; i < 4; i++) knob(E.K1 + i, NAME[i] || short[i], 2);
    for (let i = 0; i < 5; i++) btn(RH_BTN[i], RH_WHO[i] === RI_MIX ? "THE POOL" : NAME[RH_WHO[i]]);
    c.keys = 2;
    return finish(c, r);
  }
  glo();
  if (over & 32) { set("pool", "room:pool:keep-ask", true); btn(B.PLAY, "YES, KEEP", 2); btn(B.SAVE, "YES, KEEP"); btn(B.HOME, "NO", 2); btn(B.REC, "NO"); return finish(c, r); }
  if (rm2 & 8 && focus !== RI_WALK) { set("instrument", "room:watching"); btn(B.HOME, focus === RI_MIX ? "THE ROOM" : "ALL FOUR", 2); return finish(c, r); }
  if (rm2 & 1) {                                    // ALL FOUR, the four-way view
    const sel = r[HUD.FWSEL] % 5, who = RH_WHO[sel];
    if (rm2 & 4) {                                  // THE SLAB EDITOR (lch_ed_tick)
      set("room", "room:all-four:slab", true);
      knob(E.K1, "START", 2); knob(E.K2, "END", 2); knob(E.K3, "SLIDE", 2); knob(E.K4, "VARIANCE", 2);
      knob(E.ALGO, "SHIFT"); knob(E.PRESETS, "SCALE"); knob(E.SELECT, "HIT");
      btn(B.PLAY, "DROP HIT", 1); btn(B.EDIT, "SPEED"); btn(B.OCTD, "UNDO"); btn(B.OCTU, "REDO"); btn(B.REC, "", 1, "CLEAR SLOT"); btn(B.HOME, "DONE", 2);
      return finish(c, r);
    }
    set("room", "room:all-four:" + (who === RI_MIX ? "pool" : short[who].toLowerCase()));
    if (who === RI_MIX) pool(c, r, btn, knob, held, NAME, short, false);   // (the chosen one, as with it open)
    else playing(c, r, btn, knob, held, txt, s8, false);
    knob(E.SELECT, held(B.SEL) ? "SCALE" : who === RI_MIX ? "CHOOSE" : held(B.ARP) && txt(12) ? txt(12) : held(B.LFO) ? "HOW SLOW" : "CHOOSE", 2);   // (SELECT is the frame's here, never the chosen one's; F1: with SEL held on a box, the scale)
    btn(B.PLAY, "STOP / START", 2, "OPEN"); btn(B.HOME, "THE POOL", 1, "HOW IT WORKS"); save();
    if (rm2 & 2) {                                  // THE LAUNCHER: the bottom row its slots, REC keeps
      btn(B.REC, rm2 & 32 ? "KEEP: NEXT" : "KEEP", 1, "RECORD");
      if (rm2 & 32) knob(E.PRESETS, "BARS");
      btn(B.EDIT, rm2 & 64 ? "KEYS: SLOTS" : "KEYS: PLAY", 1);   // (EDIT: what the keys are)
      if (!(rm2 & 64)) c.keys = 2;
    }
    return finish(c, r);
  }
  if (focus === RI_WALK) {                          // the floor: Rock rolls and hops, each station's button takes him there
    const near = r[HUD.RNEAR];
    set("room", "room:floor" + (near ? ":near:" + near : ""));
    knob(E.PRESETS, "ROLL", 2); c.keys = 1;
    for (let i = 0; i < 5; i++) btn(RH_BTN[i], RH_WHO[i] === RI_MIX ? "THE POOL" : NAME[RH_WHO[i]], 1, RH_BTN[i] === B.SEL ? "SCALES" : "");
    if (held(B.SEL)) { knob(E.SELECT, "SCALE", 2); knob(E.K1, "ROOT", 2); }
    if (near >= 1 && near <= 5) btn(B.PLAY, "OPEN", 2);
    else if (near === 6) btn(B.PLAY, "GO OUT", 2);
    home(); save();
    return finish(c, r);
  }
  if (focus === RI_MIX) {                           // THE POOL
    if (rm & 128) {                                 // THE STEPPING STONES (arr_tick; docs/ARRANGE.md)
      set("pool", "room:pool:stepping-stones");
      const lift = rm2 & 16;
      knob(E.SELECT, "ALONG THE PATH", 2); knob(E.ALGO, "CHANNEL", 2); if (!lift) knob(E.PRESETS, "STONE'S BAR", 2);
      btn(B.PLAY, lift ? "SET DOWN" : "LIFT", 2); btn(B.SEQ, "PLAY / REST", 2); btn(B.HOME, "THE ROOM", 1);
      if (!lift) { btn(B.EDIT, "COPY ON"); btn(B.OCTD, "SHORTER"); btn(B.OCTU, "LONGER"); btn(B.ARP, "JUMP / GLIDE"); }
      btn(B.REC, "", 1, "CLEAR PATH"); save(); c.keys = 2;
      return finish(c, r);
    }
    if (rm & 64) {                                  // the pool's menu
      set("pool", "room:pool:menu", true);
      knob(E.SELECT, "ROW", 2); for (let i = 0; i < 4; i++) knob(E.K1 + i, "VALUE", i ? 1 : 2);
      knob(E.ALGO, "TEMPO"); btn(B.PLAY, "OK", 1); btn(B.EDIT, "CLOSE MENU", 2); home("THE ROOM"); save();
      return finish(c, r);
    }
    set("pool", "room:pool");
    btn(B.EDIT, "MENU", 1); home("THE ROOM"); save();   // (2026-12-15: ALL FOUR, THE POOL, the room)
    pool(c, r, btn, knob, held, NAME, short, true);
    return finish(c, r);
  }
  // an instrument
  const id = "room:instrument:" + (short[focus] || focus).toString().toLowerCase();
  if (rm & 2) {                                     // its scatter menu
    set("instrument", id + ":scatter", true);
    knob(E.ALGO, "ROW", 2); knob(E.SELECT, "ROW"); knob(E.K1, "VALUE", 2);
    btn(B.PLAY, "SCATTER", 2); btn(B.ARP, "CLOSE"); btn(B.EDIT, "CLOSE"); c.keys = 2;
    return finish(c, r);
  }
  home(); save();
  c.oct = s8(HUD.RIOCT);
  btn(B.OCTD, "OCTAVE DOWN"); btn(B.OCTU, "OCTAVE UP");
  if (rm & 1) {                                     // EDIT: its parts
    set("instrument", id + ":edit");
    knob(E.SELECT, "PART IN HAND", 2); knob(E.K1, "WHAT", 2); knob(E.K2, "SIZE", 2); knob(E.K3, "NOTE", 2); knob(E.K4, "QUALITY", 2);
    knob(E.ALGO, "LAYOUT"); btn(B.PLAY, "STOP / START"); btn(B.ARP, "SCATTER MENU"); btn(B.EDIT, "CLOSE EDIT", 2);
    c.keys = 1;
    return finish(c, r);
  }
  set("instrument", id);
  btn(B.EDIT, "EDIT PARTS", 1);
  playing(c, r, btn, knob, held, txt, s8, true);
  return finish(c, r);
}
// an instrument played (ri_playing): what the knobs are depends on what is held (ri_strip)
function playing(c, r, btn, knob, held, txt, s8, open) {
  const kn = [txt(4), txt(5), txt(6), txt(7)], sq = [txt(8), txt(9), txt(10), txt(11)], seln = txt(12), seqn = txt(13);
  btn(B.PLAY, "STOP / START", open ? 2 : 1);
  btn(B.SEL, "", 1, "SCALES");
  btn(B.LFO, "SWINGS", 1, "SWING KNOBS"); btn(B.ENV, "", 1, "SHAPE KNOBS"); btn(B.FX, "MUTE", 1, "FX KNOBS");
  btn(B.SEQ, seqn || "SEQ", 1, "SEQ KNOBS"); btn(B.ARP, "TENDS ITSELF", 1, "ARP KNOBS");
  c.keys = 1;
  let names = kn, extra = true;
  if (held(B.LFO)) { names = kn; knob(E.SELECT, "HOW SLOW", 2); extra = false; }
  else if (held(B.ENV)) { names = ["ATTACK", "LENGTH", "BEND", "BRIGHT"]; extra = false; }
  else if (held(B.FX)) { names = ["ECHO", "REVERB", "DRIVE", "WATER"]; extra = false; }   // (F1: KNOB 4 the send into THE WATER)
  else if (held(B.SEQ)) { names = sq; extra = false; }
  else if (held(B.ARP)) { names = ["HOW", "EVERY", "AMOUNT", "HOME"]; if (seln) knob(E.SELECT, seln, 2); extra = false; }   // (SELECT with ARP held: its own law)
  else if (held(B.SEL)) { names = ["ROOT", "", "", ""]; knob(E.SELECT, "SCALE", 2); extra = false; }
  for (let i = 0; i < 4; i++) if (names[i]) knob(E.K1 + i, names[i], 2);
  if (extra) { if (open) knob(E.SELECT, "INSTRUMENTS", 1); knob(E.PRESETS, "PRESET", 1); knob(E.ALGO, "LAYOUT", 1); }
}
// the pool played (mix_playing): KNOB 1-4 the four levels; held buttons give them other work (mix_knobs_draw)
function pool(c, r, btn, knob, held, NAME, short, open) {
  btn(B.PLAY, "STOP / START", open ? 2 : 1);
  btn(B.LFO, "THE CURRENT", 1, "CURRENT KNOBS"); btn(B.ARP, "DIVES", 1, "DIVE KNOBS"); btn(B.FX, "", 1, "WATER KNOBS");
  btn(B.ENV, "", 1, "TONE KNOBS"); btn(B.SEL, "", 1, "SCALES"); if (open) btn(B.SEQ, "ARRANGE", 1);
  btn(B.OCTD, "ALL DOWN"); btn(B.OCTU, "ALL UP");
  c.keys = 2;                                       // (four keys a stone: mute, solo, stop, live)
  knob(E.ALGO, "TEMPO", 1);
  if (held(B.LFO)) { knob(E.K1, "HOW FAR", 2); knob(E.K2, "HOW SLOW", 2); }
  else if (held(B.ARP)) { knob(E.K1, "HOW OFTEN", 2); knob(E.K2, "AT ONCE", 2); }
  else if (held(B.FX)) { knob(E.K1, "ECHO TIME", 2); knob(E.K2, "ECHO LASTS", 2); knob(E.K3, "THE WATER", 2); }
  else if (held(B.ENV)) { for (let i = 0; i < 4; i++) knob(E.K1 + i, short[i] + " TONE", 2); }
  else if (held(B.SEL)) { knob(E.K1, "ROOT", 2); knob(E.SELECT, "SCALE", 2); }
  else {
    for (let i = 0; i < 4; i++) knob(E.K1 + i, short[i], 2);
    knob(E.SELECT, "STONE IN HAND", 1); knob(E.PRESETS, "LEFT / RIGHT", 1);
  }
}

// the tips (web_host.c hud_tips): what the picture names now, read there from the game's own state with the draw
// code's own conditions. A tipped control is always in the context and offered (prio 2)
const tipB = (r, id) => ((r[HUD.TIPB_LO] | (r[HUD.TIPB_HI] & 0x3F) << 8) >> id & 1) === 1;
const tipK = (r, id) => (r[HUD.TIPK] >> id & 1) === 1;
// the opening (Ben, 2026-12-02: "timed with the firmware's on screen tips"): from the title to the cave's mouth, and
// the controls' lesson, nothing is offered that the picture is not asking for
const OPENING = (c) => c.scene === "title" || c.scene === "course" || c.id === "lesson:course";

// last: FX held takes every knob (fx_input clears them for everyone else); the tips; what the picture has places for;
// the layout
function finish(c, r) {
  if (c.fx.can && c.fx.held) {
    c.knobs = {};
    const k = (id, does) => { c.knobs[id] = { does, prio: 2 }; };
    k(E.PRESETS, "EFFECT"); k(E.SELECT, "HOW OFTEN"); k(E.K1, "STRENGTH"); k(E.K2, fit(c.fx.q2Name)); k(E.K3, fit(c.fx.q1Name));
    k(E.K4, "VOLUME"); k(E.ALGO, "GLITCH");
  }
  const bt = r[HUD.BTN_LO] | r[HUD.BTN_HI] << 8, dr = r[HUD.DRAWN];
  for (const id in c.buttons) { c.buttons[id].drawn = (bt >> id & 1) === 1; c.buttons[id].tip = false; }
  for (const id in c.knobs) c.knobs[id].tip = false;
  const open = OPENING(c);
  if (open) {                                       // (the opening: offered only while asked for)
    for (const id in c.buttons) if (c.buttons[id].prio > 1 && !(+id === B.FX && c.fx.latched)) c.buttons[id].prio = 1;   // (a latched
                                                    // effect is the player's own doing: its way off stays offered)
    for (const id in c.knobs) if (c.knobs[id].prio > 1) c.knobs[id].prio = 1;
  }
  for (let id = 0; id < 14; id++) if (tipB(r, id)) {
    if (!c.buttons[id]) c.buttons[id] = { does: BTN_NAMES[id], hold: "", prio: 2, drawn: (bt >> id & 1) === 1 };   // (a safety: the
    c.buttons[id].tip = true; c.buttons[id].prio = 2;                                                            // tables name them all)
  }
  for (let id = 0; id < 7; id++) if (tipK(r, id)) {
    if (!c.knobs[id]) c.knobs[id] = { does: ENC_NAMES[id], prio: 2 };
    c.knobs[id].tip = true; c.knobs[id].prio = 2;
  }
  c.keysTip = (r[HUD.TIPB_HI] & 0x80) !== 0;
  c.keysDrawn = (dr & (1 | 2 | 8)) !== 0;
  if (!c.keysBy) c.keysBy = dr & 1 ? "keys" : dr & 2 ? "road" : dr & 8 ? "geode" : dr & 4 && c.keys === 1 ? "air" : "";
  if (!c.keys) { c.keysDrawn = false; c.keysBy = ""; }
  c.layout = layoutFor(c);
  return c;
}

// ---- the layouts (round 2, Ben: "each part of the game could have a different HUD layout ... a specific number of
// knobs between 1-7 is on the left and a different set can be on the right, with important buttons or keyboard keys
// underneath where it makes sense"). One per part of the game; the sides as with KNOBS: LEFT (Ben's default: knobs left,
// buttons and keyboard right; the HUD mirrors them for KNOBS: RIGHT). A list names where each control lives, in order
// top to bottom; only those the context says do something here are kept, so one layout serves several screens. A
// tipped control the layout does not name is given a home: a knob on the side with knobs (else the left), a button on
// the side with buttons (else the right). Every other control stays reachable from ALL KNOBS and MORE.
// Where the picture shows where a control is (the lesson's drawn FM-1, the lamp's arrow), that
// side wins; otherwise the FM-1's own: SELECT, PRESETS, ALGORITHM and OCT at its left, KNOB 1-4 and the buttons at its right.
export const LAYOUTS = {
  // the title and the wide shot (the title has no language tip since 2026-12-13): OCT- at the left, OCT+ at the right; PLAY is
  // the FM-1's right hand
  // (H10) OCT- and OCT+ side by side at the foot, level with the drawn line; PLAY above OCT+ (null: a cell left empty)
  title: { L: { knobs: [], under: "buttons", buttons: [B.OCTD] }, R: { knobs: [], under: "buttons", buttons: [B.OCTU, null, B.PLAY] } },
  // the course and its controls lesson: the lesson draws the left hand turning PRESETS and the right thumb on the keys
  // (roll with one hand, jump with the other); PLAY (into the cave) and HOME (the lesson) over the keys
  "roll-keys": { L: { knobs: [E.PRESETS], under: "none", buttons: [] }, R: { knobs: [], under: "keys", buttons: [B.PLAY, B.HOME], keep: [B.PLAY] } },
  // the cave, the well, the music room's floor: roll with the left thumb (PRESETS; ALGORITHM, the jukebox's song, under
  // it), the right thumb on PLAY (the prompts), GLO, FX, EDIT; the air over Rock is the jump
  roll: { L: { knobs: [E.PRESETS, E.ALGO], under: "none", buttons: [] },
          R: { knobs: [], under: "buttons", buttons: [B.PLAY, B.GLO, B.FX, B.EDIT, B.HOME, B.SAVE, B.REC], keep: [B.PLAY] } },
  // a card before (or after) a game, a lesson's foot, a list to choose from: the song or the choice by the left knobs
  // (CRYSTAL ROAD's ALGO KNOB: CHOOSE SONG), the mode by KNOB 1 at the right (KNOB 1: DIFFICULTY), PLAY / HOME / REC
  // under it, as the card's lines read top to bottom
  card: { L: { knobs: [E.ALGO, E.SELECT, E.PRESETS], under: "none", buttons: [] },
          R: { knobs: [E.K1], under: "buttons", buttons: [B.PLAY, B.HOME, B.REC, B.GLO, B.EDIT], keep: [B.PLAY] } },
  // menus, sheets, questions: ALGORITHM moves and PRESETS changes (both at the FM-1's left); OK, close and the answers at
  // the right
  menu: { L: { knobs: [E.ALGO, E.SELECT, E.PRESETS, E.K1, E.K2, E.K3, E.K4], under: "none", buttons: [] },
          R: { knobs: [], under: "buttons", buttons: [B.PLAY, B.GLO, B.HOME, B.REC, B.OCTD, B.OCTU, B.EDIT, B.SAVE, B.FX], keep: [B.PLAY] } },
  // the jukebox's lamp: TURN 4 KNOBS ON RIGHT (its own arrow), the little FM-1's KNOB 1-4: the four rings at the right;
  // HOME (the hint) and REC at the left
  rings: { L: { knobs: [], under: "buttons", buttons: [B.HOME, B.REC], keep: [B.HOME] }, R: { knobs: [E.K1, E.K2, E.K3, E.K4], under: "none", buttons: [] } },
  // the jukebox's dish: KNOB 1-4 (the song's effects or the sound's qualities) at the right, as the FM-1 has them;
  // SOUND, VOLUME and SELECT's page at the left over REC, PLAY, EDIT and OCT (REC with one hand, the keys with the
  // other). The picture draws the dish's own row of keys (BRUSH YOUR HAND ALONG THE KEYS): no keyboard half comes with it
  dish: { L: { knobs: [E.ALGO, E.PRESETS, E.SELECT], under: "buttons", buttons: [B.REC, B.PLAY, B.EDIT, B.OCTD, B.OCTU, B.HOME], keep: [B.REC, B.PLAY] },
          R: { knobs: [E.K1, E.K2, E.K3, E.K4], under: "none", buttons: [] } },
  // the music room's instruments, the pool, ALL FOUR, the quick mix, the advanced dish: seven knobs split as on the FM-1
  // (SELECT, ALGORITHM, PRESETS left; KNOB 1-4 right), the buttons that give the knobs other work (SEL ENV LFO FX SEQ
  // ARP, GLO's quick mix) held by the left thumb while the right turns KNOB 1-4; the keys are drawn there
  split: { L: { knobs: [E.SELECT, E.ALGO, E.PRESETS], under: "buttons",
                buttons: [B.PLAY, B.SEL, B.ENV, B.LFO, B.FX, B.SEQ, B.ARP, B.EDIT, B.HOME, B.REC, B.GLO, B.OCTD, B.OCTU, B.SAVE], keep: [B.PLAY] },
           R: { knobs: [E.K1, E.K2, E.K3, E.K4], under: "none", buttons: [] } },
  // FX held (the deck), anywhere: its seven controls at the left, FX under the right thumb (held with one hand, set with
  // the other)
  fx: { L: { knobs: [E.PRESETS, E.SELECT, E.K1, E.K2, E.K3, E.K4, E.ALGO], under: "none", buttons: [] },
        R: { knobs: [], under: "buttons", buttons: [B.FX] } },
  // JUICE WORKS: KNOB 1-4 the four taps at the left, the keys under the taps (a glass, then served) at the right
  "play-keys": { L: { knobs: [E.K1, E.K2, E.K3, E.K4, E.SELECT], under: "none", buttons: [] },
                 R: { knobs: [], under: "keys", buttons: [B.REC, B.ARP, B.SEQ], keep: [B.REC] } },
  // a game in play whose keys are drawn (CRYSTAL ROAD's lanes, NIGHT BLOOM's rings, UNDERSONG): its knobs at the left,
  // REC (pause) and its own buttons at the right
  play: { L: { knobs: [E.K1, E.SELECT, E.ALGO, E.K2, E.PRESETS, E.K3, E.K4], under: "none", buttons: [] },
          R: { knobs: [], under: "buttons", buttons: [B.REC, B.SEQ, B.LFO, B.ARP, B.HOME, B.OCTD, B.OCTU], keep: [B.REC] } },
  // anything else: the contract's default (what the context offers: knobs left, buttons right)
  quiet: { L: { knobs: "offer", under: "none", buttons: [] }, R: { knobs: [], under: "buttons", buttons: "offer" } },
};
const KNOB_PREF = [E.PRESETS, E.SELECT, E.ALGO, E.K1, E.K2, E.K3, E.K4];
const BTN_PREF = [B.PLAY, B.GLO, B.HOME, B.FX, B.EDIT, B.REC, B.SEL, B.ENV, B.LFO, B.SEQ, B.ARP, B.SAVE, B.OCTD, B.OCTU];
// which layout a context has (by its scene and id)
export function layoutName(c) {
  const id = c.id || "", sc = c.scene;
  if (c.fx && c.fx.can && c.fx.held) return "fx";
  if (sc === "title") return "title";
  if (sc === "course" || id === "lesson:course") return "roll-keys";
  if (sc === "settings" || c.modal && /(keep-ask|kit-ask|rhythm-ask|adv:cards|glo-count|teleport|languages-card|fm1:remote|:paused|:scatter|pool:menu|sheet:|profile:|how-it-works|room:lesson|hat-talks)/.test(id)) return id.endsWith(":hat-talks") ? "roll" : "menu";
  if (sc === "cave" || id.startsWith("room:floor")) return "roll";
  if (id.startsWith("lesson:machine") || id === "jukebox:cards" || id === "jukebox:lamp:hint") return "card";
  if (id.startsWith("jukebox:lamp")) return "rings";
  if (id === "jukebox:stir" || id === "jukebox:welcome" || id.startsWith("jukebox:dish")) return "dish";
  if (id.startsWith("jukebox:adv") || sc === "instrument" || sc === "pool" || id.startsWith("room:")) return "split";
  if (sc === "machine") return /:(card|over|help)$/.test(id) ? "card" : id === "machine:juice:play" ? "play-keys" : "play";
  if (sc === "undersong") return /:play$/.test(id) ? "play" : "card";
  if (sc === "profile") return "menu";
  return "quiet";
}
export function layoutFor(c) {
  const name = layoutName(c), T = LAYOUTS[name];
  const offerK = () => KNOB_PREF.filter((id) => c.knobs[id] && c.knobs[id].prio >= 2);
  const offerB = () => BTN_PREF.filter((id) => c.buttons[id] && c.buttons[id].prio >= 2 && !c.buttons[id].drawn);
  // (H10) slots: the layout's buttons in its own order, as the HUD's cells (filled from the foot up, the first at the
  // outer edge). A button a screen does not have takes no cell, except those the layout keeps (`keep`: PLAY's cell, the
  // one the prompts come and go in) and a deliberate gap (null): so a chip shown at rest (FX latched, a tip) never moves
  // when a prompt comes and goes beside it
  const side = (s) => {
    const list = s.buttons === "offer" ? offerB() : s.buttons;
    return {
      knobs: (s.knobs === "offer" ? offerK() : s.knobs).filter((id) => c.knobs[id]),
      under: s.under === "keys" && !c.keys ? "none" : s.under,        // (keys only where they do something)
      buttons: list.filter((id) => id !== null && c.buttons[id]),
      slots: list.filter((id) => id === null || c.buttons[id] || (s.keep || []).includes(id)).map((id) => (id !== null && c.buttons[id] ? id : null)),
    };
  };
  const L = side(T.L), R = side(T.R);
  // a tipped control the layout does not name: a home on the side that has its kind
  for (const id of KNOB_PREF) if (c.knobs[id] && c.knobs[id].tip && !L.knobs.includes(id) && !R.knobs.includes(id))
    (R.knobs.length && !L.knobs.length ? R : L).knobs.push(id);
  for (const id of BTN_PREF) if (c.buttons[id] && c.buttons[id].tip && !L.buttons.includes(id) && !R.buttons.includes(id)) {
    const s = R.under === "buttons" || (R.buttons.length && L.under !== "buttons") || !L.buttons.length && L.under !== "buttons" ? R : L;
    s.buttons.push(id); s.slots.push(id);
  }
  for (const S of [L, R]) while (S.slots.length && S.slots[S.slots.length - 1] === null) S.slots.pop();
  return { name, left: L, right: R };
}
