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

## 2026-12-14, round 3

Ben's DEV page readings after round 2: S about 52-60 % on average (from 89 %) but still peaking near 138 %; WAIT 20-26 %
on average even with only 11 notes sounding (the second core had all the MUTABLE notes plus two in three of the others).
His photos of THE DRUM MILL: about 20 pegs on YOUR OWN peaked at S 104 % / C 113 %, 8 pegs on TAKING TURNS at 41 / 42 %.

> I do think a lot of the struggles were caused by drum mill playing too much too quickly ... The instrument note limit
> may only need apply to Drum Mill. Potentially an even deeper dev measurement system ... takes a snapshot or logs of
> the instrument settings when the cores are pushed too far.

He chose the LOG page (read from photos) over a downloadable file. What was built:

1. **The share moves.** `SY_C2_SHARE` is gone. `sy_c2_q` (0-32, starting at 21, two in three) says how many of every 32
   own-wave voices the second core makes, spread evenly. On the FM-1, after each block: if the first core waited more
   than 1 % of a block for those voices, the share drops by one; if the second core finished with time for one more of
   the first core's voices to spare, it rises by one. The wait at the block's start for the MUTABLE job does not move
   it (the share cannot mend that). The host and the browser keep 21, so `C2=1` and `C2=1 C1LATE=1` still match to the
   bit. DEV shows it as SHARE n/32.
2. **THE DRUM MILL at most six notes.** `sy_who_lim` by place (set in `mi_set` for instrument 23, `SY_MILL_LIM 6`). A
   seventh note fades the Mill's quietest one over about 20 ms (`SY_FAST_REL`, the note budget's fade) and then starts
   as usual. Only the Mill is limited.
3. **The LOG.** From DEV, SELECT (or KNOB 1, ALGORITHM) opens it; SELECT turns its pages, GLO goes back. A busy moment
   starts when one callback takes over 90 % of its time and lasts 3 s. Its busiest callback is kept (`sy_lg` in
   `sy_load_note`): S, C (its busiest block), WAIT, notes, MUTABLE, on core 2, the share, each place's notes. From the
   moment's first frame, each place's instrument, its four knobs, SELECT, SEQ/ARP/LFO, playing or not, and its layout
   (YOUR OWN, TAKING TURNS, ...), plus the picture time and the Mill notes faded during it. The 12 busiest are kept,
   busiest first, until the FM-1 is turned off (`dev_lg`, 728 B of the pool); all are counted. Two a page:

   ```
   #1 0:12  S 135% C 129% WAIT 23%
   NOTES 22 MUT 6 CORE2 4 SH9 PIC 40 CUT 6
     ROOTS 3N K 4 5 4 4 SEL6 S-L YOUR OWN
     MILL 4N K 0 0 0 4 SEL1 --L YOUR OWN
   ```

   (#1 at 0 min 12 s; nN the place's notes; S SEQ, A ARP, L LFO, OFF stopped; SH the share of 32; PIC a picture's ms; CUT
   Mill notes faded.) Host test: `ABOUTLOAD=1 DEVLOG=1 INS=2 INSID=23 tests/run_arcave.sh devlog 4 11` (DEVLOG fakes a
   busy moment every 4 s).
4. DEV and LOG draw over a darker veil, for photos.

Memory after: program 563,152 B of 581,564; RAM 98,004 of 98,304 (300 B free); pool 343,716 of 344,064 (348 B free).
Not run on an FM-1.

## 2026-12-14, round 4: Ben's first LOG

Ben's LOG after a session: 26 busy moments. Nearly all of the 12 kept were THE DRUM MILL alone (CLATTER, the others
stopped or silent): 10 to 12 notes sounding, all of them MUTABLE, none of its own-wave voices for the second core to
share (CORE2 0), S 95-116 %, C 86-107 %, and **WAIT 55-90 %**: the first core spent most of its time waiting for the
second, which made every MUTABLE note. The Mill also had 10 to 12 notes against its limit of 6 (CUT up to 71 in 3 s):
the notes fading for the limit were not counted, and each still cost a whole MUTABLE note.

1. **The MUTABLE notes shared.** Of every 32 entries on the job's list the first core makes `sy_c1_q` itself (the
   list's last ones), at the next block's start, while the second core makes the rest; then it waits for the second's.
   On the FM-1 the share moves a step a block: if the first core waited more than 1 % of a block, it takes one more;
   if the second core was done with time for one more of the first's, it takes one fewer. It starts at 12 of 32. Each
   slot is made by one core only; the engines' scratch is one set per core (`mv_block_on`; the second core's is the
   voice job's mix and fxm buffers, free while it makes slots, so no RAM is added). The host keeps all on one core
   (`C2=1`: 11 of 32 to the first, so the C2 / C1LATE test covers the split).
2. **The Mill's limit counts every note it has sounding,** fading or not. At the limit its quietest note fades over
   about 20 ms; if that one is fading already, it goes in about 4 ms (`SY_CUT_REL`).
3. **DEV's SHARE** is now `a/b`: of 32, the own-wave voices and the MUTABLE notes the second core makes. The LOG's
   second line shows the same as `SHn/m` in place of PIC (41 ms in every moment of the first LOG).

Memory after: program 563,200 B; RAM 98,020 of 98,304 (284 B free); pool 343,768 of 344,064 (296 B free). Not run on
an FM-1.

## 2026-12-14, round 5: Ben's second LOG

Two sessions on round 4. The first, the same instruments as the first LOG (THE DRUM MILL, MOTH LANTERN, THE CASCADE,
THE SPRING), a long one: **one** busy moment (S 94 %, C 62 %, WAIT 0 %). Round 4 did what it was for there. But that
moment had THE DRUM MILL at 15 notes, its limit 6, CUT 43.

The second, THE ROOTS, THE GEODE, THE RACK, THE SEAM: 14 busy moments, S 91-105 %, C 65-78 %, WAIT 1-6 %, 11 to 17
notes, every one MUTABLE, CORE2 0 every time, SH about 20/16 (the engine's notes split about evenly).

What they said:

- **The wait is gone; the first core is still full and the second has a third of its time spare.** With every note
  MUTABLE, the second core had no voices at all: only the engine's work was shared. The rest of each MUTABLE note, its
  envelope, filter, pan and sends (`sy_vrun`), was always the first core's, because it also writes the slot's next
  block onto the list (`sy_c1_add`), which is the first core's alone.
- **The Mill's limit leaked in a burst.** With several notes starting in one block, each start picked the same quietest
  note, already being cut, and cut nothing more.

What changed:

- A MUTABLE voice whose slot's block is made goes into the second core's share (`sy_c2_post`) like any other voice. On
  the second core it does not write the list: it leaves its pitch and TONE (`sy_c2.madd`, `minc`, `mte`) and the first
  core adds them when it takes the voices back (`sy_c2_take`), before the list is handed over. A voice whose block is
  not made (it would make it now, with the first core's scratch) stays on the first core. `sy_c2_q` moves as before,
  now counting every voice the first core made.
- THE DRUM MILL's limit skips a note already being cut (4 ms): it neither counts nor is picked again, so every new
  note past six cuts one more.
- Pool 180 B free (+116 B for the voices' pitches); RAM unchanged (284 B free); program 563,600 B.

Expected: S lower by roughly what C has spare, toward 80-85 % in those moments, with C up to meet it; CORE2 in the LOG
no longer 0 when every note is MUTABLE. THE ROOTS and THE GEODE themselves (10 to 13 notes each) are untouched: no limit
on them (Ben, round 3: the limit for the Mill only).

## 2026-12-14, round 6: Ben's third LOG, the engines lighter

Round 5 worked as meant: CORE2 7 to 9, C up from 65-78 % to 82-99 %, WAIT 1-5 %. But S stayed 96-105 %, so both cores
are now full: the work itself is too much. 60 busy moments with THE ROOTS, THE GEODE, MUSHROOM RACK and CRYSTAL SEAM;
the heaviest have THE RACK at 9 to 12 notes (FIRST LINE, HOLES) or THE GEODE at 12 to 13 (ALL OF IT, HALF AND HALF), 12
to 16 MUTABLE notes in all. Ben: "I'm ok with them getting a pass that makes them more efficient."

Each engine timed on this Mac (ns for one note's block of 32, `MUTABLE` only, not the FM-1's numbers but their ratios):

| Engine | Who | Before | After | |
|---|---|---|---|---|
| FORMANT | THE GEODE | 1,427 | 931 | -35 %, the same sound byte for byte |
| HARMONIC | MUSHROOM RACK | 896 | 574 | -36 %, the same within -80 dB |
| SWARM | THE DRUM MILL | 1,338 | 614 | -54 %, the same sound byte for byte |
| ANALOG | THE ROOTS, CRYSTAL SEAM | 439 | 439 | |

- **FORMANT** (Plaits' grain engine) made a second output, a Z oscillator, every block, which FM-ARCAVE never used.
  It is no longer made (`GrainEngine::main_only`).
- **SWARM** made eight sines beside its eight saws for the same unused output. No longer (`SwarmEngine::main_only`).
- **HARMONIC** (Plaits' additive organ) makes 24 partials in two sets of 12. With the organ's soft shape the upper 12
  are nearly always silent; they are skipped while every one of them is below -80 dB of the whole
  (`AdditiveEngine::Render`), and come back as TONE brightens.

No notes are cut and no limit is added. Expected on the FM-1: the MUTABLE part of each moment a third lighter, S and C
toward 75-85 % in the moments logged. Program 563,744 B; RAM and pool unchanged.

## 2026-12-15, round 7: more notes together (branch room/more-notes)

Ben's LOGs with the music room's ADVANCED strips (branch room/advanced-dev): the strips took only 1-7 % of a core, and he
heard no real change from them; a six-note limit on ROOTS faded its notes so fast (CUT up to 93 in a moment) that only
"the staticky soft crunch" of the attacks was left. S 91-108 %, C 72-110 %, WAIT 5-30 %, THE GEODE at 13-15 notes, the
engine's 16 slots full. Ben: drop ADVANCED, no ROOTS or RACK limits, optimise for more notes; and a half-rate test build.
This branch is main with the DEV page and its LOG back, without ADVANCED and without those limits. What changed:

1. **Quiet MUTABLE tails end sooner.** A MUTABLE note ends at -54 dB of full (`SY_MV_END`), an own-wave note at -72 dB
   as ever. Under the others nothing that quiet is heard, and each tail cost a whole engine note: a long release frees
   its slot about a quarter sooner.
2. **The share is of the work.** The MUTABLE list was split between the cores by its number of entries, but a FORMANT
   note costs about twice an ANALOG one. Each slot now keeps its engine (`sy_mv_mod`) and the first core takes the
   list's last entries up to its share of their summed weight (`sy_mvw`: FORMANT 29, SWARM 19, HARMONIC 18, ANALOG 14,
   the rest 10-16). When the first core waits, its share now grows a step for each 5 % of the block it waited, not one
   step a block whatever the wait.
3. **THE DRUM MILL's limit no longer leaks** in a burst: a note the limit is fading already is neither counted nor
   picked again (before, every start in one block picked that same note).
4. **The half-rate test build** (`--name ...-half`, `DINGHY_DEFS=-DSY_MV_HALF=1`; tests `MVHALF=1`): HARMONIC, ANALOG and
   FORMANT make 16 samples a block at 22 kHz, widened to 32 between each two (mv.cpp `mv_half`). FORMANT's formant,
   set in the rate's own steps, is raised an octave to stay in place. On this Mac a note's block: HARMONIC 959 -> 526
   ns (-45 %), ANALOG 535 -> 353 (-34 %), FORMANT 939 -> 619 (-34 %). Pitch and level within the same tests' limits
   (each engine's middle within 0.2 dB). The top above 11 kHz is gone, with some soft images of the highest partials.
   SWARM (THE DRUM MILL), the soft voices and the drums are as ever.

None of this is measured on an FM-1: the LOG will say.

## 2026-12-16: the DEV page and its LOG out again

Ben, after 0.32-notes-5: "Everything is sounding quite good. Push everything to Main except the DEV and LOG parts." Out: the
DEV line and page, the LOG, the top bar's numbers, what only they measured. The time guards and the second core's share keep
their own measures, and ABOUT's last page has its S F M D again. The DEV build stays on the branch `room/more-notes`.

## Reading it (DEV, and ABOUT before round 2)

(2026-12-14, after round 6: Ben no longer needs it, and the DEV page, its LOG and the top bar's numbers are gone.
ABOUT's last page has S, F, M and D again, as in 0.32; the readings below are kept as a record.)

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

**Round 9 (2026-12-15, `0.32-notes-2`).** Ben on an FM-1: no difference heard between whole and half rate, and no peaks
logged. So half rate is the norm (`SY_MV_HALF` 1; `MVHALF=0` in the tests is the whole rate), with SWARM too, which makes
it all four of the costly engines. MUTABLE notes at once go from 16 to 24 with the second core running (`SY_MV_CAP2`) and
from 12 to 16 without it; the synth's own voices from 22 to 30 while the room is on MUTABLE (`SY_NV`; on ARCAVE 22 as
before, `SY_NV_OLD`). The memory: each engine's slot is only as big as that engine needs (`mv.cpp`, the engines' buffers
inside the union), the picture's rows on their way to the screen 30, not 32, and THE LAUNCHER's echo list in the pool.
Not run on an FM-1 yet: whether 24 at once keeps under 100 % is for LOG to say (MUT, S, C, WAIT).

## Memory

| | Used | Of | Free |
|---|---|---|---|
| Program | 564,992 B | 581,564 B | 16,572 B |
| RAM (.data + .bss) | 97,780 B | 98,304 B | 524 B |
| Pool | 343,468 B | 344,064 B | 596 B |

The second core's stack is 2 KB of RAM, its idle loop a little RAM code. The lists and the made blocks (about 2.5 KB)
sit at the end of the MUTABLE engine's working memory (`sy_mv_mem`, POTION CHOIR's lesson buffer), after its 24 slots.

## Where it is

| Part | File |
|---|---|
| Start, stop, check word, fallback | `firmware/hal/fm1_cpu1.h`, `fm1_cpu1.S`, `fm1_cpu1_stop.h` |
| Power-on start and test | `firmware/src/fm_arcave.c` (`app_cpu1_boot`), called from `firmware/src/platform.c` |
| The lists, the job, taking it back | `firmware/src/arcave/ac_synth.h` (`sy_c1_*`, `sy_c1_check`) |
| Shared voices, starts spread, budget | `firmware/src/arcave/ac_synth.h` (`sy_vrun`, `sy_c2_*`, `SY_C1_STARTS`, `sy_budget`) |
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
