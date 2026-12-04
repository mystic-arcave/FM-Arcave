# FM-ARCAVE, the winter skin

**This branch (`winter/main`) is never pushed and never merged into `main`.** It is a second skin of FM-ARCAVE 0.32
(0.31 + `next/032` + `serpentine`, without the Attic), kept apart from the rest of the development. A `pre-push` hook
in this clone refuses any push that carries the commit tagged `winter-root` (this file's first commit).

What is built and how is told further down as it comes.

## What Ben asked for (2026-12-05)

A second skin of the current 0.32: a winter wonderland, Christmas. **Nothing of the gameplay, the physics, the dialog
or what the game does changes.** The intro (title, course, lesson, race), the Arcave's inside and the three default
machines (CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM) are skinned; **the music room is not touched** (nor UNDERSONG, which
plays between FM-1s); the Attic pinball comes later. Every cosmetic has a holiday variant. The Hat wears Santa's hat.
Rock and the mushrooms stay, frozen, with snowflakes. Christmas songs in place of the game's songs. The original art
may stay as a second choice where it fits.

## How it is made

- `AC_WINTER` (ac_base.h; 1 on this branch) compiles the skin in. **With `-DAC_WINTER=0` every source must come out of
  the preprocessor exactly as the base's (tag `winter-base-032`) does**: `tests/winter_same.sh` checks it, and must
  pass after every change. So every change to an existing file is inside `#if AC_WINTER ... #endif` (with the old
  line kept, untouched, under `#else` where a line is replaced), and whatever is new is in a new file.
- `WN` (a run-time value, 0 or 1): the winter look is on now. The settings' LOOK line has four looks: FROST OPAL
  (lit lines on black, as BLACK OPAL), SNOW GLASS (filled shapes under a cold dusk, as SLOW GLASS), and main's BLACK
  OPAL and SLOW GLASS after them. `th->dark` / `th->fill` say the style as ever. In the music room and UNDERSONG `WN`
  is 0 and `th` is the classic look of the same style (`wn_scope()`, arcave.c, each frame). **Every winter thing is
  drawn or sounded only `if (WN)`**; with a classic look chosen the game must look exactly as main's.
- A loaded machine reads `WN_ON(a)` (firmware/machines/wn_mm.h: bit 2 of `a->fw(MMW_THEME, 0, 1)`), which main's
  firmware never sets, so the same file plays as ever there.
- The things to draw with: `wn_draw.h` (a flake, falling snow, a twinkle, icicles, a drift of lying snow, a string of
  fairy lights, a present, a candy cane, a wreath, holly, a star, a tree, a snowman, and the colours `WNC_...`),
  under the names `wn_...` in the firmware (`ac_winter.h`, which also has `wn_snow_far()`, `wn_snow_near()`,
  `wn_mush()`, `wn_rock()`) and `wm_...(a, ...)` in a machine. `hat_draw` draws Santa's hat, `rock_draw` the frozen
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
