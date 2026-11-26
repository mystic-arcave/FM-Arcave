// SPDX-License-Identifier: GPL-3.0-only
// The Mystic Arcave rock account (docs/ACCOUNT.md), the one handler both hosts run: the Cloudflare Worker
// (server/account-worker.mjs, D1 and a mail provider) and Node (server/account-node.mjs: SQLite and a stand-in mailer
// that writes each email to a file, for trying it on one computer and for tests/account_test.mjs). Nothing in the game
// needs an account: this is reached only from the site's ACCOUNT page.
//   handle(request, env) -> Response      env: { DB (D1's prepare/bind/first/all/run), MAIL ({ send(mail) }),
//                                                ORIGINS, SITE, SECRET, IP_SALT, TURNSTILE_SECRET, now(), ip(request) }
//   sweep(env)                            what time does: old codes and sessions, held names freed, a waiting email
//                                         change made, an unused account asked and then deleted (the Worker's cron)
// The address is kept in one place only, the account's row (and a waiting email change): codes and sessions hold a
// hash of it. Codes, links and sessions are random, kept only as hashes, compared in constant time.

export const WORDING = 1;                         // the monthly email's tick box, the wording's version (its consent record)
export const MONTHLY_TEXT = "SEND ME THE MYSTIC ARCAVE MONTHLY EMAIL (ABOUT ONCE A MONTH: NEW MACHINES, SONGS, EVENTS)";
const MIN = 60000, HOUR = 60 * MIN, DAY = 24 * HOUR;
export const T = { CODE: 15 * MIN, SESSION: 90 * DAY, HOLD: 30 * DAY, WAIT: 7 * DAY, EVERY: 30 * DAY, UNUSED: 730 * DAY, ANSWER: 30 * DAY };
// names nobody may claim: those that would look official (by key); and Ben's list of rude words in the game's seven
// languages, refused when a name's key holds one. PLACEHOLDER: the rude words are Ben's to give (ACCOUNT.md)
export const RESERVED = ["MYSTIC", "ARCAVE", "MYSTICARCAVE", "FMARCAVE", "ADMIN", "ADMINISTRATOR", "MODERATOR", "MOD",
  "HAT", "THEHAT", "ROCK", "OFFICIAL", "SUPPORT", "STAFF", "BEN"];
export const RUDE = [/* PLACEHOLDER: Ben's list, as name keys (capitals, letters and digits folded as nameKey does) */];

// ---------------------------------------------------------------- names and addresses
const FOLD = { 0: "O", 1: "I", 2: "Z", 4: "A", 5: "S", 7: "T", 8: "B" };
export const nameKey = (name) => String(name).toUpperCase().replace(/[^A-Z0-9]/g, "").replace(/[0124578]/g, (d) => FOLD[d]);
// why a name cannot be claimed ("" if it can): the game's own letters, 1-12 of them, a key of 2 or more, not reserved
export function nameWhy(name) {
  if (typeof name !== "string" || !/^[A-Z0-9 \-!?'.&]{1,12}$/.test(name) || !name.trim()) return "letters";
  const k = nameKey(name);
  if (k.length < 2) return "short";
  if (RESERVED.map(nameKey).includes(k) || RUDE.some((r) => k.includes(nameKey(r)))) return "reserved";
  return "";
}
export const emailOk = (e) => typeof e === "string" && e.length <= 254 && /^[^\s@"<>]{1,64}@[^\s@"<>]+\.[^\s@"<>]{2,}$/.test(e.trim());
// the counting key: lower case, a +tag dropped, Gmail's dots dropped (googlemail is Gmail); other providers' dots kept
export function countKey(email) {
  const e = email.trim().toLowerCase(), at = e.lastIndexOf("@");
  let local = e.slice(0, at), dom = e.slice(at + 1);
  local = local.split("+")[0];
  if (dom === "gmail.com" || dom === "googlemail.com") { local = local.replace(/\./g, ""); dom = "gmail.com"; }
  return local + "@" + dom;
}

// ---------------------------------------------------------------- hashes, tokens
const enc = new TextEncoder();
const hex = (b) => [...new Uint8Array(b)].map((x) => x.toString(16).padStart(2, "0")).join("");
export const sha = async (s) => hex(await crypto.subtle.digest("SHA-256", enc.encode(s)));
const rand = (n) => hex(crypto.getRandomValues(new Uint8Array(n)));
const code6 = () => String(crypto.getRandomValues(new Uint32Array(1))[0] % 1000000).padStart(6, "0");
async function hmac(secret, msg) {
  const k = await crypto.subtle.importKey("raw", enc.encode(secret), { name: "HMAC", hash: "SHA-256" }, false, ["sign"]);
  return hex(await crypto.subtle.sign("HMAC", k, enc.encode(msg)));
}
function same(a, b) {                              // (constant time over the length: both are hashes of one length)
  if (typeof a !== "string" || typeof b !== "string" || a.length !== b.length) return false;
  let d = 0;
  for (let i = 0; i < a.length; i++) d |= a.charCodeAt(i) ^ b.charCodeAt(i);
  return d === 0;
}
const addrOf = (email) => sha("addr:" + email.trim().toLowerCase());
const ekeyOf = (email) => sha("ekey:" + countKey(email));

// ---------------------------------------------------------------- the database, in D1's words
const q = (env, sql, ...a) => env.DB.prepare(sql).bind(...a);
const one = (env, sql, ...a) => q(env, sql, ...a).first();
const all = async (env, sql, ...a) => (await q(env, sql, ...a).all()).results || [];
const run = (env, sql, ...a) => q(env, sql, ...a).run();
// a limit's counter: one more; false if that was over max (within life ms of the first)
async function bump(env, key, max, life) {
  const now = env.now(), r = await one(env, "SELECT n, until FROM limits WHERE key = ?", key);
  if (!r || r.until <= now) { await run(env, "INSERT OR REPLACE INTO limits (key, n, until) VALUES (?, 1, ?)", key, now + life); return max >= 1; }
  if (r.n >= max) return false;
  await run(env, "UPDATE limits SET n = n + 1 WHERE key = ?", key);
  return true;
}
const ipKey = async (env, req) => sha("ip:" + Math.floor(env.now() / DAY) + ":" + (env.IP_SALT || "") + ":" + env.ip(req));

// ---------------------------------------------------------------- mail
function signinMail(env, to, code, token) {
  const link = new URL("signin?t=" + token, env.BASE).href;
  return { to, subject: "Your Mystic Arcave code: " + code,
    text: `Your code: ${code}\n\nType it on the ACCOUNT page, or open this link and press the button there:\n${link}\n\nThe code and the link work once, for 15 minutes. If you did not ask for them, nothing happens: you can delete this email.\n` };
}
const note = (to, subject, text) => ({ to, subject, text });

// ---------------------------------------------------------------- answers
const J = (body, status = 200, h = {}) => new Response(JSON.stringify(body), { status, headers: { "content-type": "application/json", ...h } });
const NO = (why, status = 400) => J({ ok: false, why }, status);
const page = (title, body, script = "") => new Response(`<!DOCTYPE html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><meta name="robots" content="noindex"><title>${title}</title>
<style>body{background:#08090c;color:#e8eef0;font:16px/1.5 system-ui,sans-serif;max-width:34em;margin:12vh auto;padding:0 20px}button{font:inherit;padding:10px 18px;background:#1fd1b2;color:#08090c;border:0;cursor:pointer}p#say{min-height:1.5em}</style></head>
<body><h1>${title}</h1>${body}<p id="say" role="status"></p><script>${script}</script></body></html>`, { headers: { "content-type": "text/html; charset=utf-8", "cache-control": "no-store" } });
// a page with one button that sends a POST: opening it (a mail scanner does) changes nothing
const buttonPage = (title, text, label, path, body, then) => page(title, `<p>${text}</p><button id="b">${label}</button>`,
  `document.getElementById("b").onclick=async()=>{const b=document.getElementById("b");b.disabled=true;try{const r=await (await fetch(${JSON.stringify(path)},{method:"POST",headers:{"content-type":"application/json"},body:${JSON.stringify(JSON.stringify(body))}})).json();${then}}catch(e){document.getElementById("say").textContent="That did not work. Try again.";b.disabled=false}}`);

// ---------------------------------------------------------------- the requests
async function sessionOf(env, token) {
  if (typeof token !== "string" || !/^[0-9a-f]{64}$/.test(token)) return null;
  const s = await one(env, "SELECT * FROM sessions WHERE hash = ?", await sha("session:" + token)), now = env.now();
  if (!s || s.used + T.SESSION <= now) return null;
  await run(env, "UPDATE sessions SET used = ? WHERE hash = ?", now, s.hash);
  return s;
}
async function mine(env, s, id) {                  // an account the session's address holds
  const a = await one(env, "SELECT * FROM accounts WHERE id = ?", id | 0);
  return a && same(a.addr, s.addr) ? a : null;
}
const view = async (env, a) => {
  const ch = await one(env, "SELECT new_email, takes_effect FROM email_changes WHERE account = ?", a.id);
  return { id: a.id, name: a.name, profile: a.profile, email: a.email, monthly: !!a.monthly, created: a.created, last_in: a.last_in,
    name_changed: a.name_changed, email_changed: a.email_changed, change: ch ? { email: ch.new_email, takes_effect: ch.takes_effect } : null };
};
async function sendCode(env, email, purpose, account) {
  const code = code6(), token = rand(32);
  await run(env, "DELETE FROM codes WHERE addr = ? AND purpose = ?", await addrOf(email), purpose);
  await run(env, "INSERT INTO codes (addr, purpose, account, code_hash, link_hash, tries, expires) VALUES (?, ?, ?, ?, ?, 5, ?)",
    await addrOf(email), purpose, account || null, await sha("code:" + code), purpose === "signin" ? await sha("link:" + token) : null, env.now() + T.CODE);
  if (purpose === "signin") await env.MAIL.send(signinMail(env, email, code, token));
  else await env.MAIL.send(note(email, "Your Mystic Arcave code: " + code, purpose === "email-new"
    ? `Your code: ${code}\n\nType it on the ACCOUNT page to make this address your Mystic Arcave account's. It works once, for 15 minutes.\n`
    : `Someone signed in to your Mystic Arcave account asked to move it to another email address. If that was you, type this code on the ACCOUNT page: ${code}\n\nIf it was not you, do nothing: the account stays with this address.\n`));
}
// a code typed (or a link's token): the code's row if right (and used up), else null (a try used; five and it is gone)
async function useCode(env, email, purpose, code) {
  const r = await one(env, "SELECT * FROM codes WHERE addr = ? AND purpose = ?", await addrOf(email), purpose);
  if (!r || r.expires <= env.now()) return null;
  if (!same(r.code_hash, await sha("code:" + String(code)))) {
    if (r.tries <= 1) await run(env, "DELETE FROM codes WHERE id = ?", r.id); else await run(env, "UPDATE codes SET tries = tries - 1 WHERE id = ?", r.id);
    return null;
  }
  await run(env, "DELETE FROM codes WHERE id = ?", r.id);
  return r;
}
async function newSession(env, addr) {
  const token = rand(32), now = env.now();
  await run(env, "INSERT INTO sessions (hash, addr, created, used) VALUES (?, ?, ?, ?)", await sha("session:" + token), addr, now, now);
  await run(env, "UPDATE accounts SET last_in = ?, unused_asked = NULL WHERE addr = ?", now, addr);
  return token;
}
async function holdFree(env, key, id) {            // is a name key free for account id (0: a new one)?
  const h = await one(env, "SELECT * FROM held WHERE nkey = ?", key);
  return !h || h.until <= env.now() || (id && h.account === id);
}
async function deleteAccount(env, a, why) {
  await run(env, "DELETE FROM accounts WHERE id = ?", a.id);
  await run(env, "DELETE FROM email_changes WHERE account = ?", a.id);
  await run(env, "INSERT OR REPLACE INTO held (nkey, until, account) VALUES (?, ?, NULL)", a.nkey, env.now() + T.HOLD);
  const left = await one(env, "SELECT COUNT(*) AS n FROM accounts WHERE addr = ?", a.addr);
  if (!left || !left.n) { await run(env, "DELETE FROM sessions WHERE addr = ?", a.addr); await run(env, "DELETE FROM codes WHERE addr = ?", a.addr); }
  if (env.MAIL.forget && (!left || !left.n)) await env.MAIL.forget(a.email);   // (the provider told to forget the address)
  await env.MAIL.send(note(a.email, "Your Mystic Arcave account is deleted", `${why}\n\nThe account for ${a.name} is deleted, with this address. The name is held for 30 days, then anyone may claim it. Your rock in the game keeps its name. This is the last email we send to this address about it.\n`));
}

const OPS = {
  // a code (and a sign-in link) to this address; the same answer whether or not it has an account
  async code(env, b, req) {
    if (!emailOk(b.email)) return NO("email");
    if (!(await turnstile(env, b.turnstile, req))) return NO("human", 403);
    const k = await ekeyOf(b.email);
    if (!(await bump(env, "code:h:" + k, 3, HOUR)) || !(await bump(env, "code:d:" + k, 10, DAY))) return NO("later", 429);
    await sendCode(env, b.email.trim(), "signin");
    return J({ ok: true, said: "A code is on its way to that address." });
  },
  // the code typed (with the address) or the link's token: a session, and the address's accounts
  async verify(env, b) {
    let addr = null;
    if (typeof b.token === "string" && /^[0-9a-f]{64}$/.test(b.token)) {
      const r = await one(env, "SELECT * FROM codes WHERE link_hash = ?", await sha("link:" + b.token));
      if (r && r.expires > env.now()) { await run(env, "DELETE FROM codes WHERE id = ?", r.id); addr = r.addr; }
    } else if (emailOk(b.email) && /^\d{6}$/.test(String(b.code))) {
      const r = await useCode(env, b.email, "signin", b.code);
      if (r) addr = r.addr;
    }
    if (!addr) return NO("code", 403);
    const session = await newSession(env, addr);
    const accounts = await Promise.all((await all(env, "SELECT * FROM accounts WHERE addr = ? ORDER BY id", addr)).map((a) => view(env, a)));
    return J({ ok: true, session, accounts });
  },
  async me(env, b, req, s) {
    const accounts = await Promise.all((await all(env, "SELECT * FROM accounts WHERE addr = ? ORDER BY id", s.addr)).map((a) => view(env, a)));
    return J({ ok: true, accounts });
  },
  // is a name free (for the page, before claiming)?
  async free(env, b, req) {
    if (!(await bump(env, "free:" + (await ipKey(env, req)), 60, HOUR))) return NO("later", 429);
    const why = nameWhy(b.name);
    if (why) return J({ ok: true, free: false, why });
    const k = nameKey(b.name), taken = await one(env, "SELECT id FROM accounts WHERE nkey = ?", k);
    return J({ ok: true, free: !taken && (await holdFree(env, k, 0)) });
  },
  // a name claimed for a rock: the address (typed again: only its hash is in the session), the age question answered
  async claim(env, b, req, s) {
    if (b.age !== true) return NO("age");
    if (!emailOk(b.email) || !same(await addrOf(b.email), s.addr)) return NO("email", 403);
    const why = nameWhy(b.name);
    if (why) return NO(why);
    if (typeof b.profile !== "string" || !/^[0-9a-f]{16}$/.test(b.profile) || /^0+$/.test(b.profile)) return NO("rock");
    const k = nameKey(b.name), ek = await ekeyOf(b.email), ip = await ipKey(env, req), now = env.now();
    const n = await one(env, "SELECT COUNT(*) AS n FROM accounts WHERE ekey = ?", ek);
    if (n && n.n >= 3) return NO("three");
    if (await one(env, "SELECT id FROM accounts WHERE profile = ?", b.profile)) return NO("rock-taken");
    if ((await one(env, "SELECT id FROM accounts WHERE nkey = ?", k)) || !(await holdFree(env, k, 0))) return NO("taken");
    if (!(await bump(env, "claim:k:" + ek, 1, DAY)) || !(await bump(env, "claim:ip:" + ip, 3, DAY)) || !(await bump(env, "signup:ip:" + ip, 5, DAY))) return NO("later", 429);
    try {
      await run(env, `INSERT INTO accounts (email, addr, ekey, name, nkey, profile, monthly, monthly_at, monthly_wording, age_answered, created, last_in)
                      VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)`, b.email.trim(), s.addr, ek, b.name, k, b.profile,
      b.monthly ? 1 : 0, b.monthly ? now : null, b.monthly ? WORDING : null, now, now, now);
    } catch (e) { return NO(/profile/.test(String(e.message)) ? "rock-taken" : "taken"); }   // (two claims at once: the database refuses one)
    await run(env, "DELETE FROM held WHERE nkey = ?", k);
    const a = await one(env, "SELECT * FROM accounts WHERE nkey = ?", k);
    return J({ ok: true, account: await view(env, a) });
  },
  // a new name (the rock renamed in the game): once in 30 days; the old one held 30 days for this account
  async name(env, b, req, s) {
    const a = await mine(env, s, b.account);
    if (!a) return NO("account", 403);
    const why = nameWhy(b.name);
    if (why) return NO(why);
    const k = nameKey(b.name), now = env.now();
    if (k === a.nkey) { await run(env, "UPDATE accounts SET name = ? WHERE id = ?", b.name, a.id); return J({ ok: true, account: await view(env, { ...a, name: b.name }) }); }
    if (a.name_changed && a.name_changed + T.EVERY > now) return NO("once");
    if ((await one(env, "SELECT id FROM accounts WHERE nkey = ?", k)) || !(await holdFree(env, k, a.id))) return NO("taken");
    if (!(await bump(env, "claim:k:" + a.ekey, 1, DAY))) return NO("later", 429);
    try { await run(env, "UPDATE accounts SET name = ?, nkey = ?, name_changed = ? WHERE id = ?", b.name, k, now, a.id); }
    catch (e) { return NO("taken"); }
    await run(env, "DELETE FROM held WHERE nkey = ?", k);
    await run(env, "INSERT OR REPLACE INTO held (nkey, until, account) VALUES (?, ?, ?)", a.nkey, now + T.HOLD, a.id);
    return J({ ok: true, account: await view(env, await one(env, "SELECT * FROM accounts WHERE id = ?", a.id)) });
  },
  async monthly(env, b, req, s) {
    const a = await mine(env, s, b.account);
    if (!a) return NO("account", 403);
    const on = b.on === true, now = env.now();
    await run(env, "UPDATE accounts SET monthly = ?, monthly_at = ?, monthly_wording = ? WHERE id = ?", on ? 1 : 0, on ? now : a.monthly_at, on ? WORDING : a.monthly_wording, a.id);
    return J({ ok: true, monthly: on });
  },
  // USE THIS ROCK: the account's profile id is another rock's
  async rock(env, b, req, s) {
    const a = await mine(env, s, b.account);
    if (!a) return NO("account", 403);
    if (typeof b.profile !== "string" || !/^[0-9a-f]{16}$/.test(b.profile) || /^0+$/.test(b.profile)) return NO("rock");
    try { await run(env, "UPDATE accounts SET profile = ? WHERE id = ?", b.profile, a.id); } catch (e) { return NO("rock-taken"); }
    return J({ ok: true, account: await view(env, await one(env, "SELECT * FROM accounts WHERE id = ?", a.id)) });
  },
  // another address: a code to it, and (unless the current one is lost) a code to the current one
  async email_start(env, b, req, s) {
    const a = await mine(env, s, b.account);
    if (!a) return NO("account", 403);
    if (!emailOk(b.email)) return NO("email");
    if (a.email_changed && a.email_changed + T.EVERY > env.now()) return NO("once");
    if (await one(env, "SELECT account FROM email_changes WHERE account = ?", a.id)) return NO("pending");
    const k = await ekeyOf(b.email);
    if (!(await bump(env, "code:h:" + k, 3, HOUR)) || !(await bump(env, "code:d:" + k, 10, DAY))) return NO("later", 429);
    await sendCode(env, b.email.trim(), "email-new", a.id);
    if (!b.lost) await sendCode(env, a.email, "email-old", a.id);
    return J({ ok: true });
  },
  async email_finish(env, b, req, s) {
    const a = await mine(env, s, b.account);
    if (!a) return NO("account", 403);
    if (!emailOk(b.email)) return NO("email");
    const n = await useCode(env, b.email, "email-new", b.new_code);
    if (!n || n.account !== a.id) return NO("code", 403);
    const now = env.now(), email = b.email.trim(), addr = await addrOf(email), ek = await ekeyOf(email);
    if (!b.lost) {
      const o = await useCode(env, a.email, "email-old", b.old_code);
      if (!o || o.account !== a.id) return NO("code-old", 403);
      await run(env, "UPDATE accounts SET email = ?, addr = ?, ekey = ?, email_changed = ? WHERE id = ?", email, addr, ek, now, a.id);
      await run(env, "UPDATE sessions SET addr = ? WHERE hash = ?", addr, s.hash);   /* (this session follows the account) */
      await env.MAIL.send(note(a.email, "Your Mystic Arcave account moved to another address", `The account for ${a.name} now uses another email address, as you agreed with your code. If that was not you, write to us.\n`));
      return J({ ok: true, account: await view(env, await one(env, "SELECT * FROM accounts WHERE id = ?", a.id)), session_moved: true });
    }
    const undo = rand(32);
    await run(env, "INSERT INTO email_changes (account, new_email, undo_hash, takes_effect) VALUES (?, ?, ?, ?)", a.id, email, await sha("undo:" + undo), now + T.WAIT);
    await env.MAIL.send(note(a.email, "Your Mystic Arcave account is moving to another address in 7 days",
      `Someone signed in to the account for ${a.name} asked to move it to another email address, saying this one can no longer be reached. In 7 days it moves.\n\nIf that was not you, open this link and press UNDO: it stops the move and signs everyone out.\n${new URL("undo?t=" + undo, env.BASE).href}\n`));
    return J({ ok: true, account: await view(env, a) });
  },
  async email_undo(env, b) {
    if (typeof b.token !== "string" || !/^[0-9a-f]{64}$/.test(b.token)) return NO("token", 403);
    const c = await one(env, "SELECT * FROM email_changes WHERE undo_hash = ?", await sha("undo:" + b.token));
    if (!c) return NO("token", 403);
    const a = await one(env, "SELECT * FROM accounts WHERE id = ?", c.account);
    await run(env, "DELETE FROM email_changes WHERE account = ?", c.account);
    if (a) await run(env, "DELETE FROM sessions WHERE addr = ?", a.addr);
    return J({ ok: true });
  },
  async signout(env, b, req, s) {
    if (b.everywhere) await run(env, "DELETE FROM sessions WHERE addr = ?", s.addr);
    else await run(env, "DELETE FROM sessions WHERE hash = ?", s.hash);
    return J({ ok: true });
  },
  async delete(env, b, req, s) {
    const a = await mine(env, s, b.account);
    if (!a || b.sure !== true) return NO("account", 403);
    await deleteAccount(env, a, "You asked for your Mystic Arcave account to be deleted.");
    return J({ ok: true });
  },
  // DOWNLOAD MY DATA: everything kept for the session's address (ACCOUNT.md, "What is stored")
  async data(env, b, req, s) {
    const rows = await all(env, "SELECT * FROM accounts WHERE addr = ? ORDER BY id", s.addr);
    const sessions = await all(env, "SELECT created, used FROM sessions WHERE addr = ?", s.addr);
    const out = [];
    for (const a of rows) {
      const ch = await one(env, "SELECT new_email, takes_effect FROM email_changes WHERE account = ?", a.id);
      out.push({ account: a.id, email: a.email, name: a.name, name_key: a.nkey, profile_id: a.profile,
        monthly_email: !!a.monthly, monthly_email_since: a.monthly_at, monthly_email_wording: a.monthly_wording ? { version: a.monthly_wording, text: MONTHLY_TEXT } : null,
        age_question_answered: a.age_answered, created: a.created, last_signed_in: a.last_in, name_changed: a.name_changed, email_changed: a.email_changed,
        hash_of_address_counting_key: a.ekey, waiting_email_change: ch ? { email: ch.new_email, takes_effect: ch.takes_effect } : null });
    }
    return J({ ok: true, kept: { accounts: out, sessions }, never_kept: "a password, your IP address, your FM-1's identity, where you are, your age, your rock's look, purchases, currencies or songs" });
  },
};

async function turnstile(env, token, req) {        // Cloudflare's human check; none set up (here, or locally): passed
  if (!env.TURNSTILE_SECRET) return true;
  try {
    const f = new FormData(); f.append("secret", env.TURNSTILE_SECRET); f.append("response", String(token || "")); f.append("remoteip", env.ip(req));
    const r = await (await fetch("https://challenges.cloudflare.com/turnstile/v0/siteverify", { method: "POST", body: f })).json();
    return !!r.success;
  } catch (e) { return false; }
}
const OPEN = new Set(["code", "verify", "free", "email_undo"]);   // (the rest need a session)
const unsubSig = (env, id) => hmac(env.SECRET || "", "unsub:" + id);
// the link for a monthly email's footer and its List-Unsubscribe header (for Ben's sending tool: never sent from here)
export async function unsubLink(env, id) { return new URL(`unsub?a=${id}&s=${await unsubSig(env, id)}`, env.BASE).href; }

export async function handle(req, env0) {
  const url0 = new URL(req.url), env = { ...env0, BASE: env0.BASE || url0.origin + "/" };
  const url = url0, origin = req.headers.get("origin") || "", path = url.pathname.replace(/^.*?\/(api\/|signin|undo|unsub)/, "/$1");
  const allowed = (env.ORIGINS || "").split(",").map((x) => x.trim()).filter(Boolean);
  const cors = allowed.includes(origin) ? { "access-control-allow-origin": origin, "access-control-allow-headers": "content-type", "access-control-allow-methods": "POST", vary: "origin" } : {};
  const self = origin === new URL(env.BASE).origin;
  if (req.method === "OPTIONS") return new Response(null, { status: cors["access-control-allow-origin"] ? 204 : 403, headers: cors });
  if (req.method === "GET" && path === "/signin") {
    const t = url.searchParams.get("t") || "";
    return buttonPage("Sign in to your Mystic Arcave account", "Press the button to sign in on this page's site. Opening this page did nothing by itself.", "SIGN IN", "api/verify", { token: t },
      `if(r.ok){location.href=${JSON.stringify(env.SITE || "")}+"#session="+r.session}else document.getElementById("say").textContent="This link is used up or too old. Ask for a new code on the ACCOUNT page."`);
  }
  if (req.method === "GET" && path === "/undo") {
    const t = url.searchParams.get("t") || "";
    return buttonPage("Stop the move to another address", "Your Mystic Arcave account was asked to move to another email address. UNDO stops it and signs everyone out of the account.", "UNDO", "api/email_undo", { token: t },
      `document.getElementById("say").textContent=r.ok?"Stopped. The account stays with this address, and everyone is signed out.":"This link is used up or too old."`);
  }
  if (path === "/unsub") {                         // the monthly email's one-click way out: a page with a button, and the POST
    const id = Number(url.searchParams.get("a")) | 0, sig = url.searchParams.get("s") || "";
    if (req.method === "POST") {
      if (!same(sig, await unsubSig(env, id))) return NO("link", 403);
      await run(env, "UPDATE accounts SET monthly = 0 WHERE id = ?", id);
      return J({ ok: true });
    }
    return buttonPage("No more monthly emails", "Press the button and no more monthly Mystic Arcave emails come to this address. Sign-in codes still come when you ask for one.", "STOP THEM", `unsub?a=${id}&s=${sig}`, {},
      `document.getElementById("say").textContent=r.ok?"Done: no more monthly emails.":"This link does not work."`);
  }
  if (req.method !== "POST" || !path.startsWith("/api/")) return new Response("Not here.", { status: 404 });
  if (!cors["access-control-allow-origin"] && !self) return NO("origin", 403);
  if (!(await bump(env, "all:" + (await ipKey(env, req)), 300, HOUR))) return J({ ok: false, why: "later" }, 429, cors);
  const op = path.slice(5), fn = OPS[op];
  if (!fn) return J({ ok: false, why: "op" }, 404, cors);
  let b;
  try { b = await req.json(); } catch (e) { return J({ ok: false, why: "json" }, 400, cors); }
  if (!b || typeof b !== "object") return J({ ok: false, why: "json" }, 400, cors);
  let s = null;
  if (!OPEN.has(op)) { s = await sessionOf(env, b.session); if (!s) return J({ ok: false, why: "session" }, 401, cors); }
  let r;
  try { r = await fn(env, b, req, s); } catch (e) { r = J({ ok: false, why: "server" }, 500); }
  for (const [k, v] of Object.entries(cors)) r.headers.set(k, v);
  return r;
}

// what time does: run every hour (the Worker's cron; Node's host on a timer; tests by hand with their own clock)
export async function sweep(env) {
  const now = env.now();
  await run(env, "DELETE FROM codes WHERE expires <= ?", now);
  await run(env, "DELETE FROM sessions WHERE used + ? <= ?", T.SESSION, now);
  await run(env, "DELETE FROM limits WHERE until <= ?", now);
  await run(env, "DELETE FROM held WHERE until <= ?", now);
  for (const c of await all(env, "SELECT * FROM email_changes WHERE takes_effect <= ?", now)) {   // a 7-day move made
    const a = await one(env, "SELECT * FROM accounts WHERE id = ?", c.account);
    await run(env, "DELETE FROM email_changes WHERE account = ?", c.account);
    if (!a) continue;
    await run(env, "UPDATE accounts SET email = ?, addr = ?, ekey = ?, email_changed = ? WHERE id = ?", c.new_email, await addrOf(c.new_email), await ekeyOf(c.new_email), now, a.id);
    await run(env, "DELETE FROM sessions WHERE addr = ?", a.addr);
    await env.MAIL.send(note(a.email, "Your Mystic Arcave account has moved to another address", `As asked 7 days ago, the account for ${a.name} now uses another email address. This is the last email to this address about it.\n`));
  }
  for (const a of await all(env, "SELECT * FROM accounts WHERE last_in + ? <= ? AND unused_asked IS NULL", T.UNUSED, now)) {   // two years unused: asked
    await run(env, "UPDATE accounts SET unused_asked = ? WHERE id = ?", now, a.id);
    await env.MAIL.send(note(a.email, "Keep your Mystic Arcave account?", `Nobody has signed in to the account for ${a.name} for two years. To keep it, sign in on the ACCOUNT page within 30 days; otherwise it is deleted, and the name is free again 30 days later.\n`));
  }
  for (const a of await all(env, "SELECT * FROM accounts WHERE unused_asked IS NOT NULL AND unused_asked + ? <= ?", T.ANSWER, now))
    await deleteAccount(env, a, "Nobody signed in to this account for two years, nor in the 30 days after we asked.");
}
