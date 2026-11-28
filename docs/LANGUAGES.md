# FM-ARCAVE's languages

One firmware for everyone. English is built into it; every other language is a **language pack**, a small file the
FM-1 keeps in its flash, sent from the install page or the site's LANGUAGES page, as machines and instruments are.
The browser game (and the apps built from it) carries every pack and never needs one sent.

Ben decided this on 2026-11-25 ("Yes to both": one firmware with English, the rest as loadable packs, no regional
firmwares; language off the OCT buttons). Everything below that is not that decision is the F5 session's design
(2026-11-26), marked **(mine)** where a player sees it, so Ben can overrule it.

Contents: [the short version](#the-short-version) · [1 the pack format](#1-the-pack-format) ·
[2 reading texts from a pack](#2-reading-texts-from-a-pack) · [3 getting a pack onto an FM-1](#3-getting-a-pack-onto-an-fm-1) ·
[4 the first minute](#4-the-first-minute-without-a-pack) · [5 machines and instruments](#5-loadable-machines-and-instruments) ·
[6 adding or correcting a language](#6-adding-a-language-or-correcting-a-translation) · [cases easy to miss](#cases-that-are-easy-to-miss) ·
[where a new text goes](#where-a-new-text-goes) · [sizes](#sizes)

## The short version

| | |
|---|---|
| English | in the firmware: `firmware/src/arcave/ac_text.h` (`TX_EN`), and the lessons' first caption |
| The six others | one file each, `firmware/lang/<tag>.po` (de, da, fr, es, tr, nl): a standard translation file |
| The tool | `tools/gen_lang.py`: `.po` files → packs (`build/lang/<tag>.fmlang`) and the browser's copy (`firmware/gen/arcave_lang.h`); `--update` brings the `.po` files up to date with the English; `--check` checks everything |
| On the FM-1 | one pack at a time, 24 KiB of flash at 0xF4000 (the six save blobs the game never used), read in place |
| The save | keeps the language's lasting **number** (0 English, 1 Deutsch, 2 Dansk, 3 Français, 4 Español, 5 Türkçe, 6 Nederlands, then 7, 8 … for new ones, never reused) |
| Sending | the existing PLAY WITH MY FM-1 link (control changes on channel 16, USB or Bluetooth), protocol 4 |

## 1. The pack format

A pack is one file, little-endian:

| offset | size | what |
|---|---|---|
| 0 | 4 | `FMLP` |
| 4 | 4 | CRC-32 of bytes 8 to the end (the same CRC-32 as the saves and the machines) |
| 8 | 4 | the pack's length in bytes |
| 12 | 1 | the format: 1. A firmware reads the formats it knows and no other |
| 13 | 1 | the language's number (1-254; 0 is English, which is never a pack) |
| 14 | 2 | how many numbered texts follow (`nid`) |
| 16 | 2 | how many texts follow keyed by their English (`nkey`) |
| 18 | 2 | the header's length (64): what a later format adds to the header, an older firmware steps over |
| 20 | 8 | the language's tag (BCP 47: `de`, `pt-BR`), zero padded |
| 28 | 24 | the language's own name in capitals, UTF-8, zero padded (`DEUTSCH`) |
| 52 | 2 | how many numbered texts the firmware it was made for has (for the page: "made for an older firmware") |
| 54 | 2 | the firmware it was made for: **1, FM-ARCAVE** (the list in [PROFILE.md](PROFILE.md), section 3: 2 GLOW THREAD, 3 THE LONG ROLL, …). A firmware reads only its own packs |
| 56 | 8 | zeros |
| 64 | 2 × nid | where each numbered text starts in the strings (0xFFFF: not translated, the English shows) |
| … | 4 × nkey | the keyed texts' keys, rising: FNV-1a (32 bits) of the English, UTF-8 |
| … | 2 × nkey | where each keyed text starts in the strings |
| … | | the strings, UTF-8, each ending with a zero byte |

**A pack is one firmware's.** Its numbered texts follow that firmware's own `T_...` list, so FM-ARCAVE's German pack
would show the wrong sentences in GLOW THREAD, and the other way round. The language place survives an install, so a
pack another Mystic Arcave firmware left there is still there when FM-ARCAVE starts. Bytes 54-55 say whose it is:
FM-ARCAVE reads a pack only when they hold 1 (`LP_FIRMWARE` in `ac_lang.h`, `FIRMWARE` in `gen_lang.py` and
`langs.js`). Any other number, 0 included, is **no pack here**: English, and the languages card as with an empty place
(at power-on with the save's language lit, if it wants one). The other firmware's pack is not erased: it is still there
for that firmware, until a pack is sent. The check comes before the format's, because bytes 0-63 keep their places in
every format. *0 is not FM-ARCAVE* (**mine**; PROFILE.md first suggested it): no pack had shipped, so nothing needed
it, and a pack made by a tool that forgot the field is then refused rather than read as FM-ARCAVE's.

**Numbered texts** are the 294 of `ac_text.h`: a text's number is its place in the `T_...` list, and that place never
changes. New texts are added at the end only; one no longer used keeps its place (its English becomes ""). The order
is written down in `firmware/lang/ids.txt` and `gen_lang.py --check` (part of the test suite) fails when the list in
`ac_text.h` is anything but that order with names added at its end. So a pack made for an older firmware has fewer
numbered texts, and the newer ones show in English; a pack made for a newer firmware has more, and this firmware never
asks for them.

**Keyed texts** are found by their English: the music room's lesson captions now, and any English-only text later
wrapped in `TRE("...")`. The key is a hash of the English, so a text whose English changes is no longer found and
shows in English until it is translated again: never an old translation of a sentence that now says something else.
An instrument's own lesson is keyed by the instrument's name and the English together (THE GEODE and MUSHROOM RACK
end their lessons with the same English sentence, translated a little differently in each, and both must stay as
they were); the lessons every instrument shares (`RT_SHARED`, `RT_POOL`) by the English alone. Those shared lessons
were English only and still are: they are in every `.po` file now, untranslated, 15 texts. `gen_lang.py` refuses two
texts with one key.

The language is named by a lasting number in the save (one byte, the byte the save always had) and by a tag and its
own name in the pack. An FM-1 holding a save in Français and no pack shows English and keeps 3 in the save, so the
day the French pack arrives the game is French again.

Why this way:
- **Numbers, not names, for the numbered texts.** The firmware asks for text 52 and finds it in two bytes, with no
  table of names in the image and no search. The price is the rule "add at the end", which the check enforces.
  *Turned down:* keying every text by a hash of its name (needs a 1.2 KB table of hashes in the image and a search per
  text, for a freedom to reorder that nobody needs).
- **The save keeps a number, not a tag.** The save already holds one byte for the language, and the save's version is
  told by its length (`arcave.c`), so a longer save is a new version to migrate. Numbers 0-6 are exactly what that
  byte has always held, so every old save reads as it did. *Turned down:* the tag ("de") in the save (two to eight
  bytes more, a save version for no gain while the list of numbers is kept in one place: the table in §6).
- **A CRC over everything and the header written last** (§3): a pack cut short has no header, so it is never read.
- **UTF-8 as in the source**, drawn by the same font code: no second encoding to get wrong. *Turned down:* the font's
  own one-byte codes (about 3 % smaller, and a pack could no longer be read by eye).
- **No compression.** A pack is read in place, a text at a time, every frame: nothing to unpack and no RAM spent.
  *Turned down:* LZ4 into RAM (16 KB of the 35 KB of RAM left).

## 2. Reading texts from a pack

The firmware has `TX_EN[T_N]` (the English) and asks every text through `TR(id)`: from the current pack if it has that
text, else the English. `TRE("english")` does the same for keyed texts. A lesson step keeps its seven places (the
`mi_step_t` shape that loaded instruments are built against) but the firmware's own four instruments fill only the
first, the English; a caption is the instrument's own translation if it brings one (§5), else the pack's, else the
English.

The packs are made by `tools/gen_lang.py` from one file per language, `firmware/lang/<tag>.po`. A `.po` file is the
format translators and their tools already know (Poedit, Weblate, Crowdin, any text editor): each text appears as its
English and its translation, with notes for the translator, and nothing in it is C:

```
#. ~ is the item's name, set in by the game. Keep it.
msgctxt "T_HAT_BUY_HAT"
msgid "~! FROM ONE HAT TO ANOTHER: STUNNING."
msgstr "~! VON HUT ZU HUT: UMWERFEND."
```

`msgctxt` is the text's name (numbered texts) or `lesson: ...` (keyed ones); `msgid` is the English, written by the
tool and never edited by hand; `msgstr` is the translation. Two marks stand for things that are not letters: `[PLAY]`
is the PLAY button drawn in a line, `\n` a new line. In a dialogue `|` starts a new page; `~` is a name the game sets
in (the item bought, the player).

On the FM-1 none of the six languages is in the image any more. The browser and host builds include
`firmware/gen/arcave_lang.h`, the six packs as bytes, and use them as built-in packs.

Why: the `.po` file is the one format a translator who does not read C can be handed, and a translation tool shows them
what changed in the English since they last looked (`--update` marks such texts "fuzzy": the pack leaves them out, so
the English shows, until a translator has looked). *Turned down:* a JSON or YAML file per language (no tool support
for "the English changed"), keeping the translations in C (the problem this replaces), one spreadsheet for all
languages (merges badly, and a correction to one language touches the file of all).

## 3. Getting a pack onto an FM-1

**Where it lives.** One pack at a time, in 24 KiB of flash from 0xF4000: the save blobs 0 to 5, which the game has never
used (blob 6 is the save's spare copy, blob 7 Bluetooth's record, the save itself is the settings sector). It is read
in place through the plain XIP window, like the machine bank. An update leaves it alone: the update loader writes
only the app area below 0x93000, and the staging area it uses is 0xE0000-0xE4FFF.

What else was looked at, between the bank and the blobs (`store.h`, `fm1_flash_map.h`, `ota.c`, `fm1pkg_make.py`):
0xDD000-0xDFFFF, the 12 KiB after the bank's seven slots, is too small for a pack (16 KB today); 0xE0000-0xE4FFF is the
update's staging area, erased at every update; 0xE5000-0xE6FFF is not known to be free; 0xE7000-0xE9FFF is the
Bluetooth SDK's area and BTIF (never touched); 0xEA000-0xF3FFF is free on paper but outside the range the platform
may write, and another firmware of the family (JIANT) keeps its radio there. The blobs are inside the range the
platform already writes, and already this firmware's. *Turned down:* two places for two packs (no 2 × 20 KiB to be
had without taking from the bank), and keeping a pack as a series of blob records (not readable in place).

**How many.** One (**mine**). A player plays in one language; English is always there beside it. Choosing another
language means sending its pack (the old one goes).

**Sending, protocol 4** (`ac_remote.h`, `ac_lang.h`; the page's side in `web/emu/langs.js`). While the page holds the
FM-1 (the hello of PLAY WITH MY FM-1, CC 78):

| to the FM-1 | |
|---|---|
| CC 61 112 | empty the language place (a sector a pass; answered CC 62 0 when done). The language shown is English from here |
| CC 60 64, then a save-shaped piece (CC 74-77) | the next piece of the pack, in order (answered CC 79: 1 kept, 3 not) |
| CC 61 113 | that was all: check it. CC 62: 0 kept and the game is now in that language; 2 damaged or cut short; 4 a format this firmware does not read; 5 too long; 6 another firmware's (its header is never written: no pack) |
| CC 61 114 | tell what the place holds: a save-shaped answer of kind 2 (CC 63 2), 72 bytes: the pack's header as it is in flash (zeros when none reads), then the firmware's numbered-text count (2 bytes), the language wanted, the one shown, the place's KiB, the format it reads, the firmware's number (1). Another firmware's pack in the place comes as zeros, like none |
| CC 61 115 | empty the place and go back to English |

The first 64 bytes of a pack (its header) are kept in RAM and written to flash last, after the CRC of everything has
been checked. A pack cut off on its way (the cable pulled, the page closed) never gets a header, so the FM-1 finds
no pack at the next start and shows English; sending it again works from the start.

Over Bluetooth the pieces go at the pace the FM-1's CC 69 allows (`remote.js`, as for saves). A pack of 16 KB took 9.3 s
by USB in the test (the browser build as the FM-1, the page's pace), and by Bluetooth over the made-up link of
`tests/remote_ble_test.mjs` 52.8 s (one 20-octet write a connection event) or 19.6 s (as a Mac writes), nothing
dropped. A real radio is not measured.

**The install page** asks for an extra language before INSTALL (each language in its own name). English is built in,
so it is not in the list, and the default is NO EXTRA LANGUAGE (Ben, 2026-11-28). When the install is done it waits for the game to answer on the same USB link,
sends the pack and lets go: the FM-1 is at its title in that language. If that fails the page says so and sends
the player to LANGUAGES. **The LANGUAGES page** (`web/site/languages/`) lists the packs with their own names, says
which one the FM-1 holds and whether it was made for this firmware, and sends one by USB or by Bluetooth. Both are
**mine** in their wording and layout.

## 4. The first minute without a pack

Someone who reads no English, with a new FM-1 and no pack (the install page sends one, so this is someone who
installed another way, or sent none):

- The title is as ever: FM-ARCAVE, its tagline, and at its foot CHANGE LANGUAGE between OCT- and OCT+.
- OCT- or OCT+ there, with no language but English on the FM-1, opens the **languages card** (**mine**): the globe
  of the settings' LANGUAGE line, every language that has a pack in its own name (DEUTSCH, DANSK, FRANÇAIS, ESPAÑOL,
  TÜRKÇE, NEDERLANDS), and a QR code of the LANGUAGES page (`https://mystic-arcave.github.io/FM-Arcave/languages/`).
  Any button, key or knob closes it. No sentence on it needs reading: the names are each reader's own word, the QR
  code is the way to the pack. The address is not written out: the font has capitals only, and the address's path is
  not. The QR code is made by `gen_lang.py --qr` (its own encoder; checked by decoding the game's own screen with
  macOS's QR reader) and `--check` fails if the one in `ac_lang.h` is not that address's.
- The settings' LANGUAGE line (the globe and the word for "language" turning through every language, as O6 made it)
  opens the same card when PRESETS is turned and there is nothing else to turn to.
- A save in a language whose pack this FM-1 does not hold (a save from another FM-1, a pack emptied): the title shows
  the card once at power-on, with that language's own name lit, and the game runs in English until the pack comes.

Nothing on the card has to be translated, so nothing on it can be wrong in a language nobody has checked.

*Turned down:* a firmware that asks for the language before anything else (on an FM-1 with no pack the only answer is
English); a sentence in each language on the card (six new translations nobody has read, against the advice that
native speakers read the existing six first).

## 5. Loadable machines and instruments

A machine or instrument loaded into the bank is told the language's number (`mm_ctx_t.lang`, `mi_ctx_t.lang`) and
brings its own texts, as built against API 1: seven places in `help` (machines) and in each lesson step (`mi_step_t`),
one per number 0-6. From now:

- a number it has a text for (0-6): its own text, as before;
- a language it has no place for (7 and on), or a place it left empty: the game looks its English up in the pack
  (`TRE`; a lesson caption by the instrument's name and its English), so a pack can translate a loadable machine's or
  instrument's texts too; else the English.
- `mm_ctx_t.lang` and `mi_ctx_t.lang` are the language's number only for 0-6; a language past them is told as 0, so a
  loaded thing built against API 1 never reads past its seven places.

So nothing built against API 1 changes, and a new language can cover the loadable things without them being built
again. Not done yet: `gen_lang.py` does not put the loadable things' English into the `.po` files (none of the six
needs it). The session that adds the first language past the six adds that: the English of `help[0]` and of each
step's `tx[0]` in `firmware/machines/*.c` and `firmware/instruments/*.c`.

*Turned down:* a new API that drops the seven places now (every loadable thing built again, for no language that
needs it yet). When there is a language past the first seven, MM_API / MI_API 2 can do that.

## 6. Adding a language, or correcting a translation

Nothing here needs the firmware built, a C compiler or an FM-1.

**Correcting a translation.** Edit the `msgstr` in `firmware/lang/<tag>.po` (with Poedit or any text editor), then
`python3 tools/gen_lang.py --check` (the marks are all kept, every letter is in the font, no word is wider than the
screen; `--widths` lists each language's widest lines). `python3 tools/gen_lang.py` writes the packs and the
browser's copy (`firmware/gen/arcave_lang.h`, which goes with the `.po` file in the same change); the site's build makes
the packs again from the `.po` files, and the LANGUAGES page sends the new one.

**Adding a language.** After a native speaker has read the six that exist (the plan for this round says so), and only
for a language the font can draw (capitals, five dots wide: Latin with accents, and Cyrillic or Greek once their
letters are drawn in `tools/gen_tables.py` at 9 bytes each; Chinese, Japanese kanji and Korean do not fit):
1. Give it the next number in the table below (numbers are never reused) and a tag.
2. `python3 tools/gen_lang.py --new <tag> <number> "<OWN NAME>"` writes `firmware/lang/<tag>.po` with every English
   text and an empty translation.
3. Translate. An empty `msgstr` shows the English, so a half-done language already works.
4. `--check`, then the packs.

| number | tag | own name | file |
|---|---|---|---|
| 0 | en | ENGLISH | in the firmware |
| 1 | de | DEUTSCH | `firmware/lang/de.po` |
| 2 | da | DANSK | `firmware/lang/da.po` |
| 3 | fr | FRANÇAIS | `firmware/lang/fr.po` |
| 4 | es | ESPAÑOL | `firmware/lang/es.po` |
| 5 | tr | TÜRKÇE | `firmware/lang/tr.po` |
| 6 | nl | NEDERLANDS | `firmware/lang/nl.po` |

The firmware keeps, beside English, each language's own name and its word for LANGUAGE for numbers 0-6 (about 120
bytes), for the settings line and the languages card. A language past these shows its own name from its pack.

## Cases that are easy to miss

| case | what happens | test |
|---|---|---|
| a save whose language has no pack here (after a pack was emptied, or a save from another FM-1) | English, the save keeps its number, the card once at power-on with that language lit; the pack's arrival brings the language back | `langmissing` (host), `langs_test` (a save wanting Türkçe) |
| a pack cut off halfway | its header is never written: no pack, English, the card lighting the language wanted; sent again it works | `langs_test` (the cable pulled at half, then sent again), `--selftest` |
| a piece damaged on the way | that piece refused (CC 79 3) and sent again | `langs_test` |
| a pack by Bluetooth | paced by the FM-1's CC 69 like a save; nothing dropped on the slow link or as a Mac | `remote_ble_test` (both) |
| a pack for a newer firmware | its extra numbered texts are never asked for; a newer *format* is refused (answer 4), English | `langs_test`, `--selftest` |
| a pack for an older firmware | the texts it lacks show in English; the LANGUAGES page says how many | `langs_test`, `--selftest` |
| another firmware's pack (GLOW THREAD's left in the place, or sent by another firmware's page) | no pack here: English, the card at power-on with the save's language lit; the pack is left for its firmware. The pages list and send only packs marked 1 (`ourPacks`, `parsePack`); sent anyway, the FM-1 answers 6 and keeps none. A pack with no number (0) is refused too | `langforeign` (host), `langs_test`, `--selftest` |
| texts with a name inside (`~`, the Hat's lines) | the name is set in after the text is fetched, as before; `--check` fails a translation that drops or doubles a `~`, an `@` (the HOME button), a `|` or a `\n`; a `[PLAY]` moved to the other line of a pair is a note (Turkish does it in T_WAKE1 / T_WAKE2) | `hatbuy` in each language (the seven-language picture check), `lang_check` |
| the longest line in each language against the screen | the game wraps lines; `--check` measures every word with the font's own widths, the longest item name set in for `~`, and fails one wider than the screen at the middle text size; `--widths` lists each language's widest lines | `lang_check` |
| the browser build | all six packs built in, none sent, OCT on the title goes through all seven as before | `langs_test`, every screen in the seven languages |
| a letter the font has not got | `--check` fails it before it reaches an FM-1 | `lang_check` |
| the pack read from the FM-1's place, not built in | the same screens as the built-in pack (the French title compared byte for byte) | `langpack` (host) |

## Where a new text goes

1. Add its name at the **end** of the `T_...` list in `firmware/src/arcave/ac_text.h` (before `T_N`), and its English
   in `TX_EN`. Never between two others: that would give every text after it another number.
2. `python3 tools/gen_lang.py --update`: the name goes into `firmware/lang/ids.txt` and the text into every `.po` file,
   untranslated (it shows in English until someone translates it).
3. Translate it in the `.po` files, or leave it for the translators. `python3 tools/gen_lang.py` rebuilds the packs and
   the browser's copy (the test suite checks the copy is up to date).

A group of texts the code counts through (`T_CAT_BODY + k`) must stay together, so a new group goes at the end as a
whole; a text added to an existing group gets its own name and the code a small table of names.

## Sizes

FM-1 image, bytes of 581,564 (`./build.sh`):

| step | image | free | RAM of 98,304 |
|---|---|---|---|
| before F5 (wave 1 done) | 581,124 | 440 | 63,204 |
| the six languages and the lessons' translations out, the pack reader, the link, the languages card and its QR code | 487,572 | 93,992 | 63,540 |
| a pack's firmware number checked (bytes 54-55), answer 6, the number in the place's info | 487,620 | 93,944 | 63,540 |

All of it was moved in one step, so there is no measure between: the six languages' 294 texts (about 61 KB of
strings and 7 KB of pointers) and the four instruments' lesson captions in six languages (about 28 KB) left, and the
reader, the card, the QR code (116 B) and the link's commands came in. RAM: 336 bytes more (the header kept while a
pack comes in, the place's state for the page, two pack records).

The packs (`build/lang/index.json`): DEUTSCH 15,911 B, DANSK 14,796, FRANÇAIS 16,110, ESPAÑOL 15,333, TÜRKÇE 15,724,
NEDERLANDS 15,484; each 324 of 339 texts (the 15 shared lessons were never translated). The place holds 24,576.

## What is untested on a real FM-1

Everything here has run on the host build and the browser build only. Not yet tried on an FM-1: reading a pack in
place through the XIP window at 0xF4000, erasing and writing the six blob sectors (the same driver the save and the
bank use), a pack sent by USB from the install page right after an install, a pack sent by a real Bluetooth radio, and the
languages card's QR code scanned off the FM-1's own screen by a phone.
