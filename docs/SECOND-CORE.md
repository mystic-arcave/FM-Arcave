# THE FM-1'S SECOND CORE

The FM-1's chip (JieLi AC79) has two cores. FM-ARCAVE uses one: the second is held at power-on and never started
(`firmware/hal/fm1_power.h`, "the second core held"). Ben asked on 2026-12-14 what it would help with, and is in
strong support if FM-ARCAVE can use it. This is the answer and a plan. Nothing here is built yet.

## What it would help with

Everything FM-ARCAVE does runs on one core: the sound (22 voices, the effects, the MUTABLE notes), the pictures, the
buttons, Bluetooth and the saves. The sound runs first, every 32 samples (0.73 ms). The pictures get what is left.

- **More MUTABLE notes.** In the music room the sound already takes 70 to 85 % of each block on Ben's FM-1 (the S% on
  ABOUT, 2026-12-08). A Plaits note costs about 8 to 14 % of a block. That is why MUTABLE has a cap of 8 notes and a
  guard that hands notes back to ARCAVE's sound when time runs short. The second core could render the MUTABLE notes
  while the first does everything else. That is roughly another 10 Plaits notes, or many more of Mutable Dreams' soft
  voices, which cost far less.
- **Steadier sound.** Ben's rule is that constant audio and tempo matter most. With the heavy sound work on its own
  core, a busy picture can no longer push the sound late.
- **Smoother pictures.** Whatever the second core takes, the first core gets back for drawing.

It would not make the FM-1 louder or change the sound itself. It gives time.

## Is it safe on the FM-1?

Other FM-1 firmwares already run both cores: Melodee, X0X, Mutable Dreams and JamesOS. Their start code is shared as a
board support package (Felucca's and Mutable Dreams' `fm1_cpu1.h`, MPL-2.0, which FM-ARCAVE's GPL-3.0 can include with
its notice). What they found:

- The second core can run code from the flash, but while the first core writes the flash (a save), it must not. Its
  idle loop sits in RAM, and saves wait until it is idle.
- On some FM-1s the second core now and then reads shared RAM wrong. The driver checks for this. With
  `FM1_CPU1_FALLBACK 1` it goes back to one core for the rest of that power-on, and the sound carries on the old way.
- Felucca saw faults on the second core only in builds with Bluetooth (2026-10-15, noted in `hal/fm1_ble_rf.h`).
  FM-ARCAVE has Bluetooth (PLAY WITH MY FM-1), so this is the first thing to test.
- It needs memory for its stack and idle loop, about 3 to 5 KB. FM-ARCAVE has about 3 KB of RAM free and about 2 KB of
  the pool. That is tight but should fit.

JamesOS also runs its FM-1 faster (396 MHz, by raising the core voltage). That is a separate step, and not part of
this plan.

## The plan

1. **A test build: is the second core alive on Ben's FM-1?** Start it at power-on with the fallback on, give it a small
   job every block, and show the result on ABOUT: CORE 2 ON, or CORE 2 OFF and why. The sound and the game stay
   exactly as they are. Ben installs it, uses Bluetooth and saves, and reads ABOUT.
2. **The MUTABLE notes on the second core.** Each block, the first core hands the second the MUTABLE slots to render,
   one block ahead (0.73 ms later than now, which can't be heard). If the second core fails, the notes go back to the
   first core as they run today. The cap of 8 rises to as many as the second core's time allows, and it gets its own
   time reading on ABOUT.
3. **Later, if wanted:** split ARCAVE's own 22 voices between the cores too, so the whole sound has twice the time.

Each stage is a build for Ben's FM-1 first. The next stage starts only after the last one has run on it.
