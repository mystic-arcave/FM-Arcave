# The Mystic Arcave profile

One rock for every Mystic Arcave firmware. The **profile** is the player's rock (its name and look), everything bought
in the gift shop, the tickets and other currencies, and **two saved songs**. It lives in a place in the FM-1's flash
that installing another Mystic Arcave firmware does not touch, so GLOW THREAD, THE LONG ROLL and any later firmware
find the same rock, the same purchases and the same purse.

Ben asked for this on 2026-11-25: "the base profile save data stays when you install a different firmware built in the
mystic arcave world. Meaning you always have your rock, the gift shop, and your accumulated currencies in whatever
firmware you're playing. And additionally: you can save 3 custom made songs to your save profile." On 2026-11-26 he
chose the place and made it two songs: "I'm not eager to cut down the size reserved for instruments. I'd be more ok
with having only 2 song which belong with the profile" (choice 1). Those are his. The format below is the F3 session's
design (2026-11-26, written before any code). **It was built the same day** (F3's second half, on Ben's word "Start the
build"), uncommitted, never on an FM-1: what the build changed or added is in [Built](#built-2026-11-26) just below, and
the sections are brought up to date. Every place a player would see is listed under [Choices for Ben](#choices-for-ben).

## Built (2026-11-26)

Uncommitted in the working tree, tested on the computer only (nothing has run on an FM-1).

| | where |
|---|---|
| the format, shared by every Mystic Arcave firmware: records, sections, the sector rule, songs, the rescue | `firmware/src/mystic_profile.h` |
| the place: 0xDD000-0xDFFFF on the FM-1 (`PROF_AT`, `PROF_LEN` 12 KiB), in the host tests and the browser build | `platform.c`, `fm_arcave.c`, `tests/host.c`, `web/emu/web_host.c` |
| FM-ARCAVE's side: the move, the mirror, the songs made from a take and a loop, KEEP AS A SONG, MY SONG 1 and 2, the link | `firmware/src/arcave/ac_profrec.h`, hooks in `arcave.c`, `ac_juke.h`, `ac_hall.h`, `ac_shop.h`, `ac_music.h`, `ac_remote.h` |
| the page: the browser game's own place, PLAY WITH MY FM-1 carrying the FM-1's rock, the SAVES page's rock backups | `web/emu/saves.js`, `web/emu/index.html`, `web/emu/worklet.js`, `web/site/save/index.html` |
| the tests | `tests/profile_test.c` (`profile_format`), `tests/profile_test.mjs` (`profile_test`), `tests/scripts/keepsong.txt` |

**Sizes, measured** (`./build.sh`): the image 487,620 B before, **498,440 B after** (+10,820; 83,124 B of 581,564 still
free). RAM 63,540 before, **73,300 after** (+9,760: the profile's body, a songs' record being made and a song being made,
3,816 + 3,816 + 1,904 B, kept apart from the link's buffer so a put-back can arrive while a song is written). The
language packs grew by about 1.3 KB each (the 13 new texts and the 65 item names): the largest is 17,558 B of the
place's 24,576.

**What the build changed from the design above**, each written into its section:

1. **The mirror's check** is the low 16 bits of a CRC-32, not `ota.c`'s CRC-16 (one CRC in every firmware). When the
   profile could not be written at a save, the check is stored inverted, so the next start reads the mirror as the
   newer and takes its fields in (section 6).
2. **The crystals already counted in** are kept in FM-ARCAVE's own section of the profile (tag 0x60, firmware 1:
   `[1, 0][how many, 2 bytes]`), not in the game's save. A profile write cut off by the power, and done again, counted
   them twice the other way: the test found it (section 6).
3. **The room's instruments' roles**, checked against what each is: ROOTS the drums (hits, each an unpitched sound),
   THE GEODE a melody, the MUSHROOM RACK the bass, the CRYSTAL SEAM the lead (a melody); a loaded instrument "other"
   (section 8).
4. **A page's play** (PLAY WITH MY FM-1) comes back two ways: the profile and the songs that changed, as pieces of the
   link (protocol 5); and the game's save. Any save kept from a page carries its language and text size into the
   profile (the FM-1 starts again from the save it is given, as the SAVES page says); its mirror, the rock as played
   there, goes in too if it is this rock's (the id) and was played at least as long as the FM-1's own save (the time
   played). A game backup put back is older, so the rock stays (choice 9). A generation could not tell them apart: a
   page that started without the FM-1's records counts its own. A mirror an older FM-ARCAVE played on is stamped afresh
   so the next start does not count it twice (section 6, "PLAY WITH MY FM-1").
5. **ERASE EVERYTHING** makes a new rock (a new id) and empties the two songs.
6. **The rescue** (all three sectors put back as a set) is in `mystic_profile.h` and tested, and the link can read the
   place's sectors as they are (CC 61 118-120), but the SAVES page does not offer it: the normal put-back already
   writes over a damaged place, so nothing needed it.
7. **No text for a place with no room** (a third kind of record): the profile is simply not written. A newer format says
   T_PR_NEWER at the start (choice 8), which covers the case a player can meet.

**O22 (2026-11-27, Ben):** the songs are named again: song 1, the one recorded at the jukebox, is YOUR SONG; song 2, the room's loop, is the MUSIC ROOM LOOP. Below, Ben's words keep the names of their day (JUKEBOX SONG, MUSIC ROOM SONG), and where F3c says YOUR SONG left the list it means the jukebox's own old first track; the description has the new names.

**F3b (2026-11-26, Ben's decisions):** "Perhaps they should be JUKEBOX SONG and MUSIC ROOM SONG. Not adding the MUSIC
ROOM SONG to the selectable songs until you've recorded one. The music room song should play through the music room's
instruments. And go with the install page's backup offer." Built, uncommitted, never on an FM-1:

- **The two songs have fixed roles and names** ([section 8](#8-the-songs-record), "The two songs' roles"): song 1 is
  YOUR SONG, song 2 the MUSIC ROOM LOOP; the names are texts in all seven languages (`T_SONG_JUKE`,
  `T_SONG_ROOM`). KEEP AS A SONG no longer asks 1 or 2: the dish keeps into YOUR SONG, the pool into the MUSIC
  ROOM SONG, at once when none is kept, after asking when one is. Renaming is dropped; the song head's name stays empty.
- **The jukebox's list**: after its six tunes, YOUR SONG and then the MUSIC ROOM LOOP, each only once one has been
  kept. The first song kept at the dish, when no YOUR SONG is kept, becomes it without a question (the mending's
  song on a new game; the move does the same at the first save with an old save's song). So YOUR SONG is in the
  list whenever the jukebox works, except after the songs were emptied (ERASE EVERYTHING, which also breaks the
  jukebox again) or a rock was put back without one; then it is simply not in the list until a song is kept. The
  jukebox's own first track, YOUR SONG, stays what it was: the take as the dish last kept it.
- **The MUSIC ROOM LOOP plays through the room's own instruments** (`pz_` in `ac_profrec.h`): ROOTS, the RACK, the
  GEODE, the SEAM and a loaded instrument in a place, each with the laws, the hit's shape, octave, level, pan and
  effects the song was kept with, each hit given to the room's voice as the room's loop gives it, a little ahead and
  timed to the millisecond. Out of the room, nothing of this reaches the room's save (the room is read out of the save
  again when Rock walks in). **An instrument missing**: a loaded instrument (16 and up) that is in no place now (the
  slot emptied, or the song came from another FM-1) is played by the firmware's own instrument of the place it stood
  in (each room part now carries its place, the 14th settings byte), with that instrument's first sound; one of the
  firmware's own is always there, even when a loaded one stands in its place. Songs from other firmwares, and the
  YOUR SONG, play as before (the jukebox's voice, or a stand-in voice for each role).
- **F3c (2026-11-26, Ben: "Drop YOUR SONG from the jukebox list"):** the jukebox's take and YOUR SONG are now
  one song, and YOUR SONG is gone from the list. The list's first track is YOUR SONG, the take played over the
  jukebox's own tune as YOUR SONG was; then the five tunes; then the MUSIC ROOM LOOP once kept. At the dish PLAY: KEEP
  keeps the recording as YOUR SONG, asking first when it would replace another (SAVE no longer keeps a song
  there: it was the same act). At each start a YOUR SONG the take is not (put back, another FM-1's) becomes the take
  when it has the take's shape (one part, its notes on the 32 steps, each a key's note); one that has not (another
  firmware's) is played as it is in the take's place. The move from an old save now fills only empty song slots and runs
  until the game's save is stamped, so it never overwrites a song kept meanwhile. The dish's heading, the mending's
  banner and CRYSTAL ROAD's name for the take say YOUR SONG. A player who has never recorded anything hears nothing
  from the jukebox: it is dark (ALGORITHM says JUKEBOX IS BROKEN) until they mend it, and the mending ends with their
  first song at the dish, which is YOUR SONG and what the jukebox plays first. `T_YOURSONG` and `T_KS_HINT` are
  no longer shown (their numbers stay). Tests: `keepsong`, `keepask` (JUKESONG=1), `profile_test` 11; `keys.txt` is back
  to its four ALGORITHM steps.
- **The keys' octave** (O7, kept in the save's spare byte) does not move MY SONG: the songs play their own notes and
  steps, and the octave only shifts what the keys play.
- **The install page's backup offer**: once FIND MY FM-1 finds an FM-1 running a firmware (not the update mode), BACK
  UP MY FM-1 FIRST copies its game's save and, from an FM-ARCAVE with the rock's own place, the rock with its two songs
  into the SAVES page's list (`backupAll` in `saves.js`), marked "before installing a firmware". THE WAY BACK says to
  do it before installing another firmware. An FM-1 that does not run FM-ARCAVE does not answer, and is told so.
- Sizes: the image 499,512 B before F3b, **501,016 after** (+1,504); RAM 73,332 before, 73,316 after.
- Tests: `keepsong` (kept at once, asked, refused, replaced; MY SONG 1 is YOUR SONG, no MUSIC ROOM LOOP in the
  list), `profile_test` 10-12 (the pool asks first; the MUSIC ROOM LOOP's hits given to the room's instruments, the
  room's save untouched; a missing loaded instrument played by its place's own; the install page's backup of the save
  and the rock).
- Three texts are no longer shown (`T_KS_EMPTY`, `T_KS_DAMAGED`, `T_KS_FOOT`); they stay in the list, as a text's
  number never changes.

## Changes after review

The R3 review (`docs/PROFILE-REVIEW.md`, 2026-11-26, a separate Opus reviewer) read an earlier draft that put the
profile in 24 KiB, made by shortening the bank's last slot. Ben then chose the 12 KiB that is free today (choice 1), and
this document is written for that layout throughout. The review's five points to fix before building, each checked
against the code, and where they stand now:

1. **An older firmware could erase a newer one's records.** Fixed: a record of a kind the firmware does not know is
   valid and live, never written over; any newer-format record in the place stops every write to the place; bytes 0-7
   of a head (and the CRC's place) never move. With three sectors there is no room for a third kind of record, so
   format 1 keeps to two kinds and puts anything new inside them; a firmware that finds a third stops writing rather
   than erase it. Sections 2, 3, 5 and the record table.
2. **Going back to 0.29 could erase half the place.** **No longer applies.** 0.29's bank is seven 40 KiB slots ending
   at 0xDD000 (`BANK_LEN` and `FM1_CODE_BANK_END` in `fm_arcave.c`), exactly where the place begins, and the bank keeps
   that size. So the upper-half rule for the profile, the MACHINES page's refusal of the fourth place on 0.29 (the old
   choice 15) and the risk written into choice 1 are removed. The mirror in the game's save still holds the profile
   id (section 6), for a place lost some other way.
3. **Firmwares' own sections could not be shared.** Fixed: tags 0x60-0x7F (and 0xE0-0xFF) may repeat, one per
   firmware number. The record table, sections 2, 3.
4. **The sector rule was loose.** Fixed: one order (empty, then valid but not live by lowest generation, then
   damaged), generations from valid records only, always erase before writing, and the "put back" banner only when a
   damaged record may really have been newer. Section 5.
5. **Putting a rock back fought the generations.** Fixed: a put-back goes through the normal write with new
   generations; a whole-place rescue erases all three sectors before writing the set. Section 5, "Putting a rock
   back"; choice 9.

Points 6-10 are under [Settled during the build](#settled-during-the-build) here and in ACCOUNT.md; 6 and 7 are
written into the format because they touch it.

Contents: [the short version](#the-short-version) · [the facts it rests on](#the-facts-it-rests-on) ·
[1 where it lives](#1-where-it-lives) · [the record, byte by byte](#the-record-byte-by-byte) · [2 versions](#2-versions) · [3 room to grow](#3-room-to-grow) ·
[4 identity](#4-identity) · [5 safety](#5-safety) · [6 the move from today's saves](#6-the-move-from-todays-saves) ·
[7 sizes](#7-sizes) · [8 the songs record](#8-the-songs-record) · [9 what a second firmware must include](#9-what-a-second-firmware-must-include) ·
[10 languages](#10-languages) · [what the build will touch](#what-the-build-will-touch) ·
[not settled from the code](#not-settled-from-the-code) · [Choices for Ben](#choices-for-ben) ·
[settled during the build](#settled-during-the-build)

## The short version

| | |
|---|---|
| Where | the **profile place**: 12 KiB of flash, 0xDD000-0xDFFFF, three sectors, free today, between the end of the machine bank and the update's staging area. No update, no plain Dinghy firmware and no FM-ARCAVE bank of any version writes there |
| Cost to the bank | none: seven 40 KiB slots, as in 0.29 |
| What is kept | two **records**: the profile, and the songs (both songs in one record). Each has a sector of its own; the third sector is kept free, so a new copy is always written beside the old one |
| A record | a 24-byte head (magic `MAPR`, format, kind, writer, generation, CRC-32), then its body, at most 3,816 bytes |
| The profile's body | numbered **sections** (who, preferences, purse, owned, worn, keys, account). A firmware keeps every section, field, item, currency and bit it does not know, byte for byte |
| A song | up to 8 parts (lanes), each an instrument and its notes in ticks of 96 a beat; up to 1,904 bytes each, so a full music-room loop (256 hits, 1,660 bytes) fits |
| Today's saves | moved once at the first start of the new firmware, from `prof_save_t` in the game's save, which stays where it is as a mirror; the jukebox song becomes song 1, the room's loop song 2; a move cut off halfway simply runs again |
| A new firmware | includes one header (`mystic_profile.h`: the format, the lasting numbers, read/check/write) and one drawing (`rock_draw.h`) |

## The facts it rests on

Read from the code on 2026-11-26 (the working tree, with F5's language packs built and uncommitted).

**What installing another firmware keeps and erases.**

- The update itself (`firmware/loader/ldr_core.c`) writes only the app area, 0x4000-0x92FFF, and skips sectors that are
  already equal. Before it starts, the running firmware's `ota.c` erases its staging area 0xE0000-0xE4FFF and stages the
  loader there. After the install the loader's `ldr_records_drop` erases, anywhere in 0x93000-0xFBFFF, a sector whose
  last 256 bytes hold a valid update record (bytes 0x5441 at +6 and a CRC-16 that matches). Nothing else is touched:
  the save, the blobs, the language place and the bank all survive the install itself.
- What erases data is **the next firmware's own saving**. Every Dinghy firmware keeps its save in the settings sector
  (0xFC000) and its blobs at 0xF4000 + 4 KiB × i. A firmware with another `STORE_MAGIC` finds FM-ARCAVE's magic (`ACAV`,
  `fm_arcave.c`) wrong, starts fresh, and its first save erases the sector. So FM-ARCAVE's save, and the profile inside it
  today, is lost the first time another firmware saves. Blob 7 is the platform's Bluetooth record (`bt.c`), shared by every
  Dinghy firmware with the radio.
- Dinghy's slots (0x97000-0xB6FFF, 8 × 16 KiB) are any Dinghy firmware's to use: a firmware that saves a slot wipes the
  first ledges of FM-ARCAVE's bank (the bank checks every slot's header and falls back to the built-in machine).
- **Upstream Dinghy cannot write above 0xB6FFF on the FM-1.** Its flash guard (`FL_RANGE_OK` in `store.h`, as it was in
  Dinghy 0.4, 7c31bb2) allows the staging area, the settings, the blobs and the slots, nothing else. FM-ARCAVE widened it
  to 0xDFFFF for its bank in 0.29 (`BANK_HI`). So 0xB7000-0xDFFFF is written only by firmwares built from this repo.
- **FM-ARCAVE's bank ends at 0xDD000** in 0.29 and in the working tree: `BANK_LEN` is 7 × 40 KiB and a static check in
  `fm_arcave.c` ties `FM1_CODE_BANK_END` (0xDD000) to the bank's end. Nothing else in the firmware or the browser game
  writes between 0xDD000 and 0xDFFFF.
- The FM-1's stock firmware keeps its own store in 0x97000-0xDFFFF and its globals in 0xFC000-0xFEFFF
  (`fm1_flash_map.h`). What it does with data there that it does not recognise is not in this repo: see
  [not settled](#not-settled-from-the-code).

**Where the profile lives now.** `prof_save_t` (`ac_prof.h`, 84 bytes) is the third part of the game's one save,
`svr` in `arcave.c`: the game's own (`save_t`), the music room's, the profile's, the ledges' slots, the places' slots;
3,404 bytes in the settings sector. Save versions are told apart by their length only (the chain of `settings_load` calls
in `arcave_init`). The **spare** (`spare_keep`, blob 6) is a copy of the whole of `svr` as it was read at power-on,
written only when it differs; it is read only when no save of any version reads (a save cut off by the power). It
protects the profile today, but only against a cut-off save, not against another firmware.

**What the profile holds today**, field by field, is in [section 6](#6-the-move-from-todays-saves). There is one
spendable currency, tickets. "Crystals" in the SAVES page are CRYSTAL ROAD's medals (`gh_gem`: up to three a song in
each mode), kept with the game's scores, not in the profile.

**The flash map of the FM-1 with this round's work and the profile place** (1 MiB, 4 KiB sectors):

| from | to | what | who writes it |
|---|---|---|---|
| 0x00000 | 0x03FFF | the flash head (boot loader, key) | nobody |
| 0x04000 | 0x92FFF | the app: the firmware image, 487,572 of 581,564 B used (F5's measure; 93,992 B free) | every install |
| 0x93000 | 0x96FFF | start of the stock firmware's data area; update records may land here | the loader drops records; otherwise **not known to be free** |
| 0x97000 | 0xB6FFF | Dinghy's 8 slots; FM-ARCAVE's bank slots 0-3 (ledges 1-3, the room's first place) lie over them | FM-ARCAVE's bank; any Dinghy firmware's slots |
| 0xB7000 | 0xD2FFF | FM-ARCAVE's bank slots 4-5 (the room's second and third places) | FM-ARCAVE only |
| 0xD3000 | 0xDCFFF | bank slot 6 (the room's fourth place), 40 KiB, unchanged | FM-ARCAVE only |
| 0xDD000 | 0xDFFFF | **the profile place**: three sectors, the profile and the songs (free today) | the profile code of any Mystic Arcave firmware |
| 0xE0000 | 0xE4FFF | the update's staging area | erased by every update |
| 0xE5000 | 0xE6FFF | **not known to be free** (F5 looked too) | ? |
| 0xE7000 | 0xE9FFF | the Bluetooth SDK's area and pairing | never |
| 0xEA000 | 0xF3FFF | free on paper, outside the guard; another firmware of the family (JIANT) keeps its radio here | other firmwares |
| 0xF4000 | 0xF9FFF | the **language place**: one pack, blobs 0-5 (F5) | FM-ARCAVE; any Dinghy firmware's blobs 0-5 |
| 0xFA000 | 0xFAFFF | blob 6: the spare copy of the game's save | FM-ARCAVE; any Dinghy firmware's blob 6 |
| 0xFB000 | 0xFBFFF | blob 7: the platform's Bluetooth record | every Dinghy firmware with the radio |
| 0xFC000 | 0xFCFFF | the settings sector: **the game's save**, 3,404 B | whichever firmware is installed |
| 0xFD000 | 0xFEFFF | rest of the stock firmware's globals; no Dinghy firmware writes it | stock firmware only |
| 0xFF000 | 0xFFFFF | key_mac | never |

## 1. Where it lives

**The profile place: 0xDD000-0xDFFFF, three sectors of 4 KiB, read and written only by the profile code
(`mystic_profile.h`), in every Mystic Arcave firmware.** Ben's decision (choice 1).

Why there:

- No update touches it (the loader writes the app area only; the staging area starts at 0xE0000).
- No plain Dinghy firmware can erase it: its guard stops at 0xB6FFF (see the facts). Only a firmware built from this
  repo can, and the rule for those is one line: *a bank or anything else of your own ends at 0xDD000.*
- **No FM-ARCAVE bank reaches it**, not today's and not 0.29's: the bank ends at 0xDD000 and keeps its size. So going
  back to an older FM-ARCAVE and loading or emptying any machine or instrument cannot touch the profile or the songs.
- The last 256 bytes of each of its sectors are left erased (see [safety](#5-safety)), so the loader's record sweep can
  never take a sector of it for an update record.

**Why the three sectors are used this way**: the profile in one record, both songs in a second, and one sector kept
free.

- The profile and the songs are **separate records**, so saving a song never rewrites the rock, and the rock keeps its
  whole record (3,816 bytes) to grow in.
- **A free sector** means a write always goes beside the live copy, never over it: a write cut off by the power leaves
  the old copy whole. Which sector is free changes with every write (section 5); no sector is fixed to one record.
- Both songs share a record because a third live record would leave no free sector. Each song has its own half of the
  record, 1,904 bytes, whatever the other holds (section 8).

*Turned down:*
- **24 KiB, made by shortening the bank's last slot to 28 KiB** (the earlier draft: four records, three songs, every
  song in a sector of its own): Ben did not want the room's fourth place made smaller, and it put the place's lower
  half within reach of 0.29's bank.
- **One record for the rock and the songs**: every song save would rewrite the rock, and the rock's room to grow would
  be the songs' room too.
- **A sector each for the profile, song 1 and song 2**: no free sector, so every save would erase a live record first,
  and a cut-off save would lose it.
- **The game's save (settings sector), as today**: the next firmware's first save erases it. This is the problem.
- **Blob 6 or the other blobs**: any Dinghy firmware's `blob_save` reaches them, and blobs 0-5 are now the language place.
- **0xFD000-0xFEFFF** (8 KiB no Dinghy firmware writes): inside the stock firmware's globals, outside every guard, and
  what the stock firmware keeps there is not known.
- **0xEA000-0xF3FFF**: outside the guard, and JIANT keeps its radio there.
- **A slot of the bank**: a bank slot is the player's to fill from the MACHINES page.
- **Two places far apart, one copy in each** (for example one in the blobs, one after the bank), so that no single
  foreign firmware could erase both: tempting, but the blob copy would be erased by any Dinghy firmware that saves blob 6,
  leaving one copy and a rule that is hard to explain. The backups on the SAVES page do that job better.

## The record, byte by byte

Every sector of the place is erased, or holds one record. Little-endian.

**The head** (24 bytes, the same for every kind):

| offset | size | what |
|---|---|---|
| 0 | 4 | `MAPR`, written last of all |
| 4 | 1 | the format: 1 |
| 5 | 1 | the kind: 1 the profile, 2 the songs |
| 6 | 1 | the slot: 0 (kept so a later format can have more than one record of a kind) |
| 7 | 1 | the head's length (24) |
| 8 | 2 | the body's length, at most 3,816 |
| 10 | 2 | the writer: the firmware's number (1 FM-ARCAVE, 2 GLOW THREAD, 3 THE LONG ROLL, …, from the list) |
| 12 | 2 | the writer's version (0.30 = 30) |
| 14 | 2 | reserved, 0 |
| 16 | 4 | the generation: one more than the highest in the place when written |
| 20 | 4 | CRC-32 of bytes 4-19, of any head bytes from 24 to the head's length (a later, longer head), and of the body |
| 24 | | the body (at the head's length, byte 7) |

**Bytes 0-7 never move and never change meaning, in any format** (magic, format, kind, slot, head length), and neither
do the CRC's place (20-23) and what it covers. That is what lets a firmware that knows only format 1 recognise any
later record, tell which kind and slot it is, and leave it alone (section 2).

**The profile's body** is a row of sections, each `[tag 1][reserved 1][length 2][length bytes]`, in any order. A shared
tag (0x01-0x5F, 0x80-0xDF) appears once. A firmware's own tag (0x60-0x7F, 0xE0-0xFF) may appear several times, once per
firmware: its first 2 bytes are that firmware's number, and (tag, firmware) is what must be unique. Today's tags:

| tag | name | what (fields added later go at the end) |
|---|---|---|
| 0x01 | WHO | profile id (8 random bytes, made once, never changed: the account and the SAVES page know the rock by it); name (16, zero padded); named (1: the player chose it); made by (2: the firmware that made the rock); reserved (1) |
| 0x02 | PREFS | language (1: the lasting number); text size (1: 0-2, 255 never set); reserved (2) |
| 0x03 | PURSE | entries of 12 bytes: currency (2), reserved (2), in the pocket (4), won since the start (4). Currencies: 1 tickets, 2 crystals (choice 4), then the next numbers |
| 0x04 | OWNED | entries: shelf (1), how many bytes of bits (1), the bits (bit *k* = kind *k* owned). Shelves: 0 BODY, 1 HAT, 2 FACE, 3 TRAIL, 4 KEY COLOUR, 5 KEY EFFECT, 6 KEY VOICE, 7 JUMP (today's `PC_...`), then the next numbers. Free items (price 0) are owned without a bit, as today |
| 0x05 | WORN | pairs: shelf (1), kind (1): what Rock wears on each of his own shelves (today 0-3) |
| 0x06 | KEYS | for each of the keyboard's four colours (yellow, white, green, blue): its light, effect, voice and jump (kinds of shelves 4-7), 16 bytes as today's `zone[4][4]` |
| 0x07 | ACCOUNT | only once the rock is claimed online (ACCOUNT.md): the claimed name (16), the account's number (4), state (1), reserved (3). Never an email |
| 0x60-0x7F | a firmware's own | first 2 bytes: that firmware's number; the rest is its own. Repeats, one per firmware (GLOW THREAD's 0x60 and THE LONG ROLL's 0x60 both kept). Kept by all others |
| 0x80-0xDF | must understand, shared | a firmware that does not know the tag does not write the profile (section 2) |
| 0xE0-0xFF | must understand, a firmware's own | as 0x60-0x7F, and a firmware other than its owner does not write the profile while it is there |

**The songs record's body**: [section 8](#8-the-songs-record).

## 2. Versions

There are two numbers, and neither is the firmware's version.

- **The format** is byte 4 of every record's head. It is 1. It changes only when a firmware that knows format 1
  would *misread* a record if it kept reading it: a field that changes its meaning or its size, the head, the CRC, the
  place, or the rule for choosing a sector. Everything else grows without it ([section 3](#3-room-to-grow)).
- **The writer** (bytes 10-13): the number of the firmware that last wrote the record and that firmware's version
  (FM-ARCAVE 0.30 = 1, 30). Nobody acts on it; it is for the SAVES page and for finding bugs.

**A record older than the firmware** (a lower format, or format 1 written by an older firmware with fewer sections,
shorter sections or fewer items): read; what it lacks takes its default (zero, nothing owned, nothing worn, no song).
Format 1 is the first, so "older" today means only the move from `prof_save_t` ([section 6](#6-the-move-from-todays-saves)).

**A record newer than the firmware** in format (byte 4 higher than it knows): not read and **never written or erased**.
More than that: **if any sector of the place holds a newer-format record, the firmware writes nothing anywhere in the
place**, songs included, because a newer format may have changed the rule for choosing sectors. (It counts as one
when the magic is whole, byte 4 is above the known format and below 255, and the head length, byte 7, is a multiple of
4 from 24 to 128; anything else is a damaged sector, section 5.) The firmware plays with a guest rock (plain, no name,
no tickets), saves nothing of the profile, and says once at the start that this rock was saved by a newer Mystic Arcave
game and needs the newer version of this one (choice 8).

**A record of a kind the firmware does not know**: valid if its CRC is right, whatever its kind. The newest valid
record of each (kind, slot) is **live**, known or not, and a live sector is never chosen for a write (section 5). So an
older firmware never erases what a newer one added. Format 1 itself has no room for a third kind (three sectors, two
live, one free: section 3), so in practice an unknown kind means a later format that grew the place, and the firmware
writes nothing rather than take the only free sector's place from it.

**A record newer only in content** (same format, written by a firmware that knows more): read and rewritten with
everything it does not know kept, byte for byte:

- **Unknown sections** (a tag this firmware has no meaning for) are copied whole, in their place in the order.
- **Unknown fields** (a known section longer than this firmware knows: fields are only ever added at a section's end)
  are copied as they were behind the fields it rewrites.
- **Unknown items**: an owned item is a bit; a firmware only ever *sets* bits, never clears one, so bits for items it
  does not know stay as they were. A shelf it does not know is kept as an unknown entry of the OWNED section. An item
  worn that it does not know (a hat from a newer catalogue): it draws the shelf's first item and keeps the number
  stored, unless the player chooses something else on that shelf, which is the player's act.
- **Unknown currencies**: each currency is one entry with its own number; entries it does not know are copied as they
  are. It never spends or shows them (choice 7).
- **Sections of another firmware's own** (0x60-0x7F with another firmware's number): copied whole, every one of them.
- **A section marked "must understand"** (tag 0x80 or above): a firmware that does not know it reads what it can but
  does **not write the profile at all** (as for a newer format). This is the way to add, later, something an older
  firmware would damage by keeping blindly, without raising the format and locking every older firmware out of reading.
- **In a song**: unknown head fields, part settings, extras and parts in a later event layout are kept as they are
  (section 8). Saving one song keeps the other song's bytes exactly as read.

So an older firmware can never take away what a newer one added. It can only fail to show it.

*Turned down:* a version number per firmware (the profile is not any one firmware's); "a newer record is read
read-only with what is known" for a higher format (a format is raised exactly when reading would go wrong); one fixed C
struct like `prof_save_t`, versioned by its length (an older firmware cannot keep what it does not know).

## 3. Room to grow

What is reserved:

- In the head: 2 bytes (14-15), its own length (byte 7), so a later format can make the head longer, the CRC still
  covers it, and an older firmware still finds the body and checks the record; and the slot (byte 6), so a later
  format can have a second record of a kind.
- In the profile: the body may be up to 3,816 bytes; today's profile is about 170 ([sizes](#7-sizes)).
- In the songs: each song head and part head has its own length, a part's settings have their own length, events
  have extras kinds, and a part head says its event layout (section 8).
- Numbers: section tags 0x01-0x5F (shared meanings), 0x60-0x7F (a firmware's own notes: the section starts with that
  firmware's number, may repeat once per firmware, and every other firmware keeps it as it is), 0x80-0xDF and 0xE0-0xFF
  (the same two, "must understand").

**Not reserved: a third kind of record.** Two live records and one free sector fill the place. A GLOW THREAD drawing,
say, goes into GLOW THREAD's own profile section (0x60-0x7F, up to the profile's 3,816 bytes) or is made a song.

How something new is added **without a new format**:

| new | how |
|---|---|
| a currency | the next currency number in the list (`mystic_profile.h`); one PURSE entry. Older firmwares keep it unseen |
| an item on a shelf | the next kind on that shelf, as today's `PF_ITEMS` rule says; a bit. Shelves may now hold more than 16 (the OWNED entry says how many bytes it has) |
| a shelf (an item category) | the next shelf number; an OWNED entry and, if it is worn by Rock, a WORN pair |
| a field of the player (a pronoun, a favourite colour) | added at the end of its section |
| something new altogether | a new section with the next tag |
| a song field | at the end of the song's head (it has its own length), at the end of a part's head (the same), or in a part's settings |
| a new instrument | its number from the list in `docs/MACHINES.md`; songs name it |
| a new kind of song event | a new "extras" kind ([section 8](#8-the-songs-record)) |
| denser songs | a new event layout in a part's head (byte 11), for example 3-byte events with the time as a step from the last: about a third more notes in the same 1,904 bytes. An older firmware keeps such a part and does not play it; the song's other parts still play |

**More songs or larger ones, without moving anyone's rock.** One way exists, and it needs a new format. The place can
grow *downward*, into the end of bank slot 6 (0xDA000-0xDCFFF, the room's fourth place shrinking to 28 KiB), while the
three sectors stay where they are and keep their format-1 profile and songs: every older firmware still finds the rock
and songs 1 and 2, and is blind to the rest. Its costs are the ones Ben turned down tonight (a smaller fourth place),
plus one: any FM-ARCAVE whose bank still ends at 0xDD000 (0.29 and every format-1 version) erases those added sectors
when its fourth place is loaded or emptied, so the songs kept there, never the rock, could be lost by going back. The
other direction is closed: 0xE0000 up is the update's staging area. Moving the three sectors themselves is never done.

What **forces** a new format: changing the size, place or meaning of anything already written; the head; the CRC; the
place's address or size; the rule for choosing a sector; a third kind of record; a third song slot or a different size
for the two.

## 4. Identity

How a firmware knows a sector holds a Mystic Arcave record and not another firmware's data, all of these at once:

1. **Where**: the profile place, which only firmwares from this repo can write.
2. **The magic**: the first four bytes are `MAPR`. Erased flash reads `FF FF FF FF`; another firmware's own format
   (Dinghy's area head is magic, length, CRC) starts otherwise.
3. **The head adds up**: a format it knows, a head length that is a multiple of 4 from 24 to 128, a body length that
   ends by byte 0xEFF of the sector. The kind and slot are *not* checked: a kind it does not know is still a record,
   and still live (section 2).
4. **The CRC-32** (the same as the saves, the machines and the packs) over the head's bytes 4-19, any longer head, and
   the body.

What stops two Mystic Arcave firmwares from fighting over it:

- **Only one runs at a time.** There is one firmware on an FM-1, so two never write at once; what can go wrong is
  meaning, not timing.
- **One list of numbers**, in `mystic_profile.h`, kept in this repo: section tags, currencies, shelves and items with
  their prices and English names, firmware numbers, language numbers, scales, instruments. Numbers are added at the
  end, never reused, never renumbered. A firmware built with an older list keeps what it does not know (section 2).
- **One body of code** reads and writes the place, the same header in every firmware: nobody writes a profile by hand.
- **Prices and items are shared** so a hat bought in one firmware is the same hat in another. A firmware may sell
  only some of the catalogue; it may not change an item's price meaning or picture.
- **The firmware's own things stay in its own save.** FM-ARCAVE's Hat lines, its machines' "first visit" marks,
  Bluetooth on or off, its story: these are the game's, not the rock's, and stay in its save in the settings sector. A
  firmware that wants to keep something of its own *per rock* uses a section 0x60-0x7F with its number.

## 5. Safety

**Words used here.** Each sector is in one of four states, read at the start and after every write:

- **empty**: no `MAPR` at byte 0 (erased, a write or erase cut off before the magic, or another firmware's leftovers);
- **valid**: `MAPR`, a head that adds up and a right CRC (section 4), any kind;
- **newer**: `MAPR` with a newer format (section 2); then nothing in the place is written at all;
- **damaged**: `MAPR` and anything else (a bad head or CRC).

A **live** record is the valid record with the highest generation of its (kind, slot). **Generations are taken from
valid records only**; a damaged sector's bytes are never trusted for anything.

**A write cut off by power or by unplugging.** A record is never written over itself, and a live sector is never
chosen. To save a record of either kind:

1. **Choose the sector**, in this order, first match wins:
   1. an empty sector;
   2. a valid record that is not live, the lowest generation first;
   3. a damaged sector.

   With the profile and the songs live there is always exactly one sector left: the free one, or the previous copy of
   whichever record was written last. If no sector qualifies (three live records, so a later format's third kind is
   there), write nothing (built without a text of its own: see [Built](#built-2026-11-26), 7).
2. **Erase it, always**, even when it reads empty (a cut-off write leaves bytes behind the missing magic, and an FM-1
   that once ran the stock firmware may have its data there). About 50 ms with the sound stopped, as every save: do it
   when nothing plays, as `dinghy.c` and the game do.
3. Write the body, then the head's bytes 4-23, then **the magic last**. Until the magic is written the sector is not a
   record.
4. Nothing else: the old copy stops being live because the new one has a higher **generation** (bytes 16-19: one more
   than the highest generation of any valid record in the place).

Cut off in step 2 or 3, the new sector is not a record and the old copy is still the live one: the player loses at most
what changed since the last save, as with today's save. Flash bits only go from 1 to 0 when written, so a half-written
magic cannot read as `MAPR` unless every byte of it was written. An *erase* cut off can leave the magic of the old,
not-live copy in place with the rest half erased: that sector reads as damaged, and the banner rule below keeps it
quiet, because nothing the player had was lost.

**The previous copy is shared.** With one spare sector, only the record written last has its previous copy in the
place: a song save takes the sector that held the profile's previous copy, and the next profile save takes the songs'.
A cut-off write never needs the previous copy (the live one is untouched); it matters only when a live record itself
goes bad, and for the rock FM-ARCAVE's mirror covers that (section 6).

**Which copy wins**: for each kind, the valid record with the highest generation. Two valid ones with the same
generation cannot be made by this code; if found, the lower sector wins. Generations are 32-bit and never wrap in an
FM-1's life (four billion saves).

**Wear**: profile saves come with the game's saves (after a machine pays out, after a purchase), not on every knob
step. Between song saves they alternate between the two sectors the songs do not hold: at 50 saves a day that is 25
erases a day each, against about 100,000 a sector: over ten years. A song save moves which two those are.

**The last 256 bytes of every sector of the place stay erased** (a body is at most 3,816 bytes: 24 + 3,816 = 0xF00), so
the update loader's sweep for update records (`ldr_records_drop`) can never take one of the place's sectors for one.

### A record that fails its check

A sector whose magic reads `MAPR` but whose head or CRC is wrong is **damaged**. (A sector without the magic is only
empty.) Then:

- The firmware uses the newest *valid* record of that kind: the previous copy, if no record of the other kind was
  written since.
- **The banner** YOUR ROCK WAS PUT BACK AS IT WAS A LITTLE EARLIER (new text) shows once, and only when a damaged
  sector may have been newer than what is used: its byte 5 names the profile, and its generation (bytes 16-19, read
  though not trusted) is above the live profile's and at most one above the highest valid generation in the place. A
  cut-off erase of an old copy (a lower generation, or bytes run to `FF`, far above) stays quiet. The same rule for the
  songs.
- With no valid profile at all: FM-ARCAVE first tries its own mirror (the `prof_save_t` still in its save, section 6),
  which is as fresh as its last save. Another firmware, without one, starts the player with a guest rock, says THE
  ROCK'S RECORD IS DAMAGED. A BACKUP ON THE SAVES PAGE CAN PUT IT BACK (new text), and **does not write a profile**
  until the player does something that must be saved (buys, earns). Even then it writes into an empty sector first.
- Damaged sectors are chosen last of all (step 1.3), so their bytes stay for the SAVES page to read raw (the page's link
  gains a "read the profile place" command: its three sectors as they are) as long as there is any other room. With
  both records live and one sector damaged, that sector is the only room, so it is erased at the next save.
- Damaged songs (no valid songs record) show as two empty slots marked DAMAGED (new text), never played, and kept until
  the player saves a song.

### Putting a rock back

A backup holds records as they were, with the generations they had then, which are lower than what is in the place
now. Copied back as they are, they would lose to the newer copies or mix with them. So there are two ways back, and
only two:

- **The normal put-back** (the SAVES page's PUT BACK MY ROCK, choice 9): the page sends the backup's profile *body*
  and, for each song the player ticks, that song. The firmware writes the profile with `mp_put`, as if the player had
  just made it: a new generation, the sector rule of this section, unknown sections kept as the backup has them. The
  ticked songs go into the songs record with `mp_song_set` and `mp_put`, the other kept as it is on the FM-1. A backup whose
  records are in a newer format than the firmware is refused by the page (UPDATE FM-ARCAVE FIRST).
- **The rescue** (only for a place with no valid profile and a damaged sector, offered by the page and asked twice;
  never over a newer-format record, where the answer is to update): the page sends all three sectors as one set; the
  firmware erases all three, then writes those that hold records, each with its magic last; the rest stay empty. The
  generations inside the set are consistent with each other, and nothing else is left in the place to fight them. Cut
  off halfway, the place has some of the set and the page can send it again.

Never: a sector copied into the place on its own, without one of these two.

*Turned down:* two fixed sectors per record, A and B (two records would need four sectors); a journal of changes (more
code in every firmware, and a reader must replay it); no check value (a cut-off write would read as a rock with rubbish
in it).

## 6. The move from today's saves

Done once, by the first FM-ARCAVE with the profile place, at its first start. Every field of `prof_save_t`:

| `prof_save_t` | goes to | note |
|---|---|---|
| `ver` (1) | nowhere | the record has its format |
| `flags` PF_NAMED | WHO: named | |
| `flags` PF_TOLD_TIX, PF_TOLD_NAME, PF_TOLD_BUY | stays in FM-ARCAVE's save | the Hat's lines are this game's |
| `flags` PF_BT | stays in FM-ARCAVE's save | the device's radio, not the rock (the platform keeps its own in blob 7) |
| `mach_done` | stays in FM-ARCAVE's save | this game's machines |
| `once` (PF_ONCE_BT, PF_ONCE_HOME << m) | stays in FM-ARCAVE's save | this game's |
| `name[16]` | WHO: name | letters as they are (` A-Z 0-9 - ! ? ' . &`) |
| `tickets` | PURSE: tickets (1), in the pocket | |
| `won` | PURSE: tickets, won since the start | |
| `own[16]` (bit shelf × 16 + kind) | OWNED: shelves 0-7, 2 bytes each, the same bits | |
| `eq[4]` | WORN: shelves 0-3 | |
| `zone[4][4]` | KEYS | |
| `bought` | stays in FM-ARCAVE's save | only for the Hat's compliment |
| `rsv[19]` | the **mirror stamp** and the profile id (below) | they were zero |

The 19 reserved bytes, used from the profile firmware on (0.29 keeps them as they are):

| `rsv` | size | what |
|---|---|---|
| 0 | 2 | the profile's generation when this mirror was written, low 16 bits |
| 2 | 2 | a check of the mirrored fields (name, PF_NAMED, tickets, won, own, eq, zone): the low 16 bits of their CRC-32; stored inverted when the profile could not be written at that save (the mirror is then the newer) |
| 4 | 3 | tickets in the pocket when this mirror was written (24 bits) |
| 7 | 3 | tickets won since the start, then (24 bits) |
| 10 | 8 | the profile id (WHO), so a rock rebuilt from the mirror is the same rock to the account and the SAVES page |
| 18 | 1 | reserved, 0 |

All zero means "no stamp" (a save from before the profile firmware). The language and the text size need no room here:
they are in the game's save already (`save1_t.lang`, `tsize1`).

And from the rest of the save (choices 2-5): `lang` → PREFS: language; `tsize1` → PREFS: text size; the crystals of
`gh_gem` counted → PURSE: crystals (2), and from then on each crystal won is added at the next save (how many were
counted in is FM-ARCAVE's own note in the profile, section 0x60); **the jukebox song → song 1, the room's loop → song 2**, each only if it has
notes (section 8 shows both, field by field; a full room loop, 1,660 bytes, fits song 2's 1,904).

**`prof_save_t` stays in the game's save, at the same place, as a mirror.** The save's layout (and so the chain of save
versions told by their length) does not change. At every game save FM-ARCAVE copies the profile's name, purse (tickets),
owned, worn and keys into it and writes the **stamp** (the table above). That makes three things safe:

- **A move cut off halfway.** The move only *adds*: it writes the profile record and then the songs record into the
  place and leaves `prof_save_t`, the jukebox take and the room's loop as they are. Cut off before the profile's magic
  is written: there is no profile, so the next start moves again from the same, untouched source. Cut off after it:
  the next start finds a profile, and a mirror without a stamp; the profile wins, and the mirror holds the same values
  anyway. Songs not yet written are written at that start (no valid songs record and the move's songs still in the
  save).
- **Going back to an older FM-ARCAVE** (0.29) and playing on: 0.29 never touches the place, and it reads and writes
  `prof_save_t` keeping its reserved bytes (`pf = svr.prof; ... svr.prof = pf`), so the stamp survives but the CRC no
  longer matches. At the next start of the new firmware: if the stamp's generation is the profile's, the mirror is newer
  and its fields go into the profile (other sections, songs and unknown things kept). If the profile has a higher
  generation (another firmware wrote it since), both changed: owned items are joined (an item bought in either is
  kept), and **tickets take both changes**: the profile's pocket plus (the mirror's pocket minus the pocket at the
  stamp), never below zero, and the same for `won`. Worn, keys and name: the profile's. Songs made in 0.29's jukebox
  or room stay in its save and are not moved again (the player can keep them as songs).
- **The place lost or damaged** (a firmware from outside this repo, a sector gone bad): no valid profile, a mirror with
  a stamp. The rock is rebuilt from the mirror with its own profile id, language and text size; currencies other than
  tickets, and the songs, are gone unless a backup puts them back. Banner: YOUR ROCK WAS PUT BACK FROM THIS GAME'S
  SAVE (new text).

The rule at each start of FM-ARCAVE, in order:

1. Read the place. A valid profile → it is the rock. Then compare the mirror's stamp, as above.
2. No valid profile, the game's save has a profile (`ver` 1): build the record from it (with the stamp's profile id if
   it has one, else a new id), write it, then the songs if the place has none, set the stamp at the next game save.
   Banner: none for a first move; the one above when the stamp shows the place once held a profile.
3. No valid profile and no save: a new rock, as a first start is today.
4. A profile in a newer format: guest rock, nothing written (section 2).

**PLAY WITH MY FM-1 (built).** The page asks an FM-1 of protocol 5 for its two records (CC 61 116, 117) and puts them,
generations and all, into the browser game's place before it starts: the game there plays the FM-1's rock and songs.
On letting go, before the save, the page sends what changed: the profile's body (piece 65) and each song that changed
(66, 67). The save then comes as ever; the FM-1 (`pr_keep`) takes its language and text size into the profile, and
its mirror too if it is this rock's (the id) and played at least as long as the FM-1's own save; one an older FM-ARCAVE
played on (its check gone) is stamped afresh, so the next start does not take the same tickets in twice. An older page
that sends only the save still keeps the rock this way; a game backup put back from the SAVES page is older or has no
stamp, and leaves the rock as it is (choice 9), though its language comes with it. An older FM-1 (no protocol 5)
sends no records: the game in the page makes a rock from its save, and the FM-1 keeps only the save, as before.

**Tested from a real old save**: the suite gets save files of 0.21 (the first with the profile), 0.27 and 0.29 taken from
the game's own tests (`save_test.mjs` already makes saves of every version), moved, checked field by field, then moved
"again" to show the second run changes nothing; and the same with the move cut off after the erase, after the body,
after the head without the magic, and between the profile and the songs. **Put back an old game backup** from the SAVES
page onto an FM-1 that already has a profile: the rock stays as it is (the backup's `prof_save_t` has no stamp); the
page says so and offers the rock's own backup (choice 9).

## 7. Sizes

Against `store.h`'s 4 KiB sectors (a sector here is used without Dinghy's own head: the record's head replaces it).

| | bytes |
|---|---|
| a sector | 4,096 |
| the last 256 kept erased | 256 |
| a record's head | 24 |
| **a record's body, at most** | **3,816** |
| the songs record: two song entries' heads, 4 each | 8 |
| **a song, at most** | **1,904** |

**The profile today**, moved from a full save:

| section | bytes |
|---|---|
| WHO: id 8, name 16, named 1, made by 2, reserved 1 | 4 + 28 |
| PREFS: language 1, text size 1, reserved 2 | 4 + 4 |
| PURSE: tickets and crystals, 12 each | 4 + 24 |
| OWNED: 8 shelves × (shelf 1, bytes 1, bits 2) | 4 + 32 |
| WORN: 4 × (shelf, kind) | 4 + 8 |
| KEYS: 4 colours × 4 | 4 + 16 |
| ACCOUNT (only once claimed online, ACCOUNT.md) | 4 + 24 |
| **total** | **about 170 B of 3,816** |

So the profile can grow twentyfold within format 1.

**The two songs**: 1,904 bytes each, whatever the other holds. A song head is 24 bytes, a part head 12 plus its
settings, an event 4 bytes plus its extras (section 8).

| song | bytes | of 1,904 |
|---|---|---|
| a jukebox song, full (48 notes) | 232 | 12% |
| a music-room loop, four instruments, full (256 hits) | 1,660 | 87% |
| the most a song can hold: plain notes in one part (the jukebox's shape) | about 465 notes | |
| the most a song can hold: room hits over four places (the room's shape) | about 296 hits | |
| **GLOW THREAD**: threads as parts with lengths (6 bytes a note), eight threads | about 297 struck notes over the wall, e.g. eight threads of 37 | |
| **THE LONG ROLL**: four lanes of plain notes | about 458 notes over all lanes | |

What those last two mean. **GLOW THREAD**'s wall fits well: a thread is a loop of a bar or a few, and a flat run is one
note however long, so eight threads rarely come near 297 notes. **THE LONG ROLL** is the one that feels it. A race
song that is a loop (a room loop of up to 1,660 bytes, played round for the race) fits, as the loop flag says. A race
written out from start to end does not get far: a two-minute race at 110 BPM is 55 bars, and 458 notes over four lanes
is about eight notes a bar between them, thin for a lead, a bass and drums. So in THE LONG ROLL a saved song is a loop
the race repeats, or a short race; a long written-out race would come from the songs the firmware ships, or from the
denser event layout or the larger place of section 3. (With the earlier 24 KiB draft a song had 3,816 bytes, about
twice this.) Its proposal (`docs/firmware-proposals/2-the-long-roll.md`) still speaks of three saved songs.

**RAM** (measured): FM-ARCAVE keeps the profile's body (3,816 B) while it runs, to rewrite unknown sections, and a
songs' record and a song being made (3,816 + 1,904 B). A song is played straight from the place, never copied. RAM
went from 63,540 to 73,300 of 98,304 B.

**The image** (measured): 487,620 B before, 498,360 B after, of 581,564.

**A song too big for its slot**: nothing FM-ARCAVE records today can be too big (a full room loop leaves 244 bytes).
A firmware that can make longer songs (THE LONG ROLL's races, GLOW THREAD's busiest walls) checks before it saves and
tells the player TOO LONG FOR A SONG SLOT: n NOTES OVER (new text), saving nothing; it never cuts a song silently.
Choice 10.

## 8. The songs record

The songs are one record of kind 2, slot 0. Little-endian. Time is in **ticks, 96 to a beat** (the music room's clock,
`mi.h` `MI_TICKS_STEP` 24 to a sixteenth), so no firmware has to know another's tempo to place a note.

**The two songs' roles** (Ben, 2026-11-26; every firmware keeps to them):

| entry | name a player sees | what it is | who writes it |
|---|---|---|---|
| 0 | YOUR SONG | a song to listen to: in FM-ARCAVE the jukebox's take, one melody part in the jukebox's voice | FM-ARCAVE's jukebox (KEEP AS A SONG on its record screen); another firmware's place that makes a song to listen to |
| 1 | MUSIC ROOM LOOP | a music room's loop: a part for each instrument that has hits, each hit with the room's own extras (kind 1) so the room's instruments play it as it was | FM-ARCAVE's music room (the pool's KEEP AS A SONG); another firmware only from a music room of its own |

The names are the roles, shown in the player's language; the song head's name field stays empty (zero). A firmware
plays either song as it can: FM-ARCAVE plays the MUSIC ROOM LOOP through its room's instruments, another firmware may
take each part as a lane or a voice for its role. A firmware never puts a song of the other kind into a slot, and asks
before replacing one.

**The body**: up to two song entries, song 1 first, each `[song 1][reserved 1][length 2][the song, length bytes]`:

| offset | size | what |
|---|---|---|
| 0 | 1 | which song: 0 song 1, 1 song 2 (other numbers: not in format 1) |
| 1 | 1 | reserved, 0 |
| 2 | 2 | the song's length, at most 1,904 |
| 4 | n | the song: its head, then each part with its events (below) |

An empty song has no entry; a record with no entries says both are empty. Saving one song rewrites the record with the
other entry copied byte for byte as it was read. A song is always at most 1,904 bytes, even when the other is empty, so
that saving one song can never be refused because of the other.

**Song head** (24 bytes):

| offset | size | what |
|---|---|---|
| 0 | 1 | this head's length (24): fields are added at its end |
| 1 | 1 | how many parts, 1-8 |
| 2 | 12 | a name: kept empty (zero); a song is known by its slot's role (above) |
| 14 | 2 | tempo, BPM × 10 (900 = 90 BPM) |
| 16 | 2 | length in ticks (a loop's length; 0: until its last note) |
| 18 | 1 | beats in a bar (4) |
| 19 | 1 | key: 0 C … 11 B; 255 none |
| 20 | 1 | scale: the room's eight (0 MAJOR PENTA … 7 WHOLE TONE, `RSC_NAME` in `ac_room.h`), more added at the end; 255 none |
| 21 | 1 | where it was made: 1 the jukebox, 2 the music room, 3 the jukebox's ADVANCED recording (reserved 2026-11-30, `MPM_JUKEBOX_ADV`; docs/ADVANCED.md: its head is 40 bytes long), then other firmwares' places, from the list |
| 22 | 1 | bit 0: it loops |
| 23 | 1 | reserved, 0 |

**Part head** (12 bytes + its settings), one per part, each followed by its events:

| offset | size | what |
|---|---|---|
| 0 | 1 | this head's length, settings included |
| 1 | 1 | role: 0 melody, 1 bass, 2 hits (drums), 3 chords, 4 other. THE LONG ROLL makes each part a lane, in order |
| 2 | 2 | instrument: 1 the jukebox's voice, 2 ROOTS, 3 GEODE, 4 RACK, 5 SEAM; 16 and up the loaded instrument with that number (`docs/MACHINES.md`'s list). A firmware without that instrument plays the notes with a voice of its own for the role |
| 4 | 2 | how many events follow |
| 6 | 1 | bytes per event: 4, plus the extras |
| 7 | 1 | the extras' kind: 0 none; 1 the room's hit (2 bytes); 2 a length (2 bytes, ticks); more added at the end |
| 8 | 1 | level 0-15 |
| 9 | 1 | pan 0-15 (8 centre) |
| 10 | 1 | how many bytes of settings follow (byte 12 on) |
| 11 | 1 | event layout: 0 the event below; 1 bars and patterns, the ADVANCED recording's (reserved 2026-11-30, `MPL_BARS`: a **draft, not frozen** until an advanced song exists outside Ben's own FM-1, docs/ADVANCED.md "The format"; no firmware reads or writes it yet). Any other: a later layout; a firmware that does not know it keeps the part, skips it by its count and size, and plays the others |
| 12 | n | the instrument's own settings, for a firmware that has it; any other keeps them and ignores them |

**An event** (4 bytes + extras), in time order:

| offset | size | what |
|---|---|---|
| 0 | 2 | tick from the song's start |
| 2 | 1 | 0-127: a note (MIDI, 60 middle C). 128-255: an unpitched sound, number 0-127 of the instrument's own |
| 3 | 1 | velocity 1-127 |
| 4 | | extras, as the part's head says |

Room-hit extras (kind 1), 2 bytes: bits 0-3 the instrument's sound (`kind`), 4-9 the scale step (`deg`, 0-40), 10-12
the size, 13-15 the quality. With them FM-ARCAVE plays a song back exactly as the room did; without them any firmware
still has the notes.

### Song 1 at the move: the jukebox take

Today: `take_ev[48][2]` (step 0-31 | octave << 5, key 0-26), `take_n`, `take_bpm`, `take_fx[4]` (echo, reverb,
distortion, and since 2026-11-30 the EFFECT's level, since 2026-12-01 SHIMMER's at the dish; before, the chorus; 0-8),
`take_es[48]` (each note's SOUND | its VOLUME's steps below full << 4, 2026-12-01), `take_q[12][4]` (each SOUND's four
QUALITIES, 0-8).
Example: 20 notes at 90 BPM.

| field | value | from |
|---|---|---|
| entry | song 0, length 120 | |
| head length, parts | 24, 1 | |
| name | empty: it is YOUR SONG | |
| tempo | 900 | `take_bpm` 90 × 10 |
| length | 768 | the take's 32 steps (`tk_step`, 0-31) × 24 ticks: two bars, if a step is a sixteenth (the builder checks this against the jukebox's clock) |
| beats in a bar, key, scale | 4, 0 (C), 0 (MAJOR PENTA) | the keys play C major pentatonic (`key_note`) |
| made in, flags | 1 (jukebox), 1 (loops) | |
| part: role, instrument | 0 (melody), 1 (the jukebox's voice) | one part for each SOUND the take's notes are in (2026-11-29: a part added at the dish in another SOUND keeps it); a take all in one SOUND is one part, as before. The effects are the same in each |
| events, bytes each, extras, layout | 20, 4, 0, 0 | |
| level, pan | 12, 8 | |
| settings (4 bytes, 5, 6, 7 or 11) | echo 4, reverb 0, distortion 0, and a fourth that is written 0 (it was the chorus, two more copies of every note, until 2026-11-30, F8 stage 0; a reader that finds it above 0 has a song from before: FM-ARCAVE takes it as the EFFECT CHORUS at that level when the song has no EFFECT, and drops it when it has another); a fifth, the part's SOUND, only when it is not GLASS or there is a sixth: 0 GLASS, 1 BELL, 2 KEYS, 3 PLUCK, 4 TEAR, 5 HOLLOW, 6 CLANG, 7 BUZZ, 8 STRING, 9 PIPE, 10 CHOIR, 11 SWARM (2026-11-28, 8-11 2026-11-29; none, or one past 11: GLASS); a sixth, the song's EFFECT, only when it has one, the same in every part: 1 FLANGE, 2 CHORUS, 3 PHASER, 4 PING-PONG, 5 TAPE, 6 CRUSH, 7 SWEEP, 8 PUMP, 9 VAST, 10 RESONATE, 11 SHIMMER, 12 GRAINS, 13 REPEAT (2026-11-29, 10-13 the same day; none, or one past 13: no EFFECT); a seventh, the EFFECT's level 0-8 (KNOB 4 at the dish; 2026-11-30, F8 stage 0), only when there is an EFFECT and its level is below 8: absent, 8, the EFFECT at full as every song before it; the eighth to eleventh (2026-12-01), the part's SOUND's four QUALITIES 0-8 in KNOB 1-4's order (docs/KNOBS.md has the table), only when one is off its default: absent, each SOUND as it always was (the fifth to seventh are then written too, the sixth 0 for no EFFECT). 12 in the fifth is reserved for the ADVANCED recording's KIT (`MPJ_SOUND_KIT`); FM-ARCAVE's normal songs use 0-11 | `take_fx`, `take_es`, `take_efx` |
| each event: tick | step × 24 | `tk_step` |
| note | `key_note(key) + 12 + 12 × octave` | as the jukebox plays it (`ac_music.h` line 240) |
| velocity | 100 at full; below, the note's VOLUME (2026-12-01, PRESETS at the dish): 25, 30, 36, 42, 50, 59, 71, 84 for VOLUME 0-7 (-12 dB to -1.5 dB); read back to the nearest | `take_es` high four bits |

Song: 24 + 12 + 4 + 20 × 4 = 120 bytes; a full take (48 notes) 232.

**Held notes (2026-11-28).** A key held down at the dish now holds its note, and the take keeps how long: the key
byte's top three bits (`take_ev[k][1]`: key 0-26 | length << 5; `TK_LEN` 0, 1, 2, 3, 4, 6, 8, 16 sixteenths; 0 a note
that rings out by itself, as every note made before). A take with any held note is written with a length on each event
(extras kind 2, `MPX_LENGTH`, 6 bytes an event: the length in ticks, 0 for a note that rings out by itself); a take
without one is written exactly as above. Read back, a length is taken to the nearest the take keeps.

### Song 2 at the move: the music room's loop

Today: `rm.loop[256]` of `rev_t` (tick in the loop, instrument << 4 | sound, scale step, velocity 1-255, size << 4 |
quality), `rm.bars`, `rm.bpm`, `rm.scale`, `rm.root`, and per place the instrument (`rinst_t`) and its mixer row.
Example: 4 bars at 110 BPM, minor pentatonic on A, 90 hits over ROOTS, GEODE, RACK and SEAM.

| field | value | from |
|---|---|---|
| entry | song 1, length 664 | |
| parts | 4: one per place that has hits, in place order | the hits' `ik >> 4` |
| name | empty: it is the MUSIC ROOM LOOP | |
| tempo | 1,100 | `rm.bpm` × 10 |
| length | 1,536 | `rm.bars` × 384 (`TICKS_BAR`) |
| key, scale | 9 (A), 1 (MINOR PENTA) | `rm.root`, `rm.scale` |
| made in, flags | 2 (music room), 1 (loops) | |
| each part: role | ROOTS 2 hits, GEODE 0 melody, RACK 1 bass, SEAM 0 melody (its lead), a loaded instrument 4 other (built: checked against each instrument) | |
| instrument | 2 / 3 / 4 / 5, or a loaded one's number | `place_loaded` |
| bytes each, extras, layout | 6, 1 (room hit), 0; 8 for a part with a held sound (below) | |
| level, pan | `rmx[i].lvl`, `rmx[i].pan` | |
| settings (14 bytes) | the four knob laws `k[4]`, the hit's shape `env[4]`, `oct` + 2, echo, reverb, drive, tone, and the place it stood in (0-3: a missing loaded instrument is played by that place's own) | `ri[i]`, `rmx[i]` |
| each event: tick | `e->t` | already 96 a beat |
| note | the note the room plays for that step (as `rm_note(inst, deg)`: the scale, root and octave); ROOTS' hits are unpitched, 128 + the sound | |
| velocity | `(e->vel + 1) / 2` | 1-255 → 1-127; FM-ARCAVE doubles it back (the lowest bit is lost; not audible) |
| extras | sound, step, size, quality | `ik & 15`, `deg & 63`, `sq >> 4 & 7`, `sq & 7` |
| (8 bytes) length | ticks it is held, 0 for a hit | `TK_LEN[` the hit's length code `] × 24` |

**The sound numbers (2026-11-29, O28).** `ik & 15` is one of the room's sixteen sound kinds (`SK_...` in ac_room.h,
`MIS_...` in mi.h); fifteen of the sixteen numbers are taken, too few for O28's five new sounds. Since O28 the firmware's own instruments give some numbers that are
not theirs a meaning of their own, in their own part only: in MUSHROOM RACK's part 7 is a FLAT cap, 8 a SPRING cap,
10 a TWIN cap (3 is still ROUND, 4 STICKY); in THE GEODE's, 12 is a crystal's last hit before it breaks; in CRYSTAL
SEAM's, 7 is the breath under a break (a crackle until 2026-11-30, then made gentler; the number is the same). Since THE GROUNDS' stage 3 (2026-11-30): in CRYSTAL SEAM's part 3 is a strained
crystal singing (held) and 4 a ringing crystal's kin answering on a string; in ROOTS', 5 is a long root humming (held).
A reader that plays the kinds by number should read them by part. Songs kept
before O28 have none of these, and play on with the new voices.

**Held sounds (2026-11-29, MI_API 3).** A loaded instrument can hold a sound while its key is down; the loop keeps
how long, as a `TK_LEN` code (0 a hit, as every hit before; 1-7: 1, 2, 3, 4, 6, 8, 16 sixteenths) in three bits of
`rev_t` no one used (`sq`'s bits 3 and 7, `deg`'s bit 6: `RV_LEN` in ac_room.h), so saves and loops from before read as
hits. In the song, a part with any held hit has 8 bytes an event: the six above, then the length in ticks (0: a hit).
A reader that knows only 6 steps over the other two and hears every hit as a hit; FM-ARCAVE holds each that long.

Song: 24 + 4 × (12 + 13) + 90 × 6 = 664 bytes. A full loop (256 hits): 1,660, so the songs record at the move is at
most 4 + 232 + 4 + 1,660 = 1,900 bytes of 3,816.

**A song in THE LONG ROLL**: each part is a lane, in order; the lane's instrument is the part's (or a voice for its
role); the notes are where the road lights. **In GLOW THREAD**: a thread can be written as a part with length extras
(kind 2), since a flat line is a held note there.

*Turned down:* a record per song (a third live record would leave no free sector); one pool of 3,808 bytes for both
songs (one long song could stop the player saving the other, which is hard to explain); storing a jukebox take and a
room loop as they are, each in its own layout (another firmware would need both games' code to hear them); MIDI files
(no instruments of ours, no loop, larger, and a parser in every firmware); time in milliseconds (a song could not
change tempo).

## 9. What a second firmware must include

**Files**, from this repo, used as they are:

- `firmware/src/mystic_profile.h` (built): the format (heads, sections, the songs' record), the lasting numbers, and
  the functions: `mp_scan` (each sector's state, the live records, a newer format, a damaged one that may have been
  newer), `mp_body` / `mp_blen` (a live record's body, read in place), `mp_put` (a record by the sector rule, magic
  last), `mp_sec`, `mp_set`, `mp_purse` / `mp_purse_set`, `mp_owned` / `mp_own_set` (bits only set), `mp_worn` /
  `mp_worn_set` (each keeping what it does not know), `mp_body_ok`, `mp_body_mine` (anything it must understand and
  does not), `mp_new` (a new profile), `mp_song` / `mp_song_set` (one song in, the other kept) / `mp_song_ok`,
  `mp_rescue`. A firmware defines `MP_WRITER` (its number) and `MP_WRITER_VER`, and three things of the platform:
  `prof_at`, `prof_erase`, `prof_write` (as `lang_at` / `lang_erase` / `lang_write` are for the language place). It
  draws and plays nothing; `ac_profrec.h` is FM-ARCAVE's own use of it, a worked example.
- Rock's drawing (**not done in this build**): it is still `ac_deco.h` (`deco_rock`, `deco_body`, `deco_hat`,
  `deco_face`, `deco_trail`, the jumps), drawn with this repo's `gfx` calls. A firmware built from this repo can include
  it as it is; splitting it into a `rock_draw.h` of its own, or writing each item down exactly enough to redraw, is left
  for when the second firmware is begun.
- The rule for its own flash: nothing of its own from 0xDD000 to 0xDFFFF, ever; a bank of its own ends at 0xDD000.

**In what order**:

1. **At the start**, before anything is drawn: `mp_read`. For each of the three sectors: magic, head, CRC. Choose the
   live profile and the live songs record; note damaged sectors and any newer-format or unknown-kind record.
2. **Check what it can use**: format known? any "must understand" section unknown? If either, guest rock, write nothing
   (section 2). Otherwise take what it knows into its own state and **keep the whole body** in RAM as it was read.
3. **The language**: PREFS's language number; if its own pack for that language is present, use it, else English and
   its languages card (section 10).
4. **While playing**: change only its copy. Note that the profile changed.
5. **To write** (only when it changed, only when nothing sounds): rebuild the body in the order read, its known sections
   with new contents and any unknown tail kept, unknown sections copied as they are, new sections at the end; then the
   sector rule (section 5). Then, for FM-ARCAVE only, its own save with the mirror and stamp.
6. **Songs**: read when played; written only when the player keeps a song into the slot of its role (asked first if it holds one), the
   other song copied as it was read.

**What it must never do**: write anything in the place while a newer-format record is there; choose a live sector,
whatever its kind, even one it does not know; add a third kind of record; erase a sector of the place other than by the
sector rule (section 5) or the rescue; copy a backup's sectors in as they are (section 5, putting a rock back); clear
an owned bit; drop an unknown section, field, currency, extras, part or song; write a song over 1,904 bytes; write past
byte 0xEFF of a sector.

**The browser game and the apps** keep the place too (three sectors in the page's storage, as the save is today), so a
rock moves between the browser and an FM-1 with the same bytes.

## 10. Languages

**The profile carries the language** (PREFS, the lasting number from LANGUAGES.md: 0 English, 1 Deutsch, 2 Dansk,
3 Français, 4 Español, 5 Türkçe, 6 Nederlands, then 7 and on, never reused). The language is the player's, not the
firmware's: when they install GLOW THREAD it should start in their language at once if it has that pack, and show its
languages card if not. FM-ARCAVE keeps writing the number into its own save's old byte too, for older versions. If the
two differ, the profile wins (choice 2). Text size is the same kind of thing (choice 3).

**A pack is one firmware's.** Its texts are numbered by that firmware's own list (`ac_text.h`'s `T_` order), so
FM-ARCAVE's German pack means nothing to GLOW THREAD. The language place (blobs 0-5) survives an install, but the next
firmware must send its own pack there. **Finding for F5:** the pack's head (LANGUAGES.md, section 1) has no field
saying which firmware it was made for, so another Mystic Arcave firmware's pack left in the place would be read by
FM-ARCAVE as its own (format 1, a language number it knows) and show the wrong texts. Before a second firmware writes
packs, give the pack a firmware number (two of the ten zero bytes at offset 54 would do, zero meaning FM-ARCAVE). Not
changed here: LANGUAGES.md and `ac_lang.h` are F5's.

**Item names** (choice 6, built as recommended): each name is found in the pack by its English (`TRE(it->name)` in
`ac_shop.h` and for the Hat's line in `ac_cave.h`); `tools/gen_lang.py` puts the 65 names of `PF_ITEMS` into the `.po`
files as `msgctxt "item: TOP HAT"` (a name on two shelves, GOLD or NOTES, once); a pack without one shows the English.
The image grew by a few bytes, each pack by about 1 KB. The list of items stays in `ac_prof.h` for now; when a second
firmware is built it moves into `mystic_profile.h`, so every firmware's tool makes the same keys. The rock's name and
song names are names: never translated.

**New texts** (built): 13, at the end of the `T_` list in `ac_text.h` (`T_PR_PUTBACK`, `T_PR_FROMSAVE`, `T_PR_NEWER`,
`T_PR_OTHER`, `T_KS_TITLE` ... `T_KS_HINT`), then `gen_lang.py --update`. **The translations of these 13 texts and of
the 65 item names into the six languages are mine** (the F3 session's, 2026-11-26), written because the round's prompt
asked for them; no native speaker has read them. The music room's own words (its menu's new line KEEP AS A SONG) are
English, as everything in the room is.

## What the build touched

- new: `firmware/src/mystic_profile.h`, `firmware/src/arcave/ac_profrec.h`, `tests/profile_test.c`,
  `tests/profile_format.sh`, `tests/profile_test.mjs`, `tests/scripts/keepsong.txt`.
- changed: `platform.c` (`prof_at` / `prof_erase` / `prof_write` at 0xDD000, a static check that the place is after the
  bank and inside the guard), `fm_arcave.c` (`PROF_LEN`, a static check that the bank ends before the place),
  `tests/host.c` and `web/emu/web_host.c` (the place in RAM; the browser build's exports `web_prof*`, `web_piece`), 
  `arcave.c` (`pr_boot` at the start, `pr_save` in the save, `pr_wipe`, `pr_keep` for a page's save, MY SONG in the
  jukebox's ALGORITHM), `ac_prof.h` (declarations), `ac_music.h` (`MUS_SONG`), `ac_juke.h` (SAVE on the song screen:
  KEEP AS A SONG), `ac_hall.h` (the pool's menu: KEEP AS A SONG), `ac_shop.h` (the card's line; item names by `TRE`),
  `ac_cave.h` (the Hat says the item's name as the pack has it), `ac_remote.h` (protocol 5), `ac_text.h` (13 texts),
  `tools/gen_lang.py` (item names into the `.po` files), the six `.po` files, `web/emu/saves.js`, `index.html`,
  `worklet.js`, `web/site/save/index.html`, `tests/run_arcave_tests.sh`, `tests/scripts/keys.txt` (one more ALGORITHM
  step: MY SONG 1 now comes after the six tunes).
- not changed: the bank, `ac_slots.h`, the MACHINES page, `store.h`.

## Not settled from the code

- **The stock FM-1 firmware**: whether installing it erases or reformats 0x97000-0xDFFFF (its store, which holds the
  place) or 0xFC000-0xFEFFF. Its code is not here. If it does, the profile is lost by going to the stock firmware and
  back, as every save is today; the SAVES page's backups are the answer. Worth one test on Ben's FM-1 *after* a backup.
- **0x93000-0x96FFF and 0xE5000-0xE6FFF**: not known to be free; not used.
- **Other Dinghy-family firmwares** Ben might install (JIANT, OberVave): upstream Dinghy 0.4 cannot reach the place,
  but a fork can widen its guard as this game did. Not checkable from here.
- **RAM and pool headroom** for the 3.8 KB body copy, and the image cost: estimated, not measured (no build in this half).
- **Two erases in one quiet moment** (the game's save and the profile's, about 100 ms without sound): fine on paper,
  not timed on an FM-1.

## Choices for Ben

Each with my recommendation first, except the first, which is decided.

**How each is built (2026-11-26).** Choices 2-14 are still Ben's; the build follows each recommendation, and each sits in
one place that is easy to change:

| choice | built | where to change it |
|---|---|---|
| 2 the language with the rock | yes | `PR_LANG_WITH_ROCK` at the top of `ac_profrec.h` |
| 3 the text size with the rock | yes | `PR_TSIZE_WITH_ROCK` |
| 4 crystals a currency | yes, and crystals won later are added | `PR_CRYSTALS` |
| 5 the songs at the move | yes | `PR_MOVE_SONGS` |
| 6 item names translated | yes: 65 names, my translations | `TRE(it->name)` in `ac_shop.h` and `ac_cave.h`; `gen_lang.py` `keyed_source` |
| 7 things from other games on the card | yes, `+10 THINGS FROM OTHER GAMES` | `PR_SHOW_OTHER`; the line in `ac_shop.h` `card_draw` |
| 8 a newer game's rock | a guest, said at the start | `PR_GUEST` |
| 9 a game backup leaves the rock | yes (its language and text size still come with it) | `pr_keep` in `ac_profrec.h` (the id and the time played) |
| 10 a song too long | refused (answer 2 to the page, which says so) | `pr_piece`; FM-ARCAVE itself cannot make one |
| 11 song names | **Ben's decision (F3b):** JUKEBOX SONG and MUSIC ROOM SONG, the slots' roles; no renaming | `T_SONG_JUKE`, `T_SONG_ROOM`; `ps_name` |
| 12 where songs are kept and played | yes, with Ben's F3b: SAVE on the jukebox's song screen keeps YOUR SONG, the pool's menu the MUSIC ROOM LOOP (asked only before replacing); the jukebox lists each after its six tunes once kept; the MUSIC ROOM LOOP through the room's instruments | `ks_`, `ps_`, `pz_` in `ac_profrec.h`; `juke_change` in `arcave.c` |
| 13 the story not kept across firmwares | as written, and **Ben's decision (F3b):** the install page offers BACK UP MY FM-1 FIRST (the save and the rock) | `web/install/index.html`; `backupAll` in `web/emu/saves.js` |
| 14 what stays in FM-ARCAVE's save | as written | `pr_save` in `ac_profrec.h` |

MY SONG: YOUR SONG plays in the jukebox's voice; the MUSIC ROOM LOOP through the room's own instruments (F3b,
above); a song another firmware made plays each part in a voice of the jukebox's own for its role.

1. **Where the profile lives. Ben's decision, 2026-11-26:** the 12 KiB already free, 0xDD000-0xDFFFF, with **two
   songs**, and the bank as it is. His words: "I'm not eager to cut down the size reserved for instruments. I'd be more
   ok with having only 2 song which belong with the profile", then "Profile docs rewritten for 12 KiB and two songs."
   This is the one choice that cannot be changed later without a new format; section 3 says how the place could grow
   downward if more songs are ever wanted.
2. **The language goes with the rock** to every firmware. *Recommended: yes.*
3. **The text size (BIG SCREEN's text) goes with the rock** too. *Recommended: yes*, it is about the player's eyes.
4. **Crystals become a second currency**, counted in the purse (all crystals won so far, at the move), so other firmwares
   can show and later spend them; CRYSTAL ROAD's medals stay as they are. *Recommended: yes.* Or: crystals stay scores.
5. **At the move, the jukebox song becomes song 1 and the music room's loop song 2** (only if they have notes), so they
   survive a trip to another firmware. *Recommended: yes.* Or: both songs start empty.
6. **Item names are translated** like other texts. *Recommended: yes* (no image cost, about 1 KB a pack). Or: they stay
   English, as names.
7. **Things from other firmwares** (items or currencies FM-ARCAVE does not know): *recommended:* one line on the profile
   card, `+3 THINGS FROM OTHER GAMES`. Or: not shown at all.
8. **A rock saved by a newer game** (a newer format): *recommended:* play with a guest rock that is never saved, and
   say at the start that this version must be updated to play as your rock. Or: refuse to start until updated.
9. **Putting back an old game backup does not change the rock** on an FM-1 that has one; the rock has its own backup and
   put-back on the SAVES page. *Recommended: yes.* Or: a game backup also puts back the rock it holds.
   The rock's put-back (section 5) replaces the rock with the backup's and lets the player tick which of the backup's
   two songs replace the ones on the FM-1; the other stays.
10. **A song too long for a slot** (only possible from future firmwares, THE LONG ROLL most of all): *recommended:* say
    how far over and save nothing. Or: offer to keep the first bars that fit.
11. **Song names. Ben's decision, 2026-11-26:** "Perhaps they should be JUKEBOX SONG and MUSIC ROOM SONG." The two
    slots have those roles and names; no renaming. (My recommendation had been SONG 1 and SONG 2, renamed by the player.)
12. **Where songs are saved and played in FM-ARCAVE** (built in the second half): *recommended:* the jukebox's record
    screen and the music room each get KEEP AS A SONG (choose 1 or 2; asked before replacing one), and the jukebox
    plays the two as tracks of their own, MY SONG 1 and MY SONG 2, beside its six. Or: a SONGS page in the settings.
    **Built, with Ben's F3b decisions:** no "1 or 2" question (each place keeps the song of its role), the MUSIC ROOM
    SONG in the jukebox's list only once one is kept, played through the room's instruments.
13. **FM-ARCAVE's story is not kept across another firmware** (only the profile is): installing GLOW THREAD and coming
    back starts FM-ARCAVE's story again with the same rock. *Recommended:* accept it, and have the install page offer to
    back up the game first. Or: give each firmware's own save a sector of its own (needs more flash than is free).
    **Ben's decision, 2026-11-26:** "go with the install page's backup offer" (built in F3b).
14. **What stays in FM-ARCAVE's save and not the rock**: the Hat's lines, the machines' first-visit marks, Bluetooth on or
    off. *Recommended* as written (section 6). Or: Bluetooth's setting follows the rock too.

## Settled during the build

The review's points 6-10, which do not change the format's shape, with my view on each and where they stand under the
12 KiB layout (none of them changed with it). Where I agreed and the fix is part of the format, it is already written
above.

- **6. The mirror merge dropped tickets** earned or spent under 0.29. Agreed and written into section 6: the stamp keeps
  tickets and `won` as they were (3 bytes each in `rsv`), and the merge applies the difference. 3 bytes cap at
  16,777,215 tickets; above that the merge takes the profile's count (no machine pays more than 99 a round).
- **7. The head could not grow**: the CRC covered fixed bytes 4-19. Agreed, and because it is the format, fixed now
  rather than in the build: the CRC stays at 20-23 and covers bytes 4-19, any head bytes from 24 to the head's length,
  and the body (the record table).
- **8. The profile id had no named source of randomness.** Agreed. The game's own random numbers start from a fixed seed
  (`ac_rng_s`, `ac_base.h`), so they will not do. Use what `bt_addr_make` in `bt.c` already uses for the Bluetooth
  address: the CPU's tick counter, the battery's ADC reading and the milliseconds since power-on, taken at the moment
  the profile is first made (after a key press, so the time varies), mixed the same way. The browser and apps use
  `crypto.getRandomValues`. The account server refuses an id already bound to another account and never treats an id
  as proof of anything (ACCOUNT.md). *Built:* `pr_new_id` in `ac_profrec.h` mixes the moments of the player's keys and knobs
  (stirred in every frame), the milliseconds, the battery's reading, the game's random state and, on the FM-1, the CPU's
  tick counter; the browser page stirs the game's random state with `crypto.getRandomValues` as it starts it. The id is
  made at the first save, a second and a half after the start at the earliest.
- **9 and 10** are about the account: written into ACCOUNT.md's design ("Settled during the build" there says where).
