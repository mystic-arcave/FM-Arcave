// SPDX-License-Identifier: GPL-3.0-only
// The machines' three modes and the save (firmware/src/arcave/ac_mach.h "the modes", ac_slots.h mode_save_t,
// docs/MACHINE-MUSIC.md), with the browser build as the FM-1 (as tests/save_test.mjs).
//   node tests/modes_test.mjs            (after web/emu/build.sh)
// ROCK and CRYSTAL locked on a new save: KNOB 1 on JUICE WORKS' start card changes nothing (HOME opened first: on a
// first visit, with HOME's box over the card, there is no modes' line yet and KNOB 1 chooses nothing; tried on NIGHT BLOOM). With CRYSTAL ROAD's flag
// set (its one rule opens them on every machine): KNOB 1 chooses ROCK on JUICE WORKS, kept for that machine only
// (NIGHT BLOOM stays on PEBBLE, and takes CRYSTAL as its own); the save written and read by a new FM-1: each machine
// its mode again; a best for each mode, shown for the mode chosen; a save from before the modes (shorter by the modes'
// part): read whole, PEBBLE everywhere, no bests, and written again at this version's length; a save whose modes say
// ROCK while nothing is open (or rubbish): PEBBLE.
import { readFileSync } from "node:fs";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const WASM = readFileSync("build/emu/fm-arcave.wasm");

async function fm(store) {
  const { instance } = await WebAssembly.instantiate(WASM, {});
  const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
  ex.web_boot();
  return { ex };
}
const run = (f, ms) => { for (let t = 0; t < ms; t += 10) { f.ex.web_render(441); } };
const storeOf = (f) => new Uint8Array(f.ex.memory.buffer, f.ex.web_store(), f.ex.web_store_len()).slice();
const saved = (f) => { f.ex.web_save_now(); return storeOf(f); };
const modes = (f) => { const v = f.ex.web_modes(); return { now: v & 15, open: v >> 4 & 15, juice: v >> 8 & 15, bloom: v >> 12 & 15, has: v >> 28 & 1 }; };
const knob1 = (f, d) => { f.ex.web_enc(2, d); run(f, 120); };
const ledge = (f, i) => { f.ex.web_to_ledge(i); run(f, 300); };
// HOME opened and closed: the machine is not new any more (its first visit's HOME box is gone, the modes' line is there)
const home = (f) => { for (let k = 0; k < 2; k++) { f.ex.web_buttons(1 << 8); run(f, 100); f.ex.web_buttons(0); run(f, 400); } };
// a save of 0.19 (192 bytes), the jukebox mended: no flags, no modes
const seed = () => { const b = new Uint8Array(192), v = new DataView(b.buffer); v.setUint32(0, 0x41434156, true); b[6] = 4; b[10] = 90; b[11] = 2; return b; };

// ---- locked
const A = await fm(seed());
run(A, 500);
const SIZE = A.ex.web_save_size(), MO = A.ex.web_save_part(12), FLAGS = A.ex.web_save_part(13), MOLEN = SIZE - MO;
if (MOLEN !== 48 || !FLAGS) fail(`the modes' part of the save: at ${MO} of ${SIZE}`);
ledge(A, 1); home(A);
let m = modes(A);
if (!m.has || m.open !== 1 || m.now !== 0) fail("JUICE WORKS on a new save: " + JSON.stringify(m));
if ((A.ex.web_mach() >> 4 & 15) !== 0 || !(A.ex.web_mach() >> 8 & 1)) fail("HOME opened and closed should leave JUICE WORKS' start card up: " + A.ex.web_mach().toString(16));
knob1(A, 1); knob1(A, 1);
if (modes(A).now !== 0 || modes(A).juice !== 0) fail("KNOB 1 chose a locked mode: " + JSON.stringify(modes(A)));
ledge(A, 0);
if (modes(A).has) fail("CRYSTAL ROAD keeps its own modes: the frame's must not be on its card");
ok("a new save: JUICE WORKS has the three modes, ROCK and CRYSTAL locked, KNOB 1 changes nothing; CRYSTAL ROAD keeps its own");

// ---- open (CRYSTAL ROAD's flag in the save), chosen for each machine, kept
const S0 = saved(A);
if (S0.length !== SIZE) fail("the save is " + S0.length + " bytes, not " + SIZE);
const open = S0.slice(); open[FLAGS] |= 1;
const B = await fm(open);
run(B, 500); ledge(B, 1);
if (modes(B).open !== 3 || modes(B).now !== 0) fail("ROCK and CRYSTAL open in the save: " + JSON.stringify(modes(B)));
knob1(B, 1);
if (modes(B).now !== 1 || modes(B).juice !== 1) fail("KNOB 1 did not choose ROCK on JUICE WORKS: " + JSON.stringify(modes(B)));
ledge(B, 2);
if (modes(B).now !== 0) fail("NIGHT BLOOM took JUICE WORKS' mode: " + JSON.stringify(modes(B)));
knob1(B, 1);                                       // (a first visit, HOME's box waiting over the card: no modes' line, KNOB 1 chooses nothing)
if (modes(B).now !== 0 || modes(B).bloom !== 0) fail("NIGHT BLOOM's first visit: KNOB 1 chose a mode under HOME's box: " + JSON.stringify(modes(B)));
home(B);
knob1(B, 1); knob1(B, 1); knob1(B, 1);
if (modes(B).now !== 2 || modes(B).bloom !== 2 || modes(B).juice !== 1) fail("NIGHT BLOOM: KNOB 1 three times should stop at CRYSTAL: " + JSON.stringify(modes(B)));
knob1(B, -1); knob1(B, 1);
const S1 = saved(B);
// bests: PEBBLE's where a machine's one best always was (save1_t.best[], at 108), ROCK's and CRYSTAL's in the modes' part
const v1 = new DataView(S1.buffer);
v1.setUint32(108 + 4 * 1, 111, true);              // JUICE WORKS, PEBBLE
v1.setUint32(MO + 8 + 0, 222, true); v1.setUint32(MO + 8 + 4, 333, true);    // JUICE WORKS, ROCK and CRYSTAL
v1.setUint32(MO + 8 + 8, 444, true);               // NIGHT BLOOM, ROCK
const C = await fm(S1);
run(C, 500); ledge(C, 1);
m = modes(C);
if (m.now !== 1 || m.juice !== 1 || m.bloom !== 2) fail("the modes were not kept over a save and a new start: " + JSON.stringify(m));
const bests = (f) => [0, 1, 2].map((k) => f.ex.web_mode_best(k));
if (bests(C).join() !== "111,222,333") fail("JUICE WORKS' bests by mode: " + bests(C));
ledge(C, 2);
if (modes(C).now !== 2 || bests(C).join() !== "0,444,0") fail("NIGHT BLOOM's mode and bests: " + JSON.stringify(modes(C)) + " " + bests(C));
ok("ROCK and CRYSTAL open: KNOB 1 chooses, each machine its own mode (JUICE WORKS ROCK, NIGHT BLOOM CRYSTAL), kept in the save and read by a new FM-1; a best for each mode");

// ---- a save from before the modes
const before = S1.slice(0, MO);
const E = await fm(before);
run(E, 500); ledge(E, 1);
m = modes(E);
if (m.open !== 3 || m.now !== 0 || m.juice !== 0 || m.bloom !== 0) fail("a save from before the modes: " + JSON.stringify(m));
if (bests(E).join() !== "111,0,0") fail("a save from before the modes: JUICE WORKS' bests " + bests(E));
const S2 = saved(E);
if (S2.length !== SIZE || S2[MO] !== 1 || S2[FLAGS] !== S1[FLAGS] || !S2.slice(0, 104).every((x, i) => x === S1[i])) fail("a save from before the modes was not written again whole at this version's length");
ok(`a save from before the modes (${MO} bytes): read whole (ROCK and CRYSTAL open, PEBBLE's best), PEBBLE on every machine, written again at ${SIZE}`);

// ---- modes a save should not have
const odd = S1.slice(); odd[FLAGS] &= 0xFE;         // ROCK kept, nothing open
const G = await fm(odd);
run(G, 500); ledge(G, 1);
if (modes(G).now !== 0 || modes(G).open !== 1 || modes(G).juice !== 0 || modes(G).bloom !== 0) fail("ROCK kept in a save with nothing open: " + JSON.stringify(modes(G)));
const junk = S1.slice(); junk.fill(0xEE, MO, SIZE);
const H = await fm(junk);
run(H, 500); ledge(H, 1);
if (modes(H).now !== 0 || bests(H).join() !== "111,0,0") fail("rubbish where the modes are: " + JSON.stringify(modes(H)) + " " + bests(H));
ok("a save with ROCK chosen and nothing open, and one with rubbish where the modes are: PEBBLE, no bests");
console.log("modes_test: passed");
