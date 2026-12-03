# D1: DOUBLE JUMP (stage report)

Branch `dj/d1` (worktree `fm-1 arcave/FM-ARCAVE-d1`), from `main` at the gate `dj-gate` (11760ba). `main` had not moved
when this was finished, so there was nothing to merge. Nothing pushed, nothing tagged.

## What is done

- **The second jump** (`firmware/src/arcave/ac_dj.h`): once a time in the air, after a jump or after rolling off an edge
  (past the 100 ms in which a press is still a first jump), by the same key press. Touch players get it by the same tap,
  since a tap presses a key. It comes back on landing. Speed: 7/8 of what the key gives a first jump there.
- **The boost**, 350 ms: a ring and a puff under Rock, then sparks. While it lasts, the knob that rolls Rock adds up to
  640 px/s^2 sideways (the cave's air steering is 160), and gravity is halved so the bend reads. After it, the air is as
  it was.
- **Its sound**: a note one scale step above the first jump's key note (on the course, the key's ladder run starts a step
  higher), with a soft puff, at the jump notes' level (`JN_ON`, `AC_JUMP_VOL`).
- **The count** (`mach_start`): a game started past its title card, counted by machine number. The third different
  number unlocks it.
- **The cutscene** (cave, 7.4 s): the music ducks, Rock shivers, a glow grows and twelve motes spiral into him to a
  rising chime, a whoosh, a white flash with the big chime, two hops by himself (the second with the boost, curving),
  then the **DOUBLE JUMP!** banner over JUMP AGAIN IN THE AIR / TURN A KNOB TO STEER, with the jingle. PLAY or a key
  skips it after its first second. It plays once.
- **Words**: three new texts, translated into all six languages (`gen_lang.py --update`, `--check` green).
- **Docs**: `docs/DOUBLE-JUMP.md`. **Film**: `docs/reports/dj-d1/double-jump-preview.mp4` (21 s, 720x720, H.264 with
  AAC: the firmware's own sound from the same host run as the frames, `tests/scripts/djfilm.txt`). It shows the cutscene,
  then six second jumps: straight, bent right, bent left, a big one bent left, bent right, straight.

## Where it is enabled

| Place | Second jump |
| --- | --- |
| the cave (`ac_cave.h`) | yes |
| the course, free play (`ac_intro.h`, around `rock_phys`) | yes |
| the race back | **no**, so the stored best times stay fair (a second jump shortens the course's gaps) |
| the controls lesson (`land_alt`) | no |
| the music room's floor (`ac_hall.h`) | yes (its note is silent with ROCK SOUNDS off) |
| machines, UNDERSONG, scripted hops (well, bucket, door, rescue hop) | no |

`rock_phys` itself is untouched: the lessons (`ac_tutor.h`) and the pad planner simulate jumps with it. The second jump
is applied in the course's own step loop.

## Choices the plan left to me

1. **The save**: spare bytes, not a new save part, so the save's length (3608 B) and the remote/Bluetooth transfer stay
   the same. `is_.rsv[0..2]` and `mo.rsv[0]` hold the first two machine numbers + 1; `mo.rsv[1]` holds bit 0 (unlocked)
   and bit 1 (cutscene seen). The plan asked for the first three ids; I keep two, because the third is the unlock
   moment itself and is kept as its bit.
2. **No second jump until the cutscene has played.** The cutscene is what unlocks it.
3. **Older saves** (the lead's choice 2): bests in any mode or a kept mode count. With fewer than three, those
   machines count toward the three, so a player with bests on two needs one new machine.
4. **Lift**: gravity halved during the boost, the same whether the knob turns or not. The knob only bends sideways.
5. **Cave vx cap** unchanged (190 px/s): a full turn reaches it, so the bend can't outrun a roll.
6. Leaving the cave during the cutscene (GLO teleport) starts it again on the next visit.
7. The music ducks through `sy_music_want` (64 during, 256 after), which only touches the jukebox's tune.

## Tests

`tests/dj_test.sh` (suite area `cave`; 2 min) with `tests/dj_level.py` and `tests/scripts/dj*.txt`. New host switch:
`DJ=1` (unlocked and seen) or `DJ=2` (the cutscene due).

- Not unlocked: a second press in the air does nothing in the cave, on the course or in the music room.
- Unlocked: exactly one second jump a time in the air, and it comes back after landing.
- KNOB 2, three turns of 3 detents over 200 ms:

  | | no knob | knob in the boost | same turns after it |
  | --- | --- | --- | --- |
  | cave | 0 px | +177 px | +36 px (its usual air steering) |
  | course | 0 px | +189 px | 0 px |

- The race back: Rock jumps and the second press does nothing.
- Three machines through saved runs (SAVEOUT, then SAVEIN): CRYSTAL ROAD, then JUICE WORKS, then NIGHT BLOOM unlocks
  it, the cutscene plays back in the cave, and the save afterwards holds flags 3. The next run has no cutscene.
  - CRYSTAL ROAD loaded on the second ledge after playing it on the first: not counted again.
  - REC on a machine's title: not counted.
  - PLAY at 2 s skips the cutscene.
- Ben's `save-0.30-bloom.bin` reads; its NIGHT BLOOM best counts as one machine, nothing more.
  - The same save with CRYSTAL ROAD's and JUICE WORKS's bests written in (made inside the test) unlocks it, and the
    cutscene plays on the cave visit.
- The second jump's note follows `JNV` (0 against 100: 553 RMS after the second press). Not unlocked, nothing there
  changes (0.0).
- Mutation checks, each caught: the race exclusion removed; no dedupe by machine number; the boost's steering removed.
- Save area tests: in the whole suite (below).

**The whole suite** (`perl -e 'alarm 2700' sh tests/run_arcave_tests.sh`, after a fresh browser build): 383 passed, 0 failed in 1810 s, the save area included.

## Sizes (FM-1 image, `./build.sh`)

| | image | RAM .data+.bss | pool |
| --- | --- | --- | --- |
| at the gate (11760ba) | 521,868 B of 581,564 | 93,716 B of 98,304 | 342,200 B |
| `dj/d1` | 524,764 B (+2,896 B; 56,800 B free) | 93,748 B (+32 B) | 342,200 B |

`mm_build.py`: every machine and instrument builds, unchanged by this stage. Browser build `web/emu/build.sh 0.31`: ok.

## Not done, untested

- **Nothing has run on a real FM-1.** The cutscene's feel, the boost's strength and the second jump's note at the
  FM-1's speaker are unheard by people.
- Picking the numbers (`DJ_BOOST_MS`, `DJ_STEER`, `DJ_LIFT`, `DJ_KEEP`) is for Ben after a play. The bend is strong by
  design: a full turn moves the landing about 180 px.
- Touch players: by reading the code (a tap on the air presses a key) rather than a page test.
- No wide-screen (`AC_MX`) check of the cutscene: the dim and the flash cover `vx0()..vx1()`, and the banner sits in the
  middle 240.

## Asked of others

Nothing. The lead may want to say in 0.31's README that DOUBLE JUMP is off in the race back.
