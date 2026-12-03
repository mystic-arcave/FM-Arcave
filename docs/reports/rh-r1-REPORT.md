# The Hat in the room, stage R1

Branch `rh/r1` (worktree `FM-ARCAVE-r1`), from `main` at 52dee33, main (9897b38: M2, M5) merged in at the end
without conflicts. Nothing pushed or tagged.

## Done

- **The Hat's visit** (`firmware/src/arcave/ac_rhat.h`, new): the first time in the room he drifts in from the right
  and asks; PLAY: the opening (two pages), then his list; REC: MAYBE LATER, and he floats off. The list: THE
  INSTRUMENTS, THE POOL, ALL FOUR AT ONCE, MORE QUESTIONS?, THAT'S ALL (SELECT or any knob moves, PLAY picks, REC is
  THAT'S ALL, a heard topic ticked). Each topic in pages, PLAY on; REC in a topic: back to the list. At a topic's end:
  a chime, the list, the next topic chosen. THAT'S ALL: HAVE FUN!, and he floats off (PLAY/REC or 6 s).
- **Zooms**: THE INSTRUMENTS goes in on the first free instrument at its third page (ROOTS in a room alone), THE POOL
  on the pool at once (its second page sets the stones swirling, not with friends there), ALL FOUR AT ONCE opens the
  four-way view. The Hat and his box stay over each.
- **Lights**: PLAY breathes green, REC lit red; FX blinks on the FX page, LFO ENV ARP on theirs, LFO on the pool's.
- **QR page**: MORE QUESTIONS? page 2 draws `RH_QR` (33x33, 3 px modules, 99 px, from the screen's top; the box's top line may cover the white's last
  row) over the room; checked 3 px in all seven languages at both text sizes. `tools/gen_lang.py
  --qr-manual` writes the table; `--check` fails if it differs from the encoder.
- **The QR in the browser** (Ben): a click or tap on it opens the manual in a new tab: the site's own `machines/#manual`
  (found as the page's own MACHINES link finds it), else the site online. A `TCH_LINK` place (`touch_places.h`) the
  game ignores; `panel.js` opens it inside the click and draws CLICK ME / TAP ME at its left. The FM-1 image is
  byte-identical with the place (0 B). Modules capped at 3 px, as bigger codes ran under the Hat in the browser.
  Test: `tests/qr_link_page_test.mjs` (headless Chrome).
- **HOME held** anywhere in the room (floor, an instrument, the pool, ALL FOUR) brings him to his list, the topic of
  where you were chosen.
- **Seen bit**: `room_seen` bit 4 (`RSEEN_HAT`), set and saved when the question is answered.
- **Removed**: `ac_rtutor.h`, every built-in instrument's lesson table, `lesson/nlesson` in `rdesc_t`, `rm.tut`,
  the friends-in-a-lesson code (`rn_lesson`, `rn.pend`), `lp_step`, `mi_lesson`, the lesson parsing in `gen_lang.py`.
  `mi.h` unchanged: a loaded instrument's lesson is carried and never played.
- **LESSONS** out of the room settings; save byte bit 6 written 0, read and ignored.
- **Browser**: the same firmware; `web_host.c`, `touch.h`, `hud_ctx.js` name the Hat (`room:hat`, `room:hat-list`). A tap
  while he talks is PLAY, the room under him untouched.
- **Six languages**: the 15 new texts translated into de, da, fr, es, nl, tr.
- **Docs**: README, MACHINES, LANGUAGES, KNOBS, TOUCH, TOUCH-HUD, WIDE, LINK, LAUNCHER.

## Tests

- `tests/roomhat_test.sh` (new, room area): first visit asks; every page of every topic; ROOTS, the pool and ALL FOUR
  landed; blinks; four ticks; floats off with the room as it was; the screen's QR read back module by module
  (`tests/roomhat_qr.py`); HOME held after he left; NO saved and not asked again; settings are the seven lines without
  LESSONS; a pre-R1 save with LESSONS OFF (`tests/fixtures/save-0.30-room-lessons-off.bin`, written by main's host)
  loads and meets him once; 0.30's bloom save meets him; COMING IN: STOPPED, he goes in on ROOTS and leaves all
  stopped; HOME held in THE DRUM MILL, THE CASCADE and MOTH LANTERN loaded is the Hat, their lessons never play.
- Replaced: `rtall_*` (every topic) by the walk above; `roomwait`, `roomtopics`, `milllesson`, `cascadelesson`,
  `mothlesson` by the Hat runs; `mill_mid_check.py` checks a lifted cog through the Hat's visit; `cascade_check.py`
  lost `--lesson`; spring, geolast, api2, room-ins run without `ROOMLESSON`. `geolast` now needs 2 breaks, not 3: with
  no lesson the room script breaks only two crystals.
- Browser tests: `hud_ctx_test`, `hud_page_test`, `touch_test`, `touch_page_test`, `wakeroom_test` (answers the Hat),
  `room_test` (TOGETHER is now the sixth settings line).

Whole suite (perl alarm 2700): before the merge **374 passed, 0 failed**; after merging main **377 passed, 0
failed**. FM-1 image, browser build (`web/emu/build.sh 0.31`) and `tools/mm_build.py` all build after the merge.

## Sizes

- FM-1 image before (52dee33): **580,228 B**. R1 alone: **559,828 B**: **20,400 B freed.**
- After merging main (M2 took NIGHT BLOOM out, 570,436 B by M2's report): **549,540 B** of 581,564, so R1 frees
  20,896 B against main as it is now; 32,024 B free.
- Language packs (with the 15 texts): fr 20,995 B, de/da/es/nl/tr as `gen_lang.py` lists, all checked.

## Choices the plan did not make

- Topic ticks are RAM only (the save has bits 5-7 of `room_seen` free, not five more).
- REC at the opening goes to the list, not away; REC in a topic: back to the list.
- MAYBE LATER and HAVE FUN close after 6 s without a press.
- HOME held at the pool chooses THE POOL; in ALL FOUR, ALL FOUR AT ONCE; elsewhere THE INSTRUMENTS.
- THE INSTRUMENTS zooms on page 3 ("ROLL UP TO ONE AND PRESS PLAY") into the first instrument no friend holds.
- In a friend's room the seen bit is not saved (the guest save path keeps the host's room).
- Rock settles on the floor while he talks. The station's PLAY box is hidden while he talks.
- Host tests meet a room he has already asked in unless `ROOMHAT=1`; browser `web_to_room` likewise unless
  `web_room_hat(1)`.
- The cave's box is drawn smaller in the room (`dlg_sc`, added; 0 keeps the cave's size).

## Ben's lines the firmware does not do

- "TAP LFO, ENV, ARP TO TURN EACH ON/OFF": **ENV has no tap**; a tap on ENV does nothing in an instrument.
- "HOLD FX AND KNOB 1-4 ADJUST SENDS": FX held is KNOB 1 echo, 2 reverb, 3 drive, **4 the instrument's level** (three
  sends and a level).
- Both kept verbatim, as asked.

## Untested

- Never on an FM-1: the QR (3 px modules) not scanned from the real screen; no QR decoder here, so it is
  checked only against our encoder (the languages card's).
- The wide BIG SCREEN not looked at; `docs/wide/o19.txt` points at new scripts, sheets not remade.
- Translations are mine, not checked by a speaker. Seen in German at large text: the pages fit; the list drops to
  small text when one topic name is too long at large (one size for all rows).

## Asks of other stages

- W1: the manual's anchor `#manual` on the machines page (the QR points there).
- R2: the Hat does not assume instruments run; the stopped-room test is in `roomhat_test.sh`.
