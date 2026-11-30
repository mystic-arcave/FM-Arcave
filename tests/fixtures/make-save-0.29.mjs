import { readFileSync, writeFileSync } from "node:fs";
const WASM = readFileSync(process.argv[2]);
const seed = () => { const b = new Uint8Array(192), v = new DataView(b.buffer); v.setUint32(0, 0x41434156, true); b[6] = 4; b[10] = 90; b[11] = 2; return b; };
async function fm(st) {
  const { instance } = await WebAssembly.instantiate(WASM, {}); const ex = instance.exports;
  if (ex._initialize) ex._initialize();
  new Uint8Array(ex.memory.buffer, ex.web_store(), st.length).set(st); ex.web_store_set(st.length);
  ex.web_boot(); return ex;
}
const run = (ex, ms) => { for (let i = 0; i < ms * 441 / 1280; i++) ex.web_render(128); };
const tap = (ex, b) => { ex.web_buttons(1 << b); run(ex, 80); ex.web_buttons(0); run(ex, 300); };
let ex = await fm(seed()); run(ex, 2000); ex.web_to_room(); run(ex, 3000);
const sum0 = ex.web_room_sum() >>> 0;
tap(ex, 2); run(ex, 600); tap(ex, 8);
const k0 = ex.web_room_k(0, 2) & 255;
ex.web_enc(2, 3); run(ex, 300);
const k1 = ex.web_room_k(0, 2) & 255;
tap(ex, 8); run(ex, 500);
tap(ex, 9);
run(ex, 2000);
const store = new Uint8Array(ex.memory.buffer, ex.web_store(), ex.web_store_len()).slice();
const ex2 = await fm(store); run(ex2, 1500); ex2.web_to_room(); run(ex2, 500);
const k2 = ex2.web_room_k(0, 2) & 255;
console.log("new room sum", sum0, "knob", k0, "->", k1, "reloaded", k2, "store", store.length, "sum", ex2.web_room_sum() >>> 0);
writeFileSync(process.argv[3], store);
