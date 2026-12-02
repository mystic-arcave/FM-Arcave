// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's keyboard (touch-hud-prompts.md, H5): the FM-1's two rows of pill keys for a finger in FULL SCREEN,
// split in two halves, one at the lower left and one at the lower right of the window, the middle left free.
//   The halves: the bottom row's sixteen keys eight and eight, the top row's eleven above them where they sit on the
//     FM-1 (between their neighbours; F#4, the one over the split, ends the left half). In an upright window the two
//     halves lie one above the other across the foot of the window.
//   Played as the panel's keys are: the first key sounds at touch-down, a finger slid along plays each key it comes
//     onto (along a row and between the rows, and from one half to the other), every finger on its own, and nothing
//     stays down when a finger leaves. Where the keys type (ctx.keys 2) a finger holds the key it landed on and no other.
//     A finger that lands on the keyboard never reaches the picture.
//   The look: the panel's keys (light pills below, dark above, a slit light in each that shows the game's key lights),
//     see-through at rest (lights stay bright), solid under a finger and for 2 s after.
//   Comes and goes: the KEYS tool at the buttons rail's foot shows or hides it; where the keys play and the picture
//     draws none, the tool pulses, and the first time on such a screen a small KEYS chip comes at the lower left for a
//     few seconds (not with KEYBOARD: WHEN ASKED, and the chip only with HUD: AUTO). The player's choice is kept per
//     kind of screen (ctx.scene). A half folds away while the rail on its side is open and comes back after; the chips
//     at rest move up so it never covers one.
//   The octave: where it means something (ctx.oct not null), OCT- and OCT+ with the octave between them above the left
//     half, pressed through hud.press (until H4's own piece, which may replace it).
// attach(hud) is called by panel.js; hud.keyboard is left for the other modules (the hints): { shown(), set(on), tool, chip }.
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];
const BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25];
const MEM_KEY = "fm-arcave-hud-keys";            // { scene: 1 shown | 0 hidden }, the player's choice per kind of screen
const SETTLE_MS = 1200, SOLID_MS = 2000, CHIP_MS = 5000, STEP_PX = 6, GAP = 3, VGAP = 4, EDGE = 6, MID_FREE = 100;
const SIZE = { s: 0.9, m: 1, l: 1.15 };
// the keyboard as an icon: pills are round-capped strokes, four below and three above between them
const ICON = '<svg viewBox="0 0 24 24" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="2.6" stroke-linecap="round"><path d="M4.5 14v5M9.5 14v5M14.5 14v5M19.5 14v5M7 5v4.5M12 5v4.5M17 5v4.5"/></svg>';

// where every key sits in its half, in pitches (p) and rows: [key, half, row (0 top, 1 bottom), centre in pitches]
const KEYS = [];
WHITE.forEach((k, i) => KEYS.push([k, i < 8 ? 0 : 1, 1, (i % 8) + 0.5]));
BLACK.forEach((k) => { const i = WHITE.indexOf(k + 1); KEYS.push([k, i <= 8 ? 0 : 1, 0, i <= 8 ? i : i - 8]); });

const div = (cls, parent, html) => { const e = document.createElement("div"); if (cls) e.className = cls; if (html !== undefined) e.innerHTML = html; if (parent) parent.appendChild(e); return e; };

export function attach(hud) {
  if (hud.keyboard) return hud.keyboard;
  const api = hud.api, zl = hud.zone("bl"), zr = hud.zone("br"), root = zl.parentNode;
  document.head.appendChild(Object.assign(document.createElement("style"), { textContent: KEYS_CSS }));

  // ---- the parts: two halves of keys, the octave above the left, the KEYS chip
  const halves = [div("hk-half l", zl), div("hk-half r", zr)];
  // the octave above the left half: the FX module's OCT- [octave] OCT+ (hud.octPair, the same piece the HUD uses
  // everywhere), so there is one octave pair and one look (H7); this file's own pair only if that module is missing
  const shared = typeof hud.octPair === "function";
  const octBox = shared ? div("hk-oct shared") : div("hk-oct", null, `<div class="hk-ob" data-b="0"><b>OCT -</b></div><div class="hk-ov"><span>OCT</span><b></b></div><div class="hk-ob" data-b="1"><b>OCT +</b></div>`);
  if (shared) octBox.appendChild(hud.octPair());
  zl.insertBefore(octBox, halves[0]);
  const chip = div("hk-chip", zl, ICON + "<b>KEYS</b><small>SHOW KEYBOARD</small>");
  chip.setAttribute("role", "button");
  const els = new Array(27);
  for (const [k, h, row] of KEYS) {
    const e = div("hk-key " + (row ? "w" : "b"), halves[h], "<i></i>");
    e.dataset.hk = k;
    els[k] = e;
  }
  for (const h of halves) h.setAttribute("aria-label", "Keys");

  // ---- the geometry: the pitch, the rows' height, each half's place (worked out again when the window changes)
  let geo = null;
  function layout() {
    const W = innerWidth, H = innerHeight, up = H > W, f = SIZE[hud.pref("size")] || 1;
    let p, rowH;
    if (up) {                                    // (upright: each half the window's width, one above the other)
      p = Math.floor((W - 2 * EDGE) / 8.5);
      rowH = Math.round(Math.max(44, Math.min(56, p * 1.1)));
    } else {
      const want = Math.max(40, Math.min(56, H * 0.06)) * f + GAP;
      const room = ((W - MID_FREE) / 2 - EDGE) / 8.5;   // (the left half is half a key wider: F#4 over the split)
      p = Math.floor(Math.min(want, room));
      rowH = Math.round(Math.max(44, Math.min(60, H * 0.125)) * Math.min(f, 1.1));
    }
    const kw = p - GAP;
    geo = { p, kw, rowH, up };
    halves.forEach((h, i) => {
      h.style.width = (i === 0 ? 8.5 * p : 8 * p) + "px";
      h.style.height = (2 * rowH + VGAP) + "px";
    });
    for (const [k, h, row, c] of KEYS) {
      const e = els[k];
      e.style.left = (c * p - kw / 2) + "px"; e.style.width = kw + "px";
      e.style.top = (row ? rowH + VGAP : 0) + "px"; e.style.height = rowH + "px";
      e.style.borderRadius = Math.min(kw, rowH) / 2 + "px";
    }
    root.classList.toggle("hk-up", up);
    root.style.setProperty("--hk-h", (2 * rowH + VGAP) + "px");
    root.style.setProperty("--hk-w", (8.5 * p) + "px");
    paintPlace();
  }
  addEventListener("resize", () => requestAnimationFrame(layout));
  if (window.visualViewport) visualViewport.addEventListener("resize", () => requestAnimationFrame(layout));

  // ---- shown or not: the player's choice per kind of screen, folded for a rail, hidden where the keys do nothing
  let mem = {};
  try { mem = JSON.parse(localStorage.getItem(MEM_KEY) || "{}") || {}; } catch (e) { /* none kept */ }
  const saveMem = () => { try { localStorage.setItem(MEM_KEY, JSON.stringify(mem)); } catch (e) { /* not kept */ } };
  const sceneOf = () => hud.state.ctx?.scene || "none";
  let askedHere = null;                          // (the kind of screen, ctx.scene, where the player asked for it: shown there even
                                                 // if the keys do nothing or the picture is the keys, as long as that screen lasts;
                                                 // H7: it was the exact ctx.id, and the dish's next stage took the keyboard away)
  const want = () => mem[sceneOf()] === 1;
  const railOpen = { l: false, r: false };
  let shown = false, folded = [false, false];
  function visible() {
    const c = hud.state.ctx;
    // (where the keys do nothing, or the picture is itself the keys - drawn keys, the road's lanes, the geode - it
    // comes only when asked for there: H7, the keyboard laid over the dish's own keys was two keyboards in one place)
    return hud.state.active && want() && !(c && (c.keys === 0 || c.keysDrawn || (c.keysBy && c.keysBy !== "air")) && askedHere !== c.scene);
  }
  function setShown(on) {
    mem[sceneOf()] = on ? 1 : 0; saveMem();
    askedHere = on ? hud.state.ctx?.scene ?? null : null;
    chipUntil = 0;
    paint();
  }
  function paint() {
    const v = visible();
    const f = [v && railOpen.l, v && railOpen.r];
    if (v !== shown || f[0] !== folded[0] || f[1] !== folded[1]) {
      if (v && !shown) layout();                 // (measured again as it comes: the window may have changed since, H7)
      shown = v; folded = f;
      halves.forEach((h, i) => {
        const on = v && !f[i];
        if (!on) letGoHalf(i);
        h.classList.toggle("on", on);
        h.classList.toggle("folded", v && f[i]);
      });
    }
    tool.lit(v);
    offer();
    paintOct();
    paintPlace();
  }

  // ---- the tool, the offer (the tool pulses; the first time on a screen, the KEYS chip)
  const tool = hud.tool("keys", ICON, () => {
    const on = !visible();
    setShown(on);
    if (on) hud.rail("buttons", false);        // (so it is seen at once: the buttons' rail would fold its half)
  });
  tool.el.setAttribute("aria-label", "KEYBOARD");
  let chipUntil = 0;
  const chipSeen = new Set();                    // (the screens the chip came on this visit)
  function offered() {
    const c = hud.state.ctx;
    // (H7: not where the picture is the keys or the air is, the course and the cave, where a tap over Rock is the jump
    // and the hints show that; not on the title, where PLAY wakes Rock)
    return !!c && hud.state.active && c.keys === 1 && !c.keysDrawn && !c.keysBy && c.scene !== "title" && hud.pref("keyboard") !== "asked" && !visible();
  }
  // (H7: the chip only once a screen has settled for a moment: the course's first second, Rock waking, plays keys
  // and then the air takes over, and the chip came and went at once)
  let ctxId = null, ctxSince = 0;
  function offer() {
    const o = offered();
    tool.pulse(o);
    const c = hud.state.ctx, sc = sceneOf(), now = performance.now();
    if ((c?.id ?? null) !== ctxId) { ctxId = c?.id ?? null; ctxSince = now; }
    if (o && now - ctxSince < SETTLE_MS) { clearTimeout(offer.s); offer.s = setTimeout(offer, SETTLE_MS - (now - ctxSince) + 20); }
    else if (o && !chipSeen.has(sc) && !(sc in mem) && hud.pref("level") === "auto" && !railOpen[bSide()]) {
      chipSeen.add(sc); chipUntil = performance.now() + CHIP_MS;
      clearTimeout(offer.t); offer.t = setTimeout(paintChip, CHIP_MS + 20);
    }
    if (!o || !c) chipUntil = 0;
    paintChip();
  }
  function paintChip() {
    const on = chipUntil > performance.now() && offered() && !railOpen.l;
    chip.classList.toggle("on", on);
    paintPlace();
  }
  chip.addEventListener("pointerdown", (e) => { e.preventDefault(); e.stopPropagation(); });
  chip.addEventListener("pointerup", (e) => { e.stopPropagation(); setShown(true); });
  const bSide = () => (hud.pref("buttons") === "right" ? "r" : "l");

  // ---- the octave above the left half: OCT- and OCT+ held through the HUD's own press, the octave between
  const octV = octBox.querySelector(".hk-ov b") || document.createElement("b");
  for (const b of octBox.querySelectorAll(".hk-ob")) {
    const id = +b.dataset.b;
    let pid = null;
    b.addEventListener("pointerdown", (e) => {
      e.preventDefault(); e.stopPropagation();
      if (pid !== null) return;
      pid = e.pointerId; try { b.setPointerCapture(pid); } catch (err) { /* (synthetic) */ }
      b.classList.add("down"); hud.press(id, true); solid(0, true);
    });
    const end = (e) => { if (e.pointerId !== pid) return; pid = null; b.classList.remove("down"); hud.press(id, false); solid(0, false); };
    b.addEventListener("pointerup", end); b.addEventListener("pointercancel", end); b.addEventListener("lostpointercapture", end);
  }
  function paintOct() {
    const c = hud.state.ctx, o = c && c.oct !== null && c.oct !== undefined ? c.oct : null;
    // (not while the buttons' rail is open, on either side: it has OCT- and OCT+ of its own)
    const on = shown && !folded[0] && o !== null && !geo?.up && !railOpen[bSide()];
    octBox.classList.toggle("on", on);
    if (o !== null) octV.textContent = o > 0 ? "+" + o : String(o);
    // (what OCT does here when it is not the octave: UNDERSONG's HEY! and YAY!, the title's LANGUAGE)
    const d0 = c?.buttons?.[0]?.does || "", d1 = c?.buttons?.[1]?.does || "";
    octBox.classList.toggle("other", !!d0 && !/^OCTAVE/.test(d0) || !!d1 && !/^OCTAVE/.test(d1));
  }

  // ---- the chips at rest move up over the keyboard (it never covers one); the hints can ask where it is
  function paintPlace() {
    const h = geo ? 2 * geo.rowH + VGAP : 0;
    const left = shown && !folded[0] ? h + (octBox.classList.contains("on") ? 52 : 0) : chip.classList.contains("on") ? 56 : 0;
    const right = shown && !folded[1] ? h : 0;
    root.style.setProperty("--hk-bl", left ? left + EDGE + 6 + "px" : "0px");
    root.style.setProperty("--hk-br", right ? right + EDGE + 6 + "px" : "0px");
    root.classList.toggle("hk-on", shown);
  }

  // ---- playing: every finger its own; a key at touch-down; slid, each key it comes onto; up, nothing left down
  const fingers = new Map();                     // pointerId -> { k (held, or -1), x, y, half, typed }
  const down = new Array(27).fill(0);            // (fingers on each key here: what the light under them shows)
  function hold(k, on) {
    down[k] = Math.max(0, down[k] + (on ? 1 : -1));
    els[k].classList.toggle("down", down[k] > 0);
    if (hud.key) hud.key(k, on); else api.setKey(k, on);
  }
  // the key at a point of the window: each key owns its slot (its pitch wide, its row high, half the gaps each side)
  function keyAt(x, y) {
    if (!geo) return -1;
    for (let h = 0; h < 2; h++) {
      if (!halves[h].classList.contains("on")) continue;
      const r = halves[h].getBoundingClientRect();
      const lx = x - r.left, ly = y - r.top;
      if (lx < -GAP || ly < -VGAP || lx > r.width + GAP || ly > r.height + VGAP) continue;
      const row = ly < geo.rowH + VGAP / 2 ? 0 : 1, c = lx / geo.p;
      for (const [k, hh, rr, kc] of KEYS) if (hh === h && rr === row && Math.abs(c - kc) <= 0.5) return k;
      return -1;
    }
    return -1;
  }
  const solidT = [0, 0], solidN = [0, 0];
  function solid(h, on) {
    solidN[h] = Math.max(0, solidN[h] + (on ? 1 : -1));
    clearTimeout(solidT[h]);
    if (solidN[h]) halves[h].classList.add("solid");
    else solidT[h] = setTimeout(() => { halves[h].classList.remove("solid"); octBox.classList.remove("solid"); }, SOLID_MS);
    if (h === 0) octBox.classList.toggle("solid", true);
  }
  halves.forEach((half, h) => {
    half.addEventListener("pointerdown", (e) => {
      e.preventDefault(); e.stopPropagation();
      if (fingers.has(e.pointerId) || e.button > 0) return;
      try { half.setPointerCapture(e.pointerId); } catch (err) { /* (synthetic) */ }
      let k = keyAt(e.clientX, e.clientY);
      if (k < 0) k = nearest(h, e.clientX, e.clientY);     // (a finger between two keys plays the nearer)
      const typed = hud.state.ctx?.keys === 2;
      fingers.set(e.pointerId, { k, x: e.clientX, y: e.clientY, half: h, typed });
      if (k >= 0) hold(k, true);
      solid(h, true);
    });
    half.addEventListener("pointermove", (e) => {
      const f = fingers.get(e.pointerId);
      if (!f || f.typed) return;
      for (const c of (e.getCoalescedEvents ? e.getCoalescedEvents() : []).concat(e)) strokeTo(f, c.clientX, c.clientY);
    });
    const end = (e) => {
      const f = fingers.get(e.pointerId);
      if (!f) return;
      fingers.delete(e.pointerId);
      if (f.k >= 0) hold(f.k, false);
      solid(f.half, false);
    };
    half.addEventListener("pointerup", end); half.addEventListener("pointercancel", end); half.addEventListener("lostpointercapture", end);
    half.addEventListener("contextmenu", (e) => e.preventDefault());
  });
  // between two of its places every key on the line is passed over (pressed, let go), so a quick stroke misses none
  function strokeTo(f, x, y) {
    const steps = Math.max(1, Math.ceil(Math.hypot(x - f.x, y - f.y) / STEP_PX));
    for (let i = 1; i <= steps; i++) {
      const k = keyAt(f.x + (x - f.x) * i / steps, f.y + (y - f.y) * i / steps);
      if (k !== f.k) { if (f.k >= 0) hold(f.k, false); if (k >= 0) hold(k, true); f.k = k; }
    }
    f.x = x; f.y = y;
  }
  function nearest(h, x, y) {
    let best = -1, bd = 1e9;
    for (const [k, hh] of KEYS) {
      if (hh !== h) continue;
      const r = els[k].getBoundingClientRect(), dx = Math.max(r.left - x, 0, x - r.right), dy = Math.max(r.top - y, 0, y - r.bottom), d = dx * dx + dy * dy;
      if (d < bd) { bd = d; best = k; }
    }
    return bd <= 14 * 14 ? best : -1;
  }
  function letGoHalf(h) {
    for (const [id, f] of fingers) if (f.half === h) {
      fingers.delete(id);
      if (f.k >= 0) hold(f.k, false);
      solid(h, false);
      try { halves[h].releasePointerCapture(id); } catch (err) { /* gone */ }
    }
  }
  function letGoAll() { letGoHalf(0); letGoHalf(1); }
  addEventListener("blur", letGoAll);
  document.addEventListener("visibilitychange", () => { if (document.hidden) letGoAll(); });

  // ---- the lights: the game's key lights in the slits (lit, dim), as the panel's keys
  function paintLeds() {
    const [, k, dim] = hud.state.leds;
    for (let i = 0; i < 27; i++) {
      const lit = !!(k >> i & 1);
      els[i].classList.toggle("lit", lit); els[i].classList.toggle("dim", !lit && !!(dim >> i & 1));
    }
  }

  // ---- fed by the HUD
  hud.on("active", (on) => { if (on) { layout(); } else { letGoAll(); askedHere = null; } paint(); });
  hud.on("leds", paintLeds);
  hud.on("ctx", (c) => {
    if (askedHere !== null && c?.scene !== askedHere) askedHere = null;
    paint();
  });
  hud.on("pref", ({ key }) => { if (key === "size") layout(); paint(); });
  hud.on("rail", ({ side, open }) => {
    const s = side === "left" ? "l" : "r";
    railOpen[s] = open;
    paint();
  });
  setInterval(() => { if (chip.classList.contains("on") && chipUntil <= performance.now()) paintChip(); }, 500);

  layout(); paintLeds(); paint();
  hud.keyboard = {
    shown: () => shown,
    set: (on) => setShown(!!on),
    tool: tool.el,
    chip,
    keyAt,
  };
  return hud.keyboard;
}

export const KEYS_CSS = `
.hud .hud-zone.bl,.hud .hud-zone.br{pointer-events:none}
.hk-half{position:relative;pointer-events:none;visibility:hidden;opacity:0;transform:translateY(calc(100% + var(--sab, 0px) + 12px));
  transition:transform .2s cubic-bezier(.2,.8,.2,1),opacity .2s,visibility 0s .2s}
.hk-half.on{pointer-events:auto;visibility:visible;opacity:1;transform:none;transition:transform .2s cubic-bezier(.2,.8,.2,1),opacity .2s,visibility 0s}
.hk-key{position:absolute;box-sizing:border-box;--a:.26}
.hk-half.solid .hk-key{--a:1}
.hk-key::before{content:"";position:absolute;inset:0;border-radius:inherit;opacity:var(--a);transition:opacity .35s}
.hk-half.solid .hk-key::before{transition:opacity .08s}
.hk-key.w::before{background:linear-gradient(#f0f1ee,#cfd2ce);box-shadow:inset 0 0 0 1px #9a9d98}
.hk-key.b::before{background:linear-gradient(#2a2d32,#17191c);box-shadow:inset 0 0 0 1px #3a3e45}
.hk-key::after{content:"";position:absolute;inset:0;border-radius:inherit;box-shadow:inset 0 0 0 1px rgba(230,233,236,.42);transition:opacity .35s}
.hk-half.solid .hk-key::after{opacity:0}
.hk-key.b::after{box-shadow:inset 0 0 0 1px rgba(230,233,236,.30)}
.hk-key i{position:absolute;left:50%;top:22%;width:5px;height:34%;margin-left:-2.5px;border-radius:2.5px;background:#7d776a;opacity:calc(var(--a) * .5)}
.hk-key.b i{background:#55524a}
.hk-key.dim i{background:#fff1d6;opacity:.5}
.hk-key.lit i{background:#fff1d6;opacity:1;box-shadow:0 0 7px #fff1d6}
.hk-key.down{--a:1}
.hk-key.down::before{filter:brightness(.8);transform:translateY(2px)}
.hk-key.down i{transform:translateY(2px)}
/* the octave, above the left half (clear of the buttons' tab at the edge) */
.hk-oct{display:none;position:absolute;left:44px;bottom:calc(var(--hk-h) + 8px);gap:4px;align-items:stretch;pointer-events:auto}
.hk-oct.on{display:flex}
.hk-oct.shared .hfx-oct{grid-template-columns:52px auto 52px}
.hk-oct .hfx-ob{background:rgba(14,15,18,.5);transition:background-color .2s}   /* (see-through at rest, as the keys are: H7) */
.hk-oct.solid .hfx-ob{background:rgba(14,15,18,.86)}
.hk-ob{display:flex;align-items:center;justify-content:center;min-width:52px;min-height:44px;padding:0 6px;border-radius:10px;cursor:pointer;
  background:rgba(14,15,18,.55);border:1px solid rgba(125,133,144,.38);font:400 17px/1 "Jersey 20",ui-monospace,monospace;letter-spacing:.07em;color:#e6e9ec;transition:background-color .2s}
.hk-oct.solid .hk-ob{background:rgba(14,15,18,.86)}
.hk-ob.down{background:rgba(26,48,44,.92);border-color:#7fe6d2;color:#7fe6d2}
.hk-ov{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;min-width:30px;color:#8e99a6;font-size:11px;letter-spacing:.1em;
  text-shadow:0 1px 2px #000}
.hk-ov b{font:400 21px/1 "Jersey 20",ui-monospace,monospace;color:#7fe6d2;font-weight:400}
.hk-oct.other .hk-ov{display:none}
/* the KEYS chip, offered at the lower left for a few seconds */
.hk-chip{position:absolute;left:44px;bottom:0;display:flex;align-items:center;gap:8px;min-height:48px;padding:6px 12px 6px 10px;border-radius:10px;pointer-events:none;
  background:rgba(14,15,18,.82);border:1px solid rgba(127,230,210,.5);box-shadow:0 2px 10px rgba(0,0,0,.45);-webkit-backdrop-filter:blur(6px);backdrop-filter:blur(6px);
  color:#7fe6d2;cursor:pointer;opacity:0;transform:translateY(12px);transition:opacity .24s,transform .24s cubic-bezier(.2,.8,.2,1),visibility 0s .24s;visibility:hidden;white-space:nowrap}
.hk-chip.on{opacity:1;transform:none;visibility:visible;pointer-events:auto;transition:opacity .24s,transform .24s cubic-bezier(.2,.8,.2,1),visibility 0s;animation:hkglow 1.6s ease-in-out infinite}
.fm1 .hk-chip svg{display:block;width:24px;height:24px}
.hk-chip b{font:400 19px/1 "Jersey 20",ui-monospace,monospace;letter-spacing:.08em;color:#e6e9ec}
.hk-chip small{font:400 12px/1 "Jersey 15",ui-monospace,monospace;letter-spacing:.06em;color:#8e99a6;align-self:flex-end;margin-bottom:4px}
@keyframes hkglow{0%,100%{box-shadow:0 2px 10px rgba(0,0,0,.45)}50%{box-shadow:0 0 14px rgba(127,230,210,.35)}}
@media (prefers-reduced-motion:reduce){.hk-chip.on{animation:none}.hk-half{transition:none}}
/* the chips at rest move up above the keyboard */
.hud .hud-rest{bottom:var(--hk-bl,0px);transition:bottom .2s}
.hud .hud-rest.r{bottom:var(--hk-br,0px)}
/* upright: the two halves one above the other across the window's foot; the laid-out controls end above them */
.hud.hk-up .hud-zone.bl{bottom:calc(var(--sab) + 6px + var(--hk-h) + 6px)}
.hud.hk-up .hud-zone.br{right:auto;left:calc(var(--sal) + 6px)}
.hud.hk-up .hk-key{--a:.85}
.hud.hk-up .hk-chip{left:0}
.hud.up.hk-on .hud-rails{bottom:calc(var(--sab) + 2 * var(--hk-h) + 24px)}
`;
