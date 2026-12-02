// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's FX deck, its held buttons and the keys' octave (touch-hud-prompts.md, H4), attached to the HUD
// (web/emu/hud.js) by attach(hud). The rule book is docs/FX.md; everything is read back from the game (ctx.fx, made by
// hud_ctx.js from the game's own state), never assumed:
//   The FX chip. Pressed, a ring runs round its edge for the 500 ms that latch; when the game says it latched, the chip
//     lights and says LATCHED, its lamp flashing on every firing of the effect (the game's clock, frame.clock), and it
//     stays at the buttons' edge while the latch is on. A tap on the lit chip unlatches (the game's own rule: a short
//     press); while that finger is down the chip already says UNLATCH. A hold where a knob turned neither latches nor
//     unlatches (the game's rule): the ring goes back and the chip tells what the game did.
//   The FX deck. While FX is held (a finger on its chip, or the chip locked by dragging it inward), the knobs' side
//     becomes the effect's seven controls with their own names: EFFECT (PRESETS: the name large, the twelve as dots,
//     scrubbed or tapped), HOW OFTEN (SELECT: the six steps), STRENGTH (KNOB 1), the effect's two qualities (KNOB 2,
//     KNOB 3), VOLUME (KNOB 4), GLITCH (ALGORITHM), each a fader filled to its value. Let go of FX and it goes.
//   Held buttons. Every chip whose button does something when held (ctx.buttons[id].hold) has a small hold mark; held,
//     its mark fills and the chip says what holding does (QUICK MIX, SHAPE KNOBS, MUSIC ROOM ...). Where holding gives
//     the knobs other work (an instrument's SEL / ENV / FX / LFO / SEQ / ARP, GLO's quick mix), the knobs' side opens by
//     itself with their new names while it is held.
//   The octave. hud.state.oct = { oct, here, down, up } and the event hud.on("oct", fn) whenever it changes (the
//     keyboard, hud_keys.js, shows the same); hud.octPair() makes a small OCT- [octave] OCT+ to put beside the keys.
//     In UNDERSONG OCT- and OCT+ say HEY! and YAY!.
import { FX_NAMES, FX_RATES, FX_QUAL } from "./hud_ctx.js";

const E = { SELECT: 0, ALGO: 1, K1: 2, K2: 3, K3: 4, K4: 5, PRESETS: 6 };
const DIV_T = [768, 384, 192, 96, 48, 24];     // (SELECT's steps in the clock's ticks: ac_sheet.h FX_DIV_T, TICKS_BEAT 96)
const LATCH_MS = 500;                            // (ac_sheet.h FX_HOLD)
const HOLD_MS = { "LATCH": LATCH_MS, "MUSIC ROOM": 1500, "ERASE ALL": 3000 };   // (how long a hold takes, where the game says)
const DECK_AFTER = 160, DETENT = 9, SCRUB_PX = 8;
const NS = "http://www.w3.org/2000/svg";
const div = (cls, parent, html) => { const e = document.createElement("div"); if (cls) e.className = cls; if (html !== undefined) e.innerHTML = html; if (parent) parent.appendChild(e); return e; };

export function attach(hud) {
  if (!document.getElementById("hud-fx-css")) document.head.appendChild(Object.assign(document.createElement("style"), { id: "hud-fx-css", textContent: FX_CSS }));
  const root = hud.zone("over").parentNode, deckZone = hud.zone("deck");
  const ctx = () => hud.state.ctx;
  const fx = () => (ctx() && ctx().fx) || null;
  const fxOn = () => { const f = fx(); return !!(f && f.can); };

  // ---- the chips: a hold mark and a ring each; pressed, what holding does
  const press = new Map();                       // chip -> { pid, t0, id, latched, knobs, opened, timer }
  function decorate(c) {
    if (c.dataset.hfx) return;
    c.dataset.hfx = "1";
    const s = document.createElementNS(NS, "svg");
    s.setAttribute("class", "hfx-ring"); s.setAttribute("aria-hidden", "true");
    s.innerHTML = '<rect x="1" y="1" rx="9" ry="9" pathLength="100"/>';
    c.appendChild(s);
    const m = document.createElement("i"); m.className = "hfx-mark"; c.appendChild(m);
    c.addEventListener("pointerdown", (e) => down(c, e));
    c.addEventListener("pointerup", (e) => up(c, e));
    c.addEventListener("pointercancel", (e) => up(c, e));
    paintOne(c);
  }
  const holdOf = (id) => (ctx()?.buttons?.[id]?.hold) || "";
  function down(c, e) {
    if (press.has(c)) return;
    const id = +c.dataset.b, f = fx();
    const p = { pid: e.pointerId, t0: performance.now(), id, latched: id === 2 && !!(f && f.can && f.latched), knobs: JSON.stringify(ctx()?.knobs || {}), opened: false, timer: 0, done: false };
    press.set(c, p);
    const hold = holdOf(id), ms = HOLD_MS[hold] || 450;
    if (c.classList.contains("locked")) { paintOne(c); return; }   // (a tap on a locked chip lets it go: no hold to show)
    if (hold && !p.latched) {
      c.style.setProperty("--hold-ms", ms + "ms");
      c.classList.add("hfx-holding");
      requestAnimationFrame(() => c.classList.add("hfx-run"));
      p.timer = setTimeout(() => { p.done = true; paintOne(c); }, ms);
    } else if (p.latched) p.timer = setTimeout(() => { p.done = true; paintOne(c); }, LATCH_MS);
    paintOne(c);
  }
  function up(c, e) {
    const p = press.get(c);
    if (!p || p.pid !== e.pointerId) return;
    clearTimeout(p.timer); press.delete(c);
    c.classList.remove("hfx-holding", "hfx-run");
    if (p.opened && !c.classList.contains("locked")) setTimeout(() => { if (!anyHeldOpening()) hud.rail("knobs", false); }, 350);
    paintOne(c);
  }
  const anyHeldOpening = () => [...press.values()].some((p) => p.opened) || deckShown;
  // what a chip says, small, under its name (hud.js paints c.dataset.does; HELD while locked)
  function label(c) {
    const id = +c.dataset.b, p = press.get(c), f = fx(), b = ctx()?.buttons?.[id];
    const does = b ? b.does : (c.dataset.orig ?? c.dataset.does);
    if (id === 2 && f && f.can) {
      if (p && p.latched) return p.done ? "LATCHED" : "UNLATCH";
      if (f.latched) return "LATCHED";
      if (p && f.turned) return "SETTING";
      if (p && p.done) return "LATCH";
      return does || "EFFECT";
    }
    if (p && p.done && b && b.hold) return b.hold;
    if (!does && b && b.hold) return b.hold;   // (a button that only does something held: what holding does)
    return does || "";
  }
  function paintOne(c) {
    const id = +c.dataset.b, f = fx(), b = ctx()?.buttons?.[id];
    if (c.dataset.orig === undefined) c.dataset.orig = c.dataset.does || "";
    const want = label(c);
    if (c.dataset.does !== want) {
      c.dataset.does = want;
      const small = c.children[2];
      if (small && !c.classList.contains("locked")) small.textContent = want;
      c.classList.toggle("bare", !want && !c.classList.contains("locked"));
      c.classList.toggle("long", want.length > 10);
    }
    const latched = id === 2 && !!(f && f.can && f.latched);
    const p = press.get(c);
    c.classList.toggle("hfx-latched", latched);
    c.classList.toggle("hfx-unlatching", !!(latched && p && p.latched && !p.done));
    c.classList.toggle("hfx-hasHold", !!(b && b.hold));   // (MORE's small chips too, now they say what they do: H7)
    c.classList.toggle("hfx-done", !!(p && p.done && !latched && !(id === 2 && f && f.turned)));
    if (id === 2 && p && !p.latched && f && f.turned) c.classList.remove("hfx-run");   // (a knob turned: it will not latch)
  }
  function paintAll() {
    for (const c of root.querySelectorAll(".hud-chip[data-b]")) { decorate(c); paintOne(c); }
  }
  new MutationObserver((ms) => {
    for (const m of ms) for (const n of m.addedNodes) {
      if (n.nodeType !== 1) continue;
      if (n.matches?.(".hud-chip[data-b]")) decorate(n);
      for (const c of n.querySelectorAll?.(".hud-chip[data-b]") || []) decorate(c);
    }
  }).observe(root, { childList: true, subtree: true });

  // ---- a held button whose hold gives the knobs other work: the knobs' side opens while it is held
  function heldPages() {
    for (const [c, p] of press) {
      if (p.opened || p.id === 2 && fxOn()) continue;   // (FX: the deck does it)
      if (performance.now() - p.t0 < 200) continue;
      if (JSON.stringify(ctx()?.knobs || {}) !== p.knobs && !hud.railOpen("knobs")) { hud.rail("knobs", true); p.opened = true; }
    }
  }

  // ---- the FX deck
  let deckShown = false, deckOpened = false, heldSince = 0, deckEl = null, keepT = 0;
  const local = {};                              // enc -> { v, until } a value shown ahead of the game while a finger sets it
  const want = { [E.PRESETS]: null, [E.SELECT]: null }, sent = { [E.PRESETS]: { t: 0, from: -1 }, [E.SELECT]: { t: 0, from: -1 } };
  function deckWanted() {
    const f = fx();
    if (!hud.state.active || !f || !f.can || !f.held) { heldSince = 0; return false; }
    if (!heldSince) heldSince = performance.now();
    return deckShown || performance.now() - heldSince >= DECK_AFTER;   // (a tap fires the effect: no deck flashing past)
  }
  function syncDeck() {
    const on = deckWanted();
    if (on && !deckShown) {
      deckShown = true;
      deckEl = buildDeck(); deckZone.appendChild(deckEl);
      if (!hud.railOpen("knobs")) { hud.rail("knobs", true); deckOpened = true; }
      clearInterval(keepT); keepT = setInterval(() => { if (deckShown && hud.railOpen("knobs")) hud.rail("knobs", true); pump(); }, 40);
    } else if (!on && deckShown) {
      deckShown = false; clearInterval(keepT);
      want[E.PRESETS] = want[E.SELECT] = null;
      if (deckEl) { deckEl.remove(); deckEl = null; }
      if (deckOpened) { deckOpened = false; if (![...press.values()].some((p) => p.opened)) hud.rail("knobs", false); }
    }
    if (deckShown) paintDeck();
  }
  // PRESETS and SELECT move one step a frame whatever the turn (fx_input): a choice further away is walked to, a step
  // at a time, each sent when the game has shown the last
  function pump() {
    const f = fx();
    if (!f || !f.held) return;
    const now = performance.now();
    for (const enc of [E.PRESETS, E.SELECT]) {
      const w = want[enc];
      if (w === null) continue;
      const cur = enc === E.PRESETS ? f.effect : f.rate;
      if (cur === w) { want[enc] = null; continue; }
      const s = sent[enc];
      if (s.from === cur && now - s.t < 180) continue;
      const dir = enc === E.PRESETS ? ((w - cur + 12) % 12 <= 6 ? 1 : -1) : Math.sign(w - cur);
      s.t = now; s.from = cur;
      hud.turn(enc, dir);
    }
  }
  const shownEffect = () => want[E.PRESETS] ?? fx().effect;
  const shownRate = () => want[E.SELECT] ?? fx().rate;
  function valueOf(enc) {
    const l = local[enc], f = fx();
    if (l && (l.down || performance.now() < l.until)) return l.v;
    return { [E.K1]: f.strength, [E.K2]: f.q2, [E.K3]: f.q1, [E.K4]: f.volume, [E.ALGO]: f.glitch }[enc];
  }

  // a row of steps (the twelve effects, the six rates): tapped or scrubbed sideways it chooses that one; dragged up or
  // down it steps (up the next, as a knob turned clockwise)
  function stepper(cls, enc, n, name) {
    const el = div("hfx-step hud-c " + cls);
    el.dataset.e = enc;
    el.setAttribute("role", "slider"); el.setAttribute("aria-label", name);
    el.innerHTML = `<span>${name}</span><b></b><div class="hfx-dots">${"<i></i>".repeat(n)}</div>`;
    const dots = el.querySelector(".hfx-dots");
    let pid = null, x0 = 0, y0 = 0, mode = "", acc = 0;
    const pick = (x) => { const r = dots.getBoundingClientRect(); return Math.max(0, Math.min(n - 1, Math.floor((x - r.left) / r.width * n))); };
    const cur = () => (enc === E.PRESETS ? shownEffect() : shownRate());
    const setTo = (v) => { if (v !== cur() || want[enc] !== null) { want[enc] = v; pump(); paintDeck(); } };
    el.addEventListener("pointerdown", (e) => {
      e.preventDefault(); e.stopPropagation();
      if (pid !== null) return;
      pid = e.pointerId; x0 = e.clientX; y0 = e.clientY; mode = ""; acc = 0;
      try { el.setPointerCapture(pid); } catch (err) { /* (synthetic) */ }
      el.classList.add("down");
    });
    el.addEventListener("pointermove", (e) => {
      if (e.pointerId !== pid) return;
      hud.rail("knobs", true);                   // (never closes under a finger)
      const dx = e.clientX - x0, dy = e.clientY - y0;
      if (!mode && Math.hypot(dx, dy) > SCRUB_PX) mode = Math.abs(dx) >= Math.abs(dy) ? "x" : "y";
      if (mode === "x") setTo(pick(e.clientX));
      else if (mode === "y") {
        acc -= e.clientY - y0; y0 = e.clientY;
        const k = Math.trunc(acc / (DETENT * 2));
        if (k) {
          acc -= k * DETENT * 2;
          setTo(enc === E.PRESETS ? ((cur() + k) % 12 + 12) % 12 : Math.max(0, Math.min(5, cur() + k)));
        }
      }
    });
    const end = (e) => {
      if (e.pointerId !== pid) return;
      pid = null; el.classList.remove("down");
      if (!mode && e.type === "pointerup") setTo(pick(e.clientX));   // (a tap: that one)
    };
    el.addEventListener("pointerup", end); el.addEventListener("pointercancel", end);
    return el;
  }
  // a fader: dragged up (clockwise) or down, a detent every 9 px, 5 a detent (fx_input), filled to its value
  function fader(enc, knobName, cls) {
    const el = div("hfx-fader hud-c " + (cls || ""));
    el.dataset.e = enc;
    el.setAttribute("role", "slider"); el.setAttribute("aria-label", knobName);
    el.innerHTML = `<i class="hfx-fill"></i><span>${knobName}</span><b></b><em></em>`;
    let pid = null, y0 = 0, acc = 0;
    el.addEventListener("pointerdown", (e) => {
      e.preventDefault(); e.stopPropagation();
      if (pid !== null) return;
      pid = e.pointerId; y0 = e.clientY; acc = 0;
      try { el.setPointerCapture(pid); } catch (err) { /* (synthetic) */ }
      local[enc] = { v: valueOf(enc), down: true, until: 0 };
      el.classList.add("down");
    });
    el.addEventListener("pointermove", (e) => {
      if (e.pointerId !== pid) return;
      hud.rail("knobs", true);
      for (const c of (e.getCoalescedEvents ? e.getCoalescedEvents() : []).concat(e)) {
        acc -= c.clientY - y0; y0 = c.clientY;
        const k = Math.trunc(acc / DETENT);
        if (!k) continue;
        acc -= k * DETENT;
        const l = local[enc], v = Math.max(0, Math.min(100, l.v + k * 5));
        if (v !== l.v) { hud.turn(enc, k); l.v = v; paintDeck(); }
      }
    });
    const end = (e) => {
      if (e.pointerId !== pid) return;
      pid = null; el.classList.remove("down");
      if (local[enc]) { local[enc].down = false; local[enc].until = performance.now() + 500; }
    };
    el.addEventListener("pointerup", end); el.addEventListener("pointercancel", end);
    return el;
  }
  function buildDeck() {
    const d = div("hfx-deck");
    d.setAttribute("aria-label", "FX");
    d.appendChild(stepper("eff", E.PRESETS, 12, "PRESETS"));
    d.appendChild(stepper("rate", E.SELECT, 6, "SELECT"));
    const g = div("hfx-faders", d);
    g.appendChild(fader(E.K1, "KNOB 1")); g.appendChild(fader(E.K2, "KNOB 2"));
    g.appendChild(fader(E.K3, "KNOB 3")); g.appendChild(fader(E.K4, "KNOB 4"));
    g.appendChild(fader(E.ALGO, "ALGORITHM", "wide"));
    return d;
  }
  function paintDeck() {
    if (!deckEl || !fx()) return;
    const f = fx(), k = shownEffect(), q = FX_QUAL[k] || [f.q1Name, f.q2Name], r = shownRate();
    const set = (sel, text) => { const n = deckEl.querySelector(sel); if (n && n.textContent !== text) n.textContent = text; };
    set(".eff b", FX_NAMES[k] || f.name); set(".rate b", FX_RATES[r] || f.rateName);
    deckEl.querySelectorAll(".eff .hfx-dots i").forEach((n, i) => n.classList.toggle("on", i === k));
    deckEl.querySelectorAll(".rate .hfx-dots i").forEach((n, i) => { n.classList.toggle("on", i === r); n.classList.toggle("past", i < r); });
    const names = { [E.K1]: "STRENGTH", [E.K2]: q[1], [E.K3]: q[0], [E.K4]: "VOLUME", [E.ALGO]: "GLITCH" };
    for (const el of deckEl.querySelectorAll(".hfx-fader")) {
      const enc = +el.dataset.e, v = valueOf(enc) ?? 0;
      if (el.children[2].textContent !== names[enc]) el.children[2].textContent = names[enc];
      el.children[2].classList.toggle("long", names[enc].length > 8);
      el.children[3].textContent = v;
      el.firstChild.style.height = v + "%";
    }
    deckEl.classList.toggle("latched", !!f.latched);
  }

  // ---- the beat: a latched effect fires on the game's clock (frame.clock, ticks Q8; SELECT's step); its chips flash
  let lastFire = -1, beatT = 0;
  function beat() {
    requestAnimationFrame(beat);
    const f = fx();
    if (!f || !f.can || !f.latched || !hud.state.active) { lastFire = -1; return; }
    const last = window.__fm && window.__fm.last;
    if (!last || typeof last.clock !== "number") return;
    const n = Math.floor((last.clock >>> 0) / (DIV_T[f.rate] * 256));
    if (n === lastFire) return;
    const first = lastFire < 0;
    lastFire = n;
    if (first) return;
    for (const c of root.querySelectorAll(".hud-chip.hfx-latched")) c.classList.add("hfx-beat");
    clearTimeout(beatT); beatT = setTimeout(() => { for (const c of root.querySelectorAll(".hfx-beat")) c.classList.remove("hfx-beat"); }, Math.min(140, (DIV_T[f.rate] / 96) * 250));
  }
  if (!matchMedia("(prefers-reduced-motion: reduce)").matches) requestAnimationFrame(beat);

  // ---- the octave, shared with the keyboard
  let octSig = "";
  const octPairs = new Set();
  function syncOct() {
    const c = ctx(), b = c?.buttons || {};
    const o = { oct: c && c.oct !== undefined ? c.oct : null, here: !!(b[0] || b[1]) || (c && c.oct !== null && c.oct !== undefined), down: b[0]?.does || "", up: b[1]?.does || "" };
    const sig = JSON.stringify(o);
    if (sig === octSig) return;
    octSig = sig; hud.state.oct = o;
    for (const el of octPairs) paintOct(el);
    hud.emit?.("oct", o);
  }
  const octText = (v) => (v === null || v === undefined ? "" : v > 0 ? "+" + v : String(v));
  const shortDoes = (d) => (d.length <= 7 && !/^OCTAVE/.test(d) ? d : "");
  function paintOct(el) {
    const o = hud.state.oct || { oct: null, here: false, down: "", up: "" };
    el.classList.toggle("none", !o.here);
    el.querySelector(".hfx-octv b").textContent = octText(o.oct);
    el.querySelector(".d small").textContent = shortDoes(o.down);
    el.querySelector(".u small").textContent = shortDoes(o.up);
  }
  // a small OCT- [octave] OCT+ for the keyboard's side (hud_keys.js); each half held as long as its finger is on it
  hud.octPair = function octPair() {
    const el = div("hfx-oct");
    el.innerHTML = '<div class="hfx-ob d hud-c" role="button" aria-label="OCT -"><b>OCT -</b><small></small></div><div class="hfx-octv"><span>OCT</span><b></b></div><div class="hfx-ob u hud-c" role="button" aria-label="OCT +"><b>OCT +</b><small></small></div>';
    for (const [sel, id] of [[".d", 0], [".u", 1]]) {
      const bt = el.querySelector(sel);
      let pid = null;
      bt.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); if (pid !== null) return; pid = e.pointerId; try { bt.setPointerCapture(pid); } catch (err) { /* */ } bt.classList.add("down"); hud.press(id, true); });
      const end = (e) => { if (e.pointerId !== pid) return; pid = null; bt.classList.remove("down"); hud.press(id, false); };
      bt.addEventListener("pointerup", end); bt.addEventListener("pointercancel", end);
    }
    octPairs.add(el); paintOct(el);
    new MutationObserver(() => { if (!el.isConnected) octPairs.delete(el); }).observe(document.body, { childList: true, subtree: true });
    return el;
  };

  // ---- fed
  function update() {
    syncOct();
    const f = fx();
    hud.keep(2, !!(f && f.can && f.latched && hud.state.active));
    paintAll(); heldPages(); syncDeck();
  }
  hud.on("ctx", update);
  hud.on("active", (on) => { if (!on) { for (const [c] of press) up(c, { pointerId: press.get(c).pid }); } update(); });
  hud.on("leds", () => { if (deckShown || press.size) { heldPages(); syncDeck(); } });
  setInterval(() => { if (hud.state.active && (heldSince || press.size)) { heldPages(); syncDeck(); } }, 60);
  update();
  return { syncDeck, paintAll };
}

export const FX_CSS = `
/* the hold mark: a small ring at a chip's top right; held, it fills */
.hud .hfx-mark{display:none;position:absolute;right:6px;top:8px;width:8px;height:8px;border-radius:50%;border:1.5px solid rgba(142,153,166,.75);pointer-events:none}
.hud .hud-chip.hfx-hasHold .hfx-mark{display:block}
.hud .hud-chip.hfx-done .hfx-mark,.hud .hud-chip.hfx-latched .hfx-mark{background:#7fe6d2;border-color:#7fe6d2}
/* the ring round a chip's edge: fills over the hold */
.fm1 .hud svg.hfx-ring{display:block;position:absolute;inset:-1px;width:calc(100% + 2px);height:calc(100% + 2px);overflow:visible;pointer-events:none}
.hud .hfx-ring rect{width:calc(100% - 2px);height:calc(100% - 2px);fill:none;stroke:#7fe6d2;stroke-width:3;stroke-dasharray:100 100;stroke-dashoffset:100;opacity:0;transition:stroke-dashoffset .18s ease-out,opacity .18s}
.hud .hud-chip.hfx-holding .hfx-ring rect{opacity:1}
.hud .hud-chip.hfx-holding.hfx-run .hfx-ring rect{stroke-dashoffset:0;transition:stroke-dashoffset var(--hold-ms,500ms) linear,opacity .1s}
.hud .hud-chip.hfx-done .hfx-ring rect{opacity:0;transition:opacity .25s}
.hud .hud-chip.hfx-done small{color:#7fe6d2}
/* FX latched: lit teal, LATCHED, the lamp flashing on each firing */
.hud .hud-chip.hfx-latched{background:rgba(18,52,47,.94);border-color:#7fe6d2;box-shadow:0 0 0 1px rgba(127,230,210,.5),0 0 14px rgba(127,230,210,.28)}
.hud .hud-chip.hfx-latched b{color:#7fe6d2}
.hud .hud-chip.hfx-latched small{color:#cdf7ee}
.hud .hud-chip.hfx-latched .lamp{background:#7fe6d2;box-shadow:0 0 6px #7fe6d2;opacity:.45;transition:opacity .25s}
.hud .hud-chip.hfx-latched.hfx-beat .lamp{opacity:1;transition:none}
.hud .hud-chip.hfx-latched.hfx-beat{box-shadow:0 0 0 1px #7fe6d2,0 0 22px rgba(127,230,210,.55);transition:none}
.hud .hud-chip.hfx-latched.locked{border-color:#e248c8;box-shadow:0 0 0 1px #e248c8,0 0 14px rgba(226,72,200,.55);background:rgba(40,12,36,.92)}
.hud .hud-chip.hfx-latched.locked b{color:#fff}
.hud .hud-chip.hfx-latched.hfx-unlatching{background:rgba(14,15,18,.86);border-color:rgba(125,133,144,.6);box-shadow:none}
.hud .hud-chip.hfx-latched.hfx-unlatching b,.hud .hud-chip.hfx-latched.hfx-unlatching small{color:#e6e9ec}
.hud .hud-chip.hfx-latched.hfx-unlatching .lamp{opacity:.15}
/* the deck: the knobs' side while FX is held; never wider than the scenery beside the FM-1's screen (the game's own
   helpers slide in at that screen's edges) */
.hud .hud-rail:has(.hud-pane.decked){width:max(136px,min(var(--rw),calc(var(--side,200px) - 2px)))}
.hud.up .hud-rail:has(.hud-pane.decked){width:auto}
.hud .hud-pane.decked{justify-content:flex-start}
.hfx-deck{display:flex;flex-direction:column;gap:6px;flex:1;min-height:0;max-height:420px;margin:auto 0;container-type:inline-size}
.hfx-step,.hfx-fader{position:relative;border-radius:11px;background:#0d0e11;border:1px solid rgba(125,133,144,.38);cursor:ns-resize;overflow:hidden}
.hfx-step{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;padding:6px 8px 8px;min-height:62px}
.hfx-step.rate{min-height:50px}
.hfx-step span,.hfx-fader span{font-size:11px;color:#8e99a6;letter-spacing:.1em;pointer-events:none}
.hfx-step b{font:400 calc(var(--u) * .5)/1 "Jersey 25","Jersey 20",ui-monospace,monospace;letter-spacing:.08em;color:#7fe6d2;white-space:nowrap;pointer-events:none}
.hfx-step.rate b{font:400 calc(var(--u) * .36)/1 "Jersey 20",ui-monospace,monospace;color:#e6e9ec}
.hfx-dots{display:flex;align-self:stretch;justify-content:space-between;padding:4px 2px 0}
.hfx-dots i{flex:1;display:flex;justify-content:center}
.hfx-dots i::before{content:"";width:6px;height:6px;border-radius:50%;background:#2f333a}
.hfx-dots i.on::before{background:#7fe6d2;box-shadow:0 0 6px #7fe6d2;transform:scale(1.35)}
.hfx-step.rate .hfx-dots i::before{width:100%;height:4px;border-radius:2px;margin:0 2px}
.hfx-step.rate .hfx-dots i.past::before{background:#3d5a55}
.hfx-step.rate .hfx-dots i.on::before{transform:none}
.hfx-step.down,.hfx-fader.down{border-color:#7fe6d2;background:#10201d}
.hfx-faders{display:grid;grid-template-columns:1fr 1fr;gap:6px;flex:1;min-height:0;grid-auto-rows:minmax(50px,1fr)}
.hfx-fader{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;min-height:50px}
.hfx-fader.wide{grid-column:1 / -1}
.hfx-fader .hfx-fill{position:absolute;left:0;right:0;bottom:0;height:0;background:linear-gradient(0deg,rgba(127,230,210,.22),rgba(127,230,210,.10));border-left:4px solid #7fe6d2;pointer-events:none;transition:height .08s}
.hfx-fader b,.hfx-fader span,.hfx-fader em{text-shadow:0 1px 2px #000,0 0 6px #000}
.hfx-fader b{position:relative;font:400 calc(var(--u) * .33)/1 "Jersey 20",ui-monospace,monospace;letter-spacing:.06em;color:#e6e9ec;white-space:nowrap;max-width:96%;overflow:hidden;text-overflow:ellipsis;pointer-events:none}
.hfx-fader b.long{font-size:calc(var(--u) * .27)}
.hfx-fader span{position:relative}
.hfx-fader em{position:relative;font-style:normal;font-size:12px;color:#7fe6d2;letter-spacing:.06em;pointer-events:none}
.hfx-fader.down b{color:#7fe6d2}
/* (H7) upright: the five faders in one row, so the deck takes less of the room under the picture */
.hud.up .hfx-deck{max-height:none}
.hud.up .hfx-faders{grid-template-columns:repeat(5,minmax(0,1fr));grid-auto-rows:64px}
.hud.up .hfx-fader.wide{grid-column:auto}
.hud.up .hfx-fader b,.hud.up .hfx-fader b.long{font-size:13px;letter-spacing:.02em}
/* the octave beside the keys */
.hfx-oct{display:grid;grid-template-columns:minmax(44px,1fr) auto minmax(44px,1fr);gap:4px;align-items:stretch;pointer-events:auto}
.hfx-oct.none{display:none}
.hfx-ob{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;min-height:44px;padding:4px;border-radius:10px;background:rgba(14,15,18,.82);border:1px solid rgba(125,133,144,.38);cursor:pointer}
.hfx-ob b{font:400 15px/1 "Jersey 20",ui-monospace,monospace;color:#e6e9ec;letter-spacing:.06em}
.hfx-ob small{font-size:11px;color:#8e99a6}
.hfx-ob small:empty{display:none}
.hfx-ob.down{background:rgba(26,48,44,.92);border-color:#7fe6d2}
.hfx-octv{display:flex;flex-direction:column;align-items:center;justify-content:center;min-width:28px;color:#8e99a6;font-size:11px}
.hfx-octv b{font:400 20px/1 "Jersey 20",ui-monospace,monospace;color:#7fe6d2}
/* a narrow deck (a small phone): the names smaller, whole */
@container (max-width:170px){.hfx-fader b,.hfx-fader b.long{font-size:13px;letter-spacing:.02em}.hfx-fader span{font-size:10px}.hfx-step.rate b{font-size:15px}}
@media (prefers-reduced-motion:reduce){.hud .hfx-ring rect,.hfx-fader .hfx-fill{transition:none}}
`;
