-- SPDX-License-Identifier: GPL-3.0-only
-- The Mystic Arcave rock account's database (docs/ACCOUNT.md, "What is stored"): Cloudflare D1 in the Worker
-- (npx wrangler d1 execute fm-arcave-account --file account-schema.sql), SQLite under Node (server/account-node.mjs).
-- Nothing here holds a password, an IP address, an FM-1's identity, the rock's look, purchases or songs.

-- an account: a rock's name held for one person. The name's key is unique: two claims of one name at the same moment
-- cannot both pass (the database itself refuses the second). addr: a hash of the address as typed (lower case), so a
-- session finds its accounts without keeping the address anywhere else; ekey: a hash of its counting key (Claiming a name)
CREATE TABLE IF NOT EXISTS accounts (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  email TEXT NOT NULL,
  addr TEXT NOT NULL,
  ekey TEXT NOT NULL,
  name TEXT NOT NULL,
  nkey TEXT NOT NULL UNIQUE,
  profile TEXT NOT NULL UNIQUE,                 -- the rock's profile id, 16 hex digits
  monthly INTEGER NOT NULL DEFAULT 0,
  monthly_at INTEGER,                           -- when the box was ticked (ms), and which wording it said
  monthly_wording INTEGER,
  age_answered INTEGER NOT NULL,                -- when the age question was answered (never the age)
  created INTEGER NOT NULL,
  last_in INTEGER NOT NULL,
  name_changed INTEGER,
  email_changed INTEGER,
  unused_asked INTEGER                          -- when an unused account was asked whether to keep it
);
CREATE INDEX IF NOT EXISTS accounts_addr ON accounts(addr);
CREATE INDEX IF NOT EXISTS accounts_ekey ON accounts(ekey);
-- a name held after a change (the account that had it may take it back) or a deletion (no account: only the key)
CREATE TABLE IF NOT EXISTS held (nkey TEXT PRIMARY KEY, until INTEGER NOT NULL, account INTEGER);
-- staying signed in: the token's hash, whose address (hash), created, last used (90 days after it, gone)
CREATE TABLE IF NOT EXISTS sessions (hash TEXT PRIMARY KEY, addr TEXT NOT NULL, created INTEGER NOT NULL, used INTEGER NOT NULL);
-- a code on its way (15 minutes, 5 tries): the code's hash, the link's token's hash, whose address (hash), what for
CREATE TABLE IF NOT EXISTS codes (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  addr TEXT NOT NULL,
  purpose TEXT NOT NULL,                        -- signin, email-new, email-old
  account INTEGER,
  code_hash TEXT NOT NULL,
  link_hash TEXT,
  tries INTEGER NOT NULL,
  expires INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS codes_addr ON codes(addr);
-- an email change waiting its 7 days (the current address lost): the new address, the undo token's hash
CREATE TABLE IF NOT EXISTS email_changes (account INTEGER PRIMARY KEY, new_email TEXT NOT NULL, undo_hash TEXT NOT NULL, takes_effect INTEGER NOT NULL);
-- the limits' counters, keyed by a hash (of a counting key, or of an IP address with a salt that changes daily)
CREATE TABLE IF NOT EXISTS limits (key TEXT PRIMARY KEY, n INTEGER NOT NULL, until INTEGER NOT NULL);
