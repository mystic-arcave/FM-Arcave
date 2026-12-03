# DOUBLE JUMP

Ben, 2026-12-03: "After a player has played their 3rd different arcade machines there should be a cool fun cutscene of
Rock powering up and unlocking double jump. This allows any player who has unlocked double jump the ability to do a
second jump. The second jump has a slight boost animation to it and if the player is turning a knob during the
animation it will influence the curve of their jump giving them more arial control."

Code: `firmware/src/arcave/ac_dj.h` (all of it but the save's bytes, `arcave.c` `dj_pack` / `dj_unpack`).
Tests: `tests/dj_test.sh` (suite area `cave`), `tests/dj_level.py`, `tests/scripts/dj*.txt`.

## Unlocking

- **A machine played** is a game started past its title card (`mach_start` in `ac_mach.h`), in the cave, on any ledge,
  built in or loaded. It is counted by the machine's number (docs/MACHINES.md "Machine numbers"), so the same machine
  on another ledge does not count again; REC on its title does not count.
- The **third different** number unlocks it. The cutscene then plays the next time Rock stands in the cave, which is
  as soon as he is back from that machine.
- **Players from before it:** when a save is read, every machine with a best (any mode) or a mode kept counts as
  played. Three of them: unlocked, the cutscene on the next cave visit. Fewer: they count toward it.
- The cutscene plays once; until it has played, there is no second jump.

## The cutscene (about 7.4 s, in the cave)

| ms | picture | sound |
| --- | --- | --- |
| 0-500 | the cave dims round Rock; he comes to a stop | the music ducks to a quarter |
| 500-3000 | he shivers, more and more | a low rumble rising |
| 1000-3000 | a glow grows round him; twelve motes of the theme's colours spiral into him | a rising chime, a note every 150 ms; a whoosh at 2800 |
| 3000 | a white flash, a ring and a spray of stars | the big chime and a low note |
| 3400, 3790 | he hops by himself, and at the top hops again with the boost, curving a little | the second jump's note |
| 4200-7400 | **DOUBLE JUMP!** drops in with a bounce, JUMP AGAIN IN THE AIR / TURN A KNOB TO STEER under it | the jingle |

PLAY or any key skips it after its first second. Leaving the cave during it (GLO to the music room) starts it again on
the next visit. Host switch: `DJ=2` (due), `DJ=1` (unlocked and seen).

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
gravity a step). The cutscene's times are the `DJC_` constants beside them.
