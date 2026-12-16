# THE MUTABLE ENGINE

A second sound for the music room's instruments, next to FM-ARCAVE's own. The notes go through Mutable Instruments'
Plaits, as Mutable Dreams runs it on the same FM-1, or through Mutable Dreams' own soft voices. Switch between the two
while the room plays to hear the same song one way and then the other.

Asked by Ben on 2026-12-13 ("in place of the existing sound engine, or next to it if there's space so I can hear them
one after another"). There was room, so it sits next to it. Built on branch `mutable/engine`.

What happened since:

- **2026-12-14, morning.** Rings and Elements went out, and so did the race back out of the Arcave's upper door (Ben:
  "I think very few people play that"). That made room for Mutable Dreams' soft voices and Plaits' ANALOG VCF.
- **2026-12-14, after Ben played it.** Every instrument now has its own Mutable voice, and every engine no instrument
  uses went out (Ben: "that should be all the current pushed instruments having Mutable or Plaits sound engines instead
  of the defaults. So in this next build all of the unused sound engines can be taken out"). CASCADE and MOTH LANTERN
  got a slow swell, and the loaded instruments' tails got shorter. Turning a knob while an instrument plays no longer
  plays a note. The MUTABLE notes moved to the FM-1's second core ([SECOND-CORE.md](SECOND-CORE.md)).

The second core and this round's changes have not been played on an FM-1 yet.

## Where it is

MUSIC ROOM settings (GLO tap, MUSIC ROOM), the last lines:

| Line | Values | What it does |
|---|---|---|
| SOUND ENGINE | ARCAVE, MUTABLE | ARCAVE: the game's own sound, as before. MUTABLE, where a room starts (2026-12-15, Ben): the instruments' notes go through the Mutable engines. |
| MUTABLE VOICE | AUTO, CHOOSE | AUTO gives every instrument its own voice (below). CHOOSE shows a line for each of the room's four instruments under it. |
| (each instrument, on CHOOSE) | Plaits' HARMONIC, ANALOG, FORMANT, SWARM, then Mutable Dreams' SILK, AERO, BREATH | The voice that instrument's notes go through. It starts on the instrument's own; drums stay drums, and CASCADE and MOTH LANTERN keep their slow swell. An instrument with no voice of its own shows BY WAVE until one is picked. |

(Until 2026-12-14 MUTABLE VOICE was one voice for every note; Ben: "it would be much better if when you don't choose
AUTO to make selections available for each individual instrument". The list shows eight lines at a time and scrolls,
with a small mark at its right end when there are more above or below.)

PLAY or OCT+ changes a line, OCT- goes back. Switched to MUTABLE, the next note is the first through it. Switched back to
ARCAVE, the next note is ARCAVE's, and the notes still sounding ring out through Mutable as they began. (Handing them to
their own wave in the middle clicked: a jump of 10,000 where the music around it jumped 4,000 at most.)

The two lines are saved with the room's other settings, in bits 4 to 7 of the byte that holds them (`m[10]`). 0.32 reads
neither, so a save goes both ways between 0.32 and this branch. A room saved before
2026-12-15 is switched to MUTABLE once, as it is first loaded; after that the room always starts on what was saved. A voice saved
on this branch earlier comes back as the voice that now has its number. (For one day, while there were fifteen voices,
a fourth bit sat in bit 7 of `m[3]`; it is no longer read or written.)

## Hearing it

- **Film:** `docs/mutable/film/mutable.mp4`, the room playing by itself through ARCAVE, AUTO, RINGS, ELEMENTS and
  HARMONIC, the caption on top. It was made before Ben's picks and before RINGS and ELEMENTS went, so it is out of date
  (`docs/mutable/film/film.sh` makes it again).
- **In the browser:** `tools/make_site.py mutable build/fm-arcave.fwsc build/site-mutable` after `web/emu/build.sh
  mutable` and `tools/mm_build.py` (without that, the MACHINES page offers only the firmware's own instruments, and
  THE SPRING, THE DRUM MILL, THE CASCADE and MOTH LANTERN cannot be loaded). The launch entry `fm-arcave-mutable` serves
  it on port 8907.
- **On the FM-1:** `build/fm-arcave.fwsc` from `./build.sh`, through the site's INSTALL page. Its identity is the
  normal one (FM-1_960): it installs over FM-ARCAVE as an update does. The save is the same format, and 0.32 reads
  it again afterwards. Load the new versions of THE SPRING (2), THE CASCADE (3) and MOTH LANTERN (3) from the MACHINES
  page to hear their softer sounds.

## What changes and what stays

Only the oscillator changes. Each note keeps FM-ARCAVE's envelope, filter, pan, echo, reverb, EFFECT, movement (vibrato,
tremolo, filter sway) and TONE as it moves. In the voice loop, the Mutable slot gives the raw sample where the ARCAVE
wave would have, and everything after it is the same code.

Only the room's instruments go through it: the notes of every instrument in the room, played or from a loop, and
anything else the room plays as an instrument. The game's sounds, the jukebox, the Hat and MUSIC ROOM LIVE in the cave
keep ARCAVE's sound. Leaving the room, its Mutable notes ring out. The engine's memory stays taken until POTION CHOIR's
lesson asks for it back, and the lesson takes it before it draws there.

### AUTO: each instrument its own voice

Ben listened and each instrument sounded best through a different engine. AUTO gives them those:

| Instrument | Voice |
|---|---|
| THE ROOTS | ANALOG, and one ENV LENGTH longer (below) |
| THE GEODE | FORMANT |
| MUSHROOM RACK | HARMONIC |
| CRYSTAL SEAM | ANALOG |
| THE DRUM MILL | SWARM, and its middle LENGTH the longest (below) |
| THE CASCADE | AERO, with the slow swell |
| THE SPRING | SILK |
| MOTH LANTERN | BREATH, with the slow swell |

The four built-in ones were Ben's picks of 2026-12-13, the four loaded ones his of 2026-12-14. A loaded instrument is
known by its number (`sy_mv_for` in `ac_synth.h`), whichever place it is in.

Drums stay drums: short noises and falling sines still go to Plaits' SNARE, HAT and KICK, as in the table below.

An instrument loaded later that is none of these gets a voice for each note by its wave:

| FM-ARCAVE wave | Mutable voice |
|---|---|
| SINE, FM, RING | HARMONIC (Plaits' additive organ) |
| TRI, SQUARE, SAW, SYNC, PD, FOLD, SUB | ANALOG (Plaits' virtual analogue: two oscillators a few cents apart) |
| STRING | SILK |
| PIPE | AERO |
| VOICE | FORMANT (Plaits' grain formants, TONE the vowel) |
| SWARM | SWARM (Plaits' eight drifting saws) |
| short NOISE (under 600 ms) | SNARE (Plaits' analogue snare), or HAT when it is filtered high |
| short HAT, METAL, NES, CRACK | HAT (Plaits' hi-hat) |
| short SINE that falls fast | KICK (Plaits' analogue bass drum) |
| long NOISE, wind, sea | stays ARCAVE |

### Longer notes for ROOTS and THE DRUM MILL

ROOTS through MUTABLE plays its notes as long as one more step of ENV LENGTH would (Ben: the default envelope length
should be a bit longer). At the default LENGTH (4, the hit as it is) a note lasts 1.4 times as long; at 8 there is no
step further.

THE DRUM MILL through MUTABLE (Ben: "its default envelope length should be the current max") plays its middle LENGTH as
long as the longest one did before, 1.1 s, and the steps above it go on to 1.5, 2, 2.7 and 3.6 s.

In both, the ENV screen shows the same number as before, and through ARCAVE nothing changes. This holds with any
voice, not only AUTO.

### The slow swell (CASCADE and MOTH LANTERN)

Ben asked for "a default long slow swell inside each sound stream, for example a slowly undulating filter". Every note
of THE CASCADE and MOTH LANTERN through MUTABLE swells slowly: once every 8 seconds its tone opens and closes (TONE from
0.45 to 1 of its own) and its level rises and falls a little (about 1.3 dB either way). The swell runs on the room's
clock, so a note that begins mid-swell joins it where it is. Each place is at its own point of it, and the notes of a
chord a little apart, so the room breathes rather than pumps.

### Held notes are bowed or blown

A held note (a pad, an ooze held down, THE SEAM's song) has no end that the engine knows of. The kept voices all sustain
by themselves, so a held note holds as long as it is held. A held note is never a drum.

## The loaded instruments' own changes (2026-12-14)

These are in the instruments' files, so they hold through ARCAVE too. Each has a new version for the MACHINES page.

- **THE CASCADE, version 3.** Its streams' sustain and release are shorter (Ben: "It's sustain and/or release also feel
  a bit too long"). The drips are softer: an octave lower than they were (never above G5), breathed in over 30 ms,
  a darker tone, settling a little into their note instead of sliding up into it, longer and less loud.
- **MOTH LANTERN, version 3.** The release is 3/5 of what it was, and the sustains a little lower.
- **THE SPRING, version 2.** The pebbles are less sharp by default: an octave lower, a softer start (6 ms), a slower and
  smaller fall into their note, a little longer and quieter.
  Their tick comes only from QUALITY 5 up, and softer.

## No preview note while it plays

Turning ENV's knobs, or a hand knob, used to strike a note so the change could be heard. While the instrument is playing
(its `run` on) it no longer does: the music already says what the knob did (Ben: "When an instrument is playing,
turning parameters should not trigger a preview note"). Stopped, the knobs strike a note as before.

## How loud

Each voice is as loud as the ARCAVE wave it replaces. Two tables, measured and written by the tests, do this. They are
in `firmware/mutable/mv_level.h`:

- `MV_LEVEL`: each voice on each wave, in quarter dB, for a held note at A3. `MV_TILT` adds how that difference leans
  with pitch: one slope below A3 and one above, for the voice and for the wave.
- `MV_LEVEL_T` and `MV_TILT_T` do the same for a note of 1 s that is not held.

The drums have one level each beside FM-ARCAVE's noises (`DRUM` in `mv.cpp`), and no table rows.

FORMANT has one more correction above A5, in `level_of`. Its formants stay where a voice's are, so a note climbing
past them loses 6 dB an octave. From A5 up FORMANT is given those 6 dB an octave back.

The tables come from `tests/mutable_waves.py`. Every pitched wave is played at A3, A5 and A1 through ARCAVE and through
every voice. `--write` adds the differences to the level rows, `--write-tilt` adds them to the slopes, and `--timed`
writes the second pair. Run them again after any change to what a voice is given. Then run the check with neither,
and if a voice's middle is off, `--write` once more: `--write` takes the middle of the three octaves, so a voice whose
A3 is not between its A1 and A5 is left off at A3, and `--write-tilt` then carries that to the others (SILK's struck
notes: its two side sines beat slowly and dip at A3).

When the unused engines went out, their rows went with them; the kept rows are unchanged. On the room's four
instruments every voice's middle is within 0.6 dB of ARCAVE (`tests/mutable_level.py`, 2026-12-14).

The voices' character is kept. HARMONIC and ANALOG are shaped like the wave they stand in for: the note's own sine is
the strongest. FORMANT and the soft voices sound like themselves. The swell's level change is on top of the matched
level, and averages out.

Peaks above 36,000 (of 60,000) are rounded off by a soft knee, not cut. Every slot also has a DC blocker and a guard
against a NaN.

## The FM-1's time

FM-ARCAVE makes its sound 32 samples at a time. Ben's FM-1 shows S% (the first core's share of the sound's time) mostly
under 50 to 60 % with everything playing, but spiking as high as 150 %. Mutable Dreams measured its engines on the same
chip: a Plaits note costs about 8 % (ANALOG, KICK, HAT), 13 % (SNARE) or 17 to 18 % (HARMONIC) of its budget. Its soft
voices are a few sines each and cost far less.

The MUTABLE notes are now made on the FM-1's second core, one block ahead ([SECOND-CORE.md](SECOND-CORE.md)), and
ABOUT shows its share of the time after S: C now/most%, or C OFF and why. If the second core is off, the first makes
them as before. Either way three rules keep the sound from breaking up:

- At most 24 notes go through Mutable at once while the second core runs (`SY_MV_CAP2`), 16 without it (`SY_MV_CAP`).
  One more takes the slot of the quietest one, which fades out in a few ms. Held notes are taken last.
- When the first core's recent share is over 85 % (`SY_MV_BUSY`), a new note takes over the quietest Mutable note in
  the same way instead of adding one.
- When the last block used more than 90 % (`SY_MV_SHED`), the quietest Mutable note goes back to its own ARCAVE wave.
  It moves one note per block, and the note does not stop.

The emulator has no such limit, and no second core: there the notes are made at the block's end, with the same sound.

### 2026-12-14, round 2

Ben's FM-1 read S 89/144%, C 5/151% with a busy DRUM MILL and THE SPRING ("as soon as they're all playing at the same
time it falls apart"). Since then ([SECOND-CORE.md](SECOND-CORE.md), round 2): two in three of the voices in their own
waves are made on the second core too; at most two MUTABLE notes begin in one block (`SY_C1_STARTS`), the rest a block
or two later; over 80 % of a block the quietest tail fades out over about 20 ms (`sy_budget`; two over 95 %); and the
settings' new first line, DEV, shows S, C and the first core's time in parts, with S and C also in an instrument's top
bar in place of its name. Program 560,140 B, RAM 97,924 of 98,304 B (380 B free) after it.

### 2026-12-14, round 3

After Ben's DEV readings and DRUM MILL photos ([SECOND-CORE.md](SECOND-CORE.md), round 3): the second core's share of
the own-wave voices moves block by block toward whichever core finished first; THE DRUM MILL has at most six notes at
once (a seventh fades its quietest over about 20 ms); and DEV has a LOG of the 12 busiest moments (S over 90 %), each
with every place's instrument and settings, to be read from photos. Program 563,152 B, RAM 300 B free, pool 348 B free.

### 2026-12-14, round 4

Ben's first LOG: the busiest moments were THE DRUM MILL alone, every note MUTABLE, the first core waiting 55-90 % of its
time for the second. Now both cores make MUTABLE notes (a share that moves block by block), and the Mill's limit of 6
counts its fading notes too ([SECOND-CORE.md](SECOND-CORE.md), round 4).

### 2026-12-14, round 5

Ben's second LOG: the Mill's session down to one busy moment; THE ROOTS, GEODE, RACK and SEAM at S 91-105 % with the
second core at 65-78 %. Now the second core shares the MUTABLE notes' envelopes and mixing too, not only the engine's
work, and the Mill's limit no longer leaks in a burst of starts ([SECOND-CORE.md](SECOND-CORE.md), round 5).

### 2026-12-14, round 6

Ben's third LOG: both cores full with THE GEODE or THE RACK at 10 to 13 notes. FORMANT and SWARM no longer make an
output FM-ARCAVE never used, and HARMONIC skips its upper 12 partials while they are silent: a third to a half less work
for those engines, the sound the same ([SECOND-CORE.md](SECOND-CORE.md), round 6).

## Memory

- Program: 556,828 B of the 581,564 there is room for, so 24,736 B are free (2026-12-14, with the second core). The
  engines no instrument uses (Plaits' FM, MODAL and ANALOG VCF, and the soft FELT, VELVET KEYS, REED, MELLOW and VOWEL)
  freed about 6 KB more than the second core's code took.
- RAM: 97,556 B of 98,304 (748 B free). The second core's stack is 2 KB of it.
- The engines' working memory (one slot per sounding note, about 1 KB each) is the buffer POTION CHOIR's lesson draws in
  (`pl_shot`, 18,804 B, `sy_mv_mem`). That lesson cannot run while the room is open, and it takes the buffer back
  (`sy_mv_off`) before it draws. 24 slots are laid out (`MV_SLOTS_MAX`), and after them the second core's lists and
  blocks.

## Tests

| Test | What it checks |
|---|---|
| `tests/mutable_test.sh` | All of the below, in the suite's room area. |
| `tests/mutable_waves.py` | Every pitched wave held and struck at three octaves, through every voice: the middle within 3 dB of ARCAVE, no note further than 12 dB, none silent. HARMONIC and ANALOG keep the note's pitch. |
| `tests/mutable_level.py` | Every voice of the four instruments through AUTO and every forced voice: their middle within 2 dB of ARCAVE, each voice heard in four voices or more within 3 dB, no voice further than 12 dB, none silent, nothing clipped, no offset from zero. |
| `MVSHED=1` run | The guard: with the time forced short, Mutable notes go back to their own wave and the sound goes on. |
| `C1LATE=1` run | Each second-core job held until it is taken back, as on the FM-1: the same recording byte for byte. |
| `tests/roomhat_test.sh` | The settings menu has its eight lines. |

With SOUND ENGINE on ARCAVE, the room's sound is what it is on main, except where this round changed the room for both
engines: no preview note while an instrument plays, and the loaded instruments' new versions.

`MUT=n` (1 AUTO, 2 to 8 CHOOSE with all four instruments on voice n - 1: HARMONIC to BREATH) runs any host test with
SOUND ENGINE on MUTABLE.

### 2026-12-14, the DEV page out, a voice for each instrument

Ben, after round 6: "Everything worked super well and it can be pushed to main. I don't need the DEV part in there
anymore and the Instrument's names can be added back to the top bar." The DEV page, its LOG, the top bar's S and C and
the measures only they read are gone (program 559,440 B, 4,304 B less; RAM 444 B free, pool 960 B free). ABOUT's last
page has S, F, M and D again, as in 0.32. MUTABLE VOICE is AUTO or CHOOSE, with a voice for each instrument (above).
Each one's choice is kept in the spare bits of its mixer strip's SOLO byte (bits 1-3; 0, its own, in every save before;
firmware before reads bit 0 alone). A place that gets another instrument starts on that one's own voice.

## Choices I made

All of these are mine unless marked Ben's. Ben can change any of them.

- **Next to ARCAVE, not in place of it.** It fits, and a switch is the only way to hear the two one after the other.
  The saved setting still starts on ARCAVE; MUTABLE is one press away.
- **Only the oscillator.** Keeping FM-ARCAVE's envelope, filter and effects means every instrument still plays and
  moves as it was made to.
- **Only the room's instruments.** The game's sounds keep their own sound.
- **Which voices stay** (Ben's rule: the ones the instruments use). Kept with them are HARMONIC, ANALOG, FORMANT, SWARM,
  SILK, AERO and BREATH, and the three drums the drum sounds need.
- **The by-wave table** for an instrument loaded later: each wave goes to the nearest kept voice.
- **The swell's numbers:** 8 s a turn, the tone and a little level, each place and chord note at its own point.
- **THE DRUM MILL's longer steps** (1.5 to 3.6 s) above its new middle, so there is still somewhere to go.
- **The instruments' new sounds:** how much shorter the tails, how soft the drips and pebbles. Ben asked for softer and
  shorter; the amounts are mine.
- **No preview note while the instrument plays**, for every knob that struck one, in both engines.
- **The soft voices' settings.** Mutable Dreams gives each a TONE, HARMONICS and SHAPE knob. Here TONE follows the
  wave's TONE where it has one (kept between 0.15 and 0.75), and otherwise each voice gets a soft setting of mine
  (`SOFT` in `mv.cpp`). What reads Mutable Dreams' own envelope and its BREATHE is left out.
- **Matched loudness**, so a switch compares sound and not volume.

## Not done

- Played on an FM-1, with the second core. The CPU numbers are Mutable Dreams', not measured here.
  `docs/JAMESOS-PLAITS.md` compares them with official Plaits and JamesOS's faster Plaits.
- Ben's ear on the swell and the new instrument versions.
- A new film.

## Source and licences

The engines are Émilie Gillet's (Mutable Instruments) code, MIT licence, as Mutable Dreams by Kid Bunka keeps it for
the FM-1 (https://github.com/kidbee85-beep/mutable-dreams, commit 8729227, 2026-12-10). Mutable Dreams' changes are
MIT (`firmware/mutable/LICENSE-MIT-MutableDreams.txt`), and Mutable Dreams is also given out under GPL-3.0, which is
FM-ARCAVE's licence. Its `compat/fastmath.h` and its FM-1 second-core code (`firmware/hal/fm1_cpu1*`) are MPL-2.0.
Every file keeps its own notice. FM-ARCAVE's own parts (`mv.h`, `mv.cpp`, `mv_unity.cpp`, `mv_level.h`, the tests) are
GPL-3.0.

SILK, AERO and BREATH are Mutable Dreams' own (`app/dsp/dreams.cpp`, MIT or GPL-3.0), written again in `mv.cpp`'s
`soft_render` as it renders them.

What I changed in the vendored files (each line marked `FM-ARCAVE:`):

- `compat/algorithm`: `std::copy` added.
- `fm1_cpu1.h`: its fallback on, its timeout and stack set, the flash-quiet hook added (each change marked).

The Rings and Elements sources, and the Plaits engines no instrument uses, were taken out with their engines (in the
history before 2026-12-14's second commit).

## ROOTS and the others (2026-12-16, 0.32-notes-3 and -4)

Ben's LOG had ROOTS on 18 to 20 of the notes at S 90 to 93 %, the other instruments cut short. What gives way for whom now:

- **Every slot taken:** the new note takes one from the place with the most sounding, the new one counted (`sy_most`), so
  a busy instrument takes from itself.
- **Out of time (S over 88 %, two at a time over 96.5 %; 80 and 95 until then):** `sy_budget` fades the quietest tail of the
  place with the most. It took the quietest of all until then. With `LOADSIM=1` (the host taking S as 25 % and 2.3 % a
  voice) and ROOTS on CHIMES it faded about 90 of CRYSTAL SEAM's 175 notes in 5 s; since, none or one.
- **A knock of ROOTS' costs fewer notes** through MUTABLE (`rm_roots`, `sy_eng`): POD 2 (3 or 4), NUT 1 (2), BELL 1, hit hard
  2 (3), GOURD 1 (2), HUSK 2. ARCAVE's are as they were.
- **A POD has a note at every knock** (two thirds of one hit at middling strength was noise, about 1 % now), and the ready-made
  layouts' pods each their own step of the scale (all the root before).
- **Strong wind shakes the roots** (past 4 of 8; from 2 in -4, where one slab of ROOTS filled THE LAUNCHER's memory), neighbours against each other, a beat long, so they part and meet.

- **The same note struck again** (0.32-notes-5, `sy_again`): what it still rings from before fades over 20 ms as the new one
  begins (same place, wave, note and pan; not when it is a good deal louder). In the CHIMES storm the slots taken from a
  sounding note went from some 320 to some 60 in 5 s, with the bells' rings nearly half as long.
- **CRYSTAL SEAM** (Ben: "over powering" once its notes were no longer cut): through MUTABLE a crystal takes 1 to 3 notes (2 to 5),
  rings a little shorter and is 2.5 dB softer; some 30 % fewer notes.
- **Held notes** (Ben's stuck one, MUSHROOM RACK): PODS turned down with a pod on a STICKY cap left its note held to the
  20 s guard. Stopping an instrument, or changing its parts, lets go of all it holds (`ri_let_all`); a let-go that finds
  the synth's queue full is asked again (it was dropped).
- **More than 24?** Not now: S 91 to 93 % and the second core 79 to 93 % with all 24 sounding, some 2.3 % a note, so two or
  three at the very most before the sound breaks; and a slot's memory is all in use.

`tests/latch_test.sh` holds these; `ROOTLAB="LAYOUT WIND GUST LENGTH STIFF MUTES STILL"` with `MVSTAT=1` and `HITLOG=1` measures.
