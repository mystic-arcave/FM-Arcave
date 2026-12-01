# The machines and the music

What a mystic machine can see of the jukebox's tune, what its player can do to it, the three difficulties every
machine can have, and what `MM_API` 2 gives a loaded machine. Built 2026-12-01 as the shared foundation for the
update of NIGHT BLOOM, JUICE WORKS and GLOW CAPS (Ben: "more connected to the music playing ... visually that things
reacting with the beat and melody ... button pressings and knob turnings can do things to the music playing in gentle
creative fun ways ... two higher difficulty settings ... just like CRYSTAL ROAD").

Everything here marked **(guess)** was chosen by the session that built it, not by Ben.

| | where |
|---|---|
| the tap and the nudges | `firmware/src/arcave/ac_mz.h` (data, readers, `mz_nudge`); what each nudge plays: `mus_juke` in `ac_music.h` |
| the modes | `ac_mach.h`, the block "the modes"; the save part `mode_save_t mo` in `ac_slots.h` |
| MM_API 2 | `mm.h` (what a machine sees), `ac_mmrun.h` (the firmware's side), `firmware/machines/test_api2.c` (a worked example) |
| tests | `tests/mz_test.sh` + `tests/mz_check.py`, `tests/mm2_test.sh`, `tests/modes_test.mjs`, the scripts `modes`, `mm2`, `mztune`, `mztrack`, `mztake` |

## 1. The tap: the tune, watched

The jukebox's tune (`mus_juke`) stamps what it plays, as it plays it, in the audio interrupt. A machine's draw code
reads the stamps. Nothing is shared half-written (every field is one word), reading costs a few instructions, and all
of it is 36 bytes of RAM.

The parts: `MZ_KICK`, `MZ_SNARE`, `MZ_HAT`, `MZ_BASS`, `MZ_ARP`, `MZ_LEAD`, `MZ_PAD` (`MZ_N` = 7).
`MZ_LEAD` is the tune's lead line and, on YOUR SONG (track 0), each note of the player's own song. `MZ_PAD` is the
chord, stamped once as it changes (each bar's first sixteenth). The notes a nudge adds to a part are stamped as that
part too (they are heard).

| call | gives |
|---|---|
| `mz_env(part, ticks)` | 256 the moment the part sounds, falling in a straight line to 0 `ticks` later (96 ticks a beat: 48 is half a beat, 24 a sixteenth). `pulse = mz_env(MZ_KICK, 48);` |
| `mz_beat(ticks)` | the same envelope from the clock's own beat. There whatever is playing, and the thing to use for "the beat": SPORE DRIFT has no kick and no snare, OPAL TIDE one kick a bar |
| `mz_note(part)` | the part's note as it last sounded, a MIDI note (the drums: 0) |
| `mz_height(part)` | that note in the part's own range, 0 (low) .. 256 (high): the bass over two octaves from A1, arpeggio and lead over three from A3, the chord over two from A2 |
| `mz_age(part)` | ticks since it last sounded; `MZ_OLD` (0x400000) for long ago, never, or no tune |
| `mz_stamp(part)` | a word that is different after every hit. `mz_new(part, &seen)` is 1 once for each new hit (keep `seen`, a `uint32_t`, in the machine's own struct) |
| `mz_pos()` | where the tune is, one word, 0 when no jukebox tune plays: `MZ_STEP(p)` the sixteenth of the bar 0..15, `MZ_BAR(p)` the bar of its sixteen-bar phrase, `MZ_CHORD(p)` which of its four chords (a bar each), `MZ_REST(p)` its drums are resting (the tune's own rest in bars 12-15, or `MZN_HUSH`), `MZ_TRACK(p)` the tune 0..5, `MZ_ROOT(p)` the chord's root as a MIDI note near C3, `MZ_LIVE(p)` |
| `mz_live()` | 1 while the jukebox's tune is what plays |

How it behaves:

- **Only what is heard.** A part is stamped where its note is started; nothing is stamped with the music faded out.
- **The machine's clock held** (REC's question, HOME, the settings): the tune plays on, and the envelopes follow the
  clock itself (`tr_now_q8`), not the machine's. A held game keeps pulsing with what is heard; nothing jumps when it
  goes on. Do not derive tune visuals from `nb.t0`, `gh_now()` or a machine's `c->beat_q8`: those stand still.
- **Another tune, another tempo** (`mus_set`): every stamp is at once "long ago" and the place 0, so no envelope is
  left over from the tune before; ages are in ticks, so a tempo change needs nothing.
- **Another player than the jukebox's tune** (an ADVANCED YOUR SONG or MY SONG 1/2, which play as `MUS_SONG`; MUSIC
  ROOM LIVE; the lesson's own song while HOME is open): `mz_live()` is 0, every `mz_env` is 0, `mz_pos()` is 0.
  `mz_beat()` still works. Draw so that the picture is alive on the beat alone. *(Not built: stamps from those
  players.)*
- CRYSTAL ROAD and UNDERSONG play the same tune, so the tap runs there too; they do not read it.

## 2. The nudges: the tune, touched

`mz_nudge(which, amount)` leans on one of seven things. The tune reads the levels at its next sixteenth, so whatever a
nudge adds is on the tune's grid and in the tune's own scale (`mus_deg`), and quieter than the part it leans on. A
level falls by `MZ_FALL` (8) every sixteenth by itself: nothing can stay on.

| `amount` | lasts |
|---|---|
| 64 | half a bar |
| 128 (`MZ_MORE`) | a bar; from this level up a nudge adds its second thing |
| 255 | two bars (the most; amounts add up to 255) |

A sensible use: 100-160 for one clear thing the player did (a catch, a serve), 20-40 a frame while something is held
or turned (it climbs to full in a fraction of a second and fades two bars after they stop).

| nudge | what is heard | from `MZ_MORE` up |
|---|---|---|
| `MZN_BASS` | each bass note gets its octave over it, softly; where the bass rests on the last "and" of a half bar it walks to the chord's middle note | it walks on the first "and" too, to the chord's top note |
| `MZN_ARP` | each arpeggio note doubled an octave up on the other side | a note answers itself a sixteenth later where the arpeggio rests |
| `MZN_DRUMS` | the hat on every sixteenth it does not already play, softly (also while the tune's own drums rest) | two quiet strokes close each bar |
| `MZN_LEAD` | a second voice two scale steps over each lead note (a third or a fourth) | its octave as well |
| `MZN_OPEN` | more of the arpeggio and the lead into the echo, and on each beat a soft high note of the chord swelling in | (more of the same) |
| `MZN_HUSH` | the drums rest for as long as it lasts (kick, snare, hat, and `MZN_DRUMS`' additions) | (the same) |
| `MZN_SPARK` | glints high in the tune's scale on the off sixteenths, more of them the higher the level | (more of them) |

On YOUR SONG (which has no arpeggio and no lead line of its own): `MZN_ARP` plays the chord up and down in eighths,
`MZN_LEAD` adds the second voice to each of the player's own notes.

`mz_level(which)` is the level now, 0..255, for the picture (what was just asked for counts at once).

The rules the frame keeps, so a machine need not:

- **Cleared** when a machine is walked up to, when a game starts and when it is over, when the game is held (REC's
  question, HOME, the settings, the profile), when the machine is left, and whenever the music changes (`mus_set`).
- **Only the jukebox's tune hears them.** With another player on, `mz_nudge` does nothing. A song being played on
  CRYSTAL ROAD or in UNDERSONG hears none.
- **Untouched, the tune is the same samples it always was.** The suite's sounds did not change; `tests/mz_test.sh`
  checks it again sample for sample.
- **Gentle** (measured on CRYSTAL STEPS, `tests/mz_check.py`): one nudge at full raises the tune's level by at most
  0.14 dB; all but HUSH mashed for six seconds, +0.7 dB; HUSH takes the drums' 2.4 dB away. Nothing is ever off the
  scale. The suite fails above +2 dB.
- **Voices.** A nudge's notes are short, but each is a voice of the synth's 22 while it rings, and several nudges at
  once add several. When all 22 are busy the quietest voice gives way first (the synth's own rule), which is
  usually what a nudge's note is.

What each nudge sounds like, and its levels, is all **(guess)**: nobody has heard them yet. To change one, change the
`MZ_NOTE(...)` lines in `mus_juke`; keep every addition behind its level so that level 0 stays byte-identical.

## 3. The modes: PEBBLE, ROCK, CRYSTAL

JUICE WORKS, NIGHT BLOOM and any loaded machine whose header says `MMF_MODES` have CRYSTAL ROAD's three
difficulties. The frame does the cards and the keeping; **what ROCK and CRYSTAL change in a game is the machine's
own**. Until a machine reads the mode, all three play the same. PEBBLE must stay the game it was.

What a machine reads: **`mc.mode`**, 0..2 (`GH_PEBBLE`, `GH_ROCK`, `GH_CRYSTAL`), set before its start function is
called and constant through a game. A loaded machine reads `c->mode` (`MM_PEBBLE`, `MM_ROCK`, `MM_CRYSTAL`).

What the frame does (`ac_mach.h`, "the modes"):

- **The start card** (`mach_card` → `mach_modes_draw`): the three names in a row as on CRYSTAL ROAD's card, the
  chosen one boxed, under each open one its best score ("-" for none), a padlock under a locked one, and
  "KNOB 1: DIFFICULTY" (`T_GH_MODE`, the Road's own text) below. BEST under PLAY is the best of the mode chosen.
- **Not on a first visit.** While HOME's box waits over the card (no game played there yet, its HOME never
  opened), the card is as it always was: no modes' line (it would push PLAY's line under the box) and KNOB 1 chooses
  nothing. After the first game, or HOME read, the line is there **(guess)**.
- **KNOB 1** (any of KNOB 1-4, as on the Road) chooses, on the start card and on the card after a game (there: one
  line of the open modes, and not in the first 0.9 s, when the knobs were still the game's **(guess)**). A locked mode
  cannot be chosen (the low blip). Touch: a mode tapped is chosen (`TCH_LINE` on KNOB 1, as the Road's).
- **In a game** the HUD says ROCK or CRYSTAL under the hearts (nothing in PEBBLE).
- **Kept in the save**: the mode last chosen, for each machine by itself; a best score for each mode. PEBBLE's best
  is the one best the machine always had (`best[w]`, `ms.rec[i].best`); ROCK's and CRYSTAL's are in the new part
  (`mo.hi`, `mo.mhi`). `mach_best(m)` reads any of them for the machine on the screen.
- **One rule opens ROCK and CRYSTAL for the whole arcade** **(guess)**: CRYSTAL ROAD's flag (`gh_flags` bit 0, a
  song played to its end) opens them on every machine, and a PEBBLE game on any other machine with modes that
  **pays five tickets or more** sets that same flag (`MODE_OPEN_TICKETS` 4 for the score, plus the one for playing):
  100 points on JUICE WORKS, 32 on NIGHT BLOOM, four times `per_ticket` on a loaded machine. The card then shows NEW
  MODES / ROCK CRYSTAL for three seconds with the Road's chime and whoosh (instead of the game-over notes).
  If a machine's scoring changes, check that five tickets is still "a decent second or third game".
- **The save** grew by 48 bytes (3532 → 3580), as its last part: an older save reads whole and starts on PEBBLE
  everywhere; a mode in a save where nothing is open, or rubbish, is PEBBLE.

Hooks for the two built-in machines, each in its own section of `ac_mach.h`:

| | called | for |
|---|---|---|
| `juice_start()`, `bloom_start()` | by `mach_start`, after the score, state and `mc.mode` are set | zero the game, set `mc.lives`, set up by mode |
| `juice_card(dt)`, `bloom_card(dt)` | every frame a card is up (not while the tickets come out) | anything the machine does on its cards (empty now) |
| `juice_tick`, `juice_draw`, `bloom_tick`, `bloom_draw` | as before | the tap needs no hook: call `mz_env` and friends where you draw |

`mach_per_ticket()` is where a machine's points-per-ticket is (JUICE WORKS 25, NIGHT BLOOM 8).

### JUICE WORKS: what it does with all this

Built 2026-12-01; every choice below is a **(guess)** of the session that built it. Code: `ac_mach.h`, JUICE WORKS'
section (`jw_env`, `jw_tune_draw`, `juice_draw`, `juice_tick`, `jw_ticket`, `jw_serve`).

**Each juice is a part of the tune**: juice 1 (pink) the bass, 2 (white) the arpeggio, 3 (green) the drums, 4 (blue)
the lead (`JW_NUDGE`).

| the tap, in the picture | |
|---|---|
| a tank | its glow swells and its juice lifts as its part sounds (`jw_env`; the drums: kick, snare, a little of the hat) |
| bubbles under each tap | every note of the part is a bubble in its juice's colour rising from the counter, as high as the note is (`mz_height`); the bass big, the arpeggio small, the lead a ring that widens, the kick low and big, the hat high and tiny. Twelve at once (`jw.bub`), a beat and a half each, behind the stream and the glass |
| the main pipe | each bass note is a gulp running along it, left to right |
| the glasses | the juice in them slops to one side on the kick (the clock's beat when the tune has no kick), the other side each beat |
| the floor and the cellar wall | the band under the counter and the wall's slow bubbles take the chord's colour (one of the four juices) and breathe on the beat |
| no jukebox tune to watch (`mz_live()` 0) | the four tanks take the clock's beats in turn, a bubble rises under the tank whose beat it is, the glasses slop, the pipe gulps and the wall breathes on `mz_beat()` |

| the hands | the nudge | shown |
|---|---|---|
| a tap open (KNOB 1-4), glass or no glass | its part leaned on while it runs: a trickle keeps the level under `MZ_MORE` (96), a pour 176, a gush 255 (`JW_LEAN`); it fades after the tap is closed | a halo over the tank, thick from `MZ_MORE` |
| a drink served | `MZN_SPARK` (100, more with a run of them); a PERFECT one `MZN_OPEN` 160 as well | glints on the wall; the sparkle and the ring at the top |
| SELECT turned (a stir) | `MZN_OPEN`, 48 a click | a ring at the top, between the drops and the score; the floor's band brighter |
| ARP (a shake) | `MZN_ARP` 150 and `MZN_SPARK` 70, a soft rattle | every glass slops for half a second; the halo over tank 2; glints |
| SEQ held (a hush) | `MZN_HUSH`, for as long as it is held and half a bar after | a rest sign at the top; the tanks' glows dimmed |

ARP and SEQ breathe on the FM-1 while a game is played. Nothing here scores or costs anything. ALGORITHM still
changes the jukebox's tune, as before.

**The modes.** PEBBLE is the game as it was: the same orders from the same seed, the same patience, tolerance and
points (`juiceidle`, `juicetune` and `table` hold it there).

| | PEBBLE | ROCK | CRYSTAL |
|---|---|---|---|
| drops | 5 | 4 | 3 |
| drinks | one juice; two after 3 served, three after 12 | two juices from the first order (3 in 4), three after 4 served | three juices from the first order (3 in 8), nearly never one |
| patience | 42 s falling to 20 s, +9 s a further juice; the first two mixed drinks twice that | three quarters of PEBBLE's, nothing doubled | five eighths |
| a new order | every 8.5 s falling to 3.8 s | 7.25 s to 3.3 s | 6 s to 2.8 s |
| a fill may be off by | 0.72 of a part | 0.53 | 0.375 |
| new | | a drink of one or two juices may be wanted twice (one order in four): "x2" on the ticket, each glass pays, the ticket stays (with a third of its patience given back) until both are served; such a ticket waits half as long again | the same for one order in two, a single juice maybe three times ("x3"); every other order has a half part in it, its line between two marks |
| points | 10 a juice, +10 PERFECT, up to +10 for speed, up to +10 for a run | twice | three times |

With nobody playing a game ends by itself after 95 s (PEBBLE, as before), 84 s (ROCK), 62 s (CRYSTAL).

**What opens ROCK and CRYSTAL** is unchanged: 100 points in PEBBLE. PEBBLE's scoring is unchanged, a first drink
pays 26 to 30, so that is four drinks with fewer than five spills: a decent second or third game.

Tests: `juicetune` (`MZ=1`: each nudge arrives), `juicerock`, `juicecrystal` (`JMODE=1|2`, a test switch of
`tests/run_arcave.sh`: the game is played in that mode whatever is open), `juiceidle`, `juiceidle_rock`,
`juiceidle_crystal`. The host build says each order (`juice: order 1: 2 juices, 0.1.0 of 6.6.0 half parts, x2, waits
57375 ms`: the juices 0-3 from the bottom, their half parts), each drink served and each glass refused.

## 4. MM_API 2: what a loaded machine gains

All added at the end of `mm_api_t` and `mm_ctx_t`; a machine whose header says 1 never sees them and runs as before
(GLOW CAPS version 2 was that file, sha1 `81f08dc1…`; version 3 is built for 2, section 6).

| | |
|---|---|
| held notes | `h = a->hold(note, wave, vol, attack_ms, decay_ms, sustain, release_ms, echo)`; `a->let(h)`; `a->let_in(h, delay_ms)`; `a->holding(h)` |
| | before a hold: `a->tone(t0, t1, ms, ratio16)` for the waves `MM_FM` .. `MM_SWARM` (FM, string, pipe, voice, five saws ...: `mm.h`), `a->move(rate, del_ms, vib, trem, 0, pwm)` for a vibrato or tremolo |
| the tap | `a->tune_env(part, ticks)`, `a->tune_note(part)`, `a->tune_height(part)`, `a->tune_stamp(part)`, `a->tune_pos()` (read with `MMT_STEP(p)` ...), `a->beat(ticks)`; parts `MMT_KICK` .. `MMT_PAD` |
| the nudges | `a->nudge(which, amount)`, `a->nudge_level(which)`; `MMN_BASS` .. `MMN_SPARK` |
| the modes | `MMF_MODES` in the header's flags; `c->mode` |

Held notes, exactly:

- `hold` returns a handle, or 0 when nothing sounds (twelve are held at most; `vol` is capped at 6000, as `a->sfx`).
- **The firmware lets go everything a machine still holds** when its game ends (`a->over()`), when the game is held
  (REC's question, HOME's words, the settings), when a new game starts and when the machine is left. A loaded machine
  cannot leave a note hanging.
- After any of those **every handle is dead**: `a->holding(h)` is 0 and `a->let(h)` does nothing (a dead handle never
  lets go a later note that took its place). A machine that wants a key that is still down to sound on after REC's
  question asks `holding()` and holds anew.
- The machine's `tick` is not called while the game is held or on the cards, so do not count on a tick to let go.

A machine for `MM_API` 2 on a firmware with `MM_API` 1: the MACHINES page refuses before sending ("This machine needs
a newer FM-ARCAVE than this FM-1 has: update it on the INSTALL page first."), and the firmware itself answers 4, "whole
but not a machine for this firmware", and leaves its own machine on the ledge (`mb_whole`: `api > api_max`).

`MM_API` in a machine's source is the newest. A machine that needs less says so in its line of the catalogue in
`tools/mm_build.py` (a sixth field, the API): it is then compiled with `-DMM_API=1u`. No machine has one now: GLOW
CAPS version 3 is built for API 2 (its `1` is gone from the catalogue, and the `#pragma push_macro("MM_API")` lines
round its `#include` from `ac_slots.h`).

The smallest machine that uses all of it (`firmware/machines/test_api2.c`, in short):

```c
#include "../src/arcave/mm.h"
typedef struct { uint32_t h[MM_NKEY]; } my_t;
static void my_tick(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    my_t *s = st; int32_t k;
    for (k = 0; k < MM_NKEY; k++) {
        if (c->kdown >> k & 1u) { a->tone(120, 30, 400, 32); s->h[k] = a->hold(a->key_note(k) + 12, MM_FM, 2600, 8, 500, 150, 400, 90); c->score += 1 + c->mode; }
        if ((c->kup >> k & 1u) && s->h[k]) { a->let(s->h[k]); s->h[k] = 0; }
        if (s->h[k] && !a->holding(s->h[k])) s->h[k] = 0;      /* the firmware let it go */
    }
    if (c->enc[MME_KNOB1]) a->nudge(MMN_BASS, 128);
}
static void my_draw(void *st, mm_ctx_t *c, const mm_api_t *a)
{
    a->rect(0, 0, 240, 240, c->col[MMC_BG]);
    a->disc(120, 110, 16 + a->tune_env(MMT_KICK, 48) / 8 + a->beat(48) / 32, c->col[MMC_CAP0 + c->mode]);
}
MM_MACHINE(mine) = { MM_MAGIC, MM_API, sizeof(my_t), 17, 1, 0, 0, 1, 3, 40, MMF_MODES, "MINE", MY_HELP, MY_SIGN, my_start, my_tick, my_draw };
```

## 6. GLOW CAPS (version 3): the holding game

`firmware/machines/glowcaps.c`, 8,360 B as a file, 540 B of RAM, MM_API 2, id 16 as before. Ben: "Mix up the gameplay
of GLOW CAPS completely in a way that is taking advantage of the new held note capability ... What's important is
that it's forgiving in the beginning." Everything below is **(guess)**: the session's invention, unplayed by a person.

**The game.** Light gathers on the cave's roof over a cap as an icicle of light, as long as the light will last
(twelve dots a beat); a drop falls from it, and then the light pours on the cap in a thread while the icicle melts.
Hold the cap's key while it pours: the cap opens, rises on its stem, sings its note of the tune (`a->key_note`: no key
is wrong) for as long as it is held, and drinks. A point for every half beat drunk, and 1 to 6 more (the longer the light, the more) for a light drunk
"to the last drop". A key that comes late drinks the rest (and is given a little of what it missed); a key pressed
while the icicle is still growing waits, humming, at no cost. A cap held in the dark hums (a quiet held triangle) and
after a breath falls asleep, grey, until its key is let go: so the hands follow the light, and holding everything
earns nothing. The keys' own lights show the same (glowing: coming; lit: hold now), and so does a row of sixteen keys
drawn in the ground under the caps.

| | PEBBLE | ROCK | CRYSTAL |
|---|---|---|---|
| hearts | 5 | 4 | 3 |
| lights at the start that cost nothing | 8 | 2 | 1 |
| a heart goes when less than this of a light was drunk | a quarter | a third | half |
| "to the last drop" | three quarters | seven eighths | fifteen sixteenths |
| warning (the icicle growing) | 2 beats | 1.5 | 1.25 |
| breath of a cap held in the dark | 1.5 beats | 1 | 0.75, and falling asleep takes a heart |
| a late key is given | half a beat | 3/16 | 1/16 |
| a heart back after so many full lights in a row | 5 | 10 | never |
| every point | once | twice | three times |
| lights drunk before: longer and shorter / two overlapping / two together / a long one / quick drops / a wandering light / one every beat | 4 / 10 / 18 / 26 / 36 / 48 / never | 0 / 0 / 5 / 12 / 20 / 28 / 40 | 0 / 0 / 0 / 6 / 3 / 10 / 18 |
| at once, at most | 3 | 5 | 5 |

PEBBLE begins with one light of three beats on each bar (the first always on the cap beside Rock), and says HOLD ITS
KEY over the first three until a light has once been drunk full (kept: `c->keep[0]` bit 0). A wandering light pours
two beats on one cap and then two on a neighbour (a line along the roof shows the way): held on both as it goes over,
it is "carried", 3 more points. With nobody playing a game ends after 13 lights in PEBBLE (about 31 s), 6 in ROCK, 4
in CRYSTAL. Held exactly for 75 s (the tests' self-play): 550, 1,688 and 2,829 points. The 160 points that open ROCK
and CRYSTAL take about 40 s of exact play, or a second or third game of ordinary play.

**Held notes.** The open voice is `MM_VOICE` (the vowel opening from U to A over half a second, a slow sway), the hum
`MM_TRI`; a cap holds one note at a time and changes between the two as the light comes and goes. After REC's
question or HOME every handle is dead: the game sees `a->holding()` 0 and holds anew for each key still down. Twelve
notes at most; a thirteenth key is silent but still drinks.

**The picture and the tune** (all read from the jukebox's own clock, so it lives on while the game is held; with
another player than the jukebox's tune only the beat is left, and everything marked * moves on that instead):
the caps breathe with the beat*, the ground's rim thumps with the kick*, a glow runs along it where the bass is, the
roof's teeth glint on the snare, the hanging spores glint on the hat* and sink a dot on the kick, two fireflies fly at
the heights of the lead and the arpeggio and flare as each sounds*, and four patches of moss on the far wall are the
tune's four chords: the one sounding is lit and swells as it comes*.

**Touching the tune** (never needed to score; seven glow-worms in the roof, between the hearts and the score, light
with `a->nudge_level`):

| | nudge |
|---|---|
| KNOB 1, 2, 3, 4 | `MMN_BASS`, `MMN_ARP`, `MMN_LEAD`, `MMN_DRUMS`, 44 a click |
| SELECT, ALGORITHM, PRESETS | `MMN_SPARK`, `MMN_OPEN`, `MMN_HUSH` |
| ARP, SEQ, ENV, LFO, EDIT, SAVE | a push of 150 on `MMN_ARP`, `MMN_DRUMS`, `MMN_OPEN`, `MMN_LEAD`, `MMN_BASS`, `MMN_SPARK` |
| SEL | one of the five parts, whichever |
| FX, held | `MMN_HUSH`: the drums rest while it is held |
| a key of the top row | its note an octave up, quietly, and `MMN_SPARK` 70 |
| drinking | `MMN_OPEN`, higher with more caps drinking (56 a cap); a long light drunk: `MMN_BASS` to 140 |
| a light drunk to the last drop | `MMN_SPARK` 110; a wandering light carried: `MMN_LEAD` 140 |

OCT- and OCT+ stay the keys' octave (the firmware's).

**The old best.** A PEBBLE best from version 1 or 2 carries over (the save keeps it by the machine's number). The two
games pay about alike (the old one 10 to 20 a cap, this one about 9 a light and more as lights overlap), so an old
best is a fair mark to beat, and nothing was done to clear it.

## 5. Testing

```sh
web/emu/build.sh dev                                   # the browser build the node tests use (the suite never rebuilds it)
sh tests/run_arcave_tests.sh machines                  # everything about the machines
sh tests/run_arcave_tests.sh mz_test mm2_test modes modeslock modes_test   # only what this document is about
```

Test switches of `tests/run_arcave.sh` added here:

| | |
|---|---|
| `MZ=1` | the tune test's build. The run then reads `NUDGE=1..7` (that nudge leaned on fully at 3 s), `8` (all at once), `9` (all again and again, 3 s to 9 s), `10` (the same without HUSH), and `TAP=1` (every stamp, the place at each bar, what a reader sees of the kick) from the environment. The log says each level's rise and fall and how many notes were added. `MZ=1` alone only logs: use it under your own machine's script to see your nudges arrive (`nudge 1 up (level 128)`) |
| `TSCORE=n` | a game of JUICE WORKS, NIGHT BLOOM or a loaded machine starts with n points (to reach what opens the modes without playing well) |
| `JMODE=1\|2` | a game of JUICE WORKS is played in ROCK or CRYSTAL, whatever is open |
| `GCPLAY=1` (with `MOD=1`) | GLOW CAPS holds its own caps, each exactly while its light pours (`2`: for the second half only; `3`: never letting go). `GCMODE=0..2`: its game in that mode whatever the card says. Its log on the host: `glow caps: light 3 for cap 7, 12 sixteenths long`, `light on cap 7 ran dry, 12 sixteenths of it drunk (full), 5 hearts, 25 points`, `cap 9 fell asleep`, `the light carried from cap 10 to cap 11` |
| `MM2=1` (with `MOD=1`) | the loaded machine is HUM TEST, built for MM_API 2. `MM2=3`: a file that says MM_API 3 (refused) |

The log lines the frame writes on the host: `machine 2: mode ROCK (open), its best 0` at each turn of KNOB 1,
`machine 2: game over in ROCK with 200, bests 204 200 0[, ROCK and CRYSTAL open]` at each game's end (machine 1 JUICE
WORKS, 2 NIGHT BLOOM, 3 a loaded one), `machine: note 57 held (handle 16, wave 6)`, `machine: handle 16 let go`,
`machine: 2 held notes let go by the firmware (the game is over)`.

Things that will move when the three machines change:

- `tests/scripts/modes.txt` waits for a game of NIGHT BLOOM with nobody playing to end by itself (about 14 s in
  PEBBLE; ROCK about 10 s since NIGHT BLOOM's own ROCK, its times moved 2026-12-01). If that changes, move its times
  (its header says which).
- A script that turns KNOB 1 on a card now also chooses a mode once ROCK and CRYSTAL are open, and blips when they
  are locked (`bloom.txt` and `homebig.txt` do: their sound has that blip in it now).
- The image: 563,148 of 581,564 B after this (18.4 KB free; it was 558,540); RAM 93,444 of 98,304 (4.9 KB free; it was 93,236). Three machines'
  worth of new picture and sound has to fit in that. New state belongs in the machine's existing struct where it can.

## NIGHT BLOOM and the music

Built 2026-12-01 on the tap, the nudges and the modes above, all inside NIGHT BLOOM's section of `ac_mach.h`.
Everything here is that session's choice **(guess)**: nobody has played or heard it.

**The idea: each ring is a part of the tune.** Yellow (KNOB 1) is the bass, white (SELECT) the drums, green
(ALGORITHM) the arpeggio, blue (KNOB 2) the lead (`NB_PART`, `NB_NUDGE`). A ring's circle glows as its part sounds,
its knob leans on that part, and a catch on it gives that part half a bar.

What moves with the music (`bloom_music_sky`, `bloom_fireflies`, `bloom_draw`, `nb_part`; none of it is a rule of
the game, all of it follows the transport, so it goes on while the game is held):

| on screen | follows |
|---|---|
| each ring's circle, brighter | its own part (`mz_env`; the drums' ring: hat or snare). On the start card too |
| a soft light in the sky, one of four places and colours | the chord (`MZ_CHORD`), swelling as it changes (`MZ_PAD`) |
| stars glinting, other ones each time | the hat |
| a pink firefly, across the screen as the bar goes, as high as the note, rising and gone in a beat and a half | each note of the lead (on YOUR SONG: the player's own notes) |
| the garden's little flowers (one for each catch): bigger and brighter | the part of the ring they were caught on; all of them lean left or right with the bass, by its height |
| the flower in the middle | the beat, and the bass |
| the beat's breathing holds still | the tune's drums rest (its own rest in bars 12-15, or the hush) |

With another player's song on (`mz_live()` 0) it runs on `mz_beat()` alone: the beat goes out through the rings, one
ring a beat; the light moves a place each bar; four stars glint and a firefly rises on every beat (`BDEAF=1` shows it).

What the player's hands do to the tune (never needed to score, never a penalty):

| hand | nudge | shown |
|---|---|---|
| KNOB 1, SELECT, ALGORITHM, KNOB 2 turned (32 a click: a few clicks last about a bar) | `MZN_BASS`, `MZN_DRUMS`, `MZN_ARP`, `MZN_LEAD` | the petal grows an outer layer while it lasts; a ring that has not joined yet shows as a ghost |
| a spore caught | 64 of its ring's nudge | the same |
| a key played (it plays its note as before) | `MZN_SPARK` 70 | more stars, as small crosses |
| SEQ | `MZN_HUSH` 128: the drums rest a bar (twice: two) | a crescent moon between the hearts and the score; SEQ lit |
| LFO held | `MZN_OPEN` 40 a frame: the breeze, as long as it is held and two bars after | the chord's light grows; LFO lit |

SEQ and LFO breathe in a game ("press me"), and the foot says `KEYS: SPARKLE  SEQ: HUSH  LFO: BREEZE`
(`T_BLOOM_TUNE`, English, Deutsch, Français) for a game's first nine seconds. HOME's lesson does not mention any of it.

The modes (`NB_JOIN`, `NB_FLY`, `NB_ARCM`, `NB_HARD`, `NB_WIND`; PEBBLE is the game as it was, catch for catch:
`tests/bloom_test.sh` holds two games against `tests/bloom_pebble_*.ref`):

| | PEBBLE | ROCK | CRYSTAL |
|---|---|---|---|
| rings join at caught | 6, 28, 58 | 4, 14, 30 | 3, 9, 20 |
| a spore's way in | 7 beats | 6 | 5 |
| a petal's half width | 7000 (38°) | 6200 (34°) | 5400 (30°) |
| every beat brings a spore from | 90 caught | 60 | 40 |
| spores between the beats | as ever | half as often again | twice as often |
| **the wind**: every petal turns by itself, each ring's the other way | none | a click every two beats | a click every beat and a third |
| **disguise**: a spore in another ring's colour, a white diamond round it, its own colour five eighths of the way in (a ring opens round it) | none | none | one in three |
| a catch scores | 1 + combo / 5 | twice that | three times |
| a game nobody plays is over after | 12.7 s | 9.9 s | 9.3 s |

Five petals of life in every mode. Tickets are still one for every 8 points, so ROCK and CRYSTAL pay more. The rule
that opens ROCK and CRYSTAL is untouched (a PEBBLE game of 32 points: some fifteen spores caught in a row, or about
twenty-five with misses).

Test switches added to `tests/run_arcave.sh`: `BMODE=1|2` (every game of NIGHT BLOOM is ROCK's or CRYSTAL's),
`BDEAF=1` (NIGHT BLOOM draws as with another player's song on: the beat alone). Host log lines: `bloom: caught 3 on
ring 0, score 6`, `bloom: a spore reached the flower, 4 petals left`, `bloom: ring 1 joins at 4 caught`, `bloom: a
spore of ring 1 comes in ring 0's colour`, `bloom: over, KNOB 1's petal is 24136 from where it began`.
