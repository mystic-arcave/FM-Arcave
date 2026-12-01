# THE STEPPING STONES: arranging the music room's loop

> **Replaced (2026-12-01) by THE LAUNCHER and THE PATH: see [LAUNCHER.md](LAUNCHER.md).** The room's one shared loop is
> gone, and SEQ at THE POOL now opens THE PATH, which keeps this page's screen and controls but holds slots (slabs and
> ambers) instead of the loop's bars. A save's stepping stones (ver 1) load as no path. This page stays as the record of O25.

Ben (2026-11-27, O25): "The music room needs an editor for the loop. I want to be able to move around sections of
loops taken from the individual instruments. This should be a whole separate menu for creating loop arrangements when
you press the SEQ button from THE POOL."

Everything below is my plan (the session that built it), easy to change: the names, the controls, the sizes are each
one constant or one text. Mock: `docs/arrange/stepping-stones-mock.gif` (made by `docs/arrange/mock.py`), and the
real screen from the game's own build: `docs/arrange/stepping-stones.png` (tests/scripts/arrange.txt).

## The picture: the pool's stones, laid out as a path

THE POOL already holds four floating stones, one for each instrument. Its arrangement is the same water seen from the
side: **four channels of water**, one an instrument (ROOTS, GEODE, RACK, SEAM in their colours), and across them a
path of **stepping stones**. Each stone is a **section**: one bar of that instrument's part of the loop, with its hits
shown as glints on the stone. Rock hops from stone to stone along the top as the arrangement plays, so the playhead is
Rock himself, and each stone glows as he lands over it. A gap in the path is open water: that instrument rests there.

## What a section is, and where it comes from

- The loop is 1, 2, 4 or 8 bars (SEQ held at the pool, KNOB 1, as before). Each instrument's hits in bar *b* of the
  loop are **section b** of that instrument. Nothing is copied: a stone says "bar b of my instrument's loop", so
  recording more into the loop changes every stone that carries that bar.
- A channel holds up to **16 stones** (16 bars: the arrangement's length, OCT- and OCT+). A stone carries a bar of the
  loop, 1 to 8, or is open water (a rest). A stone that names a bar the loop no longer has (the loop made shorter)
  stays, drawn hollow, and is silent until the loop is long enough again.
- A stone stays in its own channel: an instrument's section is that instrument's sound.

## The controls (Ben's knob rule, docs/KNOBS.md)

| | |
|---|---|
| SEQ at THE POOL (a tap) | opens THE STEPPING STONES (SEQ held is still the loop's bars and sieve) |
| SELECT | along the path, stone to stone (left and right; the view turns a page at its edge) |
| ALGORITHM | up and down the channels |
| PRESETS | the stone in hand's option: which bar of the loop it carries, or WATER (a rest) |
| PLAY | lift the stone; SELECT carries it along its channel; PLAY sets it down (it swaps with the one there) |
| EDIT | copies the stone onto the next one along (a quick way to repeat a bar) |
| OCT- OCT+ | the path shorter or longer (1-16 bars) |
| SEQ | what the room plays: THE STONES (the arrangement) or THE LOOP; a stone changed turns THE STONES on |
| REC (held) | the path laid again as the loop repeated (each channel bar 1, 2, ... round again) |
| HOME | back to THE POOL |
| The bottom row of keys | key *n*: straight to stone *n* (1-16) |

The loop's old SEQ tap (THE LOOP RESTS / PLAYS) moves into the stones' SEQ: THE LOOP, THE STONES, or (a third tap)
NOTHING, the loop resting. One button, round three choices; the strip at the pool says which.

## How it plays, and how it is kept

- **Playing.** When THE STONES are on, the room's clock runs along the path (its length in bars) instead of round the
  loop; at each step every channel plays the hits of the bar its stone carries, at their place in the bar. Recording
  (REC at an instrument) still goes into the loop as before, at its place in the loop, so the stones that carry that
  bar get it too.
- **Memory.** The path lives with the room (`ar` in `ac_room.h`): four channels of 16 stones, its length, what plays.
- **The save.** A part of the save of its own after FX's (`arr_save_t`, 68 bytes: the save grows from 3412 to 3480 bytes, so, as with FX's part, PLAY WITH MY FM-1 needs the FM-1 and the page on the same version): a save from before it loads with
  no path (the loop plays, as it always did). Playing together, the path is each FM-1's own: it is not sent.
- **The MUSIC ROOM LOOP song.** KEEP AS A SONG at the pool keeps what plays: with THE STONES on, the path written out
  bar by bar (up to 16 bars and 256 hits; more is cut, and said), so the song played in the cave or on another
  firmware is the arrangement; with THE LOOP, the loop as before.

## Touch (docs/TOUCH.md)

Each channel's name at the left is a line on ALGORITHM (a tap goes to that channel). In the channel in hand each stone
is a line on SELECT (a tap goes to it, a drag up or down turns PRESETS: its bar); in the other channels a tap on a stone
goes to that channel. The foot's words are their buttons (PLAY, SEQ, HOME).

## Not done (yet)

Moving a stone into another instrument's channel; stones longer or shorter than a bar; the path shared with linked
friends. Each is a change in one place (`ar_` in `ac_room.h`, `arr_` in `ac_hall.h`) should Ben want it.
