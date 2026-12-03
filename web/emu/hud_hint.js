// SPDX-License-Identifier: GPL-3.0-only
// The touch HUD's hints (touch-hud-prompts.md, H6; Ben: "There also needs to be touching hints if people don't touch the
// right thing after 10 seconds."). In FULL SCREEN on a touch device, when for 10 s nothing that does anything has been
// touched, Ben's pointing hand (pointingHand, panel.js; its shape exactly, drawn here at the screen's own sharpness over
// the whole window, not in the game's 240-pixel picture) shows one thing that can be touched now, and how:
//   a tap is a tap with a ring; the ground pushed is a slide with its trail; a knob strip is a drag up and down; a held
//   button is a press that stays while a ring fills round the finger.
// What, in this order:
//   0. (round 2, H9) what the game's tip on the picture asks for, where its control now is: a tipped button's chip, a
//      tipped knob's wheel (dragged up and down), the keyboard's half the game asks for (a key tapped);
//   1. a chip whose light breathes (the game is calling for that button): the hand taps it;
//   2. on the course and in the cave (a TCH_ROLL picture): two little scenes, the ground pushed sideways, then a tap in
//      the air over Rock (rolling is what those screens are; a breathing chip still comes first);
//   3. a button the game's context offers here (prio 2), not drawn on the picture, that the player has never used;
//   4. the most useful small place drawn on the picture (a button's word first), with its own gesture;
//   5. where the keys play and the picture draws none: the keyboard tool (H5's KEYS at the left rail's foot), if it is
//      there; a knob the context offers, on its strip, when the knobs' rail is open.
// A hint lasts 2.6 s (the roll's two scenes 2.6 s each) and comes again every 10 s while nothing right is touched. The
// same hint three times in a row with nothing right touched: the next in the order instead (the player may be looking
// for something else); after a full round, the buttons' rail is opened once, so everything there is can be seen.
// Right: a finger on the picture that landed on something (the game's answer: not 0, not 255), or any HUD control
// (a chip, a knob strip, a tab, a tool, the keyboard, the settings). A tap on nothing does not count: it is the sign
// that help is needed. The clock runs only while the HUD is on, the game shows (nothing of the page's own covers the
// picture's middle: the first screen, a transfer, the HUD's settings) and no finger is down. HINTS: OFF stops it all.
import { pointingHand } from "./panel.js";

const WAIT_MS = 10000, SHOW_MS = 2600, REPEAT = 3;
const USED_KEY = "fm-arcave-hud-hint-used";
const K = { BTN: 1, KEY: 2, ENC: 3, LINE: 4, SWIPE: 5, ROLL: 6, ROAD: 7, GEODE: 8, STONE: 9, RING: 10, KEYS: 11, LINK: 12 };
const TEAL = "#7fe6d2";

export function attach(hud) {
  const over = hud.zone("over");
  if (!over) return null;
  const cv = document.createElement("canvas");
  cv.className = "hud-hint";
  cv.setAttribute("aria-hidden", "true");
  cv.style.cssText = "position:fixed;left:0;top:0;width:100vw;height:100vh;pointer-events:none;z-index:1";
  over.appendChild(cv);
  const c = cv.getContext("2d");

  const T = { wait: WAIT_MS, show: SHOW_MS };    // (a test may shorten them: hud.hints.time(wait, show))
  let idle = 0, last = performance.now(), lastUsed = hud.usedAt ? hud.usedAt() : 0;
  let showing = null, anim = 0, skip = 0, repeats = 0, lastKey = "", roundOpened = false, selfRail = false;
  const log = [];                                 // (what was shown: for tests)
  const down = new Set();                         // the fingers down now, anywhere
  let usedBtns = new Set();
  try { usedBtns = new Set(JSON.parse(localStorage.getItem(USED_KEY) || "[]")); } catch (e) { /* none kept */ }
  const keepUsed = () => { try { localStorage.setItem(USED_KEY, JSON.stringify([...usedBtns])); } catch (e) { /* not kept */ } };

  // ---- right touches
  function right() {
    idle = 0; skip = 0; repeats = 0; lastKey = ""; roundOpened = false;
    stop();
  }
  hud.on("used", (u) => {
    if (u && u.what === "btn" && !usedBtns.has(u.id)) { usedBtns.add(u.id); keepUsed(); }
    right();
  });
  hud.on("touch", ({ phase, hit }) => { if (phase === 0 && hit > 0 && hit < 255) right(); });
  let follow = null;
  hud.on("rail", (r) => {
    if (!r.open || selfRail) return;
    const f = follow;
    right();
    if (!f || performance.now() - f.t > 15000 || hud.pref("hints") === "off") return;
    follow = null;
    setTimeout(() => {                            // (after the rail's slide)
      if (f.tool && r.what === "buttons") {   // (the tools are on the buttons' side; a button or knob may be on either: round 2)
        const el = [...document.querySelectorAll(`.hud-rail.open .hud-tool[data-tool="${f.tool}"]`)].find(visible);
        if (el) show({ key: "follow:" + f.tool, scenes: [{ g: "tap", at: () => centreOf(el.getBoundingClientRect()) }] });
      } else if (f.btn !== undefined) {
        const el = [...document.querySelectorAll(`.hud-rail.open .hud-chip[data-b="${f.btn}"]`)].find(visible);
        if (el) show({ key: "follow:" + f.btn, scenes: [{ g: "tap", at: () => { const q = el.getBoundingClientRect(); return [q.left + q.width / 2, q.top + q.height * 0.74]; } }] });
      } else if (f.knob !== undefined) {
        const el = [...document.querySelectorAll(`.hud-rail.open .hud-knob[data-e="${f.knob}"]`)].find(visible);
        if (el) show({ key: "follow:knob:" + f.knob, scenes: [{ g: "updown", amp: el.getBoundingClientRect().height * 0.28, at: () => centreOf(el.getBoundingClientRect()) }] });
      }
    }, 260);
  });
  hud.on("active", (on) => { idle = 0; if (!on) stop(); });
  hud.on("pref", ({ key, value }) => { if (key === "hints" && value === "off") { stop(); idle = 0; } });
  hud.on("ctx", () => { /* a new screen: its 10 s start again */ if (hud.state.ctx && hud.state.ctx.id !== lastCtx) { lastCtx = hud.state.ctx.id; idle = 0; skip = 0; repeats = 0; lastKey = ""; stop(); } });
  let lastCtx = null;
  // any finger anywhere: down holds the clock; down on a HUD control is a right touch
  addEventListener("pointerdown", (e) => {
    down.add(e.pointerId);
    const t = e.target;
    if (hud.state.active && t && t.closest && t.closest(".hud") && !t.closest(".hud-zone.over")) right();
  }, true);
  const lift = (e) => down.delete(e.pointerId);
  addEventListener("pointerup", lift, true); addEventListener("pointercancel", lift, true);
  addEventListener("blur", () => down.clear());
  document.addEventListener("visibilitychange", () => { down.clear(); idle = 0; if (document.hidden) stop(); });

  // ---- the clock
  const on = () => hud.state.active && hud.pref("hints") !== "off" && !document.hidden;
  function gameShows() {                          // (nothing of the page's own over the picture's middle)
    const r = hud.api.screenRect();
    if (!r.width) return false;
    const n = document.elementFromPoint(r.left + r.width / 2, r.top + r.height / 2);
    return !!n && n.classList.contains("fm1-screen");
  }
  setInterval(() => {
    const now = performance.now(), dt = Math.min(1000, now - last);
    last = now;
    const u = hud.usedAt ? hud.usedAt() : 0;
    if (u !== lastUsed) { lastUsed = u; right(); return; }
    if (!on()) { idle = 0; if (showing) stop(); return; }
    if (showing && showing.frozen === undefined && now - showing.t0 > showing.h.scenes.length * T.show + 300) stop();   // (no frames came: a page in the background)
    if (showing || down.size || !gameShows()) return;
    idle += dt;
    if (idle >= T.wait) { idle = 0; next(); }
  }, 100);

  // ---- where things are, in the window's own pixels
  function g2c(gx, gy) {                          // the game's columns (0..239 the FM-1's own, the margin outside) -> CSS px
    const r = hud.api.screenRect(), m = hud.api.margin ? hud.api.margin() : 0, w = 240 + 2 * m;
    return [r.left + (gx + m) * r.width / w, r.top + gy * r.height / 240];
  }
  const centreOf = (rc) => [rc.left + rc.width / 2, rc.top + rc.height / 2];
  const visible = (el) => { if (!el || !el.isConnected) return false; const r = el.getBoundingClientRect(); return r.width > 0 && r.right > 0 && r.left < innerWidth && getComputedStyle(el).visibility !== "hidden"; };

  // ---- what there is to show, in order
  function candidates() {
    const out = [], ctx = hud.state.ctx, [b, , , br] = hud.state.leds || [0, 0, 0, 0];
    const drawn = (id) => !!ctx?.buttons?.[id]?.drawn;
    const places = (hud.state.places || []).filter((p) => p[4] > 0);
    // 0. what the game's tip asks for, at its home in the layout (round 2)
    // (H10) in this order: a button that takes the player on, the knobs and the keys the tip asks for, and last a button
    // that only closes, skips or leaves (the controls lesson's foot says PRESS HOME TO RETURN and PLAY: SKIP THIS STEP
    // the whole time; the hand on HOME there led a new player out of the lesson instead of to the keys it asked for)
    if (ctx) {
      const exit = (k) => /^(CLOSE|SKIP|LEAVE|BACK|NO|CANCEL|OUT)\b/.test(ctx.buttons[k]?.does || "");
      const tb = Object.keys(ctx.buttons || {}).filter((k) => ctx.buttons[k]?.tip);
      for (const k of tb) if (!exit(k)) out.push({ key: "tip:" + k, scenes: [chipScene(+k)] });
      for (const k in ctx.knobs || {}) if (ctx.knobs[k]?.tip) out.push(knobHint(+k, "tipknob:" + k));
      const half = ctx.keysTip && [...document.querySelectorAll(".hk-half.on")].find(visible);
      if (half) out.push({ key: "tipkeys", scenes: [{ g: "tap", at: () => {   // (the middle of the keys shown: a half may be cut to its side, H10)
        const ks = [...half.querySelectorAll(".hk-key.w")].filter((e) => !e.classList.contains("off")).map((e) => e.getBoundingClientRect());
        const q = half.getBoundingClientRect(), l = ks.length ? Math.min(...ks.map((r) => r.left)) : q.left, r = ks.length ? Math.max(...ks.map((r) => r.right)) : q.right;
        return [(l + r) / 2, q.top + q.height * 0.76]; } }] });
      for (const k of tb) if (exit(k)) out.push({ key: "tip:" + k, scenes: [chipScene(+k)] });
    }
    // 1. a breathing light's chip
    let drawnBreath = false;
    for (let id = 0; id < 14; id++) {
      const breath = id === 12 ? !!(b >> 15 & 1) && !(b >> 14 & 1) : !!(br >> id & 1);
      if (breath && drawn(id)) drawnBreath = true;
      const offered = !ctx || ctx.fallback || (ctx.buttons?.[id]?.prio || 0) >= 2;   // (as the core: a breathing light alone, on a button the game does not offer, is not a call - H8, round 2)
      if (breath && !drawn(id) && offered) out.push({ key: "pulse:" + id, scenes: [chipScene(id)] });
    }
    // 2. the ground and the air (the course, the cave)
    const roll = places.find((p) => p[4] === K.ROLL);
    if (roll) out.push({ key: "roll", scenes: rollScenes(roll) });
    // (a light breathing on a button the picture draws: the game calls for it there, so its drawn place comes next)
    const p = bestPlace(places), pk = p && "place:" + p.slice(0, 5).join(",");
    if (p && drawnBreath && p[4] === K.BTN) out.push({ key: pk, scenes: [placeScene(p)] });
    // 3. what the screen offers, never used yet
    if (ctx && ctx.buttons) {
      const knows = (id) => (hud.knows ? hud.knows(id) : usedBtns.has(id));   // (H7: used where it did what it does now)
      const ids = Object.keys(ctx.buttons).map(Number).filter((id) => ctx.buttons[id] && ctx.buttons[id].prio >= 2 && !ctx.buttons[id].drawn && !knows(id));
      for (const id of ids) if (!out.some((o) => o.key === "pulse:" + id)) out.push({ key: "offer:" + id, scenes: [chipScene(id)] });
    }
    // 4. the most useful drawn place: the whole picture where it is one button (tap anywhere), else a small place
    const whole = places.find((q) => (q[4] === K.SWIPE || q[4] === K.BTN) && q[2] * q[3] >= 28800);
    if (whole) out.push({ key: "whole", scenes: [{ g: "tap", at: () => g2c(whole[0] + whole[2] / 2, whole[1] + whole[3] * 0.42) }] });
    if (p && !out.some((o) => o.key === pk)) out.push({ key: pk, scenes: [placeScene(p)] });
    // 5. the keyboard tool, where keys play and none are drawn; an offered knob on its open strip
    if (ctx && ctx.keys === 1 && !ctx.keysDrawn && !ctx.keysBy) {
      const tool = keysTool();
      if (tool) out.push({ key: "keys", follow: visible(tool) ? null : { tool: "keys" }, scenes: [{ g: "tap", at: () => (visible(tool) ? centreOf(tool.getBoundingClientRect()) : centreOf(hud.chipRect(-1))) }] });
    }
    if (ctx && ctx.knobs && hud.railOpen && hud.railOpen("knobs")) {
      const k = Object.keys(ctx.knobs).map(Number).find((id) => ctx.knobs[id] && ctx.knobs[id].prio >= 2);
      const strip = k !== undefined && document.querySelector(`.hud-rail.open .hud-knob[data-e="${k}"]`);
      if (strip && visible(strip)) out.push({ key: "knob:" + k, scenes: [{ g: "updown", amp: strip.getBoundingClientRect().height * 0.28, at: () => centreOf(strip.getBoundingClientRect()) }] });
    } else if (ctx && ctx.knobs && !roll && !places.some((q) => q[4] === K.ENC || q[4] === K.RING || q[4] === K.STONE)) {
      // (H7) a knob the screen offers that the picture draws nowhere: the knobs' tab, and once that side is open the
      // hand goes on to the strip (follow, below)
      const k = Object.keys(ctx.knobs).map(Number).find((id) => ctx.knobs[id] && ctx.knobs[id].prio >= 2);
      if (k !== undefined) out.push(knobHint(k, "knobtab:" + k));
    }
    return out;
  }
  // a chip: tapped (low on it, so its name stays readable under the finger), or held where holding is all it does
  // here. A chip that is not out (tucked into a closed rail): its tab, tapped, which opens the rail where it is
  const onTab = (r) => [...document.querySelectorAll(".hud-tab")].some((t) => { const q = t.getBoundingClientRect(); return q.left === r.left && q.top === r.top && q.width === r.width; });
  function chipScene(id) {
    const bt = hud.state.ctx?.buttons?.[id], r0 = hud.chipRect(id), tab = onTab(r0);
    const g = !tab && bt && !bt.does && bt.hold ? "hold" : "tap";
    return { g, tab, id, at: () => { const r = hud.chipRect(id); return onTab(r) ? centreOf(r) : [r.left + r.width / 2, r.top + r.height * 0.74]; } };
  }
  // a knob: its wheel dragged up and down where it shows (called, or its side open); else its side's tab tapped, and
  // when that side is opened the hand goes on to the wheel (round 2: a knob may live on either side)
  function knobHint(k, key) {
    const r0 = hud.knobRect ? hud.knobRect(k) : null;
    if (!r0) return { key, scenes: [] };
    if (onTab(r0)) return { key, follow: { knob: k }, scenes: [{ g: "tap", at: () => centreOf(hud.knobRect(k)) }] };
    return { key, scenes: [{ g: "updown", amp: r0.height * 0.28, at: () => centreOf(hud.knobRect(k)) }] };
  }
  function keysTool() {
    const z = hud.zone("left");
    if (!z) return null;
    return [...document.querySelectorAll(".hud-tool")].find((t) => /^keys?/i.test(t.dataset.tool || "") || /^KEYS$/i.test(t.textContent.trim())) || null;
  }
  // The ground and the air round Rock (hud.state.roll: where he is, TCH_ROLL's argument, sent by the worklet): a slide
  // along the ground just under his middle, forward (to the right), then a tap in the air over him, a hop's height up
  // (docs/TOUCH.md: under his middle is the ground, 6 px over it the air). Never on another place the picture draws (the
  // controls box is HOME): the point moves up or down until it is clear. With no position known, the picture's lower
  // and upper parts
  function rollScenes(p) {
    const others = () => (hud.state.places || []).filter((q) => q[4] > 0 && q[4] !== K.ROLL);
    const free = (x, y) => !others().some((q) => x >= q[0] - 6 && x < q[0] + q[2] + 6 && y >= q[1] - 6 && y < q[1] + q[3] + 6);
    const rock = () => hud.state.roll || [120, 150];
    const pick = (x, ys) => ys.find((y) => y > 6 && y < 234 && free(x, y)) ?? ys[0];
    const ground = () => { const [x, y] = rock(); return [x, pick(x, [y + 14, y + 24, y + 8, y + 36])]; };
    return [
      { g: "slide", at: () => { const [x, y] = ground(); return g2c(x - 48, y); }, to: () => { const [x, y] = ground(); return g2c(x + 48, y); } },
      { g: "tap", at: () => { const [x, y] = rock(); return g2c(x, pick(x, [y - 62, y - 80, y - 44, y - 100, y - 30])); } },
    ];
  }
  function bestPlace(places) {
    const m = hud.api.margin ? hud.api.margin() : 0;
    const inView = (p) => p[0] + p[2] > -m && p[0] < 240 + m && p[1] + p[3] > 0 && p[1] < 240;
    const small = places.filter((p) => inView(p) && p[2] * p[3] < 28800 && p[4] !== K.ROLL);
    const rank = [K.BTN, K.LINE, K.SWIPE, K.KEY, K.KEYS, K.ROAD, K.ENC, K.RING, K.STONE, K.GEODE];
    small.sort((a, b2) => rank.indexOf(a[4]) - rank.indexOf(b2[4]) || b2[2] - a[2] || a[1] - b2[1]);
    if (small.length) return small[0];
    const big = places.filter((p) => inView(p) && (p[4] === K.ROAD || p[4] === K.GEODE || p[4] === K.KEYS));
    return big[0] || null;
  }
  function placeScene(p) {
    const cx = p[0] + p[2] / 2, cy = p[1] + p[3] / 2;
    if (p[4] === K.KEY) {                         // (H7) a row of drawn keys: a finger brushed along it, as the screens ask
      const row = (hud.state.places || []).filter((q) => q[4] === K.KEY && Math.abs(q[1] - p[1]) <= 2).sort((a, b2) => a[0] - b2[0]);
      if (row.length >= 4) {
        const a = row[0], z = row[Math.min(row.length - 1, 7)];
        return { g: "slide", at: () => g2c(a[0] + a[2] / 2, a[1] + a[3] / 2), to: () => g2c(z[0] + z[2] / 2, z[1] + z[3] / 2) };
      }
    }
    switch (p[4]) {
      case K.ENC: return { g: "slide", at: () => g2c(p[0] + p[2] * 0.25, cy), to: () => g2c(p[0] + p[2] * 0.75, cy) };   // (along a bar, right is up)
      case K.RING: return { g: "slide", at: () => g2c(cx - p[2] * 0.22, p[1] + 5), to: () => g2c(cx + p[2] * 0.22, p[1] + 5) };   // (over the ring's top: clockwise)
      case K.STONE: return { g: "updown", at: () => g2c(cx, cy) };
      case K.GEODE: return { g: "tap", at: () => g2c(cx, p[1] + 4) };   // (its rim knocked)
      default: return { g: "tap", at: () => g2c(cx, cy) };
    }
  }

  // ---- one at a time: the order, three times the same, a full round
  function next() {
    const list = candidates();
    if (!list.length) return;
    if (skip >= list.length) {                    // a full round: the buttons' rail, once, so everything there is is seen
      skip = 0; repeats = 0; lastKey = "";
      if (!roundOpened && hud.rail) {
        roundOpened = true; selfRail = true;
        try { hud.rail("buttons", true); } finally { selfRail = false; }
        log.push({ key: "rail", t: performance.now() });
        return;
      }
    }
    const h = list[Math.min(skip, list.length - 1)];
    repeats = h.key === lastKey ? repeats + 1 : 1;
    lastKey = h.key;
    if (repeats >= REPEAT) { skip++; repeats = 0; lastKey = ""; }
    show(h);
  }

  // ---- drawing: the hand at the screen's own sharpness
  function show(h) {
    stop();
    // (H7) a hint that tapped a tab: when that rail is then opened, the hand goes straight on to the button or knob
    // it was about, in the rail, so the tab tap leads somewhere and the player is not left to read a list
    const sc = h.scenes[0];
    follow = sc && sc.tab && sc.id !== undefined ? { btn: sc.id, t: performance.now() } : h.follow ? { ...h.follow, t: performance.now() } : null;
    const dpr = Math.min(3, devicePixelRatio || 1);
    cv.width = Math.round(innerWidth * dpr); cv.height = Math.round(innerHeight * dpr);
    showing = { h, t0: performance.now(), dpr };
    log.push({ key: h.key, g: h.scenes.map((s) => s.g).join("+"), at: h.scenes.map((s) => s.at().map(Math.round)), t: showing.t0 });
    frame();
  }
  function stop() {
    if (anim) cancelAnimationFrame(anim);
    anim = 0;
    if (showing) { showing = null; c.setTransform(1, 0, 0, 1, 0, 0); c.clearRect(0, 0, cv.width, cv.height); }
  }
  const ease = (k) => (k <= 0 ? 0 : k >= 1 ? 1 : 1 - (1 - k) * (1 - k) * (1 - k));
  const smooth = (k) => (k <= 0 ? 0 : k >= 1 ? 1 : k * k * (3 - 2 * k));
  function frame() {
    anim = 0;
    if (!showing) return;
    const { h, t0, dpr } = showing, t = showing.frozen ?? performance.now() - t0, per = T.show, i = Math.floor(t / per);
    c.setTransform(1, 0, 0, 1, 0, 0); c.clearRect(0, 0, cv.width, cv.height);
    if (i >= h.scenes.length) { showing = null; return; }
    c.setTransform(dpr, 0, 0, dpr, 0, 0);
    const s = h.scenes[i];
    drawScene(s, (t - i * per) * SHOW_MS / per);
    if (showing.frozen === undefined) anim = requestAnimationFrame(frame);
  }
  // the hand's size: about a game pixel a unit, as Ben's hand is drawn in the game's picture, kept between 1.3 and 2.2
  const unit = () => Math.max(1.3, Math.min(2.2, hud.api.screenRect().height / 240));
  // (H7) a target near the window's foot: the hand comes from above, pointing down, so it is seen whole
  const low = (y) => y > innerHeight - 52 * unit();
  function hand(x, y, a, pressed, flip) {
    const u = unit() * (pressed ? 0.94 : 1);
    c.save(); c.translate(x, y + (pressed ? 2 : 0) * (flip ? -1 : 1)); c.scale(u, u);
    if (flip) c.rotate(Math.PI);
    pointingHand(c, 0, 0, a);
    c.restore();
  }
  function ring(x, y, r, a, w = 2.5) { c.save(); c.globalAlpha = a; c.strokeStyle = TEAL; c.lineWidth = w; c.beginPath(); c.arc(x, y, r, 0, 7); c.stroke(); c.restore(); }
  function dot(x, y, a) { c.save(); c.globalAlpha = a * 0.55; c.fillStyle = TEAL; c.beginPath(); c.arc(x, y, 9, 0, 7); c.fill(); c.restore(); }
  // t in ms, 0..2600: comes in (0-600), does its gesture, fades (the last 400)
  function drawScene(s, t) {
    const [tx, ty] = s.at(), U = unit(), flip = low(ty);
    const fade = t < 200 ? t / 200 : t > SHOW_MS - 400 ? Math.max(0, (SHOW_MS - t) / 400) : 1;
    const come = ease(t / 600), fx = tx + 70 * U * (1 - come), fy = ty + (flip ? -90 : 90) * U * (1 - come);   // (in from the lower right; from above when flipped)
    const H = (x, y, a, p) => hand(x, y, a, p, flip);
    if (s.g === "tap") {
      const taps = [800, 1500], pressed = taps.some((p) => t > p && t < p + 200);
      for (const p of taps) { const d = t - p; if (d > 0 && d < 600) ring(tx, ty, 10 + d / 12, fade * (1 - d / 600)); }
      if (pressed) dot(tx, ty, fade);
      H(fx, fy, fade * 0.96, pressed);
    } else if (s.g === "hold") {
      const p0 = 750, p1 = 2050, pressed = t > p0 && t < p1;
      if (t > p0) {                               // a ring filling round the finger while it stays
        const k = Math.min(1, (t - p0) / (p1 - p0 - 150));
        c.save(); c.globalAlpha = fade * 0.35; c.strokeStyle = TEAL; c.lineWidth = 4; c.beginPath(); c.arc(tx, ty, 22, 0, 7); c.stroke();
        c.globalAlpha = fade; c.beginPath(); c.arc(tx, ty, 22, -Math.PI / 2, -Math.PI / 2 + k * Math.PI * 2); c.stroke(); c.restore();
      }
      if (pressed) dot(tx, ty, fade);
      H(fx, fy, fade * 0.96, pressed);
    } else if (s.g === "slide") {
      const [ex, ey] = s.to(), p0 = 650, p1 = 1700, k = smooth((t - p0) / (p1 - p0));
      const pressed = t > p0 - 50 && t < p1 + 100;
      const x = t < p0 ? fx : tx + (ex - tx) * k, y = t < p0 ? fy : ty + (ey - ty) * k;
      if (t > p0) {                               // the trail, and the way it goes
        c.save(); c.globalAlpha = fade * 0.85; c.strokeStyle = TEAL; c.lineWidth = 4; c.lineCap = "round";
        c.beginPath(); c.moveTo(tx, ty); c.lineTo(x, y); c.stroke();
        if (k > 0.98) {
          const a = Math.atan2(ey - ty, ex - tx), L = 12;
          c.beginPath(); c.moveTo(ex + 14 * Math.cos(a), ey + 14 * Math.sin(a));
          c.lineTo(ex + 14 * Math.cos(a) - L * Math.cos(a - 0.6), ey + 14 * Math.sin(a) - L * Math.sin(a - 0.6));
          c.moveTo(ex + 14 * Math.cos(a), ey + 14 * Math.sin(a));
          c.lineTo(ex + 14 * Math.cos(a) - L * Math.cos(a + 0.6), ey + 14 * Math.sin(a) - L * Math.sin(a + 0.6));
          c.stroke();
        }
        c.restore();
      }
      if (pressed) dot(x, y, fade);
      H(x, y, fade * 0.96, pressed);
    } else if (s.g === "updown") {                // a knob strip: dragged up, down, up
      const p0 = 650, p1 = 2050, A = s.amp || 26 * U / 1.6;
      const pressed = t > p0 - 50 && t < p1 + 80, k = (t - p0) / (p1 - p0);
      const dy = t < p0 || t > p1 ? 0 : -Math.sin(k * Math.PI * 3) * A;
      const x = t < p0 ? fx : tx, y = t < p0 ? fy : ty + dy;
      if (pressed) {
        c.save(); c.globalAlpha = fade * 0.5; c.strokeStyle = TEAL; c.lineWidth = 4; c.lineCap = "round";
        c.beginPath(); c.moveTo(tx, ty - A); c.lineTo(tx, ty + A); c.stroke(); c.restore();
        dot(x, y, fade);
      }
      H(x, y, fade * 0.96, pressed);
    }
  }

  const api = {
    time(wait, show) { T.wait = wait ?? WAIT_MS; T.show = show ?? SHOW_MS; idle = 0; },
    get log() { return log; },
    get showing() { return showing ? showing.h.key : null; },
    idle: () => idle,
    candidates: () => candidates().map((h) => h.key),
    // (tests, frame strips) the hint now shown held still at ms into it; show(key) shows that candidate now
    pose(ms) { if (showing) { showing.frozen = ms; showing.t0 = performance.now() - ms; if (anim) cancelAnimationFrame(anim); frame(); } },
    show(key) { const h = candidates().find((x) => x.key === key); if (h) show(h); return !!h; },
    forget() { usedBtns.clear(); keepUsed(); },
    canvas: cv,
  };
  hud.hints = api;
  return api;
}
