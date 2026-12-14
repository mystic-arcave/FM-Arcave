// SPDX-License-Identifier: GPL-3.0-only
// FM-ARCAVE's emulator, the audio side: the WebAssembly FM-1 runs here, clocked by the sound the browser asks for.
// It gets { type: "load", wasm, store, bank, prof (the rock's place), seed, big, wide } and answers "ready"; then "buttons", "keys", "enc", "midi", "big" (BIG
// SCREEN on or off: the text a size smaller), "wide" { m } (the wide picture's margin, docs/WIDE.md) come in and
// "frame" (the screen when it changed, with its width fbw: 240 + 2 * the margin; the lights, MIDI out, the settings when they were saved, the rock's place when
// it was written) goes out, and "midi"
// (MIDI out between two frames, so a link to another FM-1 is not held up by the picture).
// "frame" also carries "hud" (web_hud: what the touch HUD needs to know of the game, web/emu/hud_ctx.js reads it) in the
// first frame and whenever it changed.
// "touch" { id, ph, x, y }: a finger on the drawn screen (web/emu/touch.h); a finger going down is answered with
// "touch" { id, kind }, what it landed on; a frame carries "places" when the picture's touchable places changed.
// (tests) "call" { id, fn, args }: one of a few of the game's test exports, answered "called" { id, v }.
class FmArcave extends AudioWorkletProcessor {
  constructor() {
    super();
    this.ex = null; this.draws = -1; this.gen = 0; this.count = 0; this.hidden = false;
    this.port.onmessage = (e) => this.on(e.data);
  }
  async on(m) {
    if (m.type === "load") {
      try {
        const { instance } = await WebAssembly.instantiate(m.wasm, {});
        const ex = instance.exports;
        if (ex._initialize) ex._initialize();
        if (m.store && m.store.length) {
          new Uint8Array(ex.memory.buffer, ex.web_store(), m.store.length).set(m.store);
          ex.web_store_set(m.store.length);
        }
        if (m.bank && m.bank.length && ex.web_bank && m.bank.length <= ex.web_bank_len())   // (the machine bank, as the browser keeps it)
          new Uint8Array(ex.memory.buffer, ex.web_bank(), m.bank.length).set(m.bank);
        if (ex.web_prof) {                        // (the rock's own place: the browser game's, or with PLAY WITH MY FM-1 the FM-1's)
          const p = ex.web_prof();
          if (m.prof && m.prof.length === ex.web_prof_len()) new Uint8Array(ex.memory.buffer, p, m.prof.length).set(m.prof);
        }
        if (m.seed && ex.web_seed) ex.web_seed(m.seed >>> 0);   // (a new rock's id: the browser's own randomness in it)
        ex.web_boot();
        if (this.ringOn && ex.web_fmv) ex.web_fmv(1);   // (the game started again from the FM-1's save: it goes on telling)
        this.pgen = ex.web_prof_gen ? ex.web_prof_gen() : 0;
        ex.web_big(m.big ? 1 : 0);
        if (ex.web_wide) ex.web_wide(m.wide | 0);
        this.gen = ex.web_store_gen(); this.draws = -1;   // (started again from another save: the whole picture)
        this.hgen = -1;                           // (the HUD's block: in the first frame)
        this.ex = ex;
        this.port.postMessage({ type: "ready" });
      } catch (err) { this.port.postMessage({ type: "error", text: String(err) }); }
      return;
    }
    const ex = this.ex;
    if (!ex) return;
    if (m.type === "buttons") ex.web_buttons(m.mask >>> 0);
    else if (m.type === "keys") ex.web_keys(m.mask >>> 0);
    else if (m.type === "enc") ex.web_enc(m.id, m.n);
    else if (m.type === "midi") ex.web_midi(m.st, m.d1, m.d2);
    else if (m.type === "hidden") this.hidden = m.on;
    else if (m.type === "big") ex.web_big(m.on ? 1 : 0);
    else if (m.type === "wide") { if (ex.web_wide) ex.web_wide(m.m | 0); }
    else if (m.type === "ring") { this.ringOn = !!m.on; if (ex.web_fmv) ex.web_fmv(m.on ? 1 : 0); }   // (an FM-1 that shows THE RING is linked, or gone)
    else if (m.type === "save") ex.web_save_now();             // (the next frame carries it)
    else if (m.type === "call" && /^web_(touch_goto|touch_pl|to_room|to_ledge|room_open|peek|scene|mach|room|duo|hud_gen|room_hat|lang_step|lang_now)$/.test(m.fn) && ex[m.fn])   // (tests: a screen, the game's state)
      this.port.postMessage({ type: "called", id: m.id, v: ex[m.fn](...(m.args || [])) >>> 0 });
    else if (m.type === "touch" && ex.web_touch) {
      const k = ex.web_touch(m.id | 0, m.ph, Math.round(m.x * 16), Math.round(m.y * 16));
      if (m.ph === 0) this.port.postMessage({ type: "touch", id: m.id, kind: k });
    }
  }
  process(_in, out) {
    const ex = this.ex, o = out[0];
    if (!ex) return true;
    const n = o[0].length;
    ex.web_render(n);
    o[0].set(new Float32Array(ex.memory.buffer, ex.web_out_l(), n));
    if (o[1]) o[1].set(new Float32Array(ex.memory.buffer, ex.web_out_r(), n));
    this.count += n;
    if (this.count < (this.hidden ? 11025 : 1470)) {             // between pictures: MIDI out at once (UNDERSONG's link, the clock)
      const out = [];
      for (let v; (v = ex.web_midi_out()) >= 0;) out.push(v);
      if (out.length) this.port.postMessage({ type: "midi", midi: out });
    }
    if (ex.web_fmv_out) {                         // (THE RING: what the FM-1 this game is played with shows, as it happens)
      let ring = null;
      for (let v; (v = ex.web_fmv_out()) >= 0;) (ring ||= []).push(v);
      if (ring) this.port.postMessage({ type: "ring", cc: ring });
    }
    if (this.count >= (this.hidden ? 11025 : 1470)) {            // 30 times a second; 4 when the tab is hidden
      this.count = 0;
      const msg = { type: "frame", leds: [ex.web_lit_buttons(), ex.web_lit_keys(), ex.web_dim_keys(), ex.web_breath_buttons()], midi: [],
                    clock: ex.web_clock_q8(), bpm: ex.web_bpm_q8(), state: ex.web_scene() };
      for (let v; (v = ex.web_midi_out()) >= 0;) msg.midi.push(v);
      const d = ex.web_screen_draws();
      const tr = [];
      if (d !== this.draws) {
        this.draws = d;
        msg.fbw = ex.web_screen_w ? ex.web_screen_w() : 240;
        msg.fb = new Uint16Array(ex.memory.buffer, ex.web_screen(), msg.fbw * 240).slice();
        tr.push(msg.fb.buffer);
      }
      if (ex.web_duo_hint) {                      // (the local test build: what the CPU friend says, when it changes)
        const p = ex.web_duo_hint(), b = new Uint8Array(ex.memory.buffer, p, 128); let s = "";
        for (let i = 0; i < 128 && b[i]; i++) s += String.fromCharCode(b[i]);
        if (s !== this.hint) { this.hint = s; msg.hint = s; }
      }
      if (ex.web_touch_gen && ex.web_touch_gen() !== this.tgen) {   // (the places a finger can find, when they change)
        this.tgen = ex.web_touch_gen();
        const p = new Int16Array(ex.memory.buffer, ex.web_touch_places(), 481), n = p[0];
        const pl = p.slice(0, 1 + n * 5), key = pl.join(",");
        if (key !== this.tkey) { this.tkey = key; msg.places = pl; }
      }
      if (ex.web_touch_arg) {                     // (where Rock is on a rolling picture, TCH_ROLL's argument: the touch HUD's hints)
        const p = new Int16Array(ex.memory.buffer, ex.web_touch_places(), 481); let a = -1;
        for (let i = 0; i < p[0]; i++) if (p[5 + i * 5] === 6) { a = ex.web_touch_arg(i); break; }
        const roll = a < 0 ? "" : ((a & 4095) - 1024) + "," + ((a >>> 12 & 4095) - 1024);
        if (roll !== this.roll) { this.roll = roll; msg.roll = roll ? roll.split(",").map(Number) : []; }
      }
      if (ex.web_hud_gen && ex.web_hud_gen() !== this.hgen) {   // (the game's context for the touch HUD, when it changes)
        this.hgen = ex.web_hud_gen();
        msg.hud = new Uint8Array(ex.memory.buffer, ex.web_hud(), ex.web_hud_len()).slice();
      }
      if (ex.web_prof_gen && ex.web_prof_gen() !== this.pgen) {   // (the rock's place, when it was written)
        this.pgen = ex.web_prof_gen();
        msg.prof = new Uint8Array(ex.memory.buffer, ex.web_prof(), ex.web_prof_len()).slice();
      }
      const g = ex.web_store_gen();
      if (g !== this.gen) { this.gen = g; msg.store = new Uint8Array(ex.memory.buffer, ex.web_store(), ex.web_store_len()).slice(); }
      this.port.postMessage(msg, tr);
    }
    return true;
  }
}
registerProcessor("fm-arcave", FmArcave);
