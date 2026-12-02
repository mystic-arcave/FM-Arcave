// SPDX-License-Identifier: GPL-3.0-only
// The emulator page "like an app" (touch HUD, design point 8; docs: fm-1 arcave/touch-hud-prompts.md, H3): what a phone
// does to a web page, undone where the browser lets us, while the game is played in FULL SCREEN.
//
//   appShell({ fm, isFull, audio })    once, at the end of the page's script
//     fm      what mountFm1 returned (only fm.full is used: the home-screen start)
//     isFull  () -> true while the game is in FULL SCREEN (the `full` class on #fm)
//     audio   () -> the page's AudioContext, or null before the game has started
//
// What it does:
//   - the page full-bleed (viewport-fit=cover, in the page's <head>); in FULL SCREEN no pinch or double-tap zoom, no
//     scrolling, no pull-to-refresh, no selection, no long-press menu, no iOS magnifier, and a back swipe that stays
//   - the screen kept awake while the game runs (Wake Lock, taken again whenever the page comes back)
//   - the sound resumed when the page comes back (and at the next touch, where the browser wants one)
//   - the phone held sideways in FULL SCREEN where the browser allows a lock (Android); the one place for it
//   - the window's real height as --app-h (the address bar comes and goes), so the picture is never cut
//   - the safe areas as --sal --sar --sat --sab (CSS px), for the HUD
//   - started from the home screen: straight into the game as BEST ENJOYED IN LANDSCAPE does
//   - an iPhone (no full screen for pages): one quiet, dismissable line on the phone's first screen, ADD TO HOME SCREEN
//     FOR FULL SCREEN, with the share icon drawn
// No service worker: a stale copy of the game or the installer is worse than no offline play.

export const APP_CSS = `
:root{--sal:env(safe-area-inset-left,0px);--sar:env(safe-area-inset-right,0px);--sat:env(safe-area-inset-top,0px);--sab:env(safe-area-inset-bottom,0px);--app-h:100vh;--app-h:100dvh;--app-w:100vw}
html{-webkit-text-size-adjust:100%;text-size-adjust:100%}
html.app-touch{overscroll-behavior:none;-webkit-tap-highlight-color:transparent}
html.app-full,html.app-full body{overflow:hidden;overscroll-behavior:none;touch-action:none;height:100%}
html.app-full *{-webkit-user-select:none;user-select:none;-webkit-touch-callout:none}
@media (orientation:landscape){
html.app-full .fm1.big.full{bottom:auto;height:var(--app-h)}
html.app-full .fm1.big.full .fm1-screen{width:min(var(--app-w),calc(var(--app-h) * var(--ar,1)))!important}}
.app-tip{display:flex;align-items:center;justify-content:center;gap:10px;margin:2px auto 0;min-height:44px;color:var(--mute,#7d8590);font:400 15px/1.3 var(--pix,monospace);letter-spacing:.08em;text-align:left}
.app-tip[hidden]{display:none}
.app-tip svg{flex:none;width:22px;height:26px;fill:none;stroke:#7fe6d2;stroke-width:2.2;stroke-linecap:round;stroke-linejoin:round}
.app-tip button{flex:none;display:grid;place-items:center;width:44px;height:44px;margin-right:-10px;padding:0;background:none;border:0;color:var(--mute,#7d8590);cursor:pointer;touch-action:manipulation}
.app-tip button svg{width:14px;height:14px;stroke:currentColor}
.app-go{position:fixed;inset:0;z-index:110;display:grid;place-content:center;justify-items:center;gap:18px;padding:24px;background:#000;color:#fff1d6;font:400 24px/1.2 var(--p20,monospace);letter-spacing:.12em;text-align:center;cursor:pointer;touch-action:manipulation}
.app-go[hidden]{display:none}
.app-go img{width:96px;height:96px;border-radius:22%;image-rendering:pixelated}
.app-go b{font-weight:400;color:#fff}
.app-go small{font:400 15px/1.3 var(--pix,monospace);color:#7d8590;letter-spacing:.08em}
.app-go i{display:block;width:56px;height:56px;border:2px solid #7fe6d2;border-radius:50%;animation:app-go 1.6s ease-in-out infinite}
@keyframes app-go{0%,100%{transform:scale(.8);opacity:.35}50%{transform:scale(1);opacity:1}}
@media (prefers-reduced-motion:reduce){.app-go i{animation:none}}
`;

const TIP_KEY = "fm-arcave-app-tip";               // (the home-screen line, once dismissed: not shown again in this browser)

export function appShell({ fm, isFull, audio }) {
  const doc = document, root = doc.documentElement, $ = (id) => doc.getElementById(id);
  doc.head.appendChild(Object.assign(doc.createElement("style"), { textContent: APP_CSS }));
  const mq = (q) => matchMedia(q).matches;
  const touch = mq("(pointer: coarse)");
  const PHONE = touch && Math.min(screen.width, screen.height) < 600;   // (as the page's own PHONE)
  const IOS = /iPhone|iPad|iPod/.test(navigator.userAgent)   // (an iPad says it is a Mac: a touch screen and WebKit's gestures tell)
    || (navigator.platform === "MacIntel" && navigator.maxTouchPoints > 1 && "GestureEvent" in window);
  const HOME = mq("(display-mode: fullscreen)") || mq("(display-mode: standalone)") || navigator.standalone === true;
  const CAN_FS = !!(root.requestFullscreen || root.webkitRequestFullscreen);
  if (touch) root.classList.add("app-touch");
  if (HOME) root.classList.add("app-home");
  const full = () => { try { return !!isFull(); } catch (e) { return false; } };
  const ctx = () => { try { return audio() || null; } catch (e) { return null; } };
  const state = { full: false, wakeAsked: 0, wake: null, resumed: 0, guard: false, tip: false, home: HOME, ios: IOS };

  // ---- the window's size: the visible height (iOS's address bar) and the safe areas, as CSS variables ----
  const probe = doc.createElement("div");
  probe.setAttribute("aria-hidden", "true");
  probe.style.cssText = "position:fixed;left:0;top:0;width:0;height:0;visibility:hidden;pointer-events:none;"
    + "padding:env(safe-area-inset-top,0px) env(safe-area-inset-right,0px) env(safe-area-inset-bottom,0px) env(safe-area-inset-left,0px)";
  doc.body.appendChild(probe);
  function measure() {
    const v = window.visualViewport, s = getComputedStyle(probe);
    const h = v ? Math.round(v.height * (v.scale || 1)) : innerHeight, w = v ? Math.round(v.width * (v.scale || 1)) : innerWidth;
    const set = (k, x) => { if (root.style.getPropertyValue(k) !== x) root.style.setProperty(k, x); };
    set("--app-h", Math.min(h, innerHeight) + "px"); set("--app-w", Math.min(w, innerWidth) + "px");
    set("--sat", s.paddingTop); set("--sar", s.paddingRight); set("--sab", s.paddingBottom); set("--sal", s.paddingLeft);
    if (state.full && (scrollX || scrollY)) scrollTo(0, 0);   // (the picture where it belongs, whatever iOS scrolled)
  }
  measure();
  addEventListener("resize", measure);
  addEventListener("orientationchange", () => setTimeout(measure, 120));
  if (window.visualViewport) { visualViewport.addEventListener("resize", measure); visualViewport.addEventListener("scroll", measure); }

  // ---- FULL SCREEN: no zoom, no scroll, no selection; the viewport fixed at 1 while it lasts ----
  const vp = doc.querySelector('meta[name="viewport"]');
  const vpBase = vp ? vp.getAttribute("content") : "";
  function enterLeave() {
    const on = full();
    if (on === state.full) return;
    state.full = on;
    root.classList.toggle("app-full", on);
    if (vp) vp.setAttribute("content", on ? vpBase + ", maximum-scale=1, user-scalable=no" : vpBase);
    if (on) { scrollTo(0, 0); guardOn(); } else guardOff();
    measure(); wake();
  }
  const host = $("fm");
  if (host) new MutationObserver(enterLeave).observe(host, { attributes: true, attributeFilter: ["class"] });
  // (a finger may scroll a list of the HUD that is taller than the window; everything else stays put)
  const scrolls = (el) => {
    for (let e = el; e && e !== doc.body && e !== root; e = e.parentElement) {
      if (e.scrollHeight > e.clientHeight + 1 || e.scrollWidth > e.clientWidth + 1) {
        const s = getComputedStyle(e);
        if (/(auto|scroll)/.test(s.overflowY + s.overflowX)) return true;
      }
    }
    return false;
  };
  doc.addEventListener("touchmove", (e) => {
    if (!state.full || !e.cancelable) return;
    if (e.touches.length > 1 || !scrolls(e.target)) e.preventDefault();
  }, { passive: false, capture: true });
  for (const g of ["gesturestart", "gesturechange", "gestureend"]) doc.addEventListener(g, (e) => { if (state.full) e.preventDefault(); }, { passive: false });
  doc.addEventListener("dblclick", (e) => { if (state.full && e.cancelable) e.preventDefault(); }, { passive: false });
  doc.addEventListener("selectstart", (e) => { if (state.full) e.preventDefault(); });
  doc.addEventListener("contextmenu", (e) => {
    if (state.full || (touch && e.target.closest && e.target.closest("#fm,#choose,#turn"))) e.preventDefault();
  });
  // iOS Safari: a finger that starts at the very edge of the picture is a back swipe; on the picture it is play
  if (IOS) doc.addEventListener("touchstart", (e) => {
    if (!state.full || !e.cancelable || e.touches.length !== 1) return;
    const t = e.touches[0];
    if ((t.clientX < 24 || t.clientX > innerWidth - 24) && e.target.closest && e.target.closest(".fm1-screen")) e.preventDefault();
  }, { passive: false, capture: true });
  // a back swipe or the back button while playing: one step of history of our own, so it stays in the game
  const GUARD = { fmArcaveFull: 1 };
  let leaving = false;
  function guardOn() {
    if (history.state && history.state.fmArcaveFull) return;
    try { history.pushState(GUARD, ""); state.guard = true; } catch (e) {}
  }
  function guardOff() {
    if (history.state && history.state.fmArcaveFull) { leaving = true; history.back(); }
    state.guard = false;
  }
  addEventListener("popstate", () => {
    if (leaving) { leaving = false; return; }
    if (state.full) guardOn();                      // (still playing: back is not the way out, EXIT FULL SCREEN is)
  });

  // ---- the phone held sideways in FULL SCREEN, where the browser allows (Android); an iPhone cannot ----
  doc.addEventListener("fullscreenchange", () => {
    const o = screen.orientation;
    if (!PHONE || !o) return;
    if (doc.fullscreenElement && o.lock) o.lock("landscape").catch(() => {});
    else if (!doc.fullscreenElement && o.unlock && !HOME) { try { o.unlock(); } catch (e) {} }
  });

  // ---- the screen kept awake while the game runs ----
  async function wake() {
    if (!navigator.wakeLock || state.wake || doc.hidden || !ctx()) return;
    state.wakeAsked++;
    try {
      const l = await navigator.wakeLock.request("screen");
      state.wake = l;
      l.addEventListener("release", () => { if (state.wake === l) state.wake = null; });
    } catch (e) { /* (refused: battery saver, or no permission; asked again at the next touch) */ }
  }

  // ---- the sound again when the page comes back (iOS "interrupted"; anywhere "suspended") ----
  function resume() {
    const a = ctx();
    if (a && a.state !== "running" && a.state !== "closed") { state.resumed++; a.resume().catch(() => {}); }
  }
  function back() { if (doc.hidden) return; resume(); wake(); measure(); }
  doc.addEventListener("visibilitychange", back);
  addEventListener("pageshow", back);
  addEventListener("focus", back);
  // (where the browser wants a touch before sound may play again, the first touch after coming back gives it)
  for (const t of ["pointerdown", "touchend", "keydown"]) addEventListener(t, () => { resume(); wake(); }, { capture: true, passive: true });
  setInterval(wake, 3000);                         // (the game started meanwhile: the lock as soon as it shows)

  // ---- an iPhone: no full screen for pages; the way to one, on the phone's first screen ----
  const step0 = $("step0");
  let dismissed = false;
  try { dismissed = !!localStorage.getItem(TIP_KEY); } catch (e) {}
  if (step0 && IOS && !HOME && !CAN_FS && !dismissed) {
    const tip = doc.createElement("div");
    tip.className = "app-tip"; tip.id = "app-tip"; tip.setAttribute("role", "note");
    tip.innerHTML = '<svg viewBox="0 0 22 26" role="img" aria-label="Share"><path d="M11 2v13M6.5 6.5 11 2l4.5 4.5"/><path d="M7.5 10H4v14h14V10h-3.5"/></svg>'
      + "<span>ADD TO HOME SCREEN FOR FULL SCREEN</span>"
      + '<button type="button" aria-label="Hide this tip"><svg viewBox="0 0 14 14" aria-hidden="true"><path d="M2 2l10 10M12 2 2 12"/></svg></button>';
    tip.querySelector("button").addEventListener("click", (e) => {
      e.stopPropagation(); tip.hidden = true; state.tip = false;
      try { localStorage.setItem(TIP_KEY, "1"); } catch (err) {}
    });
    step0.appendChild(tip);
    state.tip = true;
  }

  // ---- started from the home screen: no question, the game as BEST ENJOYED IN LANDSCAPE starts it ----
  const go = doc.createElement("div");
  go.className = "app-go"; go.id = "app-go"; go.hidden = true; go.setAttribute("role", "button"); go.setAttribute("aria-label", "Tap to play");
  go.innerHTML = '<img src="app/icon-192.png" alt=""><b>FM-ARCAVE</b><i></i><small>TAP TO PLAY</small>';
  doc.body.appendChild(go);
  go.addEventListener("click", () => {
    go.hidden = true; resume();
    if (CAN_FS && !doc.fullscreenElement && full()) { try { fm.full(true); } catch (e) {} }   // (asked again inside the tap)
  });
  if (HOME && step0 && !step0.hidden && $("ph-land")) {
    $("ph-land").click();
    // (no touch yet: a browser may hold the sound back until one; then one tap, and the game is there)
    setTimeout(() => { const a = ctx(); if (a && a.state !== "running") go.hidden = false; }, 700);
  }

  enterLeave();
  window.__appshell = state;                       // (for tests/appshell_test.mjs)
  return state;
}
