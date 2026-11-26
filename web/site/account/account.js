// SPDX-License-Identifier: GPL-3.0-only
// The ACCOUNT page's own code (docs/ACCOUNT.md): talking to the account server (server/account.mjs), and the rock's
// ACCOUNT section (docs/PROFILE.md: tag 7) written back into the rock after a claim. Nothing in the game needs it.
//   new Account(base, storage)   base: the server's address; storage: where the session is kept (localStorage)
//   claimOf(body), withClaim(body, name, account, state), profileId(body), rockName(body)   (a profile's body)
// a profile's sections ([{ tag, data }], or null if they do not add up), as saves.js reads them (kept here so this
// file stands alone: the tests take it from the repo, the site from /account/)
function sections(body) {
  const out = [];
  let at = 0;
  while (body && at + 4 <= body.length) {
    const l = body[at + 2] | body[at + 3] << 8;
    if (at + 4 + l > body.length) return null;
    out.push({ tag: body[at], data: body.subarray(at + 4, at + 4 + l) });
    at += 4 + l;
  }
  return at === (body ? body.length : 0) ? out : null;
}

// PLACEHOLDER: the account server's address once Ben has deployed it (fm-arcave-account on his Cloudflare account,
// server/account-worker.mjs). Empty: the account is not open yet, and the page says so. ?server=... (a local server,
// server/account-node.mjs) is for trying it
export const SERVER = "";
export const MONTHLY_TEXT = "SEND ME THE MYSTIC ARCAVE MONTHLY EMAIL (ABOUT ONCE A MONTH: NEW MACHINES, SONGS, EVENTS)";   // (server/account.mjs WORDING 1)
// PLACEHOLDER: Cloudflare Turnstile's site key (the human check), once the Worker is deployed; empty: no check shown
export const TURNSTILE_SITE_KEY = "";
const KEY = "fm-arcave-account-session";

export class Account {
  constructor(base, storage, headers = {}) { this.base = base.endsWith("/") ? base : base + "/"; this.s = storage; this.h = headers; }   /* (headers: the tests' Origin; a browser sends its own) */
  get session() { try { return this.s.getItem(KEY) || ""; } catch (e) { return ""; } }
  set session(v) { try { if (v) this.s.setItem(KEY, v); else this.s.removeItem(KEY); } catch (e) {} }
  // one request: the server's answer ({ ok, why, ... }); Error("offline") when it cannot be reached
  async call(op, body = {}) {
    let r;
    try { r = await fetch(this.base + "api/" + op, { method: "POST", headers: { "content-type": "application/json", ...this.h }, body: JSON.stringify(body) }); }
    catch (e) { throw new Error("offline"); }
    let j;
    try { j = await r.json(); } catch (e) { throw new Error("offline"); }
    if (j && j.why === "session") this.session = "";
    return j;
  }
  code(email, turnstile) { return this.call("code", { email, turnstile }); }
  async verify(email, code) { const r = await this.call("verify", { email, code }); if (r.ok) this.session = r.session; return r; }
  async verifyToken(token) { const r = await this.call("verify", { token }); if (r.ok) this.session = r.session; return r; }
  me() { return this.call("me", { session: this.session }); }
  free(name) { return this.call("free", { name }); }
  claim(o) { return this.call("claim", { session: this.session, ...o }); }
  rename(account, name) { return this.call("name", { session: this.session, account, name }); }
  monthly(account, on) { return this.call("monthly", { session: this.session, account, on }); }
  rock(account, profile) { return this.call("rock", { session: this.session, account, profile }); }
  emailStart(account, email, lost) { return this.call("email_start", { session: this.session, account, email, lost: !!lost }); }
  emailFinish(account, email, newCode, oldCode, lost) { return this.call("email_finish", { session: this.session, account, email, new_code: newCode, old_code: oldCode, lost: !!lost }); }
  data() { return this.call("data", { session: this.session }); }
  remove(account) { return this.call("delete", { session: this.session, account, sure: true }); }
  async signout(everywhere) { const r = await this.call("signout", { session: this.session, everywhere: !!everywhere }); this.session = ""; return r; }
}

// ---------------------------------------------------------------- the rock's profile body (docs/PROFILE.md)
const text = (u) => { let s = ""; for (const c of u) { if (!c) break; s += String.fromCharCode(c); } return s; };
const sec = (body, tag) => { const x = (sections(body) || []).find((e) => e.tag === tag); return x ? x.data : null; };
export const profileId = (body) => { const w = sec(body, 1); return w && w.length >= 8 ? [...w.subarray(0, 8)].map((b) => b.toString(16).padStart(2, "0")).join("") : ""; };
export const rockName = (body) => { const w = sec(body, 1); return w && w.length >= 25 && w[24] ? text(w.subarray(8, 24)) : ""; };
// its ACCOUNT section: { name, account, state } (state 1: claimed), or null
export function claimOf(body) {
  const a = sec(body, 7);
  return a && a.length >= 21 ? { name: text(a.subarray(0, 16)), account: (a[16] | a[17] << 8 | a[18] << 16 | a[19] << 24) >>> 0, state: a[20] } : null;
}
// the body with its ACCOUNT section set (in its place, or at the end), every other section as it was
export function withClaim(body, name, account, state) {
  const d = new Uint8Array(24);
  [...String(name).slice(0, 16)].forEach((c, i) => { d[i] = c.charCodeAt(0); });
  d[16] = account & 255; d[17] = account >> 8 & 255; d[18] = account >> 16 & 255; d[19] = account >>> 24; d[20] = state;
  const parts = (sections(body) || []).map((e) => (e.tag === 7 ? { tag: 7, data: d, done: true } : e));
  if (!parts.some((e) => e.done)) parts.push({ tag: 7, data: d });
  const out = new Uint8Array(parts.reduce((n, e) => n + 4 + e.data.length, 0));
  let at = 0;
  for (const e of parts) { out[at] = e.tag; out[at + 2] = e.data.length & 255; out[at + 3] = e.data.length >> 8; out.set(e.data, at + 4); at += 4 + e.data.length; }
  return out;
}
