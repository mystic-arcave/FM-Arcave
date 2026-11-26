// SPDX-License-Identifier: GPL-3.0-only
// The Mystic Arcave rock account (server/account.mjs) as a Cloudflare Worker, beside the lobby, with D1 for its
// database. NOT DEPLOYED: it needs from Ben, first (docs/ACCOUNT.md, "Sending mail"; listed in the O2 report):
//   - a domain, and a mail provider whose API sends from it (MAIL_FROM below, and the provider's key as a secret)
//   - the privacy text's contact address, and his approval of the text, on the ACCOUNT page
//   - then, from this folder: npx wrangler d1 create fm-arcave-account (its id into account.toml),
//     npx wrangler d1 execute fm-arcave-account --remote --file account-schema.sql,
//     npx wrangler secret put SECRET / IP_SALT / TURNSTILE_SECRET / MAIL_KEY --config account.toml,
//     npx wrangler deploy --config account.toml
// Until MAIL_FROM is set every request is answered "not open yet", and nothing is sent.
import { handle, sweep } from "./account.mjs";

// PLACEHOLDER: the mail provider (Ben's choice, not made). send({ to, subject, text, headers }) calls its API with
// env.MAIL_KEY from env.MAIL_FROM; forget(address) asks it to forget an address (DELETE MY ACCOUNT)
function mailer(env) {
  return {
    async send() { throw new Error("no mail provider is set up yet (server/account-worker.mjs)"); },
    async forget() {},
  };
}
const wrap = (env) => ({
  DB: env.DB, MAIL: mailer(env), ORIGINS: env.ORIGINS, SITE: env.SITE, BASE: env.BASE, SECRET: env.SECRET, IP_SALT: env.IP_SALT,
  TURNSTILE_SECRET: env.TURNSTILE_SECRET, now: () => Date.now(), ip: (r) => r.headers.get("cf-connecting-ip") || "",
});
export default {
  async fetch(req, env) {
    if (!env.MAIL_FROM && new URL(req.url).pathname.includes("/api/"))
      return new Response(JSON.stringify({ ok: false, why: "not-open" }), { status: 503, headers: { "content-type": "application/json", "access-control-allow-origin": "*" } });
    return handle(req, wrap(env));
  },
  async scheduled(ev, env) { if (env.MAIL_FROM) await sweep(wrap(env)); },
};
