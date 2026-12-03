# The Hat in the music room, round 3: stage R4

Branch `rh/r4` (worktree `FM-ARCAVE-r4`), from local `main` at 0579871. Nothing pushed or tagged, main not merged in
(the lead merges).

## Ben's words (2026-12-03)

"Split the difference in text box size from before to now on the Music Room instructions. It's currently too small.
The transparency helps though. Also the Hat should be closer to the selection box, and the selection box can indeed be
a bit transparent, and it should have a text above it saying "Pick a topic"."

## What "before" was

`dlg_sc` has been `ts(1, 2)` since R1 (2d549c8): the room's Hat never spoke at the cave's size. What did get smaller
between the build Ben played before and R3 is the **box**: R3 split THE POOL's pages in two, so its boxes held half the
lines. Measured (English, every page, at the medium text size): R1's boxes 93 px tall on average, R3's 85 px; at the
cave's size (3) they would be 121 px. Both readings ("the text is too small", "the box is too small") are answered by the
same change: his words between the two sizes, which grows every box. R4's boxes: 111 px on average.

## Done

1. **His words at 2 and a half** (`ac_base.h`: `gt_half`, `gpx`). While `gt_half` is set, a glyph's column or row b
   starts at (b(2sc + 1) + 1) / 2: at 2 its strokes are 3, 2, 3, 2, 3 px, the same pattern in every letter (each glyph
   starts it afresh), so it is a real middle size, not a blurred one; caps 13 px (10 before, 15 at the cave's).
   The room's Hat's size is now kept in half steps (`dlg_sc2 = ts(1, 2) + ts(2, 4)`): 5 (2.5) at the medium text size,
   3 (1.5) at small and on BIG SCREEN, 6 (3) at large. The cave's box is untouched (its shots of `story 1` are
   byte-identical to 0579871's). Transparency kept (176).
2. **Long pages in even boxfuls.** At the larger size some pages are longer than a box (5 lines; 4 at size 3), so the
   box's own "a boxful at a time" (PLAY ↓) carries them, shared out evenly: 8 lines as 4 + 4, 6 as 3 + 3, never a
   line left alone. English: the opening's first page, THE POOL's second, MORE QUESTIONS?' second.
3. **THE INSTRUMENTS' box** stays at the top, ending by y 120 (y 2 to 120 on the button pages): there its name line
   (THE HAT and the PLAY arrow) is at size 1, so Ben's three-line button pages (5 lines at the new size) fit whole.
4. **The list a bit see-through**: blend 208 (81 %; his speech box is 176).
5. **PICK A TOPIC** (`T_RH_PICK`, directly after `T_RH_KEYS`): a tab on the list's top left, in the speech box's
   name colour, shrunk if it would reach the Hat (German: scale 1, as the German list itself is). Key line kept.
6. **The Hat by the list**: sitting on its top right corner, his brim on the rim (x 206, y 88 bobbing 4 px; the list
   from y 94, its first row from 98, so he never covers a row), looking along it. The list now stands low, its bottom at
   212 just over the key line.
7. Translations of PICK A TOPIC (de WÄHLE EIN THEMA, da VÆLG ET EMNE, fr CHOISIS UN SUJET, es ELIGE UN TEMA, nl KIES
   EEN ONDERWERP, tr BİR KONU SEÇ), mine. French and Spanish button pages: "COUPER / REMETTRE", "ALLUMER / ÉTEINDRE",
   "SILENCIAR / ACTIVAR", "ENCENDER / APAGAR" got spaces round the slash: as one word they were wider than the box's
   line at the new size (would have been cut).

## Choices Ben did not make

- 2.5 (one real middle) rather than an alternative; no second size offered, as it is clean (see the shots).
- The even boxfuls; THE INSTRUMENTS' small name line; the Hat on the list's top right (not under it); blend 208; the
  heading as a tab; the list moved down.
- `T_RH_PICK` inserted in the middle of the text list, as the lead asked: `gen_lang.py` refuses that ("texts are only
  ever added at the end"), so `firmware/lang/ids.txt` got the line by hand. It moves T_DJ_TITLE..T_DJ_HOW2 by one;
  they are unreleased (no tag holds them), so only packs made by test builds since cd4bb89 read them wrong.
- `web/emu/worklet.js`: the tests' `call` list also lets `web_room_hat`, `web_lang_step`, `web_lang_now` through (for
  the screenshots: the first visit, German).

## Tests

- `tests/roomhat_test.sh` (all pass): RHFIT=1 lays out every page of his in all 7 languages at small, medium, large and
  BIG SCREEN (`rhat_fit`, host only): no box past y 120 at the top or taller than 130 at the bottom, no word wider than
  the line; his scale 2.5 / 1.5 / 3; the opening shared 4 + 4; THE INSTRUMENTS' box at y 2 and grown; PICK A TOPIC
  drawn as a tab touching the list; blend 208; the Hat at the list's top right without reaching a row. The walks
  `roomhat.txt` and `roomhatoct.txt` press PLAY once more for each new boxful.
- Also run: `roomquiet_test`, `touch_test`, `touch_page_test`, `qr_link_page_test`, `gen_lang.py --check` (green;
  two old Turkish notes). Not the whole suite.

## Sizes

FM-1 image **528,028 B before, 528,620 B after** (+592) of 581,564; RAM 93,764 B of 98,304; pool 342,200 B.

## Screenshots (`docs/reports/rh-r4/`, `make_shots.mjs` makes them)

`1-topic-list.png`, `2a-opening-question.png`, `2b-opening-first-page.png`, `3-instruments-fx-page.png`,
`4-pool-page-5.png`, `5-topic-list-german.png`, `5b-instruments-fx-page-german.png`, `6-big-screen-wide-topic-list.png`,
`6b-big-screen-wide-instruments-fx-page.png`, `6c-big-screen-wide-pool-page-2.png`.

## Untested

Never on an FM-1 (the half-step letters on the real screen). Translations not checked by a speaker.
