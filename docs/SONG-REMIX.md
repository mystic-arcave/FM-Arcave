# YOUR SONG remixes itself

Ben, 2026-12-01: *"I would like it so that the simple song recorded in jukebox begins automatically remix itself after
you've confirmed the song. This is so you don't go crazy hearing the same 2 bars repeated 1000 times. It should be in
an intelligent system that uses the notes captures and the layers captured, maybe even some creative effects being
used sparingly, but it should still remain largely close to the original, and always return at some point to the
original two bars. This is also important so the CRYSTAL ROAD version isn't boring. If someone hasn't recorded many
notes, then there's not much to do, but that's also ok."*

Everything on this page is my design (Claude's); none of it was decided by Ben. The code is `ac_music.h`, "the song's
remix" (`rmx_at`, `RMX_T`).

## What stays as it was

- **The saved song is still the two bars, note for note.** Nothing new is saved: the remix is made from a rule each
  time the song plays, so a song moved to another rock, another FM-1 or an older firmware is the same song.
- **At the dish you always hear the song as recorded**: while it is being stirred, recorded, added to, undone and
  heard before PLAY keeps it. The remix starts once the dish is left.
- UNDERSONG's songs and ADVANCED songs are not remixed: ADVANCED songs keep their own arrangement.

## The form

Each time round the two bars is a **pass**. Every fourth pass is the two bars exactly as recorded, and so is the first
pass after the song starts (plus the pass that was already under way when it started). Sixteen passes, 32 bars, make
the whole form; then it begins again. At 90 BPM a pass is 5.3 s and the form 85 s.

| pass | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| | as recorded | THIN | ANSWER | FILL | as recorded | DROP | LIFT | THIN + FILL | as recorded | ANSWER + DROP | SWELL | FILL | as recorded | THIN + LIFT | ANSWER | DROP + FILL |

The changes, each using only what was recorded:

- **THIN**: the second bar keeps only its notes on the quarters (steps 0, 4, 8, 12 of the bar).
- **ANSWER**: the second bar becomes the first bar answered by itself: the first bar's rhythm again, its pitches in
  the opposite order.
- **DROP**: one layer rests. A layer is the notes of one SOUND (a part added with EDIT in another SOUND is a layer);
  a song in a single SOUND has two layers, its low half and its high half. Only a layer with half the notes or fewer
  rests, so most of the song is always there.
- **LIFT**: one layer goes up an octave.
- **FILL**: the last beat becomes a run up through the song's four highest pitches, rung out, leading into the next
  pass. Each fill comes just before a pass that is as recorded.
- **SWELL**: the effect used sparingly. Once in the 32 bars the second bar's echo comes up three steps (as if KNOB 1
  were turned up), then goes back.

Which layer rests or lifts depends on the song's own notes (a number made from them) and on how far into the form it
is, so different songs do it differently and the same song does it the same way every time.

## Few notes

A change that would leave too little is left out of its pass:

- DROP needs two layers and at least two notes left.
- THIN needs three notes in the second bar, one of them on a quarter.
- ANSWER needs two notes in the first bar with different pitches.
- FILL and the register layers need two different pitches.

A song of fewer than 4 notes is never changed. A song of a few notes mostly comes round as recorded, with an
occasional octave or fill. No note is ever made up: every pitch played is one recorded, or one recorded an octave up,
in its own SOUND and at its own VOLUME.

## Where it plays

Everywhere YOUR SONG goes round outside the dish: the cave's jukebox, behind the machines, and **CRYSTAL ROAD**. In
CRYSTAL ROAD the chart (the notes to play) is made from the same remix, so the road follows it: with 8 bars that is
as recorded, THIN, ANSWER, FILL; with 4 bars, as recorded then THIN. The remix starts again from its beginning each
time the song starts, and each time the dish is left.

## Hear it

[`song-remix/remix.m4a`](song-remix/remix.m4a) is the test song (tests/scripts/remix.txt) after it is kept: a take of
ten notes in GLASS and a part of four in PLUCK over it, at 73 BPM, going round 17 passes (about 1 min 55 s).
[`song-remix/passes.txt`](song-remix/passes.txt) lists each pass and the notes the changed passes play. Make both
again with `docs/song-remix/make.sh`. The test, tests/remix_check.py, checks the same run.
