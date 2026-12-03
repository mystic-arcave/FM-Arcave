# W1: the MACHINES page as a catalogue, and the manual (branch `rh/w1`, from main 97ad360)

## Done
- **Catalogue** (`web/site/machines/index.html`, `#catalogue`): two sections, MYSTIC MACHINES and INSTRUMENTS, as
  cards: the game's own screen (240 x 240, pixel sharp), a tag (IN THE FIRMWARE / VERSION n · LOADED INTO A SLOT ·
  size), the name, one line. The firmware's own entries and every one in `catalog.json` get a card; once M2-M4 put
  CRYSTAL ROAD, JUICE WORKS and NIGHT BLOOM into the catalogue (ids 0-2) their cards read from it, as M5's rows did.
- **A blurb** for each card (a `<dialog>`): picture, what it is, HOW YOU PLAY, ITS BUTTONS, VERSION / SIZE / NEEDS,
  where it goes, its **load buttons** (one per ledge or place of the Arcave connected above; unconnected, it offers
  MY FM-1 USB / BLUETOOTH / THE BROWSER'S GAME), and a link to its manual entry. The load buttons use M5's
  `keyOf` / `sendFilling` / `showFill`, so they fill as the transfer goes and end LOADED or DID NOT GO IN; the blurb is
  redrawn while open as the bank changes. M5's ledges, places, file loads, Bluetooth and USB paths are unchanged.
- **The manual** at `#manual`: contents list, then THE MYSTIC MACHINES (general rules + one entry per game),
  THE MUSIC ROOM (getting in and the Hat, the room, the shared buttons, the pool, all four at once, the launcher and
  the path with THE SLAB EDITOR, quick mix and settings, recording and saving, friends), THE INSTRUMENTS (the built-in
  four and the four loadable ones). Anchors `#manual-machines`, `#manual-room`, `#manual-instruments`,
  `#manual-<name>`, `#manual-room-<part>`. Written from **`docs/manual/*.md`** by **`tools/manual_html.py`** (see
  `docs/manual/README.md`); every fact was checked against main's code by reading it, with sources noted while drafting.
- **Pictures**: `web/site/machines/img/` (12 PNGs, 84 KB) by `tools/catalog_shots.sh` from the host build
  (`tests/scripts/catshot_cascade.txt` added: the cascade script took no picture inside the instrument).
- **Tests**: `tests/machines_page_test.mjs` (headless Chrome; registered in `run_arcave_tests.sh`, also for
  `docs/manual/*` and `tools/manual_html.py`): cards and pictures, a blurb, connect from it, THE SPRING and GLOW CAPS
  loaded from blurbs with the button filling to LOADED, `#manual` and an entry for every card and catalog entry, every
  `#` link landing, `manual_html.py --check`, nothing wider than a 390 px phone, no page/console error.
  `SHOTS=dir` keeps pictures; five are in `docs/reports/rh-w1/`.

## Results
- machines_page_test, install_page_test, install_flow_test, machines_test: pass.
- Whole suite (perl alarm 2700): **385 passed, 2 failed**: `link_clock_test` (90 BPM told as 90.7) and
  `choose_page_test` (timing). Both pass run alone; W1 touches no link file. Flakes under load, I believe.
- FM-1 image builds: 580,228 B of 581,564; RAM 96,356 of 98,304; pool 342,200 (unchanged: no firmware touched).
  Page 31.7 KB -> 132.9 KB (the manual is ~13,400 words).

## Choices the plan did not make (mine)
- The manual as Markdown + generator, not hand HTML, so it can be kept in step and tested.
- **SLAB** is used in the manual (the screen's word; Ben's "no slabs" was for the Hat's topics).
- The Hat paragraph describes R1 as built on `rh/r1` (R1 is not on main yet). The room text otherwise describes main;
  it says nothing of the old lessons. **After R2** the line "the instruments are already playing" in *Getting in*
  needs R2's quiet room (one instrument by the door): R2 or the lead should edit `docs/manual/room.md` and rerun the tool.
- Blurb texts (HOW YOU PLAY, ITS BUTTONS) and each card's first-sentence line are mine; the picture frames are mine.
- ROOTS & co. (the firmware's own instruments) offer only their own place in their blurb.

## Found in the code while writing (not changed)
- Quick mix says "MUTE SOLO STOP WIPE"; the fourth key is LIVE (`ac_hall.h:766` vs `282`).
- METRONOME REC ONLY clicks only during a count-in (`rm.rec` is never set now).
- GLOW CAPS: OCT does nothing in a loaded machine; EDIT opens UPGRADES before the machine sees it, so its bass push
  never happens (`arcave.c:1003`, `1135`). docs/MACHINE-MUSIC.md says otherwise.
- THE CASCADE's EDIT knobs 2-4 change nothing. CLEAR ALL SLOTS and ROOM AS NEW act without asking.
- In ALL FOUR, SEL and OCT do nothing with an instrument box chosen. NIGHT BLOOM's comment says ring 4 at 50, table 58.

## Untested
Nothing on a real FM-1, nor the blurb's USB / Bluetooth loads (same functions as the ledge buttons, which M5 tested).
Instruments loaded on an FM-1 are still untried (docs/MACHINES.md).
