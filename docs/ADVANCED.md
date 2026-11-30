# ADVANCED recording at the jukebox: the specification (F8)

Specification only. Nothing here is built, and no firmware file was changed. Written 2026-11-29 against `main` at
b8e2a68.

Ben, 2026-11-29: "Currently the jukebox has a very simple music recording system, which I think is good, but I'd like
to add an advanced user system [...] full deep groovebox level controls in a way comparable to Jiant, but in the style
of Mystic Arcave. Not as big as Jiant in regards to length things can be, for example max 16 bars and then integrating
new post processing audio effects. [...] It's more of an easter egg." Musically versed people should "make sound pieces
they would want to share". And later the same day: "when you return to record a song new at the JUKEBOX you are first
presented the option if you want to enter into normal or advanced song recording mode."

**Whose choices these are.** Ben's: the wish above, a traditional groovebox, 16 bars at most, post-processing effects,
the simple recording stays the default, the choice is made at the jukebox when a song is recorded anew (no setting),
and that the four knob effects keep a level. **Everything else on this page is my proposal** (the session that wrote
it): the tracks, the screens, every name, the format, the limits, the stages. Each is easy to overrule before a build. Decided since:
Ben said yes on 2026-11-29 to keeping an advanced song in YOUR SONG's slot at 1,904 bytes, to KNOB 4 becoming the
EFFECT's level before the release (F6), and to all of stage 0 going in before the release. On 2026-11-30 he set the
shape: "4 normal sound engine tracks and a deep editable kit system where you can tune and set your kit sounds",
Euclidean patterns "similar to how JIANT FM implements it", and "presets of rhythms and patterns based on a handful
of music traditions". How each of those three works below is again my proposal.

The mock screens are in `docs/advanced/`, drawn by `docs/advanced/mock.py` with a stand-in font. They show layout and
words, not the game's pixels.

## The short version

1. At the jukebox, `▶: RE-RECORD SONG` first shows two cards: **NORMAL** (the dish as it is) and **ADVANCED**. A
   player's first song, at the end of the mending, never sees the cards.
2. ADVANCED is the same dish with five rings on it: four tracks, each a SOUND, and a KIT of eight hits that can each
   be tuned and shaped; step editing and live recording; Euclidean rhythms and rhythms from six traditions; patterns
   of a bar chained up to 16 bars, a level, pan and three sends a track, and two effects in a row after the mix.
3. An advanced song is kept in the rock's **YOUR SONG** slot, in at most 1,904 bytes, in a new event layout. That it is
   advanced is written in the song itself. Nothing about it is in the settings or the game's save.
4. A song that small is also a file and a link, so it can be shared without the account.
5. **Before the first public release**, four small things have to be settled even though the build comes later
   ([the list](#decisions-that-must-be-fixed-before-the-first-public-release)). They cost about half a day of an Opus
   session. Today's code already keeps an unknown song safe; it plays it as silence.
6. Budgets, measured: the image has 48,268 B free and RAM 9,820 B. The build is estimated at 32 to 36 KB of image and
   3.7 KB of RAM. After the music room's rework (O28) that is between 2 KB to spare and 6 KB short; the stages are
   ordered so the question is met with measured numbers ([budgets](#5-budgets)).
7. ~~Recommendation: do stage 0 before the release, the rest after it as an update.~~ **Decided (Ben, 2026-11-30):
   stage 1 and as many of the later stages as can be built go into v0.30**, with everything else being built for it
   ("Start stage 1 after the commit and if possible get through all the stages so this advanced jukebox feature can
   go live in the v0.30 version"). The eight stages stay in their order; stage 1 alone already gives four tracks and
   a kit over 16 bars recorded by playing.

## What "comparable to JIANT" means

A correction to the brief first: JIANT FM is not what an FM-1 ships with. Its README calls it "a free, alternative
firmware for the M-VAVE FM-1". The manual read for this page is JIANT FM V10.7.6,
`~/Documents/Claude Test Project/umbra-v1076/docs/MANUAL.md`.

| What makes JIANT deep | Here | Why |
|---|---|---|
| 6 tracks (4 awake at first), any engine on any track; a synthesized kit of 8 sounds, each editable | **4 tracks, any SOUND on any, and one KIT of 8 hits, each tuned and shaped** (Ben, 2026-11-30) | five rings fit the dish, and 20 voices carry them |
| EUCLID: HITS, STEPS, ROTATE, VARY written live, a ring a lane, MODES that add accents, ghosts, ratchets; reversible | **yes, the same four knobs and the same picture** (Ben: "similar to how JIANT FM implements it") | |
| nine kit presets, genre patterns | **kits, and rhythms from six music traditions** (Ben) | |
| Step entry and live recording with quantise, click, count-in | **yes** | the core of it |
| A step carries velocity, length, micro timing, chance, ratchets | **yes**, all five | cheap in the format, and what versed players look for |
| Parameter locks: hold a step, turn a knob | **yes, for TONE**, without the hold: KNOB 1-4 always act on the note in hand | our keys are a piano, not step keys |
| Up to 4 notes on a step | **yes** | chords |
| Per-track sends, pan, drive; delay, reverb, master effects in a chain | **yes**: the engine has all of it since the sound round | "post processing" in Ben's words |
| Mute, solo, copy, clear, one-level undo | **yes** | |
| Swing, song key and scale | **yes** | |
| Patterns chained into a song | **yes, small**: a bar is a pattern, a song is up to 16 bars | Ben's 16-bar limit |
| 12 engines edited in depth (6-operator FM, envelopes, LFOs, a modulation matrix) | **no**: twelve SOUNDs and a KIT, each shaped by TONE, MOVE, ATTACK, RELEASE | the cave's sounds are made things, not patches. It also keeps the format small |
| Patterns of up to 64 steps with a length and speed of their own per track | **no**: every pattern is one bar of 4/4 | one clock the whole cave shares (the link, the room) |
| Step actions and conditions (ARP, playheads, MUTATE, 1ST, FILL, N:M) | **no**, only chance | a second sequencer inside the first. Could follow later as new bits |
| 6 projects of 4 sections, scenes, a clip launcher, a punch-in effects lane | **no**: one song | YOUR SONG is one slot |
| A web editor, SysEx, DX7 banks | **no**: the SAVES page shares the song as a file or a link | |

The taste rule (a known mechanism in a new skin "isn't creative enough") is set aside for the mechanism here, since a
traditional groovebox is what is asked for. It applies to how it looks and reads: the tracks are rings on the dish
Rock already stirs, the effects are chambers the song passes through, the load is a crystal that changes colour.

## 1. The choice at the jukebox

| NORMAL in hand | ADVANCED in hand |
|---|---|
| ![the choice, NORMAL](advanced/choice-normal.png) | ![the choice, ADVANCED](advanced/choice-advanced.png) |

- **When it shows.** After `▶: RE-RECORD SONG` in front of the mended jukebox (`T_NEWSONG`, `ac_cave.h`), before the
  dish. Not at the mending's first song: a first-time player goes straight to the dish as today and meets the cards
  only on coming back. So the simple recording stays the default without a setting.
- **The words.** Heading `RE-RECORD SONG`, under it `HOW DO YOU WANT TO RECORD?`. Cards `NORMAL` ("PLAY IT, KEEP IT /
  TWO BARS") and `ADVANCED` ("4 TRACKS AND A KIT / UP TO 16 BARS"). NORMAL and ADVANCED are Ben's two words. The advanced
  screen itself needs no other name; if one is wanted for the site or the Hat, my candidates are THE DEEP DISH and
  INSIDE THE JUKEBOX.
- **The look.** Two cards side by side in the cave's panel colour. NORMAL shows the dish with one ring of notes;
  ADVANCED shows it with five rings. The card in hand has the white rim.
- **Controls** (the knob rule, `docs/KNOBS.md`): SELECT or KNOB 1 between the cards; PRESETS the option of the card in
  hand (below); PLAY goes; HOME goes back to the cave. Touch: a tap on a card takes it in hand, a second tap goes.
- **Which card is in hand at first.** NORMAL, every time, until the player has kept an advanced song; after that, the
  kind of the song now kept. One bit says "an advanced song was kept at least once"; it is read from YOUR SONG itself
  when there is one, so it needs no save byte.
- **The first time the ADVANCED card is taken in hand**, one line under it explains, once: `FOR PLAYERS WHO KNOW
  THEIR WAY ROUND A SEQUENCER. YOUR SONG STAYS UNTIL YOU KEEP A NEW ONE.` After that only the second sentence shows.
- **ADVANCED's option (PRESETS):** `START: EMPTY` or `START: FROM YOUR SONG`. The second is offered only while a
  normal song is kept, and is the way a normal song is opened in the advanced recording (next section).

### What happens to the song that is there

| The kept song is | The player picks | What happens |
|---|---|---|
| none (only possible after ERASE EVERYTHING or a put-back without a song) | NORMAL | the dish, as today |
| normal | NORMAL | exactly today: the dish, the old take set aside (`ds_old`), back again if the player leaves without keeping |
| normal | ADVANCED, EMPTY | the advanced dish, empty. The normal song stays kept and stays the jukebox's first track until `KEEP` there, which asks `THERE IS A SONG THERE. REPLACE IT?` as today |
| normal | ADVANCED, FROM YOUR SONG | the advanced dish holding the take: its two bars become bars 1 and 2, one track for each SOUND the take's notes are in (the take keeps a SOUND a note; at most 4 tracks, further SOUNDs join the fourth; the KIT starts empty), the song's tempo, its ECHO, REVERB and DISTORTION as every track's sends and drive, its EFFECT in chamber 1 at its level, the keys' scale C MAJOR PENTA. Nothing is lost on the way in |
| advanced | ADVANCED | **opens that song** to go on working (the option reads `START: FROM YOUR SONG`, or `EMPTY` to begin again) |
| advanced | NORMAL | the dish, empty, as today. The advanced song stays kept until `KEEP`, which asks before replacing it. The other way round (an advanced song opened as a normal one) is not offered: four tracks, a kit and 16 bars do not fit two bars of one part, and cutting it silently is what the profile's rules forbid |

`EDIT: ADD A PART` on the normal dish stays as it is and works on normal songs only.

**Where "this song is advanced" is kept: in the song.** The song head's "where it was made" byte (offset 21) reads 3,
the jukebox's advanced recording, and its parts are in event layout 1 ([the format](#4-the-format)). No setting, no
byte of the game's save. A rock put back from a backup, played in the browser or carried to another FM-1 therefore
brings its song's kind with it. O27's `adv_on` and `jk.rsv[1..2]` are not used and can go (O27b).

**The take in the game's save** (`take_ev`, `jk_save_t`) stays what it is: the last normal recording. While an advanced
song is kept, the take is simply not what the jukebox plays. CRYSTAL ROAD's YOUR SONG card goes on using the take
(open point 4).

## 2. The model

### Tracks and voices

- **Four tracks and the KIT** (Ben, 2026-11-30), shown as five rings: the KIT's outermost, then tracks 1 to 4. Each
  track has one **SOUND**, any of the twelve the dish has today (GLASS, BELL, KEYS, PLUCK, TEAR, HOLLOW, CLANG, BUZZ,
  STRING, PIPE, CHOIR, SWARM).
- A new song starts with the CAVE KIT, track 1 HOLLOW, 2 PLUCK, 3 CHOIR, 4 GLASS.
- **Voices.** The engine has 22 (`SY_NV`). An advanced song may use **20**; two stay free for the keys played on top
  and the click. A track sounds at most **4 notes at once** (a fifth takes that track's own oldest), and so does the
  KIT. Across tracks the engine's rule stays: the quietest goes first, held notes last. STRING and PIPE share the 6
  delays that exist for the whole game, as today.
- **No chorus copies.** On the normal dish CHORUS plays every note three times. Here CHORUS is one of the effects, so
  a note is one voice. That is what makes four tracks and a kit fit in 20.

### The KIT

![THE KIT](advanced/kit.png)

Eight **hits** on the eight lowest white keys. Every hit is made from the engine's own voices and can be set and
tuned; nothing is a sample. A hit has:

| | what it is | engine today |
|---|---|---|
| MADE OF | SKIN (a sine whose pitch falls: kicks, toms, hand drums), WOOD (a knock: claves, rims, blocks), METAL (bells, cymbals), CLAY (a hollow ring: pots), SNAP (a burst of noise: snares, claps), HISS (hats, shakers), BITS (the old consoles' noise), CRACKLE | `W_SINE` with a sweep, `W_FM`, `W_METAL`, `W_RING`, `W_NOISE`, `W_HAT`, `W_NES`, `W_CRACK` |
| TUNE | its pitch: a note and cents above or below it (-50 to +50), so a kit can be tuned to the song or to itself | the voice's note; cents are new for a hit |
| FALL | how far the pitch drops as it sounds, and how fast | the voice's `sweep` |
| LENGTH | how long it rings | |
| TONE | the material's own colour (METAL: how clashing; WOOD: how hard the knock) | `sy_tone` |
| BREATH | a layer of noise under it, 0-8 (a second voice while above 0) | |
| LEVEL, PAN | | |
| STOPS | another hit it cuts off when it sounds (a closed hat stops the open one), or NOTHING | new, small |
| STAYS DRY | this hit keeps out of the KIT's ECHO and REVERB sends (a low hit usually should) | |

- **Kits.** Six ready kits in the firmware, each eight hits with their names: CAVE KIT (THUD, CRACK, CLAP, TICK, HISS,
  DRUM, KNOCK, BELL), SKIN AND CLAY, WOOD AND SKIN, BELLS AND SEEDS, MACHINE, SMALL STONES. PRESETS on the KIT's
  SOUND row loads one, asking first when the kit was changed. A kit that was changed says so (`CAVE KIT, CHANGED`).
- **The kit is kept in the song**, all eight hits' values, so a shared song sounds the same on any FM-1. There is no
  separate kit file.
- As a track the KIT has what the others have: LEVEL, PAN, the three sends, DRIVE, plays or muted.
- On THE STEPS with the KIT in hand the strip shows eight rows, a row a hit, and PRESETS moves a note from hit to hit.

### Euclidean rhythms

![EUCLID](advanced/euclid.png)

As JIANT's EUCLID page: four knobs write the bar in hand live, the picture is a ring for each lane with the hits as
beads and the needle going round, and it gives the old pattern back.

**Decided (Ben, 2026-11-30): the KIT's eight rings at once.** His words: "it's important for the KIT in the EUCLID
sequencing mode that each KIT's sound (kick, hat closed, hat opened, etc) has its own sequence-able ring. It's important
for me that you can see how the patterns of the KIT line up against one another." With the KIT in hand, each of its eight
hits is its own ring with its own HITS, STEPS, TURN and LOOSE (PRESETS picks the one the knobs turn), and all eight are
drawn at once, concentric, the first hit outermost, each starting at the top on step 1 and drawn against the bar's time
(stretched: its own steps round the bar; START AGAIN and LET IT RUN ON: the bar's steps with the cycle going round in
them), so the hits that fall together line up. A ring with no hits shows its steps faintly; the hit in hand has an outline
and its name boxed in the list of the eight names over the rings (in the hits' colours, outermost first). Built after
stage 5 (stage 4 drew only the rings that had hits, packed inward in turn).

| | the KIT | a track |
|---|---|---|
| KNOB 1 **HITS** | how many, for the hit in hand (PRESETS picks the hit). With PRESETS on `ALL HITS` it is **HOW FULL**, 1-8: a whole kit that plays (JIANT's DENSITY) | exactly that many notes |
| KNOB 2 **STEPS** | the cycle's steps, 2-32 | the same |
| KNOB 3 **TURN** | the hits turned round the cycle | the same |
| KNOB 4 **LOOSE** | 0-8: some hits moved a step off the even places, never more or fewer of them (JIANT's VARY) | the same |

The second page, **MORE** (JIANT's MODES), four amounts that add to what was made, 0 is off: for the KIT **ACCENT**
(a second Euclid, of louder hits), **GHOST** (soft hits between), **REPEATS**, **CHANCE**; for a track **MOTION** (0
one note, higher wider leaps, inside the keys' scale), **CHORDS** (the scale's chords on the strong steps), **OCTAVE**
(octave jumps), **LENGTH** (short to held). And one row: **WHEN THE CYCLE IS NOT A BAR**:

| | |
|---|---|
| STRETCH IT TO THE BAR (as it starts) | the bar is cut into STEPS equal parts: 12 in a bar of 16 is three against four, 5 is five against four |
| START AGAIN EACH BAR | STEPS counted on the bar's own steps, the cycle cut off where the bar ends |
| LET IT RUN ON | the same, but the cycle carries on through the next bars until it comes round (up to 4 bars, each written as its own pattern): JIANT's lanes of different lengths |

- **A track's notes.** If the bar already has notes, Euclid uses those pitches in their order (`YOUR NOTES`). If it
  is empty, they come from the keys' scale by MOTION.
- **It gives the pattern back.** The bar as it was is set aside when a knob first turns; HITS at 0 with MORE all at 0
  brings it back (`YOUR PATTERN IS BACK`). OCT+ makes another variation with the same settings, OCT- goes to the one
  before. What Euclid wrote is ordinary notes: the settings are not kept in the song.
- While REC is recording, the page says `STOP RECORDING TO USE EUCLID`.

### Rhythms from music traditions

![RHYTHMS](advanced/rhythms.png)

The first page of the same group. ALGORITHM picks where a rhythm is from, PRESETS which one, PLAY hears it, REC lays it
into the bar in hand. A rhythm in the list is a cycle of up to 16 steps with up to four lanes, each lane a mask of
its steps and of its accents, and a line saying what it is.

- **Laid on the KIT**, each lane goes to the hit of that kind (the low lane to the kit's low hit, a bell lane to its
  METAL hit); the rhythm names a kit that suits it and offers it once, never loading it unasked.
- **Laid on a track**, its first lane becomes the rhythm of that bar with your notes, exactly as Euclid does it. That
  is what "patterns" means here: the tradition's rhythm carrying the player's own notes.
- After laying, the EUCLID page shows the rhythm's HITS, STEPS and TURN where it is a Euclidean one (many are), so it
  can be turned, loosened and added to from there.
- **A rhythm in another bar.** A rhythm in 7, 9, 10, 11 or 12 says `THIS RHYTHM IS IN 7. SET THE SONG'S BAR TO 7
  EIGHTHS?` (next section). Refused, it is stretched to the bar as Euclid's first choice does.

The six traditions are decided (Ben, 2026-11-30: "Yes, these six"). The 33 rhythms within them are my list. `x` a
hit, `.` a rest; D the low hit (dum), T the high one (tek); L and h a low and a high stroke.

**Checked on 2026-11-30 against published notation** (Ben asked for it). Three helpers looked each rhythm up without
seeing this table; I compared afterwards. **26 are confirmed by two sources, 5 rest on one source or on sources that
differ, 1 was wrong and is corrected, 1 was not found.** Nobody has yet heard them played by someone of that music.

| from | rhythm | steps | the cycle | checked |
|---|---|---|---|---|
| WEST AFRICA | STANDARD BELL | 12 | `x.x.xx.x.x.x` (a turn of 7 in 12) | two sources [W1, T2] |
| | GAHU BELL | 16 | `x..x..x...x...x.` | **one source** [U]: a course handout gives 3 3 4 4 2 |
| | SHIKO | 16 | `x...x.x...x.x...` | **not found**: only as a drawn figure in [T3], unreadable. Mine from memory; leave it out until someone confirms it |
| | KPANLOGO BELL | 16 | `x..x..x...x.x...` | two sources [W1, W4]: the same as son clave |
| | FUME FUME BELL | 12 | `x.x.x..x.x..` | **sources differ**: [U] gives 2 2 3 2 3; [W1] says the bell there is son clave in 16 |
| CUBA | SON CLAVE 3-2 | 16 | `x..x..x...x.x...` | two sources [T1, W2] |
| | SON CLAVE 2-3 | 16 | `..x.x...x..x..x.` | two sources [S, W2]; it starts on a rest |
| | RUMBA CLAVE | 16 | `x..x...x..x.x...` | two sources [W2, U] |
| | TRESILLO | 8 | `x..x..x.` (3 in 8 exactly) | two sources [T1, W3] |
| | CINQUILLO | 8 | `x.xx.xx.` (5 in 8 exactly) | two sources [T1, W3] |
| | BEMBE BELL | 12 | `x.x.xx.x.x.x` | two sources [T2, U]. The same strokes as the STANDARD BELL under its Cuban name: one of the two entries could go |
| BRAZIL | BOSSA NOVA | 16 | `x..x..x...x..x..` (a turn of 5 in 16) | two sources [T1, W2] |
| | SAMBA | 16 | `x.x..x.x.x..x.x.` (a turn of 7 in 16) | **one source** [T1], which calls this "the actual Samba rhythm". Now spelled out; before it was only named |
| | BAIAO | 8 | `L..hL...` | **corrected**, and weak: I had `x..x..x.` low and `...x...x` high. The one source found [S2] gives low, high on the fourth, low on the fifth, and calls it a practice skeleton |
| | SURDO | 16 | the low drum on beats 2 and 4 | **one source** [W5]: the first surdo marks the second beat of each pair |
| THE BALKANS | PAIDUSHKO | 5 | 2 + 3 | two sources [W6, W7] |
| | RUCHENITSA | 7 | 2 + 2 + 3 | two sources [W6, T1] |
| | LESNOTO | 7 | 3 + 2 + 2 | two sources [W6, W7]; Macedonian in origin |
| | DAICHOVO | 9 | 2 + 2 + 2 + 3 | two sources [W6, W7] |
| | KOPANITSA | 11 | 2 + 2 + 3 + 2 + 2 | two sources [W6, W7] |
| | AKSAK IN 9 | 9 | `x.x.x.x..` (4 in 9, as in Turkey) | two sources [T1, W7] |
| ARAB RHYTHMS | MAQSUM | 8 | `D T . T D . T .` | two sources [F, B] |
| | BALADI | 8 | `D D . T D . T .` | two sources [F, B]; also called MASMUDI SAGHIR |
| | SAIDI | 8 | `D T . D D . T .` | two sources [F, B] |
| | AYYUB | 8 | `D . . T D . T .` | **sources differ** on the fourth pulse: a tek [F], a light stroke [W8], or a rest [B] |
| | MALFUF | 8 | `D . . T . . T .` | two sources [F, B] |
| | SAMAI | 10 | `D . . T . D D T . .` | two sources [F, B]; in full SAMAI THAQIL |
| NORTH INDIA | TINTAL | 16 | 4 + 4 + 4 + 4: clap, clap, wave, clap | two sources [W9, C] |
| | KEHERWA | 8 | 4 + 4: clap, wave | two sources [W9, C] |
| | DADRA | 6 | 3 + 3: clap, wave | two sources [W9, C] |
| | RUPAK | 7 | 3 + 2 + 2: wave, clap, clap | two sources [W9, C]; it starts on the wave |
| | JHAPTAL | 10 | 2 + 3 + 2 + 3: clap, clap, wave, clap | two sources [W9, C] |
| | EKTAL | 12 | 2 + 2 + 2 + 2 + 2 + 2: clap, wave, clap, wave, clap, clap | two sources [W9, C] |

Sources. [T1] G. Toussaint, "The Euclidean Algorithm Generates Traditional Musical Rhythms", 2005,
cgm.cs.mcgill.ca/~godfried/publications/banff.pdf. [T2] the same author's "The Geometry of Musical Rhythm" (paper),
…/publications/geometry-of-rhythm.pdf. [T3] his clave paper, …/publications/clave.pdf (its text could not be read).
[W1] Wikipedia "Bell pattern". [W2] "Clave (rhythm)". [W3] "Euclidean rhythm". [W4] "Kpanlogo". [W5] "Surdo".
[W6] "Bulgarian dances". [W7] "Aksak" and the dances' own articles. [W8] "Dumbek rhythms". [W9] "Tala (music)".
[U] a University of Victoria course guide (MUS 320, quiz 1). [S] soundbrenner.com, "son clave". [S2] soundbrenner.com,
"baião". [F] M. Frishkopf, "Some Arab rhythmic cycles", University of Alberta, 2009. [B] babayagamusic.com, rhythm
diagrams. [C] chandrakantha.com, index of tals.

**Decided (Ben, 2026-11-30): "Leave them out".** SHIKO, GAHU BELL, FUME FUME BELL, SAMBA, BAIAO, SURDO and AYYUB are
not built until each has a second, better source or a player's ear. The list that is built is the 26 confirmed
ones: West Africa 2, Cuba 6, Brazil 1, the Balkans 6, Arab rhythms 5, North India 6. Brazil and West Africa are thin
that way; filling them is the first thing to look into when the list is taken up again. Several second
sources for the Balkan rows are other Wikipedia articles, so they are not fully independent. Spellings vary in every
group (RACHENITSA, PAJDUSKO, TEENTAL, KAHARVA, MAQSOUM); the list keeps one and the help line may name another.

What is deliberately not in it: ready-made melodies. A bass line "in the Cuban style" or a phrase "in a raga" from a
table of five notes would be a caricature, and the tunings those musics use are not in the engine. The rhythms are
named by their own names, described in one plain line, and drawn with the same beads as everything else.

### The bar

A song has one bar for all its tracks, set on the SONG tab: **how many steps, and what a step is**. 16 SIXTEENTHS as
it starts; 12 TRIPLETS (the 12-step bell rhythms); and 5, 6, 7, 9, 10, 11 or 12 EIGHTHS (the Balkan and Indian
cycles). The dish's rim shows that many ticks, the strip that many columns. A pattern is always one bar. Changed on a
song that has notes, the notes stay where they are in time; any beyond the new bar's end are kept and silent, and
sound again if the bar is made longer (as a hollow stone does in THE STEPPING STONES).

### What a track carries (the VOICE and MIX tabs)

| | range | engine today |
|---|---|---|
| SOUND | 12 for a track; for the KIT, which kit | `TK_SND[]` |
| TONE | 0-15: where the SOUND's own TONE sweep ends (PLUCK: how hard; CHOIR: the vowel; BELL: how bright) | `sy_tone` |
| OCTAVE | -2 to +2 | |
| MOVE | NONE, VIBRATO, TREMOLO, FILTER, PULSE, with an amount 0-8 | `sy_move` |
| ATTACK, RELEASE | 0-8 each | arguments of `sy_now_hold` |
| DRIVE | 0-8 (the normal dish's DISTORTION, for this track) | `TV_DRV` |
| LEVEL, PAN | 0-8, 0-16 | |
| ECHO, REVERB | 0-8 each: how much of the track goes to each | one send a note today; two are new |
| TO THE CHAMBERS | 0-8 | on or off a voice today (`.bus`); a level is new |
| PLAYS, MUTED, ALONE | | |

### What a note carries

Place in the bar to the tick (96 to a beat, 384 to a bar of 16 sixteenths), pitch (or which hit of the KIT), **LEVEL** (velocity),
**LENGTH** (0: rings out by itself; else held, in steps of a sixty-fourth, up to 4 bars; a hit of the KIT has its own LENGTH instead), a **TONE** of its own or the
track's (the parameter lock), **CHANCE** (always, 75 %, 50 %, 25 %) and **REPEATS** (once, or 2, 3 or 4 times within
its step: the ratchet). Not on a note: SOUND (another SOUND is another track) and the sends.

### Bars, patterns, the song

- A **pattern** is one bar of one track. A track has up to 16 (A to P).
- The **song** is 1 to 16 bars. For each track each bar names a pattern or is a rest. A new song is 2 bars; a track's
  bar n starts as its own pattern, so nothing repeats until the player asks for it.
- Changing a pattern changes every bar that names it (as THE STEPPING STONES' stones do). `EDIT` on a bar gives it a
  copy of its own.
- Tempo 40 to 240 (the normal dish stays 56 to 164). **The bar** as above. **SWING** 50 to 75 %, for the whole song, applied when it plays,
  so the notes stay where they were put. The **keys' scale and root**: the music room's eight scales, or ALL KEYS
  (the 27 keys as a piano from F3).

### Recording

- **By playing.** REC arms; from a stop it counts one bar in with a click. Notes go into the track in hand at the bar
  that plays, on top of what is there. They snap to SIXTEENTHS, THIRTY-SECONDS, TRIPLETS or NOTHING (to the tick). A
  held key keeps its length. The song goes round; REC again ends recording, playing goes on. **The snap is set on
  THE STEPS with SEL held and SELECT turned** (Ben, 2026-11-30, as relayed by the lead session: "Yes, let's try
  those snap controls"; to try, not final). It is kept in the song (head byte 36).
- **By steps.** Stopped (or playing without REC): a key puts its note on the step in hand and moves on a step; keys
  pressed together make a chord. PRESETS on an empty step puts the last note there; on a note it moves its pitch.
- **Clear, copy, undo.** REC held one second empties the track's bar in hand. On THE BARS, EDIT copies a bar onto the
  next. One level of undo for the last change that removed or overwrote notes: REC held, let go within the second
  (JIANT's gesture).

### What the normal recording keeps

Everything. With NORMAL picked, nothing differs from today, and the existing dish tests pass unchanged; that is the
proof O29 has to keep. The one change proposed for the normal dish is KNOB 4 ([F6, below](#knob-1-4-on-the-normal-dish-f6)),
and it is separate from this build.

## 3. The panel

Nine screens: THE STEPS and THE BARS on the dish, three pages for rhythms, and four tabs for the rest. On the dish, SELECT, ALGORITHM and
PRESETS follow the rule as THE STEPPING STONES do (along, up and down, the option of what is in hand). On the tabs
they follow it to the letter: SELECT the tabs, ALGORITHM the rows, PRESETS the row's value.

Buttons that mean the same on every screen of it:

| | |
|---|---|
| PLAY | start and stop, on letting go |
| REC | record by playing; held: clear, or undo (above) |
| SEQ | THE STEPS, THE BARS and the rhythm pages, in turn. On the rhythm pages SELECT turns RHYTHMS, EUCLID, MORE |
| EDIT | the tabs, at VOICE; with the KIT in hand VOICE is THE KIT (on THE BARS: the bar's own copy) |
| FX | the tabs, at CHAMBERS |
| SEL | the tabs, at SONG, on letting go. **SEL held with one of the five lowest white keys**: the KIT or that track muted or playing |
| OCT- OCT+ | the keys' octave (on THE BARS: the song's length; on VOICE: the track; on EUCLID: another variation, the one before) |
| HOME | back: from a tab to the dish; from the dish out, asking `KEEP YOUR SONG?  PLAY: KEEP  REC: LEAVE IT` when it changed |
| GLO | the settings, as everywhere (held: the music room, as everywhere) |
| the keys | play the track in hand, always |

### THE STEPS

![THE STEPS](advanced/steps.gif)

One turn of the dish is the bar in hand. Each ring is a track; a note is a bead on its ring at its step, a held note
an arc. The needle goes round once a bar, green, red while recording. Rock sits at the hub. Under the dish the strip
(where it is today) shows the track in hand's bar with pitch up the side; a spark over a note says it has a TONE of
its own. Top right, the sound-load crystal.

| | |
|---|---|
| SELECT | the step in hand, round the ring; past the bar's end, on into the next bar |
| ALGORITHM | the track in hand, ring to ring |
| PRESETS | the note in hand's pitch; on an empty step, puts a note |
| KNOB 1 | the note's LENGTH |
| KNOB 2 | the note's LEVEL |
| KNOB 3 | the note's TONE (turned fully down: the track's) |
| KNOB 4 | the note's CHANCE; **SEL held with KNOB 4**: its REPEATS |
| EDIT held with SELECT | the note moved by ticks off its step (micro timing) |
| SEL held with SELECT | what recording snaps to: SIXTEENTHS, THIRTY-SECONDS, TRIPLETS, NOTHING (Ben, 2026-11-30; the SONG tab shows the same setting) |

With no note on the step in hand the four knobs do nothing, and the line over the strip says `NO NOTE HERE`.

### THE BARS

![THE BARS](advanced/bars.png)

THE STEPPING STONES' picture for the jukebox: five rows, a cell a bar, the letter its pattern, Rock hopping over the
bar that plays. SELECT along the bars, ALGORITHM the tracks, PRESETS which pattern the bar names (or a rest), EDIT its
own copy, OCT- OCT+ the song's length, PLAY from the bar in hand. SEQ goes to THE STEPS at that bar and track.

### The tabs

| VOICE: the track's sound | MIX: the KIT and four tracks at once |
|---|---|
| ![VOICE](advanced/voice.png) | ![MIX](advanced/mix.png) |
| ALGORITHM rows, PRESETS the value, OCT the track. The keys play the track while a value turns. A line says what TONE is for this SOUND | ALGORITHM the track, KNOB 1-4 its LEVEL, PAN, ECHO, REVERB, PRESETS plays, muted or alone |

| CHAMBERS: after the mix | SONG |
|---|---|
| ![CHAMBERS](advanced/chambers.png) | ![SONG](advanced/song.png) |
| ALGORITHM rows, PRESETS which effect or value, KNOB 1 how much | ALGORITHM rows, PRESETS the value. `SONG IS n % FULL` is the room left in the slot |

**Help.** The first time the advanced dish opens, four cards say what the rings, the strip, THE BARS and the tabs are
(as the jukebox's welcome cards do); SONG's last row shows them again. Proposed for the last stage.

**THE KIT, EUCLID, MORE and RHYTHMS** are drawn and described in [the model](#the-kit). On THE KIT a key picks the
hit, ALGORITHM the row, PRESETS its value, and KNOB 1-4 are TUNE, FALL, LENGTH, TONE whatever row is in hand.

**Languages.** About 110 new texts and 33 one-line descriptions, at the end of the lists, in English, German and French; the held packs show them
in English (house rule). The tracks', effects', kits', hits' and rhythms' names stay untranslated, as SOUND and EFFECT names are today.

## Post-processing: the chambers

The song's notes leave their tracks three ways: straight out, into the ECHO and the REVERB by each track's two sends
(the shared buses the dish has today), and **into the chambers** by the track's third send.

- **Two chambers in a row**, CHAMBER 1 into CHAMBER 2, each one of the fourteen EFFECTs or empty, each with a
  **level** 0-8. Level is how much of the chamber's sound replaces what went in, on a curve that is gentle at first,
  and matched so the loudness does not jump (`tests/efx_level.py` extended: every effect at every level within 1.5 dB
  of the sound without it). Today an EFFECT has no level; 8 is today's fixed setting.
- **Why two and not a free chain.** The effects share three pieces of memory, and the pool they live in has 5,960 B
  free, so there is no room for a second copy of any:

  | needs | effects |
  |---|---|
  | the short delay (`sy_ed`) | FLANGE, CHORUS, TAPE, SHIMMER |
  | the echo's memory (`sy_dl`) | PING-PONG, GRAINS, REPEAT |
  | the reverb's memory (`sy_rv`) | VAST, SHIMMER |
  | nothing shared | PHASER, CRUSH, SWEEP, PUMP, RESONATE |

  Two effects from the same row cannot be on together. The same sharing caused the stress test's crash (section 5),
  so stage 5 also has to: mask every write place of a shared memory where it is used, not only where it is read;
  empty a shared memory and reset its places whenever either chamber's effect changes; and test every allowed pair
  and every change from one effect to another on the host with a bounds check on `sy_ed`, `sy_dl` and `sy_rv`. The picker skips what the other chamber rules out and says why
  (`GRAINS IS OUT: IT NEEDS THE ECHO'S ROOM`). That still leaves 68 of the 78 pairs, each in either order.
- **ECHO**: its time (1, 2, 3, 4, 6 or 8 sixteenths; 3 is today's) and how much comes back. **REVERB**: its size
  (four, from today's range). **THE WHOLE SONG'S DRIVE**: one drive on the mix, 0-8, before the limiter that is
  already there.
- PING-PONG and REPEAT work through the echo. F7 found PING-PONG silent for the music room's notes for that reason;
  in a song it needs the track's ECHO send above 0, and the picker says so.

### KNOB 1-4 on the normal dish (F6)

F6's four questions, answered once.

1. **What the four are.** KNOB 1 ECHO, KNOB 2 REVERB, KNOB 3 DISTORTION stay. **KNOB 4 becomes the EFFECT's level**
   (0-8; its pips carry the picked EFFECT's name), so the EFFECT gets the level Ben likes. The old CHORUS (two more
   detuned copies of every note) goes: SELECT's CHORUS is the real one, and the copies cost two of every three
   voices, which is why "knobs at top" filled all 22 in the stress test. With NO EFFECT picked, KNOB 4 reads
   `SELECT: PICK AN EFFECT`. DISTORTION stays a drive a note: it is the sound Ben knows, and it costs no voices.
2. **How a level is heard.** The curves stay as the `TV_*` tables are. The EFFECT's level is the same curve and
   matching as a chamber's above, tested the same way. Nothing new can pile up off zero: a level only mixes two
   signals that are each centred.
3. **Old songs.** Ben's kept songs: CHORUS 0 sounds exactly as before (level 8 is today's EFFECT). CHORUS above 0 and
   no EFFECT becomes EFFECT CHORUS at that level: close, not the same, thinner at the top. CHORUS above 0 with
   another EFFECT loses the chorus. In the profile the part's fourth setting (chorus) is written 0 from then on and a
   **seventh setting** is the EFFECT's level (absent: 8), so the install page and any other firmware read old and new
   songs without a change.
4. **The words.** One new text for KNOB 4's name and one line of HOME's help changed, in the three languages.

In the advanced recording the same four knobs are four levels everywhere: the note's four on THE STEPS, the track's
four on MIX, a chamber's level on CHAMBERS.

## 4. The format

This is the part that is hard to undo, because the rock's profile is read by the pages and by every later Mystic
Arcave firmware (`docs/PROFILE.md`, section 8).

### Where the song is kept

**In the rock's YOUR SONG slot (songs record, entry 0), at most 1,904 bytes.** Compared:

| place | for | against |
|---|---|---|
| **YOUR SONG's slot** (recommended) | travels with the rock, is in every rock backup, the browser game, PLAY WITH MY FM-1 and the SAVES page with no change to any of them; small enough to share as a link; no new flash | 1,904 B is the limit of a piece: about 270 to 400 notes |
| the game's save | no limit but the sector | the save would grow from 3,532 B to about 6.2 KB, past the 4,096 B its sector and the link's buffer hold; and the song would not travel with the rock or reach another firmware |
| a bank slot (40 KiB) | room for anything | the seven slots are spoken for (three ledges, four places), the bank is FM-ARCAVE's own, the song would not be in a rock backup |
| a place of its own in the flash | room | the only stretch that is "free on paper" (0xEA000-0xF3FFF) is used by another firmware of the family; unproven |

What 1,904 bytes hold: the head 40, a track 44, the KIT 108, so four tracks and the KIT leave 1,580 for notes. A note is 4, 5 or 6 bytes (below; a hit of the KIT
always 4), so **about 260 notes if every one is held and has a TONE of its own, 395 if none is**. Because a repeated bar costs
nothing, that is a full 16-bar piece with drums, bass, chords and a lead that repeats the way music does (a worked
count: kick, snare and hats in 2 patterns each 50 notes, a bass in 4 patterns 32, chords in 4 patterns 48, a lead in
8 patterns 64: 194 notes). It is not 16 bars of sixteenth notes written out on every track. `SONG IS n % FULL` shows
it, and at 100 % the dish says `THE SONG IS FULL` and takes no more, never cutting silently (the profile's rule).

If that proves too small once people use it, FM-ARCAVE can later give the advanced song a larger place of its own
and keep writing a listening copy to YOUR SONG. That needs no change to the shared format, so it need not be decided
now.

### The song head

The 24 bytes as they are (`docs/PROFILE.md`), with: tempo × 10; length = bars × the bar's ticks; key and scale the SONG
tab's (255, 255: ALL KEYS); **made in = 3** (new: the jukebox's advanced recording); loops. The head's length byte
says **40**, and the sixteen bytes after the 24 are:

| offset | size | what |
|---|---|---|
| 24 | 1 | the advanced layout's revision, 1 |
| 25 | 1 | bars, 1-16 |
| 26 | 1 | swing, 0-25 (50 % + n) |
| 27 | 1 | the sound engine's revision the song was made with (1), so a later firmware can say `MADE WITH AN OLDER SOUND` |
| 28, 29 | 2 | chamber 1: the EFFECT (0 none, 1-13 as the sixth setting today), its level 0-8 |
| 30, 31 | 2 | chamber 2: the same |
| 32, 33 | 2 | the echo's time in sixteenths; how much comes back, 0-8 |
| 34 | 1 | the reverb's size, 0-3 |
| 35 | 1 | the whole song's drive, 0-8 |
| 36 | 1 | what recording snaps to (0 sixteenths, 1 thirty-seconds, 2 triplets, 3 nothing) |
| 37 | 1 | the bar's steps: 5 to 16 (16) |
| 38 | 1 | what a step is: 0 a sixteenth (24 ticks), 1 a triplet eighth (32), 2 an eighth (48). Steps × ticks is at most 480 |
| 39 | 1 | reserved, 0 |

Every reader today already steps over a longer head by its length byte (`mp_song_ok`, `mus_song_tick`,
`pr_take_from` all start at `g[0]`).

### A track: one part in event layout 1

The 12-byte part head as it is: role (2 hits for the KIT, else 0 melody; 1 bass when its OCTAVE is below 0),
**instrument 1** (the jukebox's voice), how many events, bytes an event (4, 5 or 6; the KIT 4), extras 0, level, pan,
32 bytes of settings (the KIT 96), **layout 1**. A track with no notes is not written; the KIT is written whenever it
has notes or was changed.

Settings (32 bytes). The first six mean what a normal song's mean, so a reader that only knows those still learns the
SOUND:

| byte | what |
|---|---|
| 0, 1, 2 | ECHO send, REVERB send, DRIVE, each 0-8 |
| 3 | 0 (was the chorus) |
| 4 | SOUND: 0-11 as today; 12: this part is the KIT |
| 5 | chamber 1's EFFECT (the same in every part, as today's sixth setting) |
| 6 | TO THE CHAMBERS, 0-8 |
| 7 | TONE, 0-15 |
| 8 | OCTAVE + 2 |
| 9, 10 | MOVE: which (0 none, 1 vibrato, 2 tremolo, 3 filter, 4 pulse), how much 0-8 |
| 11, 12 | ATTACK, RELEASE, 0-8 |
| 13 | bit 0 muted |
| 14 | which track: 0 the KIT, 1-4 |
| 15 | the KIT only: the ready kit its hits' names come from, 0-5 (else 0) |
| 16-31 | the 16 bars: the pattern each names, 0-15, or 255 a rest |

**The KIT's 64 bytes more** (settings 32 to 95), eight for each hit, hit 0 first:

| byte | what |
|---|---|
| 0 | MADE OF: 0 SKIN, 1 WOOD, 2 METAL, 3 CLAY, 4 SNAP, 5 HISS, 6 BITS, 7 CRACKLE; more at the end |
| 1 | TUNE: the note, 0-127 |
| 2 | TUNE: cents, -50 to +50, signed |
| 3 | FALL: bits 0-3 how far, bits 4-7 how fast |
| 4 | LENGTH, 0-255 |
| 5 | bits 0-3 TONE, bits 4-7 BREATH (0-8) |
| 6 | bits 0-3 LEVEL (0-8), bits 4-7 PAN (0-15, 8 the middle) |
| 7 | bits 0-3 STOPS: 0 nothing, 1-8 that hit; bit 4 STAYS DRY; bits 5-7 reserved, 0 |

**An event in layout 1** (4, 5 or 6 bytes; the part head says which, the same for the whole track; the recorder picks
the smallest that holds the track's notes):

| byte | what |
|---|---|
| 0-1 | bits 0-8 the tick in the bar (0-383); bits 9-12 the pattern (0-15); bits 13-14 chance (0 always, 1 75 %, 2 50 %, 3 25 %); bit 15 reserved, 0 |
| 2 | bits 0-6 velocity 1-127; bit 7 reserved, 0 |
| 3 | the note 0-127, or the KIT's hit 0-7 |
| 4 | (5 and 6 only) length in units of 6 ticks: 0 rings out by itself, 1-255 held that long (up to 1,530 ticks, 4 bars less a sixty-fourth) |
| 5 | (6 only) bits 0-3 TONE 0-14, 15 the track's; bits 4-5 repeats (0 once, 1-3: 2, 3, 4 times in its step); bits 6-7 reserved, 0 |

A reader takes a size above 6 as 6 and steps over the rest, so fields can be added. Events are in order of pattern,
then tick. To play it straight through, a reader walks the bars: for bar b of a part, the events of pattern
`settings[16 + b]`, each at `b × the bar's ticks + tick`; an event whose tick is past the bar's end is stepped over.

### What everything else does when it meets one

Checked in the code at b8e2a68, not assumed:

| who | what it does today | to do |
|---|---|---|
| the profile code (`mp_song_ok`, `mp_song_set`) | accepts it (it checks heads and sizes, not layouts) and copies it byte for byte when the other song is saved | nothing |
| FM-ARCAVE's start (`pr_take_from`) | refuses to turn it into the take: a part whose layout is not 0 fails the take's shape | nothing. A test should hold it there |
| FM-ARCAVE's jukebox (`mus_song_tick`) | plays it in the take's place **as silence**: it steps over every part whose layout is not 0, as the profile's rule asks. `NOW PLAYING: YOUR SONG` shows over nothing | stage 0: one more line on the banner (below) |
| the dish's `KEEP` | asks `THERE IS A SONG THERE. REPLACE IT?` before a normal song replaces it | nothing |
| the SAVES page, the install page's backup, PLAY WITH MY FM-1 (`saves.js`) | treat a song as bytes with a role name; none reads a note | nothing for keeping. Sharing is stage 6 |
| another Mystic Arcave firmware (GLOW THREAD is being built on `mystic_profile.h`) | by the rule in `docs/PROFILE.md`: keeps the part, steps over it, plays the others. So silence | later, if wanted: the bar walk above as `mp_song_walk` in `mystic_profile.h`, about 40 lines, so any firmware plays an advanced song's notes with its own voices |

![what the first release shows](advanced/newer.png)

### Sharing a piece

Since the account is under construction, a piece is shared from the SAVES page (stage 6):

- **SHARE YOUR SONG** writes a file, `<rock's name>-song.arcsong`: 4 bytes `MASG`, a version byte, the firmware
  number and version that wrote it, the rock's name (16), the song's length (2), the song's bytes, a CRC-32. At most
  1,934 bytes. Any kind of YOUR SONG can be shared this way, normal ones too.
- **The same bytes as a link**: `…/song/#<the file in base64url>`, about 2,600 characters. No server keeps anything.
  The page behind the link plays the song with the browser game's own sound, shows who made it, and offers PUT IT ON
  MY ROCK.
- **PUT A SONG ON MY ROCK** takes a file or a link, keeps the rock's own YOUR SONG in the SAVES list first, and asks
  before replacing.
- A song from a newer firmware than the FM-1's says so and is still put on (it is kept safely, and plays after an
  update).

No samples exist anywhere in the engine, so a song is complete in itself. What can differ between two FM-1s is the
sound engine's revision; byte 27 is there for that.

### Decisions that must be fixed before the first public release

Even if the build comes later. Everything else on this page can change after the release without breaking anyone.

1. **The advanced song lives in YOUR SONG's slot, and a song's size stays 1,904 bytes.** **Decided: Ben, 2026-11-29,
   "Yes, 1,904 B".** Yes costs
   nothing now. No means a different place has to be invented before the release, or the choice is put off and the
   profile's rule "never a song over 1,904 bytes" stays the limit anyway.
2. **Three numbers reserved** in `mystic_profile.h` and `docs/PROFILE.md`: made-in 3 (the jukebox, advanced), event
   layout 1 (bars and patterns, as drafted above), and SOUND 12 (KIT) in a jukebox part's fifth setting. Reserving is
   two lines of enum and a paragraph. The layout's bytes are not frozen by this: until an advanced song exists outside
   Ben's own FM-1 they can still move, and if the draft turns out wrong after that, the next layout is 2.
3. **What the first release does with a song it cannot play.** Keep it (it does), never take it for a normal take (it
   does not), and say so instead of playing silence: the banner's second line `MADE WITH A NEWER FM-ARCAVE` (one text,
   three languages) whenever YOUR SONG has no part it can play. Plus a fixture and tests: an advanced song in the
   place survives a start, a save, `KEEP` of the MUSIC ROOM LOOP, PLAY WITH MY FM-1 there and back, a SAVES backup
   and put-back, and the install page's backup, byte for byte.
4. **KNOB 4 (F6).** **Decided: Ben, 2026-11-29, "Yes, before release".** The change should land before the release, so that no shared song ever carries
   the voice-copy chorus and the seventh setting exists from the start. If he does not, nothing here depends on it.

Not needed before the release: the chambers, the tabs, the choice cards, the share file, `mp_song_walk`. (Since
Ben's decision of 2026-11-30 the stages after 0 are wanted in v0.30 as well, as far as they get built; section 6.)

One alternative for point 3, not recommended: ship the bar walk in the first release so it **plays** advanced songs
made later. It would freeze layout 1 before anyone has played a note with it, for about 1.5 KB of image.

## 5. Budgets

Measured for this page from a clean copy of b8e2a68 (`git archive`, `./build.sh`):

| | used | of | free |
|---|---|---|---|
| the image | 533,296 B | 581,564 | **48,268** |
| RAM (.data + .bss) | 88,484 B | 98,304 | **9,820** |
| the sound's pool (delays, reverb) | 338,104 B | 344,064 | 5,960 |

The working tree is larger by O27's 1,904 B (535,200), which O27b gives back. O28's music room rework is estimated
by F7 at 14 to 18 KB of image and under 1 KB of RAM, unmeasured.

**What the advanced recording costs** (my estimates from what comparable parts cost: THE STEPPING STONES 3,968 B, the
profile 10,820 B, a sound-round step about 3 KB):

| | image | RAM |
|---|---|---|
| stage 0 (before the release) | about 0.5 KB | 0 |
| the choice cards | 1 KB | 0 |
| **added 2026-11-30:** the KIT (eight shaped hits, six ready kits, its screen) | 3.5 KB | 64 B |
| **added:** EUCLID and MORE (the generator, the ring picture, the pattern set aside) | 3.5 KB | 100 B (the set-aside bar is undo's) |
| **added:** RHYTHMS (26 rhythms of about 40 B, their English lines, the browser; 33 were estimated at 4 KB) | 3.5 KB | 0 |
| **added:** the bar in other lengths | 1 KB | 0 |
| the song in memory: 400 notes of 6 bytes, four tracks' and the KIT's settings, the head | | 2,700 B |
| reading and writing layout 1, the take turned into tracks | 2.5 KB | (uses `pr_song`, which exists) |
| playing: bars, patterns, swing, chance, repeats, lengths, the voice limits | 3 KB | 250 B |
| THE STEPS, THE BARS, the four tabs, copy, clear, undo | 10 to 12 KB | 400 B (one bar set aside for undo, the screen's state) |
| the engine: two more sends a voice, a level for the bus, the second chamber, echo time, the KIT | 2.5 KB | under 100 B; nothing in the pool |
| English texts (German and French are in their packs) | 1.5 KB | 0 |
| help cards, touch places, the wide BIG SCREEN | 2 KB | 0 |
| **together** | **32 to 36 KB** | **about 3.7 KB** |

After O28 at its upper estimate (18 KB) the image has about 30 KB free and RAM about 8.8 KB. **RAM is fine: about 5
KB stay free. The image is not safe: 32 to 36 KB against 30 is 2 to 6 KB short**, and with O28
at its lower estimate (14 KB) between 2 KB to spare and 2 KB short. O28's first two stages measured about 0.9 KB
of its estimate, so its real size is not known yet. Three things follow:

- The stages are ordered so that Ben's three wishes of 2026-11-30 (the KIT, EUCLID, RHYTHMS) and the tracks come
  first, and each stage reports the image. O29 stops and asks at the first stage that would leave under 4 KB.
- What can give way, in this order: the help cards (1 KB), the wide BIG SCREEN drawing of the tabs (1 KB, drawn at
  the normal width instead), the rhythms' one-line descriptions (1.3 KB, names only), the second chamber (1 KB).
- Beyond that it needs the "Reserve" job in `next-round-prompts.md`, or something else leaving the image.

**The reserve** (cutting to English, German and French) buys nothing here: since F5 the six other languages are packs
outside the image. It is not needed and would not help. If the image runs out, the real levers are the help cards
(drop them), the wide BIG SCREEN view of the tabs (draw them at the normal width), and what the "Reserve" job in
`next-round-prompts.md` lists.

### The sound load

Measured on Ben's FM-1 on 2026-11-29 with the stress-test firmware (two full runs, the same within 3 points):

| | average | peak | voices |
|---|---|---|---|
| a middle song, GLASS | 25 % | 35 % | 15 |
| the dearest SOUND (CHOIR; BELL next) | 44 % | 54 % | 19 |
| an EFFECT: none, then the dearest (RESONATE; GRAINS next) | 26 %, 34 % | 36 %, 42 % | 15 |
| KNOB 1-4 at the top | 44 % | 51 % | 22 |
| a recording beside the game | 50 % | 55 % | 22 |
| everything at once | 86 % | 94 % | 22 |

Nothing broke anywhere (no late block). The 22 voices ran out long before the processor did. The one crash of the first run is explained (found by the stress-test session the same night): it was a bug in the
sound engine, not load. SHIMMER counted the short delay's write place (`sy_edw`) on without a mask, and FLANGE, CHORUS
or TAPE picked after it wrote outside `sy_ed`. `sy_edw = 0;` at a change of EFFECT mends it (in the working tree,
uncommitted). Still unknown: the platform's own share of the interrupt is not in these numbers, and the runs with
Bluetooth or USB connected are missing.

What that means for the advanced recording, as an estimate to be measured in stage 5:

- A realistic advanced song (16 voices of mixed SOUNDs, both sends in use, one chamber): about **45 % average, 55 %
  peak**.
- The worst the limits allow (20 voices of CHOIR and BELL, every send and drive at the top, RESONATE into GRAINS):
  about 49 + 7 + 15 = **71 % average, about 80 % peak**. No chorus copies and no FX picture are in it, which is why
  it is below "everything at once".
- **The budget and the headroom.** The worst case the limits allow has to measure **at most 70 % average and 80 %
  peak** on the FM-1. That is 20 points under the 100 % where the sound breaks and 14 under the 94 % that ran clean.
  The headroom is kept because of the two unknowns above.
- If stage 5 measures more: first the song's voices go from 20 to 18, then the two dearest effects (RESONATE, GRAINS)
  may not be chambers together.
- **The crystal.** The FM-1's own measure is drawn on the advanced dish, the most of the last moments
  (`sy_load_recent`, below): teal, amber from 70 %, red from 85 %. While it is red, notes of the tracks furthest down the list do not start.
  The host and the browser have no such measure and show the crystal teal.
- The stress-test firmware gets one more scenario, ADVANCED WORST CASE, so the number is read the same way as the
  others. It lives on the `stress-test` branch and never in `main`.

**Measured (2026-11-30).** Ben's FM-1 ran ADVANCED WORST CASE (the stress build on stage 7): **82-88 % average, 90-95 %
peak** over every order of the four dearest EFFECTs, the dearest RESONATE > GRAINS 87 / 93; 22 of 22 voices all the time,
41,413 of 41,526 notes taking another's voice, the red crystal stepping in 11,958 times; no late block, nothing dropped,
the limiter never acting; the picture down to 16 frames a second. Over the 70 / 80 budget on every step. The chamber pairs
differ by about 6 points: the load is the voices.

**What would bring it under, weighed on the host** (`LOADTEST`, `ac_adv.h` av_load_test: the same song made the way the
stress build makes it, played by the jukebox's own player, the sound engine's time measured, the fastest of three runs,
scaled to the FM-1's 87 % for the first line; the second line, a pair Ben's FM-1 read at 82 %, comes out at 83 %):

| | sounding | the FM-1, estimated |
|---|---|---|
| as now (22 voices) | 22 | 87 % |
| the pair SHIMMER > PHASER instead | 22 | 83 % |
| no BREATH layer on the KIT | 22 | 86 % |
| tempo at most 180 | 22 | 86 % |
| at most 18 voices for new notes | 18 | 75 % |
| at most 16 | 16 | 70 % |
| at most 14 | 14 | 65 % |
| at most 12 | 12 | 57 % |

Fewer voices a track, fewer REPEATS, a lower tempo or no BREATH change nearly nothing: a note let go still rings its
release in the engine, so the voices stay full; only a limit on the voices sounding (`sy_nv_lim` in `ac_synth.h`, built,
22 as always until it is set) brings the load down. **A choice for Ben, not made:** the advanced song (the dish, and an
ADVANCED YOUR SONG at the jukebox) plays with at most 16 voices (the average at the budget's edge, the peak about 75 %
if it keeps the FM-1's 6-point gap) or 14 (about 65 % and 70 %: room for what is not yet measured, the platform's own
share and Bluetooth). What it costs a player: in a dense song the quietest voice gives way sooner, so long releases and
the tails of held chords are cut where everything sounds at once; a song with 14 or 16 voices sounding at most (the
spec's realistic song has 16) loses nothing. The keys played over the song share the same voices. Either would want
the stress build's ADVANCED WORST CASE run again with the limit set (a step each for 16 and 14: `sy_nv_lim`) before it
is called done.

**Decided (Ben, 2026-11-30): 14 voices.** His words: "I'm ok with setting a 14 voice limit." His FM-1, the stress build
on `main` ceaf912 with two more steps: DEAREST at 16 voices **70 % average, 77 % peak**; DEAREST at 14 voices **64 %
average, 72 % peak** (the host's estimates were 70 and 65); during the 14-voice step no late block, nothing dropped, the
limiter never acting, the picture back to 25 frames a second (40 ms). Steps 1-16 as before. Built: `av_bus` sets
`sy_nv_lim` to `AV_VOICES` (14) while an advanced song plays (the dish, and an ADVANCED YOUR SONG at the jukebox) and
back to all 22 when it stops; everything else in the game keeps all 22. **The red crystal at 14 voices**: the last track's
notes wait only while the load's running average (`sy_load`, the last few blocks) is at 85 % or more, and at 14 voices
no block went past 72 %, so it does not step in. Its colour, though, follows the highest load since the FM-1 was switched
on (`sy_load_pk`, never reset): after a heavy moment anywhere (the stress test, a busy music room) it stays amber or red
until the next power-on, while nothing waits. **Ben's decision, 2026-11-30**, asked whether it should reset: "Yes, reset
it". Built: the colour follows `sy_load_recent`, the most of two windows of 1.5 s (this one and the one before), so a
spike leaves it 1.5 to 3 s later; both windows are emptied when a song starts (the dish's PLAY, the jukebox starting a
song: `av_go`, `mus_set`). `sy_load_pk` stays the most since power-on, for the ABOUT page. The rule for the last track's
notes is as it was (the running average at 85 % or more, the crystal red). Tests' CRYSTALTEST: calm, a spike of 95 %,
calm again: red for 3 s, then teal; a spike then a song started: teal at once.

## 6. Stages for O29

**Stage 0 is built** (2026-11-30, by the O29a session, uncommitted): the three reserved numbers, the banner line, the
fixture `tests/fixtures/advanced-song.bin` (364 B) with its keeping tests, and KNOB 4 as the EFFECT's level. That
session reports the suite at 309 of 309, the FM-1 build passing, and the image at 536,656 of 581,564 B (44,908 free)
with RAM at 88,532 of 98,304. Those figures are its report, not measured for this page; nothing ran on an FM-1 and
nobody has heard KNOB 4's levels.

**Stage 1 is built** (2026-11-30, `firmware/src/arcave/ac_adv.h`, `tests/adv_test.sh`): suite 312 of 312, image
549,344 of 581,564 B (+12,688), RAM 92,612 of 98,304 B (+4,080). The builder's own choices, open to change: a key
on the cards with NORMAL in hand picks NORMAL and starts the stirring (so the normal dish's tests are unchanged); REC
acts when let go (a tap: recording on or off; held 0.35 to 1 s: undo; held a second: the bar cleared); SELECT is the
bar in hand until stage 2 gives it the step; a new song's keys are C MAJOR PENTA and its tempo the jukebox's; the CAVE
KIT's eight hits as `AV_CAVE_KIT`; LENGTH of a hit 4 ms a step; while the crystal is red only track 4 waits. Not yet
on an FM-1, the crystal not read there, nobody has played it.

**Stage 2 is built** (2026-11-30, the same files; `tests/adv_test.sh` advstep, `tests/adv_heard.py`): image 554,100 B
(+4,756), RAM 92,836 B (+224). Ben chose (2026-11-30) that **SEL held with SELECT** sets what recording snaps to, on
THE STEPS, now. The builder's own choices, open to change: a note belongs to the step nearest it, so one recorded off
the grid or moved by EDIT and SELECT stays in hand on its step; on a track **every note on the step is the note in
hand** (a chord takes PRESETS, the knobs and the timing as one), on the KIT **one hit** (the hit in hand, else the
step's first); PRESETS moves a pitch by the song's scale (C MAJOR PENTA until the SONG tab); **the same key again on a
step takes that note off** (undo gives it back), so a mistake can be mended without clearing the bar; keys pressed
within 120 ms of each other are one chord; a key or PRESETS on an empty step puts the track's last note with its
LEVEL, LENGTH, TONE, CHANCE and REPEATS; while playing without REC the bar in hand stays where it was put (recording,
it still follows the bar that plays); a note with REPEATS rings out each time, whatever its LENGTH; KNOB 1 on a hit
says `A HIT HAS ITS OWN LENGTH`. **Until the VOICE tab (stage 3) a track's SOUND is EDIT held with PRESETS.** Heard:
LEVEL 36 measures −9.0 dB against 100, TONE 14 on HOLLOW 1.7 times as bright as its own. Not yet on an FM-1.

**Stage 3 is built** (2026-11-30; `tests/adv_test.sh` advtabs, `tests/adv_voice_level.py`): image 561,668 B (+7,568,
19,896 free), RAM 92,836 B (+0). EDIT opens VOICE (with the KIT in hand, THE KIT), SELECT turns to MIX, HOME goes back
to the dish; EDIT held with PRESETS no longer changes the SOUND (VOICE does). The builder's own choices, open to
change: **the five other ready kits' hits and sounds** (SKIN AND CLAY: LOW SKIN, SKIN, HIGH SKIN, SLAP, POT, SMALL
POT, SHAKER, RIM; WOOD AND SKIN: KICK, LOG, BLOCK, CLAVE, TOM, STICK, BRUSH, SKIN; BELLS AND SEEDS: GONG, BELL, CHIME,
TING, SEEDS, RATTLE, PING, DROP; MACHINE: BOOM, SNARE, CLAP, CLOSED, OPEN, ZAP, BLIP, NOISE, its CLOSED stopping
OPEN; SMALL STONES: STONE, PEBBLE, GRIT, CLICK, CRACKLE, SAND, SPARK, STEP; `AV_KIT_MORE`); a track's **OCTAVE moves
how the track sounds**, its notes kept as played (so a bass is made by turning it down, and notes already there move
with it); a track's TONE starts at its SOUND's own and goes back there when the SOUND changes; MOVE is two rows
(which, HOW MUCH); RELEASE is how a held note fades (a note that rings out keeps its 120 ms); the KIT's DRIVE and its
TO THE CHAMBERS are the last two rows of THE KIT; FALL is two rows (how far, HOW FAST IT FALLS); on THE KIT KNOB 1
tunes in 5 cents, on into the next note; ALONE is not kept; MIX's LEVEL 0-8 is the part's level × 2/3; the twelve
one-line TONE descriptions under VOICE. Measured: a track's TONE 12, OCTAVE +1 (2.01 times the pitch), TREMOLO,
ATTACK and DRIVE (within 6 dB); a hit's LEVEL 4 −6.0 dB; a SKIN hit with FALL 0 tuned to A4 at 440.0 Hz, +50 cents
at 452.7 Hz. A changed kit kept and read back is the same bytes. Not yet on an FM-1.

**Stage 4 is built** (2026-11-30; `tests/adv_test.sh` EUTEST and adveuclid, `tests/adv_euclid.py`): image 567,220 B
(+5,552, 14,344 free), RAM 92,884 B (+48). SEQ goes from THE STEPS to EUCLID and back (THE BARS and RHYTHMS join the
round in their stages); SELECT turns EUCLID and MORE. Also fixed: the message over the strip showed another text
(its number was kept in a byte, and the texts are past 255), on every page since stage 1. The builder's own choices,
open to change: the even spreading is `(i × HITS) mod STEPS < HITS`, the same necklaces as Bjorklund's, starting on
a hit; LOOSE n moves n/16 of the hits (half at 8) a step either way onto an empty step; a variation (OCT+, OCT-, 0 to
99) is the dice for LOOSE and MORE; HOW FULL's eight levels are `EU_DEN` (each hit's HITS in 16 steps: the low hit
from 2, the TICK up to 16) with each hit's own turn (`EU_TURN`, the second and third hits on the backbeat), and with
ALL HITS STEPS, TURN and LOOSE move every lane; the set-aside is the bar in hand and up to three after it (LET IT RUN
ON's 4 bars), in undo's place (64 notes; more says `TOO MANY NOTES HERE TO SET THEM ASIDE`); MORE waits until a lane
has HITS; for the KIT ACCENT is a second even spreading among the hits (124 against 78), GHOST soft hits (34) on
n/16 of the empty steps, REPEATS and CHANCE on n/8 of the hits; for a track MOTION is leaps of up to n notes of the
scale from C4 (only when the bar had no notes: else YOUR NOTES), CHORDS adds the scale's third and fifth on n/8 of
the beats, OCTAVE moves n/8 of the notes an octave (up and down in turn), LENGTH holds each note n/2 steps; a lane
with no rhythm yet is not drawn except the one in hand. Tested: every HITS in STEPS 2 to 32 against Bjorklund's
(558 lanes), LOOSE 1-8 never changing the count, the three named rhythms; HITS 0 gives advstep's song back byte for
byte after a track and the KIT were written over. Not yet on an FM-1.

**Stage 5 is built** (2026-11-30; `tests/adv_test.sh` RHYTEST and advrhythm, `tests/adv_rhythms.py`): image 550,836 B
(+7,696, 30,728 free), RAM 92,948 B (+64). SEQ goes from THE STEPS to the rhythm pages, RHYTHMS first (SELECT: RHYTHMS,
EUCLID, MORE); SEL on letting go opens the SONG tab with its first three rows (the bar's steps, what a step is, what
recording snaps to; swing, the keys and fill come in stage 8). The 26 confirmed rhythms, each tested against its line in
the table above. The builder's own choices, open to change: **a rhythm in 11 or 12 is in triplet eighths**, and the
SONG tab offers 5 to 10 EIGHTHS, 5 to 15 TRIPLETS, 5 to 16 SIXTEENTHS, because eleven or twelve eighths are past the
480 ticks the format allows a bar ("The song head", byte 38; "The bar" above lists them as eighths); laid on a track a
rhythm's lanes go together (D and T, claps and waves), not only its first; on the KIT the lanes go to the low hit (the
lowest SKIN or CLAY), the high hit (the highest other one), the bell (the METAL nearest C5), the wood (the WOOD nearest
E5), the clap (the SNAP nearest D5) and the soft hit (the first HISS), a kind the kit lacks to the high hit; an accent
is velocity 124, a tala's wave 60, the rest 100; the question about the bar comes whenever whole cycles of the rhythm do
not land on the bar's steps (so the 12-triplet bells ask in a bar of sixteenths too), and refused, whole cycles are laid
in time where they fit, else one cycle stretched over the bar; the kit is offered before laying, once per rhythm while
the dish is open; hearing is the rhythm alone at the song's tempo, at least two bars of it, PLAY again stops it; on
RHYTHMS a REC tap lays (it does not record) and REC held half a second gives the bar back; the kits suggested: the bells
BELLS AND SEEDS, Cuba and Brazil WOOD AND SKIN, the Balkans, the Arab rhythms and North India SKIN AND CLAY; the 26 lines
and their German and French are mine. A bar made shorter keeps the notes past its end (not drawn, not played); the test
changes the bar eleven times on advstep's song and every note is the same after each. **Not done in stage 5**: the
sound load of an advanced song, measured on the FM-1 (section 5 asks it of stage 5; the stage table puts the limits with
CHAMBERS, stage 7, and it needs Ben's FM-1 with the stress-test firmware). Not yet on an FM-1.

**Stage 6 is built** (2026-11-30; `tests/adv_test.sh` advbars): image 554,644 B (+3,536, 26,920 free), RAM unchanged. SEQ now goes THE STEPS, THE BARS, the
rhythm pages, in turn. THE BARS as drawn above: five rows, eight bars in view (the view follows the bar in hand), a cell's
letter its pattern and a dot for each of its notes (up to six), a rest a dash, the bar in hand blinking, Rock hopping over
the bar that plays; under the rows the track, the bar, its pattern and the other bars naming it. The builder's own
choices, open to change: the spec gives EDIT on THE BARS two jobs ("the bar's own copy" in the panel, "copies a bar onto
the next" under Recording), so **EDIT tapped gives the bar in hand a copy of its own** and **EDIT held half a second
copies it onto the next bar** (a copy of its own there too, the song a bar longer if it must be, the next bar then in
hand); a copy takes the first pattern of the track that no bar names and that has no notes (none left: `ALL 16 PATTERNS
OF THIS TRACK ARE IN USE`); a pattern no bar names any more keeps its notes and is kept in the song; PRESETS goes from a
rest through A to P. Tested: a note added to pattern A from bar 3 is heard in bars 1, 2 and 3; the copies; kept and read
back byte for byte. Not yet on an FM-1.

**Stage 7 is built** (2026-11-30; `tests/adv_test.sh` EFXPAIRS and advcham, `tests/efx_test.sh` HOLD=10/11): image 555,236 B (+592, 26,328 free), RAM 93,028 B (+80).
FX opens the tabs at CHAMBERS (VOICE, MIX, CHAMBERS, SONG): TO THE CHAMBERS (the track in hand's send, OCT the track),
CHAMBER 1 and ITS LEVEL, CHAMBER 2 and ITS LEVEL, ECHO TIME (1, 2, 3, 4, 6 or 8 sixteenths), ECHO COMES BACK, REVERB SIZE
(1-4), THE WHOLE SONG'S DRIVE; ALGORITHM the rows, PRESETS the value, KNOB 1 the level of the chamber in hand. The
engine (`ac_synth.h`): chamber 1's sound goes into chamber 2 (`sy_efx2`, `sy_efx2_lvl`); with chamber 2 empty nothing
differs from before, byte for byte. Each chamber keeps its own copy of the EFFECTs' small state (`sy_est`, the two slow
waves), which the table above did not list: PHASER, SWEEP, CRUSH, TAPE and GRAINS keep theirs in it, so without the copy
two of them would have fought over it. A change in either chamber empties the short delay and resets every place, as
the stress test's fix did for one; a pair on one memory is never set (the engine also refuses it, chamber 2 waiting).
Tested: all 168 ordered pairs the rule allows (the 13 EFFECTs and none, at levels 8/8 and 5/3, one after another so
every change between them is made), sounding with notes sent whole and in part, in a host build with the address and
undefined-behaviour checks: nothing out of bounds (an unmasked write place, put in on purpose, is caught at once); each
EFFECT at every level in chamber 2 measures as in chamber 1 (`tests/efx_level.py`). The builder's own choices, open to
change: **the send is in eighths**: that much of the track to the chambers and the rest straight on (8, as a new song
has, is exactly the old all-or-nothing send); an EFFECT that uses no shared memory may be in both chambers; the picker
steps over what the other chamber rules out and the line names the last one stepped over; picking PING-PONG or REPEAT
with no track sending to the echo says `PING-PONG NEEDS A TRACK'S ECHO SEND`; the drive is a gain of 1 + n/4 into a
soft round clip, before the knee and limiter that were there; level 0 is no EFFECT (as stage 0 has it). **Not done in
stage 7**: the sound load measured on the FM-1 and the limits set from it. It needs Ben's FM-1 running the stress-test
firmware with an ADVANCED WORST CASE scenario added on the `stress-test` branch, which lives outside `main`; until then
the song keeps 20 voices and no pair is barred for load. Not yet on an FM-1.

**Stage 8 is built** (2026-11-30; `tests/adv_test.sh` advsong and the wide check, `tests/song_share_test.mjs`,
`tests/touch_test.mjs`): image 556,964 B (+1,728, 24,600 free), RAM 93,028 B. **The SONG tab** has all its rows: TEMPO
(40-240; PRESETS a beat a minute, KNOB 1 ten), SWING (50-75 %), KEYS PLAY (the music room's eight scales from a root,
KNOB 1 the root, or ALL KEYS: the 27 as a piano from F3), STEPS IN A BAR, A STEP IS, LENGTH, RECORDING SNAPS TO, SONG IS n
% FULL (how much of the slot it fills: what this page's stage row calls "fill"), SHARE IT (ON THE SAVES PAGE), THE FOUR
CARDS (PRESETS: shown again). **The four cards** (THE RINGS, THE STRIP, BARS AND RHYTHMS, THE TABS) come the first time
the advanced dish opens; seen, they are kept in the save's spare byte `jk.rsv[1]` (0 in every older save, so an FM-1 shows
them once after the update). **Sharing**: on the SAVES page SHARE YOUR SONG (a rock backup's, or the browser's rock's)
gives the `.arcsong` file and its link `…/song/#…` (the format above; 394 B and 556 characters for the test's song); the
song page `web/site/song/` shows who made it and its kind, tempo and FM-ARCAVE version, plays it with the browser game's
own engine alone (`web_song_play`, `web_song_render`: the song's ticks run in the sound, not the game), and offers PUT IT
ON MY ROCK, which goes to the SAVES page with the song; PUT A SONG ON MY ROCK there takes a link or a file, keeps the rock
there now in the list first (AUTOMATIC) and replaces its YOUR SONG only. **Touch**: every screen of it (`docs/TOUCH.md`,
its row); the FM-1's image is the same with and without the touch places, byte for byte. **The wide BIG SCREEN**: the
pages stay in the middle 240 columns (the wide check passes; the sides are the room's plain sides, nothing drawn in them).
German and French for everything. The builder's own choices, open to change: KEYS PLAY's three octaves start at C4 (C
MAJOR PENTA, a new song's, is exactly the keys as before); SWING delays the second sixteenth of each eighth by up to 12
ticks and only in a bar of sixteenths; the card texts were cut short so the French pack still fits its 24,576 B place
(it is at 24,288 B, German 24,097 B: about 300 B left for French, worth knowing before more texts go in); the song page
plays at most a minute; a song made with a newer FM-ARCAVE than the page is put on and said so. Not yet on an FM-1; the
link page and the SAVES page tested in Node and once by hand in a browser.

**Stage 9 is built: held notes by steps** (2026-11-30; `tests/adv_test.sh` advheld): image 558,068 B (+1,104, 23,496 free), RAM unchanged. **Decided (Ben,
2026-11-30):** "When recording in notes or manually putting them in by step it should still be possible to have held
notes. If you're manually putting them in by step it could work by turning the select knob while holding it down makes it
longer. If that's not already in there then it might need to be another step at the end." Recording by playing already
kept a held key's length, and KNOB 1 LENGTH already set a step's note up to 4 bars. **What was built is the nearest
equivalent of "the select knob held down"**: the FM-1's SELECT has no push switch the firmware can read (its matrix,
`firmware/hal/fm1_input.h`: 14 buttons, 27 keys and 7 encoders read as their two quadrature contacts, nothing else), so
**while the key that put a note is still held, SELECT makes that note (or chord) longer, a step a click, or shorter**, and
letting go of the keys moves the step in hand on past the note's end. KNOB 1 stays as it was. The builder's own choices,
open to change: a click is the bar's step (a sixteenth, a triplet or an eighth); a hit of the KIT has its own LENGTH and
says so; a new note put by a key starts as long as the last one put on that track (as stage 2 did). A held note is drawn
as an arc along its ring and a bar on the strip, and where it runs on over the bar line its arc goes on from the top of
the next bar's ring and its bar from the start of the next bar's strip; it is held into the next bar when it plays
(tested: an E4 put on bar 1's last step, 6 steps long, is let go 120 ticks into bar 2). Held notes keep their lengths
when EUCLID or RHYTHMS lay the bar again with YOUR NOTES, in THE BARS' copies and in the save (all tested, the song read
back byte for byte). Found and mended on the way: a copy of its own on THE BARS found no free pattern in a new song (the
bars past the song's end were counted as naming theirs). Not yet on an FM-1.

**Room for the later stages**: the language cut frees nothing in the FM-1's image (the other languages are never in it:
`ac_lang.h`), so it was not made. Ben chose instead (2026-11-30) "Smooth the course": the opening roll's and the race's
land between every sixteenth pixel is worked out from a curve (commit 2382aa2), 24,080 B back.

**Decided (Ben, 2026-11-30): stage 1 now, then the later stages in this order, for v0.30.** Each stage is a commit-sized step: the whole suite and the FM-1 build after it, image, RAM and (from stage 1) the
crystal's reading on the FM-1 reported, and a stop for Ben after stage 1. With NORMAL picked the dish's existing tests
must pass unchanged at every stage.

| stage | builds | done when |
|---|---|---|
| **0, before the release** (can be a job of its own, half a day) | the three reserved numbers; the banner's `MADE WITH A NEWER FM-ARCAVE`; a fixture advanced song (written by a small script from this page's tables) and the keeping tests of decision 3; KNOB 4 as the EFFECT's level with the seventh setting (F6: Ben said yes, before the release) | the tests pass; the fixture's bytes are the same after every route |
| **1, useful by itself** | the choice cards; the advanced dish with THE STEPS drawn (rings, needle, strip) but notes made **by playing only**: four tracks, a SOUND each, and the KIT as the CAVE KIT (ALGORITHM the track, PRESETS its SOUND for now), REC with count-in and click, snap to sixteenths, 1 to 16 bars (OCT), each bar its own pattern, SEL held with a key to mute, clear and undo; `KEEP` into YOUR SONG in layout 1 and read back; the jukebox plays it; START FROM YOUR SONG; the voice limits; the crystal | a 16-bar piece on four tracks and the kit can be recorded, kept, heard from the jukebox list in the cave, survives a restart and a rock backup. Ben plays it |
| 2 | step editing: the step in hand, PRESETS the pitch (the KIT: the hit, on eight rows), notes put by keys while stopped, chords, KNOB 1-4 (LENGTH, LEVEL, TONE, CHANCE), REPEATS, micro timing, snap to thirty-seconds, triplets, nothing (SEL held + SELECT on THE STEPS) | every field of the event table is set from the panel and heard |
| 3 | **THE KIT**: the eight hits' nine values, the six ready kits, STOPS and STAYS DRY; with it the tabs VOICE and MIX for the tracks (TONE, OCTAVE, MOVE, ATTACK, RELEASE, DRIVE, LEVEL, PAN, the ECHO and REVERB sends, plays, muted, alone) | `tests/sound_level.py` extended over a track's settings and a hit's; a kit changed, kept and read back is the same bytes; a tuned hit measures at its pitch |
| 4 | **EUCLID and MORE**: the four knobs, a hit or ALL HITS, the three ways a cycle meets the bar, a track's notes (yours, or from the scale), the pattern given back, OCT+ and OCT- | a test writes out every HITS in STEPS from 2 to 32 and compares each with the even spreading worked out independently (tresillo, cinquillo and the 7-in-12 bell among them); LOOSE never changes the count; HITS 0 gives the bar back byte for byte |
| 5 | **RHYTHMS and the bar**: the rhythms the table marks as confirmed by two sources (26 today; the other seven only once they are), the browser, hearing and laying one, the kit it offers, a bar of 5 to 16 steps in three step lengths | every rhythm's laid notes compared with its line in this page's table; a bar changed and changed back loses no note |
| 6 | THE BARS: patterns named by bars, a rest, a bar's own copy, copy onto the next, play from a bar | a pattern changed is heard in every bar that names it |
| 7 | CHAMBERS: the send's level, two chambers with levels and the sharing rule (with the bounds test of "the chambers"), echo time and return, reverb size, the song's drive; the stress scenario; the limits set from what the FM-1 measures | `tests/efx_level.py` over every effect at every level and the allowed pairs; Ben's FM-1 reads at most 70 / 80 |
| 8 | the rest of the SONG tab (swing, the keys' scale, fill); SHARE YOUR SONG, the link page and PUT A SONG ON MY ROCK on the site; the help cards; German and French; touch (`docs/TOUCH.md`); the wide BIG SCREEN (`docs/WIDE.md`) | a song goes from one rock to another by a link |

Stage 1 writes the whole format (head with the bar, tracks, the KIT's 64 bytes, layout 1) even though its panel sets
only some fields, so no later stage changes what a kept song looks like. The order puts Ben's wishes of 2026-11-30
(the KIT, EUCLID, RHYTHMS) before THE BARS and the chambers; until stage 6 each bar is its own pattern and the song's
length is set with OCT on THE STEPS.

## Open points for Ben

1. ~~The size of a piece~~ **Decided (Ben, 2026-11-29): yes**, 1,904 bytes in YOUR SONG's slot, about 260 to 395
   notes with repeated bars free (decision 1).
2. ~~F6~~ **Decided (Ben, 2026-11-29): yes, before the release**: KNOB 4 as the EFFECT's level and the copy-chorus
   gone. It is part of stage 0.
3. ~~Six tracks with a KIT, or four~~ **Decided (Ben, 2026-11-30): four normal tracks and a deep editable KIT**, with
   Euclidean rhythms as JIANT has them and rhythms from a handful of traditions.
4. **CRYSTAL ROAD's YOUR SONG card** while an advanced song is kept: the last normal take (as specified, no work), or
   the advanced song's track in hand as the road (a later job).
5. **The words**: NORMAL and ADVANCED on the cards; THE STEPS, THE BARS, VOICE, MIX, CHAMBERS, SONG; KIT, the hits'
   and kits' names, MADE OF and its eight materials; TURN, LOOSE, MORE, HOW FULL on the Euclid pages; whether the
   advanced screen gets a name of its own.
6. **Work not yet kept is lost when the FM-1 is switched off.** The dish asks on the way out, but a flat battery does
   not. Keeping a draft automatically would write the flash often; proposed: no.
8. ~~Which traditions~~ **Decided (Ben, 2026-11-30): "Yes, these six"**: West Africa, Cuba, Brazil, the Balkans, Arab
   rhythms and North India. Which rhythms within each is still my list of 33 and still unchecked (point 9).
9. **Who checks the rhythms.** Checked against published notation on 2026-11-30: 26 of 33 confirmed by two sources, 7
   still weak or missing (SHIKO, GAHU BELL, FUME FUME BELL, SAMBA, BAIAO, SURDO, AYYUB). **Decided (Ben, 2026-11-30): those seven are left out
   until confirmed.** Still open: a player of each music hearing the 26 that stay.
10. **The image.** With the KIT, EUCLID and RHYTHMS the build is 2 KB to spare to 6 KB short after O28
    ([budgets](#5-budgets)). Which of the four things that can give way Ben would rather lose, if it comes to that.
11. **The bar in other lengths** (7, 9, 10, 11, 12): it is what the Balkan and Indian rhythms need, and it reaches
    into the dish's drawing and the format. Without it those two groups would be stretched into 16 and lose their point.
7. ~~Stage 0 before the release~~ **Decided (Ben, 2026-11-29): yes, all of stage 0 before the release.** ~~The rest
   after, as an update.~~ **Changed (Ben, 2026-11-30): stage 1 and then the later stages, one at a time, for v0.30.**

## What is unmeasured or untested

- Every cost in section 5 except the three measured free figures is an estimate.
- The sound load of an advanced song is derived from the stress test's tables, not measured. Stage 5 measures it.
- The 33 rhythms were written from memory and then checked against published notation, not against players: 26
  confirmed, 5 on one source or on sources that differ, 1 corrected, 1 not found (the table says which). The Euclid picture on the mock was checked by writing its beads out
  (3 in 8 gives `x..x..x.`, 5 in 8 `x.x.xx.x`, 7 in 12 `x.x.x.xx.x.x`: each the even spreading, the last two a
  turn away from the forms in the table).
- The KIT's hits are described, not heard. Whether eight materials from the present waves make a kit worth tuning is
  the first thing stage 3 has to show.
- Nobody has played the panel. The mock screens use a stand-in font, wider than the game's; real texts have to be
  fitted in the build.
- That a 2,600-character link survives the messengers people use was not tried.
- The claim that the first release keeps an unknown song safe rests on reading `mystic_profile.h` and
  `ac_profrec.h`; stage 0's tests are what proves it.
