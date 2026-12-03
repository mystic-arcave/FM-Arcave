# Machine slots, stage M3: JUICE WORKS into a slot

Branch `ms/m3` (worktree `FM-ARCAVE-m3`), from `main` at f5f7c4c (M2, M5, W1 merged; `main` has not moved since, so
the merge is a no-op). Nothing pushed or tagged.

## Done

- **`firmware/machines/juice.c`** (number 1, version 1, `MM_API` 3, `MMF_SIDES|MMF_MODES|MMF_TUTOR`): JUICE WORKS'
  game, its three modes, the tune it nudges, the wide screen's sides, its whole lesson (four steps) and its opening
  (the front of the shop, where the tickets come from), in one file. Its words come from the .po files, seven
  languages. It reaches the frame only through `mm_api_t`. It has two new keys in its own block
  (32..33, `mm.h`): `MMW_J_FLASH` (the screen flash's time left, whatever the word) and `MMW_BLOCK_H` (the height of a
  text box before it is drawn). It also has two new frame words, `MMS_PERFECT` and `MMS_GOOD`.
- **The FM-1 image no longer carries it.** On `MM_XIP`, `MACH_BUILTIN` is 1, so only CRYSTAL ROAD is built in.
  JUICE WORKS' code is gone from `ac_mach.h`, and its lesson and opening are gone from `ac_mtutor.h`.
- **The browser and the host keep it** as a twin, as M2 did: `MM_TWINS`, plus a `ledge_go` line for bit 2 and
  `which == 1`.
- **Catalogue**: `("juice", 1, "JUICE WORKS", 1, ..., 3)` in `tools/mm_build.py`.
- **Tests**: `tests/ms_m3_test.sh` runs in the machines area. It loads JUICE WORKS into the second ledge's slot with
  `MOD=2 MJU=1` and checks:
  - a full table game and CRYSTAL mode against references taken from the old build;
  - the slot's sound against the twin's;
  - the lesson's steps and sound;
  - a 0.30 save written by the old build (`tests/fixtures/save-0.30-juice.bin`), whose bests stay;
  - an empty cabinet.

  A mutation (11 points a juice) is caught. `web/emu/touch.h` peek 18 and `web_host.c` (HUD machine 1) follow the
  twin.
- `docs/MACHINES.md` documents the move and the new keys.

## Proof that it plays and teaches the same

Old (f5f7c4c) and new host builds were run side by side with the same scripts and switches:

- **The machines area:** 931 logs, WAVs and frames, all identical apart from the lesson's own step-trace lines,
  which a loaded lesson prints.
- **A matrix of 598 more outputs:**
  - `table`, `juicehelp`, `help` and `juicetune` in German, French and Turkish, in small and big text, on the BIG
    screen and wide (`WIDE=160`);
  - `juicerock` in ROCK, wide;
  - `juiceidle` in PEBBLE and CRYSTAL, German.

  Every frame, WAV and log line is identical. The only exceptions are the lesson-trace lines and one contact sheet:
  two parallel runs share a file prefix, so the sheet took extra frames. Its frames are identical.

## Tests

Whole suite on the merged branch: 388 passed, 1 failed (2,977 s). The failure was mine: in `machines_test`, a save
played where its loaded machine is not should show the firmware's own JUICE WORKS on that ledge. `web_mach()`
reported the twin as 3 (`MACH_MM`). It now names a twin by its own number, as the HUD did (`web_mach_no()` in
`web_host.c`, which the HUD now uses too). After that fix, `machines_test`, `modes_test`, `touch_test` and
`hud_ctx_test` pass. The suite was not run whole again. The FM-1 image and every .mmach build.

## Sizes

- **FM-1 image**: 557,484 B of 581,564 (**24,080 B free**), against 570,436 B on main, so **12,952 B freed**.
  RAM `.data+.bss` 95,316 B of 98,304 (368 B less); the pool 342,200 B of 344,064.
- **`juice.mmach`**: 19,064 B (18,576 B of code and data in a 40,960 B slot, 119 addresses), 372 B of RAM.
- Browser wasm: 1,652,243 B.

## Not done

- The texts `T_TABLE_1..3`, `T_JW_ORDERUP` and `T_JW_H_KEY/KNOB/SERVE` stay in the text table and the language packs.
  Nothing in the FM-1 image uses them now. Removing them would change every pack's ids, so that is left for the
  lead, as with M2's `T_BLOOM_*`.
- `mach_modes()` and `mach_per_ticket()` in `ac_mach.h` still test `mc.which == 1`. That code is dead for JUICE WORKS
  now (`MMF_MODES` covers it). I left those lines alone because M4 edits them.
- `web/emu/machines.js` and the MACHINES page are untouched.

## Choices the plan did not make

- **The twin wipes its state** on entering the ledge, as a loaded machine does. As a result the start card no longer
  shows the last game's glasses.
- **The lesson split fix**: `mtutor_draw`'s "too long for three lines" check read `MT_DEF[w]` with `w = 3`
  (`MACH_MM`), which is out of the array for a loaded lesson. It now reads `mt_step_ms`, which gives the same value
  for the built-in lessons. The draw also calls the lesson's `over` hook at the end.
- **The opening is the lesson's `opening` hook.** It keeps its own counter, PLAY skips it, and it breathes PLAY
  through `MMW_LEDS`. That PLAY breathing goes into the frame for every machine. As a result, on the opening's last
  frame REC breathes as the frame does.
- **No memcpy** in a loaded machine: `jw_copy` moves a glass field by field.
- **The log keeps `machine 3`** for a slot, as M2 did; the save tests read the bests without the number.

## Untested

Nothing has run on an FM-1. Untried there:
- `juice.mmach` from flash;
- its lesson and opening pointers;
- the two new keys on the device.

The matrix did not cover the touch (it is covered by the suite's touch tests).

## Asked of other stages

- **M4:** shared lines are listed in `ms-m3-notes.md` in the shared notes folder: `MMS_*`, `mmh_fw` cases after
  `MMW_PAGE_MS`, `MT_DEF[1]`, `MACH_BUILTIN`, `ledge_go`. Keep both sides when merging. M4's own keys start at 64.
- **The lead:** the unused texts listed under "Not done".
