// SPDX-License-Identifier: GPL-3.0-only
// The pictures in docs/TOUCH.md: the browser build (build/emu/fm-arcave.wasm) played by a finger alone, a frame every
// 40 ms, the finger drawn over each frame where it is (docs/touch/film.py turns them into GIFs).
//   node docs/touch/film.mjs && python3 docs/touch/film.py        (after web/emu/build.sh; Pillow)
import { readFileSync, writeFileSync, mkdirSync, rmSync } from "node:fs";
const OUT = "build/touch-film"; rmSync(OUT, { recursive: true, force: true }); mkdirSync(OUT, { recursive: true });
const WASM = readFileSync("build/emu/fm-arcave.wasm");
async function game(story4) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports; if (ex._initialize) ex._initialize();
  if (story4) { const s = new Uint8Array(192), v = new DataView(s.buffer); v.setUint32(0, 0x41434156, true); s[6] = 4; s[10] = 90; s[11] = 2; new Uint8Array(ex.memory.buffer, ex.web_store(), 192).set(s); ex.web_store_set(192); }
  ex.web_boot();
  return ex;
}
// a film: steps of [ms, finger] where finger is null (none) or [x, y, down]; a frame every 40 ms
function film(ex, name, steps) {
  const frames = []; let f = 0, fing = null, was = false;
  const grab = () => {
    const px = new Uint16Array(ex.memory.buffer, ex.web_screen(), 57600), o = Buffer.alloc(57600 * 3);
    for (let i = 0; i < 57600; i++) { const c = px[i]; o[i * 3] = (c >> 11) * 255 / 31; o[i * 3 + 1] = (c >> 5 & 63) * 255 / 63; o[i * 3 + 2] = (c & 31) * 255 / 31; }
    const n = String(f++).padStart(4, "0"); writeFileSync(`${OUT}/${name}-${n}.rgb`, o); frames.push(fing ? [fing[0], fing[1], fing[2] ? 1 : 0] : null);
  };
  for (const [ms, fg] of steps) {
    const t = Math.max(1, Math.round(ms / 40));
    for (let k = 0; k < t; k++) {
      const p = typeof fg === "function" ? fg(k / Math.max(1, t - 1)) : fg;
      if (p && p[2] && !was) ex.web_touch(1, 0, p[0] * 16, p[1] * 16);
      else if (p && p[2]) ex.web_touch(1, 1, p[0] * 16, p[1] * 16);
      else if (was && fing) ex.web_touch(1, 2, fing[0] * 16, fing[1] * 16);
      was = !!(p && p[2]); fing = p;
      for (let i = 0; i < 40; i++) ex.web_render(44);
      grab();
    }
  }
  writeFileSync(`${OUT}/${name}.json`, JSON.stringify(frames));
  console.log(name, frames.length, "frames");
}
const lerp = (a, b, t) => a + (b - a) * t;
const placeOf = (ex, kind) => { const p = new Int16Array(ex.memory.buffer, ex.web_touch_places(), 481); for (let i = 0; i < p[0]; i++) if (p[5 + i * 5] === kind) return [p[1 + i * 5], p[2 + i * 5], p[3 + i * 5], p[4 + i * 5], ex.web_touch_arg(i) >>> 0]; return null; };

{ // the course: woken by a tap, the ground pushed (twice), the air tapped high and low
  const ex = await game(false);
  const tapAt = (x, y) => [[120, [x, y, 1]], [200, [x, y, 0]]];
  const tap = () => { ex.web_touch(9, 0, 120 * 16, 120 * 16); for (let i = 0; i < 80; i++) ex.web_render(44); ex.web_touch(9, 2, 120 * 16, 120 * 16); };
  for (let i = 0; i < 3000; i++) ex.web_render(44); tap();   // (the title tapped on, the wide shot, tapped: Rock wakes)
  for (let i = 0; i < 2700; i++) ex.web_render(44); tap();
  for (let i = 0; i < 4600; i++) ex.web_render(44);
  const roll = placeOf(ex, 6), ry = (roll[4] >>> 12 & 4095) - 1024;
  const g = ry + 34;
  film(ex, "course", [
    [400, [40, g, 0]], [100, [40, g, 1]], [1200, (t) => [lerp(40, 210, t), g, 1]], [200, [210, g, 0]],
    [160, [40, g, 0]], [100, [40, g, 1]], [1000, (t) => [lerp(40, 200, t), g, 1]], [200, [200, g, 0]],
    [300, [150, 40, 0]], ...tapAt(150, 40), [500, [150, 40, 0]],
    [200, [60, g - 26, 0]], ...tapAt(60, g - 26), [600, [60, g - 26, 0]],
    [100, [40, g, 0]], [100, [40, g, 1]], [900, (t) => [lerp(40, 190, t), g, 1]], [400, null],
  ]);
}
{ // the geode: its rim knocked part by part, a quarter turn round the rim (the spin), the stones flicked
  const ex = await game(true);
  for (let i = 0; i < 500; i++) ex.web_render(44);
  ex.web_to_room(); for (let i = 0; i < 1500; i++) ex.web_render(44); ex.web_room_open(1); for (let i = 0; i < 1500; i++) ex.web_render(44);
  const sh = placeOf(ex, 8), cx = sh[4] & 255, cy = sh[4] >> 8 & 255, r = sh[4] >> 16 & 255;
  const rim = (deg) => [cx + r * Math.cos(deg * Math.PI / 180), cy + r * Math.sin(deg * Math.PI / 180)];
  const knock = (deg) => { const [x, y] = rim(deg); return [[60, [x, y, 1]], [220, [x, y, 0]]]; };
  film(ex, "geode", [
    [300, [...rim(120), 0]], ...knock(120), ...knock(150), ...knock(180), ...knock(210), ...knock(240), ...knock(30), ...knock(60),
    [300, [...rim(180), 0]], [80, [...rim(180), 1]], [1400, (t) => [...rim(180 + 100 * t), 1]], [200, [...rim(280), 0]],
    [600, [...rim(280), 0]],
    [200, [cx - 40, cy, 0]], [80, [cx - 40, cy, 1]], [200, [cx - 40, cy, 0]], [500, [cx + 40, cy - 10, 0]], [80, [cx + 40, cy - 10, 1]], [200, [cx + 40, cy - 10, 0]],
    [1600, null],
  ]);
}
