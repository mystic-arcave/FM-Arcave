# THE FM-1'S SECOND CORE

The FM-1's chip (JieLi AC79) has two cores. Until 2026-12-14 FM-ARCAVE used one: the second was held at power-on and
never started (`firmware/hal/fm1_power.h`, "the second core held"). Ben asked on 2026-12-14 what it would help with,
and then asked for it built straight to a version he can try on his FM-1:

> I've been testing all these builds on a real FM-1, and when everything is playing the S value can jump around a lot.
> Often staying under 50 or 60, but then can spike and so the max read of the S has gone as high as 150%. I'm expecting
> using the second core should help here. Since the other firmwares work so well I'll take the risk with testing the
> second core.

It is built on branch `mutable/engine`: the second core makes the MUTABLE engine's notes. It has run only in the
emulator and the host tests, never on an FM-1.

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

## Reading it on ABOUT

ABOUT's last page has a second reading after S:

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

What to look for: with SOUND ENGINE on MUTABLE and the room busy, S should sit lower and spike less than in the last
build, and C should stay well under 100%.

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
| The ABOUT reading | `firmware/src/arcave/ac_menu.h` |
| Faults, reboot, flash | `firmware/hal/fm1_irq.h`, `fm1_vec.S`, `fm1_sys.h`, `fm1_flash.h` |
| Its RAM code | `firmware/app.ld` (`.c1_text`), `tools/build.py` |

Tests: without a second core the job runs on the first core at the block's end, with the same sound. `C1LATE=1` in
`tests/run_arcave.sh` holds each job until it is taken back, as the second core would; the room's recording is the same
byte for byte.

## Not done

- **Run on an FM-1.** Nothing here has. Whether C stays OFF on some FM-1s, how high C goes, and how much S falls are
  for Ben's FM-1 to say.
- **ARCAVE's own voices on the second core.** With SOUND ENGINE on ARCAVE the second core has nothing to do. Splitting
  FM-ARCAVE's 22 voices between the cores would be the next step if S still spikes there.
- **The effects** (echo, reverb, EFFECT) stay on the first core.
- JamesOS also runs its FM-1 faster (396 MHz, by raising the core voltage). That is a separate step, not taken.
