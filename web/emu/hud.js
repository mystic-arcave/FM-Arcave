// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD (touch-hud-prompts.md, H1; round 2: H9): what a finger needs in FULL SCREEN on a touch device that the
// picture does not draw. The picture fills the window; the HUD lives in the two side areas, over the scenery, never over
// the FM-1's own 240 middle columns unless the player opens something.
//   Layouts (round 2). Every part of the game has a layout (ctx.layout, from hud_ctx.js; with none, the default): which
//     knobs sit on the left and which on the right, and what sits under them on each side: buttons, a half of the
//     keyboard, or nothing. Each control has ONE home in a layout, worked out from the layout alone, so a control never
//     moves while it shows and a later one never pushes it. Default (Ben): knobs left, buttons right. KNOBS: LEFT / RIGHT
//     mirrors every layout. The side with the buttons also has OCT, MORE (all fourteen) and the tools (the keyboard, the
//     HUD's settings, EXIT FULL SCREEN); the other side has ALL KNOBS; the FX deck takes the side across from FX's chip.
//   At rest: a slim tab at the middle of each edge, and only the controls that are called, each at its home:
//     a TIP (the game is showing a tip that names it: ctx.buttons[id].tip, ctx.knobs[id].tip; the keyboard's half for
//       ctx.keysTip) comes at once and stays until the game no longer asks (the tip is gone or the screen changed) or the
//       player swipes it away toward its edge (then it stays away for that tip);
//     a button whose light breathes, when the game's context offers it (prio 2; with no context, any); a locked or kept
//       one (FX latched); and at HUD: AUTO the buttons the screen offers (prio 2) for 4 s on entering it and a light
//       come on (round 1's quiet behaviour). The context decides what is offered: in the opening it offers nothing
//       but what its tips ask for (H8).
//   Rails: a tap on a tab, or a drag in from the edge, opens that side: its panel comes up behind the controls already
//     at their homes, and the rest of that side shows round them. A rail closes 4 s after its last touch (never while a
//     finger is on it), at a tap on its handle, or dragged back to the edge.
//   Held: a chip is held as long as the finger is on it; dragged toward the middle and let go it stays held (HELD), a tap
//     lets it go. A called chip at rest waits 90 ms before it presses, so a flick toward the edge can send it away
//     without pressing it.
//   Opacity: the whole HUD at the player's OPACITY (10-100 %, default 75 %); the settings sheet and the hints are not dimmed.
//   An upright window: no rails, the buttons and knobs laid out under the square picture.
// mountHud(host, api) -> hud; the contract is in touch-hud-prompts.md ("The contract between the modules", "Contract
// additions" of round 2).
export const BTN_LABEL = ["OCT -", "OCT +", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"];
export const ENC_LABEL = ["SELECT", "ALGORITHM", "KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4", "PRESETS"];
const BTN_ORDER = [7, 8, 2, 6, 12, 13, 3, 4, 5, 9, 10, 11];   // (the "here" list, prio being equal)
const ENC_ORDER = [2, 3, 4, 5, 0, 1, 6];
const MORE_GRID = [[0, 1], [2, 3, 4], [5, 6, 7], [8, 9, 10], [11, 12, 13]];   // (all fourteen, as the FM-1 has them)
const PREF_KEY = "fm-arcave-hud";
const PREF_DEFAULT = { level: "auto", hints: "on", keyboard: "offered", knobs: "left", size: "m", opacity: 75 };
export const OPACITY = { min: 10, max: 100, step: 5, def: 75 };
const CLOSE_MS = 4000, ENTRY_MS = 4000, LIT_MS = 4000, LOCK_PX = 36, EDGE_PX = 18, DETENT = 9, DEFER_MS = 90, SWIPE_PX = 28;

// The context with no game's context yet (hud_ctx.js describe() replaces this whenever a frame brings `hud`): we know
// nothing of the screen, so the rail offers the buttons most screens use and every knob, none of them "offered".
export function describeFallback() {
  const buttons = {}, knobs = {};
  for (const id of [7, 8, 2, 6, 12, 13, 0, 1]) buttons[id] = { does: "", hold: "", prio: 1 };
  for (const id of ENC_ORDER) knobs[id] = { does: "", prio: 1 };
  return { scene: "other", id: "fallback", fallback: true, modal: false, buttons, knobs, keys: 1, keysDrawn: false, oct: null, fx: null };
}

// what a context offers: its buttons (not OCT, which has its own row) and knobs, offered first, then in the FM-1's order
// (buttons: those the picture does not draw before those it does - a rail that cannot hold them all keeps the ones a
// finger can get nowhere else, H7)
export function hereButtons(c) {
  const list = [];
  for (const k in c?.buttons || {}) { const id = +k; if (id > 1 && id < 14 && c.buttons[k] && (c.buttons[k].prio || 0) > 0) list.push(id); }
  const p = (id) => c.buttons[id].prio || 0, d = (id) => (c.buttons[id].drawn ? 1 : 0);
  return list.sort((a, b) => p(b) - p(a) || d(a) - d(b) || BTN_ORDER.indexOf(a) - BTN_ORDER.indexOf(b));
}
export function hereKnobs(c) {
  const list = [];
  for (const k in c?.knobs || {}) { const id = +k; if (id >= 0 && id < 7 && (c.knobs[k]?.prio || 0) > 0) list.push(id); }
  const p = (id) => c.knobs[id].prio || 0;
  return list.sort((a, b) => p(b) - p(a) || ENC_ORDER.indexOf(a) - ENC_ORDER.indexOf(b));
}
const allSeven = (first) => first.concat(ENC_ORDER.filter((id) => !first.includes(id)));

// The layout a context asks for, mirrored for KNOBS: RIGHT, with each control given one home, and the sides' jobs:
// b the buttons' side (OCT, MORE, the tools), k the other (ALL KNOBS). With no ctx.layout: the default (the contract):
// left { knobs: what ctx offers, under: "none" }, right { knobs: [], under: "buttons", buttons: what ctx offers }.
export function resolveLayout(c, knobsRight) {
  const L = c && c.layout, ok = !!(L && typeof L === "object" && L.left && L.right);
  const ints = (a, n) => { const out = []; for (const v of Array.isArray(a) ? a : []) { const x = +v; if (Number.isInteger(x) && x >= 0 && x < n && !out.includes(x)) out.push(x); } return out; };
  // (H10) slots: the buttons' cells in the layout's order, null an empty cell (hud_ctx.js layoutFor); with none, the list
  const cells = (a, n) => { const out = []; for (const v of Array.isArray(a) ? a : []) { if (v === null) { out.push(null); continue; } const x = +v; if (Number.isInteger(x) && x >= 0 && x < n && !out.includes(x)) out.push(x); } return out; };
  const norm = (x) => { const buttons = ints(x.buttons, 14); return { knobs: ints(x.knobs, 7), under: ["buttons", "keys", "none"].includes(x.under) ? x.under : "none", buttons, slots: Array.isArray(x.slots) ? cells(x.slots, 14).filter((id) => id === null || buttons.includes(id)) : buttons.slice() }; };
  let left, right;
  if (ok) { left = norm(L.left); right = norm(L.right); }
  else {
    const here = hereKnobs(c), knobs = !here.length || c?.fallback || here.length >= 7 ? allSeven(here) : here;
    left = { knobs, under: "none", buttons: [], slots: [] };
    right = { knobs: [], under: "buttons", buttons: hereButtons(c) };
    right.slots = right.buttons.slice();
  }
  // (one home each: a control named on both sides lives on the left, as the layout reads)
  right.knobs = right.knobs.filter((k) => !left.knobs.includes(k));
  right.buttons = right.buttons.filter((k) => !left.buttons.includes(k));
  right.slots = right.slots.filter((k) => k === null || !left.buttons.includes(k));
  const [l, r] = knobsRight ? [right, left] : [left, right];
  // OCT- and OCT+ are one row (the octave between them): on the side that names either, else on the buttons' side.
  // A layout that puts them on two sides (the title draws "<- OCT-" at the left and "OCT+ ->" at the right) has them
  // as two chips, each on its side
  const split = l.buttons.includes(0) !== l.buttons.includes(1) && r.buttons.includes(0) !== r.buttons.includes(1) && (l.buttons.includes(0) || l.buttons.includes(1));
  const octIn = l.buttons.some((id) => id < 2) ? "l" : r.buttons.some((id) => id < 2) ? "r" : null;
  if (!split) for (const s of [l, r]) { s.buttons = s.buttons.filter((id) => id > 1); s.slots = s.slots.filter((id) => id === null || id > 1); }
  // (H10) OCT- and OCT+ apart are a direction (the title's "<- OCT-" and "OCT+ ->"): KNOBS: RIGHT mirrors the sides, but
  // OCT- stays at the left and OCT+ at the right, each where the picture's arrow points
  if (split && knobsRight) for (const s of [l, r]) for (const k of ["buttons", "slots"]) s[k] = s[k].map((id) => (id === 0 ? 1 : id === 1 ? 0 : id));
  for (const s of [l, r]) while (s.slots.length && s.slots[s.slots.length - 1] === null) s.slots.pop();
  const ub = (s) => s.under === "buttons";
  let b;
  if (ub(l) !== ub(r)) b = ub(l) ? "l" : "r";
  else if (l.buttons.length !== r.buttons.length) b = l.buttons.length > r.buttons.length ? "l" : "r";
  else if (l.knobs.length !== r.knobs.length) b = l.knobs.length < r.knobs.length ? "l" : "r";
  else b = knobsRight ? "l" : "r";
  return { l, r, b, k: b === "l" ? "r" : "l", oct: split ? null : octIn || b, octSplit: split, name: ok ? String(L.name || "layout") : "default", explicit: ok };
}

const ICON = {
  sliders: '<path d="M4 7h9M17 7h3M4 17h3M11 17h9"/><circle cx="15" cy="7" r="2.2"/><circle cx="9" cy="17" r="2.2"/>',
  exit: '<path d="M9 4v5H4M15 4v5h5M9 20v-5H4M15 20v-5h5"/>',
  close: '<path d="M6 6l12 12M18 6L6 18"/>',
};
const svgIcon = (body) => `<svg viewBox="0 0 24 24" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">${body}</svg>`;
const div = (cls, parent, html) => { const e = document.createElement("div"); if (cls) e.className = cls; if (html !== undefined) e.innerHTML = html; if (parent) parent.appendChild(e); return e; };
const SIDES = ["l", "r"];

export function mountHud(host, api) {
  const root = div("hud", host);
  root.setAttribute("aria-label", "Controls");
  const ev = {};
  const emit = (name, v) => { for (const fn of ev[name] || []) { try { fn(v); } catch (e) { console.error(e); } } };
  const state = { active: false, leds: [0, 0, 0, 0], places: [], ctx: null, level: "auto" };

  // ---- the player's choices, kept in the browser
  let prefs = { ...PREF_DEFAULT };
  try { Object.assign(prefs, JSON.parse(localStorage.getItem(PREF_KEY) || "{}")); } catch (e) { /* none kept */ }
  delete prefs.buttons;                          // (round 1's BUTTONS: LEFT / RIGHT; round 2 has KNOBS: LEFT / RIGHT, knobs left by default)
  const clampOpacity = (v) => { v = Math.round((+v || OPACITY.def) / OPACITY.step) * OPACITY.step; return Math.max(OPACITY.min, Math.min(OPACITY.max, v)); };
  prefs.opacity = clampOpacity(prefs.opacity);
  const savePrefs = () => { try { localStorage.setItem(PREF_KEY, JSON.stringify(prefs)); } catch (e) { /* not kept */ } };

  // ---- the parts: the edges, the tabs, the two sides (each a rail: its panel and its controls), the zones, the sheet
  const edges = { l: div("hud-edge l", root), r: div("hud-edge r", root) };
  const tabs = { l: div("hud-tab l", root, "<i></i>"), r: div("hud-tab r", root, "<i></i>") };
  const rails = div("hud-rails", root);
  const rail = { l: div("hud-rail l", rails), r: div("hud-rail r", rails) };
  const pane = { l: div("hud-pane", rail.l), r: div("hud-pane", rail.r) };
  const head = { l: div("hud-head", pane.l), r: div("hud-head", pane.r) };   // (MORE, ALL KNOBS: with the tools at the panel's head)
  const list = { l: div("hud-list", pane.l), r: div("hud-list", pane.r) };
  const handles = { l: div("hud-handle", rail.l, "<i></i>"), r: div("hud-handle", rail.r, "<i></i>") };
  const foot = div("hud-foot"), deck = div("hud-deck");
  const zones = { left: rail.l, right: rail.r, bl: div("hud-zone bl", root), br: div("hud-zone br", root), over: div("hud-zone over", root), deck };
  const sheet = div("hud-sheet", root);
  const note = div("hud-note", root);
  note.setAttribute("role", "status");
  const inward = (side) => (side === "l" ? 1 : -1);
  const sideOf = (el) => (el.closest(".hud-rail")?.classList.contains("r") ? "r" : "l");

  // ---- the layout now (worked out at each render)
  let S = resolveLayout(null, false), deckSide = "l";
  const bSide = () => S.b, kSide = () => S.k;

  // ---- what the player already knows: a button used while it did a thing ("GLO:SETTINGS"), kept in the browser (H7)
  const KNOWN_KEY = "fm-arcave-hud-known";
  let known = new Set();
  try { known = new Set(JSON.parse(localStorage.getItem(KNOWN_KEY) || "[]")); } catch (e) { /* none kept */ }
  const knowsNow = (id) => known.has(id + ":" + (state.ctx?.buttons?.[id]?.does || ""));
  function learn(id) {
    const k = id + ":" + (state.ctx?.buttons?.[id]?.does || "");
    if (known.has(k)) return;
    known.add(k);
    try { localStorage.setItem(KNOWN_KEY, JSON.stringify([...known])); } catch (e) { /* not kept */ }
  }

  // ---- buttons: every press counted, so a chip, the same chip elsewhere and a lock add up
  const holds = new Array(14).fill(0), locked = new Set();
  let usedAt = 0;
  function press(id, down) {
    const was = holds[id] > 0;
    holds[id] = Math.max(0, holds[id] + (down ? 1 : -1));
    const now = holds[id] > 0;
    if (now !== was) api.setBtn(id, now);
    if (down) { learn(id); usedAt = performance.now(); emit("used", { what: "btn", id }); }
    paintChips();
  }
  function turn(enc, n) {
    if (!n) return;
    api.turn(enc, n);
    usedAt = performance.now();
    emit("used", { what: "knob", id: enc, n });
  }
  function unlock(id) { if (locked.delete(id)) press(id, false); update(); }
  function releaseAll() {
    for (const id of [...locked]) unlock(id);
    for (let id = 0; id < 14; id++) if (holds[id]) { holds[id] = 0; api.setBtn(id, false); }
    paintChips();
  }

  // ---- sent away: a called control flicked toward its edge stays away while what called it lasts
  const dismissed = new Set();
  function dismiss(key, el) {
    usedAt = performance.now();
    const go = () => {
      dismissed.add(key);
      if (key[0] === "b") { entry.delete(+key.slice(1)); litNew.delete(+key.slice(1)); }
      emit("dismiss", key);
      paint();
      if (el) el.classList.remove("swiped");
    };
    if (!el) { go(); return; }
    el.classList.add("swiped");                  // (it slides off toward its edge, then it is gone)
    setTimeout(go, 200);
  }
  // (a called control at rest: the rail on its side is closed and it shows by itself)
  const atRest = (el) => !!el.closest(".called") && !open[sideOf(el)] && !upright;

  // a chip: held while the finger is on it; dragged toward the middle it locks (HELD) and stays held; a tap on a locked
  // chip lets it go. Called at rest, it presses after 90 ms (or at once when the finger moves inward), so a flick toward
  // its edge sends it away unpressed. Every finger its own (pointer capture), so a held chip and a knob work together
  const chips = new Map();                       // btn id -> Set of chip elements (to light them all)
  function chip(id, opts = {}) {
    const c = div("hud-chip hud-c" + (opts.cls ? " " + opts.cls : ""));
    c.dataset.b = id;
    c.setAttribute("role", "button");
    c.innerHTML = `<i class="lamp"></i><b></b><small></small>`;
    c.children[1].textContent = opts.name || BTN_LABEL[id];
    c.children[2].textContent = opts.does || "";
    c.dataset.does = opts.does || "";
    if (!opts.does) c.classList.add("bare");
    if ((opts.does || "").length > 10) c.classList.add("long");
    let pid = null, x0 = 0, wasLocked = false, lockedNow = false, pressed = false, gone = false, rest = false, deferT = 0, s = "l";
    const doPress = () => { clearTimeout(deferT); if (pressed || gone) return; pressed = true; press(id, true); };
    c.addEventListener("pointerdown", (e) => {
      e.preventDefault(); e.stopPropagation();
      if (pid !== null) return;                  // (a second finger on the same chip: the first has it)
      pid = e.pointerId; x0 = e.clientX; lockedNow = false; pressed = false; gone = false; s = sideOf(c);
      try { c.setPointerCapture(pid); } catch (err) { /* (a synthetic pointer) */ }
      wasLocked = locked.has(id);
      rest = !wasLocked && !opts.noSwipe && atRest(c);
      if (!wasLocked) { if (rest) deferT = setTimeout(doPress, DEFER_MS); else doPress(); }
      c.classList.add("down");
      fingerOn(+1);
    });
    c.addEventListener("pointermove", (e) => {
      if (e.pointerId !== pid || wasLocked || gone) return;
      const d = (e.clientX - x0) * inward(s);
      if (rest && !pressed) {
        if (d < -SWIPE_PX) { gone = true; clearTimeout(deferT); dismiss(opts.key || "b" + id, c.closest(".hud-oct") || c); return; }
        if (d < -8) { clearTimeout(deferT); return; }   // (going toward the edge: a flick, maybe; pressed only if it ends as a tap)
        if (d > 10) doPress();
        else return;
      }
      if (lockedNow || opts.noLock) return;
      if (d > LOCK_PX) { lockedNow = true; locked.add(id); c.classList.add("locking"); paintChips(); }
    });
    const end = (e) => {
      if (e.pointerId !== pid) return;
      pid = null; c.classList.remove("down", "locking");
      clearTimeout(deferT);
      if (wasLocked) unlock(id);
      else if (gone) { /* sent away: never pressed */ }
      else if (!pressed) { pressed = true; press(id, true); setTimeout(() => press(id, false), 60); }   // (a quick tap at rest)
      else if (!lockedNow) press(id, false);
      fingerOn(-1);
      update();
    };
    c.addEventListener("pointerup", end); c.addEventListener("pointercancel", end);
    if (!chips.has(id)) chips.set(id, new Set());
    chips.get(id).add(c);
    return c;
  }
  // the lights on every chip of a button: lit, breathing; PLAY green, REC red; held, locked
  function paintChips() {
    const [b, , , br] = state.leds;
    for (const [id, set] of chips) for (const c of set) {
      if (!c.isConnected) { set.delete(c); continue; }
      const lit = id === 12 ? !!(b >> 14 & 1) || !!(b >> 12 & 1) : !!(b >> id & 1);
      const pulse = id === 12 ? !!(b >> 15 & 1) && !(b >> 14 & 1) : !!(br >> id & 1);
      c.classList.toggle("lit", lit && !pulse); c.classList.toggle("pulse", pulse);
      c.classList.toggle("green", id === 12 && !!((b >> 14 | b >> 15) & 1)); c.classList.toggle("red", id === 13);
      c.classList.toggle("held", holds[id] > 0); c.classList.toggle("locked", locked.has(id));
      const small = c.children[2];
      const want = locked.has(id) ? "HELD" : c.dataset.does;
      if (small && small.textContent !== want) small.textContent = want;
      c.classList.toggle("bare", !want);
    }
  }

  // a knob: a thumbwheel dragged up (clockwise) or down, a detent every 9 px; its ridges move with the finger. Called at
  // rest, a flick toward its edge (sideways, before it has turned) sends it away. Several fingers: each its own
  function knob(id, opts = {}) {
    const k = div("hud-knob hud-c" + (opts.cls ? " " + opts.cls : ""));
    k.dataset.e = id;
    k.setAttribute("role", "slider"); k.setAttribute("aria-label", ENC_LABEL[id]);
    k.innerHTML = `<i class="ridges"></i><span></span><b></b><i class="chev up"></i><i class="chev dn"></i>`;
    const does = opts.does || "";
    k.children[1].textContent = does ? ENC_LABEL[id] : "";
    k.children[2].textContent = does || ENC_LABEL[id];
    if (!does) k.classList.add("bare");
    if (does.length > 8) k.classList.add("long");
    let pid = null, y0 = 0, x0 = 0, ys = 0, acc = 0, shift = 0, turned = false, rest = false, gone = false, s = "l";
    k.addEventListener("pointerdown", (e) => {
      e.preventDefault(); e.stopPropagation();
      if (pid !== null) return;
      pid = e.pointerId; y0 = ys = e.clientY; x0 = e.clientX; acc = 0; turned = false; gone = false; s = sideOf(k); rest = atRest(k);
      try { k.setPointerCapture(pid); } catch (err) { /* (synthetic) */ }
      k.classList.add("down"); fingerOn(+1);
    });
    k.addEventListener("pointermove", (e) => {
      if (e.pointerId !== pid || gone) return;
      if (rest && !turned) {
        const dx = (e.clientX - x0) * inward(s), dy = Math.abs(e.clientY - ys);
        if (dx < -SWIPE_PX && -dx > 2 * dy) { gone = true; dismiss("e" + id, k); return; }
      }
      for (const c of (e.getCoalescedEvents ? e.getCoalescedEvents() : []).concat(e)) {
        const dy = c.clientY - y0; y0 = c.clientY;
        acc -= dy; shift += dy;
        const n = Math.trunc(acc / DETENT);
        if (n) { acc -= n * DETENT; turned = true; turn(id, n); }
      }
      k.firstChild.style.backgroundPositionY = shift + "px";
    });
    const end = (e) => { if (e.pointerId !== pid) return; pid = null; k.classList.remove("down"); fingerOn(-1); update(); };
    k.addEventListener("pointerup", end); k.addEventListener("pointercancel", end);
    return k;
  }

  // ---- the rails: open, close, the 4 s, never while a finger is on one
  const open = { l: false, r: false };
  let fingers = 0, closeT = { l: 0, r: 0 };
  function fingerOn(d) {
    fingers = Math.max(0, fingers + d);
    if (fingers) return;
    for (const s of SIDES) if (open[s]) armClose(s);
    if (pending) { pending = false; render(true); }   // (what changed while a finger was on a control: the whole layout now)
    paint();
  }
  function armClose(s) { clearTimeout(closeT[s]); if (upright) return; closeT[s] = setTimeout(() => { if (!fingers && !sheetOpen) setRail(s, false); else armClose(s); }, CLOSE_MS); }
  function setRail(s, on) {
    on = !!on && state.active;
    if (open[s] === on) { if (on) armClose(s); return; }
    open[s] = on;
    rail[s].classList.toggle("open", on); tabs[s].classList.toggle("open", on);
    root.classList.toggle("open-" + s, on);
    if (!on) {
      if (s === S.b) { view.more = false; railOrder = null; }
      if (s === S.k) view.all = false;
      render();
    }
    if (on) armClose(s); else clearTimeout(closeT[s]);
    paint();
    emit("rail", { side: s === "l" ? "left" : "right", open: on, what: s === S.b ? "buttons" : "knobs" });
  }
  for (const s of SIDES) {
    rail[s].addEventListener("pointerdown", () => { if (open[s]) armClose(s); }, true);
    // a tab, or the edge: a tap opens; a drag in from the edge opens
    for (const n of [tabs[s], edges[s]]) {
      let pid = null, x0 = 0, done = false;
      n.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); pid = e.pointerId; x0 = e.clientX; done = false; try { n.setPointerCapture(pid); } catch (err) { /* */ } });
      n.addEventListener("pointermove", (e) => { if (e.pointerId === pid && !done && (e.clientX - x0) * inward(s) > EDGE_PX) { done = true; setRail(s, true); usedAt = performance.now(); } });
      const end = (e) => { if (e.pointerId !== pid) return; pid = null; if (!done) setRail(s, !open[s]); };
      n.addEventListener("pointerup", end); n.addEventListener("pointercancel", () => { pid = null; });
    }
    // the open rail's handle (at its inner side): a tap closes; the panel dragged back to the edge closes
    const h = handles[s];
    h.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
    h.addEventListener("pointerup", () => setRail(s, false));
    let rp = null, rx = 0;
    rail[s].addEventListener("pointerdown", (e) => { if (!open[s] || e.target.closest(".hud-c,.hud-tool,.hud-handle,.hud-more")) return; rp = e.pointerId; rx = e.clientX; try { rail[s].setPointerCapture(rp); } catch (err) { /* */ } fingerOn(+1); });
    const rend = (e) => {
      if (e.pointerId !== rp) return;
      rp = null; fingerOn(-1);
      if ((e.clientX - rx) * inward(s) < -40) setRail(s, false);
    };
    rail[s].addEventListener("pointerup", rend); rail[s].addEventListener("pointercancel", rend);
  }

  // ---- what the sides hold: built from the layout (render), then shown or not (paint)
  const view = { more: false, all: false };      // MORE on the buttons' side, ALL KNOBS on the other
  let pending = false, sig = "", sigT = "", railOrder = null, partialSig = "", partialSide = null;
  const ctxOr = () => state.ctx || describeFallback();
  const doesOf = (id) => (state.ctx?.buttons?.[id]?.does) || "";
  const unit = () => (prefs.size === "s" ? 44 : prefs.size === "l" ? 56 : 48);
  const octHere = () => { const c = ctxOr(); return c.oct !== null && c.oct !== undefined || !!(c.buttons?.[0] || c.buttons?.[1]); };
  const kbShown = { l: false, r: false, whole: false };   // (the keyboard's halves up now, and whether the player asked for it: hud_keys.js, event "keys")
  const homes = new Map();                       // "b7" | "e2" | "oct" -> its element in this layout
  // the room for knobs: one knob a tall wheel, two or three side by side, four and more in two columns
  function knobGeom(n, avail) {
    const cols = n <= 1 ? 1 : n === 3 ? 3 : 2, rows = Math.ceil(n / cols), max = n <= 1 ? 150 : n <= 3 ? 116 : n === 4 ? 92 : 74;
    const kh = n ? Math.max(48, Math.min(max, Math.floor((avail - (rows - 1) * 6) / rows))) : 0;
    return { cols, rows, kh, h: n ? rows * kh + (rows - 1) * 6 : 0 };
  }
  function render(force) {
    const c = ctxOr();
    S = upright ? uprightLayout(c) : resolveLayout(c, prefs.knobs === "right");
    const w = wanted();
    for (const s of SIDES) { rail[s].classList.toggle("kres", !upright && (S[s].under === "keys" || kbShown[s])); rail[s].classList.toggle("kup", !upright && kbShown[s]); }
    const u = unit();
    // what each side holds
    const named = new Set([...S.l.buttons, ...S.r.buttons]), namedK = new Set([...S.l.knobs, ...S.r.knobs]);
    const extraB = [...w.keys()].filter((k) => k[0] === "b" && !named.has(+k.slice(1))).map((k) => +k.slice(1)).filter((id) => id > 1 || S.octSplit);
    const extraK = [...w.keys()].filter((k) => k[0] === "e" && !namedK.has(+k.slice(1))).map((k) => +k.slice(1));
    const octOn = octHere() || w.has("oct");
    const here = hereButtons(c).filter((id) => !named.has(id) && !extraB.includes(id));
    const held = fingers ? [...rails.querySelectorAll(".hud-list .hud-c.down, .hud-head .hud-c.down")] : [];   // (controls a finger holds)
    const makePlan = (fres) => {   // (fres: room a side gives up at its foot; none now)
    const plan = {};
    let spill = [];                              // (called buttons the buttons' side has no room for: on the other side's column)
    for (const s of [S.b, S.k]) {
      const isB = s === S.b, isK = s === S.k, H = Math.max(120, (rail[s].getBoundingClientRect().height || innerHeight - 16) - fres[s]);
      const inner = H - 2 - 16 - (isB ? 66 : 0);
      if (isK && view.all) { plan[s] = { view: "all", knobs: allSeven(S[s].knobs.concat(S[S.b].knobs)), geo: knobGeom(7, inner - 50) }; continue; }
      if (isB && view.more) { plan[s] = { view: "more" }; continue; }
      const knobs = S[s].knobs.concat(isK ? extraK : []);
      const oct = octOn && S.oct === s && !S.octSplit, moreH = isB || (isK && !c.fallback && namedK.size < 7 && !upright) ? 50 : 0, octH = oct ? u + 6 : 0;
      // (H10) the layout's own buttons have fixed cells ("slots", from the layout: a button the screen does not have now
      // keeps its cell empty, so the next one never moves into it - HOME tapped on the course, and PLAY came in the
      // lesson exactly where HOME had been). The cells fill from the foot up, the first at the outer edge (nearest the
      // thumb): a later button, or anything else the side holds, comes ABOVE and moves nothing that is there already
      const slots0 = upright ? S[s].buttons.slice() : (S[s].slots || S[s].buttons).slice();
      while (slots0.length && slots0[slots0.length - 1] === null) slots0.pop();
      const nb0 = slots0.length + (isB ? extraB.length : spill.length);
      // (the buttons under the knobs come first: the knobs give up height for up to three rows of them)
      const nbMin = Math.min(3, Math.ceil((nb0 + (isB ? here.length : 0)) / 2));
      const geo = knobGeom(knobs.length, inner - moreH - octH - nbMin * (u + 6));
      const rows = upright ? 99 : Math.max(1, Math.floor((inner - (geo.h ? geo.h + 6 : 0) - moreH - octH + 6) / (u + 6)));
      let cut = 0;
      // what fits: the called ones not in the layout's lists first, then the layout's own (in its order; one that does
      // not fit goes under MORE, unless it is called now), then, on the buttons' side, the rest the screen offers
      const cap = upright ? 99 : rows * 2, named = S[s].buttons;
      const xs = isB ? extraB : spill, xKeep = xs.slice(0, cap);
      if (isB) spill = extraB.slice(xKeep.length);
      // (H10, the overflow case) a side too short for all its cells keeps the first ones, whatever is called: what is
      // cut does not depend on which chip is called now, so a chip coming never moves another. A called one that was
      // cut shows on the other side's column (the knobs' side has no other: it scrolls)
      const even = (n) => 2 * Math.ceil(n / 2);   // (two grids, each in whole rows)
      const nKeep = slots0.slice(), capN = Math.max(0, cap - (upright ? xKeep.length : even(xKeep.length)));
      if (!upright && nKeep.length > capN) {
        const off = nKeep.splice(capN).filter((id) => id !== null && w.has(keyOfB(id)));
        if (isB) spill = spill.concat(off); else nKeep.push(...off);
      }
      while (nKeep.length && nKeep[nKeep.length - 1] === null) nKeep.pop();
      cut = named.filter((id) => !nKeep.includes(id)).length;
      let more = isB ? here : [];
      if (isB && railOrder && open[s] && !upright) { const at = (id) => { const i = railOrder.indexOf(id); return i < 0 ? 99 + here.indexOf(id) : i; }; more = here.slice().sort((a, b2) => at(a) - at(b2)); }
      const room = Math.max(0, cap - (upright ? nKeep.length : even(nKeep.length)) - xKeep.length);
      cut += Math.max(0, more.length - room);
      const extras = xKeep.concat(more.slice(0, room));
      const btns = upright ? nKeep.filter((id) => id !== null).concat(more.slice(0, room), xKeep) : nKeep.filter((id) => id !== null).concat(extras);
      plan[s] = { view: "here", knobs, btns, slots: upright ? null : nKeep, extras: upright ? null : extras, oct, geo, cut, allBtn: isK && moreH > 0, moreBtn: isB };
    }
    const fxHome = S.l.buttons.includes(2) || plan.l.btns?.includes(2) ? "l" : plan.r.btns?.includes(2) ? "r" : S.b;
    const dSide = fxHome === "l" ? "r" : "l";
    // (two signatures: what stands where, and what the controls say. Names alone - a held button's knob page, the
    // octave - change in place at once, even under a finger)
    const sg = JSON.stringify([plan, S.l.under, S.r.under, S.b, dSide, upright, !!octOn, u, innerWidth, innerHeight]);
    return { plan, dSide, sg };
    };
    let { plan, dSide, sg } = makePlan({ l: 0, r: 0 });
    const st = JSON.stringify([octOn && [ctxOr().oct, doesOf(0), doesOf(1)], [...namedK, ...extraK].map((id) => c.knobs?.[id]?.does || ""), Object.keys(c.buttons || {}).map(doesOf)]);
    if (sg === sig && !force) { if (st !== sigT) { sigT = st; relabel(); } return false; }
    // a new arrangement while a finger holds a control (GLO held brings the quick mix, with its own layout, and lasts only
    // while GLO is held): the side the finger is on stays exactly as it is - nothing moves under it, and it lets go with
    // it - and the other side becomes the new layout's knobs, for the other hand. When the finger lifts, the whole new
    // layout comes. Fingers on both sides: it waits
    if (held.length && upright) { pending = true; if (st !== sigT) { sigT = st; relabel(); } return false; }   // (upright: names change, the arrangement waits)
    if (held.length) {
      const hs = new Set(held.map(sideOf));
      if (hs.size > 1 || partialSig === sg) { pending = true; if (st !== sigT) { sigT = st; relabel(); } return false; }
      const os = hs.has("l") ? "r" : "l", L = list[os];
      if (L.querySelector(".down") || head[os].querySelector(".down")) { pending = true; return false; }
      partialSig = sg; partialSide = os; sigT = st; pending = true;
      const lk = S.l.knobs.concat(S.r.knobs), offered = lk.filter((id) => (c.knobs?.[id]?.prio || 0) > 0);
      const knobs = (offered.length ? offered : lk).concat(extraK.filter((id) => !lk.includes(id)));
      for (const [k, el] of [...homes]) if (sideOf(el) === os) homes.delete(k);
      L.textContent = ""; head[os].textContent = "";
      const H = Math.max(120, rail[os].getBoundingClientRect().height || innerHeight - 16) - 2 - 16 - (foot.parentNode === pane[os] ? 66 : 0);
      if (knobs.length) L.appendChild(knobGrid(knobs.slice(0, 7), knobGeom(Math.min(7, knobs.length), H), os));
      if (!deck.querySelector(".down")) { deckSide = os; if (foot.parentNode === pane[os]) pane[os].insertBefore(deck, foot); else pane[os].appendChild(deck); markDecked(); }
      paintChips();
      emit("layout", api_layout());
      return true;
    }
    sig = sg; sigT = st; partialSig = ""; partialSide = null;
    deckSide = dSide;
    homes.clear();
    for (const s of SIDES) {
      const p = plan[s], L = list[s];
      L.textContent = ""; head[s].textContent = "";
      pane[s].className = "hud-pane" + (s === S.b ? " buttons" : " knobs");
      rail[s].classList.toggle("b", s === S.b); rail[s].classList.toggle("k", s === S.k);
      if (p.view === "all") {
        L.appendChild(knobGrid(p.knobs, p.geo, s));
        moreBtn(L, "&lsaquo; BACK", true, () => { view.all = false; render(); paint(); });
      } else if (p.view === "more") {
        moreBtn(L, "&lsaquo; BACK", true, () => { view.more = false; render(); paint(); });
        // (all fourteen as the FM-1 has them, each with what it does here when the game says)
        for (const row of MORE_GRID) {
          const g = div("hud-grid all n" + row.length, L);
          for (const id of row) g.appendChild(chip(id, { cls: "small", does: doesOf(id), noSwipe: true }));
        }
      } else if (p.slots) {
        // (H10) from the top: what else the side holds, the knobs, the octave, and at the foot the layout's own buttons
        // in their fixed cells (filled from the foot up, the first at the outer edge)
        if (p.extras.length) {
          const g = div("hud-grid two extra", L);
          for (const id of p.extras) { const el = chip(id, { does: doesOf(id) }); g.appendChild(el); homes.set("b" + id, el); }
        }
        if (p.knobs.length) L.appendChild(knobGrid(p.knobs, p.geo, s));
        if (p.oct) { const r = octRow(); L.appendChild(r); homes.set("oct", r); }
        if (p.slots.length) {
          const g = div("hud-grid two named", L), rows = Math.ceil(p.slots.length / 2), outer = s === "l" ? 1 : 2;
          p.slots.forEach((id, i) => {
            const el = id === null ? div("hud-slot") : chip(id, { does: doesOf(id) });
            el.style.gridRow = String(rows - Math.floor(i / 2)); el.style.gridColumn = String(i % 2 ? 3 - outer : outer);
            g.appendChild(el);
            if (id !== null) homes.set("b" + id, el);
          });
        }
        if (s === S.b) railOrder = p.btns.slice();
        if (p.moreBtn) moreBtn(head[s], p.cut ? `MORE <em>${p.cut} MORE HERE</em>` : "MORE <em>ALL 14</em>", false, () => { view.more = true; render(); paint(); });
        if (p.allBtn) moreBtn(head[s], "ALL KNOBS <em>7</em>", false, () => { view.all = true; render(); paint(); });
      } else {
        if (p.knobs.length) L.appendChild(knobGrid(p.knobs, p.geo, s));
        if (p.btns.length) {
          const g = div("hud-grid " + (upright ? "four" : "two"), L);
          for (const id of p.btns) { const el = chip(id, { does: doesOf(id) }); g.appendChild(el); homes.set("b" + id, el); }
          if (s === S.b) railOrder = p.btns.slice();
        }
        if (p.oct) { const r = octRow(); L.appendChild(r); homes.set("oct", r); }
        if (p.moreBtn) moreBtn(upright ? L : head[s], p.cut ? `MORE <em>${p.cut} MORE HERE</em>` : "MORE <em>ALL 14</em>", false, () => { view.more = true; render(); paint(); });
        if (p.allBtn) moreBtn(upright ? L : head[s], "ALL KNOBS <em>7</em>", false, () => { view.all = true; render(); paint(); });
      }
      if (s === deckSide) pane[s].appendChild(deck);
      if (s === S.b) pane[s].appendChild(foot);
    }
    markDecked();
    // (H10) a side that holds more than it has room for scrolls, its foot in view: the cells nearest the thumb, where
    // the called ones are, are never the ones cut off
    if (!upright) for (const s of SIDES) list[s].scrollTop = list[s].scrollHeight;
    paintChips();
    emit("layout", api_layout());
    return true;
  }
  // the names on the controls as they stand (no element replaced, so a finger on one keeps it)
  function relabel() {
    const c = ctxOr();
    for (const [k, el] of homes) {
      if (k[0] === "e") {
        const does = c.knobs?.[+k.slice(1)]?.does || "", id = +k.slice(1);
        el.children[1].textContent = does ? ENC_LABEL[id] : "";
        el.children[2].textContent = does || ENC_LABEL[id];
        el.classList.toggle("bare", !does); el.classList.toggle("long", does.length > 8);
      } else if (k[0] === "b") {
        const d = doesOf(+k.slice(1));
        if (el.dataset.does !== d) { el.dataset.does = d; el.dataset.orig = d; el.classList.toggle("long", d.length > 10); }
      } else if (k === "oct") {
        const o = c.oct, v = el.querySelector(".hud-octv");
        if (v) v.innerHTML = o === null || o === undefined ? "<span>OCT</span>" : `<span>OCT</span><b>${o > 0 ? "+" + o : o}</b>`;
      }
    }
    paintChips();
    emit("relabel");
  }
  function knobGrid(ids, geo, s) {
    const g = div("hud-knobs n" + Math.min(ids.length, 7) + " c" + geo.cols, null);
    g.style.setProperty("--kh", geo.kh + "px");
    const c = ctxOr();
    for (const id of ids) { const el = knob(id, { does: c.knobs?.[id]?.does || "" }); g.appendChild(el); homes.set("e" + id, el); }
    return g;
  }
  function moreBtn(L, html, back, fn) {
    const m = div("hud-more hud-c" + (back ? " back" : ""), L, html);
    m.setAttribute("role", "button");
    m.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
    m.addEventListener("pointerup", fn);
    return m;
  }
  // upright: no sides to choose; the buttons, then all the knobs, under the picture
  function uprightLayout(c) {
    // (all seven in the FM-1's order, fixed: a held button that renames them does not rearrange what lies under the picture)
    return { l: { knobs: [], under: "buttons", buttons: hereButtons(c) }, r: { knobs: allSeven([]), under: "none", buttons: [] }, b: "l", k: "r", oct: "l", name: "upright", explicit: false };
  }
  function octRow() {
    const r = div("hud-oct", null);
    // (what OCT does is said under it only when short and not plain, as UNDERSONG's HEY! and YAY!: the octave between says the rest)
    const short = (id) => { const d = doesOf(id); return d.length <= 7 && !/^OCTAVE/.test(d) ? d : ""; };
    r.appendChild(chip(0, { does: short(0), noLock: true, key: "oct" }));
    const o = ctxOr().oct, v = div("hud-octv", r);
    v.innerHTML = o === null || o === undefined ? "<span>OCT</span>" : `<span>OCT</span><b>${o > 0 ? "+" + o : o}</b>`;
    r.appendChild(chip(1, { does: short(1), noLock: true, key: "oct" }));
    return r;
  }
  // (a module owns its side's knobs while it has something in the deck: the FX deck, H4)
  function markDecked() { for (const s of SIDES) pane[s].classList.toggle("decked", deck.parentNode === pane[s] && deck.childElementCount > 0); }
  new MutationObserver(markDecked).observe(deck, { childList: true });

  // ---- the tools at the buttons' side's foot: the modules' (hud.tool), then the HUD's settings, then EXIT FULL SCREEN
  function mkTool(name, svg, onTap, label) {
    const t = div("hud-tool");
    t.setAttribute("role", "button"); t.setAttribute("aria-label", label || name); t.dataset.tool = name;
    t.innerHTML = (svg.trim().startsWith("<svg") ? svg : svgIcon(svg)) + `<span>${label || name.toUpperCase()}</span>`;
    t.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
    t.addEventListener("pointerup", (e) => { e.stopPropagation(); onTap(); usedAt = performance.now(); });
    // (no click after the tap: EXIT changes the page under the finger, and the touch's click landed on what came there -
    // the drawn FM-1's BIG SCREEN button, round 2, with EXIT at the top right)
    t.addEventListener("touchend", (e) => { if (e.cancelable) e.preventDefault(); });
    return t;
  }
  const toolSettings = mkTool("settings", ICON.sliders, () => openSheet(true), "HUD");
  const toolExit = mkTool("exit", ICON.exit, () => { releaseAll(); api.exitFull(); }, "EXIT");
  toolExit.setAttribute("aria-label", "EXIT FULL SCREEN");
  foot.append(toolSettings, toolExit);

  // ---- called: what shows at rest, each at its home
  const entry = new Map(), litNew = new Map(), litPend = new Map(), litOffAt = new Map(), kept = new Set();
  const LIT_STEADY = 500;
  const litNow = (v, id) => (id === 12 ? (v >> 14 & 1) | (v >> 12 & 1) : v >> id & 1);
  const drawn = (id) => !!state.ctx?.buttons?.[id]?.drawn;
  const keyOfB = (id) => (id < 2 && !S.octSplit ? "oct" : "b" + id);
  const offers = (c, id) => !c || !!c.fallback || (c.buttons?.[id]?.prio || 0) >= 2 || !!c.buttons?.[id]?.tip;
  // why each control is called now (before the player's swipes): locked, held, kept, tip, breath, entry, lit, keys
  function wanted() {
    const w = new Map(), add = (k, why) => { if (!w.has(k)) w.set(k, why); };
    if (!state.active || upright) return w;
    for (const id of locked) add(keyOfB(id), "locked");
    for (const el of rails.querySelectorAll(".hud-c.down")) { const k = el.closest(".hud-oct") ? "oct" : el.dataset.b !== undefined ? keyOfB(+el.dataset.b) : el.dataset.e !== undefined ? "e" + el.dataset.e : null; if (k) add(k, "held"); }
    const lvl = prefs.level;
    if (lvl === "hidden") return w;
    for (const id of kept) add(keyOfB(id), "kept");   // (a module's: FX latched, hud_fx.js)
    const c = state.ctx, [b, , , br] = state.leds;
    if (c) {
      for (const k in c.buttons || {}) if (c.buttons[k]?.tip) add(keyOfB(+k), "tip");
      for (const k in c.knobs || {}) if (c.knobs[k]?.tip) add("e" + k, "tip");
    }
    // a breathing light: with the game's context, only on a button it offers (prio 2) - the firmware's lights breathe
    // on things the game is not asking for now (OCT- OCT+ breathe for seconds after the language tip has gone: H8).
    // With no context, every breathing light (round 1)
    for (let id = 0; id < 14; id++) {
      const breath = id === 12 ? !!(b >> 15 & 1) && !(b >> 14 & 1) : !!(br >> id & 1);
      if (breath && !drawn(id) && offers(c, id)) add(keyOfB(id), "breath");
    }
    if (lvl === "auto") {                        // (what the screen offers, prio 2: the context lowers what must not come beside a tip, H8)
      const now = performance.now();
      for (const [id, t] of entry) if (t > now && !drawn(id)) add(keyOfB(id), "entry");
      for (const [id, t] of litNew) if (t > now && !drawn(id) && offers(c, id)) add(keyOfB(id), "lit");
    }
    if (kbShown.whole && octHere()) add("oct", "keys");   // (the keys' octave with the keyboard the player asked for; not with a half the game asks for)
    return w;
  }
  const SENDABLE = new Set(["tip", "breath", "entry", "lit", "keys"]);
  function calledNow() {
    const w = wanted();
    for (const k of [...dismissed]) if (!w.has(k) || !SENDABLE.has(w.get(k))) dismissed.delete(k);   // (what called it is over)
    for (const k of dismissed) w.delete(k);
    return w;
  }
  let lastCalled = "";
  function paint() {
    const w = calledNow();
    // a called control with no home yet (not in this layout's lists): the lists are built again with it
    for (const k of w.keys()) if (!homes.has(k)) { render(); break; }
    for (const [k, el] of homes) {
      const on = w.has(k);
      if (on && !el.classList.contains("called")) { el.classList.add("called", "come"); setTimeout(() => el.classList.remove("come"), 260); }
      else if (!on) el.classList.remove("called");
      if (on) el.dataset.why = w.get(k); else delete el.dataset.why;
      el.classList.toggle("quiet", on && w.get(k) === "entry");
    }
    paintChips();
    placeTabs();
    const sgn = [...w.keys()].sort().join();
    if (sgn !== lastCalled) { lastCalled = sgn; emit("called", [...w.keys()]); }
  }
  function update() { render(); paint(); }
  // a tab is never under a called control (a tap on it would press the control, not open the side): it stands just
  // above the called controls of its side, or under them where there is no room above; else in the middle of the edge
  function placeTabs() {
    for (const s of SIDES) {
      const t = tabs[s];
      if (!state.active || upright) { t.style.top = ""; continue; }
      const H = innerHeight, th = 104, mid = H / 2 - th / 2;
      // (H10) nor over the keyboard's half on its side (the keys lie above the tab: a tap there played a key - the dish
      // with the keyboard up and PLAY / REC called above it)
      const floor = kbShown[s] ? H - (parseFloat(root.style.getPropertyValue("--hk-h")) || 100) - 18 : H - 4;
      // (what shows of each: a side that holds more than its room scrolls, and a control cut off at its top is not there)
      const clip = (el) => { const r = el.getBoundingClientRect(), L = el.closest(".hud-list")?.getBoundingClientRect(); return L ? { top: Math.max(r.top, L.top), bottom: Math.min(r.bottom, L.bottom), height: Math.min(r.bottom, L.bottom) - Math.max(r.top, L.top) } : r; };
      const rs = [...homes.values()].filter((el) => el.classList.contains("called") && sideOf(el) === s).map(clip).filter((r) => r.height > 0);
      const hit = (y) => y < 4 || y + th > floor || rs.some((r) => r.bottom > y - 4 && r.top < y + th + 4);
      let y = mid;
      if (hit(mid)) {
        const top = rs.length ? Math.min(...rs.map((r) => r.top)) : mid, bot = rs.length ? Math.max(...rs.map((r) => r.bottom)) : mid;
        y = [Math.min(mid, top - th - 6), bot + 6, floor - th, 4].find((v) => !hit(v)) ?? mid;
      }
      t.style.top = y === mid ? "" : y + 52 + "px";   // (the tab's top is 50 % less half its height)
    }
  }
  setInterval(() => {                            // (the entry chips and the lights' chips run out)
    if (!state.active) return;
    const now = performance.now();
    let gone = false;
    // a light that came on and stayed on for half a second: its chip (one that flashes with the music does not)
    for (const [id, t] of litPend) if (now - t >= LIT_STEADY) {
      litPend.delete(id);
      if (litNow(state.leds[0], id)) { litNew.set(id, now + LIT_MS); gone = true; }
    }
    for (const m of [entry, litNew]) for (const [id, t] of m) if (t <= now) { m.delete(id); gone = true; }
    if (gone) paint();
  }, 250);

  // ---- the HUD's settings (the player's choice of how much HUD)
  let sheetOpen = false;
  const SETS = [
    ["level", "HUD", [["auto", "AUTO"], ["quiet", "QUIET"], ["hidden", "HIDDEN"]]],
    ["hints", "HINTS", [["on", "ON"], ["off", "OFF"]]],
    ["keyboard", "KEYBOARD", [["offered", "OFFERED"], ["asked", "WHEN ASKED"]]],
    ["knobs", "KNOBS", [["left", "LEFT"], ["right", "RIGHT"]]],
    ["size", "SIZE", [["s", "S"], ["m", "M"], ["l", "L"]]],
  ];
  const ABOUT = { auto: "CONTROLS COME WHEN NEEDED, THEN GO", quiet: "ONLY WHAT THE GAME ASKS FOR SHOWS", hidden: "NOTHING SHOWS. SWIPE IN FROM AN EDGE FOR THE CONTROLS" };
  function openSheet(on) {
    sheetOpen = on;
    sheet.classList.toggle("open", on);
    if (!on) { for (const s of SIDES) if (open[s]) armClose(s); return; }
    sheet.innerHTML = "";
    const box = div("hud-box", sheet);
    box.addEventListener("pointerdown", (e) => e.stopPropagation());
    const head = div("hud-sheethead", box, "<h2>TOUCH CONTROLS</h2>");
    const x = mkTool("close", ICON.close, () => openSheet(false), "DONE");
    head.appendChild(x);
    const body = div("hud-sets", box);
    for (const [key, name, opts] of SETS) {
      const row = div("hud-set", body);
      row.dataset.key = key;
      div("hud-setname", row).textContent = name;
      const seg = div("hud-seg", row);
      seg.setAttribute("role", "radiogroup"); seg.setAttribute("aria-label", name);
      for (const [v, label] of opts) {
        const o = div("hud-opt" + (prefs[key] === v ? " on" : ""), seg);
        o.textContent = label; o.dataset.key = key; o.dataset.v = v;
        o.setAttribute("role", "radio"); o.setAttribute("aria-checked", prefs[key] === v);
        o.addEventListener("pointerdown", (e) => e.preventDefault());
        o.addEventListener("pointerup", () => { setPref(key, v); openSheet(true); });
      }
      if (key === "level") div("hud-about", body).textContent = ABOUT[prefs.level] || "";
    }
    body.appendChild(opacitySlider());
  }
  // OPACITY: a slider dragged (or tapped) along its track, 10 % to 100 % in steps of 5, the value shown; the HUD behind
  // the sheet changes as it moves
  function opacitySlider() {
    const row = div("hud-set opacity");
    row.dataset.key = "opacity";
    div("hud-setname", row).textContent = "OPACITY";
    const sl = div("hud-slider", row, `<div class="hud-track"><i class="hud-fill"></i><i class="hud-thumb"></i></div><b class="hud-val"></b>`);
    sl.setAttribute("role", "slider"); sl.setAttribute("aria-label", "OPACITY");
    sl.setAttribute("aria-valuemin", OPACITY.min); sl.setAttribute("aria-valuemax", OPACITY.max);
    const track = sl.firstChild;
    const show = () => {
      const v = prefs.opacity, f = (v - OPACITY.min) / (OPACITY.max - OPACITY.min);
      track.style.setProperty("--f", f);
      sl.querySelector(".hud-val").textContent = v + " %";
      sl.setAttribute("aria-valuenow", v);
    };
    const at = (x) => { const r = track.getBoundingClientRect(); const f = Math.max(0, Math.min(1, (x - r.left) / r.width)); return OPACITY.min + f * (OPACITY.max - OPACITY.min); };
    let pid = null;
    sl.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); pid = e.pointerId; try { sl.setPointerCapture(pid); } catch (err) { /* */ } sl.classList.add("down"); setPref("opacity", clampOpacity(at(e.clientX))); show(); });
    sl.addEventListener("pointermove", (e) => { if (e.pointerId !== pid) return; setPref("opacity", clampOpacity(at(e.clientX))); show(); });
    const end = (e) => { if (e.pointerId !== pid) return; pid = null; sl.classList.remove("down"); };
    sl.addEventListener("pointerup", end); sl.addEventListener("pointercancel", end);
    show();
    return row;
  }
  sheet.addEventListener("pointerdown", (e) => { if (e.target === sheet) { e.preventDefault(); openSheet(false); } });

  function say(text, ms = 5000) {
    note.textContent = text; note.classList.add("on");
    clearTimeout(say.t); say.t = setTimeout(() => note.classList.remove("on"), ms);
  }
  const HIDDEN_NOTE = "fm-arcave-hud-hidden-note";
  function hiddenNote(force) {
    let n = 0; try { n = +localStorage.getItem(HIDDEN_NOTE) || 0; } catch (e) { /* */ }
    if (!force && n >= 1) return;
    try { localStorage.setItem(HIDDEN_NOTE, n + 1); } catch (e) { /* */ }
    say("HUD HIDDEN. SWIPE IN FROM THE LEFT OR RIGHT EDGE FOR THE CONTROLS", 6000);
  }

  function applyPrefs() {
    state.level = prefs.level;
    root.dataset.level = prefs.level;
    root.dataset.size = prefs.size;
    root.style.setProperty("--hud-a", String(prefs.opacity / 100));
  }
  function setPref(key, value) {
    if (key === "opacity") value = clampOpacity(value);
    if (prefs[key] === value) return;
    prefs[key] = value; savePrefs();
    if (key === "level" && value === "hidden") hiddenNote(true);
    applyPrefs();
    if (key !== "opacity" && key !== "hints") { if (key === "knobs") { view.more = view.all = false; railOrder = null; } render(true); paint(); }
    emit("pref", { key, value });
  }

  // ---- where things are: the side areas, the picture (an upright window: the controls under it)
  let upright = false;
  function layout() {
    if (!state.active) return;
    const up = innerHeight > innerWidth;
    if (up !== upright) {
      upright = up; host.classList.toggle("hud-up", up); root.classList.toggle("up", up);
      if (up) { setRail("l", false); setRail("r", false); }
      view.more = false; view.all = false;
    }
    const r = api.screenRect(), mid = r.height;     // (the FM-1's 240 columns are as wide as the picture is tall)
    const sl = Math.max(0, r.left + (r.width - mid) / 2), sr = Math.max(0, innerWidth - (sl + mid));
    root.style.setProperty("--sidel", sl + "px"); root.style.setProperty("--sider", sr + "px");
    root.style.setProperty("--side", Math.min(sl, sr) + "px");
    root.style.setProperty("--pb", Math.round(r.bottom) + "px");
    render(); paint();
  }
  addEventListener("resize", () => requestAnimationFrame(layout));
  if (window.visualViewport) visualViewport.addEventListener("resize", () => requestAnimationFrame(layout));
  // (the picture changes shape after a resize, when the game draws its new margin: the sides measured again then)
  if (window.ResizeObserver && host.querySelector("canvas")) new ResizeObserver(() => requestAnimationFrame(layout)).observe(host.querySelector("canvas"));

  // the layout as it stands, for the modules and tests: sides as shown on the window (mirrored already)
  function api_layout() {
    const side = (s) => ({ knobs: S[s].knobs.slice(), under: S[s].under, buttons: S[s].buttons.slice() });
    return { name: S.name, explicit: S.explicit, left: side("l"), right: side("r"), buttons: S.b === "l" ? "left" : "right", knobs: S.k === "l" ? "left" : "right", deck: deckSide === "l" ? "left" : "right", oct: S.oct === "l" ? "left" : "right" };
  }
  const sideName = (side) => (side === "left" || side === "l" ? "l" : side === "right" || side === "r" ? "r" : side === "buttons" ? S.b : partialSide || (deck.childElementCount ? deckSide : S.k));

  // ---- fed by the page
  let lastId = null, entered = 0;
  const hud = {
    state, api,
    active(on) {
      on = !!on;
      if (on === state.active) return;
      state.active = on;
      root.classList.toggle("on", on);
      if (!on) {
        releaseAll(); setRail("l", false); setRail("r", false); openSheet(false);
        host.classList.remove("hud-up"); upright = false; root.classList.remove("up");
        paint();
      } else {
        upright = null; layout(); entered = performance.now();
        if (prefs.level === "hidden") hiddenNote(false);
        offerEntry();
      }
      emit("active", on);
    },
    leds(b, k, dim, br = 0) {
      const old = state.leds;
      state.leds = [b >>> 0, k >>> 0, dim >>> 0, br >>> 0];
      const now = performance.now(), lit = litNow;
      // (a steady light that comes on after being off for a while: its chip, for a few seconds. Only with the game's
      // context; not a light that blinks with the beat, and not when several come on at once: H7)
      const rising = [];
      for (let id = 0; id < 14; id++) {
        const was = lit(old[0], id), is = lit(b, id);
        if (!is && was) litOffAt.set(id, now);
        if (is && !was && now - (litOffAt.get(id) ?? -1e9) > 1500 && now - entered > 600) rising.push(id);
        if (!is && litNew.has(id)) litNew.delete(id);
        if (!is) litPend.delete(id);
      }
      if (state.ctx && rising.length && rising.length <= 2) for (const id of rising) if ((state.ctx.buttons?.[id]?.prio || 0) > 0) litPend.set(id, now);
      paintChips();
      if (old[3] !== state.leds[3] || old[0] !== state.leds[0]) paint();
      emit("leds", state.leds);
    },
    places(list) { state.places = list; emit("places", list); },
    ctx(c) {
      state.ctx = c || null;
      const id = c ? c.id + "|" + c.scene : null;
      // (a new screen: the entry chips; MORE and ALL KNOBS go back to the short lists - but not under an open rail, H7)
      if (id !== lastId) {
        lastId = id; offerEntry();
        if (!open[S.k]) view.all = false;
        if (!open[S.b]) { view.more = false; railOrder = null; }
      }
      update();
      emit("ctx", state.ctx);
    },
    touch(phase, hit) { if (phase === 0 || phase === 2) emit("touch", { phase, hit }); },
    on(name, fn) { (ev[name] = ev[name] || []).push(fn); return () => { ev[name] = ev[name].filter((f) => f !== fn); }; },
    pref: (key) => prefs[key],
    setPref,
    zone: (name) => zones[name] || null,
    tool(name, svg, onTap) {
      const t = mkTool(name, svg, onTap);
      foot.insertBefore(t, toolSettings);
      return { pulse(on) { t.classList.toggle("pulse", !!on); }, lit(on) { t.classList.toggle("lit", !!on); }, el: t };
    },
    // where a button's chip is now (called at its home, or in an open rail), else where it would come: the tab of the
    // side it lives on (hints tap that)
    chipRect(id) {
      for (const c of chips.get(id) || []) {
        if (!c.isConnected) continue;
        const r = c.getBoundingClientRect(), s = sideOf(c);
        const seen = upright || open[s] || c.classList.contains("called") || !!c.closest(".hud-oct.called");
        if (r.width && seen) return r;
      }
      const home = homes.get(keyOfB(id));
      return tabs[home ? sideOf(home) : S.b].getBoundingClientRect();
    },
    // the same for a knob: its wheel where it shows, else its side's tab
    knobRect(enc) {
      const k = homes.get("e" + enc) || rails.querySelector(`.hud-knob[data-e="${enc}"]`);
      if (k && k.isConnected) { const r = k.getBoundingClientRect(), s = sideOf(k); if (r.width && (upright || open[s] || k.classList.contains("called"))) return r; return tabs[s].getBoundingClientRect(); }
      return tabs[S.k].getBoundingClientRect();
    },
    press: (id, down) => press(id, down),
    // a key played from the HUD (hud_keys.js): the api's counted hold, and "used" as the contract has it
    key(k, down) { api.setKey(k, down); if (down) { usedAt = performance.now(); emit("used", { what: "key", id: k }); } },
    turn: (enc, n) => turn(enc, n),
    rail(side, on) { setRail(sideName(side), on); },
    railOpen: (side) => open[sideName(side)],
    settings: (on) => openSheet(on !== false),
    usedAt: () => usedAt,
    releaseAll,
    emit: (name, v) => emit(name, v),
    keep(id, on) { if (on === kept.has(id)) return; if (on) kept.add(id); else kept.delete(id); paint(); },
    knows: (id) => knowsNow(id),
    forgetKnown() { known.clear(); try { localStorage.removeItem(KNOWN_KEY); } catch (e) { /* */ } },
    // (round 2) the layout as shown: { name, left, right, buttons, knobs, deck, oct } (sides mirrored already)
    layout: () => api_layout(),
    // which side (l / r) a control lives on: "b7", "e2", "oct"
    homeSide: (key) => { const el = homes.get(key); return el ? sideOf(el) : null; },
    called: () => [...calledNow().keys()],
    dismiss: (key) => dismiss(key, homes.get(key)),
  };
  // the keyboard's halves (hud_keys.js): the side under them ends above the keys
  hud.on("keys", (k) => {
    if (!k) return;
    const ch = kbShown.l !== !!k.l || kbShown.r !== !!k.r || kbShown.whole !== !!k.whole;
    kbShown.l = !!k.l; kbShown.r = !!k.r; kbShown.whole = !!k.whole;
    if (ch) { render(); paint(); }
  });
  function offerEntry() {
    entry.clear();
    const c = state.ctx;
    if (!c || !state.active || prefs.level !== "auto") { paint(); return; }
    const until = performance.now() + ENTRY_MS;
    for (const k in c.buttons || {}) { const b = c.buttons[k]; if (b && b.prio >= 2 && !b.drawn && !b.tip && !knowsNow(+k)) entry.set(+k, until); }
    paint();
  }

  applyPrefs(); render(true); paint();
  return hud;
}

export const HUD_CSS = `
.hud{position:fixed;inset:0;z-index:5;pointer-events:none;display:none;--u:48px;--sal:env(safe-area-inset-left,0px);--sar:env(safe-area-inset-right,0px);--sat:env(safe-area-inset-top,0px);--sab:env(safe-area-inset-bottom,0px);
  --rw:clamp(164px,calc(var(--side,200px) - 8px),232px);font:400 16px/1 "Jersey 15",ui-monospace,Menlo,monospace;letter-spacing:.06em;color:#e6e9ec;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none;cursor:default}
.hud.on{display:block}
.hud[data-size=s]{--u:44px}.hud[data-size=l]{--u:56px}
.hud *{box-sizing:border-box;touch-action:none}
/* OPACITY (round 2): the whole HUD at the player's choice; the settings sheet, the notes and the hints' hand are not dimmed */
.hud-tab,.hud-rail,.hud-zone.bl,.hud-zone.br{opacity:var(--hud-a,.75)}
.hud-edge,.hud-tab,.hud-sheet.open,.hud-zone.bl,.hud-zone.br{pointer-events:auto}
.hud-edge{position:fixed;top:0;bottom:0;width:calc(${EDGE_PX}px + var(--sal))}
.hud-edge.l{left:0}.hud-edge.r{right:0;width:calc(${EDGE_PX}px + var(--sar))}
.hud-tab{position:fixed;top:50%;width:44px;height:104px;margin-top:-52px;display:flex;align-items:center}
.hud-tab.l{left:var(--sal);padding-left:4px}.hud-tab.r{right:var(--sar);justify-content:flex-end;padding-right:4px}
.hud-tab i{display:block;width:6px;height:56px;border-radius:3px;background:rgba(230,233,236,.30);box-shadow:0 0 0 1px rgba(0,0,0,.35);transition:opacity .2s}
.hud[data-level=quiet] .hud-tab i{background:rgba(230,233,236,.15);box-shadow:none}
.hud[data-level=hidden] .hud-tab i{opacity:0}
.hud-tab.open{pointer-events:none}.hud-tab.open i{opacity:0}
/* a chip: a button as the FM-1 has it, its lamp along its top, its name, what it does here under it */
.hud-chip{position:relative;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;min-height:var(--u);padding:9px 10px 6px;border-radius:10px;
  background:rgba(14,15,18,.82);border:1px solid rgba(125,133,144,.38);box-shadow:0 2px 10px rgba(0,0,0,.45);-webkit-backdrop-filter:blur(6px);backdrop-filter:blur(6px);cursor:pointer;transition:background-color .12s,border-color .12s,box-shadow .2s}
.hud-chip .lamp{position:absolute;left:10px;right:10px;top:4px;height:3px;border-radius:2px;background:#2a2d33}
.hud-chip b{font:400 calc(var(--u) * .37)/1 "Jersey 20",ui-monospace,Menlo,monospace;letter-spacing:.07em;color:#e6e9ec;white-space:nowrap}
.hud-chip small{font:400 calc(var(--u) * .245)/1 "Jersey 15",ui-monospace,Menlo,monospace;letter-spacing:.06em;color:#8e99a6;white-space:nowrap;max-width:100%;overflow:hidden;text-overflow:ellipsis}
.hud-chip.bare small{display:none}
.hud-chip.lit .lamp{background:#fff1d6;box-shadow:0 0 6px #fff1d6}
.hud-chip.pulse .lamp{background:#fff1d6;box-shadow:0 0 6px #fff1d6;animation:hudbreath 2.25s ease-in-out infinite}
.hud-chip.pulse{border-color:rgba(255,241,214,.55);animation:hudglow 2.25s ease-in-out infinite}
.hud-chip.green.lit .lamp,.hud-chip.green.pulse .lamp{background:#5fe08a;box-shadow:0 0 6px #5fe08a}
.hud-chip.red.lit .lamp,.hud-chip.red.pulse .lamp{background:#ff4d4d;box-shadow:0 0 6px #ff4d4d}
.hud-chip.held,.hud-chip.down{background:rgba(26,48,44,.92);border-color:#7fe6d2}
.hud-chip.held b{color:#7fe6d2}
.hud-chip.locking,.hud-chip.locked{border-color:#e248c8;box-shadow:0 0 0 1px #e248c8,0 0 14px rgba(226,72,200,.55);background:rgba(40,12,36,.92)}
.hud-chip.locked b{color:#fff}.hud-chip.locked small{color:#e248c8;display:block}
@keyframes hudbreath{0%,100%{opacity:.15}50%{opacity:1}}
@keyframes hudglow{0%,100%{box-shadow:0 2px 10px rgba(0,0,0,.45)}50%{box-shadow:0 0 16px rgba(255,241,214,.35)}}
/* the two sides. Each control has its home in its side's column; the side's panel comes up behind them when the side is
   opened, and only the called controls show without it (round 2: nothing slides or moves; a called one fades in at home) */
.hud-rails{display:contents}
.hud-rail{position:fixed;top:calc(var(--sat) + 8px);bottom:calc(var(--sab) + 8px);width:var(--rw);display:flex;flex-direction:column;visibility:hidden;pointer-events:none;
  background:rgba(7,8,10,0);border:1px solid transparent;transition:background-color .18s,border-color .18s,box-shadow .18s,visibility 0s .18s}
.hud-rail.l{left:var(--sal);border-left:0;border-radius:0 14px 14px 0;--in:-1}
.hud-rail.r{right:var(--sar);border-right:0;border-radius:14px 0 0 14px;--in:1}
.hud-rail.open{visibility:visible;pointer-events:auto;background:rgba(7,8,10,.86);border-color:rgba(255,255,255,.07);box-shadow:0 0 30px rgba(0,0,0,.5);-webkit-backdrop-filter:blur(10px);backdrop-filter:blur(10px);
  transition:background-color .18s,border-color .18s,box-shadow .18s,visibility 0s}
.hud-rail .called{visibility:visible;pointer-events:auto}
.hud-rail .called.come{animation:hudcome .24s cubic-bezier(.2,.8,.2,1)}
.hud-rail .called.quiet{opacity:.8}
.hud-rail.open .hud-c:not(.called),.hud-rail.open .hud-tool{animation:hudin .18s ease-out}
.hud-rail .swiped{transform:translateX(calc(var(--in) * 56px));opacity:0;transition:transform .2s ease-in,opacity .2s ease-in}
@keyframes hudcome{from{opacity:.35;transform:translateX(calc(var(--in) * 22px))}to{opacity:1;transform:none}}
@keyframes hudin{from{opacity:0}to{opacity:1}}
@media (prefers-reduced-motion:reduce){.hud-chip.pulse,.hud-chip.pulse .lamp,.hud-tool.pulse,.hud-rail .called.come,.hud-rail.open .hud-c,.hud-rail.open .hud-tool{animation:none}.hud-rail,.hud-rail .swiped{transition:none}}
.hud-handle{position:absolute;top:50%;width:44px;height:96px;margin-top:-48px;display:flex;align-items:center;cursor:pointer}
.hud-rail.l .hud-handle{right:-44px;padding-left:8px}.hud-rail.r .hud-handle{left:-44px;padding-left:30px}
.hud-handle i{width:6px;height:44px;border-radius:3px;background:rgba(230,233,236,.28)}
/* a side over its keyboard half: it ends where the keys' tray begins, and when both show they are one panel */
.hud:not(.up) .hud-rail.kres{bottom:calc(var(--sab) + 12px + var(--hk-h,100px))}
.hud-rail.l.kup{border-bottom-right-radius:0}.hud-rail.r.kup{border-bottom-left-radius:0}
.hud-zone.bl::before,.hud-zone.br::before{content:"";position:absolute;top:-6px;bottom:-6px;z-index:-1;background:rgba(7,8,10,.86);-webkit-backdrop-filter:blur(10px);backdrop-filter:blur(10px);opacity:0;transition:opacity .18s;pointer-events:none}
.hud-zone.bl::before{left:calc(-6px - var(--sal));right:-6px;border-radius:0 14px 14px 0}
.hud-zone.br::before{right:calc(-6px - var(--sar));left:-6px;border-radius:14px 0 0 14px}
.hud.open-l:not(.up) .hud-zone.bl:has(.hk-half.on)::before,.hud.open-r:not(.up) .hud-zone.br:has(.hk-half.on)::before{opacity:1}
/* the column: the side's controls stand on its foot (nearest the thumb, and on the keys where the side has them: knobs,
   then the buttons under them, OCT), scrolled from the top when they do not fit; the tools, MORE and ALL KNOBS are the
   panel's head */
.hud-pane{flex:1;display:flex;flex-direction:column;gap:8px;padding:8px;min-height:0;overflow:hidden}
.hud-list{display:flex;flex-direction:column;gap:6px;margin:auto 0 0;min-height:0;overflow-y:auto;scrollbar-width:none;flex:0 1 auto}
.hud-list::-webkit-scrollbar{display:none}
.hud-grid{display:grid;gap:6px}
.hud-grid.two{grid-template-columns:1fr 1fr}
.hud-grid.four{grid-template-columns:repeat(4,1fr)}
.hud-grid.all.n2{grid-template-columns:1fr 1fr}.hud-grid.all.n3{grid-template-columns:repeat(3,1fr)}
.hud-grid .hud-chip{padding-left:4px;padding-right:4px;min-width:0}
.hud-slot{min-height:var(--u);pointer-events:none}
.hud-chip.small{min-height:44px;padding-top:7px;gap:2px}
.hud-chip.small b{font-size:15px}
.hud-chip.small small{font-size:10px;letter-spacing:.02em}
.hud-oct{display:grid;grid-template-columns:minmax(0,1fr) auto minmax(0,1fr);gap:6px;align-items:stretch}
.hud-octv{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;min-width:28px;color:#8e99a6;font-size:12px;text-shadow:0 1px 2px #000,0 0 6px #000}
.hud-oct .hud-chip{min-width:0;padding-left:3px;padding-right:3px}
.hud-octv b{font:400 22px/1 "Jersey 20",ui-monospace,monospace;color:#7fe6d2}
.hud-more{display:flex;align-items:center;justify-content:center;gap:8px;min-height:44px;border-radius:10px;border:1px dashed rgba(125,133,144,.45);color:#7fe6d2;font:400 16px/1 "Jersey 20",ui-monospace,monospace;letter-spacing:.1em;cursor:pointer}
.hud-more em{font-style:normal;color:#7d8590;font-size:12px}
.hud-more.back{border-style:solid;border-color:rgba(127,230,210,.35)}
.hud-head{flex:none;display:flex;flex-direction:column;gap:6px}.hud-head:empty{display:none}
.hud-pane.decked .hud-head{display:none}
.hud-foot{flex:none;order:-1;display:flex;gap:6px;justify-content:center;padding-bottom:4px;border-bottom:1px solid rgba(255,255,255,.06)}
.hud-tool{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;min-width:48px;min-height:48px;padding:4px 6px;border-radius:10px;color:#8e99a6;cursor:pointer}
.fm1 .hud-tool svg{display:block;width:22px;height:22px}
.hud-tool span{font-size:10px;letter-spacing:.1em}
.hud-tool.lit{color:#7fe6d2}
.hud-tool.pulse{color:#7fe6d2;animation:hudtool 1.6s ease-in-out infinite}
@keyframes hudtool{0%,100%{background:transparent}50%{background:rgba(127,230,210,.18)}}
.hud-tool[data-tool=exit]{color:#e6e9ec}
/* the knobs: thumbwheels; one is a tall wheel, two or three stand side by side, more in two columns (--kh from the room) */
.hud-knobs{display:grid;gap:6px;grid-auto-rows:var(--kh,64px)}
.hud-knobs.c1{grid-template-columns:minmax(0,108px)}.hud-rail.r .hud-knobs.c1{justify-content:end}
.hud-knobs.c2{grid-template-columns:1fr 1fr}.hud-knobs.c3{grid-template-columns:repeat(3,minmax(0,1fr))}
.hud-knob{position:relative;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px;min-height:48px;border-radius:12px;overflow:hidden;cursor:ns-resize;
  background:#0d0e11;border:1px solid rgba(125,133,144,.38);box-shadow:0 2px 10px rgba(0,0,0,.45)}
.hud-knob .ridges{position:absolute;inset:0;background-image:repeating-linear-gradient(180deg,rgba(230,233,236,.09) 0 2px,transparent 2px 9px);
  -webkit-mask-image:linear-gradient(90deg,transparent,#000 18%,#000 82%,transparent);mask-image:linear-gradient(90deg,transparent,#000 18%,#000 82%,transparent)}
.hud-knob::after{content:"";position:absolute;inset:0;background:linear-gradient(180deg,rgba(0,0,0,.7),transparent 26%,transparent 74%,rgba(0,0,0,.7));pointer-events:none}
.hud-knob span,.hud-knob b{position:relative;z-index:1;pointer-events:none;white-space:nowrap;max-width:94%;overflow:hidden;text-overflow:ellipsis;text-align:center}
.hud-knob.long b{white-space:normal;line-height:1.05}
.hud-knob span{font-size:11px;color:#8e99a6;letter-spacing:.1em}
.hud-knob b{font:400 calc(var(--u) * .34)/1 "Jersey 20",ui-monospace,monospace;color:#7fe6d2;letter-spacing:.06em}
.hud-knob.long b{font-size:calc(var(--u) * .27)}
.hud-knobs.c3 .hud-knob b{font-size:calc(var(--u) * .28)}.hud-knobs.c3 .hud-knob span{font-size:10px;letter-spacing:.04em}
.hud-chip.long small{font-size:calc(var(--u) * .21);letter-spacing:.03em}
.hud-knob.bare b{color:#c9ced4;font-size:calc(var(--u) * .3)}
.hud-knob.down{border-color:#7fe6d2;background:#10201d}
.hud-knob .chev{position:absolute;left:50%;width:9px;height:9px;margin-left:-5px;border:solid rgba(142,153,166,.7);border-width:2px 0 0 2px;z-index:1;pointer-events:none}
.hud-knob .chev.up{top:8px;transform:rotate(45deg)}.hud-knob .chev.dn{bottom:8px;transform:rotate(225deg)}
.hud-knob.down .chev{border-color:#7fe6d2}
.hud-knob.down .ridges{background-image:repeating-linear-gradient(180deg,rgba(127,230,210,.22) 0 2px,transparent 2px 9px)}
.hud-knob.called:not(.down){border-color:rgba(127,230,210,.55)}
.hud-deck{display:none}
.hud-pane.decked .hud-deck{display:flex;flex-direction:column;gap:6px;flex:1;min-height:0}
.hud-pane.decked .hud-list{display:none}
/* the zones for the modules */
.hud-zone{position:fixed;pointer-events:none}
.hud-zone.over{inset:0;z-index:4}
.hud-zone.bl,.hud-zone.br{bottom:calc(var(--sab) + 6px)}
.hud-zone.bl{left:calc(var(--sal) + 6px)}.hud-zone.br{right:calc(var(--sar) + 6px)}
.hud-zone.bl:empty,.hud-zone.br:empty{display:none}
/* the HUD's settings: a sheet over the middle */
.hud-sheet{position:fixed;inset:0;z-index:6;display:none;align-items:center;justify-content:center;background:rgba(0,0,0,.55);padding:calc(var(--sat) + 8px) calc(var(--sar) + 8px) calc(var(--sab) + 8px) calc(var(--sal) + 8px)}
.hud-sheet.open{display:flex}
.hud-box{width:min(560px,100%);max-height:100%;overflow-y:auto;display:flex;flex-direction:column;gap:6px;padding:10px 16px 14px;border-radius:14px;background:rgba(9,10,12,.96);border:1px solid rgba(127,230,210,.3);box-shadow:0 10px 40px rgba(0,0,0,.6)}
.hud-sets{display:grid;grid-template-columns:1fr;gap:6px}
.hud-sheethead{display:flex;align-items:center;justify-content:space-between}
.hud-sheethead h2{margin:0;font:400 24px/1 "Jersey 25",ui-monospace,monospace;letter-spacing:.12em;color:#e6e9ec}
.hud-sheethead .hud-tool{flex-direction:row;gap:6px;color:#7fe6d2}
.hud-sheethead .hud-tool span{font-size:15px}
.fm1 .hud-sheethead .hud-tool svg{width:16px;height:16px}
.hud-set{display:grid;grid-template-columns:110px 1fr;align-items:center;gap:10px}
.hud-setname{font-size:15px;color:#8e99a6;letter-spacing:.12em}
.hud-seg{display:flex;gap:4px;padding:3px;border-radius:10px;background:#141619;border:1px solid #2a2d33}
.hud-opt{flex:1;display:flex;align-items:center;justify-content:center;min-height:44px;padding:0 8px;border-radius:7px;font:400 17px/1 "Jersey 20",ui-monospace,monospace;letter-spacing:.08em;color:#8e99a6;cursor:pointer;white-space:nowrap}
.hud-opt.on{background:#7fe6d2;color:#06110f}
.hud-about{font-size:13px;color:#7d8590;letter-spacing:.06em;margin:-2px 0 4px 120px;line-height:1.3}
/* OPACITY: a slider, 44 px high, its value beside it */
.hud-slider{display:flex;align-items:center;gap:10px;min-height:44px;cursor:pointer}
.hud-track{position:relative;flex:1;height:44px;margin:0 14px}
.hud-track::before{content:"";position:absolute;left:-14px;right:-14px;top:50%;height:6px;margin-top:-3px;border-radius:3px;background:#2a2d33}
.hud-fill{position:absolute;left:-14px;top:50%;height:6px;margin-top:-3px;width:calc(var(--f,.72) * 100% + 14px);border-radius:3px;background:#7fe6d2}
.hud-thumb{position:absolute;top:50%;left:calc(var(--f,.72) * 100%);width:28px;height:28px;margin:-14px 0 0 -14px;border-radius:50%;background:#e6e9ec;border:4px solid #7fe6d2;box-shadow:0 1px 6px rgba(0,0,0,.6)}
.hud-slider.down .hud-thumb{transform:scale(1.12)}
.hud-val{min-width:56px;text-align:right;font:400 20px/1 "Jersey 20",ui-monospace,monospace;letter-spacing:.06em;color:#7fe6d2}
.hud-note{position:fixed;left:50%;bottom:calc(var(--sab) + 14px);transform:translate(-50%,10px);max-width:min(520px,80vw);padding:9px 14px;border-radius:10px;background:rgba(9,10,12,.92);border:1px solid rgba(127,230,210,.45);
  color:#e6e9ec;font-size:15px;line-height:1.35;text-align:center;letter-spacing:.06em;opacity:0;transition:opacity .25s,transform .25s;z-index:7}
.hud-note.on{opacity:1;transform:translate(-50%,0)}
/* an upright window: the picture square at the top, the controls under it, no rails */
.fm1.big.full.hud-up{place-content:start center;padding-top:env(safe-area-inset-top,0px)}
.hud.up .hud-tab,.hud.up .hud-edge,.hud.up .hud-handle{display:none}
.hud.up .hud-rails{display:flex;flex-direction:column;gap:10px;position:fixed;left:0;right:0;top:var(--pb,50vh);bottom:0;padding:10px calc(var(--sar) + 10px) calc(var(--sab) + 10px) calc(var(--sal) + 10px);overflow-y:auto;pointer-events:auto}
.hud.up .hud-rail{pointer-events:auto;position:static;width:auto;transform:none;visibility:visible;background:none;border:0;box-shadow:none;-webkit-backdrop-filter:none;backdrop-filter:none;border-radius:0}
.hud.up .hud-pane{padding:0;overflow:visible}
.hud.up .hud-list{overflow:visible;margin:0}
.hud.up .hud-rail.k{order:2}
.hud.up .hud-grid.all{grid-template-columns:repeat(6,1fr)}.hud.up .hud-grid.all.n2{grid-template-columns:1fr 1fr}
.hud.up .hud-knobs{grid-template-columns:repeat(4,1fr);grid-auto-rows:76px}
.hud.up .hud-foot{border-bottom:0;order:0}
/* (H7) upright, what is laid out under the picture can be longer than the room there (the FX deck, the keyboard up):
   a finger scrolls it, from anywhere but a knob strip or a fader (those take a vertical drag themselves) */
.hud.up .hud-rails{touch-action:pan-y;overscroll-behavior:contain}
.hud.up .hud-rails .hud-chip,.hud.up .hud-rails .hud-more,.hud.up .hud-rails .hud-tool,.hud.up .hud-rails .hud-pane,.hud.up .hud-rails .hud-list,.hud.up .hud-rails .hud-grid,.hud.up .hud-rails .hud-rail,.hud.up .hud-rails .hud-oct,.hud.up .hud-rails .hud-foot,.hud.up .hud-rails .hud-octv{touch-action:pan-y}
.hud.up .hud-rails .hud-chip *{touch-action:pan-y}
@media (max-width:600px){.hud-set{grid-template-columns:1fr}.hud-about{margin-left:0}}
/* (H7) a phone on its side: the TOUCH CONTROLS sheet fits whole; round 2: in two columns, so OPACITY fits too */
.hud .hud-box{touch-action:pan-y;overscroll-behavior:contain}
@media (max-height:460px){.hud-box{gap:4px;padding:6px 14px 8px}.hud-sheethead h2{font-size:21px}.hud-sheethead .hud-tool{min-height:44px}
  .hud-seg{padding:2px}.hud-opt{min-height:44px;font-size:16px}.hud-about{margin:-3px 0 0 120px;font-size:12px;line-height:1.1}}
@media (max-height:460px) and (min-width:600px){.hud-box{width:min(800px,100%)}.hud-sets{grid-template-columns:1fr 1fr;grid-auto-flow:row dense;column-gap:22px;row-gap:8px}
  .hud-set{grid-template-columns:92px 1fr;gap:8px}.hud-about{grid-column:1 / -1;margin:-4px 0 2px 100px}.hud-opt{padding:0 4px;letter-spacing:.05em}}
`;
