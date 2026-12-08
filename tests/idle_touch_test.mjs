// SPDX-License-Identifier: GPL-3.0-only
// HATS ON (firmware/src/arcave/ac_idle.h) in the browser build: a finger on the drawn screen is input too. In the cave,
// left alone, the Hat comes at 20 s; a finger pushing the ground sends him home and still rolls Rock; a finger resting
// on the ground, not moving (so no knob or key comes of it), keeps him away as long as it rests there.
//   node tests/idle_touch_test.mjs            (after web/emu/build.sh)
import { readFileSync } from "node:fs";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");
const IDL = ["NONE", "LOOK", "FLY", "SIT", "UP", "HOME"];
const { instance } = await WebAssembly.instantiate(WASM, {});
const ex = instance.exports;
if (ex._initialize) ex._initialize();
{   // story 4 (as tests/touch_test.mjs has it: a save from 0.19 with the jukebox mended)
  const s = new Uint8Array(192), v = new DataView(s.buffer); v.setUint32(0, 0x41434156, true); s[6] = 4; s[10] = 90; s[11] = 2;
  new Uint8Array(ex.memory.buffer, ex.web_store(), s.length).set(s); ex.web_store_set(s.length);
}
ex.web_boot();
const run = (ms) => { for (let i = 0; i < ms; i++) ex.web_render(44); };
const ph = () => IDL[ex.web_peek(32) & 255];
const quiet = () => ex.web_peek(32) >>> 8;
const rockX = () => ex.web_peek(3) & 0xffff;
const t16 = (x) => Math.round(x * 16);
run(3000); ex.web_touch(9, 0, t16(120), t16(120)); run(70); ex.web_touch(9, 2, t16(120), t16(120)); run(3500);   // (a tap: into the cave)
if ((ex.web_scene() & 255) !== 1) fail("not in the cave");
run(500);
const t0 = quiet();
run(19000 - t0 - 50);
if (ph() !== "NONE") fail(`the Hat came before 20 s of nothing (${ph()} at ${quiet()} ms)`);
run(1200);
if (ph() === "NONE") fail(`no Hat after 20 s of nothing (${quiet()} ms)`);
run(2500);
if (ph() !== "SIT") fail(`the Hat is not sitting on Rock 2.5 s after he came (${ph()})`);
ok("left alone in the cave, the Hat comes at 20 s and sits on Rock");
// a finger pushes the ground: he goes, and Rock rolls
const x0 = rockX();
ex.web_touch(1, 0, t16(60), t16(200)); run(60);   // (a frame of the game: 40 ms)
if (!["UP", "HOME"].includes(ph())) fail(`a finger down on the screen did not send him home (${ph()})`);
for (let i = 1; i <= 20; i++) { ex.web_touch(1, 1, t16(60 + i * 6), t16(200)); run(15); }
ex.web_touch(1, 2, t16(180), t16(200)); run(1500);
if (rockX() === x0) fail(`the finger's push did not roll Rock (x ${x0})`);
ok(`a finger on the screen sends him home at once, and its push still rolls Rock (x ${x0} -> ${rockX()})`);
// a finger resting still on the ground: no key, no knob; still input
run(2500);
if (ph() !== "NONE") fail(`he did not get home (${ph()})`);
ex.web_touch(2, 0, t16(40), t16(220));
run(25000);
if (ph() !== "NONE" || quiet() > 100) fail(`a finger resting on the screen for 25 s: the Hat came (${ph()}, ${quiet()} ms of nothing)`);
ex.web_touch(2, 2, t16(40), t16(220));
run(20500);
if (ph() === "NONE") fail("lifted, 20.5 s on: no Hat");
ok("a finger resting on the screen keeps him at his post; lifted, 20 s on he comes");
