# THE LAUNCHER: slabs, ambers, scenes and THE PATH

The music room's recording and arranging, built 2026-12-01 on branch `launcher-test` (code: `firmware/src/arcave/ac_launch.h`,
`ac_launch_save.h`; the pitch it follows: `docs/music-room-proposals/launcher/README.md`). It replaced the room's one shared
loop and THE STEPPING STONES ([ARRANGE.md](ARRANGE.md), kept as the record of O25).

Ben chose the launcher (2026-11-30), the word SLAB, the one-state rule with the stone look for a launched box, and that a
knob changes the world underneath a slab. Ben then asked for a complete version "making your best choices"; the twelve
decisions the music-room session wrote down for him are marked **(brief)**, everything else here is the building
session's choice, marked **(mine)**, so it can be overruled.

## One state

An instrument is **LIVE** (its world generating, its box in colour) or **plays a SLAB** (its world stone and still, its
box grey with the slab's strip and a line going along). Never both, and nothing is heard twice. **(brief)**

Gone: the shared loop, REC onto it in an instrument, its sieve and its length, KEEP AS A SONG from the loop, THE STEPPING
STONES. REC at the pool says RECORDING IS IN ALL FOUR; in an instrument it keeps a slab (below, *REC on an
instrument's own screen*). The pool's fourth key of each stone
(it wiped that instrument's part of the loop) is **LIVE**: its slab stops on the bar line **(mine)**.

## Everything happens in ALL FOUR (HOME)

HOME on the room's floor or in an instrument opens ALL FOUR; HOME there goes on to THE POOL, and from the pool to the room
(2026-12-15, Ben). A box whose instrument is not heard (muted, or another is solo) is in black and white.

| | |
|---|---|
| bottom row | the sixteen slots, four an instrument in the boxes' order: ROOTS 1-4, THE GEODE 5-8, MUSHROOM RACK 9-12, CRYSTAL SEAM 13-16; drawn as four marks on each box's inner edge. A key acts as it is **let go**; held with **EDIT** it opens THE SLAB EDITOR (Ben); held a second and let go, nothing **(mine)**. **EDIT** alone (2026-12-16): the keys, both rows, are the chosen instrument's own instead, and the slots' again at the next EDIT; with REC held or while keeping they are always the slots **(EDIT mine, the wish Ben's)** |
| REC | KEEP LAST n BARS, PICK A SLOT (red); **REC again**: KEEP AN AMBER, PICK A SLOT (amber); a third time, or HOME: not now **(brief)** |
| PRESETS while keeping a slab | n: 1, 2 or 4 bars; 2 to begin with, and kept with the room **(brief: 1/2/4; mine: the default 2 and keeping it)** |
| a slot's key while keeping | keeps into that slot of **its own** instrument (any of the sixteen, not only the chosen box's) **(mine)**. A full slot asks once, KEEP OVER IT?; the key again says yes **(brief)**. Keeping ends after one keep **(mine)** |
| a slab's key | waits (blinking); at the next switch the instrument turns to stone and plays it round. **The same key**: live again on the next **bar line**, whatever WHEN TO SWITCH says **(mine)**. Another slot of it: that one instead. The same key again while it waits: not after all **(mine)** |
| an amber's key | at the next switch the knobs travel there over **one bar**, the instrument live (a stone one goes live) **(brief)** |
| an empty slot's key | a soft blip and SLOT EMPTY **(brief)** |
| REC held + a slot's key | that slot cleared (playing: live on the bar line first) **(mine: a quick way besides CLEAR THE SLOT)** |
| REC held a second (no key) | THE PATH is written from the next bar line (below) **(brief)** |
| a slot's key held + EDIT | THE SLAB EDITOR (below) **(Ben, 2026-12-02)** |
| top row (eleven keys) | scenes: held a second keeps one, a tap brings it **(brief: "16 keys"; the FM-1's top row has 11, so 11 scenes)** |
| knobs | as before, on the chosen box (SELECT chooses it; with ARP held it sets that instrument's fifth law). On a stone instrument they change its world underneath, heard when it comes back; they never wake it **(brief)** |

WHEN TO SWITCH, in the room's settings (GLO, MUSIC ROOM): **BAR LINE** (as it starts), BEAT or AT ONCE **(brief)**. It is used
by every launch by hand and by scenes **(mine: scenes too)**; going live by the same key, the pool's LIVE key and THE PATH
always wait for the bar line **(mine)**.

## Keeping: the last bars

Every instrument's hits are remembered all the time as they are heard live, held sounds with their length, in **one ring
of 512 hits shared by the four** **(mine: shared, so a busy instrument may use the room a quiet one leaves)**. At the room's
default density (ROOTS about 51 hits a bar, CRYSTAL SEAM 36, the other two 7-8) that is about five bars of all four. A
keep takes the last n **whole** bars, ending at the last bar line passed. If the ring has already let go of hits in that
span, the keep takes the whole bars it still has (4 → 2 → 1) and says TOO BUSY: ONLY n BARS KEPT; with not even one,
TOO BUSY TO REMEMBER **(mine)**.

**The cut.** Timing stays exactly as played, no tidying to sixteenths **(brief; `LCH_QUANT 1` in ac_launch.h tidies)**. A hit
less than a **32nd** (12 ticks) before the slab's end belongs to the next bar: it moves to the slab's start, and is dropped
if a hit of the same sound and step already starts it **(brief)**. This removes the CRYSTAL SEAM's flam (its last and first
hits fell a tick apart). A held sound that crosses the slab's end is cut there **(mine)**.

**REC on an instrument's own screen** (Ben 2026-12-03). With an instrument open full screen, a REC tap keeps its last n
bars as a slab (the same keep as above) in **the first of its four slots that is empty**, at once, no slot to pick. Ambers
count as taken. With none empty it keeps nothing and says NO FREE SLAB: HOLD REC + TAP KEY 1-4. **REC held**: keys
1-4 of the bottom row are its four slots (they light, the others go dark), and a key keeps into that slot **over what is there, without asking** **(mine: holding REC and choosing
the slot is the asking)**. While REC is held the keys play no notes. Playing together it says PLAYING TOGETHER: THE
LAUNCHER RESTS, as before. The shared bytes still cap it: a busy instrument (ROOTS, about 120 hits in 2 bars) fills the
room's slots after two slabs, and then SLOTS FULL says how many hits would fit. Test `tests/recslab_test.sh`.

## Slots in the save, and the cap

The slots live in the **1,538 bytes** the old loop had in the room's part of the save (`room_save_t` from `loop_n` on);
the room's save version is now **4**. A slab's hit is packed in **5 bytes** **(mine)**: its place (11 bits), how long it is
held (7 bits, in 32nds: 12 ticks), its sound (4), its step (6), its velocity (6 bits: the heard velocity to the nearest 4),
size and quality (3 + 3). An amber is 25 bytes: the four knobs, the four LFO swings, the four ENV shapes, SEQ's and ARP's
four, the LFO's rate and switch, ARP and SEQ on or off, the octave **(mine: what "the knobs and the instrument's own
settings" means; the layout and PRESETS are not kept)**. Eleven scenes take 22 bytes; the table of sixteen slots 48.

So all sixteen slots share **about 290 hits**. The same on the FM-1 and in the browser: there is no build with other sizes.
A keep that does not fit is refused and says, e.g., SLOTS FULL: 102 HITS, 60 FIT; keeping shows ROOM FOR n MORE HITS
**(brief: one cap, the same everywhere, shown)**. The default 2 bars of every instrument take 102 + 14 + 15 + 72 = 203.

Why not more: the whole save is one 4 KiB flash sector (it was 3,532 bytes of its 4,084; the remote's buffer is 4,096) and
every other sector of the FM-1's data flash is taken (the languages, the spare save, Bluetooth, the bank of machines and
instruments, the profile, the update's staging). More slab room would mean giving up one of those **(open for Ben)**.

**Old rooms** **(brief)**: a room saved before (ver 3) loads with its old loop cut into one slab an instrument in **slot 1**,
as long as the loop was (an 8-bar loop: its first 4 bars), and is saved as ver 4 from then on. A room older than ver 3
starts as new, as before. Old stepping stones (the path's save part, ver 1) load as no path. Tested in
`tests/launcher3_test.sh`.

## Ambers

REC twice, a slot's key: the instrument's settings as they stand, kept. Its key later: on the next switch the five that
switch (LFO rate and on, ARP, SEQ, octave) switch, and the twenty that turn travel from where they are to the amber over
one bar. A knob turned by hand while they travel stays where it is put, and the instrument no longer counts as "at" that
amber **(mine)**. Launching an amber while it plays a slab makes it live **(mine)**.

## Scenes

The top row's eleven keys. **Held a second**: the scene keeps, for each instrument, the slab it plays (or waits to play),
else the amber it went to if its knobs are still exactly there, else LIVE **(mine)**. **A tap**: all four go there at the
next switch; an instrument whose slot has been cleared since goes live **(mine)**. A scene does **not** keep the pool's mix
**(brief)**. Their lights: kept ones dim, the last brought lit.

## THE PATH (SEQ at THE POOL)

Per bar (up to 16) and instrument a **stone** (a slab: it plays), a **drop** (an amber: the knobs go there) or **water**
(live) **(brief)**. The screen and controls are THE STEPPING STONES' own: SELECT along it, ALGORITHM the channels, PRESETS
the cell (water, slot 1-4), PLAY lifts a cell and sets it down (a swap), EDIT copies it onto the next, OCT- OCT+ its
length, SEQ: THE PATH plays or rests, REC held a second: cleared to water, a bottom key goes to that bar **(brief: the
stones' controls; mine: which)**. **ARP** turns a drop's **JUMP** or **GLIDE** (GLIDE to begin with) **(brief: the choice;
mine: ARP)**. A stone shows its slab's hits as glints, a drop is amber, a cell whose slot is empty now is hollow.

**Writing it**: REC held a second in ALL FOUR. From the next bar line (with COUNT-IN on: clicked in, two beats at least,
as REC was) each bar line writes a column: each instrument's slab playing, or the amber it went to on that bar line, or
water. Launch away; REC ends it (at 16 bars it ends itself), and the path plays from the next bar line **(brief: REC held
writes; mine: the rest)**. The path rests while it is being written **(mine)**.

**Playing it**: from the bar line after SEQ (or after writing), each bar line brings every instrument to its cell, round
and round. A drop that **glides** has the knobs travel over the water bars before it and arrive on its bar line; with no
water before it, over its own first bar. A drop that **jumps** is there at once on its bar line **(mine: how the brief's
"travel across the bars between" works out)**. A launch by hand (or a scene) while the path plays overrules it for that
instrument until the path's next change there **(brief)**.

**KEEP AS A SONG** (the pool's menu) writes the path's stones out as the MUSIC ROOM LOOP, bar by bar (each slab from where
its run of stones began); drops and water are live worlds and write nothing **(mine)**. Up to 256 hits, as the song always
held; more are cut and it says so.

## THE SLAB EDITOR

Ben asked for it on 2026-12-02: **hold a slab's key and press EDIT** to open it on a screen of its own; slide what was
captured, recover a little from before and after, trim it, give it variance it did not have; **OCT- undo, OCT+ redo**,
three steps. It grew out of stage 4's "opening a slab" (a key held a second), which it replaces. The screen: the slab as
it is now on a strip, under it the slab as it was opened with a beat either side and the part in it lit, the changes
in one line, UNDO and REDO counts and the speed. Every change goes into the slot at once (heard at once if it plays),
always made from the slab as it was opened, so turning a knob back undoes it too.

| | |
|---|---|
| KNOB 1, KNOB 2 | its start and its end, by 16ths: trimmed in, or out as far as a beat past what was kept (recovered from its margins) |
| KNOB 3 | SLIDE: both ends together, the length kept, within the slab and its margins |
| KNOB 4 | VARIANCE 0-7: each pass a little different (below) |
| ALGORITHM | SHIFT: round by a 16th |
| PRESETS | SCALE: up or down the scale, a step a click (-20 to +20) |
| EDIT | SPEED: as kept, half as fast (double length), twice as fast; 4 bars the longest |
| SELECT, PLAY | choose a hit, drop it (or take it back) |
| OCT- / OCT+ | UNDO / REDO, three steps each way; a run of turns of one control (no pause of 0.8 s) is one step; a new change after an undo forgets the redo; their lights are lit while there is a step |
| REC held a second | CLEAR THE SLOT |
| HOME | done |

The controls, the three steps' grouping, the speed on EDIT, the screen and the words are **mine**; key + EDIT, the
undo on OCT- and redo on OCT+, three steps, slide, recover, trim and variance are Ben's.

**Margins** **(mine)**. To recover from before and after, a slab keeps **a beat either side** of itself (`LCH_MG`):
the hits heard in the beat before it (when the ring still has that whole beat) and in the beat after it, as far as the
key was pressed. They are kept in the slab's own record with places from its length on (after: length + x; before:
length + a beat + x), never heard, drawn or written into a song. Older slabs have none (recovering there is silence).
A margin costs slot room: the default 2 bars of all four now take about 254 hits of the ~290 instead of 203; when the
margins do not fit, the slab is kept without them. After an edit the new slab keeps whatever lies within a beat of its
new ends (not when its speed is changed).

**VARIANCE** **(mine)**: kept in the slot's table (3 spare bits, so 0 in every older save). On each pass, from a number
made of the pass and the hit (the same pass is always the same): a hit is left out with a chance of 5 x VARIANCE in 256
(14% at 7), moved up to VARIANCE / 4 x 8 ticks either way (a 32nd and a bit at 7), its velocity up to VARIANCE x 4 up
or down, and from VARIANCE 4 on a step up or down the scale now and then (one in 32 at 4, 4 in 32 at 7).

A slab trimmed to a length that is not whole bars loops at its own length (it drifts against the bars) **(mine)**.
Opening an amber says so and does nothing **(mine)**.

## Playing together

THE LAUNCHER **rests** in a shared room **(brief: slots, scenes and the path each FM-1's own; mine: resting rather than
playing slabs only one FM-1 would hear)**. While friends are in, every instrument is live; the slots, scenes and path stay on
each FM-1 for after. What four linked FM-1s still share: the clock, every instrument's laws, layouts and settings, the
pool's mix, scale, tempo and water, the keys played by hand, who is on what, the dives and the quick mix. What they no
longer share: the old loop (its link messages RO_LA, RO_LB, RO_WIPE are ignored if an older FM-1 sends them, and the room
sent to someone tuning in no longer carries it). REC there says PLAYING TOGETHER: THE LAUNCHER RESTS.

## Words

SLAB is Ben's; AMBER, THE PATH and LIVE the pitch's. The launcher's texts are **English only**, like the rest of the music
room's screens: the FM-1's language place (24 KiB, one pack) had 213 bytes left in the French pack and 409 in the German,
and every numbered text costs 2 bytes in every pack even untranslated, so the ~100 launcher texts would not fit before a
word was translated **(brief asked for German and French; not done, see PLAYTEST.md)**. (R1, 2026-12-03: HOW IT
WORKS, these topics with it, went with the room's lessons; the Hat explains the room now.) HOW IT WORKS (HOME held) had six
new topics in every list (KEEPING A SLAB, LAUNCHING, AN AMBER, SCENES, WRITING THE PATH, OPENING A SLAB) and the old
loop's lessons rewritten; those captions are English (lessons are translated by their English; the changed ones lost
their old German and French).

## Sizes (FM-1, `./build.sh`)

| | image of 581,564 | RAM .data+.bss of 98,304 | pool of 344,064 |
|---|---|---|---|
| before (main 257716c) | 558,460 | 93,220 | 338,104 |
| the playable test (a810875, ring 64 / pool 256 on the FM-1) | 563,804 | 97,556 | 338,104 |
| stages 1-3 (3a0b583) | 569,360 | 93,828 | 342,200 |
| all four stages (d7343b8) | 573,964 | 95,396 | 342,200 |
| with main's jukebox knobs merged (14e55b2) | 576,796 | 95,540 | 342,200 |
| THE SLAB EDITOR (2026-12-02, with the moving Hat) | 581,332 | 96,356 | 342,200 |

RAM went down from the test's: the old loop's 1,538 bytes in RAM are gone, the slots are 1,538 bytes, the ring (512 x 8)
lives in the pool section.

## Tests

`tests/launcher_test.sh` (keeping, launching and coming back on bar lines, frozen worlds, nothing twice, every pass as
heard, the cut; mutants 1-5), `tests/launcher2_test.sh` (an amber's travel, a scene kept and brought, THE PATH written
and played back; mutants 6-7), `tests/launcher3_test.sh` (an old room loaded and saved again byte for byte, THE SLAB EDITOR:
a slab opened with key + EDIT and changed, slid into its margin, undone and redone, VARIANCE 7 heard different each
pass; WHEN TO SWITCH at BEAT, a slot cleared; mutant 8). `tests/launcher_test.sh` also checks every keep's margins
against what was heard. Each writes its list of events to `build/host/`.
