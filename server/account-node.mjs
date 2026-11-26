// SPDX-License-Identifier: GPL-3.0-only
// The Mystic Arcave rock account (server/account.mjs) on Node, with nothing to install: SQLite (Node's own, node:sqlite)
// for D1, and a STAND-IN MAILER that sends nothing: each email is written to a file and told in the log. For trying the
// ACCOUNT page on one computer, and for tests/account_test.mjs. It is never the real service: that is the Worker
// (server/account-worker.mjs) once Ben has a domain and a mail provider (docs/ACCOUNT.md, "Sending mail").
//   node --experimental-sqlite server/account-node.mjs [PORT]
//     (8788 by default; the database build/account-local.sqlite, the emails build/account-mail.txt, from the repo root;
//      the ACCOUNT page then takes ?server=http://localhost:8788/)
import { createServer } from "node:http";
import { readFileSync, appendFileSync } from "node:fs";
import { fileURLToPath, pathToFileURL } from "node:url";
import { dirname, join } from "node:path";
import { handle, sweep } from "./account.mjs";
const HERE = dirname(fileURLToPath(import.meta.url));

// D1's way of asking (prepare, bind, first / all / run) on node:sqlite
function d1(db) {
  return {
    prepare(sql) {
      const st = db.prepare(sql);
      const go = (a) => ({ first: async () => st.get(...a) ?? null, all: async () => ({ results: st.all(...a) }), run: async () => st.run(...a) });
      return { bind: (...a) => go(a), ...go([]) };
    },
  };
}
// { url, env, mails (each sent: { to, subject, text }), sweep(), close() }. opts: port (0: any), file (":memory:"),
// mailFile, now (a clock, for tests), origins, site, testIp (an x-account-test-ip header stands for the caller's address)
export async function startAccount(opts = {}) {
  const { DatabaseSync } = await import("node:sqlite");
  const db = new DatabaseSync(opts.file || ":memory:");
  db.exec(readFileSync(join(HERE, "account-schema.sql"), "utf8"));
  const mails = [];
  const env = {
    DB: d1(db),
    MAIL: {
      async send(m) {                              // (the stand-in: nothing leaves this computer)
        mails.push(m);
        if (opts.mailFile) appendFileSync(opts.mailFile, `--- ${new Date(env.now()).toISOString()}\nTo: ${m.to}\nSubject: ${m.subject}\n\n${m.text}\n`);
        if (opts.log) console.log(`account: (stand-in mailer) to ${m.to}: ${m.subject}`);
      },
      async forget() {},
    },
    ORIGINS: opts.origins || "",
    SITE: opts.site || "",
    SECRET: opts.secret || "local only: not a secret",
    IP_SALT: "local",
    now: opts.now || (() => Date.now()),
    ip: (req) => (opts.testIp && req.headers.get("x-account-test-ip")) || req.headers.get("x-account-peer") || "",
  };
  const server = createServer(async (rq, rs) => {
    const chunks = [];
    for await (const c of rq) chunks.push(c);
    const headers = new Headers();
    for (const [k, v] of Object.entries(rq.headers)) if (typeof v === "string") headers.set(k, v);
    headers.set("x-account-peer", rq.socket.remoteAddress || "");
    const body = chunks.length && rq.method !== "GET" ? Buffer.concat(chunks) : undefined;
    const req = new Request(`http://${rq.headers.host || "localhost"}${rq.url}`, { method: rq.method, headers, body });
    let r;
    try { r = await handle(req, env); } catch (e) { r = new Response(JSON.stringify({ ok: false, why: "server" }), { status: 500 }); }
    const h = {};
    r.headers.forEach((v, k) => { h[k] = v; });
    rs.writeHead(r.status, h);
    rs.end(Buffer.from(await r.arrayBuffer()));
  });
  await new Promise((ok) => server.listen(opts.port ?? 8788, "127.0.0.1", ok));
  const url = `http://127.0.0.1:${server.address().port}/`;
  env.BASE = url;                                  // (its own address, for the links in its emails)
  const timer = opts.sweepEvery ? setInterval(() => sweep(env).catch(() => {}), opts.sweepEvery) : null;
  return { url, env, mails, sweep: () => sweep(env), close: () => { if (timer) clearInterval(timer); server.close(); db.close(); } };
}

if (import.meta.url === pathToFileURL(process.argv[1] || "").href) {
  const root = join(HERE, "..");
  const port = Number(process.argv[2] || 8788);
  const a = await startAccount({ port, file: join(root, "build", "account-local.sqlite"), mailFile: join(root, "build", "account-mail.txt"), log: true,
    origins: "http://localhost:8830,http://127.0.0.1:8830,http://localhost:8834,http://127.0.0.1:8834", site: "http://localhost:8830/account/", sweepEvery: HOUR_MS() });
  console.log(`account: ${a.url} (a local stand-in: emails go to build/account-mail.txt, nothing is sent)`);
}
function HOUR_MS() { return 3600 * 1000; }
