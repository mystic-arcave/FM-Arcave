# Mystic machines and instruments: the slots, and writing one

The Arcave has three ledges with a machine on each. Each ledge has a **slot**: 40 KiB of the FM-1's data flash for
one machine that is *loaded*, not built in. Since 0.31 the three machines of a new install (CRYSTAL ROAD, JUICE WORKS,
NIGHT BLOOM) are loaded machines too: the INSTALL page sends them into the slots after the firmware, and a new
install shows them as ever (the browser's game and the host build still carry them). The site's [MACHINES page](https://mystic-arcave.github.io/FM-Arcave/machines/)
chooses what stands on each ledge and sends loaded machines to an FM-1, the way presets go into a synth. Nothing in
the game itself chooses machines, and a loaded machine costs the firmware image nothing.

The music room is the same. It has four places; the firmware carries an instrument for each (ROOTS, THE GEODE, MUSHROOM
RACK, CRYSTAL SEAM), and each place has a slot of 40 KiB for one **loaded instrument** that stands there instead when
the page says so. THE SPRING is the first.

> **Where this stands.** Everything here runs in the tests and in the browser build, where every loadable machine and
> instrument is also built in. On an FM-1 what is loaded runs from its flash; that path is built with the FM-1's own toolchain and
> follows what Umbra Live's plate bank does on the same hardware, but it has **not yet been tried on an FM-1**.

## For players

- **MACHINES page, MY FM-1** (USB or Bluetooth): the FM-1 shows its browser screen while the page reads its ledges.
  Pick a machine for a ledge. One of the firmware's own is there at once; a loaded one is sent into that ledge's slot
  (a few seconds by USB), checked by the FM-1 byte for byte, and stands there from then on. DONE lets the FM-1 go: it
  starts again with its ledges as you left them.
- **THE BROWSER'S GAME** has ledges of its own, kept in the browser.
- If a loaded machine is damaged, made for a newer FM-ARCAVE, or its slot is emptied, the ledge shows the firmware's
  own machine again, if the firmware carries it. A firmware that carries none (the FM-1's, once CRYSTAL ROAD, JUICE
  WORKS and NIGHT BLOOM are loaded machines too) shows an **empty cabinet** there instead: dark, its sign off, a slow `?` on its screen, and up
  close `PLAY: HOW TO GET A MACHINE`. It cannot be entered: PLAY opens its card (`EMPTY CABINET`, the site's address and
  how to load a machine, by USB or Bluetooth; PLAY or HOME closes it). Since 0.33.2 (before: a banner). Since 0.33.3 the
  card is in the settings' text size (the Hat's, `dlg_scale`), in pages (PLAY: MORE, dots for the pages), the site's
  address in its own colour on its own two lines, size 2 at most so it never takes more than two.
- **NIGHT BLOOM built in (since 0.33.3).** The FM-1's image carries NIGHT BLOOM again (`MACH_BUILTIN` 4 under
  `MM_XIP`, `firmware/machines/bloom.c` compiled in, about 13 KB), so an install with no machines, as from the Firmware
  Hub, has one to play on ledge 3. A NIGHT BLOOM loaded into the slot is played instead. CRYSTAL ROAD and JUICE WORKS
  stay loaded machines only.
- **No install lock (since 0.33.2).** An FM-1 that starts with no working machine on any of its three ledges (and none
  built in), as after an install from the Firmware Hub, which writes only the firmware, goes to the title as ever and
  plays: course, cave, jukebox, music room, UNDERSONG; its ledges are empty cabinets until machines are loaded. (0.31 to
  0.33.1 showed `FINISHING THE INSTALL` instead, until a machine came or HOME and REC were held five seconds; Ben,
  2026-12-18: too much friction for a player who installs from the Hub.) If the FM-1 ever restarts while inside a loaded machine, loaded
  machines rest until it has been switched off and on, so a machine that hangs cannot keep the FM-1 from starting.
- **The INSTALL page** puts the machines in as its second step, on the same bar as the firmware: the firmware
  written, the restart, the language pack if one was chosen, then each machine sent and checked (`MACHINE 2 OF 3:
  JUICE WORKS`). It says `DO NOT UNPLUG UNTIL THIS PAGE SAYS DONE` throughout, and DONE comes only after the last
  machine's check. A fresh FM-1 gets SLING BELLS (since 0.33; CRYSTAL ROAD before), JUICE WORKS and NIGHT BLOOM
  on ledges 1-3 with no question. An FM-1
  that already runs FM-ARCAVE is asked first: `YOUR FM-1 HAS FM-ARCAVE. CHANGE ITS MYSTIC MACHINES OR INSTRUMENTS?`
  KEEP THEM leaves every ledge and place as it is, except that a ledge that showed one of the three gets that machine
  loaded into its slot (the new firmware no longer carries it); CHOOSE opens a picker for the three ledges and the
  four places, starting from what the FM-1 holds. A machine that does not go in is sent again once by itself, then
  the page offers TRY AGAIN or LEAVE IT OUT. THE MACHINES ALONE (on the same page) sends the machines without the
  firmware, by USB or by Bluetooth, to an FM-1 whose ledges are empty. The rule the page follows is
  `web/lib/install_flow.js` (`plan`): a ledge without a working machine gets the machine its save puts there.
- A loaded machine has the same frame as the others: a start card, PLAY, the score and hearts, tickets after a game,
  REC to leave. HOME shows the machine's own words on how it is played. Its best score is kept in your save; which
  machine stands where is in the save too, the loaded machines themselves are not ([SAVES](https://mystic-arcave.github.io/FM-Arcave/save/)).
- **The music room** is on the same page, under the ledges: pick an instrument for a place. A loaded instrument is an
  instrument like the others: the same knobs and buttons, EDIT, the loop, the mixer; HOME held in it brings the Hat (since
  2026-12-03 the firmware no longer plays an instrument's own lesson or topics: `mi.h` still carries them, unused). The firmware's instrument of that place and the loaded one each keep their own
  layout and settings in the save, so swapping back and forth loses neither; only that place's part of the loop is
  wiped, because it is made of the other one's sounds.
- **Playing together** needs the same instruments in the same places on every FM-1, since each plays the whole room
  itself. An FM-1 that comes into a room where a friend with other instruments already is gets the line OTHER
  INSTRUMENTS and has its own room until that friend leaves; friends with the same loaded instruments share a room
  as ever.

## How it is built

| Part | Where |
| --- | --- |
| What a loaded machine is, and everything it may use | `firmware/src/arcave/mm.h` |
| What a loaded instrument is, and everything it may use | `firmware/src/arcave/mi.h` |
| The ledges' slots and the room's places', the bank, the checks, the page's commands | `firmware/src/arcave/ac_slots.h` |
| A loaded machine being played (the firmware's functions as it gets them) | `firmware/src/arcave/ac_mmrun.h` |
| A loaded instrument in a place of the room | `firmware/src/arcave/ac_mirun.h`; which stands where, and both kept in the save: `room_kit`, `room_unpack` in `ac_hall.h`; friends with other instruments: `rn_kit` in `ac_roomnet.h` |
| The bank in flash, run in place; the mark that makes loaded machines rest | `firmware/src/platform.c` (`bank_*`), `firmware/hal/fm1_guard.h` |
| The machines | `firmware/machines/*.c` (GLOW CAPS: `glowcaps.c`) |
| The instruments | `firmware/instruments/*.c` (THE SPRING: `spring.c`; THE DRUM MILL: `mill.c`; THE CASCADE: `cascade.c`; MOTH LANTERN: `moths.c`) |
| Their files and the catalogue | `tools/mm_build.py` -> `build/machines/` |
| The page's side | `web/emu/machines.js`, `web/site/machines/index.html` |
| Tests | `tests/install_flow_test.mjs` and `tests/install_page_test.mjs` (the INSTALL page's machine step and the MACHINES page), `tests/mm3_test.sh` (`MM_API` 3: LESSON TEST's lesson, a 0.30 save's bests, no install lock, an empty cabinet's card; `MM3=1`, `TID=n`, `NOBUILT=1`, `MODAT=ms`, `SAVEIN=file` in `tests/run_arcave.sh`), `tests/machines_test.mjs`, `tests/room_test.mjs` (its last part), `tests/scripts/glowcaps.txt` (`MOD=1 tests/run_arcave.sh glowcaps 4 3`), `tests/glow_test.sh` (GLOW CAPS' game: `GCPLAY=1` lets it hold its own caps, `GCMODE=n` sets its mode), `tests/scripts/spring.txt` (`INS=2 tests/run_arcave.sh spring 4 11`), `tests/scripts/mill.txt` (`INS=2 INSID=23 tests/run_arcave.sh mill 4 11`: `INSID` stands another instrument of `MI_TWINS` in the place by its number; the mill's host build then writes `RH MILL` lines to the log, which `tests/mill_check.py` checks), `tests/scripts/cascade.txt` and `cascadelesson.txt` (`INS=2 INSID=24 tests/run_arcave.sh cascade 4 11`: THE CASCADE's host build writes `DR` lines, which `tests/cascade_check.py` holds to the approved preview's trace, `tests/cascade_film.ref`), `tests/scripts/moths.txt` (`INS=2 INSID=25 tests/run_arcave.sh moths 4 11`, `RH MOTH` lines, `tests/moths_check.py`; also `mothlesson`, `mothswell` with `tests/moths_swell.py`, `mothlevel` with `tests/moths_level.py`) |

**The bank** is 280 KiB of the FM-1's data area from flash `0x97000`: seven slots of `0xA000`, the ledges' three and
then the room's four places', ending at `0xDD000` (the first 128 KiB are the platform's slot area, the rest lies
beyond it in the same data area, which FM-ARCAVE uses for nothing else). The CPU sees it at `0x02093000` through the
plain XIP window. The firmware erases and writes it by the sector and runs what is loaded where it lies; the
instruction-fetch guard is widened to the bank's end (`FM1_CODE_BANK_END`). Every call into loaded code is marked, so
an FM-1 that restarts inside it runs nothing loaded until it has been switched off and on.

**A machine file** (`.mmach`; an instrument's is `.minst`, the same in every way but its first word) is the machine as slot 0 holds it, followed by the list of places in it that hold an
address. The tool finds them by linking the machine twice, two slots apart: every 32-bit value that moved by exactly
that distance and points into the machine is one (at any halfword: pi32v2 loads a constant with a 48-bit instruction).
The page adds the slot's distance to each and writes the machine's size and CRC-32 into its header before sending.

**Before a machine is run** the firmware checks its first word, its length, the CRC-32 of all of it, the API it was
built for, the RAM it asks for, and that every address in its header lies inside its own slot (which also refuses a
machine that was not moved to that slot).

**The link** is PLAY WITH MY FM-1's (`ac_remote.h`, protocol 3), control changes on MIDI channel 16:

| | | |
| --- | --- | --- |
| to the FM-1 | CC 60 k | what the next save-shaped transfer is: 0 a save, 1 + bank slot a piece of what is being loaded into that slot (the ledges' slots 0..2, the places' 3..6) |
| | CC 61 v | 0: tell the bank's state. 16 + slot: empty the slot, a machine is coming. 32 + slot: that was all, check it. 48 + 4 x slot + w: the ledge shows the firmware's machine w (0..2), or (3) its loaded one. 64 + slot: empty the slot. For a place of the room: 80 + place an instrument is coming, 84 + place that was all, 88 + place empty its slot, 96 + 2 x place + w the firmware's own instrument (0) or the loaded one (1) |
| from it | CC 62 r | the answer: 0 done, 1 not now, 2 damaged, 3 the flash would not, 4 whole but not for this firmware |
| | CC 63 1 | the next save-shaped transfer from the FM-1 is the bank's state (`mb_info`) |

The bank's state's byte 10 (`MM_API` 3; always 0 before, so an older page reads nothing new and an older firmware
says 0): 8 + the three machines the firmware carries itself (bit 0 CRYSTAL ROAD, bit 1 JUICE WORKS, bit 2 NIGHT
BLOOM), + 16 when no ledge holds a working machine, + 32 while FINISHING THE INSTALL was on the screen (0.31-0.33.1; never since 0.33.2). `web/emu/machines.js`
reads it as `builtin`, `noMachine`, `locked` (0 read as all three carried, nothing locked).

A machine goes over in pieces of 1 KiB, each answered (CC 79) before the next.

## Versions

Ben, 2026-11-27: "Machines and instruments going forward should have version numbers." Every machine and instrument
has one, in its header (`ver`, beside its number). The rule, for both (also in `mm.h` and `mi.h`):

- A whole number that only goes up. 1 is the first: THE SPRING is version 2 (2026-12-14: a softer pebble); GLOW CAPS is version 3 (2 on 2026-11-27:
  it draws its sides in the browser's wide BIG SCREEN; 3 on 2026-12-01: another game, the holding one, for `MM_API` 2,
  so it needs an FM-ARCAVE with held notes: [MACHINE-MUSIC.md](MACHINE-MUSIC.md), "GLOW CAPS").
- A new number for any change a player could see, hear or keep: its game, its picture, its sound, its words, what it
  keeps in the save, an instrument's kinds, knobs' ranges or layouts. The same number always means the same bytes:
  the MACHINES page tells a slot's file from the catalogue's by number and version.
- 0 is a file from before the rule. It loads and runs as ever; the game and the page show NO VERSION.
- The version never decides whether a file runs: only its API does (MM_API, MI_API). What a newer version keeps in
  the save must still read what an older one kept, since the save keeps it by the machine's number.

Where it shows: on a loaded machine's start card under its name, under a loaded instrument's box in the music room,
and on the MACHINES page (each slot: VERSION n or NO VERSION; each entry of the catalogue its version; a slot holding
an older version of a listed one is offered UPDATE: VERSION n TO m). The firmware's own six carry no number: they are
the firmware's version.

## Writing a machine

Start from `firmware/machines/glowcaps.c`. A machine is one C file:

```c
#include "../src/arcave/mm.h"
typedef struct { ... } my_t;                      /* all of its RAM */
static void my_start(void *st, mm_ctx_t *c, const mm_api_t *a) { ... }   /* a game begins; st is all zero */
static void my_tick(void *st, mm_ctx_t *c, const mm_api_t *a)  { ... }   /* a frame of the game */
static void my_draw(void *st, mm_ctx_t *c, const mm_api_t *a)  { ... }   /* its picture, under the cards too */
MM_MACHINE(mine) = { MM_MAGIC, MM_API, sizeof(my_t), 17, 1, 0, 0,   /* its number (16 is GLOW CAPS), its version */
    2, 5, 40, MMF_SIDES,                         /* its colour (0..4), hearts at the start, a ticket per 40 points; it draws its sides (or 0) */
    "MY MACHINE", MY_HELP, MY_SIGN, my_start, my_tick, my_draw };
```

The rules, all of them checked by the build or by the firmware:

- **No variables of its own.** No `static` or global that is not `const`: its RAM is `st`, as many bytes as the header
  says (up to 4096), zero when its ledge is walked up to and when a game starts. Tables and texts are `static const`.
- **Nothing of the firmware's by name.** Everything comes through `a` (drawing, sound, numbers, `a->over()` when the
  game is lost) and `c` (the clocks, keys, knobs and buttons, the score and lives, the lights it wants). `mm.h` lists
  them all. No C library, no floating point, no 64-bit division.
- **The firmware owns** HOME, PLAY, REC and GLO, the cards, the score and hearts on the screen, the tickets.
- **On the beat.** `c->beat_q8` is the jukebox's clock, 256 a beat; it stands still while the game is held.
- **Help in seven languages**, `help[0]` English; a language left 0 shows the English.
- **A sign**, sixteen rows of sixteen dots, for its cabinet in the cave.
- **Its sides, if it wants them** (`MM_REV` 2). The browser's BIG SCREEN can be wider than the FM-1 (docs/WIDE.md):
  a machine whose header's flags say `MMF_SIDES` is told how far, `c->mx` (0..160; 0 on an FM-1), and may draw from
  `MM_VX0(c)` to `MM_VX1(c) - 1`. Continue its own background there (a sky, a wall, a floor); play stays in the 240
  columns, and those 240 must come out the same whatever `c->mx` is (the suite's wide check plays every script both
  ways). A thing placed for the sides is placed over the widest side, 160, so it does not move when the window does
  (GLOW CAPS' side spores). A machine without the flag (every one built before) is told 0, is kept to the 240 columns,
  and its sides are plain, in its background colour.

Then:

1. Add it to `MM_TWINS` in `ac_slots.h` (so the browser game and the tests have it) and to `MACHINES` in
   `tools/mm_build.py` (the catalogue: its number, name, version, a line about it and, if it needs less than the
   newest `MM_API`, the API it is built for).
2. Play it on this computer: `MOD=1 tests/run_arcave.sh NAME 4 3` with a script in `tests/scripts/`, or in the browser
   build (`web/emu/build.sh`, then the MACHINES page's THE BROWSER'S GAME).
3. `python3 tools/mm_build.py` makes `build/machines/NAME.mmach` and the catalogue (it needs the FM-1 toolchain for a
   file an FM-1 takes; without it the file is for the browser game only). It refuses a machine that has variables of
   its own, calls something outside itself, or holds an address the page could not move.

**The API only grows.** A machine built for `MM_API` n runs on every firmware whose `MM_API` is n or more: new
functions go at the end of `mm_api_t`, new facts at the end of `mm_ctx_t`, nothing is moved or removed.

**`MM_API` 2** (2026-12-01, [MACHINE-MUSIC.md](MACHINE-MUSIC.md)) adds held notes (`a->hold`, `a->let`, `a->let_in`,
`a->holding`, with `a->tone`, `a->move` and the waves `MM_FM` to `MM_SWARM`), the jukebox's tune watched
(`a->tune_env`, `a->tune_note`, `a->tune_height`, `a->tune_stamp`, `a->tune_pos`, `a->beat`) and touched (`a->nudge`,
`a->nudge_level`), and three difficulties (`MMF_MODES` in the header's flags, `c->mode`). A machine that uses any of
them says 2 and runs only on a firmware with `MM_API` 2 or more: an older FM-ARCAVE answers 4 ("whole but not for
this firmware") and the MACHINES page says beforehand that the machine "needs a newer FM-ARCAVE". A machine's source
writes `MM_API` in its header, which is the newest; one that needs less is given its API in the catalogue
(`tools/mm_build.py`) and is compiled with that number, so its file does not change when the API grows (GLOW CAPS
version 2 was built for `MM_API` 1 so; version 3 holds notes and says 2: an FM-1 with version 2 on a ledge keeps it and
it runs as ever, and the MACHINES page offers UPDATE: VERSION 2 TO 3 once its FM-ARCAVE has `MM_API` 2). Whatever a machine holds, the firmware lets go when
its game ends, is held or is left.

**`MM_REV`, the header's own revision**, goes up for something new a machine may use that every firmware already
answers rightly, so no new `MM_API` is needed and the machine still runs on every FM-1 out there. `MM_REV` 2
(2026-11-27): `c->mx` and `MMF_SIDES` took the two bytes that were spare and always 0 (`mm_ctx_t`'s after `tsize`,
`mm_head_t`'s after `per_ticket`); an older firmware says 0 sides, which is right for an FM-1. `MM_API` stayed 1 then
(raising it would have had every FM-1 with 0.29 refuse new machines, and changed the FM-1's image). `MM_REV` is never in a file;
a machine's source may test it (`#if MM_REV >= 2`).

`MM_REV` 4 (2026-12-04): `MMF_SONG`, for a machine that plays a song of the jukebox as CRYSTAL ROAD does
(SERPENTINE, `firmware/machines/serpentine.c`). The firmware then treats it as it treats CRYSTAL ROAD: it comes up with
the jukebox on, at its slowest song; on its cards SELECT, PRESETS and ALGORITHM turn the song, slowest first, with no
NOW PLAYING banner (the card names the song); in its game the three knobs are the machine's own. A firmware from before
(0.31) does not read the bit: ALGORITHM alone turns the jukebox, its own way, in a game too. A machine that uses the
knob in its game must then put its song back itself (`MMW_TUNE`, `MMW_TUNE_SET`), as SERPENTINE does, and so runs on
both (`tests/serp_test.sh`, `NOSONG=1`).

`MM_REV` 4 also gives a loaded machine two more things, both of which an older firmware simply does not do:

- **Its own cabinet in the cave**, `MMF_CAB`. Without the bit a loaded machine stands in the one plain cabinet with its
  16 x 16 sign. With it the cave calls the machine's `draw` with `c->state == MM_CAB` and, in place of its RAM, an
  `mm_cab_t`: where it stands (`x`, `y`: the floor under its middle), the cave's light on it (`lit`, 0..256, the alpha
  for all that is not its own glow) and whether the cave has its power (`on`: dark, it draws only its outlines). Only
  `c->ms`, `c->col`, `c->lang` and `c->tsize` mean anything in that call, and the machine must only draw (about 22 dots
  either side of `x`, 64 up from `y`): its RAM is not there, no game is on. The call is marked as every call into the
  bank is. SERPENTINE's is `sn_cabinet`.
- **The tempo**, `a->fw(MMW_TEMPO, x, 0)`: `x` 400..2400 sets the tempo in tenths of a beat a minute while the machine
  is up; any `x` answers the tempo now. Another song (`mus_set`) and leaving the machine put the song's own tempo back.
  Nothing is set while another clock leads (LINK). A firmware from before answers 0 and the tempo stays the song's.
  SERPENTINE speeds its song up with it as the notes are gathered.

**`MM_API` 3** (2026-12-03) is for machines that teach themselves, as the firmware's three do, so that CRYSTAL ROAD,
JUICE WORKS and NIGHT BLOOM can become loaded machines with nothing lost:

- **Its own lesson on HOME.** `MMF_TUTOR` in the header's flags and `tutor` at the header's end (a field only a source
  built for 3 has: a file built for less is the very bytes it was) point to an `mm_tutor_t`: its steps (1 to 8), which
  are only shown (`info`, a bit a step), each step's demo time (`ms`, or the `watch` hook), its words (`words`, a line
  a step and a second taking turns with it, each seven languages like `help`), the bytes of RAM the lesson wants after the game's (`state`), and hooks:
  `open` (the lesson opens; its RAM zero), `opening` (a scene before the steps; nonzero while it plays), `start` (a
  step's YOUR TURN begins: set `c->les->goal`), `live` (YOUR TURN: count `c->les->prog` up to the goal), `tick`
  (every frame, after the steps), `scene` (the picture over the drawn FM-1: fill `mm_scene_t` with the keys lit, the
  knobs glowing, up to four hands; return nonzero to draw the whole page itself), `over` (drawn over it all). The
  firmware runs the steps exactly as it runs its own lessons (`c->les`: `mm_lesson_t`, its phase `MML_WATCH`,
  `MML_TRY`, `MML_DONE`, `MML_END`, `MM_AT(l, ms)` for a moment of a demo): WATCH, YOUR TURN, the tick, PLAY to skip,
  the pips, ALL DONE, HOME back to the card. Without the flag HOME shows `help` as before.
- **What the firmware's own lessons draw and sound with**: `a->px`, `a->hline`, `a->circ`, `a->line2`, `a->ell`,
  `a->polyline`, `a->textc`, `a->textr`, `a->clip`, Rock (`a->rock_as`), a mushroom (`a->mush`), the say box
  (`a->say_box`), any wave in `a->snd` (the firmware's noise among them), `a->chime`, a touch place (`a->touch`), a
  drawn key going down (`a->press`).
- **`a->fw(what, x, y)`**, one door for the firmware's own facts so the API needs no new function for each: the look's
  colours (`MMW_THEME`, `MMC_TH_...`), the song clock (`MMW_CLOCK`), a number as text (`MMW_NUM`), the frame's messages
  (`MMW_MSG`, `MMW_TEXT`: MISS!, GAME OVER, DELIVER THIS ORDER!, PERFECT!, GOOD!), the wide screen's sides (`MMW_SIDE`, `MMW_CLIPSIDE`),
  the keys' sound and the whoosh (`MMW_KEYSOUND`, `MMW_WHOOSH`). An unknown `what` answers 0. The stages that move the
  three in take keys in blocks of their own: the frame's 0.., NIGHT BLOOM's 16.., JUICE WORKS' 32.., CRYSTAL ROAD's 64..
  (`MMW_N0`). A key is the firmware's, not the machine's: any machine may ask any of them.
- **NIGHT BLOOM's keys** (16..23, `MMW_N16` the next free): `MMW_LEDS` (the keys and buttons lit, in `MMB_` order; x
  the lit ones, y the breathing ones; PLAY breathes by its own green light, as the frame's cards breathe it), `MMW_SKY` (the cave's night sky drawn behind), `MMW_TUNE_AGE` (ms since the
  song's last note: what the fireflies breathe on), `MMW_SFX_EX` (a catch sound with pan: x points to ten int32),
  `MMW_FLASH` (the screen's MISS flash: x ms, or -1 to draw it), `MMW_GAME_MS` (the frame's game clock), `MMW_HELD`
  (ms the game was held by the frame's pauses: subtract it from the clock), `MMW_PAGE_MS` (the lesson page's clock).
- **JUICE WORKS' keys** (32..33, `MMW_N32` the next free): `MMW_J_FLASH` (ms left of the screen's flash, whatever word
  is up since: `MMW_FLASH`'s answer is only for a MISS still showing), `MMW_BLOCK_H` (the height `a->block` would
  draw text x at, y = its width | its scale << 16: a box sized to its words before they are drawn).

- **Its own cards** (`MMF_CARD`, 8, `MM_API` 3): the machine ticks and draws its start card, its card after a game
  and its HUD itself (`c->state` still says which is up), where the frame would draw them (CRYSTAL ROAD: its song
  picker, a best and three crystals for every song and mode, the demo, practice). The firmware does not clear its RAM
  when a game starts, starts a game on PLAY only when the card's last frame said `MMW_CARD_OK` 1 (else the refusal
  sound), and the machine ends its own game with `MMW_OVER_OWN` (x tickets; the round counted for numbers 0-2). The
  frame keeps REC, the tickets, the HOME box of a first visit and REC's question over the game.
- **CRYSTAL ROAD's keys** (64..95, `MMW_N64` the next free). The songs stay the firmware's: the machine reads the chart
  the firmware builds of the song it plays (`MMW_CHART` builds it, `MMW_CHART_PTR` / `MMW_CHART_N` read it, a byte a
  step) and asks for each note (`MMW_NOTE_AT`); it never copies a song. The card: `MMW_CARD_OK`, `MMW_OVER_OWN`,
  `MMW_GAME_MS_SET`, `MMW_STATE_SET`, `MMW_FLASH_LEFT`, `MMW_CARD_FOOT` (HOME and REC at the foot, as every card),
  `MMW_TCH_COVER`, `MMW_LOCK`, `MMW_ROAD_TEXT` (its words of the firmware's table), `MMW_ALPHA`. The save: `MMW_MODE`,
  `MMW_MODES_OPEN`, `MMW_ROAD_SAVE` (the bests and crystals where 0.30 kept them, `gh_best`, `gh_gem`). The songs and
  the music: `MMW_SONG_NAME`, `MMW_SONG_BPM`, `MMW_SONG_NEXT` (slowest first), `MMW_TUNE`, `MMW_TUNE_SET`,
  `MMW_TAKE_N`, `MMW_SOLO` (the jukebox leaves the melody to the machine), `MMW_DEMO`, `MMW_STEP0`, `MMW_MEL`,
  `MMW_TAKE_VOICE`, `MMW_KBSH`, `MMW_FAR` (the cave's far hills). Its lesson's own song, FIRST LIGHT: `MMW_LES_SONG`
  (on, or the tune given back; answers the tempo), `MMW_LES_PLAY`, `MMW_LES_STEP0`, `MMW_LES_PITCH`. mm.h says what
  each takes and answers.

**NIGHT BLOOM** moved first (stage M2): `firmware/machines/bloom.c`, number 2, its lesson in the file. The FM-1 image
(`MM_XIP`) no longer carries it (`MACH_BUILTIN` 3); the browser and the host build it in as a **twin**: where its
ledge's slot holds nothing, `ledge_go` enters the twin through the loaded machines' frame (`mm_enter_twin`, `mb_twin`,
`mm_cur()`), so the browser runs the very code an FM-1 loads. A twin keeps nothing in the slot's save (`c->keep` is
RAM only), as NIGHT BLOOM kept nothing before. Host tests: `MOD=3 MBL=1` loads it into the third ledge's slot,
`BUILT=n` sets `MACH_BUILTIN` (`tests/ms_m2_test.sh`).

**JUICE WORKS** moved second (stage M3): `firmware/machines/juice.c`, number 1, its lesson and its opening (the front
of the shop, where the tickets come from) in the file, its texts in the seven languages the firmware had. Host tests:
`MOD=2 MJU=1` loads it into the second ledge's slot (`tests/ms_m3_test.sh`; a 0.30 save written by the build from
before the move, `tests/fixtures/save-0.30-juice.bin`).

**CRYSTAL ROAD** moved third (stage M4): `firmware/machines/road.c`, number 0, its cards and its lesson in the file. It
is a twin in the browser and the host as the others are; a 0.30 save's bests, crystals, open modes and last mode are
read where they always were. Host tests: `MOD=1 MRD=1` loads it into the first ledge's slot (`tests/ms_m4_test.sh`).
The FM-1 image now carries no machine (`MACH_BUILTIN` 0); the browser and the host build all three in as twins.

LESSON TEST (`firmware/machines/test_api3.c`, number 32766, in no catalogue) is the smallest machine with a lesson of
its own: a step with a demo and a turn, a step only shown. `tools/mm_build.py` builds it beside the catalogue
(`TEST_MACHINES`) and the host tests run it (`MOD=1 MM3=1`).

**Machine numbers.** 0 to 2 are CRYSTAL ROAD, JUICE WORKS and NIGHT BLOOM, built in or loaded: whatever the save
keeps for one of them is found by its number, never by the ledge or slot it stands in. That is its bests (`best[n]`;
ROCK's and CRYSTAL's in `mo.hi[n - 1]`; CRYSTAL ROAD's songs in `gh_best`, `gh_gem`), its mode (`mo.mode[n - 1]`,
CRYSTAL ROAD's `gh_mode`), ROCK and CRYSTAL open (`gh_flags`), its first visit's HOME box (`pf.once`) and a round done
(`pf.mach_done`). So a save from before (0.30) keeps all of it when the three become loaded machines, and moving one
to another ledge loses nothing (`tests/mm3_test.sh`: a 0.30 save's NIGHT BLOOM bests, read by a machine loaded as
number 2). Any other number keeps its best with its slot (`ms.rec`), as before. 16 is GLOW CAPS, 17 SERPENTINE,
18 SLING BELLS; take the next free one for yours. 32767 is HUM TEST (`firmware/machines/test_api2.c`, `MM_API` 2), 32766 LESSON TEST: the tests' own.

## Writing an instrument

Start from `firmware/instruments/spring.c`, and read the head of `mi.h` and of `ac_room.h` first: an instrument of the
room is a small physical world of 16 parts, one to each key of the bottom row, stepped a hundred times a second in
whole numbers, and a sound comes only when something in that world meets something else. The firmware gives every
instrument the same controls and keeps, saves and shares its layout and its laws; the instrument brings

- **names**: its own, a short one and two letters; KNOB 1-4's laws, a fifth (`seln`: SELECT with ARP held, since
  2026-12-15; SELECT alone goes to the next instrument), SEQ's device and its four, the kinds of
  thing a part can be (eight at most, the first is "nothing"), PRESETS, the ready-made layouts (`algos[0]` is YOUR OWN)
  - **MI_API 4** (2026-12-02) lets EDIT speak the instrument's own words. Three lists at the end of the header: `edn`,
    four names for KNOB 1-4 in EDIT (instead of WHAT, SIZE, NOTE, QUALITY), and `sizen` and `qualn`, eight names each
    for a part's size and quality 0..7, shown under the bar (a drum machine's size can be its rhythm, FIVE, and its
    quality when it plays, THE END). A 0 list, or a 0 name in one, is the firmware's own. Every list and name must lie
    inside the file, as the other names do. An instrument that uses them says `MI_API` (4) and runs only on firmware
    with MI_API 4 or more; one that does not says less, is built with that API (its line of `INSTRUMENTS` in
    `tools/mm_build.py` gives it), and its header stays as long as before. THE SPRING says 1
  - MI_API 4 also lets a held voice's sway start where the instrument asks: `a->move` with a `del_ms` of -1 to -256 is
    no wait, and the sway starts at `-1 - del_ms` of 256 a turn (its level lowest at 64). MOTH LANTERN keeps its
    lanterns' light in step with their sound so. A firmware before that waits 0 and starts the sway where it likes
  - **MI_API 5** (2026-12-03, R3) adds `a->lights(top)`: the top row's lights while the instrument is open, bit i its
    key i (0..10) lit, the others dark, kept until it is called again (never called: dark, as before; EDIT and SELECT's
    menu still light the row their own way). It adds nothing to the header, so an instrument built for an older API may
    call it once it has seen `a->api >= 5`: it then runs unchanged on an older firmware, without the lights. MOTH
    LANTERN (version 2 on, still MI_API 4) lights each moth's key while that moth sings
- **its world**: `init` (set up from the layout, also after every change of it) and `step` (10 ms of it). The world is
  `st`, as many bytes as the header says (up to 2048), zero before `init` is first called. `c->r` is the instrument as
  the room keeps it (the parts `p[16]`, the knobs, `run`, `seq`, `sel`, `preset`); `c->k[4]` are the four laws as the
  world feels them, swing included; `c->tq8` is the room's clock and `a->cross(per, off, &i)` says when a line of it
  went by, so things can land on the beat
- **its picture**: `draw` (the whole screen between the head and the strip; `c->edit` when EDIT has it open) and
  `small` (as it stands in the room, about 60 wide)
- **its keys**: `key` (bottom row) and `top` (top row); `play` when PLAY is pressed
- **its sounds**: `voice`, up to sixteen of its own, each built from `a->vo` (an oscillator), `a->flt` and `a->glide`,
  or one of the firmware's with `a->std`. `ksnd[kind]` says which voice a part of each kind makes when it is struck
  (`a->strike(part, vel)`: its flash, its sound, onto the loop when REC is on); `a->hit` plays a voice that is no part's
  - **MI_API 2** (2026-11-29) adds the firmware's newer sound engine to a voice: the waves `MIW_FM` to `MIW_SWARM`
    for `a->vo` (FM, phase distortion, sync, ring, fold, sub, console noise, metal, crackle, a plucked string, a reed
    pipe, a voice's vowels, five saws), `a->tone(t0, t1, ms, ratio16)` for their TONE on the next `vo`, and
    `a->move(rate, del_ms, vib, trem, filt, pwm)` for vibrato, tremolo, a swaying filter or a square's width on the next
    `vo`. An instrument that uses any of them says `MI_API` (2) in its header and runs only on firmware with MI_API 2 or
    more; one that uses none says 1 and runs everywhere (THE SPRING says 1). A file that says 1 and asks for an `MIW_`
    wave hears a sine, as it would on an older firmware
  - **MI_API 3** (2026-11-29) adds held notes. `a->hold(voice, deg, vel, size, qual)` is `a->hit` whose sound stays:
    the voice is called with `c->held` 1, and each `a->vo` in it rises, falls over its `dur_ms` to its sustain and
    stays there until `a->let(voice, deg)` lets it go, then fades. `a->sus(level, rel_ms)` before a `vo` sets that
    sustain (0..255 of its volume; 0: it dies away as a hit does) and the fade (not called: 160 and 300 ms). An
    instrument whose header says 3 is told when a key of the bottom row is let go: `key(i, 0)`, velocity 0, so the
    usual way is `hold` when a key goes down and `let` when it comes up (a lesson that presses its own keys calls `key(i, 0)` after, as the room's lessons do). Held with REC on, the sound goes onto the loop
    as it is let go, with how long it was held (to the nearest of 1, 2, 3, 4, 6, 8 or 16 sixteenths), and the loop
    holds it as long each time round; friends playing along hear it held, and a MUSIC ROOM LOOP song keeps the lengths.
    A sound still held when the player leaves the room is let go then, and nothing stays held past 20 s. None of the
    four built-in instruments holds notes, and THE SPRING still says 1
- **its lesson**: steps (a caption in seven languages each, 0 for the English), one function that plays the instrument
  while a step is up, and the topics HOME held listed. Since 2026-12-03 (R1) the firmware shows none of it: the Hat
  explains the room for every instrument. The fields stay in `mi.h`, so instruments made before still load

```c
#include "../src/arcave/mi.h"
typedef struct { ... } my_t;                                              /* its world */
static void my_init(void *st, mi_ctx_t *c, const mi_api_t *a) { ... }
static void my_step(void *st, mi_ctx_t *c, const mi_api_t *a) { ... }    /* 10 ms */
...
MI_INSTRUMENT(mine) = { MI_MAGIC, MI_API, sizeof(my_t), 17, 1, 0, 0,     /* its number (16 is THE SPRING), its version */
    "MY INSTRUMENT", "MINE", "MI", ... };                                 /* mi_head_t, in order */
```

The rules are a machine's (no variables of its own, nothing of the firmware's by name, no C library), and so are the
steps: add it to `MI_TWINS` in `ac_slots.h` and to `INSTRUMENTS` in `tools/mm_build.py`; play it with
`INS=2 tests/run_arcave.sh NAME 4 11` (it stands in THE GEODE's place, SEL opens it) or in the browser build;
`python3 tools/mm_build.py` makes `build/machines/NAME.minst`.

Change an instrument's kinds, knobs' ranges or layouts and it is another instrument to friends playing together (its
version is part of what an FM-1 says it has), so give it a new version.

Instrument numbers: 0 to 3 are the firmware's own, by place; 16 THE SPRING; 23 THE DRUM MILL; 24 THE CASCADE; 25 MOTH LANTERN; take the next free one for yours.

On the `mutable/engine` branch the room's MUTABLE engine knows the loaded instruments by these numbers: with MUTABLE
VOICE on AUTO, 23 plays through SWARM, 24 through AERO with a slow swell, 16 through SILK and 25 through BREATH with a
slow swell ([MUTABLE.md](MUTABLE.md)). A new instrument is given a voice for each note by its wave until it is added
there (`sy_mv_for` in `firmware/src/arcave/ac_synth.h`). The versions of 2026-12-14 (THE SPRING 2, THE CASCADE 3,
MOTH LANTERN 3) are softer and shorter in both engines.
