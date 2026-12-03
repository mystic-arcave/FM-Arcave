// SPDX-License-Identifier: GPL-3.0-only
// The FM-1's panel, drawn to its real proportions (the 1000 x 624 layout the FM-1 emulators share): the screen,
// MASTER and the seven encoders, OCT- OCT+, the twelve buttons, two rows of pill keys with a slit light each.
// mountFm1(host, on) builds it inside `host` and reports what is touched:
//   on.buttons(mask)   bit = the firmware's BTN_ id        on.keys(mask)   bit 0 = F3 ... bit 26 = G5
//   on.enc(id, n)      the firmware's ENC_ id, n detents
// It returns { screen(fb565), leds(buttons, keys, dimKeys, breathing), key(code, down) -> handled, releaseAll(),
//   layout("fm1" | "computer"): which computer keys play it (computer: the two bottom rows of letters are its two rows
//   of keys, and every button, key and knob says which computer key is its own, under its name),
//   big(on): the screen as large as the window, with its lights in a strip below (on.bigOff() when it is left);
//   in it, FULL SCREEN: the computer's whole screen, the game's screen alone in the middle of it, black at the sides
//   (Esc, or a double click, back to the big screen) }.
// The big screen has the knobs too, all but MASTER: SELECT, PRESETS and ALGORITHM at the left, KNOB 1-4 at the right
// (in an upright window, a row of each under the screen), dragged, wheeled and keyed as the panel's are.
// Keys are stroked: with the mouse button or a finger held, each key the pointer comes onto is pressed and the one it
// leaves let go (stir the plate), on the panel and on the big screen's strip; every finger strokes on its own.
// The drawn screen is touched too (docs/TOUCH.md): every finger and the mouse on it goes to on.touch(id, phase, x, y)
// (phase 0 down, 1 moved, 2 up, 3 lost; x, y in the screen's 240 pixels), and the game (web/emu/touch.h) makes the
// FM-1's controls of it. Here only what is seen: a ring where a finger is (teal on something, grey on nothing or between
// two things), under the mouse an outline of what it would touch, and the first few times BIG SCREEN opens a finger
// drawn tapping the screen. touchHit(id, kind) says what a finger landed on, places(list) what the picture holds.
// In FULL SCREEN a finger held still on nothing brings the controls back over the picture for a few seconds (with a
// mouse); on a touch device FULL SCREEN has the touch HUD instead (web/emu/hud.js: tabs at the edges, chips, rails),
// with its modules (hud_ctx.js, hud_fx.js, hud_keys.js, hud_hint.js) where they exist. fm.hud(raw) gives it the
// game's context (frame.hud).
// BIG SCREEN is as wide as the room it has (docs/WIDE.md): the game draws a margin at each side of its 240 columns,
// worked out here from the window (on.wide(m), 0..160; 0 outside BIG SCREEN and in an upright window), and
// screen(fb, w) gets pictures w = 240 + 2 * m wide. Fingers are still told in the FM-1's own 240 columns, so a finger
// in a side is below 0 or past 239.
const NS = "http://www.w3.org/2000/svg";
const L = { w: 1000, h: 624, screen: [292, 44, 256],
  knobs: [[105, 100, 24, "MASTER", -1], [215, 100, 24, "SELECT", 0], [105, 205, 24, "PRESETS", 6], [215, 205, 24, "ALGORITHM", 1],
          [610, 100, 22, "KNOB 1", 2], [714, 100, 22, "KNOB 2", 3], [818, 100, 22, "KNOB 3", 4], [922, 100, 22, "KNOB 4", 5]],
  trays: [[50, 250, 220, 50], [568, 160, 400, 140]], oct: [[60, 258, 90, 34], [170, 258, 90, 34]],
  grid: [582, 174, 54, 48, 63, 62], keybed: [36, 332, 928, 256] };
// the buttons as printed, with the firmware's ids (BTN_OCT_DOWN 0, OCT_UP 1, FX 2, SEL 3, ENV 4, LFO 5, EDIT 6, GLO 7,
// HOME 8, SAVE 9, ARP 10, SEQ 11, PLAY 12, REC 13)
const ROWS = [[["FX", 2], ["SEL", 3], ["ENV", 4], ["LFO", 5], ["EDIT", 6], ["GLO", 7]],
              [["HOME", 8], ["SAVE", 9], ["ARP", 10], ["SEQ", 11], ["PLAY", 12], ["REC", 13]]];
const WHITE = [0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26];
const BLACK = [1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25];
// the computer's keyboard: the bottom row is the naturals, the row above their sharps, Q to O the top nine keys
const KEYMAP = { KeyZ: 0, KeyX: 2, KeyC: 4, KeyV: 6, KeyB: 7, KeyN: 9, KeyM: 11, Comma: 12, Period: 14, Slash: 16,
  KeyS: 1, KeyD: 3, KeyF: 5, KeyH: 8, KeyJ: 10, KeyL: 13, Semicolon: 15, Quote: 17,
  KeyQ: 18, KeyW: 19, KeyE: 20, KeyR: 21, KeyT: 22, KeyY: 23, KeyU: 24, KeyI: 25, KeyO: 26 };
const BTNMAP = { Space: 12, Enter: 12, KeyG: 7, Escape: 7, KeyA: 8, Backspace: 8, KeyP: 13, BracketLeft: 0, BracketRight: 1,
  Digit5: 2, Digit6: 3, Digit7: 4, Digit8: 5, Digit9: 6, Digit0: 9, Minus: 10, Equal: 11 };   // FX SEL ENV LFO EDIT, SAVE ARP SEQ
// the "computer" layout: the computer's two bottom rows of letters are the FM-1's two rows of keys. A to ' are the
// eleven of the top row, in order; Z to / are ten of the sixteen below, spread along it, each under the key in the
// same place, so every colour lane of the games has its own (3, 2, 2, 3). The buttons on the rows above, where they
// sit on the FM-1: OCT- OCT+ at the left (Q W), its top row of buttons on 7 to =, its bottom row on U to ].
const SPREAD = [0, 2, 3, 5, 7, 8, 10, 12, 13, 15];               // (the white keys, by place, that Z to / play)
const KB_KEYS = {};
["KeyZ", "KeyX", "KeyC", "KeyV", "KeyB", "KeyN", "KeyM", "Comma", "Period", "Slash"].forEach((c, j) => { KB_KEYS[c] = WHITE[SPREAD[j]]; });
["KeyA", "KeyS", "KeyD", "KeyF", "KeyG", "KeyH", "KeyJ", "KeyK", "KeyL", "Semicolon", "Quote"].forEach((c, j) => { KB_KEYS[c] = BLACK[j]; });
const KB_BTNS = { KeyQ: 0, KeyW: 1, Digit7: 2, Digit8: 3, Digit9: 4, Digit0: 5, Minus: 6, Equal: 7,
  KeyU: 8, KeyI: 9, KeyO: 10, KeyP: 11, BracketLeft: 12, BracketRight: 13, Space: 12, Enter: 12, Escape: 7 };
const MAPS = { fm1: [KEYMAP, BTNMAP], computer: [KB_KEYS, KB_BTNS] };
const CAP = { Comma: ",", Period: ".", Slash: "/", Semicolon: ";", Quote: "'", Minus: "-", Equal: "=", BracketLeft: "[",
  BracketRight: "]", Space: "SPACE", Enter: "ENTER", Escape: "ESC", Backspace: "BKSP" };
const capOf = (code) => CAP[code] || code.replace(/^(Key|Digit)/, "");
// the knobs' own keys, the same in both layouts
const KNOB_CAP = { 0: "↑ ↓", 6: "⇧ ↑ ↓", 1: "⇧ ← →", 2: "1", 3: "2", 4: "3", 5: "4" };
const BTN_NAMES = ["OCT -", "OCT +", "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC"];

function el(tag, attrs, parent) {
  const e = document.createElementNS(NS, tag);
  for (const k in attrs) e.setAttribute(k, attrs[k]);
  if (parent) parent.appendChild(e);
  return e;
}

// The touch hint's hand (O21, Ben 2026-11-27: "Try to use a hand design like this", docs/touch/ben-hand-reference.png;
// the preview docs/touch/one-finger-hand.gif): a pointing hand in a thick, even dark outline with rounded ends, the
// first finger straight up (its tip at x, y: what taps), three shorter fingers curled beside it, the thumb tucked at
// the lower left, a rounded palm with a flat base; light inside, a thin light halo round the outline so it reads on
// the game's dark picture. In the game's own pixels (the screen's canvas), drawn as the preview draws it.
const HAND_RR = [[-4, 0, 4, 32, 4], [4, 11, 11, 32, 3.5], [11, 14, 18, 32, 3.5], [18, 18, 24, 33, 3], [-9, 25, 24, 47, 6]];
const HAND_THUMB = [-13, 28, -4, 39, 4.5], HAND_SPLIT = [[4, 14, 4, 30], [11, 17, 11, 30], [18, 21, 18, 31]];
export function pointingHand(c, x, y, alpha) {
  const rr = (x0, y0, x1, y1, r) => {          // a rounded rectangle, as a path
    c.beginPath(); c.moveTo(x0 + r, y0); c.arcTo(x1, y0, x1, y1, r); c.arcTo(x1, y1, x0, y1, r); c.arcTo(x0, y1, x0, y0, r); c.arcTo(x0, y0, x1, y0, r); c.closePath();
  };
  const layer = (grow, col) => {               // every part, grown by `grow` all round (the halo, the outline) or as it is
    c.strokeStyle = c.fillStyle = col; c.lineJoin = "round"; c.lineCap = "round";
    for (const [x0, y0, x1, y1, r] of HAND_RR) { rr(x + x0, y + y0, x + x1, y + y1, r); c.fill(); if (grow) { c.lineWidth = 2 * grow; c.stroke(); } }
    const [a0, b0, a1, b1, r] = HAND_THUMB;
    c.beginPath(); c.moveTo(x + a0, y + b0); c.lineTo(x + a1, y + b1); c.lineWidth = 2 * (r + grow); c.stroke();
  };
  c.save(); c.globalAlpha = alpha;
  layer(3.2, "#bec4c8");                       // the halo
  layer(2.2, "#0b0c0e");                       // the outline, thick and even
  layer(0, "#f4f6f3");                         // the hand
  c.strokeStyle = "#0b0c0e"; c.lineWidth = 1.6; c.lineCap = "round";
  for (const [x0, y0, x1, y1] of HAND_SPLIT) { c.beginPath(); c.moveTo(x + x0, y + y0); c.lineTo(x + x1, y + y1); c.stroke(); }
  c.restore();
}

export function mountFm1(host, on) {
  host.classList.add("fm1");
  const svg = el("svg", { viewBox: `0 0 ${L.w} ${L.h}`, role: "img", "aria-label": "FM-1" }, host);
  const defs = el("defs", {}, svg);
  defs.innerHTML = `<linearGradient id="fmBody" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#23262b"/><stop offset="1" stop-color="#15171a"/></linearGradient>
    <linearGradient id="fmKnob" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#3a3e45"/><stop offset="1" stop-color="#1c1e22"/></linearGradient>
    <linearGradient id="fmKeyW" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#f0f1ee"/><stop offset="1" stop-color="#cfd2ce"/></linearGradient>
    <linearGradient id="fmKeyB" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#2a2d32"/><stop offset="1" stop-color="#17191c"/></linearGradient>`;
  el("rect", { x: 2, y: 2, width: L.w - 4, height: L.h - 4, rx: 40, fill: "url(#fmBody)", stroke: "#34383f", "stroke-width": 2 }, svg);
  for (const t of L.trays) el("rect", { x: t[0], y: t[1], width: t[2], height: t[3], rx: 14, fill: "#101214", stroke: "#2a2d33" }, svg);
  el("rect", { x: L.keybed[0], y: L.keybed[1], width: L.keybed[2], height: L.keybed[3], rx: 18, fill: "#0c0d0f", stroke: "#2a2d33" }, svg);
  el("rect", { x: L.screen[0] - 14, y: L.screen[1] - 14, width: L.screen[2] + 28, height: L.screen[2] + 28, rx: 18, fill: "#050506", stroke: "#2a2d33" }, svg);

  // the screen: a canvas laid over the bezel
  const cv = document.createElement("canvas");
  cv.width = cv.height = 240; cv.className = "fm1-screen";
  cv.style.left = (L.screen[0] / L.w * 100) + "%"; cv.style.top = (L.screen[1] / L.h * 100) + "%";
  cv.style.width = (L.screen[2] / L.w * 100) + "%"; cv.style.height = (L.screen[2] / L.h * 100) + "%";
  host.appendChild(cv);
  const ctx = cv.getContext("2d");
  let img = ctx.createImageData(240, 240), cw = 240;   // (the picture's width: 240 + 2 * its margin)
  const mx = () => (cw - 240) / 2;
  // ---- the drawn screen, touched
  const fingers = new Map();                     // pointerId -> { x, y, hit, up (time let go, or 0) }
  let places = [], hover = null, ghost = 0, anim = 0;
  const K_LINK = 12;                             // (touch_places.h TCH_LINK: a page the page opens itself; the one there is: the manual)
  const MANUAL_ONLINE = "https://mystic-arcave.github.io/FM-Arcave/machines/#manual";
  const manualUrl = () => {                      // the site's own machines page, as the page's own MACHINES link finds it (a local
    const a = document.querySelector('a[href="../machines/"]');   // test site: its own copy); a page outside the site: the site online
    return a ? new URL("#manual", a.href).href : MANUAL_ONLINE;
  };
  const linkAt = (x, y) => places.find((p) => p[4] === K_LINK && x >= p[0] && x < p[0] + p[2] && y >= p[1] && y < p[1] + p[3]);
  const toScreen = (e) => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) * cw / r.width - mx(), (e.clientY - r.top) * 240 / r.height]; };
  const placeAt = (x, y) => {                    // (for the outline only: the game itself decides what a finger lands on)
    let big = null;
    for (let i = places.length - 1; i >= 0; i--) { const p = places[i], inn = x >= p[0] && x < p[0] + p[2] && y >= p[1] && y < p[1] + p[3];
      if (inn && p[2] * p[3] < 28800) return p; if (inn && !big) big = p; }
    return big;
  };
  const paint = () => {                          // the picture, and over it what the fingers and the mouse are doing
    ctx.putImageData(img, 0, 0);
    ctx.setTransform(1, 0, 0, 1, mx(), 0);       // (what is drawn over it: in the FM-1's own columns)
    const now = performance.now();
    let more = false;
    const lk = places.find((p) => p[4] === K_LINK);
    if (lk) {                                    // the Hat's QR code: CLICK ME (TAP ME on a touch screen) at its left, an arrow
      const t = matchMedia("(pointer: coarse)").matches ? "TAP ME" : "CLICK ME", x = lk[0] - 5, y = lk[1] + lk[3] / 2;   // to it (the Hat is at its right)
      ctx.fillStyle = "rgba(8,14,18,.9)"; ctx.fillRect(x - 50, y - 16, 53, 36);   // (a dark ground: the room under it is busy)
      ctx.globalAlpha = .65 + .35 * Math.sin(now / 260); ctx.fillStyle = "#7fe6d2"; ctx.font = "bold 9px monospace"; ctx.textBaseline = "middle"; ctx.textAlign = "right";
      ctx.fillText(t.split(" ")[0], x, y - 8); ctx.fillText(t.split(" ")[1], x, y + 2); ctx.fillText("\u25b6", x, y + 13);
      ctx.textAlign = "left"; ctx.globalAlpha = 1; more = true;
    }
    if (hover && hover[2] * hover[3] < 28800) { ctx.strokeStyle = "rgba(127,230,210,.55)"; ctx.lineWidth = 1; ctx.strokeRect(hover[0] - 1.5, hover[1] - 1.5, hover[2] + 3, hover[3] + 3); }
    for (const [id, f] of fingers) {
      const age = f.up ? now - f.up : 0, a = f.up ? Math.max(0, 1 - age / 320) : 1;
      if (a <= 0) { fingers.delete(id); continue; }
      more = more || !!f.up;
      const on = f.hit > 0 && f.hit < 255;
      ctx.globalAlpha = a; ctx.lineWidth = 2; ctx.strokeStyle = on ? "#7fe6d2" : "#8a919c";
      if (!on) ctx.setLineDash([2, 2]);
      ctx.beginPath(); ctx.arc(f.x, f.y, 9 + (f.up ? age / 40 : 0), 0, 7); ctx.stroke(); ctx.setLineDash([]);
      if (!f.up) { ctx.fillStyle = on ? "#7fe6d2" : "#8a919c"; ctx.globalAlpha = .35; ctx.beginPath(); ctx.arc(f.x, f.y, 5, 0, 7); ctx.fill(); }
      ctx.globalAlpha = 1;
    }
    if (ghost) {                                 // the first times: the pointing hand comes up from below and taps the screen twice
      const t = now - ghost, T = 2600;
      if (t > T) ghost = 0; else {
        more = true;
        const tgt = places.find((p) => p[2] * p[3] < 28800 && p[1] > 20) || [100, 100, 40, 40];
        const tx = tgt[0] + tgt[2] / 2, ty = tgt[1] + tgt[3] / 2, k = Math.min(1, t / 700), e = 1 - (1 - k) * (1 - k);
        const x = 200 + (tx - 200) * e, y = 260 + (ty - 260) * e, fade = t > T - 400 ? (T - t) / 400 : Math.min(1, t / 200);
        const press = [900, 1500].some((s) => t > s && t < s + 180), ring = [900, 1500].map((s) => t - s).filter((d) => d > 0 && d < 500);
        pointingHand(ctx, x, y + (press ? 1 : 0), fade * .95);   // (O21, Ben's pointing hand; its fingertip is what taps)
        for (const d of ring) { ctx.globalAlpha = fade * (1 - d / 500); ctx.strokeStyle = "#7fe6d2"; ctx.lineWidth = 2; ctx.beginPath(); ctx.arc(tx, ty, 8 + d / 25, 0, 7); ctx.stroke(); }
        ctx.globalAlpha = 1;
      }
    }
    ctx.setTransform(1, 0, 0, 1, 0, 0);
    if (more && !anim) anim = requestAnimationFrame(() => { anim = 0; paint(); });
  };
  let peekT = 0, holdT = 0;
  const touchSend = (e, ph) => {
    const [x, y] = toScreen(e), f = fingers.get(e.pointerId);
    if (f && !f.up) { f.x = x; f.y = y; }
    on.touch?.(e.pointerId, ph, x, y);
  };
  cv.addEventListener("pointerdown", (e) => {
    e.preventDefault();
    if (e.button > 0) return;
    if (e.pointerType === "touch") touchSeen();
    cv.setPointerCapture(e.pointerId);           // (a finger slid off the screen is still this finger until it comes up)
    const [x, y] = toScreen(e);
    if (linkAt(x, y)) window.open(manualUrl(), "_blank", "noopener");   // (in the click itself, so no blocker stops it)
    fingers.set(e.pointerId, { x, y, hit: -1, up: 0, x0: x, y0: y });
    touchSend(e, 0); paint();
    if (host.classList.contains("full") && !hudOn) {   // held still on nothing: the controls, for a while (the mouse; touch has the HUD)
      clearTimeout(holdT);
      holdT = setTimeout(() => { const f = fingers.get(e.pointerId); if (f && !f.up && f.hit === 0 && Math.hypot(f.x - f.x0, f.y - f.y0) < 8) peek(); }, 600);
    }
  });
  cv.addEventListener("pointermove", (e) => {
    if (fingers.has(e.pointerId) && !fingers.get(e.pointerId).up) {
      for (const c of (e.getCoalescedEvents ? e.getCoalescedEvents() : []).concat(e)) touchSend(c, 1);
      paint(); return;
    }
    if (e.pointerType === "mouse") { const [x, y] = toScreen(e), h = placeAt(x, y); if (h !== hover) { hover = h; cv.style.cursor = h && h[2] * h[3] < 28800 ? "pointer" : ""; paint(); } }
  });
  const touchEnd = (e) => {
    const f = fingers.get(e.pointerId); if (!f || f.up) return;
    touchSend(e, e.type === "pointercancel" ? 3 : 2); f.up = performance.now(); paint();
    hud?.touch(2, f.hit);
  };
  cv.addEventListener("pointerup", touchEnd); cv.addEventListener("pointercancel", touchEnd);
  cv.addEventListener("pointerleave", (e) => { if (e.pointerType === "mouse" && hover) { hover = null; cv.style.cursor = ""; paint(); } });
  function peek() { if (hudOn) return; host.classList.add("peek"); clearTimeout(peekT); peekT = setTimeout(() => host.classList.remove("peek"), 5000); }
  host.addEventListener("pointerdown", (e) => { if (host.classList.contains("peek") && !e.target.closest(".fm1-screen")) { clearTimeout(peekT); peekT = setTimeout(() => host.classList.remove("peek"), 5000); } }, true);
  const HINT = "fm-arcave-emu-touch-hint";
  function hint() {                              // the hand drawn tapping, the first three times BIG SCREEN opens
    // (not when it opens straight into FULL SCREEN on a touch device: there the touch HUD's own hints, hud_hint.js,
    // show the hand, and two hands of two sizes would disagree. Not counted then either)
    let n = 0; try { n = +localStorage.getItem(HINT) || 0; localStorage.setItem(HINT, n + 1); } catch (e) { /* none kept */ }
    if (n < 3) setTimeout(() => {
      if (hudOn) { try { localStorage.setItem(HINT, n); } catch (e) { /* */ } return; }   // (given back)
      ghost = performance.now(); paint();
    }, 700);
  }

  let btnMask = 0, keyMask = 0, activeKnob = 2;
  const btnEls = {}, keyEls = [], knobEls = {}, knobAng = {};
  const setBtn = (id, down) => { const m = down ? btnMask | (1 << id) : btnMask & ~(1 << id); if (m !== btnMask) { btnMask = m; on.buttons(m); } if (btnEls[id]) btnEls[id].classList.toggle("down", down); };
  const holds = new Array(27).fill(0);           // (what holds each key down: fingers, the mouse, a computer key)
  const setKey = (k, down) => {
    holds[k] = Math.max(0, holds[k] + (down ? 1 : -1)); down = holds[k] > 0;
    const m = down ? keyMask | (1 << k) : keyMask & ~(1 << k); if (m !== keyMask) { keyMask = m; on.keys(m); }
    keyEls[k].classList.toggle("down", down); if (sKeys[k]) sKeys[k].classList.toggle("down", down);
  };
  // stirring the plate: each pointer that went down on a key strokes on its own; the key under it is the one it holds.
  // Between two of its places every key on the line between them is passed over (pressed, let go), so a quick stroke
  // misses none (the firmware keeps a press that is let go before its next frame)
  const strokes = new Map();                     // pointerId -> [key held or -1, x, y]
  const keyAt = (x, y) => {
    const n = document.elementFromPoint(x, y)?.closest?.("[data-k]");
    return n && host.contains(n) && getComputedStyle(n).visibility !== "hidden" ? +n.dataset.k : -1;
  };
  const strokeTo = (id, x, y) => {
    const s = strokes.get(id); if (!s) return;
    const steps = Math.max(1, Math.ceil(Math.hypot(x - s[1], y - s[2]) / 6));
    for (let i = 1; i <= steps; i++) {
      const k = keyAt(s[1] + (x - s[1]) * i / steps, s[2] + (y - s[2]) * i / steps);
      if (k !== s[0]) { if (s[0] >= 0) setKey(s[0], false); if (k >= 0) setKey(k, true); s[0] = k; }
    }
    s[1] = x; s[2] = y;
  };
  const strokeKey = (node, k) => {
    node.dataset.k = k;
    node.addEventListener("pointerdown", (e) => {
      e.preventDefault();
      if (e.button > 0 || strokes.has(e.pointerId)) return;
      if (node.hasPointerCapture(e.pointerId)) node.releasePointerCapture(e.pointerId);   // (a finger is caught by what it touched)
      strokes.set(e.pointerId, [k, e.clientX, e.clientY]); setKey(k, true);
    });
  };
  addEventListener("pointermove", (e) => {
    if (!strokes.has(e.pointerId)) return;
    for (const c of (e.getCoalescedEvents ? e.getCoalescedEvents() : []).concat(e)) strokeTo(e.pointerId, c.clientX, c.clientY);
  });
  const strokeEnd = (e) => { const s = strokes.get(e.pointerId); if (!s) return; strokes.delete(e.pointerId); if (s[0] >= 0) setKey(s[0], false); };
  addEventListener("pointerup", strokeEnd); addEventListener("pointercancel", strokeEnd);
  host.addEventListener("contextmenu", (e) => { if (e.target.closest?.("[data-k]")) e.preventDefault(); });   // (a long touch on a key)
  // (the strip's own elements are made further down; set...() only ever runs after that)
  const turn = (id, n) => {
    if (id < 0 || !n) return;
    on.enc(id, n);
    knobAng[id] = (knobAng[id] || 0) + n * 15;
    knobEls[id].tick.setAttribute("transform", `rotate(${knobAng[id]} ${knobEls[id].x} ${knobEls[id].y})`);
    if (bigKnobs[id]) bigKnobs[id].dial.style.transform = `rotate(${knobAng[id]}deg)`;
  };
  // a knob is dragged (right or up: clockwise, a detent every 9 pixels) or wheeled, and is the arrows' knob from then on
  const knobDrag = (node, id) => {
    let last = null, acc = 0;
    node.addEventListener("pointerdown", (e) => { e.preventDefault(); node.setPointerCapture(e.pointerId); last = [e.clientX, e.clientY]; acc = 0; pick(id); });
    node.addEventListener("pointermove", (e) => {
      if (!last) return;
      acc += (e.clientX - last[0]) - (e.clientY - last[1]); last = [e.clientX, e.clientY];
      const n = Math.trunc(acc / 9); if (n) { acc -= n * 9; turn(id, n); }
    });
    const up = () => { last = null; }; node.addEventListener("pointerup", up); node.addEventListener("pointercancel", up);
    node.addEventListener("wheel", (e) => { e.preventDefault(); turn(id, (e.deltaY || e.deltaX) > 0 ? -1 : 1); pick(id); }, { passive: false });
  };
  const bigKnobs = {};
  const press = (node, down, up) => {
    node.addEventListener("pointerdown", (e) => { e.preventDefault(); node.setPointerCapture(e.pointerId); down(e); });
    const end = (e) => { if (node.hasPointerCapture(e.pointerId)) node.releasePointerCapture(e.pointerId); up(e); };
    node.addEventListener("pointerup", end); node.addEventListener("pointercancel", end);
  };

  for (const k of L.knobs) {
    const g = el("g", { class: "fm1-knob" + (k[4] < 0 ? " master" : "") }, svg);
    el("circle", { cx: k[0], cy: k[1], r: k[2] + 7, fill: "#0e0f11", stroke: "#2a2d33" }, g);
    el("circle", { cx: k[0], cy: k[1], r: k[2], fill: "url(#fmKnob)", stroke: "#4a4f57" }, g);
    const tick = el("rect", { x: k[0] - 1.5, y: k[1] - k[2] + 3, width: 3, height: k[2] * 0.55, rx: 1.5, fill: "#e6e9ec" }, g);
    const t = el("text", { x: k[0], y: k[1] + k[2] + 26, "text-anchor": "middle", class: "fm1-label" }, g); t.textContent = k[3];
    if (k[4] >= 0) { const c = el("text", { x: k[0], y: k[1] + k[2] + 45, "text-anchor": "middle", class: "fm1-cap" }, g); c.textContent = KNOB_CAP[k[4]]; }
    const ring = el("circle", { cx: k[0], cy: k[1], r: k[2] + 11, fill: "none", stroke: "#7fe6d2", "stroke-width": 2, class: "fm1-active" }, g);
    if (k[4] < 0) continue;
    knobEls[k[4]] = { tick, x: k[0], y: k[1], ring };
    knobDrag(g, k[4]);
  }
  function pick(id) {
    activeKnob = id;
    for (const i in knobEls) knobEls[i].ring.classList.toggle("on", +i === id);
    for (const i in bigKnobs) bigKnobs[i].node.classList.toggle("on", +i === id);
  }

  const btnText = {};
  const mkBtn = (x, y, w, h, label, id) => {
    const g = el("g", { class: "fm1-btn" + (id === 13 ? " rec" : "") }, svg);
    el("rect", { x, y, width: w, height: h, rx: 8, fill: "#1b1d21", stroke: "#3a3e45" }, g);
    el("rect", { x: x + 4, y: y + 4, width: w - 8, height: 5, rx: 2.5, class: "fm1-lamp" }, g);
    const t = el("text", { x: x + w / 2, y: y + h / 2 + 9, "text-anchor": "middle", class: "fm1-label" }, g); t.textContent = label;
    // its computer key, drawn as a keycap: under the name on the grid, beside it on the low OCT buttons
    const side = h < 40, cx = side ? x + w - 22 : x + w / 2, cy = side ? y + 12 : y + h - 21;
    const box = el("rect", { x: cx - 13, y: cy, width: 26, height: 18, rx: 4, class: "fm1-capbox" }, g);
    const c = el("text", { x: cx, y: cy + 14, "text-anchor": "middle", class: "fm1-cap key" }, g);
    btnText[id] = { t, c, box, x0: x + w / 2, x1: side ? x + w / 2 - 14 : x + w / 2, y0: y + h / 2 + 9, y1: side ? y + h / 2 + 9 : y + 24 };
    btnEls[id] = g;
    press(g, () => setBtn(id, true), () => setBtn(id, false));
  };
  mkBtn(...L.oct[0], "OCT -", 0); mkBtn(...L.oct[1], "OCT +", 1);
  ROWS.forEach((row, r) => row.forEach((b, c) => mkBtn(L.grid[0] + c * L.grid[4], L.grid[1] + r * L.grid[5], L.grid[2], L.grid[3], b[0], b[1])));

  // the keys: naturals below, sharps above and between them
  const kb = L.keybed, kw = (kb[2] - 24) / 16, x0 = kb[0] + 12, keyCap = [];
  const mkKey = (k, x, y, w, h, black) => {
    const g = el("g", { class: "fm1-key" + (black ? " black" : "") }, svg);
    el("rect", { x, y, width: w, height: h, rx: w / 2, fill: black ? "url(#fmKeyB)" : "url(#fmKeyW)", stroke: black ? "#3a3e45" : "#9a9d98" }, g);
    el("rect", { x: x + w / 2 - 2.5, y: y + 16, width: 5, height: 26, rx: 2.5, class: "fm1-slit" }, g);
    keyCap[k] = el("text", { x: x + w / 2, y: y + h - 16, "text-anchor": "middle", class: "fm1-kcap" + (black ? " black" : "") }, g);
    keyEls[k] = g;
    strokeKey(g, k);
  };
  WHITE.forEach((k, i) => mkKey(k, x0 + i * kw + 4, kb[1] + 134, kw - 8, 108, false));
  BLACK.forEach((k) => { const i = WHITE.indexOf(k + 1); mkKey(k, x0 + i * kw - (kw - 8) / 2, kb[1] + 14, kw - 8, 108, true); });

  // the big screen's strip: the keys' lights in their two rows, and the buttons' (pressable, like the panel)
  const strip = document.createElement("div"); strip.className = "fm1-strip"; host.appendChild(strip);
  const rowT = document.createElement("div"), rowW = document.createElement("div"), rowB = document.createElement("div");
  rowT.className = "fm1-srow"; rowW.className = "fm1-srow"; rowB.className = "fm1-sbtns"; strip.append(rowT, rowW, rowB);
  const sKeys = [], sBtns = [];
  const mkS = (row, cls, id, isKey) => {
    const s = document.createElement("span"); s.className = cls; s.innerHTML = "<i></i><b></b>"; row.appendChild(s);
    if (isKey) strokeKey(s, id); else press(s, () => setBtn(id, true), () => setBtn(id, false));
    return s;
  };
  WHITE.forEach((k, i) => { sKeys[k] = mkS(rowW, "fm1-sk", k, true); sKeys[k].style.gridColumn = i + 1; });
  BLACK.forEach((k) => { const i = WHITE.indexOf(k + 1); sKeys[k] = mkS(rowT, "fm1-sk black", k, true); sKeys[k].style.gridColumn = i + 1; });
  for (let id = 0; id < 14; id++) { sBtns[id] = mkS(rowB, "fm1-sb" + (id === 13 ? " rec" : ""), id, false); sBtns[id].firstChild.nextSibling.dataset.name = BTN_NAMES[id]; }
  // the big screen's knobs: SELECT, PRESETS, ALGORITHM at the left of the screen, KNOB 1-4 at its right
  const kcols = [document.createElement("div"), document.createElement("div")];
  kcols[0].className = "fm1-kcol left"; kcols[1].className = "fm1-kcol right"; host.append(...kcols);
  for (const [id, name, side] of [[0, "SELECT", 0], [6, "PRESETS", 0], [1, "ALGO", 0], [2, "KNOB 1", 1], [3, "KNOB 2", 1], [4, "KNOB 3", 1], [5, "KNOB 4", 1]]) {
    const n = document.createElement("div"); n.className = "fm1-bk"; n.dataset.knob = id;
    n.innerHTML = `<div class="fm1-bkd"><i></i></div><span>${name}</span><b>${KNOB_CAP[id]}</b>`;
    kcols[side].appendChild(n);
    bigKnobs[id] = { node: n, dial: n.firstChild };
    knobDrag(n, id);
  }
  pick(2);
  const exit = document.createElement("button"); exit.className = "fm1-exit"; exit.textContent = "EXIT BIG SCREEN"; host.appendChild(exit);
  exit.addEventListener("click", () => { exit.blur(); full(false); host.classList.remove("big"); on.bigOff?.(); });
  // FULL SCREEN, from the big screen: the page takes the computer's whole screen (the page, not the panel, so what
  // the page lays over it - the save going to and from an FM-1 - still shows), and nothing but the game's screen is
  // on it, as large as fits, black at the sides. Esc (the browser's own way out) or a double click: the big screen.
  // Where the browser has no full screen (an iPhone), the same picture in the window, and a double tap out of it.
  const fs = document.createElement("button"); fs.className = "fm1-full"; fs.textContent = "FULL SCREEN"; host.appendChild(fs);
  const doc = document, root = doc.documentElement;
  // (2026-12-01, Ben) going into FULL SCREEN: a short note that the touch there is not all tested, and where to tell. Once
  // a visit (this tab: sessionStorage), gone after 7 s or at a tap on it (mine). The Patreon's address is still the FAQ's
  // placeholder: PLACEHOLDER for Ben, FULL_NOTE_LINK is to become the Patreon page's address
  const FULL_NOTE_LINK = "../faq/#patreon";
  function fullNote() {
    try { if (sessionStorage.getItem("fm1-full-note")) return; sessionStorage.setItem("fm1-full-note", "1"); } catch (e) { /* (no storage: every time) */ }
    const n = document.createElement("div"); n.className = "fm1-fullnote"; n.setAttribute("role", "status");
    n.style.cssText = "position:fixed;left:50%;top:12px;transform:translateX(-50%);z-index:60;max-width:min(560px,92vw);padding:10px 14px;"
      + "border:1px solid #e248c8;border-radius:8px;background:rgba(10,4,12,.92);color:#fff;font:400 16px/1.45 var(--pix,monospace);letter-spacing:.05em;text-align:center;cursor:pointer";
    n.innerHTML = "TOUCH IN FULL SCREEN IS NOT ALL TESTED YET. PLEASE REPORT BUGS AND SUGGESTIONS ON THE "
      + `<a href="${FULL_NOTE_LINK}" target="_blank" rel="noopener" style="color:#e248c8">MYSTIC ARCAVE PATREON</a>.`;
    const gone = () => { clearTimeout(tm); n.remove(); };
    const tm = setTimeout(gone, 7000);
    n.addEventListener("pointerdown", (e) => e.stopPropagation());
    n.addEventListener("click", (e) => { if (!e.target.closest("a")) gone(); });
    host.appendChild(n);
  }
  function full(onOff) {
    if (onOff && !host.classList.contains("full")) fullNote();
    host.classList.toggle("full", !!onOff);
    if (onOff && !doc.fullscreenElement && root.requestFullscreen) root.requestFullscreen({ navigationUI: "hide" }).catch(() => {});
    if (!onOff && doc.fullscreenElement && doc.exitFullscreen) doc.exitFullscreen().catch(() => {});
    wide();
  }
  // the wide picture's margin: the room the screen has in BIG SCREEN (as the styles below lay it out), the whole window
  // in FULL SCREEN; clamp(round((240 * w / h - 240) / 2), 0, 160). An upright window has no room at the sides
  let wideM = 0;
  function wide() {
    let m = 0;
    if (host.classList.contains("big")) {
      const vw = innerWidth, vh = innerHeight, mq = (q) => matchMedia(q).matches;
      let w = vw - 196, h = vh - 170;
      if (host.classList.contains("full")) { w = vw; h = vh; }
      else if (mq("(max-aspect-ratio:1/1)")) w = 0;
      else if (mq("(max-width:600px)")) { w = vw - 24; h = vh - 312; }
      else if (mq("(max-height:520px)")) { w = vw - 324; h = vh - 150; }
      if (w > 0 && h > 0) m = Math.max(0, Math.min(160, Math.round((240 * w / h - 240) / 2)));
    }
    if (m !== wideM) { wideM = m; on.wide?.(m); }
  }
  addEventListener("resize", wide);
  fs.addEventListener("click", () => { fs.blur(); full(!host.classList.contains("full")); host.classList.remove("peek"); });
  doc.addEventListener("fullscreenchange", () => { if (!doc.fullscreenElement && host.classList.contains("full")) host.classList.remove("full"); });
  // out of it: Esc, a double click or a double tap on the black at the sides (on the picture a tap plays the game), or
  // the button that comes back with the controls when a finger is held on nothing
  const margin = (e) => !e.target.closest(".fm1-screen,.fm1-strip,.fm1-kcol,button,.hud");
  host.addEventListener("dblclick", (e) => { if (host.classList.contains("full") && margin(e)) full(false); });
  let tapAt = 0;                                 // (a double tap, where touch gives no double click)
  host.addEventListener("touchend", (e) => {
    if (!host.classList.contains("full") || !margin(e)) return;
    const t = performance.now(); if (t - tapAt < 350) full(false); tapAt = t;
  });

  // ---- the touch HUD (web/emu/hud.js): FULL SCREEN on a touch device (a coarse pointer, or a finger seen). Loaded on
  // its own, as are its modules: one missing or broken never stops the panel
  let hud = null, hudOn = false, touchy = matchMedia("(pointer: coarse)").matches, describe = null, rawCtx = null;
  function touchSeen() { if (!touchy) { touchy = true; hudSync(); } }
  addEventListener("pointerdown", (e) => { if (e.pointerType === "touch") touchSeen(); }, true);
  function hudSync() {
    const on = touchy && host.classList.contains("big") && host.classList.contains("full");
    if (on && hud && host.classList.contains("peek")) { clearTimeout(peekT); host.classList.remove("peek"); }
    hudOn = on && !!hud;
    if (hud) hud.active(on);
  }
  new MutationObserver(hudSync).observe(host, { attributes: true, attributeFilter: ["class"] });
  (async () => {
    try {
      const m = await import("./hud.js");
      document.head.appendChild(Object.assign(document.createElement("style"), { textContent: m.HUD_CSS }));
      hud = m.mountHud(host, {
        setBtn: (id, down) => setBtn(id, down), setKey: (k, down) => setKey(k, down), turn: (id, n) => turn(id, n),
        exitFull: () => full(false), screenRect: () => cv.getBoundingClientRect(), margin: () => mx(),
      });
      hud.leds(...lastLeds); hud.places(places);
      host.fmHud = hud;                          // (for tests on the real page, which has no handle on the panel)
    } catch (e) { console.warn("touch HUD not loaded", e); return; }
    try { describe = (await import("./hud_ctx.js")).describe; } catch (e) { /* (no game's context yet: the HUD's own fallback) */ }
    if (rawCtx && describe) { try { hud.ctx(describe(rawCtx)); } catch (e) { console.warn(e); } }
    for (const name of ["./hud_fx.js", "./hud_keys.js", "./hud_hint.js"]) {
      try { const mod = await import(name); mod.attach?.(hud); } catch (e) { /* (not there yet, or broken: the rest go on) */ }
    }
    hudSync();
  })();
  let lastLeds = [0, 0, 0, 0];

  let maps = MAPS.fm1;
  function layout(mode) {
    maps = MAPS[mode] || MAPS.fm1;
    const kc = mode === "computer";
    host.classList.toggle("kbd", kc);
    const keyCode = {}, btnCode = {};
    for (const c in maps[0]) if (!(maps[0][c] in keyCode)) keyCode[maps[0][c]] = c;
    for (const c in maps[1]) if (!(maps[1][c] in btnCode)) btnCode[maps[1][c]] = c;
    for (let k = 0; k < 27; k++) {
      const t = kc && k in keyCode ? capOf(keyCode[k]) : "";
      keyCap[k].textContent = t; sKeys[k].lastChild.textContent = t;
    }
    for (const id in btnText) {
      const b = btnText[id], t = kc && id in btnCode ? capOf(btnCode[id]) : "";
      b.c.textContent = t; b.t.setAttribute("y", kc ? b.y1 : b.y0); b.t.setAttribute("x", kc ? b.x1 : b.x0);
      b.box.style.display = t ? "" : "none";
      sBtns[id].lastChild.textContent = t;
    }
  }
  layout("fm1");

  return {
    layout,
    big(onOff) { if (!onOff) full(false); const was = host.classList.contains("big"); host.classList.toggle("big", !!onOff); if (onOff && !was) hint(); wide(); },
    full: (onOff) => full(onOff),                  // (FULL SCREEN from outside: a phone's first screen, landscape)
    wideMargin: () => wideM,
    screen(fb, w = 240) {
      if (w !== cw) {                              // (the margin changed: the canvas as wide as the picture)
        cw = w; cv.width = w; img = ctx.createImageData(w, 240); host.style.setProperty("--ar", w / 240);
      }
      const d = img.data;
      for (let i = 0, o = 0, n = w * 240; i < n; i++, o += 4) {
        const c = fb[i];
        d[o] = (c >> 11) * 255 / 31; d[o + 1] = ((c >> 5) & 63) * 255 / 63; d[o + 2] = (c & 31) * 255 / 31; d[o + 3] = 255;
      }
      paint();
    },
    // what a finger landed on (the game's answer: its kind, 0 nothing, 255 between two things); the places on the picture
    touchHit(id, kind) { const f = fingers.get(id); if (f) { f.hit = kind; paint(); } hud?.touch(0, kind); },
    places(list) { places = []; for (let i = 0; i < list[0]; i++) places.push(Array.from(list.slice(1 + i * 5, 6 + i * 5))); hud?.places(places); },
    // the game's context for the touch HUD (frame.hud, when it changed): described by hud_ctx.js if it loaded
    hud(raw) { rawCtx = raw; if (hud && describe) { try { hud.ctx(describe(raw)); } catch (e) { console.warn(e); } } },
    hudObj: () => hud,
    roll(v) { if (hud) hud.state.roll = v && v.length ? v : null; },   // (where Rock is on a rolling picture: hud_hint.js)
    hint() { ghost = performance.now(); paint(); },
    leds(b, k, dim, br = 0) {
      lastLeds = [b, k, dim, br]; hud?.leds(b, k, dim, br);
      for (const id in btnEls) { btnEls[id].classList.toggle("lit", !!(b >> id & 1)); if (+id !== 12) btnEls[id].classList.toggle("pulse", !!(br >> id & 1)); }
      btnEls[12].classList.toggle("green", !!(b >> 14 & 1));          // PLAY's green light: lit, or breathing
      btnEls[12].classList.toggle("breathe", !!(b >> 15 & 1));
      keyEls.forEach((g, i) => {
        const lit = !!(k >> i & 1), dm = !!(dim >> i & 1) && !lit;
        g.classList.toggle("lit", lit); g.classList.toggle("dim", dm);
        sKeys[i].classList.toggle("lit", lit); sKeys[i].classList.toggle("dim", dm);
      });
      for (let id = 0; id < 14; id++) {
        sBtns[id].classList.toggle("lit", !!(b >> id & 1) || (id === 12 && !!(b >> 14 & 1)));
        sBtns[id].classList.toggle("pulse", id === 12 ? !!(b >> 15 & 1) && !(b >> 14 & 1) : !!(br >> id & 1));
        sBtns[id].classList.toggle("green", id === 12);
      }
    },
    // the computer's keyboard; returns true when the key was one of ours
    key(e, down) {
      if (e.metaKey || e.ctrlKey || e.altKey) return false;
      const c = e.code;
      if (c in maps[0]) { if (!e.repeat) setKey(maps[0][c], down); return true; }
      if (c in maps[1]) { if (!e.repeat) setBtn(maps[1][c], down); return true; }
      if (!down) return c.startsWith("Arrow") || /^Digit[1-4]$/.test(c);
      if (/^Digit[1-4]$/.test(c)) { pick(+c[5] + 1); return true; }
      if (c === "ArrowLeft" || c === "ArrowRight") { turn(e.shiftKey ? 1 : activeKnob, c === "ArrowRight" ? 1 : -1); return true; }
      if (c === "ArrowUp" || c === "ArrowDown") { turn(e.shiftKey ? 6 : 0, c === "ArrowDown" ? 1 : -1); return true; }
      return false;
    },
    releaseAll() { hud?.releaseAll(); for (const [id, f] of fingers) if (!f.up) { on.touch?.(id, 3, f.x, f.y); f.up = performance.now(); } strokes.clear(); for (let i = 0; i < 27; i++) if (keyMask >> i & 1) { holds[i] = 1; setKey(i, false); } for (let i = 0; i < 14; i++) if (btnMask >> i & 1) setBtn(i, false); },
  };
}

export const FM1_CSS = `
.fm1{position:relative;width:100%;aspect-ratio:1000/624;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none;touch-action:none}
.fm1 *{touch-action:none}
.fm1 svg{display:block;width:100%;height:100%}
.fm1-screen{position:absolute;image-rendering:pixelated;background:#000;border-radius:2px}
.fm1-label{font:400 17px/1 "Jersey 15",ui-monospace,Menlo,monospace;fill:#7d8590;letter-spacing:.04em;pointer-events:none}
.fm1-knob,.fm1-btn,.fm1-key{cursor:pointer}
.fm1-knob.master{cursor:default;opacity:.7}
.fm1-active{opacity:0;transition:opacity .15s}
.fm1-active.on{opacity:.55}
.fm1-lamp{fill:#2a2d33}
.fm1-btn.lit .fm1-lamp{fill:#fff1d6;filter:drop-shadow(0 0 6px #fff1d6)}
.fm1-btn.green .fm1-lamp{fill:#5fe08a;filter:drop-shadow(0 0 6px #5fe08a)}
.fm1-btn.breathe .fm1-lamp{fill:#5fe08a;filter:drop-shadow(0 0 6px #5fe08a);animation:fm1breath 2.25s ease-in-out infinite}
@keyframes fm1breath{0%,100%{opacity:.05}50%{opacity:1}}
.fm1-btn.pulse .fm1-lamp{fill:#fff1d6;filter:drop-shadow(0 0 6px #fff1d6);animation:fm1breath 2.25s ease-in-out infinite}
.fm1-btn.down rect:first-child{fill:#2a2d33}
.fm1-slit{fill:#7d776a;opacity:.35}
.fm1-key.black .fm1-slit{fill:#55524a}
.fm1-key.dim .fm1-slit{fill:#fff1d6;opacity:.45}
.fm1-key.lit .fm1-slit{fill:#fff1d6;opacity:1;filter:drop-shadow(0 0 7px #fff1d6)}
.fm1-key.down rect:first-child{transform:translateY(3px);filter:brightness(.82)}
.fm1-btn.rec.lit .fm1-lamp,.fm1-btn.rec.pulse .fm1-lamp{fill:#ff4d4d;filter:drop-shadow(0 0 6px #ff4d4d)}
.fm1-cap,.fm1-kcap,.fm1-capbox{display:none;pointer-events:none}
.fm1-cap{font:400 20px/1 "Jersey 20",ui-monospace,Menlo,monospace;fill:#7fe6d2;letter-spacing:.04em}
.fm1-cap.key{font-size:14px;fill:#0b0c0e}
.fm1-capbox{fill:#7fe6d2}
.fm1-kcap{font:400 29px/1 "Jersey 25",ui-monospace,Menlo,monospace;fill:#2a2e35}
.fm1-kcap.black{fill:#e6e9ec}
.fm1.kbd .fm1-cap,.fm1.kbd .fm1-kcap,.fm1.kbd .fm1-capbox{display:inline}
.fm1-strip,.fm1-exit,.fm1-full,.fm1-kcol{display:none}
.fm1.big{position:fixed;inset:0;z-index:100;width:auto;height:auto;aspect-ratio:auto;background:#000;display:grid;grid-template-columns:auto auto auto;grid-template-areas:"l s r" "t t t";place-content:center;place-items:center;gap:14px;padding:12px;box-sizing:border-box}
.fm1.big svg{display:none}
.fm1.big .fm1-screen{grid-area:s;position:static!important;width:min(calc(100vw - 196px),calc((100vh - 170px) * var(--ar,1)))!important;height:auto!important;aspect-ratio:var(--ar,1);border-radius:0}
.fm1.big .fm1-strip{grid-area:t;display:grid;gap:5px;width:min(calc(100vw - 24px),780px)}
.fm1.big .fm1-kcol{display:flex;flex-direction:column;gap:10px;width:72px}
.fm1.big .fm1-kcol.left{grid-area:l}.fm1.big .fm1-kcol.right{grid-area:r}
.fm1.big.full .fm1-kcol{display:none}
.fm1-bk{display:flex;flex-direction:column;align-items:center;gap:4px;cursor:pointer;font:400 12px/1 "Jersey 15",ui-monospace,monospace;letter-spacing:.04em;color:#7d8590}
.fm1-bkd{position:relative;width:44px;height:44px;border-radius:50%;background:linear-gradient(#3a3e45,#1c1e22);border:1px solid #4a4f57;box-shadow:0 0 0 5px #0e0f11;box-sizing:border-box}
.fm1-bkd i{position:absolute;left:50%;top:3px;width:3px;height:14px;margin-left:-1.5px;border-radius:1.5px;background:#e6e9ec}
.fm1-bk.on .fm1-bkd{box-shadow:0 0 0 5px #0e0f11,0 0 0 7px rgba(127,230,210,.55)}
.fm1-bk span{margin-top:5px;white-space:nowrap}
.fm1-bk b{display:none;font-weight:400;color:#7fe6d2}
.fm1.kbd .fm1-bk b{display:block}
@media (max-height:520px) and (min-aspect-ratio:1/1){
.fm1.big .fm1-kcol{display:grid;grid-template-columns:1fr 1fr;width:136px;gap:8px 4px}
.fm1.big .fm1-screen{width:min(calc(100vw - 324px),calc((100vh - 150px) * var(--ar,1)))!important}}
@media (max-aspect-ratio:1/1){
.fm1.big{grid-template-columns:auto auto;grid-template-areas:"s s" "l r" "t t";gap:10px 18px}
.fm1.big .fm1-screen{width:min(calc(100vw - 24px),calc((100vh - 270px) * var(--ar,1)))!important}
.fm1.big .fm1-kcol{flex-direction:row;width:auto;gap:6px}
.fm1.big .fm1-kcol.left{justify-self:end}.fm1.big .fm1-kcol.right{justify-self:start}
.fm1-bk{width:clamp(36px,calc((100vw - 90px) / 7),60px)}
.fm1-bkd{width:clamp(30px,calc((100vw - 120px) / 7),44px);height:clamp(30px,calc((100vw - 120px) / 7),44px)}
.fm1-bk span{font-size:8px}}
@media (max-width:600px){.fm1.big .fm1-sbtns{grid-template-columns:repeat(7,1fr)}
.fm1.big .fm1-screen{width:min(calc(100vw - 24px),calc((100vh - 312px) * var(--ar,1)))!important}}
.fm1.big .fm1-exit,.fm1.big .fm1-full{display:block;position:absolute;top:12px;right:12px;font:400 15px/1 "Jersey 15",ui-monospace,monospace;letter-spacing:.08em;color:#7fe6d2;background:#000;border:1px solid #7fe6d2;padding:9px 12px;cursor:pointer}
.fm1.big .fm1-full{right:auto;left:12px}
.fm1.big .fm1-exit:focus-visible,.fm1.big .fm1-full:focus-visible{outline:2px solid #7fe6d2;outline-offset:2px}
.fm1.big.full{padding:0;gap:0;cursor:none}
.fm1.big.full .fm1-strip,.fm1.big.full .fm1-exit,.fm1.big.full .fm1-full{display:none}
.fm1.big.full .fm1-screen{width:min(100vw,calc(100vh * var(--ar,1)))!important;cursor:default}
.fm1.big.full.peek{cursor:default}
.fm1.big.full.peek .fm1-strip{display:grid;position:fixed;left:50%;bottom:8px;transform:translateX(-50%);background:rgba(0,0,0,.88);padding:8px;border-radius:8px;z-index:2}
.fm1.big.full.peek .fm1-kcol{display:flex;position:fixed;top:50%;transform:translateY(-50%);background:rgba(0,0,0,.88);padding:8px;border-radius:8px;z-index:2}
.fm1.big.full.peek .fm1-kcol.left{left:8px}.fm1.big.full.peek .fm1-kcol.right{right:8px}
.fm1.big.full.peek .fm1-full{display:block;z-index:2}
.fm1.big.full .fm1-full::after{content:" OFF"}
.fm1-srow{display:grid;grid-template-columns:repeat(16,1fr);gap:4px;height:26px}
.fm1-sbtns{display:grid;grid-template-columns:repeat(14,1fr);gap:4px;margin-top:4px}
.fm1-sk,.fm1-sb{position:relative;display:flex;align-items:center;justify-content:center;border-radius:13px;background:#d9dbd7;cursor:pointer;font:400 13px/1 "Jersey 15",ui-monospace,monospace;color:#3b4048}
.fm1-sk.black{background:#24272c;color:#c9ccd1;transform:translateX(-50%);margin:0 6px}
.fm1-sk i{position:absolute;left:50%;top:5px;width:4px;height:7px;margin-left:-2px;border-radius:2px;background:#7d776a;opacity:.35}
.fm1-sk b{font-weight:400;margin-top:9px}
.fm1-sk.dim i{background:#fff1d6;opacity:.5}
.fm1-sk.lit i{background:#fff1d6;opacity:1;box-shadow:0 0 7px #fff1d6}
.fm1-sk.down{filter:brightness(.8)}
.fm1-sb{flex-direction:column;gap:3px;border-radius:6px;background:#1b1d21;border:1px solid #3a3e45;color:#7fe6d2;padding:4px 0 5px;min-height:34px}
.fm1-sb i{width:70%;height:4px;border-radius:2px;background:#2a2d33}
.fm1-sb b{font-weight:400}
.fm1-sb b::before{content:attr(data-name);display:block;color:#7d8590;margin-bottom:3px}
.fm1-sb.lit i,.fm1-sb.pulse i{background:#fff1d6;box-shadow:0 0 6px #fff1d6}
.fm1-sb.pulse i{animation:fm1breath 2.25s ease-in-out infinite}
.fm1-sb.green.lit i,.fm1-sb.green.pulse i{background:#5fe08a;box-shadow:0 0 6px #5fe08a}
.fm1-sb.rec.lit i,.fm1-sb.rec.pulse i{background:#ff4d4d;box-shadow:0 0 6px #ff4d4d}
`;
