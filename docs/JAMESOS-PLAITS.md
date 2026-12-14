# JamesOS's Plaits next to MUTABLE and ARCAVE: a comparison on paper

Asked by Ben on 2026-12-13: JamesOS says its Plaits engines are "extremely optimized for the FM-1". How do they compare
with the Mutable engines on this branch and with FM-ARCAVE's own sound, before anything is built to test?

Nothing was built for this report. It rests on:

- JamesOS 1.0.1 (build 3597, commit 19c1358) and its Plaits package, jamesos-plaits (commit e1a0533, 2026-12-12).
  Its timings were measured on an FM-1 by its author.
- Mutable Dreams (commit 8729227), where this branch's engines come from, and its own cost table.
- Official Plaits from Mutable Instruments' repository (commit f4cfa76), to see what each of the two changed.
- Our own builds of this branch, and one size test: the engines MUTABLE uses, compiled both ways with FM-ARCAVE's
  compiler and flags.

## In short

- **JamesOS's Plaits sounds like Plaits.** For the engines we use it gives the same samples as official Plaits, or
  differs by rounding. HARMONIC and MODAL are close but not identical. Comparing it with our MUTABLE by ear should find
  nothing, though nobody has listened to it side by side.
- **It is much cheaper to run.** On JamesOS's own measurements, a note costs 40 to 75 % less time than official
  Plaits, for the way we use the engines.
- **Time, not sound, is what limits MUTABLE on the FM-1.** MUTABLE has only been heard in the browser, where there is no
  time limit. On the FM-1, the one reading we have puts the room at 70 % (85 % at its peaks) with ARCAVE's sound.
  At official Plaits costs, only one or two notes at a time would get through Mutable while all four instruments play.
  The rest would stay ARCAVE. That has not been measured: it is the first thing to find out.
- **It doesn't fit as it is.** For the nine engines MUTABLE uses, JamesOS's code is twice the size: 20 KB more with
  our compiler. The image has 12 bytes free.
- **Not all of its speed would come along.** Part of it comes from things FM-ARCAVE doesn't have or doesn't do:
  32 KB of code in RAM, a different compiler with looser floating-point maths, a faster clock and the second core.
  How much of the saving survives in our build can only be timed on the FM-1.

## The three engines

| | ARCAVE | MUTABLE (this branch) | JamesOS's Plaits |
|---|---|---|---|
| What it is | FM-ARCAVE's own voices | Official Plaits 1.2 code, plus Rings and Elements, as Mutable Dreams keeps it | Plaits 1.2's 24 engines, reworked for speed by JamesOS's author |
| Maths | Whole numbers (fixed point), no floating point | Floating point on the FM-1's FPU | Floating point, with looser rounding rules for speed |
| Sounds | 19 waves: sine, triangle, square, saw, noise, FM, phase distortion, sync, ring, fold, sub, plucked string, pipe, vowel, swarm and others | Nine Plaits engines (ANALOG, FORMANT, HARMONIC, FM, MODAL, SWARM, kick, snare, hat), Rings and Elements | All 24 Plaits engines; no Rings or Elements |
| Around it | Its own envelope, filter, movement and effects | The oscillator only. Each note keeps ARCAVE's envelope, filter, movement and effects | JamesOS's own voices: a low-pass gate, filters, drive, delay and reverb |
| How it runs | One core, 22 voices | One core, inside ARCAVE's voices, from flash, at -O2 | Both cores, at 396 MHz. Hot loops and tables run from RAM |
| Cost of a note | A whole voice is under 4 % of the FM-1, its share of the effects included | 8 to 14 % for the oscillator alone (table below) | 2 to 9 % (table below) |
| Space in the image | Always there | 42 KB | About twice MUTABLE's for the same engines |

How the ARCAVE figure was found: on Ben's FM-1 the STRESS TEST's busiest scenario played 22 voices with every effect
at 86 % (2026-11-29). So one whole ARCAVE voice is under 4 %.

What this branch changed in official Plaits is small. The sample-rate constants are set for 44.1 kHz. A block can be 64
samples. ANALOG, FM and HARMONIC skip the second output when it isn't used. Those are Mutable Dreams' changes; the rest
is Mutable Instruments' code line for line.

JamesOS's package changes thousands of lines. In the modal resonator's header alone, 1,824 lines differ.

## Does JamesOS's Plaits sound different?

Its author compared each engine with official Plaits on a computer, with the same notes and control movements.

| Engine | Our name | Who uses it | JamesOS against official Plaits |
|---|---|---|---|
| Dual Wave | ANALOG | ROOTS, CRYSTAL SEAM | Under 0.001 %: one step of rounding |
| Formant | FORMANT | THE GEODE | Under 0.001 %: one step of rounding |
| Harmonic | HARMONIC | MUSHROOM RACK | A held note: 6 samples (0.14 ms) late and 0.11 % apart. Controls moving: the waveforms drift apart |
| 2-op FM | FM | forced voice | Identical |
| Grain Cloud | SWARM | the SWARM wave | Identical |
| Modal | MODAL | forced voice | A held note: 3.4 % apart. Controls moving: 54 % apart |
| Hi-hat | HAT | drums | Identical |
| Snare | SNARE | drums | Main output identical |
| Kick | KICK | drums | 0.2 % apart at most |

HARMONIC and MODAL differ because JamesOS updates their controls every 24 samples instead of every 12. MUTABLE already
updates every engine's controls once per 32-sample block, so the difference this makes in our use is smaller still.
On the FM-1 itself the numbers also drift by rounding, because JamesOS builds with looser floating-point maths.

So Ben's three picks (ANALOG, FORMANT, HARMONIC) would sound as they do now. **A build to compare JamesOS's Plaits with
ours by ear, in the browser, would show nothing.** The difference is on the FM-1: how many notes it can carry through
Mutable before the guard sends them back to ARCAVE.

### What would sound different

Different sound would come from engines we don't have yet, or from playing Plaits the way the module does:

- **Plaits engines MUTABLE doesn't use.** They are all official Plaits, so we already hold their source, and JamesOS
  makes them cheaper. For Ben's soft, slowly moving taste: STRING MACHINE (a string-ensemble pad with its own chorus),
  CHORDS, ANALOG VCF (a filtered analogue voice), WAVETABLE and WAVE TERRAIN (slowly morphing tones), and the 6-op FM
  banks (DX7-style electric pianos and pads).

  The catch is memory for each note. A MUTABLE slot is about 1.75 KB. STRING MACHINE's chorus needs 4 KB a note,
  STRING 5 KB, the 6-op FM bank holds 32 patches, and PARTICLES needs 16 KB. WAVETABLE and WAVE TERRAIN need the wave
  data in flash.
- **Mutable Dreams' own voices**: FELT, SILK, VELVET KEYS, REED and AERO. These aren't Plaits engines. Each is a few
  sines with slow drift, written to be soft, and much cheaper than any Plaits engine. They are in Mutable Dreams'
  source, under its own licence terms.
- **A low-pass gate.** The Plaits module, Mutable Dreams and JamesOS can all play a note through a low-pass gate: the
  tone darkens as the note fades, like a struck or plucked thing. MUTABLE uses ARCAVE's envelope and filter instead.
  The gate is small, and official Plaits' version is already in this branch's source.

## What a note costs on the FM-1

These are percentages of the whole FM-1 (one core at 44.1 kHz) for one note, with its controls moving. JamesOS's
figures are for the main output only, which is all MUTABLE uses.

| Our name | Official Plaits, 360 MHz | Mutable Dreams' own figure | JamesOS, 360 MHz (estimate) | JamesOS, 396 MHz |
|---|---:|---:|---:|---:|
| ANALOG | 8.0 % | 10 % | 2.3 % | 2.1 % |
| FORMANT | 8.5 % | | 2.9 % | 2.7 % |
| HARMONIC | 12.5 % | 17 % | 5.9 % | 5.4 % |
| FM | 9.1 % | 18 % | 4.0 % | 3.6 % |
| MODAL | 14.1 % | | 9.8 % | 8.9 % |
| SWARM | 8.8 % | | 5.0 % | 4.5 % |
| KICK | 8.4 % | 8 % | 3.1 % | 2.9 % |
| SNARE | 11.1 % | 13 % | 3.6 % | 3.3 % |
| HAT | 9.3 % | 8 % | 2.6 % | 2.3 % |
| RINGS | (not Plaits) | 27 % | | |
| ELEMENTS | (not Plaits) | 30 % | | |

How to read it:

- **Official Plaits, 360 MHz:** JamesOS's own measurement on an FM-1 at its standard clock (README of 2026-11-30),
  with both outputs. This is the nearest thing we have to what MUTABLE costs now. Ours skips the second output in
  ANALOG, FM and HARMONIC, so it should be a little lower there.

  Ours also runs from flash and at -O2, and Mutable Dreams says its engines run from RAM "out of the way of the shared
  32 KB flash cache's misses". So it could also be higher. Our build has never been timed.
- **Mutable Dreams' own figure:** its admission table. Each figure is a note's share of the time, measured on an early
  version with its own per-note extras, and set high on purpose ("conservative").
- **JamesOS, 396 MHz:** its latest measurement (2026-12-12), main output only. JamesOS runs the FM-1 at 396 MHz.
- **JamesOS, 360 MHz:** the 396 figure times 1.1. JamesOS's earlier figures show time scales with the clock almost
  exactly (37,353 against 41,105 ns summed: 1.100).

A held note with nothing moving is cheaper still in JamesOS: HARMONIC 3.2 %, ANALOG 1.5 %. MUTABLE's notes move most
of the time: their pitch follows vibrato and their TONE moves.

### What this means for MUTABLE on Ben's FM-1

The guard in this branch adds no new Mutable note once the last block used more than 85 %. Above 90 %, it sends the
quietest Mutable note back to ARCAVE. Ben's reading in the room, all four playing, was 70 % on average and 85 % at the
peaks (2026-12-08, with THE CASCADE and MOTH LANTERN loaded).

| If a note costs | Mutable notes at once, all four playing (rough) |
|---|---|
| Official Plaits: ANALOG 8 %, HARMONIC 12.5 %, FORMANT 8.5 % | 1 or 2. At the peaks, none are added |
| JamesOS at 360 MHz: ANALOG 2.3 %, HARMONIC 5.9 %, FORMANT 2.9 % | About 5 of ANALOG or FORMANT, 2 or 3 of HARMONIC |

Each Mutable note also saves the small ARCAVE oscillator it replaces, which these rough counts leave out.

So on the FM-1, MUTABLE today is probably a mix: a few notes through Mutable and most through ARCAVE. That is the
opposite of the browser, where every note goes through Mutable. Whether that's true is the first thing to measure.

## Where JamesOS's speed comes from, and what FM-ARCAVE could take

| Where it comes from | Would FM-ARCAVE get it? |
|---|---|
| **Changed engine code:** results kept until their inputs change, faster paths when the controls hold still, an output nobody hears not computed, tables instead of maths, controls updated every 24 samples | Yes. It is source code. It doubles the size (below). |
| **Hot loops and tables in RAM:** JamesOS keeps 32 KB of code in RAM. Flash code goes through a cache shared with everything else | No room. RAM holds 95,844 B of 98,304, and the pool 342,200 B of 344,064. |
| **A different compiler** (the open pi32v2 LLVM 23) at -O3, with looser floating-point maths and a post-pass that reorders instructions | Not without changing FM-ARCAVE's compiler. The looser maths would also break a rule our tests rely on: the computer, the browser and the FM-1 make the same note. |
| **396 MHz** in place of the standard 360: 10 % more time | Possible, but it raises the chip's core voltage. JamesOS does it from its own bootloader, with checks and a rescue path. It is a hardware change with its own risks. |
| **The second core** | JamesOS renders voices on it, and Mutable Dreams runs its mixing and effects there. FM-ARCAVE keeps it switched off. It is the largest single gain (about twice the time for sound) and the largest job. |

How much of the 40 to 75 % saving is the engine code alone, the part that would come along, isn't known. JamesOS's
version of 2026-11-30 already had many code changes and saved 0 to 30 % at the same clock. The big step came on
2026-12-12, in one commit that changed 87 files of engine code and also turned on -O3 and the looser floating-point
maths. The instruction post-pass came a day later and saved another 7 to 11 %. Only timing it on the FM-1 would tell.

## Space

| | Code |
|---|---:|
| The nine Plaits engines MUTABLE uses, our version (FM-ARCAVE's compiler, -O2) | 19,284 B |
| The same nine, JamesOS's version, same compiler and flags | 39,298 B (+20,014) |
| JamesOS's version at -Os (smaller, slower) | 33,640 B (+14,356) |
| Ben's three picks only (ANALOG, FORMANT, HARMONIC): ours | 8,208 B |
| The same three, JamesOS's | 19,338 B (+11,130) |

The biggest growth is in the modal resonator (798 → 6,528 B) and the harmonic oscillator (1,504 → 5,808 B).

What MUTABLE holds in the image now: Plaits 21.5 KB, Elements 7.4 KB, Rings 3.8 KB, Mutable's shared library code
(stmlib) 2.7 KB, and this branch's glue 6.4 KB. The image has 12 B free.

So JamesOS's versions of Ben's three picks would about fit if RINGS and ELEMENTS were taken out (11.2 KB between them).
AUTO doesn't use those two, but they would leave MUTABLE VOICE. The other six would need room made elsewhere in
FM-ARCAVE.

## Licences

JamesOS's Plaits package is GPL-3.0-only as a whole. The Plaits files in it keep Emilie Gillet's MIT notices.
FM-ARCAVE is GPL-3.0-only, so its code can be used here, with its notices and a credit.

## What I'd test, in order

1. **Hear MUTABLE on the FM-1 itself (no new build).** Install this branch's `build/fm-arcave.fwsc` from the site's
   INSTALL page. Play the room with SOUND ENGINE on MUTABLE and read S% on ABOUT. If it sits between 85 and 90 %, the
   guard is busy and many notes are going back to ARCAVE. Listening there also tells whether the mix of the two sounds
   still pleases Ben. A small build could add a count of notes through Mutable and notes given back, but there is no
   room for it today.
2. **A JamesOS build of Ben's three picks.** ANALOG, FORMANT and HARMONIC from JamesOS's package in place of the
   official ones. RINGS and ELEMENTS come out to make room; everything else stays the same. Ben installs it, then the
   current one, and compares S% and how much of the room stays Mutable. By ear, the notes should match.
3. **If the aim is a new sound rather than more notes:** one or two new soft voices. Candidates are Plaits' STRING
   MACHINE or CHORDS, or Mutable Dreams' FELT, SILK or VELVET KEYS, and a low-pass gate on MUTABLE's notes. Each needs
   flash room, and the Plaits ones need memory for each note.
4. **Later, the second core.** It is the one change that roughly doubles the time for every sound, ARCAVE's included.

My pick is 1, then 2. Step 1 costs nothing and answers whether time is really the limit. Step 2 is the build that
would show what JamesOS's optimization gives FM-ARCAVE.

## Sources

- JamesOS: https://github.com/aarongrando/JamesOS (19c1358). Its Plaits package:
  https://github.com/aarongrando/jamesos-plaits (e1a0533; README of b18ebb2 for the sound comparison, fb2d7e4 for the
  360 MHz timings, benchmarks.csv for the 396 MHz timings).
- Mutable Dreams: https://github.com/kidbee85-beep/mutable-dreams (8729227). Admission table in `app/dsp/dreams.cpp`;
  RAM code in `app/third_party/md_ram.h` and `app/fm1.toml`.
- Official Plaits: https://github.com/pichenettes/eurorack (f4cfa76).
- Size test: `build/jsize/sz.cpp` (not committed: `build/` is not kept). It builds and renders each of the nine engines
  once, compiled with FM-ARCAVE's MUTABLE flags (`tools/build.py` MV_FLAGS). JamesOS's side adds its device profile
  and C++14. It needed two changes: its hi-hat takes one more argument, and three system headers our compiler lacks
  were stubbed.
- FM-ARCAVE figures: this branch's last build (image 581,552 of 581,564 B) and the symbols of `build/fm-arcave.elf`.
  Ben's STRESS TEST run (2026-11-29) and room reading (2026-12-08).
