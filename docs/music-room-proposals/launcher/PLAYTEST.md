# THE LAUNCHER: the playtest (branch `launcher-test`, a test to keep or throw away)

Only the core: keep the last bars of an instrument as a slab, launch it, send it back to live. Slabs live in RAM and
are **gone when you leave the game** (nothing is saved). Playing together turns the launcher off.

1. Open the test site (launch config `fm-arcave-launcher`, port 8853), go into the music room, let it play.
2. **HOME**: ALL FOUR. Each box has four small slot marks on its inner edge; the bottom row's 16 keys are those slots
   (ROOTS 1-4, THE GEODE 5-8, MUSHROOM RACK 9-12, CRYSTAL SEAM 13-16).
3. **REC**: the chosen box's empty slots blink red, KEEP LAST 2 BARS (PRESETS: 1, 2 or 4). Press one of its keys: the
   last whole bars it played are now a slab there. REC again or HOME: not now. A full slot asks once; the key again
   keeps over it. REC held + a key wipes that slab.
4. **A slab's key**: it blinks, and on the next bar line the instrument turns to stone (grey box, the slab on a strip,
   a line moving along) and plays the slab round. **The same key again**: live on the next bar line.
5. Another slab of the same instrument swaps on the bar line; an empty slot only blips. PLAY, knobs, SELECT as before;
   the knobs of a stone instrument change its world underneath, heard when it comes back.

Listen for: does a 2-bar slab loop without a bump at the seam? Does the stone and back feel like one instrument, or
like a tape cut in? Is 2 bars the right default? Does going live again pick up sensibly, or jarringly (the world goes
on exactly from where it stood)? `playtest.m4a` beside this page is the scripted session the test plays
(`tests/scripts/launcher.txt`): keeps at 9.9-12.3 s, stones at 15.3, 19.6, 24.0, 28.4 s, live again at 34.9, 37.1,
43.6, 45.8 s. Its events are in `playtest-events.txt`.
