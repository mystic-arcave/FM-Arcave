// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD (touch-hud-prompts.md, H1): what a finger needs in FULL SCREEN on a touch device that the picture does
// not draw. The picture fills the window; the HUD lives in the two side areas, over the scenery, never over the FM-1's
// own 240 middle columns unless the player opens something.
//   At rest: a slim tab at the middle of each edge, nothing else (HIDDEN: not even those; the edges still work).
//   Chips: a button the game lights or makes breathe comes by itself at the buttons' edge (it goes when the light goes);
//     on entering a screen the buttons the game's context offers (prio 2, not drawn) show for a few seconds, then tuck in.
//   Rails: a tap on a tab, or a drag in from the edge, opens that side: the buttons (left) with what each does here,
//     MORE (all fourteen), OCT- / OCT+ with the octave between, and at the foot the tools (the keyboard, the HUD's
//     settings, EXIT FULL SCREEN); the knobs (right) as strips dragged up and down. A rail closes 4 s after its last
//     touch (never while a finger is on it), at a tap on its tab, or dragged back to the edge.
//   Held: a chip is held as long as the finger is on it; dragged toward the middle and let go it stays held (HELD),
//     a tap lets it go.
//   An upright window: no rails, the buttons and knobs laid out under the square picture.
// mountHud(host, api) -> hud; the contract (fed by panel.js, used by hud_fx.js, hud_keys.js, hud_hint.js) is in
// touch-hud-prompts.md, "The contract between the modules".
const NS = "http://www.w3.org/2000/svg";
export const BTN_LABEL = ["OCT -", "OCT +", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"];
export const ENC_LABEL = ["SELECT", "ALGORITHM", "KNOB 1", "KNOB 2", "KNOB 3", "KNOB 4", "PRESETS"];
const BTN_ORDER = [7, 8, 2, 6, 12, 13, 3, 4, 5, 9, 10, 11];   // (the rail's "here" list, prio being equal)
const ENC_ORDER = [2, 3, 4, 5, 0, 1, 6];
const MORE_GRID = [[0, 1], [2, 3, 4], [5, 6, 7], [8, 9, 10], [11, 12, 13]];   // (all fourteen, as the FM-1 has them)
const PREF_KEY = "fm-arcave-hud";
const PREF_DEFAULT = { level: "auto", hints: "on", keyboard: "offered", buttons: "left", size: "m" };
const CLOSE_MS = 4000, ENTRY_MS = 4000, LIT_MS = 4000, LOCK_PX = 36, EDGE_PX = 18, DETENT = 9;

// The context with no game's context yet (H2's hud_ctx.js describe() replaces this whenever a frame brings `hud`): we
// know nothing of the screen, so the rail offers the buttons most screens use and every knob, none of them "offered".
export function describeFallback() {
  const buttons = {}, knobs = {};
  for (const id of [7, 8, 2, 6, 12, 13, 0, 1]) buttons[id] = { does: "", hold: "", prio: 1 };
  for (const id of ENC_ORDER) knobs[id] = { does: "", prio: 1 };
  return { scene: "other", id: "fallback", fallback: true, modal: false, buttons, knobs, keys: 1, keysDrawn: false, oct: null, fx: null };
}

const ICON = {
  sliders: '<path d="M4 7h9M17 7h3M4 17h3M11 17h9"/><circle cx="15" cy="7" r="2.2"/><circle cx="9" cy="17" r="2.2"/>',
  exit: '<path d="M9 4v5H4M15 4v5h5M9 20v-5H4M15 20v-5h5"/>',
  close: '<path d="M6 6l12 12M18 6L6 18"/>',
};
const svgIcon = (body) => `<svg viewBox="0 0 24 24" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round">${body}</svg>`;
const div = (cls, parent, html) => { const e = document.createElement("div"); if (cls) e.className = cls; if (html !== undefined) e.innerHTML = html; if (parent) parent.appendChild(e); return e; };

export function mountHud(host, api) {
  const root = div("hud", host);
  root.setAttribute("aria-label", "Controls");
  const ev = {};
  const emit = (name, v) => { for (const fn of ev[name] || []) { try { fn(v); } catch (e) { console.error(e); } } };
  const state = { active: false, leds: [0, 0, 0, 0], places: [], ctx: null, level: "auto" };

  // ---- the player's choices, kept in the browser
  let prefs = { ...PREF_DEFAULT };
  try { Object.assign(prefs, JSON.parse(localStorage.getItem(PREF_KEY) || "{}")); } catch (e) { /* none kept */ }
  const savePrefs = () => { try { localStorage.setItem(PREF_KEY, JSON.stringify(prefs)); } catch (e) { /* not kept */ } };

  // ---- the parts: the edges, the tabs, the chips at rest, the two rails, the zones for the modules, the sheet
  const edges = { l: div("hud-edge l", root), r: div("hud-edge r", root) };
  const tabs = { l: div("hud-tab l", root, "<i></i>"), r: div("hud-tab r", root, "<i></i>") };
  const rest = div("hud-rest", root);
  const rails = div("hud-rails", root);
  const rail = { l: div("hud-rail l", rails), r: div("hud-rail r", rails) };
  const btnPane = div("hud-pane buttons"), knobPane = div("hud-pane knobs");
  const btnList = div("hud-list", btnPane), foot = div("hud-foot", btnPane);
  const knobList = div("hud-list", knobPane), deck = div("hud-deck", knobPane);
  const zones = { left: rail.l, right: rail.r, bl: div("hud-zone bl", root), br: div("hud-zone br", root), over: div("hud-zone over", root), deck };
  const sheet = div("hud-sheet", root);
  const note = div("hud-note", root);
  note.setAttribute("role", "status");
  const handles = { l: div("hud-handle", rail.l, "<i></i>"), r: div("hud-handle", rail.r, "<i></i>") };

  // which side has the buttons (BUTTONS: LEFT / RIGHT); the other has the knobs
  const bSide = () => (prefs.buttons === "right" ? "r" : "l");
  const kSide = () => (bSide() === "l" ? "r" : "l");
  const inward = (side) => (side === "l" ? 1 : -1);
  function placePanes() {
    const b = bSide(), k = kSide();
    if (btnPane.parentNode !== rail[b]) rail[b].insertBefore(btnPane, handles[b]);
    if (knobPane.parentNode !== rail[k]) rail[k].insertBefore(knobPane, handles[k]);
    root.classList.toggle("swap", b === "r");
  }

  // ---- what the player already knows: a button used while it did a thing ("GLO:SETTINGS"), kept in the browser. Its
  // chip is not offered again on entering a screen where it does the same, and the hints do not show it again (H7)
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

  // ---- buttons: every press counted, so a chip at rest, the same in the rail and a lock add up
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
  function unlock(id) { if (locked.delete(id)) press(id, false); paintChips(); renderRest(); }
  function releaseAll() {
    for (const id of [...locked]) unlock(id);
    for (let id = 0; id < 14; id++) if (holds[id]) { holds[id] = 0; api.setBtn(id, false); }
    paintChips();
  }

  // a chip: held while the finger is on it; dragged toward the middle it locks (HELD) and stays held; a tap on a
  // locked chip lets it go. Every finger its own (pointer capture), so a held chip and a knob work together
  const chips = new Map();                       // btn id -> Set of chip elements (to light them all)
  function chip(id, side, opts = {}) {
    const c = div("hud-chip hud-c" + (opts.cls ? " " + opts.cls : ""));
    c.dataset.b = id;
    c.setAttribute("role", "button");
    c.innerHTML = `<i class="lamp"></i><b></b><small></small>`;
    c.children[1].textContent = opts.name || BTN_LABEL[id];
    c.children[2].textContent = opts.does || "";
    c.dataset.does = opts.does || "";
    if (!opts.does) c.classList.add("bare");
    if ((opts.does || "").length > 10) c.classList.add("long");
    let pid = null, x0 = 0, wasLocked = false, lockedNow = false;
    c.addEventListener("pointerdown", (e) => {
      e.preventDefault(); e.stopPropagation();
      if (pid !== null) return;                  // (a second finger on the same chip: the first has it)
      pid = e.pointerId; x0 = e.clientX; lockedNow = false;
      try { c.setPointerCapture(pid); } catch (err) { /* (a synthetic pointer) */ }
      wasLocked = locked.has(id);
      if (!wasLocked) press(id, true);
      c.classList.add("down");
      fingerOn(+1);
    });
    c.addEventListener("pointermove", (e) => {
      if (e.pointerId !== pid || wasLocked || lockedNow || opts.noLock) return;
      const s = side();
      if ((e.clientX - x0) * inward(s) > LOCK_PX) { lockedNow = true; locked.add(id); c.classList.add("locking"); paintChips(); }
    });
    const end = (e) => {
      if (e.pointerId !== pid) return;
      pid = null; c.classList.remove("down", "locking");
      fingerOn(-1);
      if (wasLocked) unlock(id);
      else if (!lockedNow) press(id, false);
      renderRest();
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

  // a knob strip: dragged up (clockwise) or down, a detent every 9 px; its ridges move with the finger, like a
  // thumbwheel's. Several fingers: each strip its own
  function knob(id, opts = {}) {
    const k = div("hud-knob hud-c" + (opts.cls ? " " + opts.cls : ""));
    k.dataset.e = id;
    k.setAttribute("role", "slider"); k.setAttribute("aria-label", ENC_LABEL[id]);
    k.innerHTML = `<i class="ridges"></i><span></span><b></b><i class="chev up"></i><i class="chev dn"></i>`;
    const does = opts.does || "";
    k.children[1].textContent = does ? ENC_LABEL[id] : "";
    k.children[2].textContent = does || ENC_LABEL[id];
    if (!does) k.classList.add("bare");
    if (does.length > 9) k.classList.add("long");
    let pid = null, y0 = 0, acc = 0, shift = 0;
    k.addEventListener("pointerdown", (e) => {
      e.preventDefault(); e.stopPropagation();
      if (pid !== null) return;
      pid = e.pointerId; y0 = e.clientY; acc = 0;
      try { k.setPointerCapture(pid); } catch (err) { /* (synthetic) */ }
      k.classList.add("down"); fingerOn(+1);
    });
    k.addEventListener("pointermove", (e) => {
      if (e.pointerId !== pid) return;
      for (const c of (e.getCoalescedEvents ? e.getCoalescedEvents() : []).concat(e)) {
        const dy = c.clientY - y0; y0 = c.clientY;
        acc -= dy; shift += dy;
        const n = Math.trunc(acc / DETENT);
        if (n) { acc -= n * DETENT; turn(id, n); }
      }
      k.firstChild.style.backgroundPositionY = shift + "px";
    });
    const end = (e) => { if (e.pointerId !== pid) return; pid = null; k.classList.remove("down"); fingerOn(-1); };
    k.addEventListener("pointerup", end); k.addEventListener("pointercancel", end);
    return k;
  }

  // ---- the rails: open, close, the 4 s, never while a finger is on one
  const open = { l: false, r: false };
  let fingers = 0, closeT = { l: 0, r: 0 };
  function fingerOn(d) {
    fingers = Math.max(0, fingers + d);
    if (fingers) return;
    for (const s of ["l", "r"]) if (open[s]) armClose(s);
    if (pending) { pending = false; renderButtons(); renderKnobs(); }   // (what changed while a finger was on a control)
    renderRest();
  }
  function armClose(s) { clearTimeout(closeT[s]); if (upright) return; closeT[s] = setTimeout(() => { if (!fingers && !sheetOpen) setRail(s, false); else armClose(s); }, CLOSE_MS); }
  function setRail(s, on) {
    on = !!on && state.active;
    if (open[s] === on) { if (on) armClose(s); return; }
    open[s] = on;
    rail[s].classList.toggle("open", on); tabs[s].classList.toggle("open", on);
    if (!on && s === bSide()) { more = false; railOrder = null; renderButtons(); }
    if (on) armClose(s); else clearTimeout(closeT[s]);
    renderRest();
    emit("rail", { side: s === "l" ? "left" : "right", open: on, what: s === bSide() ? "buttons" : "knobs" });
  }
  for (const s of ["l", "r"]) {
    rail[s].addEventListener("pointerdown", () => armClose(s), true);
    // a tab, or the edge: a tap opens; a drag in from the edge opens
    for (const n of [tabs[s], edges[s]]) {
      let pid = null, x0 = 0, done = false;
      n.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); pid = e.pointerId; x0 = e.clientX; done = false; try { n.setPointerCapture(pid); } catch (err) { /* */ } });
      n.addEventListener("pointermove", (e) => { if (e.pointerId === pid && !done && (e.clientX - x0) * inward(s) > EDGE_PX) { done = true; setRail(s, true); usedAt = performance.now(); } });
      const end = (e) => { if (e.pointerId !== pid) return; pid = null; if (!done) setRail(s, !open[s]); };
      n.addEventListener("pointerup", end); n.addEventListener("pointercancel", () => { pid = null; });
    }
    // the open rail's own tab (its handle, at its inner side): a tap closes; the rail dragged back to the edge closes
    const h = handles[s];
    h.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
    h.addEventListener("pointerup", () => setRail(s, false));
    let rp = null, rx = 0;
    rail[s].addEventListener("pointerdown", (e) => { if (e.target.closest(".hud-c,.hud-tool,.hud-handle")) return; rp = e.pointerId; rx = e.clientX; try { rail[s].setPointerCapture(rp); } catch (err) { /* */ } fingerOn(+1); });
    rail[s].addEventListener("pointermove", (e) => {
      if (e.pointerId !== rp) return;
      const d = Math.min(0, (e.clientX - rx) * inward(s));
      rail[s].style.transform = d ? `translateX(${d * inward(s)}px)` : "";
    });
    const rend = (e) => {
      if (e.pointerId !== rp) return;
      rp = null; fingerOn(-1);
      const d = (e.clientX - rx) * inward(s);
      rail[s].style.transform = "";
      if (d < -40) setRail(s, false);
    };
    rail[s].addEventListener("pointerup", rend); rail[s].addEventListener("pointercancel", rend);
  }

  // ---- what the rails hold
  let more = false, allKnobs = false, pending = false, sigB = "", sigK = "";
  const ctxOr = () => state.ctx || describeFallback();
  const doesOf = (id) => (state.ctx?.buttons?.[id]?.does) || "";
  function hereButtons() {
    const c = ctxOr(), list = [];
    for (const k in c.buttons || {}) { const id = +k; if (id > 1 && c.buttons[k] && (c.buttons[k].prio || 0) > 0) list.push(id); }
    const p = (id) => c.buttons[id].prio || 0, d = (id) => (c.buttons[id].drawn ? 1 : 0);
    // (offered first; then those the picture does not draw, before those it does: a rail that cannot hold them all
    // keeps the ones a finger can get nowhere else - H7)
    return list.sort((a, b) => p(b) - p(a) || d(a) - d(b) || BTN_ORDER.indexOf(a) - BTN_ORDER.indexOf(b));
  }
  const octHere = () => { const c = ctxOr(); return c.oct !== null && c.oct !== undefined || !!(c.buttons?.[0] || c.buttons?.[1]); };
  // how many rows of chips the buttons' rail holds above OCT, MORE and the tools without anything going off the
  // window (H7: an instrument has eleven buttons that do something; on a phone on its side the rail held five rows
  // and cut PLAY and the tools off). What does not fit is under MORE, with what it does
  function rowsFit() {
    if (upright) return 99;
    const u = prefs.size === "s" ? 44 : prefs.size === "l" ? 56 : 48, row = u + 8;
    const avail = innerHeight - 16 - 16 - 58 - 8;          // (the rail's margins, its padding, the tools' row)
    const fixed = (octHere() ? row : 0) + 50;            // (OCT, MORE)
    return Math.max(1, Math.floor((avail - fixed + 6) / row));
  }
  // (while the rail is open its chips keep their places: a chip that moves up the list under the finger that just
  // used it, as FX did when it latched, is a chip the player loses)
  let railOrder = null;
  // (built again only when what it shows changed, and never under a finger: a chip taken away while held would
  // never hear its finger lift)
  function renderButtons(force) {
    const s = bSide;
    let list = more ? null : hereButtons();
    if (list && railOrder && open[bSide()] && !upright) {
      const at = (id) => { const i = railOrder.indexOf(id); return i < 0 ? 99 + list.indexOf(id) : i; };
      list.sort((a, b) => at(a) - at(b));
    }
    const fit = list ? rowsFit() * 2 : 0, cut = list && list.length > fit ? list.length - fit : 0;
    if (cut) list = list.slice(0, fit);
    const sig = JSON.stringify([list, list && list.map(doesOf), octHere() && [ctxOr().oct, doesOf(0), doesOf(1)], upright, cut, more && Object.keys(state.ctx?.buttons || {}).map(doesOf)]);
    if (sig === sigB && !force) { paintChips(); return; }
    if (fingers) { pending = true; return; }
    sigB = sig;
    if (list) railOrder = list.slice();
    btnList.textContent = "";
    if (list) {
      const g = div("hud-grid " + (upright ? "four" : "two"), btnList);
      for (const id of list) g.appendChild(chip(id, s, { does: doesOf(id) }));
      if (octHere()) btnList.appendChild(octRow(s));
      const m = div("hud-more hud-c", btnList, cut ? `MORE <em>${cut} MORE HERE</em>` : "MORE <em>ALL 14</em>");
      m.setAttribute("role", "button");
      m.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
      m.addEventListener("pointerup", () => { more = true; renderButtons(); });
    } else {
      const m = div("hud-more back hud-c", btnList, "&lsaquo; BACK");
      m.setAttribute("role", "button");
      m.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
      m.addEventListener("pointerup", () => { more = false; renderButtons(); });
      // (all fourteen as the FM-1 has them, each with what it does here when the game says)
      for (const row of MORE_GRID) {
        const g = div("hud-grid all n" + row.length, btnList);
        for (const id of row) g.appendChild(chip(id, s, { cls: "small", does: doesOf(id) }));
      }
    }
    paintChips();
  }
  function octRow(s) {
    const r = div("hud-oct", null);
    // (what OCT does is said under it only when short and not plain, as UNDERSONG's HEY! and YAY!: the octave between says the rest)
    const short = (id) => { const d = doesOf(id); return d.length <= 7 && !/^OCTAVE/.test(d) ? d : ""; };
    r.appendChild(chip(0, s, { does: short(0), noLock: true }));
    const o = ctxOr().oct, v = div("hud-octv", r);
    v.innerHTML = o === null || o === undefined ? "<span>OCT</span>" : `<span>OCT</span><b>${o > 0 ? "+" + o : o}</b>`;
    r.appendChild(chip(1, s, { does: short(1), noLock: true }));
    return r;
  }
  function renderKnobs(force) {
    const c = ctxOr(), here = [];
    for (const k in c.knobs || {}) if ((c.knobs[k]?.prio || 0) > 0) here.push(+k);
    const p = (id) => c.knobs[id].prio || 0;
    here.sort((a, b) => p(b) - p(a) || ENC_ORDER.indexOf(a) - ENC_ORDER.indexOf(b));
    const all = allKnobs || upright || !here.length || c.fallback || here.length >= 7;
    const list = all ? here.concat(ENC_ORDER.filter((id) => !here.includes(id))) : here;
    const sig = JSON.stringify([list, list.map((id) => c.knobs?.[id]?.does || ""), all, upright, !!c.fallback, here.length]);
    if (sig === sigK && !force) return;
    if (knobPane.querySelector(".hud-knob.down")) { pending = true; return; }   // (a held button's knob page follows at once; only a strip under a finger waits)
    sigK = sig;
    knobList.textContent = "";
    const g = div("hud-knobs n" + Math.min(list.length, 7), knobList);
    for (const id of list) g.appendChild(knob(id, { does: c.knobs?.[id]?.does || "" }));
    if (!c.fallback && here.length && here.length < 7 && !upright) {
      const m = div("hud-more hud-c" + (allKnobs ? " back" : ""), knobList, allKnobs ? "&lsaquo; BACK" : "ALL KNOBS <em>7</em>");
      m.setAttribute("role", "button");
      m.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
      m.addEventListener("pointerup", () => { allKnobs = !allKnobs; renderKnobs(true); });
    }
  }
  // (a module owns the knobs' side while it has something in the deck: the FX deck, H4)
  new MutationObserver(() => knobPane.classList.toggle("decked", deck.childElementCount > 0)).observe(deck, { childList: true });

  // ---- the tools at the left rail's foot: the modules' (hud.tool), then the HUD's settings, then EXIT FULL SCREEN
  function mkTool(name, svg, onTap, label) {
    const t = div("hud-tool");
    t.setAttribute("role", "button"); t.setAttribute("aria-label", label || name); t.dataset.tool = name;
    t.innerHTML = (svg.trim().startsWith("<svg") ? svg : svgIcon(svg)) + `<span>${label || name.toUpperCase()}</span>`;
    t.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
    t.addEventListener("pointerup", (e) => { e.stopPropagation(); onTap(); usedAt = performance.now(); });
    return t;
  }
  const toolSettings = mkTool("settings", ICON.sliders, () => openSheet(true), "HUD");
  const toolExit = mkTool("exit", ICON.exit, () => { releaseAll(); api.exitFull(); }, "EXIT");
  toolExit.setAttribute("aria-label", "EXIT FULL SCREEN");
  foot.append(toolSettings, toolExit);

  // ---- the chips at rest: locked ones, breathing lights, the screen's offered buttons on entry, a light come on
  const entry = new Map(), litNew = new Map(), litPend = new Map(), litOffAt = new Map(), kept = new Set();
  const LIT_STEADY = 500;
  const litNow = (v, id) => (id === 12 ? (v >> 14 & 1) | (v >> 12 & 1) : v >> id & 1);
  let shown = new Map();                         // btn id -> chip element at rest
  const drawn = (id) => !!state.ctx?.buttons?.[id]?.drawn;
  function restWanted() {
    const want = [], add = (id, why) => { if (!want.some((w) => w.id === id) && want.length < 4) want.push({ id, why }); };
    if (!state.active || upright || open[bSide()]) return [];
    for (const [id, c] of shown) if (c.classList.contains("down")) add(id, c.dataset.why || "held");
    for (const id of locked) add(id, "locked");
    const [b, , , br] = state.leds, lvl = prefs.level;
    if (lvl !== "hidden") {
      for (const id of kept) add(id, "kept");   // (a module's: FX latched, hud_fx.js)
      for (let id = 0; id < 14; id++) {
        const breath = id === 12 ? !!(b >> 15 & 1) && !(b >> 14 & 1) : !!(br >> id & 1);
        if (breath && !drawn(id)) add(id, "breath");
      }
      if (lvl === "auto") {
        const now = performance.now();
        for (const [id, t] of entry) if (t > now && !drawn(id)) add(id, "entry");   // (drawn: the picture's own, as soon as the game says)
        for (const [id, t] of litNew) if (t > now && !drawn(id)) add(id, "lit");
      }
    }
    return want;
  }
  function renderRest() {
    const want = restWanted(), s = bSide();
    rest.classList.toggle("r", s === "r");
    const keep = new Set(want.map((w) => w.id));
    for (const [id, c] of shown) if (!keep.has(id)) {
      shown.delete(id); c.classList.remove("in"); c.classList.add("out");
      setTimeout(() => c.remove(), 260);
    }
    want.forEach((w, i) => {
      let c = shown.get(w.id);
      if (!c) {
        c = chip(w.id, bSide, { does: doesOf(w.id), cls: "rest" });
        shown.set(w.id, c); rest.appendChild(c);
        requestAnimationFrame(() => requestAnimationFrame(() => c.classList.add("in")));
      }
      c.dataset.why = w.why; c.style.order = i;
      c.classList.toggle("quiet", w.why === "entry");
    });
    paintChips();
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
    if (gone) renderRest();
  }, 250);

  // ---- the HUD's settings (the player's choice of how much HUD)
  let sheetOpen = false;
  const SETS = [
    ["level", "HUD", [["auto", "AUTO"], ["quiet", "QUIET"], ["hidden", "HIDDEN"]]],
    ["hints", "HINTS", [["on", "ON"], ["off", "OFF"]]],
    ["keyboard", "KEYBOARD", [["offered", "OFFERED"], ["asked", "WHEN ASKED"]]],
    ["buttons", "BUTTONS", [["left", "LEFT"], ["right", "RIGHT"]]],
    ["size", "SIZE", [["s", "S"], ["m", "M"], ["l", "L"]]],
  ];
  const ABOUT = { auto: "CONTROLS COME WHEN NEEDED, THEN GO", quiet: "ONLY LIGHTS THAT CALL YOU SHOW A BUTTON", hidden: "NOTHING SHOWS. SWIPE IN FROM AN EDGE FOR THE CONTROLS" };
  function openSheet(on) {
    sheetOpen = on;
    sheet.classList.toggle("open", on);
    if (!on) { for (const s of ["l", "r"]) if (open[s]) armClose(s); return; }
    sheet.innerHTML = "";
    const box = div("hud-box", sheet);
    box.addEventListener("pointerdown", (e) => e.stopPropagation());
    const head = div("hud-sheethead", box, "<h2>TOUCH CONTROLS</h2>");
    const x = mkTool("close", ICON.close, () => openSheet(false), "DONE");
    head.appendChild(x);
    for (const [key, name, opts] of SETS) {
      const row = div("hud-set", box);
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
      if (key === "level") div("hud-about", box).textContent = ABOUT[prefs.level] || "";
    }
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
    placePanes();
  }
  function setPref(key, value) {
    if (prefs[key] === value) return;
    prefs[key] = value; savePrefs();
    if (key === "level" && value === "hidden") hiddenNote(true);
    applyPrefs(); renderButtons(true); renderKnobs(true); renderRest();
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
      more = false; allKnobs = false; renderButtons(true); renderKnobs(true); renderRest();
    }
    const r = api.screenRect(), mid = r.height;     // (the FM-1's 240 columns are as wide as the picture is tall)
    const sl = Math.max(0, r.left + (r.width - mid) / 2), sr = Math.max(0, innerWidth - (sl + mid));
    root.style.setProperty("--sidel", sl + "px"); root.style.setProperty("--sider", sr + "px");
    root.style.setProperty("--side", Math.min(sl, sr) + "px");
    root.style.setProperty("--pb", Math.round(r.bottom) + "px");
  }
  addEventListener("resize", () => requestAnimationFrame(layout));
  if (window.visualViewport) visualViewport.addEventListener("resize", () => requestAnimationFrame(layout));
  // (the picture changes shape after a resize, when the game draws its new margin: the sides measured again then)
  if (window.ResizeObserver && host.querySelector("canvas")) new ResizeObserver(() => requestAnimationFrame(layout)).observe(host.querySelector("canvas"));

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
      // context, which says what the picture draws; not a light that blinks with the beat (back too soon to count
      // again), and not when several come on at once: that is a new screen lighting its buttons, which the
      // context's offered chips cover)
      const rising = [];
      for (let id = 0; id < 14; id++) {
        const was = lit(old[0], id), is = lit(b, id);
        if (!is && was) litOffAt.set(id, now);
        if (is && !was && now - (litOffAt.get(id) ?? -1e9) > 1500 && now - entered > 600) rising.push(id);
        if (!is && litNew.has(id)) litNew.delete(id);
        if (!is) litPend.delete(id);
      }
      // (H7: only a button the game's context says does something here; a light on a button that does nothing here,
      // as the dish's four effect lights are, is the picture's business, not a call)
      if (state.ctx && rising.length && rising.length <= 2) for (const id of rising) if ((state.ctx.buttons?.[id]?.prio || 0) > 0) litPend.set(id, now);
      paintChips();
      if (old[3] !== state.leds[3] || old[0] !== state.leds[0]) renderRest();
      emit("leds", state.leds);
    },
    places(list) { state.places = list; emit("places", list); },
    ctx(c) {
      state.ctx = c || null;
      const id = c ? c.id + "|" + c.scene : null;
      // (a new screen: the entry chips; MORE and ALL KNOBS go back to the short lists - but not under an open rail, where
      // the finer id changes as Rock rolls about the room and took MORE away from the finger reading it: H7)
      if (id !== lastId) {
        lastId = id; offerEntry();
        if (!open[kSide()]) allKnobs = false;
        if (!open[bSide()]) { more = false; railOrder = null; }
      }
      renderButtons(); renderKnobs(); renderRest();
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
    // where a button's chip is now (at rest, or in an open rail), else where it would come: the buttons' tab
    chipRect(id) {
      for (const c of chips.get(id) || []) {
        if (!c.isConnected || c.classList.contains("out")) continue;
        const r = c.getBoundingClientRect(), inRail = c.closest(".hud-rail");
        const seen = inRail ? upright || open[inRail.classList.contains("l") ? "l" : "r"] : true;
        if (r.width && seen) return r;
      }
      return tabs[bSide()].getBoundingClientRect();
    },
    press: (id, down) => press(id, down),
    // a key played from the HUD (hud_keys.js): the api's counted hold, and "used" as the contract has it
    key(k, down) { api.setKey(k, down); if (down) { usedAt = performance.now(); emit("used", { what: "key", id: k }); } },
    turn: (enc, n) => turn(enc, n),
    rail(side, on) { const s = side === "left" || side === "l" ? "l" : side === "right" || side === "r" ? "r" : side === "buttons" ? bSide() : kSide(); setRail(s, on); },
    railOpen: (side) => open[side === "left" ? "l" : side === "right" ? "r" : side === "buttons" ? bSide() : kSide()],
    settings: (on) => openSheet(on !== false),
    usedAt: () => usedAt,
    releaseAll,
    // (for the modules: an event of their own on the hud, e.g. hud_fx.js's "oct"; a chip kept at rest while a module says so)
    emit: (name, v) => emit(name, v),
    keep(id, on) { if (on === kept.has(id)) return; if (on) kept.add(id); else kept.delete(id); renderRest(); },
    // (H7) the player has used this button where it did what it does now: no entry chip for it, no hint
    knows: (id) => knowsNow(id),
    forgetKnown() { known.clear(); try { localStorage.removeItem(KNOWN_KEY); } catch (e) { /* */ } },
  };
  function offerEntry() {
    entry.clear();
    const c = state.ctx;
    if (!c || !state.active || prefs.level !== "auto") { renderRest(); return; }
    const until = performance.now() + ENTRY_MS;
    for (const k in c.buttons || {}) { const b = c.buttons[k]; if (b && b.prio >= 2 && !b.drawn && !knowsNow(+k)) entry.set(+k, until); }
    renderRest();
  }

  applyPrefs(); renderButtons(); renderKnobs();
  return hud;
}

export const HUD_CSS = `
.hud{position:fixed;inset:0;z-index:5;pointer-events:none;display:none;--u:48px;--sal:env(safe-area-inset-left,0px);--sar:env(safe-area-inset-right,0px);--sat:env(safe-area-inset-top,0px);--sab:env(safe-area-inset-bottom,0px);
  --rw:clamp(164px,calc(var(--side,200px) - 8px),232px);font:400 16px/1 "Jersey 15",ui-monospace,Menlo,monospace;letter-spacing:.06em;color:#e6e9ec;-webkit-user-select:none;user-select:none;-webkit-touch-callout:none;cursor:default}
.hud.on{display:block}
.hud[data-size=s]{--u:44px}.hud[data-size=l]{--u:56px}
.hud *{box-sizing:border-box;touch-action:none}
.hud-edge,.hud-tab,.hud-rail,.hud-rest .hud-chip,.hud-sheet.open,.hud-zone.bl,.hud-zone.br{pointer-events:auto}
.hud-edge{position:fixed;top:0;bottom:0;width:calc(${EDGE_PX}px + var(--sal))}
.hud-edge.l{left:0}.hud-edge.r{right:0;width:calc(${EDGE_PX}px + var(--sar))}
.hud-tab{position:fixed;top:50%;width:44px;height:104px;margin-top:-52px;display:flex;align-items:center;transition:opacity .2s}
.hud-tab.l{left:var(--sal);padding-left:4px}.hud-tab.r{right:var(--sar);justify-content:flex-end;padding-right:4px}
.hud-tab i{display:block;width:6px;height:56px;border-radius:3px;background:rgba(230,233,236,.30);box-shadow:0 0 0 1px rgba(0,0,0,.35)}
.hud[data-level=quiet] .hud-tab i{background:rgba(230,233,236,.15);box-shadow:none}
.hud[data-level=hidden] .hud-tab i{opacity:0}
.hud-tab.open{opacity:0;pointer-events:none}
/* the chips at rest: a column at the buttons' edge, round the middle */
.hud-rest{position:fixed;top:0;bottom:0;left:calc(var(--sal) + 48px);display:flex;flex-direction:column;justify-content:center;gap:10px;pointer-events:none}
.hud-rest.r{left:auto;right:calc(var(--sar) + 48px);align-items:flex-end}
.hud-rest .hud-chip{min-width:78px;transform:translateX(-24px);opacity:0;transition:transform .24s cubic-bezier(.2,.8,.2,1),opacity .24s}
.hud-rest.r .hud-chip{transform:translateX(24px)}
.hud-rest .hud-chip.in{transform:none;opacity:1}
.hud-rest .hud-chip.in.quiet{opacity:.8}
.hud-rest .hud-chip.out{transform:translateX(-30px) scale(.9);opacity:0;pointer-events:none}
.hud-rest.r .hud-chip.out{transform:translateX(30px) scale(.9)}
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
@media (prefers-reduced-motion:reduce){.hud-chip.pulse,.hud-chip.pulse .lamp,.hud-tool.pulse{animation:none}.hud-rest .hud-chip,.hud-rail{transition:none}}
/* the rails */
.hud-rails{display:contents}
.hud-rail{position:fixed;top:calc(var(--sat) + 8px);bottom:calc(var(--sab) + 8px);width:var(--rw);display:flex;flex-direction:column;
  background:rgba(7,8,10,.86);-webkit-backdrop-filter:blur(10px);backdrop-filter:blur(10px);border:1px solid rgba(255,255,255,.07);box-shadow:0 0 30px rgba(0,0,0,.5);
  transition:transform .2s cubic-bezier(.2,.8,.2,1),visibility 0s .2s;visibility:hidden}
.hud-rail.l{left:var(--sal);border-left:0;border-radius:0 14px 14px 0;transform:translateX(calc(-100% - var(--sal) - 4px))}
.hud-rail.r{right:var(--sar);border-right:0;border-radius:14px 0 0 14px;transform:translateX(calc(100% + var(--sar) + 4px))}
.hud-rail:not(.open){pointer-events:none}   /* (a closing rail catches nothing while it slides away) */
.hud-rail.open{transform:none;visibility:visible;transition:transform .2s cubic-bezier(.2,.8,.2,1),visibility 0s}
.hud-handle{position:absolute;top:50%;width:44px;height:96px;margin-top:-48px;display:flex;align-items:center;cursor:pointer}
.hud-rail.l .hud-handle{right:-44px;padding-left:8px}.hud-rail.r .hud-handle{left:-44px;padding-left:30px}
.hud-handle i{width:6px;height:44px;border-radius:3px;background:rgba(230,233,236,.28)}
/* (H7) the list is centred in the rail while it fits, and scrolls from its top when it does not (never cut off at
   the top, as a centred column that overflows is); the tools' row stays at the foot */
.hud-pane{flex:1;display:flex;flex-direction:column;gap:8px;padding:8px;min-height:0;overflow:hidden}
.hud-list{display:flex;flex-direction:column;gap:6px;margin:auto 0;min-height:0;overflow-y:auto;scrollbar-width:none;flex:0 1 auto}
.hud-list::-webkit-scrollbar{display:none}
.hud-foot{flex:none}
.hud-grid{display:grid;gap:6px}
.hud-grid.two{grid-template-columns:1fr 1fr}
.hud-grid.four{grid-template-columns:repeat(4,1fr)}
.hud-grid.all.n2{grid-template-columns:1fr 1fr}.hud-grid.all.n3{grid-template-columns:repeat(3,1fr)}
.hud-grid .hud-chip{padding-left:4px;padding-right:4px;min-width:0}
.hud-chip.small{min-height:44px;padding-top:7px;gap:2px}
.hud-chip.small b{font-size:15px}
.hud-chip.small small{font-size:10px;letter-spacing:.02em}
.hud-oct{display:grid;grid-template-columns:minmax(0,1fr) auto minmax(0,1fr);gap:6px;align-items:stretch}
.hud-octv{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;min-width:28px;color:#8e99a6;font-size:12px}
.hud-oct .hud-chip{min-width:0;padding-left:3px;padding-right:3px}
.hud-octv b{font:400 22px/1 "Jersey 20",ui-monospace,monospace;color:#7fe6d2}
.hud-more{display:flex;align-items:center;justify-content:center;gap:8px;min-height:44px;border-radius:10px;border:1px dashed rgba(125,133,144,.45);color:#7fe6d2;font:400 16px/1 "Jersey 20",ui-monospace,monospace;letter-spacing:.1em;cursor:pointer}
.hud-more em{font-style:normal;color:#7d8590;font-size:12px}
.hud-more.back{border-style:solid;border-color:rgba(127,230,210,.35)}
.hud-kicker{font-size:12px;color:#7d8590;letter-spacing:.14em;padding:4px 2px 0}
.hud-foot{display:flex;gap:6px;justify-content:center;padding-top:4px;border-top:1px solid rgba(255,255,255,.06)}
.hud-tool{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;min-width:48px;min-height:48px;padding:4px 6px;border-radius:10px;color:#8e99a6;cursor:pointer}
.fm1 .hud-tool svg{display:block;width:22px;height:22px}
.hud-tool span{font-size:10px;letter-spacing:.1em}
.hud-tool.lit{color:#7fe6d2}
.hud-tool.pulse{color:#7fe6d2;animation:hudtool 1.6s ease-in-out infinite}
@keyframes hudtool{0%,100%{background:transparent}50%{background:rgba(127,230,210,.18)}}
.hud-tool[data-tool=exit]{color:#e6e9ec}
/* the knob strips: a thumbwheel each, its ridges move with the finger */
.hud-pane.knobs .hud-list{flex:1;min-height:0;justify-content:center}
.hud-knobs{display:grid;grid-template-columns:1fr 1fr;gap:6px;flex:1;min-height:0;max-height:360px;grid-auto-rows:minmax(64px,1fr)}
.hud-knobs.n1,.hud-knobs.n2{max-height:220px}.hud-knobs.n3,.hud-knobs.n4{max-height:300px}
.hud-knobs.n1{grid-template-columns:1fr}
.hud-knob{position:relative;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4px;min-height:64px;border-radius:12px;overflow:hidden;cursor:ns-resize;
  background:#0d0e11;border:1px solid rgba(125,133,144,.38)}
.hud-knob .ridges{position:absolute;inset:0;background-image:repeating-linear-gradient(180deg,rgba(230,233,236,.09) 0 2px,transparent 2px 9px);
  -webkit-mask-image:linear-gradient(90deg,transparent,#000 18%,#000 82%,transparent);mask-image:linear-gradient(90deg,transparent,#000 18%,#000 82%,transparent)}
.hud-knob::after{content:"";position:absolute;inset:0;background:linear-gradient(180deg,rgba(0,0,0,.7),transparent 26%,transparent 74%,rgba(0,0,0,.7));pointer-events:none}
.hud-knob span,.hud-knob b{position:relative;z-index:1;pointer-events:none;white-space:nowrap;max-width:94%;overflow:hidden;text-overflow:ellipsis;text-align:center}
.hud-knob.long b{white-space:normal;line-height:1.05}
.hud-knob span{font-size:11px;color:#8e99a6;letter-spacing:.1em}
.hud-knob b{font:400 calc(var(--u) * .34)/1 "Jersey 20",ui-monospace,monospace;color:#7fe6d2;letter-spacing:.06em}
.hud-knob.long b{font-size:calc(var(--u) * .27)}
.hud-chip.long small{font-size:calc(var(--u) * .21);letter-spacing:.03em}
.hud-knob.bare b{color:#c9ced4;font-size:calc(var(--u) * .3)}
.hud-knob.down{border-color:#7fe6d2;background:#10201d}
.hud-knob .chev{position:absolute;left:50%;width:9px;height:9px;margin-left:-5px;border:solid rgba(142,153,166,.7);border-width:2px 0 0 2px;z-index:1;pointer-events:none}
.hud-knob .chev.up{top:8px;transform:rotate(45deg)}.hud-knob .chev.dn{bottom:8px;transform:rotate(225deg)}
.hud-knob.down .chev{border-color:#7fe6d2}
.hud-knob.down .ridges{background-image:repeating-linear-gradient(180deg,rgba(127,230,210,.22) 0 2px,transparent 2px 9px)}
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
.hud-note{position:fixed;left:50%;bottom:calc(var(--sab) + 14px);transform:translate(-50%,10px);max-width:min(520px,80vw);padding:9px 14px;border-radius:10px;background:rgba(9,10,12,.92);border:1px solid rgba(127,230,210,.45);
  color:#e6e9ec;font-size:15px;line-height:1.35;text-align:center;letter-spacing:.06em;opacity:0;transition:opacity .25s,transform .25s;z-index:7}
.hud-note.on{opacity:1;transform:translate(-50%,0)}
/* an upright window: the picture square at the top, the controls under it, no rails */
.fm1.big.full.hud-up{place-content:start center;padding-top:env(safe-area-inset-top,0px)}
.hud.up .hud-tab,.hud.up .hud-edge,.hud.up .hud-rest,.hud.up .hud-handle{display:none}
.hud.up .hud-rails{display:flex;flex-direction:column;gap:10px;position:fixed;left:0;right:0;top:var(--pb,50vh);bottom:0;padding:10px calc(var(--sar) + 10px) calc(var(--sab) + 10px) calc(var(--sal) + 10px);overflow-y:auto;pointer-events:auto}
.hud.up .hud-rail{pointer-events:auto;position:static;width:auto;transform:none;visibility:visible;background:none;border:0;box-shadow:none;-webkit-backdrop-filter:none;backdrop-filter:none;border-radius:0}
.hud.up .hud-pane{padding:0;overflow:visible}
.hud.up .hud-list{overflow:visible;margin:0}
.hud.up .hud-rail.r{order:2}.hud.up.swap .hud-rail.l{order:2}
.hud.up .hud-grid.all{grid-template-columns:repeat(6,1fr)}.hud.up .hud-grid.all.n2{grid-template-columns:1fr 1fr}
.hud.up .hud-knobs{grid-template-columns:repeat(4,1fr);grid-auto-rows:76px;max-height:none}
.hud.up .hud-pane.knobs .hud-list{flex:none}
.hud.up .hud-foot{border-top:0}
/* (H7) upright, what is laid out under the picture can be longer than the room there (the FX deck, the keyboard up):
   a finger scrolls it, from anywhere but a knob strip or a fader (those take a vertical drag themselves) */
.hud.up .hud-rails{touch-action:pan-y;overscroll-behavior:contain}
.hud.up .hud-rails .hud-chip,.hud.up .hud-rails .hud-more,.hud.up .hud-rails .hud-tool,.hud.up .hud-rails .hud-pane,.hud.up .hud-rails .hud-list,.hud.up .hud-rails .hud-grid,.hud.up .hud-rails .hud-rail,.hud.up .hud-rails .hud-oct,.hud.up .hud-rails .hud-foot,.hud.up .hud-rails .hud-octv{touch-action:pan-y}
.hud.up .hud-rails .hud-chip *{touch-action:pan-y}
@media (max-width:600px){.hud-set{grid-template-columns:1fr}.hud-about{margin-left:0}}
/* (H7) a phone on its side: the TOUCH CONTROLS sheet fits whole (it was cut off at SIZE at 844 x 390); a finger can
   still scroll it where a window is lower yet */
.hud .hud-box{touch-action:pan-y;overscroll-behavior:contain}
@media (max-height:460px){.hud-box{gap:4px;padding:6px 14px 8px}.hud-sheethead h2{font-size:21px}.hud-sheethead .hud-tool{min-height:44px}
  .hud-seg{padding:2px}.hud-opt{min-height:44px;font-size:16px}.hud-about{margin:-3px 0 0 120px;font-size:12px;line-height:1.1}}
`;
