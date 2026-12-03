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
`sheet-places-fm1.png`, `-16x9.png`, `-21x9.png` all of them (see [The places](#the-places-o16)). The machines (O17)
the same way from `docs/wide/machines.txt`, with the test settings each needs (`CATCH`, `MOD`, `TVER`):
`sheet-machines-*.png` (see [The machines](#the-machines-o17)). UNDERSONG (O18) from `docs/wide/undersong.txt`, with
`DUO`, `CATCH`, `AT`: `us-*-16x9.png`, `us-*-21x9.png` and `sheet-undersong-*.png` (see [UNDERSONG](#undersong-o18)).
The menus, pages, lessons and the rest (O19) from `docs/wide/o19.txt`: `sheet-o19-*.png` (see
[Menus, pages and the rest](#menus-pages-and-the-rest-o19)). **`sheet-all-16x9.png` has every screen at 16:9 on one
sheet**, with what each shows, for reading through (`docs/wide/all.py`).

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
| `AC_SIDES_OFF()` | a page over the whole stage says the scene under it no longer fills the sides (no longer used since O19: every page fills its own) |
| `SIDE_RECT(y, h, c)` | (O17, in `ac_base.h` since O19) rows `y .. y + h - 1` across both sides, not the stage: a page's background, a band behind words |
| `AC_SIDES_BG(c)` | (O19) a page plain to the edges in `c`, and its sides drawn this frame; called before the page draws, so what runs past the stage's edges shows |
| `gfoot` | (O19) its cleared strip runs on across the sides in the wide build (`gfoot_framed` keeps it on the stage where the sides are a frame, the shop's shutters) |
| `gclip_side(x)`, `gclip_x(a, b)`, `gclip_xall()` | (wide build only; nothing on the FM-1) keep drawing to the side `x` is in, to columns `a..b-1`, or to the whole picture again |
| `g_ox` | (wide build only, O18) everything drawn moved this far along x; 0 except while a scene draws a side as the screen beside the stage (ECHO STEPS: `ew_side_run`) |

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
- `tests/duo_wide_test.mjs` (O18): UNDERSONG between two browser builds, one at margin 160 and one at 0, through a
  round of each co-op game; each also against a copy at margin 0 given the same (see [UNDERSONG](#undersong-o18)).

---

## What each screen shows at its sides (2026-11-27, after O19: every screen filled)

| Screen | Sides today | Who fills them |
|---|---|---|
| The title (dark theme: the night sky, its stars into the sides; light theme: the background) | **filled** | O15 |
| The wake, the roll, the course, the race back and its curtain, the hollow behind the start, the mountain | **filled** | O15 |
| The settings (GLO) over any scene, its ABOUT pages | **filled**: the scene, veiled as the stage is (`gveil` covers the whole picture) | O15, kept by O19 |
| The controls lesson (HOME on the course) and its ALL DONE card | **filled**: the page and its stars to the edges; the little course's ground and mushrooms on into the sides; the hands, going out, seen there | O19 |
| The sheets: the dish's song effects (a page over black), the scores and CRYSTAL ROAD's page of them | **filled**: black to the edges, the page's two rules across; the scores veil the scene's sides with the stage | O19 |
| The profile's pages (NAME YOUR ROCK, HELLO, the card), the languages card | **filled**: plain to the edges in the page's background; HELLO's confetti flies on into the sides; the card fades in over the sides with the stage | O19 |
| FX over any scene | **filled**: every effect over the whole picture (below) | O19 |
| The cave, dark and lit: its ledges and machines, the room up on the left with the gift shop's stall and the door, the tunnel, going in at the door or down the well | **filled**: more of the cave; rock past its two ends | O16 |
| The gift shop's page (UPGRADES), its shutters opening, a thing bought | **filled**: its shutters, folded back into the sides | O16 |
| The jukebox's lamp, its hint page, the light that opens it, the dish, its welcome, recording | **filled**: the room cleared to the edges; the light and the bloom run on into the sides | O19 |
| The music room's hall, and the rings that open it as Rock comes in | **filled**: more of the hall; rock past its walls; dark outside the rings | O16 |
| THE POOL, ROOTS, CRYSTAL SEAM, THE GEODE | **filled**: the head's line and the strip on to the edges; each its own background (below) | O16 |
| MUSHROOM RACK, an instrument loaded into a place (mi.h) | **filled**: the head's line and the strip on to the edges; plain background. The rack stands on its own legs on the stage; a loaded instrument is kept to the 240 columns (O19, as a machine without `MMF_SIDES`) | O16, O19 |
| The music room's lessons (HOW TO PLAY), HOW IT WORKS's topics | gone with the lessons (R1, 2026-12-03); the Hat (`ac_rhat.h`) draws over the room as it is, in the 240 columns, not yet looked at wide | O19, R1 |
| CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM, their cards, REC's box and the HOME box over them, the tickets | **filled**: each its own background (below) | O17 |
| Their lessons (HOME in a machine), JUICE WORKS' opening | **filled**: the page plain; the scene's own drawing past its edges; the pipe, the floor, the counter, the stars on | O17 |
| A loaded machine (mm.h), its HOME page of words | **filled**: by the machine if it says `MMF_SIDES` (GLOW CAPS does); else plain, in its background | O17 |
| CRYSTAL ROAD's page of scores (EDIT) | **filled**: the scene veiled to the edges, as the stage | O19 |
| UNDERSONG: the waiting screen down the well, the list, the cards, every place and opening, ONE VOICE, POTION CHOIR's lesson, the results, the finale, someone gone | **filled** (below) | O18 |
| The teleport | its beam over the whole picture until the room comes; then the hall's | O15, O16 |
| The banner, the dialogue box, REC's and HOME's boxes, the battery | over the scene's own sides; the boxes stay in the middle by rule 1 | O19 |
| The start cards' foot (REC), every foot line (`gfoot`) | **filled**: its strip runs on across (NIGHT BLOOM's REC plate no longer ends at the stage) | O19 |
| PLAY WITH MY FM-1 (the browser side) | as the screen being played: the page loads the game with the margin in use (`index.html`, `"load"`), the same wide picture. The FM-1 itself shows ON THE COMPUTER at its own 240, unchanged | O19 (read, not played) |
| Someone gone (UNDERSONG) | **filled**: veil and bars across; a test now reaches it (`GONE=`, `duogone`) | O18, O19 |

Nothing shows anything left from an earlier screen: a scene that does not say `AC_SIDES()` gets black sides every
frame. After O19 every screen in the game says it. Black that is left is the screen's own: BLACK OPAL's background is
black, so a plain page there has black sides by right (in SLOW GLASS the same pages are its dusk blue to the edges);
the race back's iris curtain is black outside its ring across the whole picture; the FM-1's own ON THE COMPUTER
screen is never wide (it is the FM-1's).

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
  kept to their side. What is not cave stays empty and dark (Ben, 2026-11-29: the rock that
  filled it, left of the room up on the left and right of the right wall, is gone; so is the music room hall's). The power coming back flashes the sides too; touch rolls Rock from anywhere in the picture.
- **The gift shop's page** (`ac_shop.h`, `shop_sides`): the two shutters that slide apart as it opens stand folded
  back in the sides (panel, slats, the coloured edge at the stage where the opening ends); the head's line runs on
  across them; a thing bought veils and flashes the sides too. The profile's other pages (NAME, hello, the card) stay
  black: they are O19's.
- **The music room's hall** (`ac_hall.h`, `room_draw_in`): its roof of crystal teeth, its floor, the stations (and a
  friend on one, `rn_rocks_draw`), more confetti at the sides when all seven chimes ring; past its two walls empty
  dark; the rings that open the room as Rock comes in keep the sides dark outside them.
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

## The machines (O17)

O17 (2026-11-27) filled the machines. Their screens are fixed at 240, so the sides continue each one's own background
and play stays in the middle. `mach_draw` says `AC_SIDES()` for all of them; `SIDE_RECT(y, h, c)` (rows across both
sides, not the stage) and `side_at(i, salt)` (the i-th thing placed over the widest side, odd ones right) are in
`ac_mach.h`, nothing on the FM-1.

| | |
|---|---|
| ![CRYSTAL ROAD at 21:9](wide/road-21x9.png) | ![JUICE WORKS at 21:9](wide/juice-21x9.png) |
| ![NIGHT BLOOM's start card at 21:9](wide/bloom-card-21x9.png) | ![GLOW CAPS at 21:9](wide/glowcaps-21x9.png) |

- **CRYSTAL ROAD** (`road_scene`; `road_sides_sky`, `_ground`, `_row`, `_air`): the sky and far hills go on by
  themselves (O15's `sky_draw`, `far_layer`); the ground and the horizon's line in the song's colour on to the edges;
  the roadside row the stage draws runs on into the sides as it comes near (drawing past 240 is simply seen now); a
  second row of the song's things farther out on the whole beats (mushrooms, CRYSTAL STEPS' crystals, ROLL ON's rock
  friends), only ever in a side and fading in from its edge so nothing is cut there; the JUKEBOX SONG's stars, SPORE
  DRIFT's spores and MYCELIUM NIGHTS' fireflies in the sides too; the keyboard's band on to the edges; a miss's flash
  over the whole picture. The cards' veil covers the sides (`gveil`); the words stay in the middle.
- **JUICE WORKS** (`juice_sides`): more cellar wall and its slow bubbles, the main pipe on to the edges with a joint
  and a bracket every 48 px, the floor's two lines. A new order now visibly comes along the pipe out of the left side.
- **NIGHT BLOOM** (`bloom_sides`): its start card's night from deep blue to plum on to the edges, two soft lights a side
  90 px and more out, its twinkling stars; in a game the night sky (`sky_draw`) and the same lights, very faint, so a
  spore is never taken for one. Spores come in from past the corners, so in a wide picture they are seen earlier, in
  the sides (drawing only: where they are is the game's, rule 2).
- **Over any of them**: REC's box and the HOME box dim the sides with the stage; the tickets' veil covers them.
- **The lessons** (`mtutor_draw`, `ac_mtutor.h`): the page plain to the edges; what the little scene draws past its
  edges shows (the road's mushrooms); the juice lesson's pipe and floor, the bloom lesson's stars on; each demo's
  fade-in and YOUR TURN's band (`tp_overlay` in `ac_tutor.h`, shared with the other lessons) across the whole picture.
  JUICE WORKS' opening: its counter on to the edges; the shop slides away into the left side.
- **A loaded machine** (`ac_mmrun.h`, `mm.h` `MM_REV` 2): the firmware first fills the sides in the machine's background
  (`MMC_BG`). A machine whose header's `flags` say `MMF_SIDES` is told the margin (`c->mx`, 0..160; edges `MM_VX0(c)`,
  `MM_VX1(c)`) and draws its sides itself; one without it (every machine built before) is told 0 and kept to the 240
  columns (`gclip_x(0, AC_W)` around its `draw`), so its sides stay plain whatever it draws. Its HOME page of words is
  plain to the edges. **GLOW CAPS** (version 2) draws its background, its spores (as many again a side, placed over
  160) and the ground its caps stand in on to the edges; the caps and Rock stay in the middle.

**mm.h.** `MM_API` stays 1 and `MM_REV` (new, the header's own revision) is 2. `c->mx` took the byte after `tsize` and
`flags` the byte after `per_ticket`, both spare and always 0 until now; an FM-1, and every firmware before, says 0 sides,
which is right. Raising `MM_API` instead would have changed the FM-1's image (its number is in the image) and made every
FM-1 with 0.29 refuse every machine built from now on, for a fact they already answer rightly. GLOW CAPS went from version
1 to 2 by the version rule (its picture changes in a wide BIG SCREEN): `tools/mm_build.py`'s catalogue says 2, so the
MACHINES page offers it as an update to a slot holding 1.

**Tests.** The machines' scripts all pass the `wide` area's check. `tests/wide_mm.sh` (area machines) plays GLOW CAPS'
script both ways at margin 160 and reads the sides (`tests/wide_sides.py`): version 2 draws them on its own screens
(HOME's page of words is plain); with `TVER=1` (GLOW CAPS as built before: the firmware is handed its header without
`MMF_SIDES`, as every machine built before) every side is one colour, and the middle is the same as at margin 0. A test
build's default loaded version is now GLOW CAPS' 2 (THE SPRING's stays 1); `machver` checks VERSION 2. (Since 2026-12-01 GLOW CAPS is
version 3, the holding game: the same sides, with its roof drawn on to the edges too; `machver` checks VERSION 3.)

**Where the design did not fit.** The plan asked for `mm.h`'s version to be raised: that would change the FM-1's image
and break loading on FM-1s out there, so `MM_REV` was added instead and `MM_API` kept (above). The start cards' foot (REC)
is a dark plate on the stage only, so it ends at the stage's edge over NIGHT BLOOM's coloured night; boxes stay in the
middle by rule 1. NIGHT BLOOM's arrows to its knobs point at the stage's edges, not the picture's.

---

## UNDERSONG (O18)

O18 (2026-11-27) filled UNDERSONG. `duo_draw` says `AC_SIDES()` for every screen of it: they all start from the well's
rings rising out of the dark (`du_bg`), which go on into the sides by themselves, and each place draws its own sides over
them. Every piece is under `#if AC_MX` (or a `SIDE_RECT` beside the stage's own line, nothing on the FM-1).

| | |
|---|---|
| ![ECHO STEPS at 21:9](wide/us-echo-21x9.png) | ![TWIN ROAD at 21:9](wide/us-road-21x9.png) |
| ![NOTE RALLY at 21:9](wide/us-rally-21x9.png) | ![ONE VOICE's opening at 21:9](wide/us-voice-open-21x9.png) |

- **Waiting for a friend, falling down the well** (`du_fall`): the rings come on past the camera into the sides (four
  more, fading, kept to the sides); the dark band behind each page of words runs to the edges.
- **The list, the cards, the results, the finale**: the well's rings; the foot's strip (`DU_FOOT_SIDES`) to the edges;
  the finale's notes rise in the sides too. **Someone gone**: its veil and red bars across the whole picture.
- **POTION CHOIR** (`du_potion`): the well's rings; nothing to pour on is ever in a side. Its opening (`po_well`,
  `po_intro`): the well's bricks on into the sides brick for brick; in the choir's cavern the roof and its stalactites,
  the ledge and the floor with its moss on. Its lesson (`pl_draw`): the page plain to the edges, as the machines'
  lessons; the scenes of the game's own size keep the rings.
- **TWIN ROAD** (`rd_land`): the road is wider than the stage at its foot and simply goes on; beside it, fields with
  furrows running to where the road does, the horizon, the road's bands on across them as the beats come, and a crystal
  a side each beat, nearer the road and farther out by turns. All of it comes in from the stage's edge over 56 px.
- **ECHO STEPS** (`du_echo_world`, `ec_intro`): each side is the screen beside the stage, drawn by the scene itself
  with the camera `AC_W` along and everything moved back by `g_ox` (`ew_side_run`): the chasms before and after with
  their ledges, stones, mushrooms, the rocks and the Echo when they are there, the family on the last ledge. The far
  layers (stalactites, glow-worms, mist, motes) repeat across the screen, so they are drawn on as they are
  (`ew_back_sides`), not as another screen. What is said, the marks and the keys stay on the stage.
- **ROCK-OFF** (`du_field`): the line the notes are played on, to the edges; the rings.
- **NOTE RALLY** (`rh_hall`, `rh_floor`): the giant's hall, its pillars every 73 px and its floor on; pebbles from the
  roof over the sides when the note drops. Its opening (`ra_corridor`, `ra_intro`): the corridor's carved rings, lamps
  and floor on; the dark before the light, and the fades, across the whole picture.
- **ONE VOICE** (`hm_tunnel`): the tunnel's side walls on past x -54 and 294 (there they are all there is, top to foot);
  its ribs go on by themselves; the band behind its words, and the dark, across. Its opening's pool (`hm_pool_sides`):
  the cave wall, stalactites and glow-worms both ways; the shore the rocks sit on, with two more mushrooms, on the left;
  the pool and its ripples on the right; the warm light from down the tunnel on into the right side.
- **The openings' titles and SKIP** (`dw_title`, `dw_skip`, `hm_title`): their bands to the edges.

**Rule 2 with two players.** Every UNDERSONG script passes the `wide` area's check (one player and a friend in the
host build). `tests/duo_wide_test.mjs` (area undersong; the browser build, `build/emu-catch`) plays two of them wired
together, A at margin 160 and B at margin 0, through one whole round each of POTION CHOIR, TWIN ROAD, ECHO STEPS, NOTE
RALLY and ONE VOICE (their openings and POTION CHOIR's lesson as they come): A and B end every game on the same score,
stars and state. A second pair, A' and B' both at margin 0, is given every press, turn and moment the first is; A must
end as A' did and B as B' (the same score and state, every MIDI message in the same order, the same sound sample for
sample, the same save bytes). It takes about ten seconds. Pictures of A in `build/host/duowide-*.ppm`.

**Where the design did not fit.** TWIN ROAD's land: on the stage the road stands over the well's rings, with no land
beside it, and by rule 1 the stage cannot get any; land starting full at the stage's edge would be a hard edge, so it
comes in over 56 px from the edge, and in the look BLACK OPAL its ground colour is near black, so the fields are
drawn from the moss colour instead. POTION CHOIR's sides are the well's rings only: the game screen has no cavern on
the stage to continue. ECHO STEPS needed one thing in the core, `g_ox`, so a side could be drawn as a screen of its own
with every cull and limit the scene already has; nothing else uses it.

---

## Menus, pages and the rest (O19)

O19 (2026-11-27) filled every screen left: the menus and lists stay in the middle with their background continued to
the sides, the scenes are filled like the course, and fades, flashes and FX cover the whole picture. Every piece is
under `#if AC_MX` or a `SIDE_RECT` / `AC_SIDES_BG` beside the stage's own line, nothing on the FM-1.

| | |
|---|---|
| ![the controls lesson at 21:9](wide/controls-21x9.png) | ![a music room lesson at 21:9](wide/room-lesson-21x9.png) |
| ![the light opening the jukebox at 21:9](wide/lamp-bloom-21x9.png) | ![FX MOSAIC at 21:9](wide/fx-mosaic-21x9.png) |

- **The jukebox** (`ac_juke.h`): the lamp, its hint page and the dish clear the whole picture (`gclear`) and say so;
  the lamp's light, the bloom that turns it into the dish, the dish's glow and the welcome reach the sides by
  themselves.
- **The controls lesson** (`ac_tutor.h`): the page and its stars (`tu_side_stars`, placed over the widest side) to
  the edges; the little course's ground (`tu_ground_sides`, joined piece by piece and kept to its side) and its
  mushrooms past the stage's reach (kept to their side) on into the sides; the hands that slide out of the picture
  when the grip changes are seen out there; the fade over the scene, YOUR TURN's band and the ALL DONE card across.
  The ALL DONE card is shared by the machines' lessons and POTION CHOIR's: all three are plain to the edges with stars.
- **The sheets** (`ac_sheet.h`): the song effects' page is black to the edges with its two rules across
  (`sheet_page`); the scores and CRYSTAL ROAD's page of them veil the scene with the stage (`gveil` covers the sides).
- **The profile's pages** (`pu_draw`, `ac_shop.h`), **the languages card** (`ac_menu.h`): plain to the edges in the
  page's own background (the card fading in over the sides with the stage); HELLO's confetti flies on out.
- **Every foot line** (`gfoot`, `ac_base.h`): its cleared strip runs on across the sides, as every band behind words
  does since O18 (`DU_FOOT_SIDES` is now nothing: gfoot does it). The gift shop's page keeps its feet between its
  shutters (`gfoot_framed`).
- **The music room's lessons and topics** (`ac_rtutor.h`, gone since R1, 2026-12-03: the Hat explains the room now): a lesson drew the instrument with its own sides (ROOTS'
  roots, THE GEODE's crystals, CRYSTAL SEAM's rock) and its caption's panel and line across; HOW IT WORKS's page with
  its head and foot lines to the edges. **A loaded instrument** (`ac_mirun.h`) is kept to the 240 columns while it
  draws, as a machine without `MMF_SIDES` is: the room's frame runs on beside it.
- **FX** (`fx_sides`, `fx_rotate_sides` in `ac_sheet.h`): the stage's code is as it was, and each side gets the same
  effect after it: INVERTED, TINT and GLOW already covered whole rows; WAVE, SHAKE, SLIDE and the glitch's torn rows go
  round within each side as the stage's row goes round within the stage; MOSAIC and BANDS on the stage's own grid, so
  their blocks and stripes run on across the edge; MIRROR the left side onto the right once the whole frame is
  mirrored, the top onto the bottom across; CONFETTI as thick again over each side; BURST and RINGS reach the sides by
  themselves.
- **Someone gone** (UNDERSONG): drawn by O18; a test reaches it now. `GONE=ms` (`tests/run_arcave.sh`,
  `-DAC_TEST_GONE`, test builds only) stops the pretend friends from being heard from then on;
  `tests/scripts/duogone.txt` (area undersong) has the friend leave in POTION CHOIR, the game stop and SOMEONE GONE
  say who, and the wide area checks it like every other script.

**Where the design did not fit.**

- **NIGHT BLOOM's arrows to its knobs** stay as they are: each arrow's tip is on the stage, short of its edge, so a
  line on toward the picture's edge would start apart from it past the stage's border. They point the right way; the
  knobs are beside the picture in BIG SCREEN, farther than the arrows reach. Its REC plate now runs across (`gfoot`).
- **A row moved by FX** (WAVE, SHAKE, SLIDE, the glitch) goes round within its own part: by rule 1 the stage's row may
  not take in what is in a side, so each side goes round within itself. Where a row is moved, the stage's edge shows a
  tear for as long as the effect lasts, as the stage's own row shows one where it comes round.
- **MIRROR down the middle** mirrors the sides only once the whole frame is mirrored (KNOB 3 at half or more); a part
  of the frame mirrored is the stage's middle, with nothing in the sides to match.
- **The gift shop's feet** stay between its shutters (O16's frame) rather than running across like every other foot.

---

## Choices to overrule

The plan's own (Fable's): score lines and boxes stay in the middle; 21:9 at most; fixed screens get their background
continued, not new content; no switch: wide is what BIG SCREEN does.

Made while building O19 (mine):

- **Every foot line's strip runs on across the sides** (`gfoot`), so a foot over a coloured scene (NIGHT BLOOM's start
  card) is a band, not a plate that stops at the stage; the gift shop's feet stay between its shutters.
- **Pages are plain to the edges in their own background** (the profile's, the languages card, the lessons, the
  jukebox's), with stars in the sides only where the page has stars (the controls lesson, ALL DONE).
- **The controls lesson's little course goes on** into the sides (its ground and mushrooms), and its hands are seen
  as they go out.
- **FX in the sides**: each side gets the same effect, rows going round within each side; confetti as thick again a
  side; MIRROR's sides only at the whole frame.
- **A loaded instrument is kept to the 240 columns**, as a machine without `MMF_SIDES`; no `mi.h` change (no flag
  there yet: none was needed for a plain frame).
- **`GONE=` in the test builds** to reach UNDERSONG's someone-gone screen.

Made while building O18 (mine):

- **TWIN ROAD's land** (fields, furrows, the bands across them, crystals by the road), and its 56 px fade from the edge.
- **ECHO STEPS' sides as the screens beside the stage**, drawn by the scene itself (`g_ox`), rather than a second
  copy of its drawing.
- **The waiting screen's rings go on past the camera** into the sides; NOTE RALLY's pillars every 73 px; ONE VOICE's
  shore with two more mushrooms on the left and the pool on the right.
- **POTION CHOIR's lesson** has a plain page beside the half-size screens, and the well's rings beside the scenes of
  the game's own size.
- **Bands behind words** (the waiting screen's pages, the openings' titles, SKIP, ONE VOICE's line, the list's foot)
  run to the edges; the words stay in the middle.

Made while building O17 (mine):

- **What each machine shows at its sides** (above): a second roadside row farther out, the pipe's joints and brackets,
  NIGHT BLOOM's lights 90 px and more out, very faint in a game; GLOW CAPS' side spores and ground.
- **A loaded machine without `MMF_SIDES` gets plain sides in its own background**, not black, and is clipped to the 240
  columns so nothing it draws past them shows.
- **`MM_REV` instead of a new `MM_API`**, and the two spare bytes for `c->mx` and `flags`.
- **The lessons' scenes may draw past their edges** (the road's mushrooms show in the sides) rather than being cut at
  the stage's edge.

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

- O19's screens: in the host build's pictures, the wide checks (every script, BLACK OPAL) and the whole suite only; not
  looked at in a browser window, not in SLOW GLASS (its pages should be its dusk blue to the edges: drawn with the
  look's own background, never seen), not touched in a side. PLAY WITH MY FM-1 with the wide picture was read in the
  page's code, not played with an FM-1. FX's sides were seen in the `fx` script's moments (one setting of each knob).

- O18's UNDERSONG: the host build's pictures, the wide checks and two browser builds in node only; not seen in a browser
  window at 16:9 or 21:9, not in the look SLOW GLASS, not between a real FM-1 and a wide browser, not online, not for
  three (the three-player screens are drawn by the same code: untried wide). The error screen (someone gone) has no
  picture: no host script reaches it.

- O17's machines: in the host build's pictures and the wide checks only; not played in a browser at 16:9 or 21:9, not in
  the look SLOW GLASS, not touched in a side. GLOW CAPS version 2 as a file on a real FM-1 (it runs there as before: an
  FM-1 says 0 sides) and the MACHINES page's update offer from 1 to 2 against Ben's FM-1 are untried.

- Only in this Mac's headless Chrome and the host build: no phone, no iPad, no Safari, no real 21:9 monitor.
- The look SLOW GLASS was looked at in pictures (`docs/wide/*-glass-21x9.png`), but no test script plays in it: the
  wide check covers the look BLACK OPAL only.
- UNDERSONG between a wide browser and an FM-1: rule 2 holds by the wide check's logs and sound on every script, and
  between two browser builds at margins 160 and 0 (`tests/duo_wide_test.mjs`, O18); never tried with a real FM-1.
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
`docs/wide/` (`make.sh`, `roll.txt`, `sheet.py` and the pictures). O16: `ac_cave.h` (`cave_ledge_piece`), `ac_hall.h`, `ac_room.h`, `ac_roomnet.h`, `ac_seam.h` (`sea_sides`),
`ac_roots.h` (`roo_sides`), `ac_geode.h` (`ge_sides`), `ac_shop.h` (`shop_sides`); `docs/wide/places.txt` and
`places.py`. O17: `ac_mach.h` (`SIDE_RECT`, `side_at`, `road_sides_*`, `juice_sides`, `bloom_sides`), `ac_mmrun.h`,
`mm.h` (`MM_REV`, `MMF_SIDES`, `MM_VX0`, `MM_VX1`), `ac_slots.h` (test versions), `ac_mtutor.h`, `ac_tutor.h`
(`tp_overlay`'s band), `firmware/machines/glowcaps.c`, `tools/mm_build.py`, `docs/MACHINES.md`; `tests/wide_mm.sh`,
`tests/wide_sides.py`, `tests/run_arcave_tests.sh`; `docs/wide/machines.txt`, `make.sh`, `places.py`. O18: `ac_base.h` (`g_ox`), `ac_duo.h` (`DU_FOOT_SIDES`, `rd_land`,
`duo_draw`, `du_fall`), `ac_duoplace.h` (`ew_back_sides`, `ew_side_run`, the hall, the corridor, the well, the cavern),
`ac_onevoice.h` (`hm_pool_sides`, the tunnel), `ac_potlesson.h`; `tests/duo_wide_test.mjs`, `tests/run_arcave_tests.sh`;
`docs/wide/undersong.txt`, `make.sh`. O19: `ac_base.h` (`side_rect`/`SIDE_RECT` moved here, `AC_SIDES_BG`,
`gfoot`, `gfoot_framed`), `ac_mach.h` (`side_at` stays), `ac_juke.h`, `ac_tutor.h` (`tu_side_stars`, `tu_ground_sides`),
`ac_sheet.h` (`sheet_page`, `fx_sides`, `fx_rotate_sides`), `ac_shop.h` (`pu_draw`), `ac_menu.h` (the languages card),
`ac_rtutor.h` (gone since R1), `ac_mirun.h`, `ac_duo.h` (`DU_FOOT_SIDES` now nothing; `AC_TEST_GONE`, the someone-gone line in the
host's log); `tests/run_arcave.sh` (`GONE=`), `tests/run_arcave_tests.sh`, `tests/scripts/duogone.txt`;
`docs/wide/o19.txt`, `all.py`, `make.sh`; `README.md`, `web/emu/index.html`.
