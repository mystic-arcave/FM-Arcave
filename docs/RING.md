# THE RING: the FM-1's own screen while the game is on the computer

With PLAY WITH MY FM-1 ([LINK.md](LINK.md)) the game and its sound are on the computer and the FM-1 is in the hands.
Its screen then shows the music and the hands, and nothing else (Ben, 2026-12-10: "beautiful minimalist visualizations
based on the music and player input controls. There can be text popups if an important change is noted from the main
game and relayed to the FM-1"). Film, with the game's sound: [ring/ring.mp4](ring/ring.mp4) (`sh docs/ring/film.sh`).

| the cave's tune | keys held and played | the game's news | the music room |
|---|---|---|---|
| ![](ring/ring-tune.png) | ![](ring/ring-keys.png) | ![](ring/ring-words.png) | ![](ring/ring-room.png) |

## The figure

- **The ring is one bar.** A hairline circle; a light goes round it once a bar of the game's own clock, with a short
  trail; four pips are the beats, each glowing as the light passes.
- **Inside it, the game's music.** Every note the game sounds is a dot where in the bar it fell: low notes near the
  middle, high ones near the ring, loud ones larger. A dot fades over two bars. A tune that repeats puts its dots on
  the same places again and again, so its figure stands still; a tune that changes, moves. A drum (a noise with no
  pitch) is a tick across the ring itself. The middle swells with how much is sounding.
- **Outside it, in white, the hands.** A key is an arc for as long as it is held, the low keys close to the ring, the
  high ones further out; let go, it fades over two bars. A button is a ripple from the middle. A knob shows its dial
  for a moment at the foot of the screen, on its own side as on the panel: SELECT, PRESETS, ALGORITHM at the left
  (white), KNOB 1-4 at the right (the place's colour). Unturned, each is only a speck.
- **The colour is the place** the game is in: amber on the roll and the title, teal in the cave, gold at the lamp,
  pink at the jukebox, green at a machine, blue in UNDERSONG, violet in the music room.
- **Words only when the game has news.** The figure dims and the words stand in the middle for a moment, as large as
  they fit, in the game's language: every banner of the game (NOW PLAYING and the song, SAVED, a secret found, who
  plays what in the music room), the music room's own short notes (what a knob or a key just changed), tickets paid
  out (TICKETS +12), and the name of a place that has one (MUSIC ROOM, JUKEBOX, UNDERSONG, a machine's name). A short
  note stays 1.3 s, the rest 2.4 s; the newest takes the place of one still up.
- At the foot, small, what only this FM-1 knows: SAVED ON THIS FM-1 when a save of the page's is kept, or UPDATE THIS
  FM-1 TO KEEP WHAT YOU PLAY THERE.

All of it is Claude's design; none of it has been seen on a real FM-1 yet.

## THE WAVES, the look the FM-1 has

The look the FM-1 has (Ben, 2026-12-11: he prefers it). THE RING is built only with `-DFMV_RING=1`
(`DINGHY_DEFS` for `./build.sh`, `EMU_DEFS` for `web/emu/build.sh`; both sides must be built alike). The same messages, another figure ([waves.mp4](ring/waves.mp4)):

| | |
|---|---|
| ![](ring/waves-tune.png) | ![](ring/waves-keys.png) |
| ![](ring/waves-button.png) | ![](ring/waves-room-play.png) |

- Hairlines rise from the foot of the screen to the top, one born every eighth of the game's bar and rising 8 px an
  eighth (26 up at once, about three bars). The one born on a bar is brightest and twice as thick, on a beat brighter:
  the music's grid flows upward. They fade in at the foot and out near the top.
- A note of the game lifts the newest line in a soft hill where its pitch lies (low left, high right), loud ones
  higher and wider; a drum makes the line shiver. The line keeps its hills as it rises, so a tune draws a landscape
  rolling up the screen, each line hiding what lies behind its hills. Every line sways a little, more when it was born
  in loud music.
- A key pressed lifts the newest line in white where the key lies; while it is held every new line is lifted there
  too: a white ridge rising. A button sends a swell up through all the lines (0.76 s). A knob shows its dial at the
  foot, as in THE RING. The colour is the place.
- The words are the same, except NOW PLAYING and the songs' names: the game does not tell them (`banner_show` with a
  note).
- Cost over THE RING: image +80 B (538,108 B), RAM +224 B (95,172 B of 98,304).

## While a save comes in

The game saves often, and each save comes back to the FM-1 (about 4,100 messages, two a millisecond by USB). The
FM-1's MIDI ring holds 64, so it used to draw nothing until the save was in: the screen stood still for a second or
two. Now (2026-12-11) the waves go on: between their lines and between the parts of the picture that go to the screen
(`ac_mid`, `fmr_mid` in `ac_remote.h`) the save's bytes and the screen's messages are read on; the first other message
is held and read, in order, after the picture (`link_get`). The pages with no game still draw nothing meanwhile.

## The messages (protocol 7)

Control changes on channel 16, to the FM-1 only, not answered. The page sends them only to an FM-1 whose CC 70 says 7
or more, only while its game is the one being played, and never while a save is on its way to the FM-1 (the FM-1
draws nothing then).

| CC | value |
|----|-------|
| 40-43 | a note sounded: its pitch (a MIDI note). The CC is how loud: 40 soft .. 43 loud |
| 44 | a drum: how loud, 0-3 |
| 45 | the clock: where in the bar it is as this is sent, in 96ths (once a beat) |
| 46 | the tempo, beats a minute / 2 (when it changes, and every sixteenth beat) |
| 47 | the place: the game's scene number (0 the roll and the title, 1 the cave, 2 the lamp, 3 the jukebox, 4 a machine, 5 UNDERSONG, 6 the music room, 7 the cards, 8 ADVANCED) |
| 48 | words follow: 0 news, 1 a short note, 2 a place's name, 3 good news |
| 49, 50 | a byte of them: CC 49 one under 128, CC 50 one of 128 and up, less 128 (UTF-8; a line feed parts the small line from the large one) |
| 51 | their end: how many bytes there were (mod 128). They show only if that is right |

The FM-1 keeps the clock itself between messages (at the tempo told) and moves a quarter of the way to each CC 45, so
a link's unevenness does not shake the light; the first, or one more than a 24th of a bar off, is taken at once. The
game sends at most six notes in 30 ms and never the same pitch twice in that time (a layered note is one dot): about
ten messages a second in the cave, a few dozen in a busy music room. By Bluetooth the page drops notes, drums and
clock messages while the radio still has the last ones to write; words are sent whole or not at all, and wait.

## Where it is

- `firmware/src/arcave/ac_fmv.h`: the figure, the FM-1's side of the messages, and (only in the browser and host
  builds: `FMV_TELLS`) the game's side: `fmv_note` from the synth's `sy_start`, `fmv_say` from `banner_show`,
  `rm_say` and the tickets, `fmv_tick` once a frame (`arcave.c` `fmv_frame`). An FM-1's image has none of the telling.
- `firmware/src/arcave/ac_remote.h`: `fmr_ring` in place of the old picture, `fmv_rx` for CC 40-51, `fmv_knob`.
- `web/emu/web_host.c` (`web_fmv`, `web_fmv_out`), `web/emu/worklet.js` (the `ring` messages), `web/emu/remote.js`
  (`ring()`, `shows()`), `web/emu/index.html`.
- `tests/ring_test.mjs` (in the suite's link area): notes, clock (within a 32nd of the bar), place, keys, knobs,
  buttons, banners and the music room's name; nothing during a save, nothing to an FM-1 of protocol 6.

Cost on the FM-1 (measured, 2026-12-10): image 537,996 B (2,976 B more), RAM 1,008 B more (3,356 B left).
