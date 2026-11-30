// SPDX-License-Identifier: GPL-3.0-only
// The game's save, backed up: the SAVES page (web/site/save) and the PLAY page keep copies of a save in this browser,
// hand them out as files and put them back on an FM-1 or into the browser's own game.
//   Backups      the copies kept in this browser (localStorage): list(), add(), remove(), note()
//   toFile(), fromFile()   a backup as a file (JSON, the save in base64, its CRC-32), and read back; a bare save is read too
//   Game         the browser build as the judge of a save: about() (whose it is, how far), upgrade() (an older
//                version's save made this version's, as the FM-1 itself would on reading it)
//   Fm1Save      an FM-1's save read and written over PLAY WITH MY FM-1's own link (remote.js, ac_remote.h): the FM-1
//                sends its save to whoever says hello, and keeps one sent to it. Nothing new on the FM-1's side, so it
//                works with every FM-ARCAVE that has PLAY WITH MY FM-1 (0.22 on)
//   fit()        what to send an FM-1 whose own save is so long: the backup as it is, upgraded, or the reason not
// A save says which version wrote it only by its length (each version's is longer: arcave.c), so that is all the page
// goes by too.
import { Fm1Remote } from "./remote.js";

export const MAGIC = 0x41434156;                  // "ACAV", the save's first four bytes
export const SAVE_KEY = "fm-arcave-emu-save";     // the browser game's own save (web/emu/index.html)
const LIST_KEY = "fm-arcave-backups";
export const AUTO_KEEP = 8;                       // the automatic copies kept: the newest eight
export const MOST = 60;                           // ... and no more than sixty in all (a save is 3 KB; a browser gives 5 MB)
const SAVE_MAX = 4084;                            // one flash sector less its header

export const b64 = (bytes) => { let s = ""; for (const b of bytes) s += String.fromCharCode(b); return btoa(s); };
export const unb64 = (s) => Uint8Array.from(atob(s), (c) => c.charCodeAt(0));
export function crc32(bytes) {
  let c = 0xffffffff;
  for (const b of bytes) { c ^= b; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xedb88320 : 0); }
  return (~c) >>> 0;
}
const hex8 = (n) => (n >>> 0).toString(16).padStart(8, "0");
const same = (a, b) => a.length === b.length && a.every((v, i) => v === b[i]);
// a save at all: long enough, short enough, and it begins as one
export const looksLikeSave = (bytes) => bytes && bytes.length >= 28 && bytes.length <= SAVE_MAX &&
  (bytes[0] | bytes[1] << 8 | bytes[2] << 16 | bytes[3] << 24) >>> 0 === MAGIC;

// ---------------------------------------------------------------- the copies kept in this browser
// one: { id, made (ms), from ("fm1", "browser", "file"), auto (why it was made by itself, or ""), note, game (the page's
// version when it was made), data (base64), about (Game.about's answer then) }
export class Backups {
  constructor(storage, now = () => Date.now()) { this.s = storage; this.now = now; }
  list() {
    try {
      const l = JSON.parse(this.s.getItem(LIST_KEY) || "[]");
      return Array.isArray(l) ? l.filter((b) => b && typeof b.data === "string").sort((a, b) => b.made - a.made) : [];
    } catch (e) { return []; }
  }
  put(l) { this.s.setItem(LIST_KEY, JSON.stringify(l)); }   // (throws when the browser's storage is full or shut)
  get(id) { return this.list().find((b) => b.id === id) || null; }
  bytes(id) { const b = this.get(id); return b ? unb64(b.data) : null; }
  // a copy kept. An automatic one of a save already in the list is not kept again, nor one made by hand of a save
  // already kept by hand from the same place; the automatic ones beyond the newest AUTO_KEEP go. Returns { b, fresh }
  // (fresh false: it was there already), or throws "full" (MOST copies, none of them automatic)
  add(bytes, { from = "file", auto = "", note = "", game = "", about = null, made = 0, kind = "" } = {}) {
    const l = this.list(), data = b64(bytes);
    const twin = l.find((b) => b.data === data && (auto || (!b.auto && b.from === from)));
    if (twin) return { b: twin, fresh: false };
    const b = { id: this.now().toString(36) + Math.random().toString(36).slice(2, 8), made: made || this.now(), from, auto, note, game, data, about };
    if (kind) b.kind = kind;                       // ("rock": the rock alone, its two records: rockAbout)
    l.unshift(b); l.sort((x, y) => y.made - x.made);
    let autos = 0;
    const kept = l.filter((x) => !x.auto || autos++ < AUTO_KEEP || x === b);
    while (kept.length > MOST) {                   // (full: the oldest automatic copy makes room; none left: said)
      let i = kept.length - 1;
      while (i >= 0 && (!kept[i].auto || kept[i] === b)) i--;
      if (i < 0) throw new Error("full");
      kept.splice(i, 1);
    }
    this.put(kept);
    return { b, fresh: true };
  }
  remove(id) { this.put(this.list().filter((b) => b.id !== id)); }
  note(id, text) { const l = this.list(), b = l.find((x) => x.id === id); if (b) { b.note = String(text).slice(0, 60); this.put(l); } }
}

// ---------------------------------------------------------------- a backup as a file
export function toFile(b) {
  const bytes = unb64(b.data);
  return JSON.stringify({
    format: b.kind === "rock" ? "fm-arcave-rock" : "fm-arcave-save", v: 1, made: new Date(b.made).toISOString(), from: b.from, note: b.note || "", game: b.game || "",
    about: b.about || null, bytes: bytes.length, crc32: hex8(crc32(bytes)), data: b.data,
  }, null, 1) + "\n";
}
export function fileName(b) {
  const who = ((b.about && b.about.name) || "rock").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "") || "rock";
  const d = new Date(b.made), p = (n) => String(n).padStart(2, "0");
  return `fm-arcave-${b.kind === "rock" ? "rock" : "save"}-${who}-${d.getFullYear()}-${p(d.getMonth() + 1)}-${p(d.getDate())}-${p(d.getHours())}${p(d.getMinutes())}.json`;
}
// a file's bytes: { bytes, made, from, note, game }, or an Error whose message can be shown as it is
export function fromFile(buf) {
  const u = buf instanceof Uint8Array ? buf : new Uint8Array(buf);
  if (looksLikeSave(u) && u[0] !== 0x7b) return { bytes: u.slice(), made: 0, from: "file", note: "", game: "" };   // (a bare save)
  let o;
  try { o = JSON.parse(new TextDecoder().decode(u)); } catch (e) { throw new Error("This is not an FM-ARCAVE save file."); }
  const rock = o && o.format === "fm-arcave-rock";
  if (!o || (o.format !== "fm-arcave-save" && !rock) || typeof o.data !== "string") throw new Error("This is not an FM-ARCAVE save file.");
  if (o.v !== 1) throw new Error("This save file is from a newer FM-ARCAVE site than this page.");
  let bytes;
  try { bytes = unb64(o.data); } catch (e) { throw new Error("This save file is damaged."); }
  if (bytes.length !== o.bytes || hex8(crc32(bytes)) !== o.crc32 || !(rock ? looksLikeRock(bytes) : looksLikeSave(bytes))) throw new Error("This save file is damaged.");
  const made = Date.parse(o.made);
  return { bytes, made: Number.isFinite(made) ? made : 0, from: "file", note: typeof o.note === "string" ? o.note.slice(0, 60) : "", game: typeof o.game === "string" ? o.game.slice(0, 12) : "", kind: rock ? "rock" : "" };
}

// ---------------------------------------------------------------- the browser build as the judge of a save
export class Game {
  constructor(wasm) { this.wasm = wasm; this.mod = null; this.size = 0; }
  async fm(store) {
    this.mod = this.mod || await WebAssembly.compile(this.wasm);
    const ex = (await WebAssembly.instantiate(this.mod, {})).exports;
    if (ex._initialize) ex._initialize();
    if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
    ex.web_boot();
    this.size = ex.web_save_size();
    return ex;
  }
  async saveSize() { if (!this.size) await this.fm(null); return this.size; }
  // what a save holds, read by the game itself: { ok, story (0 to 4), lang, name, played (seconds), tickets, crystals,
  // well (UNDERSONG's chapters), size, newer (longer than this version's: unread) }. ok false: this version reads nothing in it
  async about(bytes) {
    const size = await this.saveSize();
    if (!looksLikeSave(bytes)) return { ok: false, size: bytes ? bytes.length : 0 };
    if (bytes.length > size) return { ok: false, newer: true, size: bytes.length };
    const ex = await this.fm(bytes);
    if (!ex.web_about || !ex.web_about(0)) return { ok: false, size: bytes.length };
    let name = "";
    for (let i = 0; i < 16; i++) { const c = ex.web_about(16 + i); if (!c) break; name += String.fromCharCode(c); }
    const s = ex.web_scene();
    return { ok: true, size: bytes.length, older: bytes.length < size, story: s >> 8 & 255, lang: s >> 16 & 255, name,
      played: ex.web_about(1), tickets: ex.web_about(2), crystals: ex.web_about(3), well: ex.web_about(4) };
  }
  // an older version's save as this version's: the game reads it as the FM-1 would, and saves. null: it reads nothing in it
  async upgrade(bytes) {
    const size = await this.saveSize();
    if (!looksLikeSave(bytes) || bytes.length > size) return null;
    if (bytes.length === size) return bytes.slice();
    const ex = await this.fm(bytes);
    if (!ex.web_about || !ex.web_about(0)) return null;
    ex.web_save_now();
    const out = new Uint8Array(ex.memory.buffer, ex.web_store(), ex.web_store_len()).slice();
    return out.length === size ? out : null;
  }
}

// what to send an FM-1 whose own save is fm1Len bytes long, to put the save `bytes` on it: { bytes }, or { why }:
//   "damaged"    not a save this page's version reads
//   "update"     the backup is from a newer FM-ARCAVE than the FM-1 runs: the FM-1 wants an update first
//   "page"       the FM-1 runs a newer FM-ARCAVE than this page, and the backup is older still: only the page's own
//                version can make it this FM-1's
export async function fit(bytes, fm1Len, game) {
  if (!looksLikeSave(bytes)) return { why: "damaged" };
  if (bytes.length === fm1Len) return { bytes };
  if (bytes.length > fm1Len) return { why: "update" };
  const size = await game.saveSize();
  if (fm1Len < size) return { why: "update" };
  if (fm1Len > size) return { why: "page" };
  const up = await game.upgrade(bytes);
  return up ? { bytes: up, upgraded: true } : { why: "damaged" };
}

// ---------------------------------------------------------------- an FM-1's save, read and written
// const f = new Fm1Save(access, { now });  setInterval(() => f.tick(), 20);
//   await f.read()        its save (a Uint8Array); the FM-1 shows its "played in a browser" screen from here on
//   await f.write(bytes)  "kept", "refused" (not its size), "timeout", "lost"; after it the FM-1 is itself again, from
//                         the save it now holds
//   f.close()             goodbye without writing: the FM-1 is itself again, its save untouched
// read() rejects with an Error whose message is "absent" (nothing answered), "lost" or "timeout"
export class Fm1Save {
  constructor(access, opts = {}) {
    this.now = opts.now || (() => performance.now());
    this.want = null; this.len = 0; this.until = 0; this.damaged = 0;
    this.r = new Fm1Remote(access, {
      now: this.now, page: true,   // (no game here: the FM-1 shows CONNECTED / LOADING)
      onState: (s, detail) => {
        if (detail === "damaged") this.damaged++;
        opts.onState?.(s, detail);
        if ((s === "absent" || s === "lost") && this.want) this.fail(s);
      },
      onSave: (bytes) => { this.len = bytes.length; const w = this.want; if (w) { this.want = null; w.res(bytes); } },
    });
  }
  fail(why) { const w = this.want; if (w) { this.want = null; w.rej(new Error(why)); } }
  read(ms = 30000) {
    return new Promise((res, rej) => { this.want = { res, rej }; this.until = this.now() + ms; this.r.start(); });
  }
  async write(bytes, ms = 30000) {
    if (this.r.state !== "connected") return "lost";
    const how = await this.r.leave(bytes, ms);
    return how === "none" || how === "stopped" ? "lost" : how;
  }
  close() { this.fail("lost"); this.r.stop(); }
  tick() {
    this.r.tick();
    if (this.want && this.now() > this.until) { this.r.stop(); this.fail("timeout"); }
  }
  progress() { return this.r.progress(); }
  get state() { return this.r.state; }
}

// ---------------------------------------------------------------- how a save is told to a person
export const STORY = ["ON THE WAY DOWN", "IN THE CAVE", "MENDING THE JUKEBOX", "MENDING THE JUKEBOX", "THE ARCADE IS OPEN"];
export function played(s) {
  const h = Math.floor(s / 3600), m = Math.floor(s % 3600 / 60);
  return h ? `${h} H ${m} MIN` : m ? `${m} MIN` : "UNDER A MINUTE";
}

// ---------------------------------------------------------------- the rock: the Mystic Arcave profile (docs/PROFILE.md)
// The rock (its name, look, everything bought, the tickets and crystals) and two songs live in a place of their own on
// the FM-1 (firmware/src/mystic_profile.h) that every Mystic Arcave game keeps, apart from the game's save. Here: that
// place read, a rock backed up on its own (its two records, head and body, one after the other), and put back.
//   readRecord(), readPlace()   a record, the place (three sectors): which records are live
//   rockAbout()                 what a rock backup holds, for the list
//   songsOf()                   a songs' record's two songs (each its bytes, or null)
//   placeFrom()                 a place made of records as they are (PLAY WITH MY FM-1: the FM-1's own, in the game here)
//   Game.rockPut()              a profile or a song put into the browser game's place, by the game itself
export const PROF_KEY = "fm-arcave-emu-profile";  // the browser game's own place (web/emu/index.html)
export const MP = { SECT: 4096, END: 0xf00, N: 3, LEN: 3 * 4096, HEAD: 24, MAGIC: 0x5250414d, FORMAT: 1, PROFILE: 1, SONGS: 2, SONG_MAX: 1904 };
const le16 = (u, i) => u[i] | u[i + 1] << 8, le32 = (u, i) => (le16(u, i) | le16(u, i + 2) << 16) >>> 0;
const crcRun = (c, u) => { for (const b of u) { c ^= b; for (let k = 0; k < 8; k++) c = c >>> 1 ^ (c & 1 ? 0xedb88320 : 0); } return c >>> 0; };
// the record at the start of u: { st: "valid" | "newer" | "damaged" | "empty", kind, gen, writer, body, bytes (head and body) }
export function readRecord(u) {
  if (!u || u.length < MP.HEAD || le32(u, 0) !== MP.MAGIC) return { st: "empty" };
  const r = { format: u[4], kind: u[5], slot: u[6], hlen: u[7], blen: le16(u, 8), writer: le16(u, 10), wver: le16(u, 12), gen: le32(u, 16) };
  if (r.hlen < 24 || r.hlen > 128 || r.hlen & 3) return { ...r, st: "damaged" };
  if (r.format > MP.FORMAT && r.format < 255) return { ...r, st: "newer", bytes: u.slice(0, Math.min(u.length, MP.END)) };
  if (r.format < 1 || r.hlen + r.blen > MP.END || r.hlen + r.blen > u.length) return { ...r, st: "damaged" };
  let c = crcRun(0xffffffff, u.subarray(4, 20));
  c = crcRun(c, u.subarray(24, r.hlen));
  c = (~crcRun(c, u.subarray(r.hlen, r.hlen + r.blen))) >>> 0;
  if (c !== le32(u, 20)) return { ...r, st: "damaged" };
  return { ...r, st: "valid", body: u.slice(r.hlen, r.hlen + r.blen), bytes: u.slice(0, r.hlen + r.blen) };
}
// the place's three sectors: { prof, songs (the live records, or null), recs (each sector's), newer, damaged }
export function readPlace(place) {
  const recs = [];
  for (let i = 0; i < MP.N; i++) recs.push(readRecord(place && place.length >= (i + 1) * MP.SECT ? place.subarray(i * MP.SECT, (i + 1) * MP.SECT) : null));
  const live = (kind) => recs.reduce((best, r) => (r.st === "valid" && r.kind === kind && r.slot === 0 && (!best || r.gen > best.gen) ? r : best), null);
  return { prof: live(MP.PROFILE), songs: live(MP.SONGS), recs, newer: recs.some((r) => r.st === "newer"), damaged: recs.some((r) => r.st === "damaged") };
}
// a place made of records as they are (each in a sector of its own, its generation kept), the rest erased
export function placeFrom(...records) {
  const p = new Uint8Array(MP.LEN).fill(255);
  records.filter((r) => r && r.length).forEach((r, i) => p.set(r.subarray(0, MP.END), i * MP.SECT));
  return p;
}
// a profile's sections: [{ tag, data }]; null if they do not add up
export function sections(body) {
  const out = [];
  let at = 0;
  while (body && at + 4 <= body.length) {
    const l = le16(body, at + 2);
    if (at + 4 + l > body.length) return null;
    out.push({ tag: body[at], data: body.subarray(at + 4, at + 4 + l) });
    at += 4 + l;
  }
  return at === (body ? body.length : 0) ? out : null;
}
// a songs' body's two songs: [song 1, song 2], each its bytes or null
export function songsOf(body) {
  const s = [null, null];
  let at = 0;
  while (body && at + 4 <= body.length) {
    const l = le16(body, at + 2);
    if (at + 4 + l > body.length) break;
    if (body[at] < 2 && l) s[body[at]] = body.slice(at + 4, at + 4 + l);
    at += 4 + l;
  }
  return s;
}
const text = (u) => { let s = ""; for (const c of u) { if (!c) break; s += String.fromCharCode(c); } return s; };
export const songName = (g) => (g && g.length >= 14 ? text(g.subarray(2, 14)) : "");
// the two songs' roles (Ben, 2026-11-26): song 1 YOUR SONG, song 2 the MUSIC ROOM LOOP; a song is known by its slot
export const SONG_ROLE = ["YOUR SONG", "MUSIC ROOM LOOP"];
// a rock backup's records, one after another
export function packRock(prof, songs) {
  const parts = [prof, songs].filter((r) => r && r.length), out = new Uint8Array(parts.reduce((n, r) => n + r.length, 0));
  let at = 0;
  for (const r of parts) { out.set(r, at); at += r.length; }
  return out;
}
export function unpackRock(bytes) {
  const out = [];
  let at = 0;
  while (bytes && at + MP.HEAD <= bytes.length) {
    const r = readRecord(bytes.subarray(at));
    if (r.st !== "valid" && r.st !== "newer") break;
    const n = r.st === "valid" ? r.bytes.length : r.hlen + r.blen;
    out.push(r); at += n;
  }
  return at === (bytes ? bytes.length : 0) ? out : null;
}
export const looksLikeRock = (bytes) => { const r = unpackRock(bytes); return !!(r && r.length && r.some((x) => x.kind === MP.PROFILE)); };
// what a rock backup holds: { ok, rock: true, name, tickets, crystals, owned, songs: [name or null, ...], other, newer }
export function rockAbout(bytes) {
  const recs = unpackRock(bytes);
  if (!recs || !recs.length) return { ok: false, rock: true };
  if (recs.some((r) => r.st === "newer")) return { ok: false, rock: true, newer: true };
  const p = recs.find((r) => r.kind === MP.PROFILE), g = recs.find((r) => r.kind === MP.SONGS), sec = p ? sections(p.body) : null;
  if (!sec) return { ok: false, rock: true };
  const a = { ok: true, rock: true, name: "", tickets: 0, crystals: 0, owned: 0, other: 0, songs: [null, null] };
  for (const { tag, data } of sec) {
    if (tag === 1 && data.length >= 25) a.name = data[24] ? text(data.subarray(8, 24)) : "";
    else if (tag === 3) for (let i = 0; i + 12 <= data.length; i += 12) {
      const cur = le16(data, i), pocket = le32(data, i + 4);
      if (cur === 1) a.tickets = pocket; else if (cur === 2) a.crystals = pocket; else a.other++;
    } else if (tag === 4) for (let i = 0; i + 2 <= data.length; i += 2 + data[i + 1])
      for (let k = 0; k < data[i + 1]; k++) { let b = data[i + 2 + k]; while (b) { a.owned += b & 1; b >>= 1; } }
    else if (tag > 7 && !(((tag >= 0x60 && tag <= 0x7f) || tag >= 0xe0) && data.length >= 2 && le16(data, 0) === 1)) a.other++;   // (FM-ARCAVE's own notes are not another game's)
  }
  if (g) a.songs = songsOf(g.body).map((s, i) => (s ? SONG_ROLE[i] : null));
  return a;
}

// the browser game puts a profile (65) or a song (66, 67) into its place itself, as an FM-1 takes one from the link:
// { place (the new one), r: 1 kept, 2 too long, 3 damaged, 4 not this game's to write }
Game.prototype.rockPut = async function (store, place, pieces) {
  this.mod = this.mod || await WebAssembly.compile(this.wasm);
  const ex = (await WebAssembly.instantiate(this.mod, {})).exports;
  if (ex._initialize) ex._initialize();
  if (!ex.web_prof) return { place, r: 4 };
  if (store) { new Uint8Array(ex.memory.buffer, ex.web_store(), store.length).set(store); ex.web_store_set(store.length); }
  if (place) new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).set(place);
  ex.web_boot();
  let r = 1;
  for (const [kind, bytes] of pieces) {
    new Uint8Array(ex.memory.buffer, ex.web_piece(), bytes.length).set(bytes);
    r = ex.web_prof_piece(kind, bytes.length);
    if (r !== 1) break;
  }
  return { place: new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).slice(), r };
};
// the pieces that put a rock backup back: its profile's body, and the songs ticked (song 1, song 2): [[kind, bytes]]
export function rockPieces(bytes, ticked = [true, true]) {
  const recs = unpackRock(bytes) || [], p = recs.find((r) => r.kind === MP.PROFILE && r.st === "valid"), g = recs.find((r) => r.kind === MP.SONGS && r.st === "valid");
  const out = [];
  if (p) out.push([65, p.body]);
  const s = g ? songsOf(g.body) : [null, null];
  for (let i = 0; i < 2; i++) if (ticked[i] && s[i]) out.push([66 + i, s[i]]);
  return out;
}
// what changed in a place between two moments, as pieces for an FM-1 (PLAY WITH MY FM-1, letting go): the profile's
// body if it changed, and each song that did (an emptied one: no bytes)
export function placeChanges(before, after) {
  const a = readPlace(before), b = readPlace(after), out = [];
  const eq = (x, y) => (!x && !y) || (x && y && x.length === y.length && x.every((v, i) => v === y[i]));
  if (b.prof && !eq(a.prof && a.prof.body, b.prof.body)) out.push([65, b.prof.body]);
  const sa = a.songs ? songsOf(a.songs.body) : [null, null], sb = b.songs ? songsOf(b.songs.body) : [null, null];
  for (let i = 0; i < 2; i++) if (b.songs && !eq(sa[i], sb[i])) out.push([66 + i, sb[i] || new Uint8Array(0)]);
  return out;
}

// ---------------------------------------------------------------- before another firmware goes on (the install page)
// Everything a backup can keep from an FM-1, read in one go over PLAY WITH MY FM-1's link and kept in the list: the
// game's save, and the rock with its two songs if the FM-1 keeps one of its own (protocol 5). Installing another Mystic
// Arcave firmware leaves the rock on the FM-1 but not FM-ARCAVE's story (docs/PROFILE.md, choice 13): this is the copy
// to come back to. f: an Fm1Save whose tick() the caller runs. { save, rock } (the list's entries; rock null if the
// FM-1 has none), or throws Error("absent" | "lost" | "timeout" | "unread")
export async function backupAll(f, list, game, note = "before installing a firmware") {
  const bytes = await f.read();
  let rock = null;
  try {
    if (f.r.proto >= 5) {
      const prof = await f.r.blob(116), songs = await f.r.blob(117);
      if (prof && prof.length) rock = packRock(prof, songs);
    }
  } finally { f.close(); }
  const about = await game.about(bytes);
  if (!about.ok && !about.newer) throw new Error("unread");
  const s = list.add(bytes, { from: "fm1", note, about });
  const r = rock ? list.add(rock, { from: "fm1", note, kind: "rock", about: rockAbout(rock) }) : null;
  return { save: s.b, rock: r ? r.b : null };
}

// ---------------------------------------------------------------- a backup's rock, as the game draws it (the SAVES page)
// The game itself, started from the backup, draws its rock (web_rock_picture: the game's own picture, so the page keeps
// no drawing of its own) and says what it wears. A rock backup is put in the game's place as it is; a save backup is the
// game's save, whose rock the game makes into its place at its first save, as an FM-1 does after the update.
// { pic (240 x 240 RGB565), bg (the background's colour), worn: [stone, hat, face, trail], about (rockAbout) }, or null
// when the game cannot read it (a rock saved by a newer game: it is not drawn, as the game would play a guest)
export const SHELF = ["STONE", "HAT", "FACE", "TRAIL"];
Game.prototype.rock = async function (bytes, kind) {
  this.mod = this.mod || await WebAssembly.compile(this.wasm);
  const ex = (await WebAssembly.instantiate(this.mod, {})).exports;
  if (ex._initialize) ex._initialize();
  if (!ex.web_rock_picture) return null;
  let place = new Uint8Array(MP.LEN).fill(255);
  if (kind === "rock") {
    const recs = unpackRock(bytes);
    if (!recs || recs.some((r) => r.st !== "valid")) return null;
    place = placeFrom(...recs.map((r) => r.bytes));
  } else if (looksLikeSave(bytes) && bytes.length <= this.size) {
    new Uint8Array(ex.memory.buffer, ex.web_store(), bytes.length).set(bytes); ex.web_store_set(bytes.length);
  } else return null;
  new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).set(place);
  ex.web_boot();
  if (kind !== "rock") ex.web_save_now();         // (the save's rock into the place, as the move does)
  const pic = new Uint16Array(ex.memory.buffer, ex.web_rock_picture(), 240 * 240).slice();
  const str = (p) => { const u = new Uint8Array(ex.memory.buffer, p, 32); let s = ""; for (const c of u) { if (!c) break; s += String.fromCharCode(c); } return s; };
  const worn = SHELF.map((_, i) => str(ex.web_rock_worn(i)));
  const pl = readPlace(new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).slice());
  const about = pl.prof ? rockAbout(packRock(pl.prof.bytes, pl.songs && pl.songs.bytes)) : { ok: false, rock: true };
  return { pic, bg: pic[0], worn, about };
};
// a picture of the rock for a page: the part of the game's picture that is not background, with a margin, onto a
// canvas (each pixel of the game a square of the page's pixels: crisp, as the FM-1's screen)
export function rockCanvas(canvas, r, scale = 2) {
  let x0 = 240, y0 = 240, x1 = -1, y1 = -1;
  for (let y = 0; y < 240; y++) for (let x = 0; x < 240; x++) if (r.pic[y * 240 + x] !== r.bg) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
  if (x1 < 0) { x0 = 80; y0 = 80; x1 = 159; y1 = 159; }
  const m = 4, w = x1 - x0 + 1 + 2 * m, h = y1 - y0 + 1 + 2 * m;
  canvas.width = w; canvas.height = h;
  canvas.style.width = w * scale + "px"; canvas.style.height = h * scale + "px"; canvas.style.imageRendering = "pixelated";
  const ctx = canvas.getContext("2d"), img = ctx.createImageData(w, h);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const sx = x0 - m + x, sy = y0 - m + y, c = sx >= 0 && sx < 240 && sy >= 0 && sy < 240 ? r.pic[sy * 240 + sx] : r.bg, o = (y * w + x) * 4;
    if (c === r.bg) { img.data[o + 3] = 0; continue; }
    img.data[o] = (c >> 11 & 31) * 255 / 31; img.data[o + 1] = (c >> 5 & 63) * 255 / 63; img.data[o + 2] = (c & 31) * 255 / 31; img.data[o + 3] = 255;
  }
  ctx.putImageData(img, 0, 0);
  return canvas;
}

// ---------------------------------------------------------------- a song shared (docs/ADVANCED.md, "Sharing a piece"; F8 stage 8)
// The file <rock's name>-song.arcsong, and the same bytes as a link (…/song/#<base64url>): "MASG", the format's version (1),
// the firmware that wrote it (1: FM-ARCAVE) and its version (major, minor), the rock's name (16 bytes), the song's length
// (2, little end first), the song's bytes as the FM-1 keeps them, a CRC-32 of all that. At most 1,934 bytes. No server keeps
// anything: the link is the song.
export const ASONG = { MAGIC: [0x4d, 0x41, 0x53, 0x47], VER: 1, FW: 1, MAX: 4 + 1 + 1 + 2 + 16 + 2 + MP.SONG_MAX + 4 };
export function songFile(song, name, version = "") {
  const [ma, mi] = String(version).split(".").map((x) => parseInt(x, 10) || 0), n = String(name || "").toUpperCase().slice(0, 16);
  const out = new Uint8Array(26 + song.length + 4);
  out.set(ASONG.MAGIC, 0); out[4] = ASONG.VER; out[5] = ASONG.FW; out[6] = ma & 255; out[7] = mi & 255;
  for (let i = 0; i < n.length; i++) out[8 + i] = n.charCodeAt(i) & 255;
  out[24] = song.length & 255; out[25] = song.length >> 8; out.set(song, 26);
  const c = crc32(out.subarray(0, 26 + song.length));
  out[26 + song.length] = c & 255; out[27 + song.length] = c >>> 8 & 255; out[28 + song.length] = c >>> 16 & 255; out[29 + song.length] = c >>> 24;
  return out;
}
// what a shared song's bytes hold: { ok, song, name, fw, version ("0.30"), newer (a format this page cannot read), why }
export function songFrom(bytes) {
  if (!bytes || bytes.length < 30 || !ASONG.MAGIC.every((v, i) => bytes[i] === v)) return { ok: false, why: "not" };
  if (bytes[4] > ASONG.VER) return { ok: false, newer: true, why: "newer" };
  const len = bytes[24] | bytes[25] << 8;
  if (len > MP.SONG_MAX || 30 + len !== bytes.length) return { ok: false, why: "damaged" };
  const c = crc32(bytes.subarray(0, 26 + len)), got = (bytes[26 + len] | bytes[27 + len] << 8 | bytes[28 + len] << 16 | bytes[29 + len] << 24) >>> 0;
  if (c !== got) return { ok: false, why: "damaged" };
  let name = "";
  for (let i = 0; i < 16 && bytes[8 + i]; i++) name += String.fromCharCode(bytes[8 + i]);
  return { ok: true, song: bytes.slice(26, 26 + len), name, fw: bytes[5], version: bytes[6] + "." + String(bytes[7]).padStart(2, "0") };
}
export const b64url = (bytes) => b64(bytes).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
export const unb64url = (s) => unb64(s.replace(/-/g, "+").replace(/_/g, "/") + "===".slice((s.length + 3) % 4));
export const songLink = (bytes, base) => base + "#" + b64url(bytes);
export function songFromLink(text) {   // a link (or what is after its #) -> the shared song's bytes, or null
  const t = String(text || "").trim(), h = t.includes("#") ? t.slice(t.indexOf("#") + 1) : t;
  const s = h.replace(/^putsong=/, "");
  if (!/^[A-Za-z0-9_-]{40,}$/.test(s)) return null;
  try { return unb64url(s); } catch (e) { return null; }
}
export const songFileName = (name) => (String(name || "ROCK").toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "") || "rock") + "-song.arcsong";
// a rock backup holding only this song as song 1 (YOUR SONG): its pieces put it on a rock and change nothing else there
export function songAsPieces(song) { return [[66, song]]; }
// a shared song heard: the game started bare, the song put in as YOUR SONG and played alone, `secs` seconds (at most) of it
// made into left and right; { ms (one time round), l, r } or null (the song is not one this game plays)
Game.prototype.songSound = async function (song, secs = 30) {
  this.mod = this.mod || await WebAssembly.compile(this.wasm);
  const ex = (await WebAssembly.instantiate(this.mod, {})).exports;
  if (ex._initialize) ex._initialize();
  if (!ex.web_song_play) return null;
  ex.web_boot();
  new Uint8Array(ex.memory.buffer, ex.web_piece(), song.length).set(song);
  if (ex.web_prof_piece(66, song.length) !== 1) return null;
  const ms = ex.web_song_play();
  if (!ms) return null;
  const n = Math.min(Math.round(44100 * secs), Math.round(44.1 * Math.max(ms * 2, 4000))), l = new Float32Array(n), r = new Float32Array(n);
  for (let at = 0; at < n; at += 1024) {
    const k = Math.min(1024, n - at);
    ex.web_song_render(k);
    l.set(new Float32Array(ex.memory.buffer, ex.web_out_l(), k), at); r.set(new Float32Array(ex.memory.buffer, ex.web_out_r(), k), at);
  }
  return { ms, l, r };
};
// PUT A SONG ON MY ROCK, the browser's: the rock there now kept in the list first (marked automatic), then the song put in as
// its YOUR SONG, nothing else changed. { place (the new one), r (1 done, 2 too long, 3 damaged, 4 not this game's to write),
// was (the list's answer for the rock kept first, or null: there was none) }
export async function putSongInPlace(game, store, save, place, song) {
  const cur = place && readPlace(place).prof ? packRock(readPlace(place).prof.bytes, readPlace(place).songs && readPlace(place).songs.bytes) : null;
  const was = cur && store ? store.add(cur, { from: "browser", kind: "rock", auto: "before a song was put on it", about: rockAbout(cur) }) : null;
  const r = await game.rockPut(save, place || new Uint8Array(MP.LEN).fill(255), songAsPieces(song));
  return { place: r.place, r: r.r, was };
}
