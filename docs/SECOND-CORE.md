# THE FM-1'S SECOND CORE

The FM-1's chip (JieLi AC79) has two cores. Until 2026-12-14 FM-ARCAVE used one: the second was held at power-on and
never started (`firmware/hal/fm1_power.h`, "the second core held"). Ben asked on 2026-12-14 what it would help with,
and then asked for it built straight to a version he can try on his FM-1:

> I've been testing all these builds on a real FM-1, and when everything is playing the S value can jump around a lot.
> Often staying under 50 or 60, but then can spike and so the max read of the S has gone as high as 150%. I'm expecting
> using the second core should help here. Since the other firmwares work so well I'll take the risk with testing the
> second core.

It is built on branch `mutable/engine`: the second core makes the MUTABLE engine's notes and, since round 2 below, two
in three of the voices in FM-ARCAVE's own waves. It has run only in the emulator and the host tests, never on an FM-1.

## What it does

The sound is made 256 samples at a time (5.8 ms), in eight blocks of 32 (0.73 ms each). The S% on ABOUT is how much of
those 5.8 ms the first core spends making it. Everything else (the pictures, the buttons, Bluetooth, the saves) gets
what is left.

With SOUND ENGINE on MUTABLE, the Plaits and Mutable Dreams notes are the heavy part. Now, for every block:

1. The first core makes the voices that play in FM-ARCAVE's own waves.
2. It takes back the MUTABLE notes the second core made while it did that.
3. It runs those notes through each voice's envelope, filter and effects, as before.
4. At the block's end it writes down what each MUTABLE note needs next (its pitch and TONE now; for a note beginning,
   everything about it) and hands the list to the second core, which makes the next block of every one of them.

So the MUTABLE notes are made one block ahead, 0.73 ms, which can't be heard. A note that begins waits that one block
before it is heard, so its start is never cut. The first core only waits for the second when the second is slower than
the rest of a block, and then only for the difference.

The cap on MUTABLE notes sounding at once rises from 12 to 16 while the second core is running (`SY_MV_CAP2`). The time
guards (`SY_MV_BUSY`, `SY_MV_SHED`) are unchanged: they read the first core's time, so they still keep the sound whole if
it runs short.

## 2026-12-14, round 2

Ben's first reading on his FM-1 with this build, a very busy DRUM MILL and THE SPRING playing: **S 89/144%, C 5/151%**.

> I really like all the instruments and when they're playing solo it works decently, but as soon as they're all playing
> at the same time it falls apart.

So the second core was nearly idle (5 % on average): the MUTABLE notes were only a small part of the work, and most of S
was still the voices in FM-ARCAVE's own waves, the effects and the rest on the first core. Its rare long job (151 %) also
made the first core wait. What was built in answer:

1. **The own-wave voices shared.** Each block, after taking back the MUTABLE job, the first core hands two in three of
   the voices playing in their own waves to the second core (`SY_C2_SHARE 3`; `sy_c2_post`, `sy_c2_job`, `sy_c2_take`
   in `ac_synth.h`). Each core makes its voices into its own busses with its own noise generator, and the first adds
   the second's busses in before the effects. A voice's block is now one function, `sy_vrun`, used by both cores.
   Without a second core everything stays on the first core and the sound is the same as before. Host check: `C2=1`
   (shared as on an FM-1) against `C2=1 C1LATE=1` (the second core's work made as late as it can be) is the same to the
   bit (`tests/mutable_test.sh`). Its memory, `sy_c2_t` (about 800 B), is in the pool.
2. **Note starts spread.** At most two MUTABLE notes begin in one job (`SY_C1_STARTS`); the rest wait a block or two
   (0.7 to 1.5 ms). A waiting voice is marked: `mvw` 1 while its start is on a list, 2 once that list is handed over (it
   sounds from the next block). With `C1STARTS=16` the host's sound is the same as the previous build to the bit.
3. **A note budget** (`sy_budget`). When the last block took more than 80 % of its time, the quietest tail (a note dying
   away or let go, never a held one or one still rising) fades out over about 20 ms; over 95 %, two of them, each 5.8 ms
   callback. New notes always start. Test option `BUDGET=1`.
4. **Measures.** The first core's time in five parts (STEP: the clock and notes starting; VOICES; WAIT for the second
   core; FX: EFFECT, hum, echo, reverb; OUT: the limiter), and counts: notes sounding now and most, of them MUTABLE and on
   the second core, LATE (notes begun late by rule 2), FADED (tails faded by rule 3). C now counts both of the second
   core's jobs in a block.
5. **The DEV page.** A new first line of the settings (GLO), selected as they open, shown only where the FM-1 measures
   (not in the emulator or the host tests, so the menu is as it was there). S and C large (now / most %), the most of
   the last 3 seconds, then two columns: CORE 1's parts and NOTES; PICTURE MS F, M, D; TOP BAR NUMBERS ON or OFF. PLAY
   sets every "most" back to 0, PRESETS (or OCT+) turns the top bar numbers on or off, GLO or OCT- goes back. The
   measures left ABOUT's last page (the version and battery reading stay there). `tests/roomclock_test.sh` reads the DEV
   page now.
6. **The top bar.** On an instrument's screen, in place of its name: S now / most of the last 3 seconds, and C the same
   (red when S is over 100 %). FM-1 only; DEV turns it off.

Memory after: program 560,140 B of 581,564; RAM 97,924 of 98,304 (380 B free); pool 342,988 of 344,064. Not run on an
FM-1.

## Reading it (DEV, and ABOUT before round 2)

The DEV page (and before round 2 ABOUT's last page) has a second reading after S:

- **C 23/41%**: the second core's share of a block now / the most it has taken since power-on (its first two seconds
  left out).
- **C OFF n**: the second core is not used, and the first makes the MUTABLE notes as before. n says why:

| n | Why |
|---|---|
| 1 | it read the list it was given wrong (the check word did not match three times) |
| 2 | it was late: not finished 3 ms after it was given a block |
| 3 | it failed earlier since power-on, so it is not started again until the FM-1 is switched off |
| 4 | it faulted |
| 5 | it did not answer when started |
| 6 | at power-on it made a few test notes and they were not the same as the first core's |
| 7 | the last start did not end well (the boot guard's count), so this start stays on one core |

With no reading after S, the build has no second core (the emulator, or the SMK board).

What to look for:

- Read the top bar on an instrument's screen while everything plays. S should sit lower and spike less than in the last
  build, and C should now carry a real share (well over 5 %) while staying under 100 %.
- Open DEV (GLO, PLAY: it is the first line) to see which part of the first core's time is largest: VOICES, WAIT, FX or
  STEP. A large WAIT means the second core is the slower one; FADED counts how often the budget thinned the sound.
- C OFF n means the second core was retired and the first is doing all of it again: the table above says why.

## Safety

The start code is the board support package other FM-1 firmwares share: Mutable Dreams' `fm1_cpu1.h`, `fm1_cpu1.S` and
`fm1_cpu1_stop.h` (MPL-2.0, which FM-ARCAVE's GPL-3.0 can include with their notice; each change marked). Melodee,
X0X, Mutable Dreams and JamesOS run both cores with it. What it and FM-ARCAVE's side do:

- **Back to one core on any trouble.** `FM1_CPU1_FALLBACK 1`: a misread, a late block or a fault retires the second
  core, the first makes that block itself, and the sound goes on. It is not tried again until power-off.
- **A check word on every list.** The first core signs each list it hands over; the second re-reads a list whose word
  does not match (some FM-1s now and then read shared RAM wrong), up to three times, then gives up (C OFF 1).
- **A test at power-on.** Before the sound starts, both cores make the same notes of seven engines for five blocks,
  and their results are compared. Different results: one core (C OFF 6).
- **Saves.** The second core must not run from the flash while the first writes it. Before any flash write, the first
  core asks it to go idle in its RAM loop and waits (`FM1_FLASH_QUIET`, `fm1_cpu1_quiet`).
- **Faults and resets.** A fault on the second core goes to its own handler first. Rebooting and the updater hold it.
- **One failed start, then one core.** If a start did not end well, the next power-on does not try (C OFF 7).

Felucca saw faults on the second core only in builds with Bluetooth (2026-10-15, noted in `hal/fm1_ble_rf.h`).
FM-ARCAVE has Bluetooth (PLAY WITH MY FM-1), so that is worth trying on purpose: PLAY WITH MY FM-1 over Bluetooth with
the room on MUTABLE, then a save.

## Memory

| | Used | Of | Free |
|---|---|---|---|
| Program | 556,828 B | 581,564 B | 24,736 B |
| RAM (.data + .bss) | 97,556 B | 98,304 B | 748 B |
| Pool | 342,200 B | 344,064 B | 1,864 B |

The second core's stack is 2 KB of RAM, its idle loop a little RAM code. The lists and the made blocks (about 2.5 KB)
sit at the end of the MUTABLE engine's working memory (`sy_mv_mem`, POTION CHOIR's lesson buffer), after its 16 slots.

## Where it is

| Part | File |
|---|---|
| Start, stop, check word, fallback | `firmware/hal/fm1_cpu1.h`, `fm1_cpu1.S`, `fm1_cpu1_stop.h` |
| Power-on start and test | `firmware/src/fm_arcave.c` (`app_cpu1_boot`), called from `firmware/src/platform.c` |
| The lists, the job, taking it back | `firmware/src/arcave/ac_synth.h` (`sy_c1_*`, `sy_c1_check`) |
| The DEV page and the reading | `firmware/src/arcave/ac_menu.h` (`dev_draw`); the top bar in `ac_room.h` (`rm_head`) |
| Shared voices, starts spread, budget, measures | `firmware/src/arcave/ac_synth.h` (`sy_vrun`, `sy_c2_*`, `SY_C1_STARTS`, `sy_budget`, `sy_pf`) |
| Faults, reboot, flash | `firmware/hal/fm1_irq.h`, `fm1_vec.S`, `fm1_sys.h`, `fm1_flash.h` |
| Its RAM code | `firmware/app.ld` (`.c1_text`), `tools/build.py` |

Tests: without a second core the job runs on the first core at the block's end, with the same sound. `C1LATE=1` in
`tests/run_arcave.sh` holds each job until it is taken back, as the second core would; the room's recording is the same
byte for byte.

## Not done

- **Run on an FM-1.** Nothing here has. Whether C stays OFF on some FM-1s, how high C goes, and how much S falls are
  for Ben's FM-1 to say.
- **ARCAVE's own voices on the second core:** done in round 2 (two in three of them).
- **The effects** (echo, reverb, EFFECT) stay on the first core.
- JamesOS also runs its FM-1 faster (396 MHz, by raising the core voltage). That is a separate step, not taken.
