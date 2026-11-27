# The wide picture: BIG SCREEN as wide as the device

Ben's wish (2026-11-27): BIG SCREEN should adjust *"to the aspect ratio of the device using the emulator - rendering
in the left and right sides of the image. So rendering what the real fm-1 can't."*

The browser game is the FM-1's own source compiled once more (`web/emu/web_host.c` includes `firmware/src/arcave`).
So the wide picture is not a second firmware: it is the same source, built with a margin at each side of the FM-1's
240 columns, and the page shows as much of that margin as the window has room for.

**None of this is in the FM-1's image.** The FM-1 build before and after this work is the same file, byte for byte:
509,144 of 581,564 B, SHA-256 `1507d389…c796`, built 2026-11-27 with all of wave 6's uncommitted work in the tree.

The design (the margin, the two rules, 21:9 at most, upright phones square) was decided in the plan's section
"Wave 7" (`fm-1 arcave/next-round-prompts.md`). O15 (2026-11-27) built the core and the opening as its proof; O16 to
O19 fill the remaining screens. Choices made while building are listed in [Choices to overrule](#choices-to-overrule).

| | |
|---|---|
| ![the course at 21:9](wide/course-2-21x9.png) | ![the same moment as an FM-1 shows it](wide/course-2-fm1.png) |
| **21:9** (margin 160). The teal ticks above and below mark the FM-1's own 240 columns. | **The FM-1** (margin 0): the same moment, the same pixels as the middle of the wide one. |

The pictures in `docs/wide/` are rebuilt by `sh docs/wide/make.sh` (the opening played by `docs/wide/roll.txt` at
margin 0, 93 for 16:9 and 160 for 21:9, and in the look SLOW GLASS at 21:9 by `roll_glass.txt`; `sheet-*.png` has
every moment of it). The places you walk through (O16: the cave, the gift shop, the tunnel, the music room) are taken
from the tests' own scripts at the moments `docs/wide/places.txt` names: `NAME-16x9.png`, `NAME-21x9.png` each, and
`sheet-places-fm1.png`, `-16x9.png`, `-21x9.png` all of them (see [The places](#the-places-o16)).

---

## The two rules

**Rule 1, the centre.** With any margin, the middle 240 columns are pixel for pixel what margin 0 draws. Nothing is
laid out again; the sides are extra. Score lines, boxes, signs and words stay where they are on the stage.

**Rule 2, view only.** The margin changes what is drawn, never what happens. No physics, timing, random number, save
byte, sound or MIDI message may depend on it. Where the game uses "off the screen" to decide something, that
decision keeps using the stage. UNDERSONG between a wide browser and an FM-1 stays in step because of this.

Both are checked on every script test by the `wide` area of the test suite (below).

---

## The core (`firmware/src/arcave/ac_base.h`)

| | |
|---|---|
| `AC_MX` | the widest margin the build allows: 0 unless the build defines it (the FM-1, the host tests); 160 in the browser (`web/emu/build.sh`, `build_local.sh`: `-DAC_MX=160`) |
| `AC_FBW` | a row of the picture: `AC_W + 2 * AC_MX`. `fb_px`, `fb_prev` and the bands sent to the screen are rows of this length |
| `ac_mx` | the margin in use now, 0..AC_MX, set by the page (`web_wide(m)` → `ac_wide(m)`); with `AC_MX` 0 it is the constant 0 |
| `vx0()`, `vx1()` | the left edge of what is drawn (`-ac_mx`) and one past its right edge (`AC_W + ac_mx`). `AC_W` stays the stage's width |
| `FBP(x, y)` | the picture's pixel at stage `(x, y)`, for code that writes pixels itself; x may be `vx0()..vx1()-1` |
| `AC_SIDES()` | a scene says, each frame it draws, that it filled its sides. A frame without it gets black sides (`ac_present`) |
| `AC_SIDES_OFF()` | a page over the whole stage (a sheet, the profile's pages, the languages card) says the scene under it no longer fills the sides |
| `gclip_side(x)`, `gclip_x(a, b)`, `gclip_xall()` | (wide build only; nothing on the FM-1) keep drawing to the side `x` is in, to columns `a..b-1`, or to the whole picture again |

Every drawing call (`gp`, `ghl` and all built on them) clips to `vx0()..vx1()` instead of `0..AC_W`. `gclear`,
`gfade`, `gveil` and `gzoom` work on the whole picture. `ac_present` sends the whole row in the wide build; the page
crops the middle `240 + 2 * ac_mx` columns of it (`web_screen`, `web_screen_w`).

The primitives keep their FM-1 code word for word under `#else` of `#if AC_MX`: an expression that means the same can
still come out of the compiler in another order (the first try of this moved 19 bytes in `pl_two`).

---

## How a screen fills its sides

1. **Say so.** Call `AC_SIDES()` in the scene's draw function (the course does it at the top of `intro_draw`).
   Without it the sides are black, whatever was drawn there.
2. **Columns that stand alone** (a sky row, the ground filled under a line): run the loop from `vx0()` to `vx1()`
   instead of `0` to `AC_W`, and write through `FBP`. Keep the stage's own loop exactly as it was if it reads a
   neighbour (below): the FM-1 build must come out the same.
3. **Lines joined column to column** (the course's rim, its coloured seams, the far hills' line): the stage's loop is
   left alone, and the sides get their own loop after it, under `#if AC_MX`. Each side column is joined to the one
   *nearer the stage* (the left side runs from column 0 outward). That way column 0 and column 239 are drawn exactly
   as at margin 0, and the line still meets itself across the edge.
4. **Things looked for by where they are** (mushrooms, props, pads, signs: a `x0 .. x1` test in world x): look as far
   as the picture reaches, `wx0 .. wx1`. One the stage itself leaves out is drawn **kept to its side**
   (`WSIDE` in `intro_draw`, `gclip_side`): without that, a thing culled at margin 0 but drawn wide could reach a
   few pixels into the stage, and rule 1 breaks. `gclip_xall()` after the loop.
5. **Things placed on the screen, not in the world** (stars, confetti): add more for the sides under `#if AC_MX`,
   placed over the whole `AC_MX` and only shown as far as `ac_mx` reaches, so they do not move when the margin
   changes. Keep them to their side.
6. **Curtains, fades and flashes** cover `vx0() .. vx1()` (the race back's iris curtain, the teleport's beam).
7. **Never decide anything from the edges.** A cull, a spawn, a "has it left the screen" that changes the game stays
   on the stage. Only drawing reads `vx0()`, `vx1()` or `ac_mx`.
8. **Touch.** Places stay in stage coordinates; a place that is "the whole screen" may run `vx0()` to `vx1()` (the
   course's roll and swipe do). `TCH_AT` is nothing on the FM-1, so this costs no byte there.
9. **Prove it.** Build the FM-1 image (`./build.sh`) and compare its SHA-256 with the one before; run the screen's
   tests with the wide check (`sh tests/run_arcave_tests.sh wide`, or one test: `WIDE=160 tests/run_arcave.sh NAME`).

---

## The browser

- `web/emu/web_host.c`: `web_wide(m)` sets the margin and has the next picture sent whole; `web_screen_w()` is the
  picture's width (240 + 2 * margin) and `web_screen()` hands the page exactly that many columns (at margin 0 the
  same 240 x 240 as before, so every older test reads it unchanged). `web_rock_picture` (the SAVES page) still gives a
  240 x 240 picture.
- `web/emu/worklet.js`: `"wide" { m }` in, `fbw` (the width) with every picture out; `"load"` takes `wide` too.
- `web/emu/panel.js`: works out the margin from the room the screen has, as its styles lay BIG SCREEN out:
  `clamp(round((240 * w / h - 240) / 2), 0, 160)`, with `w x h` the room between the knob columns (or the whole window
  in FULL SCREEN), worked out when BIG SCREEN opens, on every resize and on FULL SCREEN; 0 outside BIG SCREEN and in an
  upright window. The canvas is as wide as the picture (`--ar`), and fingers are still told in the FM-1's 240
  columns: in a side, below 0 or past 239. Rings and outlines are drawn in the same columns.
- `web/emu/index.html` passes the margin on and hands `screen(fb, fbw)` the picture.

At 1600 x 900 BIG SCREEN is 462 x 240 (margin 111), at 1280 x 800 412 x 240; in FULL SCREEN on a 16:9 screen 426 x 240;
a 21:9 window or wider gets 560 x 240.

---

## The tests

- **The `wide` area** (`sh tests/run_arcave_tests.sh wide`): every game test of the other areas again, named
  `NAME_wide`, with `WIDE=160` handed to `tests/run_arcave.sh`. That plays the script twice, in its normal build
  (margin 0) and in the wide build (`-DAC_MX=160`, margin 160), and `tests/wide_check.py` compares them: the middle
  240 columns of every screen it took, the whole log (every MIDI message out, every save with a sum of its bytes, the
  game's own lines) and the sound, byte for byte. In the whole suite it runs after the other game tests.
- `tests/host.c`: a build with `-DAC_MX=M` draws margin `WIDE` (the environment; 0..M, default M) and writes its
  screens `240 + 2 * WIDE` wide. Every save line now ends `, sum xxxxxxxx` (the bytes saved), in every build.
- `tests/panel_test.mjs`: BIG SCREEN at 1600 x 900 is wider than 240, in its own proportions, using the room it has; a
  click in the left side reaches the game below 0; leaving BIG SCREEN gives the margin back as 0; at 375 x 740 the
  picture stays 240 square. The touch tests (`panel_test`, `touch_page_test`) place their fingers in the wide canvas.

---

## What each screen shows at its sides (2026-11-27, after O15)

| Screen | Sides today | Who fills them |
|---|---|---|
| The title (dark theme: the night sky, its stars into the sides; light theme: the background) | **filled** | O15 |
| The wake, the roll, the course, the race back and its curtain, the hollow behind the start, the mountain | **filled** | O15 |
| The settings (GLO) over the course | the course, veiled as the stage is | O19 may keep it |
| The controls lesson (HOME on the course), any sheet, the profile's pages and the shop, the languages card | black | O19 |
| FX over the course | the course, without the effect (FX works on the stage) | O19 |
| The cave, dark and lit: its ledges and machines, the room up on the left with the gift shop's stall and the door, the tunnel, going in at the door or down the well | **filled**: more of the cave; rock past its two ends | O16 |
| The gift shop's page (UPGRADES), its shutters opening, a thing bought | **filled**: its shutters, folded back into the sides | O16 |
| The jukebox's lamp and dish | black | O19 |
| The music room's hall, and the rings that open it as Rock comes in | **filled**: more of the hall; rock past its walls; dark outside the rings | O16 |
| THE POOL, ROOTS, CRYSTAL SEAM, THE GEODE | **filled**: the head's line and the strip on to the edges; each its own background (below) | O16 |
| MUSHROOM RACK, an instrument loaded into a place (mi.h) | the head's line and the strip on to the edges; plain background (the rack's shelf, a loaded one's own picture stay on the stage) | O16 (frame); O19 or O17 may add more |
| The music room's lessons (HOW TO PLAY), HOW IT WORKS's topics | black | O19 (`ac_rtutor.h`) |
| CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM, a loaded machine, their lessons | black | O17 |
| UNDERSONG: the well, every place and opening, ONE VOICE, POTION CHOIR's lesson | black | O18 |
| The teleport | its beam over the whole picture until the room comes; then the hall's | O15, O16 |
| Loading, waiting and banner boxes | black (boxes stay in the middle by rule 1) | O19 |
| PLAY WITH MY FM-1 (the browser side) | as the screen being played | O19 |

Nothing shows anything left from an earlier screen: a scene that does not say `AC_SIDES()` gets black sides every
frame.

---

## The places (O16)

O16 (2026-11-27) filled the places you walk through. These worlds are wider than the screen already, so the sides show
more of them; where a world ends, its rock goes on past the end as drawing only (the cameras' limits and where Rock
can go are as they were). Every piece is under `#if AC_MX`, in the order the recipe above gives.

| | |
|---|---|
| ![the lit cave at 21:9](wide/cave-lit-21x9.png) | ![the music room's hall at 21:9](wide/hall-21x9.png) |
| ![CRYSTAL SEAM at 21:9](wide/seam-21x9.png) | ![the gift shop's page at 21:9](wide/shop-21x9.png) |

- **The cave** (`ac_cave.h`, `cave_draw`): its roof, mushrooms and their light, the floor (whole world columns of 4,
  as the stage's), each ledge (joined on from where the stage's pieces start and stop), the walls, the door outside,
  the gift shop's stall (`cave_shop`) are looked for as far as the picture reaches; the ones the stage leaves out are
  kept to their side. Rock (`cave_rock_sides`, `wide_rock`) fills what is not cave: left of the room up on the left,
  under that room's floor left of the cave's wall, right of the right wall, with the tunnel cut through it once it is
  mended. The power coming back flashes the sides too; touch rolls Rock from anywhere in the picture.
- **The gift shop's page** (`ac_shop.h`, `shop_sides`): the two shutters that slide apart as it opens stand folded
  back in the sides (panel, slats, the coloured edge at the stage where the opening ends); the head's line runs on
  across them; a thing bought veils and flashes the sides too. The profile's other pages (NAME, hello, the card) stay
  black: they are O19's.
- **The music room's hall** (`ac_hall.h`, `room_draw_in`): its roof of crystal teeth, its floor, the stations (and a
  friend on one, `rn_rocks_draw`), more confetti at the sides when all seven chimes ring; rock past its two walls
  (`hall_rock_sides`); the rings that open the room as Rock comes in keep the sides dark outside them.
- **The instruments** (`ac_room.h`: `rm_head`, `rm_knobs`, `ri_strip`; `mix_draw`; `rn_draw`'s bar): the head's line
  and the knobs' strip run to the picture's edges. Each its own background: **THE POOL** plain (its pool is all on the
  stage); **ROOTS** (`roo_sides`) its roof on outward, bare roots with nothing on them bent by the same wind, the wind's
  streaks; **CRYSTAL SEAM** (`sea_sides`) the rock and its seam on with the same slope, its strata and its coloured
  line; **THE GEODE** (`ge_sides`) small crystals in the far wall, glinting as the geode sounds.

**Where the design did not fit.** The cave's camera can show the dark past the cave's end on the stage itself (at the
tunnel's end, and up in the room on the left): the stage has no rock there, and by rule 1 it cannot get any. Rock
starting full in the side would meet that dark with a hard edge at the stage's border, so there (and only there) the
rock comes in over the 32 columns nearest the stage. A tooth or two of the roof that the stage's own loop draws just
past a wall can show over the rock at the edge of a side; the stage's loop is left as it is.

---

## Choices to overrule

The plan's own (Fable's): score lines and boxes stay in the middle; 21:9 at most; fixed screens get their background
continued, not new content; no switch: wide is what BIG SCREEN does.

Made while building O16 (mine):

- **Rock past a world's end** is a faint fill of the place's line colour with strata every 8 rows, broken here and
  there; lit as the cave is (dimmer before the power is back), the hall's always lit.
- **The gift shop's sides are its shutters**, folded back, rather than the cave behind the page.
- **Background only, nothing to play, in the instruments' sides:** bare roots without pods, crystals in the geode's far
  wall, the seam's rock. A pod, a stone or a crystal you could play is never in a side.
- **THE POOL's sides are plain**: rings round the pool would be cut at the stage's edge.
- **A station's button plate seen in a side** can be touched, as on the stage.

Made while building O15 (mine):

- **Black, not the background colour,** for a screen that does not fill its sides yet. A colour taken from the
  screen's edge would streak wherever something crosses the edge; black is what the square BIG SCREEN showed before.
- **The FM-1's columns are marked** in the pictures in `docs/wide/` (teal ticks), not on the screen.
- **The night sky's stars** in the sides are their own, as thick as on the stage; the melody's stars (the roll's
  music) stay over the stage, where they are placed.
- **A sheet, the profile's pages and the languages card black out the sides** of the course under them; the settings
  veil the course's sides with the stage.
- **FX** stays on the stage for now.
- **The PPMs of a wide test** are written as wide as the margin; the margin-0 build's are unchanged.
- **Save lines in the host's log** carry a sum of the bytes saved, in every build (so the wide check can compare
  saves); every older test's grep still finds its line.

---

## Not verified

- Only in this Mac's headless Chrome and the host build: no phone, no iPad, no Safari, no real 21:9 monitor.
- The look SLOW GLASS was looked at in pictures (`docs/wide/*-glass-21x9.png`), but no test script plays in it: the
  wide check covers the look BLACK OPAL only.
- UNDERSONG between a wide browser and an FM-1: rule 2 holds by the wide check's logs and sound on every script, and
  UNDERSONG's places draw no sides yet; the two-browser test at different margins is O18's.
- O16's places: in the host build's pictures and the wide check only; not looked at in a browser at a real 16:9 or
  21:9 window, not touched in a side (a station's plate, the roll), not in the look SLOW GLASS, not with friends in the
  room (a friend's Rock in a side is drawn by the same code as on the stage, untried).

---

## Where it is

`firmware/src/arcave/ac_base.h` (the core), `ac_art.h` (the sky), `ac_intro.h` (the title, the roll, the course),
`ac_deco.h` (`pfx_draw`), `ac_sheet.h` / `ac_shop.h` / `ac_menu.h` (`AC_SIDES_OFF`; FX on the stage through `FBP`),
`ac_mtutor.h` / `ac_potlesson.h` (pixels through `FBP`), `arcave.c` (the teleport); `web/emu/web_host.c`,
`worklet.js`, `panel.js`, `index.html`, `build.sh`, `build_local.sh`; `tests/host.c`, `tests/run_arcave.sh`,
`tests/run_arcave_tests.sh`, `tests/wide_check.py`, `tests/panel_test.mjs`, `tests/touch_page_test.mjs`;
`docs/wide/` (`make.sh`, `roll.txt`, `sheet.py` and the pictures). O16: `ac_cave.h` (`wide_rock`, `cave_rock_sides`,
`cave_ledge_piece`), `ac_hall.h` (`hall_rock_sides`), `ac_room.h`, `ac_roomnet.h`, `ac_seam.h` (`sea_sides`),
`ac_roots.h` (`roo_sides`), `ac_geode.h` (`ge_sides`), `ac_shop.h` (`shop_sides`); `docs/wide/places.txt` and
`places.py`.
