# THE LAUNCHER, complete: the morning guide (branch `launcher-test`, nothing merged)

Ben: everything you asked for is built in four stages and plays in the browser. Open
**http://localhost:8850/launcher/emu/** (the test site; launch config `fm-arcave-launcher` on 8853 serves the same
folder). The whole design is written out in `docs/LAUNCHER.md`; this page is what to press.

**Before you play, one warning about saves.** The test site shares its browser save with every other site on
localhost:8850. The first time this build opens your music room it turns it into the new format (ver 4): your old loop
becomes a slab in slot 1 of each instrument (that is the old-room rule, decision 10). An **older** build opening that save
afterwards does not know ver 4 and starts the room as new. If your room on 8850 matters, keep a copy first (SAVES page).

## Try it, in this order (in the music room, about 110 BPM)

1. **HOME**: ALL FOUR. Every box has four small slot marks; the bottom row's 16 keys are those slots (ROOTS 1-4,
   THE GEODE 5-8, MUSHROOM RACK 9-12, CRYSTAL SEAM 13-16). Keys act as you **let go**.
2. **Keep a slab.** Let it play a few bars. **REC**: KEEP LAST 2 BARS (PRESETS: 1, 2 or 4), the slots that would take it
   blink red. Tap **key 1**: ROOTS' last 2 whole bars are a slab in slot 1. Do the same for CRYSTAL SEAM (REC, key 13).
3. **Launch.** Tap **key 1**: it blinks; on the next bar line ROOTS turns to stone (grey box, its slab on a strip, a
   line going along) and plays the slab round. Tap it again: live on the next bar line, its world going on from where it
   stood. Listen at the seams, and to the SEAM (its old flam at the loop point should be gone).
4. **An amber.** Choose THE GEODE (SELECT). **REC, REC** (KEEP AN AMBER, amber line), tap **key 6**: its knobs are kept.
   Turn its knobs somewhere else. Tap **key 6**: on the bar line the knobs travel back there over one bar, the GEODE
   live all along.
5. **A scene.** With ROOTS on its slab and the GEODE at its amber: **hold top key 1** (the first black key) a second:
   SCENE 1 KEPT. Change things (ROOTS live, the SEAM's slab on). **Tap top key 1**: all four go back on the bar line.
6. **Write THE PATH.** **Hold REC a second** (no key): WRITING FROM THE NEXT BAR LINE. Launch a few things over 3-6 bars
   (slabs, an amber, back to live). **REC**: THE PATH WRITTEN; it plays round from the next bar line, Rock hopping along.
   Launch something by hand while it plays: that instrument does what you say until the path changes there.
7. **Tidy THE PATH.** HOME, HOME (the room), go to THE POOL, **SEQ**: the path. PRESETS sets a cell (water, slot 1-4),
   PLAY lifts and sets down (swap), EDIT copies onto the next, OCT- OCT+ its length, **ARP** on a drop: JUMP or GLIDE,
   SEQ: plays or rests. EDIT (the pool's menu), KEEP AS A SONG: the path's stones as the MUSIC ROOM LOOP.
8. **Open a slab.** In ALL FOUR **hold key 1** a second: ROOTS' slab fills the screen. KNOB 1 and 2 trim it, KNOB 3
   shifts it by 16ths, KNOB 4 moves it up the scale, SELECT a hit and PLAY drops it, OCT+ doubles (half speed), OCT-
   halves. If it is playing you hear each change at once; turning a knob back undoes it. **Hold REC** a second: CLEAR
   THE SLOT. **HOME**: done.
9. **WHEN TO SWITCH**: GLO, MUSIC ROOM, the line WHEN TO SWITCH: BAR LINE, BEAT, AT ONCE. Try BEAT with step 3.
10. **The cap.** Keep 4-bar slabs of ROOTS until a keep is refused: SLOTS FULL: n HITS, m FIT. Keeping shows ROOM FOR n
    MORE HITS. Clear one (REC held + its key, or CLEAR THE SLOT).

`playtest.m4a` / `playtest2.m4a` are the scripted sessions (steps 2-3; and 2-6) as the test plays them, with their
events in `playtest-events.txt`, `playtest2-events.txt`; `playtest3-events.txt` is the old room, the editor and BEAT.

## The twelve decisions: what happened

All built as written, except: **(7)** the FM-1's top row has 11 keys, so there are 11 scenes, not 16. **(12)** German and
French did not fit: the French pack had 213 bytes left in the FM-1's 24 KiB language place, and every new numbered text
costs 2 bytes in every pack even untranslated, so ~100 launcher texts overflow it before a word is translated; shortening
cannot fix that. The launcher speaks English, like the rest of the room's screens. Lessons are translated by their
English, so the four lessons I rewrote (REC, the quick mix, the pool's keys, THE PATH) lost their German and French and
the six new topics are English. **(2)** One cap, the same on FM-1 and browser: about 290 hits in all sixteen slots,
because the slots live in the old loop's 1,538 save bytes and the FM-1's save sector and flash are otherwise full.

## Every decision of mine beyond the twelve

- Slot keys act as they are let go (so a hold can open a slab); scene keys the same.
- While keeping, a key keeps for its own instrument, not only the chosen box's; keeping ends after one keep; keeping is
  refused when nothing was heard, and while that instrument plays a slab (its world is stone).
- The last bars: one ring of 512 hits shared by the four (about five bars at the room's default density). If the ring
  lost some of the asked bars, the keep takes the whole bars it still has and says TOO BUSY: ONLY n BARS KEPT.
- A held sound crossing a slab's end is cut there. Hits are packed: velocity to the nearest 4, held lengths to 32nds.
- An amber keeps the knobs, LFO, ENV, SEQ/ARP settings, LFO rate and on, ARP and SEQ on, octave; not the layout or
  PRESETS. Five things switch at once, twenty travel. A knob turned while travelling stays put.
- Back to LIVE by the same key, the pool's LIVE key and the path always wait for the bar line; WHEN TO SWITCH covers
  launches by hand and scenes.
- Pressing a waiting key again cancels it. An empty slot's key: a blip. A slab plays only while its instrument's PLAY is on.
- REC held + a slot key clears it (as well as CLEAR THE SLOT in the editor).
- The pool's fourth key of each stone (was WIPE ITS LOOP) is LIVE. The pool menu's WIPE THE LOOP is CLEAR ALL SLOTS;
  LOOP BARS and SIEVE are gone. ROOM AS NEW also clears the slots.
- A scene keeps an instrument's amber only if its knobs are still exactly at it; else LIVE. A scene whose slot was
  cleared since sends that instrument live.
- THE PATH: ARP turns JUMP/GLIDE; a gliding drop travels over the water bars before it (no water: over its first bar);
  the path rests while being written; writing stops itself at 16 bars; COUNT-IN clicks writing in; REC held at the path
  screen clears it to water. KEEP AS A SONG writes only stones (drops and water are live worlds).
- The editor: every change is from the slab as opened (knobs back = undone); half/double is speed, not cut/repeat; a
  trim that is not whole bars loops at its own length; opening an amber does nothing.
- Playing together: the launcher rests (every instrument live) rather than playing slabs only one FM-1 hears; the old
  loop's link messages are ignored. Four linked FM-1s share everything they did except the loop.
- HOW IT WORKS: six launcher topics in every list (instruments and pool).

## Fixed after your first play (2026-12-01)

- **THE POOL's HOW IT WORKS froze on AN AMBER** (and on every launcher topic from the pool's list). The caption looked
  up an instrument's name for every lesson but the shared and pool ones, so THE LAUNCHER's topics in the pool read past
  the end of the four instruments' table; the browser build stopped there ("memory access out of bounds"), which is
  the freeze you saw. Now only an instrument's own lesson is looked up by its name. A new test,
  `tests/rtall_test.sh`, starts every topic in every list (each instrument's and the pool's, a new room and one with an
  amber kept and a slab playing), goes through each step to its end, and leaves AN AMBER midway with HOME; a game that
  crashes or stops advancing for 3 s fails the run instead of hanging the suite.

## What is untested

- **A real FM-1**: nothing of this has run on one. It builds and fits, with main's jukebox work merged in (14e55b2): image
  576,796 of 581,564 B (4,768 free); RAM 95,540 of 98,304 B; pool 342,200 of 344,064 B. The save is 3,560 bytes (main's
  jukebox knobs added 28; the launcher adds none: its slots use the old loop's bytes). Suite: 327 of 327 passed (with the new HOW IT WORKS test).
- **By hand**: only the scripted sessions have played it; I opened the site and checked it loads with no errors, I did
  not play it by hand. The editor's and the path's screens have been seen only as screenshots in tests.
- **By ear**: whether 2 bars is the right default, how the stone and back feel, whether GLIDE over long water sounds
  good, how half/double sound. Not heard by a person.
- Gliding across several water bars, a scene at BEAT, four linked FM-1s on real hardware with slots kept (the browser
  room test checks four builds: slots stay each one's own, the launcher rests). KEEP AS A SONG from a path is tested
  (the arrange test).
