// SPDX-License-Identifier: GPL-3.0-only
// FM-ARCAVE's language packs, the page's side (docs/LANGUAGES.md; the FM-1's side: firmware/src/arcave/ac_lang.h).
// A pack read and checked; what an FM-1's language place holds; a pack sent to an FM-1 over PLAY WITH MY FM-1's link
// (protocol 4, firmware/src/arcave/ac_remote.h), by USB or by Bluetooth (a BlePorts port through remote.js's bleAccess).
//   parsePack(bytes)            { num, tag, name, nid, nkey, len, madeFor, firmware } or throws (not a pack, another
//                               firmware's, damaged, a newer format)
//   const L = new Fm1Langs(access, { onState, now });  const { info } = await L.open();
//   info: { pack (the header of the pack the FM-1 holds, or null), texts (its firmware's numbered texts), want, shown,
//           placeBytes, format, firmware }
//   await L.send(bytes, onProgress)  0: kept, the FM-1 now in that language; else ac_lang.h's answer (WHY)
//   await L.empty()                  the place emptied: English
//   L.close()                        goodbye: the FM-1 starts again as after a power-on, in its language
//   L.tick() about every 20 ms
// packChoice(index, navigator.languages): the pack for the browser's language, or null (English).
// ourPacks(index): the index's packs made for FM-ARCAVE (FIRMWARE); a page offers and sends no other.
import { Fm1Remote } from "./remote.js";
import { crc32 } from "./saves.js";

export const MAGIC = 0x504c4d46, HDR = 64, FORMAT = 1, PIECE = 1024, KIND = 64;
export const FIRMWARE = 1;   // the firmware a pack is made for, its bytes 54-55: FM-ARCAVE (docs/PROFILE.md's list; ac_lang.h LP_FIRMWARE)
export const WHY = ["", "The FM-1 could not do that just now.", "The pack came through damaged or cut short: the FM-1 kept none of it and shows English. Send it again.",
  "The FM-1 could not write its flash.", "This pack is of a newer kind than the FM-1's firmware reads: update FM-ARCAVE first.", "This pack is larger than the FM-1's language place.",
  "This pack was made for another firmware, not FM-ARCAVE: the FM-1 kept none of it."];

const rd = (u, o, n) => { let v = 0; for (let i = n - 1; i >= 0; i--) v = v * 256 + u[o + i]; return v; };
const str = (u, o, n) => { const b = u.subarray(o, o + n), z = b.indexOf(0); return new TextDecoder().decode(z < 0 ? b : b.subarray(0, z)); };

function head(u) {
  return { format: u[12], num: u[13], nid: rd(u, 14, 2), nkey: rd(u, 16, 2), hdr: rd(u, 18, 2), len: rd(u, 8, 4),
    tag: str(u, 20, 8), name: str(u, 28, 24), madeFor: rd(u, 52, 2), firmware: rd(u, 54, 2) };
}
export function parsePack(bytes) {
  const u = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  if (u.length < HDR || rd(u, 0, 4) !== MAGIC) throw new Error("not a language pack");
  const h = head(u);
  if (h.firmware !== FIRMWARE) throw new Error("another firmware's pack");
  if (h.format !== FORMAT) throw new Error("a newer format");
  if (h.len !== u.length || h.hdr < HDR || !h.num || u[u.length - 1] !== 0) throw new Error("damaged");
  if (crc32(u.subarray(8)) >>> 0 !== rd(u, 4, 4)) throw new Error("damaged");
  return h;
}
// the place's state as the FM-1 tells it (CC 61 114): the header as it is in its flash, then its firmware's numbered
// texts, the language wanted, the one shown, the place's KiB, the format it reads, its firmware's number. (A pack
// another firmware left in the place reads as none: its header comes as zeros)
export function parseInfo(u) {
  const has = rd(u, 0, 4) === MAGIC;
  return { pack: has ? head(u) : null, texts: rd(u, HDR, 2), want: u[HDR + 2], shown: u[HDR + 3], placeBytes: u[HDR + 4] * 1024, format: u[HDR + 5], firmware: u[HDR + 6] };
}
// "made for this firmware", "made for an older one: N texts in English", "made for a newer one"
export function fitNote(pack, texts) {
  if (!pack) return "";
  if (pack.nid === texts) return "made for this firmware";
  if (pack.nid < texts) return `made for an older firmware: ${texts - pack.nid} newer texts show in English`;
  return "made for a newer firmware: its newer texts are not used here";
}
export const ourPacks = (index) => (index?.packs || []).filter((p) => (p.firmware ?? index.firmware) === FIRMWARE);
export function packChoice(index, langs) {
  const packs = ourPacks(index);
  for (const l of langs || []) {
    const t = String(l).toLowerCase();
    const p = packs.find((x) => x.tag === t) || packs.find((x) => x.tag === t.split("-")[0]);
    if (p) return p;
    if (t.split("-")[0] === "en") return null;
  }
  return null;
}

const GAP = 60;                                  // ms between two pieces of a pack: the FM-1's screen drawn again
export class Fm1Langs {
  constructor(access, opts = {}) {
    this.now = opts.now || (() => performance.now());
    this.want = null; this.until = 0; this.info = null; this.save = null; this.rest = null;
    this.r = new Fm1Remote(access, {
      now: this.now, page: true,   // (no game here: the FM-1 shows CONNECTED / LOADING)
      onState: (s, d) => { opts.onState?.(s, d); if ((s === "absent" || s === "lost") && this.want) this.fail(s); },
      onSave: (bytes) => { this.save = bytes; const w = this.want; if (w) { this.want = null; w.res(bytes); } },
    });
  }
  fail(why) { const w = this.want; if (w) { this.want = null; w.rej(new Error(why)); } }
  async open(ms = 30000) {
    await new Promise((res, rej) => { this.want = { res, rej }; this.until = this.now() + ms; this.r.start(); });
    if (this.r.proto < 4) { this.r.stop(); throw new Error("old"); }
    return { info: await this.refresh(), save: this.save };
  }
  async refresh() { this.info = parseInfo(await this.r.blob(114)); return this.info; }
  // the place emptied, the pack in pieces (each sent again up to three times if damaged on the way), then checked
  async send(bytes, onProgress) {
    const u = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
    parsePack(u);
    let r = await this.r.bank(112, 15000);
    if (r) return r;
    for (let off = 0; off < u.length; off += PIECE) {
      const piece = u.subarray(off, Math.min(u.length, off + PIECE));
      let kept = 0;
      for (let tries = 0; tries < 3 && kept !== 1; tries++) kept = await this.r.sendPiece(KIND, piece);
      if (kept !== 1) return 2;
      onProgress?.(off + piece.length, u.length);
      await this.pause(GAP);                     // (the FM-1 draws nothing while a piece comes in: a moment for its LOADING screen)
    }
    r = await this.r.bank(113, 15000);
    await this.refresh();
    return r;
  }
  async empty() { const r = await this.r.bank(115, 15000); await this.refresh(); return r; }
  close() { this.fail("lost"); this.r.stop(); }
  pause(ms) { return new Promise((res) => { this.rest = { res, until: this.now() + ms }; }); }   // (on the page's own clock, through tick)
  tick() {
    this.r.tick();
    if (this.rest && this.now() >= this.rest.until) { const w = this.rest; this.rest = null; w.res(); }
    if (this.want && this.now() > this.until) { this.r.stop(); this.fail("timeout"); }
  }
  get state() { return this.r.state; }
}
