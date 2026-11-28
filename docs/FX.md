# FX latched to the beat

Ben's design, 2026-11-27 (prompt O10 in `fm-1 arcave/next-round-prompts.md`): "If you long press FX it latches the FX
on so that the effect triggers on the beat. Tapping FX unlatches." While FX is held: PRESETS and SELECT change which
effect is looping, ALGORITHM an extra glitch (off by default, up to 100), KNOB 4 the volume of the effect's sound,
KNOB 3 and KNOB 2 two qualities of its sound and picture, KNOB 1 its strength and blending. Their states are
remembered. Small helpers pop in at the edges of the frame while a knob turns with FX held; turning them off is a
line in the settings.

The preview, made before the code: [fx/latched.gif](fx/latched.gif) (drawn by `fx/make_gif.py` over a frame of the
course): the wave latched at 112 BPM, FX held and KNOB 3 turned (its helper in at the top right), PRESETS to MOSAIC
(its helper in at the left), FX let go: the helpers go, the latch stays.

Everything below that is not quoted from Ben is my choice; each says why.

## Press, hold, tap

| What the hand does | Unlatched | Latched |
|---|---|---|
| FX pressed | one effect at once, as before (a different one from the last) | nothing yet |
| let go within 500 ms, no knob turned | (done: the effect already played) | **unlatched**: the loop stops |
| held 500 ms with no knob turned | **latched**: the effect chosen with PRESETS now plays as often as SELECT says (every beat at first) | stays latched |
| held, a knob turned (at any time) | the knobs set the effect (below); letting go never latches | the knobs set it; letting go never unlatches |

Why: a hold where a knob turned is for setting, so it must neither latch nor unlatch (Ben's own concern in the
prompt). 500 ms is about where a press stops feeling like a tap; the press itself still fires at once, so a tap feels
as it did. A short click and a lift are heard as it latches (and a falling one as it unlatches), and a small LATCHED
tab sits at the foot of the frame while it is on (part of the helpers: off with them).

While FX is held, the knobs go to the effect only: Rock does not roll, the jukebox tune does not change, a machine's
knob does nothing. Letting go gives them back.

## Whose beat

The game's own clock (`tr_now_q8`, ac_synth.h): the one the jukebox tune, the roll's music, the machines' songs and
LINK all play to. It runs whether or not a tune is playing, at the tempo last set, so there is always a beat; with LINK
on, every FM-1's effect lands on the same beat. Why: one clock means the effect is in time with whatever music there
is, and nothing new has to keep time. The effect runs for one beat each time (its picture and its sound are fitted to
the beat's length), so faster music makes faster effects.

## The knobs, held with FX

| Knob | What | Range, default | Why the default |
|---|---|---|---|
| PRESETS | which of the twelve effects loops (a turn: the next or the one before) | 1..12, BANDS | the stripes: Ben, 2026-11-28 (it was INVERTED, the strobing one) |
| SELECT (O26) | how often the latched effect fires on the clock: EVERY 2 BARS, EVERY BAR, EVERY HALF, EVERY BEAT, EVERY 8TH, EVERY 16TH (a firing lasts that long) | 6 steps, ends stop | EVERY BEAT (as before) |
| ALGORITHM | the glitch: rows torn sideways and a colour channel dropped, more and more often | 0..100, 0 | Ben: off by default |
| KNOB 4 | the volume of the effect's sound | 0..100, 100 | 100 is the level the effects have always had |
| KNOB 3 | the first quality: the effect's size (picture), how long its sound rings (sound) | 0..100, 50 | 50 is each effect as it was |
| KNOB 2 | the second quality: the effect's motion or colour (picture), its pitch (sound) | 0..100, 50 | 50 is each effect as it was |
| KNOB 1 | strength and blending: how much of the effect is mixed over the game | 0..100, 100 | 100 is each effect as it was |

The qualities apply to the one-shot effect too (a tap), so what was set is what is heard either way.

Strength is a blend made in place, pixel by pixel, with what was there (there is no room for a second picture in the
FM-1's memory): the inverted colours, the tint and the bands mixed toward the game; the rows the wave, the shake and
the slide move mixed with the rows as they were; the mosaic's blocks mixed with the pixels under them; the mirror's
half mixed with the half it covers; the burst, the rings and the confetti drawn more faintly.

### KNOB 3 and KNOB 2 for each effect

| Effect | KNOB 3, picture | KNOB 2, picture | sound (all) |
|---|---|---|---|
| INVERTED | how many flashes in the beat (1 to 4) | how much of the frame (from the middle out) | KNOB 3 how long, KNOB 2 the pitch |
| WAVE | how far the rows swing | how many waves down the frame | the same |
| MOSAIC | how large the blocks grow | how quickly they come and go | the same |
| BANDS | how wide the bands | how fast they cross | the same |
| SHAKE | how far it shakes | how often it jumps | the same |
| MIRROR | how much of the frame is mirrored (from the middle out) | which way: up to the middle left on right, past it top on bottom | the same |
| TINT | how strong the wash | which colours it runs through | the same |
| BURST | how far the sparks go | how many | the same |
| GLOW | how bright the swells | how many in the beat | the same |
| SLIDE | how far the frame slides | how fast | the same |
| RINGS | how wide they go | how many | the same |
| CONFETTI | how large the pieces | how many | the same |

Sound, for every effect: KNOB 3 how long its notes ring (a quarter to twice as long), KNOB 2 their pitch (down an
octave to up an octave, in whole tones). Why one rule for all the sounds: twelve sounds with two different knobs each
would be twenty-four things to learn; one rule is two.

## The helpers

While FX is held and a knob turns, a small tab slides in from the edge of the frame nearest that knob on the FM-1:
KNOB 1-4 at the top right (they are at the top right of the FM-1), SELECT, PRESETS and ALGORITHM at the left. Each
shows, in one box of three lines (O26, Ben), the knob's name, what it does here (the effect's name for PRESETS, the step for SELECT) and a meter of its value, and slides out
half a second after the knob stops (O26, Ben; it was 1.2 s). They take no touch and leave the middle of the frame clear.

Off: the settings' new line **FX HELPERS: ON / OFF**, just under START UNDERSONG OVER (low in the list, so every line
players and tests count down to keeps its place; only the version and ERASE EVERYTHING move one down). The
LATCHED tab is a helper too.

## Where it is kept

The game's save, in a part of its own at the end (`svr.fx`, 8 bytes, arcave.c: effect, glitch, volume, the two
qualities, strength, SELECT's step (O26: its last, spare byte, kept as steps from EVERY BEAT so a save from before reads
as every beat), and a byte of flags: helpers off, and "set": a save from before this firmware is 8 bytes shorter,
is read as it was, and gets the defaults). The plan first had the profile's 19 "spare" bytes (`pf.rsv`); building it
showed they are not spare: the rock's record stamps them on every save (ac_profrec.h `pr_stamp`), so the comment there
now says so. Why not the rock itself (ac_profrec.h): the rock is what every Mystic Arcave firmware shares; how this
game's effects are set means nothing to another game. The latch itself is not kept: a switched-on FM-1 starts
unlatched. ERASE EVERYTHING sets FX back to its defaults.

The save grows from 3404 to 3412 bytes. PLAY WITH MY FM-1 refuses a save of another length (docs/LINK.md), so an FM-1
on 0.29 and the 0.30 page ask each other to be updated, as at every size change before.

## Where FX already means something else (kept)

- the music room: every FX there is the room's own (an instrument's strip held, a tap mutes; at the pool the echo);
  the latch is never there, and a latched effect stops on going in
- NAME YOUR ROCK: FX throws the dice
- the settings, the profile's screens, the upgrades, the sheets (HOME, the scores): FX does nothing there, as before
- a loaded machine (mm.h) gets FX as one of its buttons and the effect as before; the latch plays over it like any game

## What is untested on a real FM-1

All of it: the blend's cost per frame on the FM-1's processor (the host and the browser are far faster), the click of
the latch on its speaker.
