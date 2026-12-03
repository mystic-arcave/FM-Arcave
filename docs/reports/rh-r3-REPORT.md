# The Hat, round 2: stage R3

Branch `rh/r3` (worktree `FM-ARCAVE-r3`), from local `main` at 0794471. Nothing pushed or tagged. Ben's words
(2026-12-03, after playing the 0.31 test site) are in `fm-1 arcave/room-hat-plan/R3-PLAN.md`; all eight are built.

## Done

1. **See-through box, the list alone.** The Hat's speech box in the room is drawn at about 69 % (`galpha(176)` before its
   panel, `ac_cave.h` `dlg_draw`, only when `dlg_sc` is set, i.e. only the room's Hat: the cave's boxes are as before).
   With the topic list on screen his box is not drawn at all: only the list, its key line (SELECT: MOVE, PLAY: PICK)
   and the Hat at the bottom right.
2. **THE INSTRUMENTS' box in the top half** (`dlg.top`, y 4 to at most 82 in English). The Hat floats under it at the
   right, so the instrument's middle and bottom stay in view.
3. **THE INSTRUMENTS' pages** are Ben's, seven of them, the two button pages three lines each (`\n` in the text):
   `FX BUTTON / TAP TO MUTE/UNMUTE / HOLD + KNOB 1-4 ADJUST SENDS` and `LFO, ENV, ARP / TAP TO TURN ON/OFF /
   HOLD + KNOB 1-4 ADJUST VALUES` ("HOLD _ KNOB" read as `+`, as the plan says). FX blinks on its page, LFO ENV ARP on
   theirs. After the sixth page PLAY takes the picture back out of the instrument first (his box hidden while it
   zooms out, about a quarter of a second), and only then comes HOME TWICE BRINGS YOU BACK HERE.
4. **THE POOL in six pages**, each old page split at its sentence break. The current turns and LFO blinks on pages 5
   and 6 (the LFO part).
5. **OCT+ and OCT-.** OCT+ is PLAY on every page he speaks (not in the list, where PLAY picks). OCT- goes a page back
   (the page shown whole at once); on the first page it does nothing. Going back keeps the picture right for the page:
   from THE INSTRUMENTS' third page back to the second the picture comes out of the instrument, forward again it goes
   in; from HOME TWICE back to the sixth page it goes in again; THE POOL's current stops when OCT- goes back from page
   5. The browser's key hint (`hud_ctx.js` `room:hat`) adds OCT- PAGE BACK and OCT+ ON.
6. **The room's PLAY IT boxes**: no HOLD HOME: HOW TO PLAY line, as wide as their words (ROOTS' 133 px; with the line
   it was 236), and a little see-through (`galpha(216)`, about 84 %, so lighter than the Hat's). The box's HOME touch
   place went with the line. `T_MR_HOW` stays: HOME held still shows it over its bar.
7. **MOTH LANTERN version 2** (`firmware/instruments/moths.c`): a moth's top-row key is lit while that moth sings in a
   light, the others dark (the bat's key 11 is not lit). There was no call in `mi.h` for an instrument's own key
   lights, so this stage adds one: **MI_API 5, `a->lights(top)`** (bit i its top key i), kept per place in `mi_lit[4]`
   and drawn by `ri_leds` while the instrument is open (EDIT and SELECT's menu light the row their own way, as before).
   It adds nothing to the header, so MOTH LANTERN stays **built for MI_API 4** and calls it only after seeing
   `a->api >= 5`: Ben's 0.31 FM-1 still loads it (without the lights), a firmware from this branch lights the keys.
   `moths.minst` 21,036 B (was 20,964). The catalogue, the manual and the MACHINES page say version 2;
   `docs/MACHINES.md` describes MI_API 5.
8. **"WHAT IS AN ARCAVE ANYWAYS?"**

Texts: `ac_text.h`, then `gen_lang.py --update`; T_RH_INST and T_RH_POOL translated anew into de, da, fr, es, nl, tr,
split the same way, the button pages three lines each; T_HAT_ARCAVE changed in de and fr (the four others had no
translation of it before and still have none). `--check` green. Translations are mine.

## Transparency: what I chose and its cost

The drawing code already blends: `galpha(a)` makes every following fill mix with what is under it (`mix565`, RGB565,
32 steps). So the boxes are a real blend, no dither: the same look on the FM-1 and in the browser. Cost: a few bytes
of code, and per frame one mix per pixel of the box (about 232 x 80 for the Hat's, 133 x 40 for a PLAY IT box).

## Sizes

- FM-1 image: **527,100 B before** (0794471) and **527,868 B after**: +768 B, of 581,564 (53,696 B free). The 768 B are
  the paging (OCT, the zoom-out wait, the page helper), the top box and list changes, MI_API 5's lights, the longer
  texts and their line breaks.
- `moths.minst`: 21,036 B (version 2). Language packs: de 20,855 B, fr 21,090 B, da 13,374 B, es 13,999 B, nl 14,032 B,
  tr 14,473 B.

## Tests

- `tests/roomhat_test.sh` extended: the new INSTRUMENTS words and its three-line button pages; THE POOL's 6 pages; the
  QR read back from whichever shot shows it. A new walk `tests/scripts/roomhatoct.txt`: the box hidden while the list
  shows (and not back until a topic or the goodbye); THE INSTRUMENTS' box at y 4, bottom above 120; OCT- on page 1
  does nothing; OCT+/OCT- paging THE INSTRUMENTS in exactly the order written, in and out of ROOTS with the pages;
  HOME TWICE not shown until the picture is back out; THE POOL to page 5 with OCT+, LFO and the current from page 5,
  stopped by OCT- back; ROOTS' PLAY IT box 133 x 40 against 236 with the HOW line.
- `tests/moths_keys.py` (in the MOTH LANTERN suite line): at every change the keys asked for are exactly the moths
  singing (from the moths' own trace), up to six at once, and the FM-1's top-row lights follow while it is open.
  The suite's moths line now expects version 2 (`AC_TEST_IVER` 2 for instrument 25, `ac_slots.h`).
- `tests/hud_ctx_test.mjs`: the Hat's topic hint has OCT- PAGE BACK and OCT+ ON.
- The ARCAVE line: the host prints the Hat's words when he says what the Arcave is (`ac_cave.h`, host only).
- `tests/machines_test.mjs`: a new FM-1 now reports MI_API 5 for its places.
- Whole suite (perl alarm 2700) at af1447e: **383 passed, 1 failed**: `machines_test`, which still expected MI_API 4;
  updated to 5, it passes alone (so 384 of 384). German at both text sizes: THE INSTRUMENTS' box y 4 to 98 at most.

## Screenshots

`docs/reports/rh-r3/` (from the browser build, `web/emu/build.sh 0.31`, in headless Chrome; `make_shots.mjs` makes
them again): `1-topic-list.png`, `2-instruments-fx-page.png`, `2b-instruments-lfo-env-arp-page.png`,
`2c-instruments-home-twice-after-zoom-out.png`, `3-pool-page-5-lfo.png`, `4-room-play-it-box.png`,
`5-moth-lantern-keys-lit.png` (two moths singing, top keys 2 and 7 lit on the panel).

## Choices the plan did not make

- How see-through: the Hat's box about 69 %, the PLAY IT boxes about 84 % (lighter, as Ben asked).
- OCT+ is not PLAY in the list (there PLAY picks a topic); it is PLAY at the question (yes) and the goodbye, as PLAY.
- OCT- shows the page before whole, at once, rather than typing it again.
- A moth's key is lit while it **sings** (`st == 1`), not while it waits silent in a full light.
- MI_API 5 instead of a new instrument API level for MOTH LANTERN: it keeps loading on 0.31.
- The Hat under the top box sits at the right, over the instrument's upper right.

## Untested

- Never on an FM-1: the blend's look on the real screen, the moths' key lights on real keys.
- The wide BIG SCREEN only seen in the screenshots above.
- Translations not checked by a speaker.
