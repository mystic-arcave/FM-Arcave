# Stage M4: CRYSTAL ROAD into a slot

Branch `ms/m4`, from main at f5f7c4c (main had not moved: `git merge main` was already up to date).

## Done

- **`firmware/machines/road.c`**: CRYSTAL ROAD whole, number 0, version 1, `MM_API` 3. It holds the game, its own
  start card (song picker, a best and three crystals for every song and mode, the demo, practice after a song), the
  card after a game, the HUD, the wide picture's sides, and the full lesson (the three steps on FIRST LIGHT, the miss
  only shown, KNOB 1 and ALGO). Its help and lesson words are in all seven languages, taken from `ac_text.h` and the
  `.po` files.
- **The songs come through the API**: the firmware builds the chart of the song it plays (`MMW_CHART`), and the
  machine reads it (`MMW_CHART_PTR`, `MMW_CHART_N`) and asks for notes (`MMW_NOTE_AT`). No song is copied into the slot.
- **`mm.h`**:
  - `MMF_CARD` (8): the machine draws its own cards and HUD, its RAM is kept between games, PLAY waits for
    `MMW_CARD_OK`, and the machine ends its own game with `MMW_OVER_OWN`.
  - CRYSTAL ROAD's key block, 64.. (`MMW_N64` is the next free key). Each key is documented in mm.h and
    `docs/MACHINES.md`.
- **`ac_mmrun.h`**: the fw cases for the new keys, `mm_own_card`, `mm_card_tick`, no wipe at a game's start for
  `MMF_CARD`, and the lesson song on/off (`les_song_on`, `les_song_off`).
- **Removed from the image**: the road section of `ac_mach.h` and the road lesson in `ac_mtutor.h`. Kept in the image,
  because others use them: the bests/crystals arrays, the scores page, `gh_kb`, `gh_key_x`, `gh_key_lane` and the
  song-order helpers.
- **Wired in**: `MACH_BUILTIN` is 2 on the FM-1. `ledge_go` enters the twin and sets OPAL TIDE for machine 0, whichever
  way it was entered. The pause clears `mus_solo` and `mus_demo`, and the machine starts again on `MMW_HELD`.
  `touch.h` computes the lanes from the place's argument. `web_host.c` and `HUD_MACH` know the twin.
  `mm_build.py` has the catalogue line.
- **Tests**:
  - `tests/ms_m4_test.sh` (machines area) has three parts:
    - CRYSTAL ROAD loaded into a slot vs the browser's copy: a song, nobody playing, the demo, the lesson.
    - A 0.30 save (`tests/fixtures/save-0.30-road.bin`, written by f5f7c4c's own build) against 0.30's own screens
      (`tests/ms_m4_030.sha`).
    - The empty cabinet.
  - A mutation (a wrong bests pointer) fails the test.
  - The `MRD=1` host switch loads CRYSTAL ROAD into a slot.

## Whole suite

- Run with the perl alarm: 388 passed, 1 failed.
- The failure was `install_page_test`. Its stand-in catalogue added a CRYSTAL ROAD entry beside the real
  `road.mmach`, so its "no file for CRYSTAL ROAD" case found a file. The stand-ins now replace the real entries 0-2,
  and the test passes when run alone.
- `ms_m4_test` and the eight road games in the suite pass.

## Sameness

- Eight road scripts (`road`, `roadsongs`, `roaddemo`, `road2`, `tickets`, `helprun`, `homebigtouch`, and `road` with
  no catch) were run on main's host build and on this branch. Every sound file and all 136 screens are identical.
- The logs differ only in two ways:
  - The loaded frame's `machine lesson: step` lines.
  - One debug print of the lesson's note times. It was fixed: `MMW_LES_SONG` now answers the tempo.
- `glowcaps.mmach` and `bloom.mmach` are byte for byte main's.

## Sizes

- **FM-1 image**: 556,112 B of 581,564 (main: 570,436). 14,324 B freed, 25,452 B free.
- **RAM** (.data+.bss): 94,820 B (main: 95,684).
- **`road.mmach`**: 21,796 B of the 40 KiB slot. Its game RAM: 780 B of the 4,096 B a machine may have (the lesson's after it).
- **Other machines**: `bloom.mmach` 13,296 B and `glowcaps.mmach` 8,360 B, both unchanged.

## Choices the plan did not make

- **`MMF_CARD`**, a new header flag rather than the frame learning CRYSTAL ROAD's cards. Any future machine may use it.
- **The save stays where 0.30 put it.** `gh_best`, `gh_gem`, `gh_flags` and `gh_mode` stay in the firmware, and the
  machine reaches them by pointer (`MMW_ROAD_SAVE`). That is why a 0.30 save loads unchanged. The scores page (EDIT)
  stays in the firmware too.
- **Prefixes in road.c.** Its helpers are prefixed `rg_`, `RG_`, `rle_` and `rmt_`, because the twin is compiled into
  the same unit as the firmware's kept `gh_` helpers.
- **The JUICE WORKS lesson tables keep their indexes.** In `ac_mtutor.h`, the `MT_DEF`, `START`, `LIVE` and `EV`
  tables keep index 0 as an empty entry, so JUICE WORKS stays at index 1 for M3.
- **A latent bug fixed in passing.** The out-of-bounds read `MT_DEF[w].ms[step]` with w = 3 (a loaded machine's
  lesson) now reads `mt_step_ms`.
- **The 0.30 screens are kept as checksums**, not images.

## Not done

- The `T_ROAD_1..4` texts stay in the text table, as M2 left `T_BLOOM`.
- Small departures from the old code:
  - The song last played is no longer kept across visits (the machine's RAM is cleared on entering). The card
    always opened on OPAL TIDE anyway.
  - The test-only chart print now comes on the first frame, not at the moment of entering.

## Untested

- On a real FM-1: loading `road.mmach` by USB or Bluetooth, and playing it there.
- The MACHINES page offering CRYSTAL ROAD. The catalogue now has three entries.

## Asked of other stages

- **Merging with M3** (`ms/m3`, per its note `ms-m3-notes.md`): keep both sides everywhere they meet.
  - `mm.h`: M3's block (32..) and mine (64..) both follow NIGHT BLOOM's.
  - `mmh_fw`: both sets of cases follow `MMW_PAGE_MS`.
  - `ledge_go`: two twin lines, plus mine moving OPAL TIDE after entering.
  - `MM_TWINS`: road, juice and bloom.
  - `MACH_BUILTIN` on `MM_XIP`: M3 says 1u, I say 2u. Merged, it must be **0u**.
  - `ac_mtutor.h`: both stages fix the same out-of-bounds read the same way (`mt_step_ms`). With both machines out,
    `MT_DEF`, `START`, `LIVE`, `EV` and `MT_SLOW` can go.
  - `ac_mach.h` frame: M3's `mach_draw` calls `mm_draw()`; mine adds `mm_own_card()`. Both machines are loaded
    machines now.
- **PERFECT and GOOD**: M3 adds `MMS_PERFECT` and `MMS_GOOD`. CRYSTAL ROAD reaches the same two texts through its own
  `MMW_ROAD_TEXT` (`RT_PERFECT`, `RT_GOOD`), because M3 was not on main when I built. Either way works; the duplicate
  can be tidied after both merge.
- **For the lead**: the docs and site text that still say the FM-1 carries CRYSTAL ROAD (`web/site`,
  `docs/manual`) were not changed.

## Merge with main 51ff34a (M3, R1, W1, the quick-mix fix)

- **Merge commit 41f43a1.** Resolved: `mm.h` (M3's 32.. block, then 64..), `mmh_fw` (M3's cases, then mine),
  `MMS_T`, `ledge_go` (three twin lines, OPAL TIDE after entering), `MM_TWINS` (road, bloom, juice),
  `MACH_BUILTIN` **0u** on `MM_XIP`, `web_mach_no()` (all three twins), `mach_tick`/`mach_start` (loaded path only),
  `mach_draw` (`mm_own_card()` then `mm_draw()`), the test lists (both stages' lines kept), `docs/MACHINES.md`.
- **`ac_mtutor.h`**: only the loaded machine's lesson is left. `MT_DEF`, `mt_def_t`, `MT_MAXS`, `START`, `LIVE`,
  `EV` and `MT_SLOW` are gone (nothing else used them); `mt_watch_ms` answers 0 with no lesson.
- **`ac_mach.h`**: the dead `mc.which == 1` cases in `mach_modes` and `mach_per_ticket` removed (JUICE WORKS sets
  `MMF_MODES` and its own `per_ticket`).
- R1's browser peek case 19 (`rhat`) kept.
- **Sizes**: FM-1 image **521,196 B** of 581,564 (main 51ff34a: 536,476; 15,280 B freed; 60,368 B free).
  RAM 93,716 B. `road.mmach` 21,796 B, `juice.mmach` 18,576 B, `bloom.mmach` 13,296 B, `glowcaps.mmach` 8,360 B.
  Browser build: 1,550,209 B wasm.
- **Whole suite** (perl alarm): 381 passed, 0 failed, 1,952 s.
