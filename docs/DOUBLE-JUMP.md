# DOUBLE JUMP

Ben, 2026-12-03: "After a player has played their 3rd different arcade machines there should be a cool fun cutscene of
Rock powering up and unlocking double jump. This allows any player who has unlocked double jump the ability to do a
second jump. The second jump has a slight boost animation to it and if the player is turning a knob during the
animation it will influence the curve of their jump giving them more arial control."

Code: `firmware/src/arcave/ac_dj.h` (all of it but the save's bytes, `arcave.c` `dj_pack` / `dj_unpack`).
Tests: `tests/dj_test.sh` (suite area `cave`), `tests/dj_level.py`, `tests/scripts/dj*.txt`; the touch HUD's part in
`tests/hud_ctx_test.mjs`. Films: `docs/reports/dj-d1/double-jump-preview.mp4` (the first cutscene),
`docs/reports/dj-d2/double-jump-v2.mp4` (this one; `docs/reports/dj-d2/film.sh` makes it).

## Unlocking

- **A machine played** is a game started past its title card (`mach_start` in `ac_mach.h`), in the cave, on any ledge,
  built in or loaded. It is counted by the machine's number (docs/MACHINES.md "Machine numbers"), so the same machine
  on another ledge does not count again; REC on its title does not count.
- The **third different** number unlocks it. The cutscene then plays the next time Rock stands in the cave, which is
  as soon as he is back from that machine.
- **Players from before it:** when a save is read, every machine with a best (any mode) or a mode kept counts as
  played. Three of them: unlocked, the cutscene on the next cave visit. Fewer: they count toward it.
- The cutscene plays once; until it has played, there is no second jump.

## The cutscene (in the cave; v2 after Ben played the first)

Ben, 2026-12-03, after playing the first one: "The sub text of the double jump screen needs to be bigger. Overall the
whole animation could be even more exciting with you getting first a queue to turn a knob similar to the well and that
slowly zooms in with energy and power building in toward the rock, background fading while music is rising and then when
you're close in it triggers the exciting double jump animation before giving back control to the player."

**1. The cue.** Rock stands held, shimmering faintly (a soft glow, a sparkle and a quiet twinkle now and then), and
TURN A KNOB / TO POWER UP comes up by him in the well's box and size, a knob turning under it. Nothing more happens until
a knob turns: it waits as long as it takes.

**2. The charge: the player's hand.** Every knob but ALGORITHM (the jukebox's, as at the well) charges him, a click at a
time; on the touch screen, a finger round the drawn knob (a ring, as at the well).

| | |
| --- | --- |
| how much | a click is 44 of 1024 (24 clicks, a whole turn of a knob, fill it); however fast the knobs spin, it fills at most 1024 in 2.8 s, so a steady turn (a click every 140 ms) takes 3.3 s and a fast spin 2.8 s |
| stopped | it holds 600 ms, then eases back toward 2/3 of what it had (never to nothing); turned again, it climbs from there |
| the camera | closes in on him with the charge, to 2.5 times at full (`gzoom`, below); the point it closes in on is a little under him, so he rises toward the middle |
| the light | streaks of the theme's colours stream in to him from all round, more of them, faster and longer as it fills (8 to 30); a ring round him; past half, sparks crackle off him; a glow grows round him and a sparkle drifts in with each note |
| the cave | goes dark round him, from a little at the cue to most of the way at full |
| the sound | the jukebox's tune ducks (to 3/4 at the cue, under a fifth at full); a wind rises and brightens (the rolling rumble, its level and brightness following the charge); a note climbs a scale with the charge, its notes closer together (230 ms to 70 ms) and louder as it fills; as it eases back they come down again |
| the cue | fades once the charge is past about a quarter; the knob stays, faint, turning faster as he fills |

**3. The burst (5.5 s).** At full charge:

| ms | picture | sound |
| --- | --- | --- |
| 0 | the camera pushes in to 3 times, a white flash, three rings of light going out, sixteen rays turning, a spray of stars, a shake | the big chime, a whoosh, a low boom, a crash of air |
| 0-2100 | the camera opens back out; the cave comes back, a little dim | the tune stays down |
| 330 | a big hop by himself, a trail of light | a hop |
| about 730 | near its top the second jump, with its boost, bending toward the cave's middle; a ring, a shake, a trail of stars | the second jump's note, a whoosh, a run of sparkles up |
| on landing | a spray of stars | a thump |
| 2100-5500 | **DOUBLE JUMP!** drops in with a bounce, JUMP AGAIN IN THE AIR / TURN A KNOB TO STEER under it (below), twinkles round its frame | the jingle |

Then he is the player's, with his second jump. PLAY or any key skips it after its first second (from the cue on). From
the flash on it counts as seen (and is saved); left before it (GLO to the music room, the power off), it starts again on
the next visit. Host switch: `DJ=2` (due), `DJ=1` (unlocked and seen).

**The banner's lines** are a text size larger than the game's prompts (`ts(1, 3) + 1`: 2 at SMALL, 3 at MEDIUM; one
less on the emulator's BIG SCREEN), each wrapped evenly (JUMP AGAIN / IN THE AIR, not JUMP AGAIN IN THE / AIR). The
banner is kept at most 192 px tall, so Rock stays in sight under it: where it would be taller the title comes down a
size first, then the lines. At LARGE text that keeps the lines at 3, the size they were (one larger does not fit 240 px
in any language). Checked in all seven languages at every text size and BIG SCREEN. The Dutch title is DUBBELSPRONG!
(it was DUBBELE SPRONG!, which only fitted at size 2).

**The camera** is `gzoom` (ac_base.h), the well's: the whole picture enlarged in place about a point, one pass over it
(a read and a write a pixel, as the well and the music room's door already do every frame while they zoom). What is
drawn after it (the streaks, the cue, the rings, the banner) is drawn sharp on top.

**Touch and COMPUTER KEYS.** The drawn knob is a ring on KNOB 1 (`TCH_RING`, as at the well), and while the cue and the
charge last the ground is not a place to push (a tap in the air would press a key and skip it). The touch HUD offers
PRESETS: POWER UP (at the left, where the well's LOWER BUCKET is), tipped while TURN A KNOB / TO POWER UP is drawn, PLAY:
SKIP, and no keys; in the burst, PLAY: SKIP (`web/emu/web_host.c` HUD_CAVE 16 and 32, `hud_ctx.js` `cave:double-jump`).
COMPUTER KEYS: the arrows turn the knobs, as at the well (Left and Right the knob last touched, KNOB 1 at first).

## The second jump

- **When:** once a time in the air, after a jump or after rolling off an edge (once the usual 100 ms in which a press
  is still a first jump are over), by the same key press that jumps; touch players get it by the same tap. It comes
  back on landing.
- **How high:** 7/8 of the speed the same key gives a first jump there (about 3/4 of the height). It replaces the
  speed he has: a press while still rising goes from there.
- **The boost:** 350 ms. A ring of air and a puff under Rock, then sparks behind him. While it lasts:
  - the knob that rolls Rock pushes him sideways at up to 640 px/s^2 (four times the cave's own air steering),
  - gravity is halved (he floats a little), so the bend reads.
  After it: the air is as it always was (the cave and the music room: a little steering; the course: none).
- **Measured** (`tests/dj_test.sh`, KNOB 2 turned three detents three times in 200 ms): the cave lands 177 px further,
  the course 189 px; the same turns after the boost: 36 px in the cave (its usual air steering), 0 on the course.
- **Its sound:** a note a scale step above the first jump's key note (on the course, the key's run up the ladder starts
  a step higher), with a soft puff, all at the jump notes' level (`AC_JUMP_VOL`, KNOB 2 at the opening).

## Where

| Place | Second jump |
| --- | --- |
| the cave | yes |
| the course (free play, after the opening) | yes |
| the race back (out of the upper door) | **no**: best times from before it stay fair |
| the controls lesson | no (it teaches the first jump) |
| the music room's floor | yes (its note off with ROCK SOUNDS off) |
| the machines, UNDERSONG | no: their own games |
| scripted hops (the well, the bucket, the door, the course's rescue hop) | no |

## The save

No new part, so the save's length (3608 B) does not change. Spare bytes every save before reads as 0:

| byte | holds |
| --- | --- |
| `is_.rsv[0]`, `is_.rsv[1]` | the first machine's number + 1 (0: none) |
| `is_.rsv[2]`, `mo.rsv[0]` | the second's |
| `mo.rsv[1]` | bit 0 unlocked, bit 1 the cutscene seen |

The third number is not kept: it is the moment of the unlock. A save without the room's places' part (before 0.25)
or without the modes' part reads as nothing played; its bests still count.

## Numbers to tune

`ac_dj.h`: `DJ_BOOST_MS` 350, `DJ_KEEP` 7 (eighths), `DJ_STEER` 480 (added to the air's 160), `DJ_LIFT` 520 (half of
gravity a step). The cutscene's: `DJQ_` (the charge), `DJB_` (the burst's times), `DJZ_` (the camera), `DJ_BANNER_H`.
