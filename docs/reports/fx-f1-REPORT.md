# F1: the room and machine fixes (Ben's seven decisions of 2026-12-03)

Branch `fx/f1`, from main 11760ba (`fx-gate`), worktree `fm-1 arcave/FM-ARCAVE-f1`; main 0746e8f (D1) merged in
(see **The merge with main**). Nothing pushed, nothing tagged, nothing merged into main.

## Done

| # | What | Commit |
|---|---|---|
| 1 | At the pool, CLEAR ALL SLOTS and ROOM AS NEW act only when PLAY is held for 3 s. The menu shows a warning box ("THIS CLEARS EVERY SLOT" / "THE WHOLE ROOM GOES BACK TO NEW") and a bar that fills. PLAY breathes on those rows. A tap, or letting go early, says HOLD PLAY / 3 SECONDS and does nothing. | 6f6db0b |
| 2 | ALL FOUR with a box chosen: OCT-/OCT+ moves that box's octave (-2..+2). SEL held brings up the room's eight scales, with the current one lit and the root shown. While SEL is held, SELECT picks the scale and KNOB 1 the root. A SEL tap moves to the next scale, as inside an instrument. | 3152178 |
| 3 | OCT is the keys' octave in every loaded machine, unless the machine's header claims it (new flag `MMF_OCT` = 32). | 1d10dfb, 0ac4708 |
| 4 | A machine can claim EDIT (`MMF_EDIT` = 16, `mm.h` MM_REV 3). GLOW CAPS is now version 4 and claims it: EDIT nudges its bass and no longer opens UPGRADES. A machine without the flag still opens UPGRADES. | 1d10dfb, 0ac4708 |
| 5 | FX held, KNOB 4 is now WATER: each instrument's send into THE WATER, 0-8 (0 shows DRY). The pool's WET/DRY key sets the send to 0, or back to the last level (4 to start). A save from before F1 reads a wet instrument as 4. Docs, the FX helper and the HUD now say WATER. | fff9869 |
| 6 | THE CASCADE is now version 2 and uses MI_API 4. With EDIT open and a stone's key held: KNOB 2 THROW, KNOB 3 NOTE, KNOB 4 RING. | 751ccf0 |
| 7 | The METRONOME setting is gone. COUNT-IN is the first line and still clicks REC in. Old saves with METRONOME on read as off. | 28ae056 |
| - | Test: Ben's 0.30 saves load. | 74ba08c |

## Choices the plan did not make

- **1:** The hold time is kept in RAM only (`mx_hold`), not in `mx`, whose first bytes are saved. A tap shorter than one frame still counts as a tap, so it says HOLD PLAY. The warning box sits over the top of the menu, so the chosen row stays visible.
- **2:** There was no scale picker before, so I built a small one inside ALL FOUR. The scale and root apply to the whole room, as SEL does everywhere else. The dish keeps its own SEL behaviour from the pool.
- **3:** GLOW CAPS was built for MM_API 2 and cannot ask for the keys' octave itself. For machines whose header says API below 3, the firmware's `mmh_key_note` now adds the octave. Machines built for API 3 or later already ask for it (`MMW_KBSH`), so they are unchanged. `test_api2.c` and `test_api3.c` claim `MMF_OCT`, because their tests use OCT themselves.
- **5, where the send is saved:** in the spare bits of each strip's mute byte in the save. Bit 0 is the mute, bits 1-4 hold the level + 1, and bits 5-7 hold the last level − 1. An older firmware already masks this byte to bit 0, so it still reads these saves correctly.
- **5, wet bit:** the room's `wet` bit is kept equal to "send above 0", so the old wet/dry flag stays true.
- **5, the sound:** each instrument's sound is split into the water at its level. This uses the synth's existing partial path (`sfx_bus_n`, from F8 stage 7); a send of 8 is the old full path.
- **5, the room link:** the link carries the four sends, which raised its revision (`RN_REV` 4). **FM-1s on F1 will not share a room with FM-1s on older firmware.**
- **6, why the knobs are not the lead's proposal:** the firmware always draws EDIT KNOB 3 as a note name and KNOB 2 and 4 as bars with a word under them. So NOTE went on KNOB 3, not KNOB 2. KNOB 2 became THROW (the stone's SIZE) and KNOB 4 became RING (its QUALITY). The splitter's left/right lean stays WIND, under SEQ held.
- **6, THROW:** 3/4 PAST, HALF PAST and 1/4 PAST let that share of the drops fall straight past the stone. ASIDE sends every drop one column to the side, as version 1 did. 1/4 FAR, HALF FAR, 3/4 FAR and ALL FAR throw that share two columns.
- **6, RING:** STILL never rings. Settings 1-7 (RARE to EVERY DROP) set how often a drop knocks the stone's NOTE out of it. It is a new voice 6, a short FM knock, brighter and longer the higher the setting. Each stone can ring at most once every 130-310 ms.
- **6, old layouts:** layouts and the lesson now set RING to STILL and THROW to ASIDE, so the approved film (`tests/cascade_film.ref`) still matches event for event. The layouts also give each stone a NOTE (0-7), ready for RING. Stones from a version-1 layout had quality 3 (NOW AND THEN); **since F1b they start STILL** (Ben, 2026-12-03; see **F1b** below).
- **6, lesson text:** unchanged. It was optional, and it is seven languages of captions.
- **7:** the beat click is now REC's count-in only. Bits 2-3 of the settings byte are written as 0 and never read. The touch test's peek of the settings (19, bit 25) now reads COUNT-IN.
- Test-only host switches: `F1OLDSAVE` writes the strip byte as before F1. `F1OLDMETRO` writes the old METRONOME ON. A `count-in click` log line was added; none of these are in the FM-1 build.

## Tests

`tests/fx_f1_test.sh` (area `room`) has one part per item, plus part 8: Ben's 0.30 saves load. Everything in the
plan's test list is covered:

1. A tap does nothing; letting go after 1 s does nothing; PLAY held 3 s clears (both rows).
2. In ALL FOUR, OCT changes the box's octave; SEL held shows the scales; SELECT and KNOB 1 change them; SEL let go hides them.
3. OCT+ in GLOW CAPS moves the keys' octave.
4. GLOW CAPS' EDIT nudges the bass and opens no UPGRADES. The same file without `MMF_EDIT` (TVER=1) opens UPGRADES.
5. KNOB 4 raises the send to 6 and lowers it to 0. The pool's key gives the last level back. The save keeps "6 0 0 0 (last 6 4 4 4)". A pre-F1 save with ROOTS wet reads 4.
6. THE CASCADE: no ring before RING is turned up. NOTE 5 / RING 7 rings stone 1 at note 5. ALL FAR sends all the CHOIR's water to bowl 4. 3/4 PAST keeps most of it in bowl 2. After a save and reload, NOTE, RING and THROW are all kept.
7. The settings have no METRONOME, and COUNT-IN is first. COUNT-IN clicks REC in (REC held in ALL FOUR), with no clicks before. A save written with the old METRONOME ON loads and never clicks.
8. The four 0.30 fixtures load. Their room reads back from the save with sends 0 (last 4), and nothing clicks.

Other tests changed to match:

- The machine version expectations: GLOW CAPS 4, THE CASCADE 2.
- `watersave.txt`: ROOM AS NEW is now a 3 s hold.
- `quickmix.txt`: its first line is now COUNT-IN.
- `roomhat_test.sh`: six settings lines.
- `mixer_test.mjs` and `touch_test.mjs`: the first line is COUNT-IN.

**The whole suite** (perl alarm, fresh `web/emu/build.sh 0.31`, fresh `./build.sh`):

- First run, before the merge: 378 passed and 5 failed. Three of the failures were tests that knew the old METRONOME line, GLOW CAPS version 3, or where the room link's last bytes were (fixed in f6464e6). The fourth was `ble_web_test`, which passed when run on its own.
- After the merge: **382 passed and 2 failed**. The two were `online_test` ("two took the same seat") and `link_clock_test` ("told 121.6 for 120 BPM"). Both are real-time tests, and both passed when run on their own straight after (137 s and 13 s).

## Load (item 5, `ROOMLOAD=1`, host estimate of the FM-1)

| | worst case (dense room, CURRENT) | as-new, STILL |
|---|---|---|
| every stone at a full send (8: as before F1) | 39 % | 20 % |
| every stone at a part send (4) | 42 % | 20 % |

A part send costs one extra multiply-add pair per sample per voice, about +3 points in the worst case. The FM-1's own
meter has not read it.

## Sizes (main 11760ba → fx/f1, built here)

| | before | after |
|---|---|---|
| FM-1 image | 521,868 B | 522,508 B (+640) |
| RAM .data+.bss | 93,716 B | 93,748 B (+32) |
| synth pool | 342,200 B | 342,200 B |
| `glowcaps.mmach` | 8,360 B, 540 B RAM | 8,360 B, 540 B RAM (version and flags only) |
| `cascade.minst` | 20,940 B, 1,876 B RAM, API 3 | 21,476 B, 1,892 B RAM, API 4 |
| other slot files | unchanged | unchanged |

`build/fm-arcave.fwsc` is 612,234 B with identity FM-1_960. Image space left: 59,056 B.

## The merge with main

`git merge main` (0746e8f, D1 the double jump) went in with **no conflicts**. Git merged both sides of `ac_hall.h`,
`ac_mach.h`, `arcave.c` and `run_arcave_tests.sh`. No text conflicted; `gen_lang.py --update` changed nothing. The
merge commit is deee029. After the merge: the image, slot files and browser build were rebuilt, and the whole suite
was run again (see Tests).

| after the merge | main 0746e8f | fx/f1 merged |
|---|---|---|
| FM-1 image | 524,764 B | 527,100 B (+2,336) |
| RAM .data+.bss | 93,748 B | 93,748 B |
| slot files | as before | `glowcaps.mmach` 8,360 B, `cascade.minst` 21,476 B (as above) |

F1 alone added 640 B to the image. On top of D1 it adds 2,336 B. I have not looked into why; my guess is that
the compiler inlines differently with both sets of changes. Image space left: 54,464 B.

## Untested

- Nothing in this stage has been on an FM-1.
- Nobody has heard the water send at the middle levels, or THE CASCADE's RING.
- The hold bar and the scale popup are checked by log lines only, not by eye.
- The F1 room link (`RN_REV` 4) is not tested between two FM-1s.

## For others

- **Lead:** when merging, note that `RN_REV` went to 4 (see choices, item 5).
- **Lead:** the old manual's METRONOME row went out with item 5's manual edit (fff9869), before item 7's code.
- **A later stage:** JUICE WORKS (API 3) plays `key_note + 12` without `MMW_KBSH` (`juice.c` about line 571), so its keys may not follow OCT. I did not change it; it is outside F1.

## F1b: old CASCADE stones start STILL (Ben, 2026-12-03)

Branch `fx/f1b` from main 0794471, worktree `fm-1 arcave/FM-ARCAVE-f1b`. Nothing pushed.

- **What:** the first time a firmware with THE CASCADE version 2 reads a save, every CASCADE stone in it gets RING STILL (quality 0, in the layout and in the player's own). Version 1 stored NOTE 0 and RING 3 on every stone, so old and new stones cannot be told apart one by one. So this happens once, and then a save bit is set. After that, RING stays as the player sets it.
- **The bit:** `mo.rsv[1]` bit 7 (`CAS_STILL_BIT`, `arcave.c`). D1 keeps bits 0-1 of that byte; `dj_pack` now writes both. A save from before the modes part, or before D1, reads the bit as 0.
- **Where it looks:** the room's places (`svr.room.inst[i]` where `is_.act[i]` is THE CASCADE, number 24; only when the room part is version 3 or 4) and the instruments put by (`is_.other[i]` where `is_.oid[i]` is THE CASCADE). The pool's slots (THE LAUNCHER) and the profile's MUSIC ROOM SONG keep notes and knobs only, no stones, so there is nothing to change there.
- **When:** in `arcave_init`, right after `dj_unpack`, before `room_unpack` reads the room.
- **Test:** `tests/fx_f1b_test.sh` (area `room`). A save is written as version 1 left it (`F1BOLD`, host only). It loads STILL with no ring; without the fix (`F1BSKIP`) the same save rings 20 times. The bit is in the save kept after the first read. A version-2 stone with NOTE 5 / RING 7 keeps it across two saves and loads. A CASCADE put by comes back STILL. Ben's four 0.30 saves load and get the bit.
- **Size:** FM-1 image 527,100 → 527,244 B (+144). RAM unchanged at 93,748 B.

