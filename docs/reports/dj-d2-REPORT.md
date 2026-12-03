# D2: DOUBLE JUMP's unlock scene, version 2 (stage report)

Branch `dj/d2` (worktree `fm-1 arcave/FM-ARCAVE-d2`), from `main` at 0579871. `main` had not moved, so nothing to merge. Nothing pushed, nothing tagged.

Ben, 2026-12-03: "The sub text of the double jump screen needs to be bigger. Overall the whole animation could be even
more exciting with you getting first a queue to turn a knob similar to the well and that slowly zooms in with energy and
power building in toward the rock, background fading while music is rising and then when you're close in it triggers
the exciting double jump animation before giving back control to the player."

## What is done

The whole scene is in `firmware/src/arcave/ac_dj.h` (from "the cutscene"); `ac_cave.h` runs it. Described in
`docs/DOUBLE-JUMP.md` "The cutscene".

1. **The cue.** Rock held, shimmering faintly; TURN A KNOB / TO POWER UP (new text `T_DJ_CUE`, after `T_DJ_HOW2`, in all
   six languages) in the well's box and size, by him, with the well's turning knob under it. It waits as long as it
   takes (tested 21 s).
2. **The charge.** Every knob but ALGORITHM, as at the well. 24 clicks fill it, never faster than 2.8 s (a steady turn:
   3.3 s). The camera closes in to 2.5x, streaks of light stream in (8 to 30, faster and longer), a ring, sparks past
   half, a growing glow, the cave darkening; a wind (the rumble) rising and brightening and a note climbing a scale,
   quicker and louder; the tune ducks under it. Stopped: held 600 ms, then eased back toward 2/3 (never to nothing). The
   cue fades once it is under way; the knob stays faint.
3. **The burst.** A push to 3x, flash, three rings, sixteen turning rays, stars, a shake, big chime + boom + crash; a big
   hop, then near its top the second jump bending toward the cave's middle (knob 150 in the boost, D1's was 60) with a
   ring, a star trail and a run of sparkles; a spray of stars on landing; the camera opens out over 2.1 s; the banner and
   the jingle; his again at 5.5 s.
4. **The banner** laid out again: its two lines one size larger (2 at SMALL, 3 at MEDIUM), wrapped evenly, the box at most
   192 px tall so Rock stays in sight.
5. **The zoom:** `gzoom`, which the cave already uses at the well and the music room's door: one in-place pass over the
   picture (a read and a write a pixel). The streaks, cue, rings and banner are drawn after it, sharp.
6. Skip, once, save: as D1 (PLAY or a key after the first second; one play; same bytes and flags). New: it counts as seen
   from the burst on; left before the burst it starts again.
7. **Touch / COMPUTER KEYS:** the drawn knob is a `TCH_RING` on KNOB 1 (as the well's); no ground to push during the cue
   (a tap would skip). HUD: `cave:double-jump`, PRESETS: POWER UP, tipped while the cue is drawn, PLAY: SKIP, no keys;
   `cave:double-jump:burst`, PLAY: SKIP. COMPUTER KEYS: the arrows turn knobs, as at the well.
8. The second jump itself: unchanged.

## Choices Ben did not make (mine or the lead's; say if wrong)

- Cue wording: TURN A KNOB / TO POWER UP.
- Any knob but ALGORITHM charges (the well's rule); turning either way counts.
- Eases back toward 2/3 of the charge at the stop.
- The zoom point is under Rock, so he rises toward the middle as it closes in.
- Seen from the burst on (the lead: "leaving before the burst starts the scene again").
- The first hop is a big one, the second at about 400 ms; the bend toward the cave's middle.
- **LARGE text:** the lines stay at 3 (as before): one size up does not fit 240 px with Rock in sight in any language.
- **Dutch title** changed from DUBBELE SPRONG! to DUBBELSPRONG!: the old one only fitted at size 2, below its lines.
- The film has one mark that is not the game's: a small KNOB 1 badge in the corner while the knob turns.
- The knob kept faint after the words fade, so a player (and a touch player) knows where to keep turning.

## Tests

`tests/dj_test.sh` (all green): the old cases (not unlocked anywhere, the second jump and its bend, the race back, the
music room, three machines, a machine on two ledges once, a title left, Ben's 0.30 save, a save with three bests, the
note's level), and new:

- no knob for 21 s: the cue waits, no charge, nothing proceeds;
- KNOB 1 clicked 1.5-3.2 s, stopped to 5.2 s, again: charge 572 at the stop, held 572 for 600 ms, eased to 438 (2/3 is
  381), then the burst, the end, and a second jump in play after it;
- a steady turn reaches the burst in 3.24 s; a fast spin no sooner than 2.8 s;
- the third machine unlocks it, the cutscene waits with no knob, the save says unlocked and unseen, the next run starts
  it again; with KNOB 2 turned it plays to the end and saves flags 3; the next run has none.
- **Mutation:** the wait broken (a click every frame without a knob): the test failed ("the cutscene went on with no knob
  turned"). Reverted.

`tests/hud_ctx_test.mjs` (all passed): the cue's context and tip, the ring place and no ground; a finger round the ring
charges him to the burst; then the cave. New test export `web_dj_due` (web_host.c).

Also run (JOBS=2, named): `well`, `well_wide` (the well's knob now drawn by the shared `knob_cue`), `lang_check`,
`touch_test`, `touch_page_test`, `hud_layout_test`, `hud_page_test`: 7 passed, 0 failed. `gen_lang.py --check`: green.

## Sizes

| | image | RAM .data+.bss | pool |
| --- | --- | --- | --- |
| 0579871 (the lead's figure) | 528,028 B of 581,564 | about 93.7 KB | |
| `dj/d2` | 530,908 B (+2,880 B; 50,656 B free) | 93,796 B of 98,304 (the struct +40 B) | 342,200 B |

Browser build `web/emu/build.sh 0.31`: ok.

## Film and stills

`docs/reports/dj-d2/double-jump-v2.mp4`: 23 s, 720x720, H.264 + AAC (one audio track, 44.1 kHz stereo), frames and
sound from one host run (`tests/scripts/djfilm2.txt`, made by `docs/reports/dj-d2/film.sh`). Sync checked: the burst's
loudest rise at 10.52 s, the flash frame at 10.56 s (one frame). Rock arrives from CRYSTAL ROAD's title, the cue waits
3.5 s, KNOB 1 turned, a 2 s pause (the charge holds, then eases), turned to the burst, the banner, then two second
jumps (straight, bent right). Stills: `dj2-cue.png`, `dj2-mid-charge.png`, `dj2-burst.png`, `dj2-banner.png`.

## Not done, untested

- **Nothing has run on a real FM-1.** The zoom's cost a frame is not measured there; it is the pass the well and the
  door already make every frame while they zoom. The sound at the FM-1's speaker is unheard.
- The music under it: the tune is ducked by `sy_music_want` (it only touches the jukebox's tune).
- The emulator page with a real finger, the HUD in FULL SCREEN by hand: only through the Node test.
- The whole suite: not run (the lead's).
