# THE MUTABLE ENGINE

A second sound for the music room's instruments, next to FM-ARCAVE's own. The notes go through Mutable Instruments'
Plaits, as Mutable Dreams runs it on the same FM-1, or through Mutable Dreams' own soft voices. Switch between the two
while the room plays to hear the same song one way and then the other.

Rings and Elements were here too until 2026-12-14. Ben was "ok with taking out RINGS and ELEMENTS" to hear the soft
sounds of Mutable Dreams and Plaits instead, with MOTH LANTERN and THE CASCADE in mind. The race back out of the
Arcave's upper door went the same day, to make room (Ben: "I think very few people play that").

Asked by Ben on 2026-12-13 ("in place of the existing sound engine, or next to it if there's space so I can hear them
one after another"). There was room, so it sits next to it. Built on branch `mutable/engine`. It has not been played on
an FM-1 yet.

## Where it is

MUSIC ROOM settings (GLO tap, MUSIC ROOM), the last two lines:

| Line | Values | What it does |
|---|---|---|
| SOUND ENGINE | ARCAVE, MUTABLE | ARCAVE: the game's own sound, as before. MUTABLE: the instruments' notes go through the Mutable engines. |
| MUTABLE VOICE | AUTO, then Plaits' HARMONIC, ANALOG, FM, MODAL, FORMANT, SWARM, ANALOG VCF, then Mutable Dreams' FELT, SILK, VELVET KEYS, REED, AERO, MELLOW, BREATH, VOWEL | AUTO gives each of the room's four instruments its own engine (below), and an instrument loaded into a place an engine for each note by its wave. The others send every note through that one voice. Drums stay drums. |

PLAY or OCT+ changes a line, OCT- goes back. Switched to MUTABLE, the next note is the first through it. Switched back to
ARCAVE, the next note is ARCAVE's, and the notes still sounding ring out through Mutable as they began. (Handing them to
their own wave in the middle clicked: a jump of 10,000 where the music around it jumped 4,000 at most.)

The two lines are saved with the room's other settings, in bits 4 to 7 of the byte that holds them (`m[10]`). The
voice's fourth bit (there are sixteen values now) is bit 7 of the STIR rate's byte (`m[3]`, whose rate needs only bits
0 and 1). 0.32 reads neither, so a save goes both ways between 0.32 and this branch. The room always starts on what was
saved. A voice saved on this branch before 2026-12-14 comes back as the voice now in its place (RINGS as FORMANT,
ELEMENTS as SWARM, FORMANT as ANALOG VCF).

## Hearing it

- **Film:** `docs/mutable/film/mutable.mp4`, the room playing by itself through ARCAVE, AUTO, RINGS, ELEMENTS and
  HARMONIC, the caption on top. It was made before Ben's picks and before RINGS and ELEMENTS went, so it is out of date
  (`docs/mutable/film/film.sh` makes it again).
- **In the browser:** `tools/make_site.py mutable build/fm-arcave.fwsc build/site-mutable` after `web/emu/build.sh
  mutable` and `tools/mm_build.py` (without that, the MACHINES page offers only the firmware's own instruments, and
  THE SPRING, THE DRUM MILL, THE CASCADE and MOTH LANTERN cannot be loaded). The launch entry `fm-arcave-mutable` serves it on port 8907.
- **On the FM-1:** `build/fm-arcave.fwsc` from `./build.sh`, through the site's INSTALL page. Its identity is the
  normal one (FM-1_960): it installs over FM-ARCAVE as an update does. The save is the same format, and 0.32 reads
  it again afterwards.

## What changes and what stays

Only the oscillator changes. Each note keeps FM-ARCAVE's envelope, filter, pan, echo, reverb, EFFECT, movement (vibrato,
tremolo, filter sway) and TONE as it moves. In the voice loop, the Mutable slot gives the raw sample where the ARCAVE
wave would have, and everything after it is the same code.

Only the room's instruments go through it: the notes of THE ROOTS, THE GEODE, THE RACK and THE SEAM, played or from a
loop, and anything else the room plays as an instrument. The game's sounds, the jukebox, the Hat and MUSIC ROOM LIVE
in the cave keep ARCAVE's sound. Leaving the room, its Mutable notes ring out. The engine's memory stays taken until
POTION CHOIR's lesson asks for it back, and the lesson takes it before it draws there.

### AUTO: Ben's engine for each instrument

Ben listened on 2026-12-13 and each of the four sounded best through a different engine. AUTO gives them those:

| Instrument | Engine |
|---|---|
| ROOTS | ANALOG, and one ENV LENGTH longer (below) |
| THE GEODE | FORMANT |
| MUSHROOM RACK | HARMONIC |
| CRYSTAL SEAM | ANALOG |

Drums stay drums: their short noises and falling sines still go to SNARE, HAT and KICK, as in the table below.

ROOTS through MUTABLE plays its notes as long as one more step of ENV LENGTH would (Ben: the default envelope length
should be a bit longer). At the default LENGTH (4, the hit as it is) a note lasts 1.4 times as long; at 8 there is no
step further. The ENV screen shows the same number as before, and through ARCAVE nothing changes. This holds with any
MUTABLE VOICE, not only AUTO.

### AUTO for a loaded instrument: which engine for which wave

An instrument loaded into a place (THE SPRING, THE DRUM MILL and the others) has notes of every kind, so AUTO picks an
engine for each note by its wave:

| FM-ARCAVE wave | Mutable engine |
|---|---|
| SINE | HARMONIC (Plaits' additive organ) |
| TRI, SQUARE, SAW, SYNC, PD, FOLD, SUB | ANALOG (Plaits' virtual analogue: two oscillators a few cents apart) |
| FM | FM (Plaits' two-operator FM, TONE the index) |
| RING | MODAL (Plaits' modal resonator: a struck bar or bell) |
| STRING | FELT (Mutable Dreams' tuned bar, softly struck; RINGS until 2026-12-14) |
| PIPE | AERO (Mutable Dreams' blown tube; ELEMENTS until 2026-12-14) |
| VOICE | FORMANT (Plaits' grain formants, TONE the vowel) |
| SWARM | SWARM (Plaits' eight drifting saws) |
| short NOISE (under 600 ms) | SNARE (Plaits' analogue snare), or HAT when it is filtered high |
| short HAT, METAL, NES, CRACK | HAT (Plaits' hi-hat) |
| short SINE that falls fast | KICK (Plaits' analogue bass drum) |
| long NOISE, wind, sea | stays ARCAVE |

### Held notes are bowed or blown

A held note (a pad, an ooze held down, THE SEAM's song) has no end that the engine knows of. The struck engines would
ring out and go quiet under a note that is still held. So for a held note:

- MODAL plays with no trigger. Plaits then excites it with its own noise and it sustains.

The soft voices sustain by themselves. FELT and VELVET KEYS strike as a note begins, held or not, and then hold their
body.

A held note is never a drum.

## How loud

Each engine is as loud as the ARCAVE wave it replaces. Two tables, measured and written by the tests, do this. They are
in `firmware/mutable/mv_level.h`:

- `MV_LEVEL`: each engine on each wave, in quarter dB, for a held note at A3. `MV_TILT` adds how that difference leans
  with pitch: one slope below A3 and one above, for the engine and for the wave.
- `MV_LEVEL_T` and `MV_TILT_T` do the same for a note of 1 s that is not held. The struck engines ring and lean with
  pitch differently when struck than when bowed.

The drums have one level each beside FM-ARCAVE's noises (`DRUM` in `mv.cpp`), and no table rows.

FORMANT has one more correction above A5, in `level_of`. Its formants stay where a voice's are, so a note climbing
past them loses 6 dB an octave. THE GEODE's sparkle (D7 to D8, in BREAK) was 10 dB quieter than through ARCAVE. From
A5 up FORMANT is given those 6 dB an octave back; measured on its own, from A5 to D8 it stays within 1 dB of its level at A3.

The tables come from `tests/mutable_waves.py`. Every pitched wave is played at A3, A5 and A1 through ARCAVE and through
every engine. `--write` adds the differences to the level rows, `--write-tilt` adds them to the slopes, and `--timed`
writes the second pair. Run them again after any change to what an engine is given. Then run the check with neither,
and if a voice's middle is off, `--write` once more: `--write` takes the middle of the three octaves, so a voice whose
A3 is not between its A1 and A5 is left off at A3, and `--write-tilt` then carries that to the others (SILK's struck
notes, 2026-12-14: its two side sines beat slowly and dip at A3).

The engines' character is kept. HARMONIC, ANALOG and FM are shaped like the wave they stand in for: the note's own sine
is the strongest, and the FM index is the same as ARCAVE's at the same TONE. MODAL, FORMANT, ANALOG VCF and the soft
voices sound like themselves.

Peaks above 36,000 (of 60,000) are rounded off by a soft knee, not cut. Every slot also has a DC blocker and a guard
against a NaN.

## The FM-1's time

FM-ARCAVE renders 32 samples at a time. The room already uses 70 to 85 % of each block on Ben's FM-1 (the S% on ABOUT).
Mutable Dreams measured its engines on the same chip. In its own budget a note costs about 8 % (ANALOG, KICK, HAT),
13 % (SNARE) or 17 to 18 % (HARMONIC, FM). Its soft voices are a few sines each and cost far less. So the engine cannot
take every note, and three rules keep the sound from breaking up:

- At most 12 notes go through Mutable at once (`SY_MV_CAP`; 8 until 2026-12-14, when the slots halved in size). A
  thirteenth takes the slot of the quietest one, which fades out in a few ms. Held notes are taken last.
- When the last block used more than 85 % (`SY_MV_BUSY`), a new note takes over the quietest Mutable note in the same
  way instead of adding one.
- When the last block used more than 90 % (`SY_MV_SHED`), the quietest Mutable note goes back to its own ARCAVE wave.
  It moves one note per block, and the note does not stop.

So on the FM-1, MUTABLE is as many Mutable notes as the time allows, and the rest stay ARCAVE. The emulator has no such
limit. How many notes the FM-1 can carry is not measured yet: read the S% on ABOUT with SOUND ENGINE on MUTABLE.

## Memory

- Program: 563,144 B of the 581,564 there is room for, so 18,420 B are free (2026-12-14). Taking out the race back
  freed 13,224 B; RINGS and ELEMENTS out and ANALOG VCF and the eight soft voices in freed another 5,184 B. (Before,
  with Rings and Elements, the engines and their tables took 43,844 B and left 12 B.) The level tables have rows only
  for the fifteen voices that stand in for a wave, not for the drums.
- RAM: about 670 B more.
- The engines' working memory (one slot per sounding note, about 0.9 KB each since RINGS and ELEMENTS went; 1.75 KB
  before) is the buffer POTION CHOIR's lesson draws in (`pl_shot`, 18,804 B, `sy_mv_mem`). That lesson cannot run
  while the room is open, and it takes the buffer back (`sy_mv_off`) before it draws. 20 slots would fit; 12 are laid
  out (`MV_SLOTS_MAX`) and all 12 are used.

## Tests

| Test | What it checks |
|---|---|
| `tests/mutable_test.sh` | All of the below, in the suite's room area. |
| `tests/mutable_waves.py` | Every pitched wave held and struck at three octaves, through every engine: the middle within 3 dB of ARCAVE, no note further than 12 dB, none silent. HARMONIC, ANALOG and FM keep the note's pitch: the note's own sine no further below the strongest than ARCAVE's is, plus 10 dB. |
| `tests/mutable_level.py` | Every voice of the four instruments through AUTO and every forced engine: their middle within 2 dB of ARCAVE, each engine heard in four voices or more within 3 dB, no voice further than 12 dB, none silent, nothing clipped, no offset from zero. |
| `MVSHED=1` run | The guard: with the time forced short, Mutable notes go back to their own wave and the sound goes on. |
| `tests/roomhat_test.sh` | The settings menu has its eight lines. |

With SOUND ENGINE on ARCAVE, the room's sound is byte for byte what it is on main: 168 of the room suite's 169
recordings are identical. The one that is not is `roomsettings`, because its script presses PLAY on every line and now
reaches SOUND ENGINE.

`MUT=n` (1 AUTO, 2 to 16 a forced voice: n - 1 is its number in MUTABLE VOICE) runs any host test with SOUND ENGINE
on MUTABLE.

## Choices I made

All of these are mine; none was asked for. Ben can change any of them.

- **Next to ARCAVE, not in place of it.** It fits, and a switch is the only way to hear the two one after the other.
- **Only the oscillator.** Keeping FM-ARCAVE's envelope, filter and effects means every instrument still plays and
  moves as it was made to. The difference heard is the engines' own.
- **Only the room's instruments.** The game's sounds keep their own sound.
- **The settings lines at the end**, so every earlier line stays where it was.
- **AUTO's mapping for a loaded instrument** (the wave table above): each wave goes to the engine nearest its kind.
  The four built-in instruments' engines are Ben's.
- **ROOTS' longer notes in MUTABLE only**, as one ENV LENGTH step, leaving the ENV number as it was. ARCAVE's ROOTS
  stays as it is on main.
- **Held notes bowed or blown**, never struck.
- **Matched loudness**, so a switch compares sound and not volume.
- **The guard and the cap of 12**, so a busy room never breaks up. It cuts the quietest Mutable notes short, or plays
  them as ARCAVE, instead.
- **SWARM is a forced voice now.** With RINGS and ELEMENTS gone there was room in the list. Before, it was only for
  the SWARM wave.
- **The soft voices' settings.** Mutable Dreams gives each a TONE, HARMONICS and SHAPE knob. Here TONE follows the
  wave's TONE where it has one (kept between 0.15 and 0.75), and otherwise each voice gets a soft setting of mine
  (`SOFT` in `mv.cpp`). What reads Mutable Dreams' own envelope and its BREATHE is left out.
- **ANALOG VCF set soft:** a saw with a little of its octave below, through a four-pole low-pass an octave over the
  note, with no resonance. TONE opens it.
- **Which soft voices.** All eight of Mutable Dreams' that need no tables (FELT, SILK, VELVET KEYS, REED, AERO, MELLOW,
  BREATH, VOWEL) and Plaits' ANALOG VCF. Left out: SATIN and SPECTRAL (8 KB tables each), CHOIR (a chord for every
  note), CEDAR and BOWED (delay lines), and Plaits' STRING MACHINE (4 KB a note), WAVETABLE and WAVE TERRAIN (large
  tables).

## Not done

- Played on an FM-1. The CPU numbers are Mutable Dreams', not measured here. `docs/JAMESOS-PLAITS.md` compares them
  with official Plaits and JamesOS's faster Plaits as measured on an FM-1, and says what that means here.
- Ben's ear. The levels are matched by measurement. Whether he likes the sound is the point of the branch.
- Plaits' other engines (wavetable, chords, speech, noise, particles, string, the other 2.0 engines). Mutable Dreams
  has them. Each would need its slot size and level row.
- Per-instrument AUTO picks for MOTH LANTERN and THE CASCADE. They wait for Ben to hear the soft voices with them
  (MUTABLE VOICE set to each in turn).
- The second core (`docs/SECOND-CORE.md`).

## Source and licences

The engines are Émilie Gillet's (Mutable Instruments) code, MIT licence, as Mutable Dreams by Kid Bunka keeps it for
the FM-1 (https://github.com/kidbee85-beep/mutable-dreams, commit 8729227, 2026-12-10). Mutable Dreams' changes are
MIT (`firmware/mutable/LICENSE-MIT-MutableDreams.txt`), and Mutable Dreams is also given out under GPL-3.0, which is
FM-ARCAVE's licence. Its `compat/fastmath.h` is MPL-2.0. Every file keeps its own
notice. FM-ARCAVE's own parts (`mv.h`, `mv.cpp`, `mv_unity.cpp`, `mv_level.h`, the tests) are GPL-3.0.

The soft voices (FELT to VOWEL) are Mutable Dreams' own (`app/dsp/dreams.cpp`, MIT or GPL-3.0), written again in
`mv.cpp`'s `soft_render` as it renders them. ANALOG VCF is Plaits 1.2's `engine2/virtual_analog_vcf_engine.cc` as
Mutable Dreams keeps it.

What I changed in the vendored files (each line marked `FM-ARCAVE:`):

- `compat/algorithm`: `std::copy` added.

The Rings and Elements sources were taken out of `third_party/` with their engines (in the history before
2026-12-14).
