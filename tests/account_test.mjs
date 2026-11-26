// SPDX-License-Identifier: GPL-3.0-only
// The Mystic Arcave rock account (docs/ACCOUNT.md) against a local server (server/account-node.mjs: SQLite, a stand-in
// mailer that keeps each email in memory and sends nothing), driven by the ACCOUNT page's own code
// (web/site/account/account.js), with the server's clock in the test's hand:
//   node --experimental-sqlite tests/account_test.mjs            (sh tests/account_test.sh)
// What it shows: requests only from the site's own address; a code and a sign-in link (the link's page changes nothing;
// its button signs in, once); five wrong codes; claiming a name (the age question, the same name by its key, look-alikes,
// names nobody may claim, a rock already claimed); three accounts an address by its counting key, one new claim a day,
// three a day from one address on the net; a name changed once a month, the old one held 30 days; the email changed
// with two codes, or with the old address lost: 7 days, UNDO; the monthly email, its consent record, its one-click
// way out; DOWNLOAD MY DATA (and nothing kept that should not be); DELETE (the name held, then free); sessions ending;
// an unused account asked, then deleted; the claim written into the rock and the game's own card showing its mark only
// while the rock bears the name. Nothing is sent: the mails are the stand-in's.
import { readFileSync } from "node:fs";
import { startAccount } from "../server/account-node.mjs";
import { nameKey, countKey, nameWhy, unsubLink, T } from "../server/account.mjs";
import { Account, withClaim, claimOf, profileId, rockName } from "../web/site/account/account.js";
import { Game, MP, readPlace, placeFrom } from "../web/emu/saves.js";
const fail = (m) => { console.error("FAIL", m); process.exit(1); };
const ok = (m) => console.log("ok  ", m);
const SITE = "http://127.0.0.1:8830";
let now = Date.UTC(2026, 10, 26, 12, 0);
const srv = await startAccount({ port: 0, now: () => now, origins: SITE, site: SITE + "/account/", testIp: true });
const mem = () => { const m = new Map(); return { getItem: (k) => (m.has(k) ? m.get(k) : null), setItem: (k, v) => m.set(k, String(v)), removeItem: (k) => m.delete(k) }; };
const who = (ip = "10.0.0.1") => new Account(srv.url, mem(), { origin: SITE, "x-account-test-ip": ip });
const lastMail = (to) => [...srv.mails].reverse().find((m) => m.to === to);
const codeIn = (m) => (m && /(\d{6})/.exec(m.subject) || [])[1];
const linkIn = (m) => (m && /\/signin\?t=([0-9a-f]{64})/.exec(m.text) || [])[1];
const PRO = (n) => n.toString(16).padStart(16, "0");
async function signUp(a, email, name, profile, extra = {}) {   // a code, typed; a claim
  const r = await a.code(email); if (!r.ok) fail(`code for ${email}: ${r.why}`);
  const v = await a.verify(email, codeIn(lastMail(email))); if (!v.ok) fail(`verify ${email}: ${v.why}`);
  return a.claim({ email, name, profile, age: true, ...extra });
}

try {
  // ---------------------------------------------------------------- the rules of names and addresses
  if (nameKey("R0CKY") !== nameKey("ROCKY") || nameKey("MR. ROCK") !== nameKey("MRROCK") || nameKey("7OP HA7") !== nameKey("TOP HAT") || nameKey("LILA") === nameKey("ILIA"))
    fail("name keys: look-alikes folded, L kept apart from I");
  if (countKey("R.O.C.K+tag@GoogleMail.com") !== "rock@gmail.com" || countKey("r.ock+x@example.com") !== "r.ock@example.com") fail("counting keys");
  if (nameWhy("ROCK") !== "reserved" || nameWhy("7HE HA7") !== "reserved" || nameWhy("A") !== "short" || nameWhy("pebble") !== "letters" || nameWhy("MR. ROCK") !== "") fail("names nobody may claim");
  ok("the same name by its key (R0CKY = ROCKY, MR. ROCK = MRROCK, 7 = T; LILA is not ILIA), names nobody may claim, the counting key of an address (Gmail's dots, a +tag)");

  // ---------------------------------------------------------------- only the site; a code; a link
  {
    const r = await fetch(srv.url + "api/code", { method: "POST", headers: { origin: "https://elsewhere.example", "content-type": "application/json" }, body: "{}" });
    if (r.status !== 403) fail("a request from another site was answered: " + r.status);
    const pre = await fetch(srv.url + "api/code", { method: "OPTIONS", headers: { origin: SITE } });
    if (pre.status !== 204 || pre.headers.get("access-control-allow-origin") !== SITE) fail("the site's own preflight");
  }
  const A = who();
  const r1 = await A.code("pebble@example.com"), r2 = await who().code("nobody@example.com");
  if (!r1.ok || JSON.stringify(r1) !== JSON.stringify(r2)) fail("the answer to a code differs between addresses: it would tell who has an account");
  const m1 = lastMail("pebble@example.com");
  if (!codeIn(m1) || !linkIn(m1) || /password/i.test(m1.text)) fail("the sign-in mail: " + JSON.stringify(m1));
  const pg = await (await fetch(srv.url + "signin?t=" + linkIn(m1))).text();
  if (!/SIGN IN/.test(pg) || !/<button/.test(pg)) fail("the link's page has no button");
  if (!(await A.verify("pebble@example.com", "000000").then((x) => !x.ok))) fail("a wrong code signed in");
  const t1 = await A.verifyToken(linkIn(m1));
  if (!t1.ok || !A.session || t1.accounts.length !== 0) fail("the link's button did not sign in after its page was opened (a GET changes nothing): " + JSON.stringify(t1));
  if ((await who().verifyToken(linkIn(m1))).ok) fail("a link worked twice");
  if ((await A.verify("pebble@example.com", codeIn(m1))).ok) fail("the code worked after its link was used");
  // five wrong codes end that try
  const B = who();
  await B.code("five@example.com");
  const good = codeIn(lastMail("five@example.com"));
  for (let i = 0; i < 5; i++) await B.verify("five@example.com", good === "111111" ? "222222" : "111111");
  if ((await B.verify("five@example.com", good)).ok) fail("a sixth try worked after five wrong codes");
  // fifteen minutes
  await B.code("five@example.com"); now += T.CODE + 1000;
  if ((await B.verify("five@example.com", codeIn(lastMail("five@example.com")))).ok) fail("a code worked after fifteen minutes");
  ok("only the site's own address is answered; the same answer to any address; the sign-in mail has a code and a link; the link's page only shows a button, which signs in once (and the code dies with it); five wrong codes, or fifteen minutes, and a code is gone");

  // ---------------------------------------------------------------- claiming
  if ((await A.claim({ email: "pebble@example.com", name: "R0CKY", profile: PRO(1), age: false })).why !== "age") fail("a claim without the age question answered");
  if ((await A.claim({ email: "other@example.com", name: "R0CKY", profile: PRO(1), age: true })).why !== "email") fail("a claim for an address this session did not prove");
  const c1 = await A.claim({ email: "pebble@example.com", name: "R0CKY", profile: PRO(1), age: true, monthly: true });
  if (!c1.ok || c1.account.name !== "R0CKY" || c1.account.profile !== PRO(1) || !c1.account.monthly) fail("a claim: " + JSON.stringify(c1));
  if ((await A.free("ROCKY")).free !== false || (await A.free("PEBBLE")).free !== true) fail("is a name free?");
  const C = who("10.0.0.2");
  if ((await signUp(C, "moss@example.com", "ROCKY", PRO(2))).why !== "taken") fail("ROCKY claimed though R0CKY is");
  if ((await C.claim({ email: "moss@example.com", name: "MOSS", profile: PRO(1), age: true })).why !== "rock-taken") fail("a rock claimed twice");
  if ((await C.claim({ email: "moss@example.com", name: "ADM1N", profile: PRO(2), age: true })).why !== "reserved") fail("ADM1N claimed");
  if (!(await C.claim({ email: "moss@example.com", name: "MOSS", profile: PRO(2), age: true })).ok) fail("MOSS");
  ok("a claim: the age question answered, the address the session proved; R0CKY's name is ROCKY's too, a rock claimed once, ADM1N nobody's");

  // ---------------------------------------------------------------- limits
  {
    const D = who("10.0.0.3");
    if (!(await signUp(D, "fam.ily+a@gmail.com", "ONE", PRO(10))).ok) fail("the first of a family's rocks");
    if ((await D.claim({ email: "fam.ily+a@gmail.com", name: "TWO", profile: PRO(11), age: true })).why !== "later") fail("two new names in a day from one address");
    now += T.CODE;   // (a day: the next claim from the same inbox, written another way)
    now += 24 * 3600 * 1000;
    const D2 = who("10.0.0.4");
    if (!(await signUp(D2, "family@googlemail.com", "TWO", PRO(11))).ok) fail("the family's second rock (its address written another way)");
    now += 24 * 3600 * 1000;
    if (!(await signUp(who("10.0.0.5"), "f.a.m.i.l.y@gmail.com", "THREE", PRO(12))).ok) fail("the family's third rock");
    now += 24 * 3600 * 1000;
    if ((await signUp(who("10.0.0.6"), "family+four@gmail.com", "FOUR", PRO(13))).why !== "three") fail("a fourth account for one inbox");
    const E = ["e1", "e2", "e3", "e4"].map(() => who("10.0.0.9"));
    for (let i = 0; i < 3; i++) if (!(await signUp(E[i], `e${i}@example.org`, "NET" + "ABC"[i], PRO(20 + i))).ok) fail("three claims from one address on the net");
    if ((await signUp(E[3], "e3@example.org", "NETD", PRO(23))).why !== "later") fail("a fourth claim a day from one address on the net");
    const F = who("10.0.0.10");
    for (let i = 0; i < 3; i++) if (!(await F.code("many@example.com")).ok) fail("three codes an hour");
    if ((await F.code("m.any@example.com")).why === "later" || (await F.code("many+x@example.com")).why !== "later") fail("a fourth code an hour to one inbox (by its counting key)");
  }
  ok("three accounts an inbox, counted by its counting key (fam.ily+a@gmail.com = family@googlemail.com), one new name a day each, three a day from one address on the net, three codes an hour to an inbox");

  // ---------------------------------------------------------------- a new name; the monthly email; DOWNLOAD MY DATA
  const id1 = c1.account.id;
  const n1 = await A.rename(id1, "PEBBLE");
  if (!n1.ok || n1.account.name !== "PEBBLE") fail("a new name: " + JSON.stringify(n1));
  if ((await A.rename(id1, "BOULDER")).why !== "once") fail("a second new name within 30 days");
  if ((await signUp(who("10.0.1.1"), "grab@example.com", "ROCKY", PRO(30))).why !== "taken") fail("the old name was not held");
  const dat = await A.data(), row = dat.kept.accounts[0];
  if (!dat.ok || row.email !== "pebble@example.com" || row.name !== "PEBBLE" || row.profile_id !== PRO(1) || !row.monthly_email || row.monthly_email_wording.version !== 1 || !/MONTHLY EMAIL/.test(row.monthly_email_wording.text) || !row.age_question_answered)
    fail("DOWNLOAD MY DATA: " + JSON.stringify(dat));
  if (/10\.0\.0|ip|password/i.test(JSON.stringify(dat.kept))) fail("DOWNLOAD MY DATA shows something that should never be kept");
  const un = await unsubLink(srv.env, id1), unPage = await (await fetch(un)).text();
  if (!/STOP THEM/.test(unPage) || !(await (await fetch(un, { method: "POST", body: "List-Unsubscribe=One-Click" })).json()).ok) fail("the monthly email's one-click way out");
  if ((await A.me()).accounts[0].monthly) fail("still on the monthly email after its link");
  if (!(await A.monthly(id1, true)).ok || !(await A.me()).accounts[0].monthly) fail("the monthly email on again on the page");
  ok("a new name (once in 30 days, the old one held); DOWNLOAD MY DATA with the consent's wording and nothing that should never be kept; the monthly email's link stops it in one click, the page starts it again");

  // ---------------------------------------------------------------- the email changed
  now += T.EVERY + 1000;
  if (!(await A.emailStart(id1, "pebble@new.example", false)).ok) fail("a change of address started");
  const cNew = codeIn(lastMail("pebble@new.example")), cOld = codeIn(lastMail("pebble@example.com"));
  if (!cNew || !cOld) fail("the two codes of an address change");
  if ((await A.emailFinish(id1, "pebble@new.example", cNew, "000000", false)).ok) fail("an address changed without the current address's code");
  await A.emailStart(id1, "pebble@new.example", false);
  const f1 = await A.emailFinish(id1, "pebble@new.example", codeIn(lastMail("pebble@new.example")), codeIn(lastMail("pebble@example.com")), false);
  if (!f1.ok || f1.account.email !== "pebble@new.example" || !/moved/.test(lastMail("pebble@example.com").subject)) fail("an address changed with both codes: " + JSON.stringify(f1));
  if ((await A.me()).accounts[0].id !== id1) fail("the session did not follow the account to its new address");
  // the current address lost: 7 days, and an UNDO
  now += T.EVERY + 1000;
  await A.emailStart(id1, "lost@new.example", true);
  if (lastMail("pebble@new.example") && /code/i.test(lastMail("pebble@new.example").subject) && lastMail("pebble@new.example").text.includes("asked to move")) fail("a code went to the lost address");
  const f2 = await A.emailFinish(id1, "lost@new.example", codeIn(lastMail("lost@new.example")), "", true);
  const undoMail = lastMail("pebble@new.example"), undo = (/undo\?t=([0-9a-f]{64})/.exec(undoMail.text) || [])[1];
  if (!f2.ok || !f2.account.change || !undo) fail("a change with the old address lost: waiting, and an UNDO to the old address");
  if (!/UNDO/.test(await (await fetch(srv.url + "undo?t=" + undo)).text())) fail("the UNDO page");
  if (!(await (await fetch(srv.url + "api/email_undo", { method: "POST", headers: { origin: srv.url.slice(0, -1), "content-type": "application/json" }, body: JSON.stringify({ token: undo }) })).json()).ok) fail("UNDO");
  if ((await A.me()).ok) fail("UNDO did not sign everyone out");
  const A2 = who();
  await A2.code("pebble@new.example"); await A2.verify("pebble@new.example", codeIn(lastMail("pebble@new.example")));
  if ((await A2.me()).accounts[0].email !== "pebble@new.example" || (await A2.me()).accounts[0].change) fail("after UNDO the account is not where it was");
  ok("the address changed with a code from each address (one wrong: nothing changes; the session follows); with the old one lost, 7 days and an UNDO to the old address, which stops it and signs everyone out");
  // and without an undo: the 7 days pass
  const G = who("10.0.2.1");
  await signUp(G, "slow@example.com", "SLOW", PRO(40));
  const gid = (await G.me()).accounts[0].id;
  now += T.EVERY + 1000;
  await G.emailStart(gid, "fast@example.com", true);
  await G.emailFinish(gid, "fast@example.com", codeIn(lastMail("fast@example.com")), "", true);
  now += T.WAIT + 1000; await srv.sweep();
  const G2 = who();
  await G2.code("fast@example.com"); await G2.verify("fast@example.com", codeIn(lastMail("fast@example.com")));
  if ((await G2.me()).accounts[0]?.name !== "SLOW" || !/has moved/.test(lastMail("slow@example.com").subject)) fail("seven days later the account had not moved, or the old address was not told");
  ok("seven days without an UNDO: the account moves, and the old address gets a last note");

  // ---------------------------------------------------------------- DELETE; sessions; an unused account
  const H = who("10.0.3.1");
  await signUp(H, "gone@example.com", "GONE", PRO(50));
  const hid = (await H.me()).accounts[0].id;
  if (!(await H.remove(hid)).ok || !/deleted/.test(lastMail("gone@example.com").subject) || (await H.me()).ok) fail("DELETE MY ACCOUNT");
  if ((await signUp(who("10.0.3.2"), "x@example.com", "G0NE", PRO(51))).why !== "taken") fail("a deleted account's name not held");
  now += T.HOLD + 1000; await srv.sweep();
  if (!(await signUp(who("10.0.3.3"), "y@example.com", "GONE", PRO(52))).ok) fail("a deleted account's name not free after 30 days");
  const S = who("10.0.4.1");
  await signUp(S, "idle@example.com", "IDLE", PRO(60));
  now += T.SESSION + 1000; await srv.sweep();
  if ((await S.me()).ok) fail("a session lived beyond 90 days unused");
  now += T.UNUSED; await srv.sweep();
  if (!/Keep your/.test(lastMail("idle@example.com").subject)) fail("an account unused for two years was not asked");
  now += T.ANSWER + 1000; await srv.sweep();
  if ((await signUp(who("10.0.4.2"), "idle@example.com", "IDLE2", PRO(61))).ok !== true || !/deleted/.test(srv.mails.filter((m) => m.to === "idle@example.com").map((m) => m.subject).join("|"))) fail("an unused account not deleted 30 days after asking");
  ok("DELETE MY ACCOUNT: gone at once, a last email, its name held 30 days then free; a session gone 90 days after its last use; an account unused for two years asked, then deleted");

  // ---------------------------------------------------------------- the claim in the rock, and the game's own card
  {
    const WASM = readFileSync("build/emu/fm-arcave.wasm"), game = new Game(WASM);
    const { instance } = await WebAssembly.instantiate(WASM, {}), ex = instance.exports;
    if (ex._initialize) ex._initialize();
    const b = new Uint8Array(192), dv = new DataView(b.buffer); dv.setUint32(0, 0x41434156, true); b[6] = 4; b[10] = 90; b[11] = 2;
    const save = await game.upgrade(b), P = ex.web_save_part(3);
    save.fill(0, P, P + 84); save[P] = 1; save[P + 1] = 1; [..."PEBBLE"].forEach((c, i) => { save[P + 4 + i] = c.charCodeAt(0); });
    new Uint8Array(ex.memory.buffer, ex.web_store(), save.length).set(save); ex.web_store_set(save.length);
    new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).fill(255);
    ex.web_boot(); ex.web_save_now();
    const pl = readPlace(new Uint8Array(ex.memory.buffer, ex.web_prof(), MP.LEN).slice());
    if (rockName(pl.prof.body) !== "PEBBLE" || profileId(pl.prof.body).length !== 16 || claimOf(pl.prof.body)) fail("the rock's name and id, read by the page");
    const body = withClaim(pl.prof.body, "PEBBLE", id1, 1), cl = claimOf(body);
    if (!cl || cl.name !== "PEBBLE" || cl.account !== id1 || cl.state !== 1) fail("the claim written into the rock's body");
    const r = await game.rockPut(save, placeFrom(pl.prof.bytes, pl.songs && pl.songs.bytes), [[65, body]]);
    const play = async (st) => { const g = (await WebAssembly.instantiate(WASM, {})).instance.exports; g._initialize?.();
      new Uint8Array(g.memory.buffer, g.web_store(), st.length).set(st); g.web_store_set(st.length); new Uint8Array(g.memory.buffer, g.web_prof(), MP.LEN).set(r.place); g.web_boot(); return g; };
    if (r.r !== 1 || (await play(save)).web_prof_about(11) !== 1) fail("the game does not show the claim's mark on its own card");
    // renamed in the game since (the profile's name GRANITE, its claim still PEBBLE's): the mark is off until claimed again
    if (body[0] !== 1) fail("WHO is not the profile's first section");
    const renamed = body.slice(); renamed.fill(0, 12, 28); [..."GRANITE"].forEach((c, i) => { renamed[12 + i] = c.charCodeAt(0); });
    const r2 = await game.rockPut(save, r.place, [[65, renamed]]);
    const g2 = (await WebAssembly.instantiate(WASM, {})).instance.exports; g2._initialize?.();
    new Uint8Array(g2.memory.buffer, g2.web_prof(), MP.LEN).set(r2.place); g2.web_boot();
    if (r2.r !== 1 || rockName(readPlace(r2.place).prof.body) !== "GRANITE" || g2.web_prof_about(11) !== 0) fail("the mark stayed on a rock renamed in the game");
  }
  ok("the claim written into the rock (the profile's ACCOUNT section, every other section kept); the game's own profile card shows the mark only while the rock bears the claimed name");
} finally { srv.close(); }
console.log(`account_test: passed (${srv.mails.length} emails written by the stand-in mailer, none sent)`);
