# Machine slots, stage M1: interface and frame

Branch `ms/m1` (worktree `FM-ARCAVE-m1`), from `main` at 3720353. Nothing pushed or tagged.

## Done

- **MM_API 3** (`mm.h`, `ac_mmrun.h`): `MMF_TUTOR` and `tutor` at the header's end (only in sources built for 3, so
  files for 1 and 2 keep their bytes); `mm_tutor_t` (steps, shown-only bits, demo times, words, RAM, eight hooks);
  `mm_lesson_t` is the firmware's own lesson state (`tp`), reached as `c->les`; `mm_scene_t` / `mm_hand_t` for the drawn
  FM-1, its lit keys, glowing knobs and hands. New drawing, sound, touch and press functions at the end of `mm_api_t`;
  `a->fw(what, x, y)` for the firmware's own facts (look colours, clock, numbers, messages, sides, key sound, whoosh)
  with key blocks reserved per stage (frame 0.., NIGHT BLOOM 16.., JUICE WORKS 32.., CRYSTAL ROAD 64..).
- **The lesson engine for a loaded machine** (`ac_mtutor.h`): the same `tp_run`, pips, YOUR TURN, PLAY skip, ALL DONE.
- **Machine numbers** (`mach_no()` in `ac_mach.h`): a loaded machine numbered 0-2 uses that machine's bests, modes,
  ROCK/CRYSTAL, first-visit HOME and round-done in the save. `mm_build.py` accepts numbers 0-2 for machines.
- **Empty cabinet** (`ac_cave.h`, `MACH_BUILTIN` in `ac_slots.h`): dark, sign off, the prompt and a banner on PLAY.
- **Install lock** (`arcave.c`): FINISHING THE INSTALL / KEEP THE CABLE IN, slow bar, HOME+REC 5 s escape, ends by
  itself when a machine comes in. The link runs as ever under it.
- **Link**: `mb_info` byte 10 (was 0): 8 + carried machines' bits, +16 none loaded, +32 locked now; documented in
  `ac_remote.h` and `docs/MACHINES.md`; `web/emu/machines.js` reads it as `builtin`, `noMachine`, `locked`.
- **LESSON TEST** (`firmware/machines/test_api3.c`, 32766), built by `mm_build.py` (`TEST_MACHINES`, no catalogue).
- **Tests**: `tests/mm3_test.sh` (in the machines area): the lesson, a 0.30 save's NIGHT BLOOM bests, the lock (fresh,
  escape, machine sent in), the empty cabinet. Host switches `MM3`, `TID`, `NOBUILT`, `MODAT`; `SAVEIN`/`SAVEOUT` in
  `tests/host.c`. The fixture `tests/fixtures/save-0.30-bloom.bin` was written by main's own host build (3720353,
  `tests/scripts/modes.txt`, `TSCORE=200 DONE=7`, scene 5) with this branch's `SAVEOUT`.

## Tests

Whole suite on this branch: 382 passed, 2 failed. Both failures came from M1 and are fixed:
- `machines_test` expected `MM_API` 2 and used API 3 as "newer". It now expects 3 and uses 4.
- `langs_test` needs the newest text translated. I translated the three new texts into all six languages.

After the fixes, `machines_test`, `langs_test` and the whole `course` area pass (36 + the rerun).

## Sizes

- **FM-1 image:** 580,228 B of 581,564 (1,336 B free). Main (3720353) is 580,964 B (600 free).
  - The branch is 736 B smaller although it only adds code. The cause is the inliner: `cave_cabinet` now has two
    callers, so it stands alone instead of being copied into `cave_draw`; `duo_tick` and others shrink too.
  - RAM is unchanged: 96,356 B of 98,304.
- **Machine and instrument files:** GLOW CAPS (8,360 B, now built with api 2 in the catalogue) and all four
  instruments are byte-identical to main's (checked with cmp). LESSON TEST is 1,296 B.

## Choices the plan did not make (mine)

- The `a->fw` key blocks for each stage, and the `mm_api_t` additions listed above.
- `MMW_TICKETS` is reserved but not answered (it gives 0).
- The lesson's words: step k's line is `words[2k]`, and `words[2k+1]` takes turns with it.
- The lesson's RAM comes after the game's, 4-aligned, and both together must fit `MM_STATE_MAX`.
- PLAY at an empty cabinet shows the LOAD A MACHINE banner instead of NO POWER.
- Byte 10, bit 5: locked now.
- `MACH_BUILTIN` is a compile switch (default 7). Stages M2-M4 clear a bit each.
- All six translations of the three new texts.
- During the lock the music is off.

## Not done or untested

- Nothing has run on an FM-1. That includes the lock over USB and Bluetooth, and the XIP checks of a tutor's pointers.
- The browser game was not played by hand.
- A hosted page reading byte 10 is M5's job.

## For other stages

- **M2-M4:** set `MMF_TUTOR` and give each machine its number 0-2. Take `fw` keys from your own block. Clear your
  bit in `MACH_BUILTIN` once your machine leaves the image.
- **M5:** read `info.locked` and `info.builtin` (`web/emu/machines.js`).

