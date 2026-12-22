# FM-ARCAVE, the winter skin

**This branch (`winter/main`) is never pushed and never merged into `main`.** It is a second skin of FM-ARCAVE, now of
0.33.3 (`main` at 0400bf7, merged 2026-12-22; first made on 0.32, without the Attic), kept apart from the rest of the development. A `pre-push` hook
in this clone refuses any push that carries the commit tagged `winter-root` (this file's first commit).

Everything below is the state of 2026-12-22. Nothing here has been on a real FM-1 or played by a person yet, and no
person has heard the carols.

## What Ben asked for (2026-12-05; on 2026-12-22: the same on main as it is now)

A second skin of the current 0.32: a winter wonderland, Christmas. **Nothing of the gameplay, the physics, the dialog
or what the game does changes.** The intro (title, course, lesson), the Arcave's inside and the three default
machines (CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM) are skinned; the music room was not to be touched then (nor UNDERSONG,
which plays between FM-1s); the Attic pinball comes later. Every cosmetic has a holiday variant. The Hat wears Santa's hat.
Rock and the mushrooms stay, frozen, with snowflakes. Christmas songs in place of the game's songs. The original art
may stay as a second choice where it fits.

And on 2026-12-22: **a winter version for all the machines, the instruments and the music room as well**; if space runs
out the original art may go. It did not have to: both are in. UNDERSONG was not named and is still main's.

## How it is made

- `AC_WINTER` (ac_base.h; 1 on this branch) compiles the skin in. **With `-DAC_WINTER=0` every source must come out of
  the preprocessor exactly as the base's (tag `winter-base-0333`) does**: `tests/winter_same.sh` checks it, and must
  pass after every change. So every change to an existing file is inside `#if AC_WINTER ... #endif` (with the old
  line kept, untouched, under `#else` where a line is replaced), and whatever is new is in a new file.
- `WN` (a run-time value, 0 or 1): the winter look is on now. The settings' LOOK line has four looks: FROST OPAL
  (lit lines on black, as BLACK OPAL), SNOW GLASS (filled shapes under a cold dusk, as SLOW GLASS), and main's BLACK
  OPAL and SLOW GLASS after them. `th->dark` / `th->fill` say the style as ever. In UNDERSONG `WN`
  is 0 and `th` is the classic look of the same style (`wn_scope()`, arcave.c, each frame). **Every winter thing is
  drawn or sounded only `if (WN)`**; with a classic look chosen the game must look exactly as main's.
- A loaded machine reads `WN_ON(a)` (firmware/machines/wn_mm.h: bit 2 of `a->fw(MMW_THEME, 0, 1)`), which main's
  firmware never sets, so the same file plays as ever there.
- A loaded instrument reads `WI_ON(c)` (firmware/instruments/wn_mi.h: bits 5 to 7 of `c->tsize`, which main's firmware
  never sets); `WI_FALL(c)` also says whether snow may fall (not in ALL FOUR's boxes, where a picture sends only what
  changed to the screen). In the room an instrument that is not heard is drawn in grey: so is its snow (`WR()`, wn_room.h).
- The things to draw with: `wn_draw.h` (a flake, falling snow, a twinkle, icicles, a drift of lying snow, a string of
  fairy lights, a present, a candy cane, a wreath, holly, a star, a tree, a snowman, and the colours `WNC_...`),
  under the names `wn_...` in the firmware (`ac_winter.h`, which also has `wn_snow_far()`, `wn_snow_near()`,
  `wn_mush()`, `wn_rock()`) `wm_...(a, ...)` in a machine and `wi_...(a, ...)` in an instrument. `hat_draw` draws Santa's hat, `rock_draw` the frozen
  Rock, `mush_draw` a frozen mushroom, `sky_draw` the snow in the sky: whatever calls those is in winter already.

## The rules of a winter picture (they are what keeps the game the same)

1. **Only draw (or only choose which notes a song has).** No winter code changes a variable the game reads: no
   position, timer, score, save, text or random number. Never call `ac_rnd()` / `a->rnd()` (the game's own stream):
   a winter effect's chance comes from the clock (`fm1_ms`, `c->ms`) and `ihash()` / `a->hash()`.
2. **No new variables that keep anything** (the FM-1 has 4.4 KB of RAM left, and a save must stay main's): `static
   const` tables only. A machine asks for no more state.
3. **Hit boxes, text and its places stay.** A skinned thing is where and as large as the thing it stands for, so what
   the player must see and hit reads the same: a note, a lane, a spore, a button, a ledge's edge. Decoration goes
   where nothing is played. No words change (the translations must stay valid): pictures only. Names of songs are the
   one exception (ac_music.h, done by the lead).
4. **Leave `ga` (the alpha) and the clip as found.** In a wide picture (docs/WIDE.md, rule 1) the stage's 240 columns
   are the same at any margin: decoration beyond column 0 .. 239 is extra, never a different layout.
5. **Flash is short on the FM-1** (47.9 KB free before the skin; the three machines have 19 to 27 KB each in their
   slots). Draw from small tables and the helpers, not from long runs of calls.
6. **Both winter looks.** FROST OPAL is lines of light on black: snow and ice are white and ice-blue lines and small
   solids, Christmas is red, green and gold light. SNOW GLASS is filled shapes: white snow, blue shade.

## Testing a picture

    export PYTHON="$HOME/Documents/Claude Test Project/.tools/venv/bin/python3"
    tests/run_arcave.sh NAME [STORY] [SCENE]     # tests/scripts/NAME.txt -> build/host/NAME-<ms>.ppm, NAME.png (a sheet)
    LOOK=1 AS=NAME1 tests/run_arcave.sh NAME ... # LOOK=0 FROST OPAL (the default), 1 SNOW GLASS, 2 BLACK OPAL, 3 SLOW GLASS
    WINTER=0 tests/run_arcave.sh NAME ...        # the build without the skin
    tests/winter_same.sh                         # the source without the skin is the base's
    tests/run_arcave_tests.sh AREA               # the suite of an area (course, cave, machines): WINTER=0 must pass as on
                                                 # the base; in winter only what compares pictures or sound may differ

## What is built

| Where | In winter |
|---|---|
| Everywhere | Two winter looks (LOOK in the settings): FROST OPAL and SNOW GLASS, before main's BLACK OPAL and SLOW GLASS, which are still there. The Hat wears Santa's hat. Rock is frozen (ice shine, three flakes about him). Mushrooms carry snow and icicles. Snow falls in the sky. |
| The title | The name stays white, snow lying on its letters, holly, strings of lights; SILENT NIGHT as a music box. |
| The course, the lesson | (wn_course.h) Snow on the land and the far hills, frozen pools, spores as snowflakes, trees, snowmen, presents and candy canes where nothing is played, the cave's mouth with a wreath and lights; the roll's piece is a medley of four carols in its 28 places. The falling snow is drawn behind every box, spore and Rock. |
| The Arcave | (wn_cave.h) Icicles on the roof and under the ledges, snow on every floor, a tree and presents where Rock first stands, a snowman by the door, snow blowing in at the door, fairy lights that hang dark until the jukebox is mended, a wreath and holly on the jukebox, the three cabinets and the gift shop's stall trimmed (a candy-striped awning), snow on the well and the scores board, holly on the banner. DOUBLE JUMP's sparks are snow. |
| The jukebox | Five carols in the five tunes' places, at their tempos (wn_carols.h, wn_carolplay.h): JOY TO THE WORLD, DECK THE HALLS, GOD REST YE, ANGELS ON HIGH, JINGLE BELLS. YOUR SONG is the player's own, as ever. |
| CRYSTAL ROAD | An ice road by night under northern lights, trees and candy canes at the roadside, crystals with snow at their feet, a catch throws snowflakes. Its songs are the carols: a chart is a carol's first four or eight bars. |
| JUICE WORKS | Snow and icicles on the pipe, candy-striped taps, steam from a filled glass, lights along the counter. |
| SLING BELLS | A sea under the ice: the roof an ice sheet with icicles, snow on the floor, the shelves and the stones, flakes sinking, lights on the weed; Santa's hat on the big jellyfish and a small one on every sleeper, a string of lights and holly on the big bells; its cabinet in the cave in the same hat. |
| NIGHT BLOOM | Spores as snowflakes of their colours, frost flowers, snow on the ground, a snowman and a tree in the corner. |
| The cosmetics | (wn_deco.h) Every stone, hat, face, spark, trail, jump and the ticket strip in a holiday variant (docs/reports/winter/c-deco has them all); the names, prices and what is owned are the same. The UPGRADES, NAME, HELLO and card screens are trimmed, the empty cabinet's card too. |
| GLOW CAPS | Snow on every cap (a cap that drinks has shaken it off), on the ground and falling, ice between the roof's teeth; in the wide picture's sides trees, presents and snowmen. |
| SERPENTINE | Santa's hat on Rock, faint snow on the board, its walls a candy cane in the song's colour; its cabinet in snow and lights, its Rock in the hat. |
| The music room | (wn_hall.h) Snow falling and lying on the floor and the slides, icicles and lights along the roof, a wreath over the door, a tree, presents, a snowman; the chimes are baubles, the bubbles snow globes. THE POOL is frozen, with skate marks, and its stones are curling stones; THE PATH has lights and ice; ALL FOUR's dish is a wreath. |
| Its four built-in instruments | (wn_room.h) ROOTS: what hangs on the roots are candies, baubles, bells, snowmen and snowflakes, the beetle in Santa's hat. THE GEODE: a glass bauble with snow in it. MUSHROOM RACK: snow on the caps, candy-cane legs, snowballs for pods. CRYSTAL SEAM: snow along the rock, lights under the roof. |
| The loaded instruments | THE SPRING: a hot spring in the snow, firs on its bank, the frog in Santa's hat. THE DRUM MILL: the great wheel a snowflake, a tree and a snowman below, the miller in the hat. THE CASCADE: icicles, snow on the ledges and stones. MOTH LANTERN: snow on the lanterns, the floor and the far stones. |
| Not touched | UNDERSONG (draws and sounds as main's whatever the look), every sound of the music room, the Attic, every word, every rule of play. |

Sheets of every part, both winter looks beside the classic one: docs/reports/winter/ (a-course, b-cave, c-deco, d-road,
e-juicebloom, f-sling).

## What a winter look changes beyond pictures

Only the tunes. A carol has other notes than the tune it stands for, so on CRYSTAL ROAD the notes to play are the
carol's (their number differs a little: tests/run_arcave.sh road prints both charts), and a best score kept from a
tune stands beside the carol in its place. The keys play a carol's seven notes where they played a tune's five.
Tempos, lengths, modes, hearts, tickets and every rule are the same. With BLACK OPAL or SLOW GLASS chosen the tunes
are the game's own again, note for note. The carols follow the look: there is no line of their own for them.

One more thing a player can see: the winter files of the machines and instruments say **main's version and 100 more** on
an FM-1 (CRYSTAL ROAD 101, GLOW CAPS 104, THE SPRING 102, THE CASCADE and MOTH LANTERN 103). That is what lets an FM-1 that already holds main's files take the winter ones (below).

## Sizes (the FM-1, 2026-12-22)

    main's 0.33.3 (the base)     577,712 B of 581,564 (3,852 free)
    the winter firmware          581,420 B (144 free): both pairs of looks and both sets of tunes are in it
    RAM (.data + .bss)           97,668 B of 98,304, the pool 342,688 of 344,064: main's
    CRYSTAL ROAD 27,096, JUICE WORKS 23,604, NIGHT BLOOM 16,976, SLING BELLS 22,220, GLOW CAPS 10,708, SERPENTINE 20,228,
    THE SPRING 15,432, THE DRUM MILL 22,876, THE CASCADE 22,692, MOTH LANTERN 22,036 B, each of a slot's 40,960

The skin on 0.33.3 was 29,364 B too large. Two things, in the winter build only, make it fit:

- **No copy of NIGHT BLOOM inside the firmware** (ac_slots.h MACH_BUILTIN 0; 16.4 KB). main carries one for installs from
  the Firmware Hub, which bring no machines. The winter skin is never there: its installer loads NIGHT BLOOM as a file.
  With every machine taken off, the third ledge is an empty cabinet, where main's still has NIGHT BLOOM.
- **The compiler's inlining threshold 27, main's 35** (tools/build.py; 16.8 KB). Compared by machine code: the audio
  interrupt, the voices, MUTABLE's blocks and the pixel fills have the same instructions; helpers of drawings, menus,
  saves, the start of a note and the keyboard scan are kept once instead of copied (as docs/STRESS-30.md on the branch
  `stress-30` found for 30). Its speed on a real FM-1 is not measured.

## Checks

    tests/winter_same.sh [--device]   with -DAC_WINTER=0 every source is the base's after the preprocessor; --device: the
                                      FM-1 image built so is the base's byte for byte (577,712 B)
    tests/winter_classic.sh [quick]   played, thirty runs: BLACK OPAL inside the winter firmware gives main's screens,
                                      sound and lines; FROST OPAL gives main's sound and lines wherever no tune plays,
                                      and main's lines but the tune's where one does
    TRACK=n tests/run_arcave.sh wn_song 4 7     the jukebox on carol n in the cave; the log has every note of its melody

The suite (tests/run_arcave_tests.sh), 2026-12-22: with the skin on, 16 of its tests fail because they are written to a
tune's exact notes, its key or main's exact screens, and a carol sounds in the tune's place: rollmusic, keepsong, keys,
road, octbloom (and each one's _wide), dishq_test, mz_test, ms_m4_test, serp_test, sling_test, glow_test. With WINTER=0
in front all of them pass. Any other failure is a fault.

Known and left: on CRYSTAL ROAD's result card with a carol playing, four of the quietest fading voices are taken over
at one moment (main: none there); and in a test scene that keeps the title's tune under the rings (juke.txt: never so
in the game) SILENT NIGHT's longer notes take over more voices than main's tune does.

## The site

Ben, 2026-12-22: "give the github page the winter treatment to match", and none of it pushed. The home page and its
sister pages (web/site, web/emu, web/install, web/link) in winter. No visible word, link or script of theirs is changed:
the six translations look a text up by its exact English, so a changed word would stay English in all of them.

- **web/site/winter.css**, one file linked after each page's own style: the winter skin's colours in place of the opal
  ones, a string of lights under the top bar, snow lying on the buttons and along the foot.
- **web/site/winter.js**: the game's own flakes falling behind the page (over the text's column only faint dots). Only on
  the home page, the questions and LANGUAGES: not on the game's page, nor where an FM-1 is timed or sent something.
  With reduced motion asked for, the flakes and the lights stand still.
- **The home page**: snow and lights on the drawn FM-1 (the group "winter" in its svg), snow on the name (the name
  itself stays all white), and the pictures' descriptions for screen readers say what the winter pictures show.
- **The pictures**: every one is taken again from the winter game by **tools/winter_page.py [NAME ...]** (about a minute
  and a half for all; needs Pillow), in the place and size of main's. The art that is no screen (key art, trail, mark,
  the shared link's picture, the lights) is drawn by **tools/winter_art.c** with the game's own functions. UNDERSONG has
  no winter look, so its three screens are main's.

## Building it, and putting it on an FM-1

    ./build.sh                        the FM-1 image (build/fm-arcave.fwsc), winter in it
    python3 tools/winter_mm.py        the machines' and instruments' files and their catalogue, at main's versions + 100
    web/emu/build.sh 0.33.3-winter      the browser game
    tools/winter_site.sh [OUT]        all of that and the site's pages: the test site (build/site-winter), for this
                                      computer only: python3 -m http.server 8886 --bind 127.0.0.1 -d build/site-winter
    tools/winter_film.sh OUT.mp4 SCRIPT [-DDEFINE ...]     a film with sound of a script played (macOS)

**On an FM-1:** install from the test site's install page (http://localhost:8886/install/). An FM-1 that holds main's
machines or instruments is sent the winter files (their versions are 100 higher) in the same go: the
install's own plan does it (checked with web/lib/install_flow.js and the built catalogue). **Back to main:** install
main's firmware as ever. The winter files stay in their places and draw the game as it always was there (main's
firmware never says "winter"); to have main's own files back, EMPTY THIS SLOT on main's MACHINES page and load them.
The save is main's save, either way: the winter firmware adds nothing to it (the two winter looks are the look's
numbers 0 and 1; main reads them as BLACK OPAL and SLOW GLASS).
