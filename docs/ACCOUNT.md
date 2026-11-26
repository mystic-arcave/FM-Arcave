# The Mystic Arcave rock account (optional)

A player may give **one of their rocks** an online account: the rock's name becomes theirs alone, across every Mystic
Arcave firmware, and they may choose to get a monthly email. **Nothing in any game needs it.** No screen of the game
asks for it, and a player who never opens the site's account page loses nothing.

Ben's words (2026-11-25): "players should be able to create an online account for one of their rock profiles that goes
through the github page. Users will have to sign up by email where they can opt in for a monthly email. It becomes an
ongoing mystic arcave rock account, so duplicate names can't exist when you create the account. The online component
should be totally optional though." That is his. Everything else here is the F3 session's specification (2026-11-26).
On 2026-11-26 Ben answered the choices: "Yes, use them" (every recommendation below), and it was **built the same day,
locally only** (prompt O2): see [Built](#built-2026-11-26). **Nothing is deployed, and no email has been sent.**

## Built (2026-11-26)

Uncommitted at first, never deployed. Every choice at the end is built as recommended (Ben: "Yes, use them").

| | where |
|---|---|
| the server: one handler for both hosts, every request and rule of this document | `server/account.mjs` |
| its database (D1 in the Worker, SQLite under Node) | `server/account-schema.sql` |
| on Cloudflare, beside the lobby: **not deployed** | `server/account-worker.mjs`, `server/account.toml` |
| on one computer: Node's own SQLite and a **stand-in mailer** that writes each email to `build/account-mail.txt` and sends nothing | `server/account-node.mjs` (`node --experimental-sqlite server/account-node.mjs`) |
| the ACCOUNT page: bring the rock, the age question, the code, claim, the account's view (every button of "The page and the game"), the privacy text | `web/site/account/index.html`, `web/site/account/account.js` |
| the claim in the rock (the profile's ACCOUNT section, written by the page with the profile's own put-back) and the mark on the player's own card | `account.js` `withClaim`; `ac_profrec.h` `pr_claimed`, `ac_shop.h` `card_draw` |
| the test: a local server with the test's own clock, driven by the page's own code | `tests/account_test.mjs` (`sh tests/account_test.sh`) |

**How it was built, where this document left room**:

- **The address is kept in one place**: the account's row (and a waiting email change). Codes and sessions keep only a
  hash of it, so a session is not one more copy of anyone's address. This keeps less than the table above allows.
- **Signing in and claiming are two steps**: the code (or the link's button) gives a session for an address; CLAIM
  then names the rock, sending the address again (the server holds only its hash), the age question's YES and the
  monthly tick box. The sign-in link's page hands the session to the ACCOUNT page in the address's `#` part, which the
  page takes and wipes; it never goes to a server.
- **The name claimed is the rock's own name**, read from the rock brought to the page; CHANGE NAME offers the rock's
  new name after it is renamed in the game. A rock with no name yet is told to be named in the game first.
- **The claim's mark** goes on the player's own card only while the rock's name is the claimed one; the page writes
  state 0 into a rock whose claim it knows to be stale (an account of this address moved to another rock, or renamed).
- **The monthly email's way out**: a link signed with a server secret (`unsubLink`), whose page has one button, and
  which also takes the one-click POST of `List-Unsubscribe-Post`. The server never sends the monthly email: Ben does,
  from the provider's tool, with that link in each.
- **Taking a name back** (choice 9): by hand, on the database (`npx wrangler d1 execute fm-arcave-account --remote
  --command "UPDATE accounts SET ..."`), then an email to the person; there is no admin page.
- **The ACCOUNT page is not in the site's menu** until the account opens: it says "not open yet" while it has no server.

**Placeholders, each waiting for Ben** (nothing is chosen for him):

| what | where |
|---|---|
| the domain the mail comes from, and the sender address on it | `server/account.toml` `MAIL_FROM` (empty: the Worker answers "not open yet" and sends nothing) |
| the mail provider, and its API in the Worker | `server/account-worker.mjs` `mailer()` (throws "no mail provider is set up yet") |
| the provider's key, the server's secrets (link signing, the IP hashes' salt), Turnstile's secret | `wrangler secret put MAIL_KEY / SECRET / IP_SALT / TURNSTILE_SECRET` (never in the repo) |
| Turnstile's site key on the page | `web/site/account/account.js` `TURNSTILE_SITE_KEY` (empty: no human check shown) |
| the D1 database's id | `server/account.toml` `database_id` |
| the Worker's address in the page | `web/site/account/account.js` `SERVER` (empty: "not open yet") |
| the privacy text's contact address, and Ben's approval of the text (and of a lawyer where he lives) | `web/site/account/index.html` `#contact` |
| the postal address for the monthly email's footer (CAN-SPAM) | Ben's monthly emails (not sent from here) |
| the list of rude words in the seven languages | `server/account.mjs` `RUDE` (empty) |
| the ACCOUNT link in the site's menu | every page's `<nav>`, once the account is open |

Contents: [in short](#in-short) · [claiming a name](#claiming-a-name) · [proving the email](#proving-the-email-without-a-password) ·
[the monthly email](#the-monthly-email) · [what is stored](#what-is-stored-and-what-is-never-stored) ·
[changing and deleting](#changing-and-deleting) · [limits against abuse](#limits-against-abuse) · [where it runs](#where-it-runs) ·
[sending mail](#how-mail-gets-sent-and-what-that-needs-from-ben) · [the page and the game](#the-page-and-the-game) ·
[privacy text](#privacy-text) · [Ben's choices](#bens-choices)

## In short

| | |
|---|---|
| What an account is | a rock's name, held for one person, tied to one email address and to the rock's profile id (PROFILE.md, WHO) |
| Signing up | on the site's ACCOUNT page: bring the rock (from an FM-1 over the existing link, or the browser's game), type the email, type the 6-digit code that arrives. No password, ever |
| The name | unique among all accounts, compared as letters and digits only, look-alikes folded (`R0CKY` = `ROCKY`) |
| The monthly email | its own tick box, off unless ticked, with its own consent record; one-click unsubscribe in every email |
| Stored | email, name, profile id, the opt-in and when, dates. **Never**: a password, the rock's purchases or songs (unless a later choice says so), the FM-1's identity, where the player is |
| Runs on | a second Worker on Ben's Cloudflare account, beside the lobby, with a small database (D1) |
| Mail | through a sending provider, from an address on a domain Ben owns: **the one thing that needs Ben to buy and set up** |

## Claiming a name

**What counts as the same name.** The game's names are up to 12 characters from ` A-Z 0-9 - ! ? ' . &`
(`NM_ROLL` in `ac_shop.h`). Two names are the same when their **keys** are equal. The key is made by:

1. capitals (they already are);
2. dropping everything but letters and digits (`MR. ROCK`, `MR ROCK` and `MRROCK` are one name);
3. folding look-alikes: `0`→`O`, `1`→`I`, `2`→`Z`, `4`→`A`, `5`→`S`, `7`→`T`, `8`→`B` (so `R0CKY` cannot pose as
   `ROCKY`, nor `7OP HA7` as `TOP HAT`).

`L` is **not** folded with `I` and `1`, though the review suggested it: `1` can fold to only one letter, and folding `L`
and `I` together would make many real names one (`LILA`, `ILIA`, `IILA`) for little gain on the FM-1's font, where `L`
and `I` do not look alike. A key must have at least 2 characters. The name keeps its own spelling (`MR. ROCK`): only the key must be unique.

**Names nobody may claim**: a short list kept with the server: rude words (in the seven languages of the game, checked
against the key, so spacing does not hide them), and names that would look official (`MYSTIC`, `ARCAVE`, `ADMIN`,
`MODERATOR`, `HAT`, `THEHAT`, `ROCK` alone). Ben may add to it at any time; a claimed name later found rude can be
taken back by him (the person is emailed and asked to pick another).

**The game's own random names** (the dice in NAME YOUR ROCK) are claimable like any other: first come.

**One rock per account; how many accounts per email?** *Recommended:* one email may hold up to 3 accounts (a family with
one address and several FM-1s), each a different rock. The database makes this a counted limit, not a rule of the format.

**The address is counted in its normal form**, or the limit means nothing: `rock+1@…`, `rock+2@…` and, at Gmail,
`r.o.c.k@…` all reach one inbox. Before counting (and before any other limit keyed by address) the server makes a
**counting key**: lower case; anything from a `+` to the `@` dropped; and for `gmail.com` and `googlemail.com` (one
service) the dots of the part before the `@` dropped and the domain written `gmail.com`. Other providers' dots are kept,
because for them a dot can make a different person's address. Mail is still sent to the address exactly as typed; only
the counting uses the key, and only the key's hash is kept for the counting.

**New claims are capped**: one new name claimed a day per counting key, and three a day per IP (hashed, daily). Name
changes are already once in 30 days. Together with the cap of 3 accounts, one person cannot sit on more than a few names,
and Ben can take back a name claimed only to block someone (choice 9).

**The game is not checked against the server.** Two players may still give their rocks the same name in the game (most
never go online). Only an *account* name is unique.

**The claimed mark is shown only on the player's own profile card**, never to anyone else. The ACCOUNT section is plain
bytes in the profile (PROFILE.md), and anyone with a computer can write one by hand: a mark that friends see (in
UNDERSONG, for example) would let anyone wear any claimed name. On the player's own card it is harmless: a forged mark
fools only the one who forged it. If Ben later wants friends to see claims, the server signs the profile id and the name
together and the game shows the mark to others only when the signature checks (the game then carries the server's
public key): a later step, not part of the first account, because it needs a signature check in every firmware and a
key that can never change. Renaming the rock in the game takes the mark off until the new name is claimed on the page
(the old claim stays the account's, so nobody else gets it). Choice 3.

*Turned down:* exact spelling only (`R0CKY` and `ROCKY` would be "different" accounts, which invites impersonation);
checking names inside the game (needs a connection the FM-1 does not have, and would make the online part not optional).

## Proving the email without a password

1. The page sends the email address (and the name it wants) to the server.
2. The server makes a **6-digit code** and a **sign-in link** holding a long random token, stores only their hashes, and
   emails both. Each lasts **15 minutes** and works **once**. Five wrong codes end that try.
3. The player types the code on the page (works when the email opens on a phone and the page is on a computer) or
   clicks the link. **The link only opens a page**: SIGN IN AS MR. ROCK? with one button. Opening the page (a GET)
   changes nothing and does not use the token up; the button sends it (a POST), and only that signs in. Mail services
   and virus scanners open links in emails before the person does, and a link that signed in on opening would be used
   up by them, or worse, sign them in.
4. The page gets a **session**: a random token (32 bytes) kept in the browser's storage; the server keeps its hash,
   with a life of 90 days from the last use. SIGN OUT forgets it on both sides; SIGN OUT EVERYWHERE ends every session
   of that account.

The same flow signs in later; there is nothing else to remember. Whoever controls the email controls the account,
which is the honest truth of every "forgot password" link anyway.

*Turned down:* passwords (something to leak, reset and store; for a free, optional name holder it adds risk and nothing
else); sign in with Google, Apple or GitHub (fewer players have those than an email, and each adds a provider and its
rules; can be added later beside the code); a link only (fails when the email is read on another device).

## The monthly email

- A **separate tick box**, unticked, under the sign-up: SEND ME THE MYSTIC ARCAVE MONTHLY EMAIL (ABOUT ONCE A MONTH:
  NEW MACHINES, SONGS, EVENTS). Signing up without it is the same sign-up.
- When ticked, the server keeps **when** and **the exact wording** shown (its version number): the record of consent.
- Every monthly email has an **unsubscribe link that works in one click**, without signing in, and the standard
  `List-Unsubscribe` headers so a mail app can show its own button. It also can be turned off on the ACCOUNT page.
- The sign-in codes are not the monthly email: they are sent whatever the tick box says, and only when asked for.
- Ben writes the monthly emails; the server only keeps the list of who wants them. Sending one is Ben pressing send
  in the provider's own tool, never something a test or a deploy does.
- Commercial email law in the US (CAN-SPAM) asks for a postal address in every such email. A P.O. box will do. See
  choice 6.

## What is stored, and what is never stored

**On the server** (one row per account, one per session, one per pending code):

| kept | why | how long |
|---|---|---|
| email address | to send codes, and the monthly email if wanted | while the account exists |
| the rock's name and its key | the point of the account | while the account exists (then held 30 days, below) |
| the profile id (8 random bytes from the rock's profile) | so the page knows which rock is the account's, on any FM-1 or browser | while the account exists |
| monthly email: yes/no, when, which wording | consent record | while the account exists |
| created, last signed in | to show the player, and to find old unused accounts | while the account exists |
| sessions (hash of the token, created, last used) | staying signed in | 90 days after last use |
| pending codes (hashes, tries left, expiry) | the sign-in | 15 minutes |
| a hash of the address's counting key (Claiming a name) | the per-address limits | while the account exists |
| a pending email change (the new address, the undo token's hash, when it takes effect) | the 7-day wait | 7 days |
| counters for the limits (below), keyed by a hash of the IP address that changes daily | against abuse | 24 hours |

**Never stored**: a password; the IP address itself; the FM-1's serial or Bluetooth address; where the player is; age
or birthday (the page asks a yes/no question about age, below, and keeps only that the question was answered); the
rock's purchases, currencies, look or songs (choice 4: a "keep a copy online" may come later, as a separate opt-in);
anything from the game's progress; anything for advertising or sharing. Nothing is sold or given to anyone. The
mail provider receives the email address of those who get mail, and nothing else.

**On the FM-1 and in the browser's game**: the profile's ACCOUNT section holds the claimed name, the account's number
and a state. **Never the email**, never a session.

**Children.** Players of a game like this include children. Under the US rule (COPPA) an online service may not collect
an email from a child under 13 without a parent's consent; in the EU the age is 13 to 16 depending on the country. The
page asks one question before the email field: ARE YOU 16 OR OLDER, OR IS A PARENT DOING THIS WITH YOU? Only YES
continues; NO says the account can wait, and that the game is all there without it. This is a plain safeguard, not
legal advice: choice 5.

## Changing and deleting

- **Change the name**: on the ACCOUNT page, signed in. The new name follows the same rules. The old name is **held for
  30 days** (nobody else can take it, so a friend does not lose track and nobody grabs it at once), then freed. At most
  once every 30 days.
- **Change the email**, signed in. Whoever has the email has the account, so a stolen session must not be enough to
  take the account away from its owner:
  - **Normally, two codes**: one sent to the new address (proving it is theirs) and one to the **current** address
    (proving the owner agrees). Both typed, the change is made at once.
  - **When the current address is lost** (an old school address, a closed inbox): the player chooses I CAN'T GET MAIL
    THERE ANY MORE and types only the new address's code. The change then **waits 7 days**. The current address is sent,
    straight away, a note with an **UNDO** link (a page with a button, as the sign-in link); pressing it within the 7 days
    cancels the change and ends every session of the account. After 7 days without an undo the change is made and the
    old address gets a last note saying so.
  - Either way the old address is told, and the reply-to reaches Ben.
- **Change the monthly email**: a switch on the page, or the unsubscribe link.
- **Move the account to another rock** (a new FM-1, a new profile): signed in, bring the other rock to the page and
  choose USE THIS ROCK. The account's profile id changes; the old rock's mark is taken off the next time it meets the page.
- **Delete**: DELETE MY ACCOUNT, signed in, asked once more. The email, sessions and consent are deleted at once; the
  name is held 30 days (only its key, with no link to the person), then freed. The provider is told to forget the
  address. A confirmation email goes to the address (the last thing ever sent to it). The rock in the game keeps its
  name; its mark goes the next time it meets the page.
- **An account nobody uses**: after 2 years without a sign-in, an email asks whether to keep it; 30 days without an
  answer deletes it as above. Choice 7.
- **A copy of what is kept** (the GDPR's right of access): the ACCOUNT page shows everything in the table above for
  that account, and a DOWNLOAD MY DATA button gives it as a file.

## Limits against abuse

| limit | number |
|---|---|
| codes sent to one email address (by its counting key) | 3 an hour, 10 a day |
| sign-ups from one IP (hashed, daily) | 5 a day |
| code tries | 5 per code; then a new code must be asked for |
| name checks (is it free?) from one IP | 60 an hour |
| accounts per email address (by its counting key) | 3 (choice 2) |
| new names claimed | 1 a day per counting key, 3 a day per IP |
| name changes | 1 every 30 days |
| email changes | 1 pending at a time; 1 every 30 days |
| everything from one IP | 300 requests an hour |

And:

- **A human check on sign-up and on sending a code**: Cloudflare Turnstile (free, on the same account, no puzzles for
  most people), so the form cannot be used by a script to send email to strangers.
- The server answers "if that address has an account, a code is on its way" whether or not it has one, so it cannot be
  used to find out who has an account.
- The server accepts requests only from the site's own address (the GitHub page) and the local test origins.
- Codes and tokens are compared in constant time and only their hashes are stored.

## Where it runs

Beside the lobby, on **Ben's Cloudflare account** (the one the lobby Worker `fm-arcave-lobby` already runs on, see the
lobby's notes): a second Worker, `fm-arcave-account`, in `server/` beside `lobby.mjs`, with its own `wrangler` file.

- **Storage: Cloudflare D1** (its SQLite database), because a unique index on the name's key is exactly "duplicate names
  can't exist", enforced by the database itself even if two people claim at the same moment. The free plan is far
  more than enough.
- **The page** is on the GitHub site (`web/site/account/`, an ACCOUNT link in the nav), talking to the Worker's address
  (`fm-arcave-account.mystic-arcave.workers.dev`), as the ONLINE page talks to the lobby.
- **The rock** comes to the page as it does to the SAVES page: from an FM-1 over PLAY WITH MY FM-1's link, or from the
  browser's game. The page reads the profile id and the name from the profile (PROFILE.md); after a claim it writes the
  ACCOUNT section back into the rock (the profile's own put-back).
- **Tests** run against a local copy (`server/node.mjs` already runs the lobby's code under Node for `online_test.mjs`;
  the account's handler gets the same, with a SQLite file and a fake mail sender that writes the email to the test's
  log). No real email is ever sent by a test.

*Turned down:* a Durable Object per name (works, but D1's unique index is simpler to reason about); a third-party
"auth" service (another account for Ben, and it stores more than this needs); GitHub itself (Pages cannot run code).

## How mail gets sent, and what that needs from Ben

Cloudflare's own email routing only forwards mail *to* an owner; it does not send mail to the public. So:

1. **A domain Ben owns** (for example `mysticarcave.<something>`; about 10-15 a year through Cloudflare's own registrar
   at cost). Mail cannot come from `workers.dev` or `github.io`: the receiving side checks that the sender's domain
   vouches for it (SPF, DKIM, DMARC: three DNS records the provider shows, pasted into Cloudflare's DNS).
2. **A sending provider** with a free tier and an API a Worker can call. *Recommended:* one that does both the codes and
   the monthly email with its own unsubscribe handling, so the list lives where the sending happens. Candidates to
   compare on the day (prices and free tiers change): Resend, Postmark, Brevo, Amazon SES. Check also whether
   Cloudflare's own sending service is open to Ben's account by then: it would keep everything on one account.
3. **A sender address**: `hello@` or `rocks@` that domain, and a reply-to that reaches Ben.
4. **A postal address** for the monthly email's footer (CAN-SPAM): a P.O. box is fine.
5. **Two secrets** set on the Worker (`wrangler secret put`): the provider's API key and Turnstile's secret. They never
   go into the repo.

Until 1 and 2 exist the account can be built and tested in full with the fake sender, but not opened to players.

## The page and the game

- The ACCOUNT page: CLAIM A NAME FOR YOUR ROCK (bring the rock, type the email, the age question, the monthly email
  tick box, the code), then the account's view: the rock as the game draws it (the SAVES page's picture, prompt O2), its
  name, CHANGE NAME, CHANGE EMAIL, MONTHLY EMAIL on/off, USE ANOTHER ROCK, DOWNLOAD MY DATA, DELETE MY ACCOUNT, SIGN OUT.
- In the game: nothing to do and nothing asked. A claimed rock's name shows a small mark on the player's own profile
  card, and nowhere else (Claiming a name, choice 3).
- Offline is normal: the game never waits for the server; the page says so plainly when the server cannot be reached.

## Privacy text

For the page, under the sign-up (to be read by Ben, and by someone who knows the law where he lives, before it opens):

> **Your Mystic Arcave account**
>
> An account is optional. The game works the same without one.
>
> We keep: your email address, your rock's name, a random number that identifies your rock's profile, whether you
> want the monthly email (and when you said so), and when you signed up and last signed in.
>
> We use your email only to send you sign-in codes and, if you tick the box, about one email a month. Every monthly
> email has a link to stop them.
>
> We never ask for a password. We never sell or share your email. Our mail service sees your address only to deliver
> our emails.
>
> You can change your name or email, download what we keep, or delete your account at any time on this page. Deleting
> removes your email at once; your rock's name is held for 30 days so nobody else takes it straight away, then freed.
>
> Questions: [Ben's contact address].

## Ben's choices

Each with my recommendation first.

1. **Same-name rule**: letters and digits only, look-alikes folded (`R0CKY` = `ROCKY`, `7` = `T` and the rest; `L` kept
   apart from `I`). *Recommended.* Or: exact spelling only.
2. **Accounts per email address**: up to 3 (families), counted by the address's normal form, with one new claim a day.
   *Recommended.* Or: one.
3. **The claimed mark in the game**: *recommended:* on the player's own profile card only, because the mark is plain
   profile bytes anyone could forge. Or: shown to friends too (UNDERSONG), which first needs the server to sign each
   claim and every firmware to check it. Or: no mark.
4. **Keep a copy of the rock online** (look, purchases, currencies, songs) as a cloud backup: *recommended:* not now;
   later, as its own opt-in, once the profile format is settled. Or: from the start, as part of the account.
5. **The age question**: "16 or older, or with a parent". *Recommended.* Or: 13 (the US line; some EU countries require
   16). Ben should check the rule where he lives.
6. **Mail setup**: buy a domain, pick a provider, a postal address (P.O. box) for the monthly email. *Recommended:*
   decide the domain name first (it is also the site's future address, if he wants one); the provider second.
7. **Unused accounts**: asked after 2 years, deleted 30 days later without an answer. *Recommended.* Or: kept forever.
8. **Names held after a change or deletion**: 30 days. *Recommended.* Or: freed at once.
9. **Who can take a name back** (a rude or impersonating name): Ben, by hand, with an email to the person.
   *Recommended.* Or: a report button on a public list of names (there is no public list yet).
10. **The privacy text** above: Ben's contact address to fill in, and his wording to approve.

## Settled during the build

From the R3 review (`docs/PROFILE-REVIEW.md`). All three are now written into the design above; this list only says
where.

- **8. The profile id is not proof.** Agreed: the server refuses an id already bound to another account, and never
  treats knowing an id as owning a rock. Signing in is the email code alone. (Where it runs; PROFILE.md, settled list.)
- **9. Account takeover.** Agreed on both: two codes or a 7-day undo to change the email (Changing and deleting); the
  sign-in link opens a page whose button sends a POST (Proving the email).
- **10. Name squatting and a forgeable mark.** Agreed: addresses counted in their normal form, one new claim a day
  (Claiming a name, Limits); the mark on the player's own card only, a server signature left for later (Claiming a
  name, choice 3). The extra look-alikes 2/Z, 4/A, 7/T are added; 1/L is not, with the reason under Claiming a name.
