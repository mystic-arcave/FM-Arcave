# Machine slots, stage M2: NIGHT BLOOM into a slot

Branch `ms/m2` (worktree `FM-ARCAVE-m2`), from `main` at 52dee33; `main` at 97ad360 (M5) merged in. Nothing pushed
or tagged.

## Done

- **`firmware/machines/bloom.c`** (number 2, version 1, `MM_API` 3): NIGHT BLOOM's game, its three modes, the music it
  draws on, the wide screen's sides and its whole lesson (four steps, words in seven languages from the .po files) in
  one file. It reaches the frame only through `mm_api_t`; what it read of the firmware directly it now asks through
  `a->fw` with eight new keys in its block (16..23, `mm.h`, documented in `docs/MACHINES.md`).
- **The FM-1 image no longer carries it** (`MM_XIP`: `MACH_BUILTIN` 3). The old code is gone from `ac_mach.h` and
  `ac_mtutor.h`; `ac_mtutor.h` keeps CRYSTAL ROAD's and JUICE WORKS' lessons.
- **The browser and the host keep it** as a twin (`ac_slots.h` `mb_twin`, `mm_cur()`; `ac_mmrun.h`
  `mm_enter_twin`; `arcave.c` `ledge_go`): an empty third ledge enters the same code an FM-1 loads, through the
  loaded machines' frame. A twin keeps nothing in the slot's save, as NIGHT BLOOM kept nothing before.
- **Catalogue**: `("bloom", 2, "NIGHT BLOOM", 1, ..., 3)` in `tools/mm_build.py`.
- **Tests**: `tests/ms_m2_test.sh` (machines area). Host switches `MBL=1` (with `MOD=n`: NIGHT BLOOM itself loaded
  into slot n) and `BUILT=n` (`MACH_BUILTIN`).
- `web/emu/touch.h` peek 13 (the ring's angle, for the touch tests) reads the frame's state; `web_host.c` tells the
  touch HUD the twin is NIGHT BLOOM (its rings), not a loaded machine.

## Proof that it plays and teaches the same

Old (52dee33) and new host builds, side by side, same scripts and switches, 20 runs: `bloom`, `bloom4` and
`bloomlead` (every spore caught), `bloomcrystal`, `bloomstill` (PEBBLE, ROCK, CRYSTAL, drawn on the beat alone),
`bloomtune` (the nudges), `octbloom`, `homebig`, `modes` and `modeslock`, `WIDE=160`, the lesson `helpbloom` in
English, German, French (game), small and big text, and on the big wide screen. Every frame (284), every WAV and
every log line (except the lesson's own step-trace lines) are byte-identical.

The slot path (`MOD=3 MBL=1 BUILT=3`, no copy in the build) against the twin: the same sound and the same lesson
steps; the frames differ only by the card's `VERSION 1` line, which every loaded machine shows. `bloom_test.sh` passes
unchanged.

## Tests

Whole suite before M5's merge: 383 passed, 2 failed, both mine and fixed: `mm3_test` (`mach_no()` must read the
file's number from the bank, not the header's: a machine loaded as number 2 keeps NIGHT BLOOM's save) and
`hud_ctx_test` (the HUD's machine id, above). After the fixes and the merge: the machines area, `hud_ctx_test` and
the install tests, 41 passed, 0 failed. The FM-1 image and every .mmach build.

## Sizes

- **FM-1 image**: 570,436 B of 581,564 (**11,128 B free**). Main 52dee33 is 580,228 B (M1's report), so **9,792 B
  freed**. RAM `.data+.bss` 95,684 B of 98,304 (M1: 96,356, so 672 B less); pool 342,200 B of 344,064.
- **`bloom.mmach`**: 13,720 B (13,296 B of code and data in a 40,960 B slot, 103 addresses), 680 B of RAM.
- Browser wasm: 1,711,764 B.

## Not done

- The texts `T_BLOOM_1`, `T_BLOOM_2`, `T_BLOOM_3` and `T_BLOOM_TUNE` stay in the text table and the language packs,
  unused by the FM-1 image now. Taking them out changes the ids every pack uses; left for the lead.
- `web/emu/machines.js` and the MACHINES page are untouched (M5's area); the catalogue entry is in `mm_build.py`.

## Choices the plan did not make

- **The twin** runs the moved machine through the loaded machines' frame rather than keeping a second copy of the old
  code in the browser, so the browser plays exactly what an FM-1 loads.
- **Pause**: the frame used to push NIGHT BLOOM's `t0` on; the machine now subtracts `MMW_HELD`.
- `kb_live`, the GLO-held check and the ALGORITHM exclusion use `mach_no()` (was `mc.which == 2`).
- **MM_API 3 machines lose the old `TCH_KEYS` touch fallback** in `mm_draw`; they place their own touch.
- The frame's log keeps `machine 3` for loaded machines (other tests read it); only a twin prints its number.

## Untested

Nothing has run on an FM-1: `bloom.mmach` from flash (XIP), its lesson's pointers, the eight new keys on the device.

## Asked of other stages

- M3 and M4: keys 16..23 are the firmware's; ask them freely. Your `ledge_go` lines and `MACH_BUILTIN` bits touch the
  same lines as mine: keep both when merging.
- The lead: the `T_BLOOM_*` texts (above).
