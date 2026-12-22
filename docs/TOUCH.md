# Touch on the drawn screen

Ben's wish (2026-11-25): *"The app and browser emulation versions should add a synthesized touchscreen capability to
the virtual rendering of the display. Meaning everything can be controlled by tapping the display screen in big
screen mode."*

The FM-1 has no touchscreen. Its game is played with 27 keys, seven knobs and fourteen buttons. In the browser build
(and later the phone apps, prompt O4) a finger or the mouse on the drawn picture now becomes those controls, pressed,
held and turned as hands would. The game does not know a finger played it.

**None of this is in the FM-1's image.** The FM-1 build before and after this work is the same file, byte for byte:
487,572 of 581,564 B, SHA-256 `60065b7d…ab11`, built 2026-11-26 with all of F5's uncommitted work in the tree.

Written by the F4 session on 2026-11-26 while Ben slept, and finished for every screen by the same session as O3 the same night. **Every choice in this document is mine and may be
overruled**; the list of choices is in [Choices to overrule](#choices-to-overrule).

| | |
|---|---|
| ![a finger on the course](touch/course.gif) | ![a finger on the geode](touch/geode.gif) |
| **The course.** The ground is pushed: Rock rolls the way the finger slides, as fast as it slides. A tap high in the air: a big hop. A tap just over him: a hop. | **The geode.** The rim knocked where a part is (that part's key), then dragged a quarter turn round (SPIN up: *2 turns a bar*), then a tap inside (the stones flicked that way). |

These are frames of the real browser build played by touch alone, a frame every 40 ms. The finger is drawn over them.
They are rebuilt by `node docs/touch/film.mjs && python3 docs/touch/film.py`.

---

## Contents

- [What was played first, with keys only](#what-was-played-first-with-keys-only)
- [The scheme](#the-scheme)
- [The rules everywhere](#the-rules-everywhere)
- [The seven screens built in F4](#the-seven-screens-built-in-f4)
- [How a screen is made touchable](#how-a-screen-is-made-touchable)
- [Every screen (O3)](#every-screen-o3-2026-11-26)
- [Choices to overrule](#choices-to-overrule)
- [Not tested, and not done](#not-tested-and-not-done)
- [Where it is](#where-it-is)

---

## What was played first, with keys only

Before designing anything I played every screen F4 names in the browser build, driving its WebAssembly with exactly
what the panel's computer keys send. I wrote down what the hands do and what is drawn where.

| Screen | What the hands do | What is drawn where |
|---|---|---|
| **The title** | PLAY skips it. | The Hat and FM-ARCAVE fill the middle. (Until 2026-12-13 CHANGE LANGUAGE was at its foot, between OCT- and OCT+; the language is now only in the settings.) |
| **The course** | Any knob rolls Rock: a detent pushes, and the push dies away in a quarter second. A bottom-row key is a hop, a top-row key a big hop, and which key sets the chord note and the sparks' colour. HOME breathes near the controls box. PLAY at the cave mouth goes in. | Rock sits low, in the lower half. The ground runs across the whole width below him; the sky is above. The controls box ("FOR CONTROLS PRESS THE HOME BUTTON") stands in the land, so rolling on leaves it behind. ENTER THE CAVE and PRESS PLAY appear in the sky at the end. |
| **The cave** | Knobs roll Rock and keys jump, as on the course. PLAY does whatever the floating words over the nearest thing say: talk to the Hat, mend the jukebox, start a machine, the scores, the door out, the well, the music room, the gift shop. PLAY turns the Hat's pages. | The camera follows Rock. Over the thing he is at float its name and what PLAY does there. The Hat's words are in a box at the foot (or the top) with a breathing PLAY at its corner. |
| **The settings** | GLO opens them. SELECT (or KNOB 1) moves a line at a time: the game reads only the turn's direction, so a fast spin still moves one line a frame. PLAY or OCT+ is OK or the next value, OCT- the value back. GLO or HOME closes. ERASE EVERYTHING needs PLAY held three seconds. | The lines fill the middle. The selected line is boxed, and the list scrolls under it. Each value is at the line's right; LANGUAGE has its globe. At the foot: `SELECT ↑↓ OCT+ OK` and `GLO: CLOSE`. |
| **NAME YOUR ROCK** | A key types its letter. SELECT or KNOB 1 moves the place along the name; PRESETS or KNOB 2 rolls the letter there. FX throws the dice. OCT- rubs out. PLAY keeps the name. | The FM-1's keyboard is drawn with a letter on every key (top row A to K, bottom row L to Z and a space). Above it are the name's places, the dice with FX under them, and Rock. At the foot: `OCT-: RUB OUT` and `PLAY: DONE`. |
| **CRYSTAL ROAD** | On the card: SELECT, PRESETS or ALGORITHM turns the song, KNOB 1-4 the difficulty, PLAY starts. In play the keys play the lanes; Rock leaps to the lane of the key pressed. | **The card:** the song's box with `←` `→` either side, three difficulty boxes, the best score, PRESS PLAY TO START, HOME FOR CONTROLS, and REC: BACK TO THE ARCAVE. **In play:** a perspective road in 4, 8 or 16 lanes from the horizon (y 84) to the line of light (y 190). The FM-1's two rows of keys are drawn at the foot (y 208), lit in their lane's colour as crystals come. |
| **The geode** | The bottom row knocks parts 1-16 by hand. The top row flicks the stones toward that side. KNOB 1-4 are SPIN, WEIGHT, GRIP and STONES; SELECT goes to the next instrument, and tilts with ARP held; PRESETS picks the stones; SEQ, ARP and LFO are held for more. HOME opens ALL FOUR. | A round shell, radius 80, centred at (120, 106). Its 16 parts lie round the inside, the bottom row bent into a ring with its ends at the bottom, and the ring turns. At the foot (y 200) is a strip of words (SEQ ARP LFO, the stones, the layout, HOME: ALL FOUR), and under it four knob bars with their names. |
| **The pool** | KNOB 1-4 set each stone's level. SELECT chooses the stone in hand; PRESETS moves it left or right. ALGORITHM is the tempo; PLAY stops or starts everything. The bottom row is four keys a stone: mute, solo, stop, live. | An ellipse seen from above: far is quiet (top), near is loud (bottom). The four stones float in it, and the one in hand is ringed and named. Under the pool, the 16 keys are drawn as M, S, ■ and L in each instrument's colour. Then the strip (CURRENT DIVES LOOP, `EDIT: MENU  HOME: ROOM`), the four level bars, and the tempo in the header. |
| **ALL FOUR** (HOME in the music room, 2026-11-30) | SELECT round the four boxes and the dish; the rest as with the chosen one open; HOME the pool, and from there the room. | Four boxes 118 × 112 (each an instrument's own picture at half size: the places it names as it draws are left out there) and the dish (r 27) in the middle. Each box and the dish is a `TCH_LINE` on SELECT (ids 0-4 in SELECT's order): a tap chooses it. While a knob turns, the chosen one's strip and its places slide in along the foot; for the bottom two the whole view slides up with it, its places too. |
| **THE STEPPING STONES** (SEQ at the pool) | SELECT along the path, ALGORITHM the channels, PRESETS the stone's bar; PLAY lifts and sets down, EDIT copies on, OCT- OCT+ the length, SEQ what plays, HOME the room (docs/ARRANGE.md). | Four channels of water (y 54-188), eight stones in view (x 36-236, 25 px apart), Rock hopping over the one that plays. Each channel's name is a `TCH_LINE` on ALGORITHM; in the channel in hand each stone is a `TCH_LINE` on SELECT, dragged: PRESETS; another channel's stone goes to that channel. The foot's SEQ and HOME words are their buttons, its middle line PLAY. |

---

## The scheme

**Chosen: a mix.** Each screen names its touchable places itself, at the moment it draws them, in the drawing code.
Then a few gestures mean the same thing on every screen. A finger lands on the thing it means, because the screen has
just said where that thing is.

The three ways F4 asked me to weigh:

1. **Each screen naming its touchable places.** This is chosen as the base. The game already draws every word,
   key, bar and shell. A one-line note beside the drawing call (`TCH_AT(x, y, w, h, kind, arg)`) says "this rectangle
   is PLAY", "this is key 7", or "this is KNOB 2's bar". The note uses the same coordinates the drawing just used, so
   the place is right in all seven languages, at all three text sizes, in BIG SCREEN's smaller text, and after any
   later change to the layout. It is right because it is the layout. On the FM-1 the note is nothing: the macro is
   empty and its arguments are never even worked out.
2. **A few gestures that mean the same everywhere.** These are used on top of the base, but never alone. A tap on
   the drawn word PLAY means PLAY; a drag along a bar turns its knob; a drag up a list scrolls it; a swipe left on a
   page goes on. Gestures alone cannot point at things: "a two-finger tap is GLO" works the same everywhere, but nobody
   would guess it.
3. **The plain mapping** (the screen cut into zones, each a button). Rejected as the scheme. It appears only where a
   screen draws nothing to point at, and then as the thing played: the course's air across the width is the row of
   keys, left to right. Loaded machines and instruments draw their own pictures and cannot name places yet, so they
   also get it ([below](#every-remaining-screen-o3s-list)).

**Why not keep the places in the browser's code?** Every screen would need its geometry copied, by hand, out of its
draw function: the menu's line heights wrap differently in each language, and the name's places move. The copies
would drift silently. The notes in the drawing code cannot drift, and they cost the FM-1 nothing. That is proven:
the image is byte-identical, and `tests/touch_test.mjs` fails if a note is written in a way that could change the
FM-1's code ([the one rule](#the-one-rule-never-under-an-if)).

**Which screens have a gesture of their own.** Ben's taste is that the way you play belongs to the thing played. I
asked of each screen what a finger would naturally do to the thing drawn:

| Screen | Gesture | Own or plain, and why |
|---|---|---|
| The course and the cave | Push the ground; tap the air over Rock | **Own.** Rock is a stone: you push a stone along the ground, and you tap above it to send it up there. A tap high above is a big hop, just above a small one. Where across the tap is picks the key, so the note follows the finger left to right, as on the keyboard. |
| The settings | Tap a line; drag the list; swipe a value back | **Shared** (a list). A phone's settings work this way, so nobody needs telling. |
| NAME YOUR ROCK | Tap a letter on the drawn keyboard; tap a place in the name; drag a place up or down to roll its letter; tap the dice | **Own.** The keyboard is already drawn with letters on it. Rolling a letter is the slot-machine wheel the name's places look like. |
| CRYSTAL ROAD | Tap the road where a crystal comes; slide across lanes | **Own.** The road is what you look at, not the keys at its foot. A finger on the lane is Rock leaping there. The drawn keys work too. |
| The geode | Knock the rim; drag round it to spin; tap inside to flick the stones | **Own.** It is a shell: you knock it, you turn it. |
| The pool | Pick up a stone and move it: far is quiet, left is left | **Own.** The mixer is stones afloat; carrying one is mixing. |
| NIGHT BLOOM (also built, as a test of the ring kind) | Drag a ring round and its petal goes with it | **Own.** A petal on a ring is turned by moving it round. |
| The knob bars under every instrument | Drag along the bar | **Shared:** a slider. |
| Words that name a button (PLAY, HOME, GLO: CLOSE, REC, EDIT: MENU, SEQ...) | Tap the word | **Plain**, and right: the screen has already written down what to press. |

---

## The rules everywhere

**What a finger does**

1. **A tap on a drawn thing is that thing.** A word naming a button is that button: PLAY, HOME, OCT-, GLO: CLOSE,
   REC, EDIT: MENU, SEQ. A drawn key is that key. A line of a list is chosen and confirmed, so one tap does what
   SELECT-then-PLAY does.
2. **What you play answers when the finger lands, not when it lifts.** Keys, lanes, parts and hops sound at
   touch-down, are held while the finger stays, and are let go when it lifts. A tap holds what it pressed at least
   50 ms, so no frame misses it.
3. **A finger slid along played things plays each in turn**, as stirring the plate does on the panel: keys,
   CRYSTAL ROAD's lanes. Typed things (the name's letters, the pool's mute keys) are excepted; a slide does not type
   twelve letters.
4. **Drag what a knob turns.** Along a bar (right is up), round a ring or a shell (clockwise is up), up and down a list
   (up goes down the list, as content follows a finger). A drag never presses what it started on.
5. **A swipe across a page turns it.** Left is the next page, right is back: a song on CRYSTAL ROAD's card, the
   ABOUT pages, a value on a settings line.
6. **Where a screen draws nothing to point at** (the course, the cave), the ground and the air are the places. See
   [the course and the cave](#the-course-and-the-cave).
7. **The buttons a screen does not draw** (GLO in the cave, FX, EDIT for the upgrades) are on the controls around
   the picture. In BIG SCREEN those are always there: the strip of keys and buttons below, the knobs beside. In
   FULL SCREEN, a finger held still for 0.6 s on the picture, anywhere it is not holding something, brings them back
   over the picture for five seconds. With them comes a FULL SCREEN OFF button.

**The cases F4 asked to settle** (each tested in `tests/touch_test.mjs` or `tests/panel_test.mjs`)

| Case | What happens |
|---|---|
| A tap that lands between two things | The finger finds the nearest small place within 9 px. If two are as near as each other (within a pixel), it finds **neither**, does nothing, and its ring is drawn grey and dashed. Guessing would sometimes press the wrong thing; nothing happening is easy to see, and to correct. |
| A finger that slides off the screen | It keeps what it landed on until it lifts, wherever it goes (the page captures the pointer). A held key stays held, and a knob being dragged keeps turning with it. Lifting anywhere lets go. If the browser loses the finger (a notification, the window losing focus), everything it held is let go. |
| Two fingers on the same control | On a button or key: held until both have lifted (counted, as the panel counts holds). On a knob, a bar, a ring, a stone, the shell or a list: the first finger turns it; the second is left out, and its ring is grey. Two fingers fighting over one knob would only jitter it. |
| A touch while a key or knob on the panel is held | Added together. The FM-1 is told the panel's holds and the fingers' holds as one: letting go of either leaves the other's hold. Knob detents from both simply add. |
| What is shown so a player knows the screen can be touched | (1) The first three times BIG SCREEN opens, a finger is drawn coming up and tapping the screen twice, on the first touchable thing it finds. It is drawn by the page, over the picture, so no language is needed. (2) Under the mouse, the place it would touch is outlined, and the pointer becomes a hand. (3) Every finger has a ring: teal on something, grey and dashed on nothing. (4) The emulator page's help has a first line, *Touch the screen*. |

**Timing.** A finger reaches the game at its next millisecond (the page posts it to the audio worklet, which
calls the game). Knob detents are handed over just before the game's next frame, every 40 ms. A list moves one line
a frame, as the knob would.

---

## The seven screens built in F4

### The title

The whole title is a page: a tap is PLAY, a swipe left is OCT+ and a swipe right is OCT-. The written `← OCT-` and
`OCT+ →` under it are their buttons, measured as the words are drawn in each language and size. After the title,
"press PLAY to wake up Rock" is a tap anywhere. File: `ac_intro.h` (`intro_draw`, `lang_tip_draw`).

### The course and the cave

The picture is one place, `TCH_ROLL`, which knows where Rock is on the screen.

- **Below Rock's middle is the ground.** A finger that lands there and slides pushes him that way, one KNOB 1 detent
  every 4 px: a long fast slide is a long fast push, and a finger held still is nothing. A quick flick up off the
  ground (20 px up within 0.3 s) is a hop.
- **Above Rock is the air.** A finger that lands there hops at once: a big hop (a top-row key) if it is 56 px or more
  above him, a hop (a bottom-row key) if nearer. Where across the screen it lands picks which key, left to right, so
  the chord's notes and the sparks' colours follow the finger. A finger in the air that then slides also rolls.
- **The controls box** standing on the course (or its signpost, once the lesson is seen) is HOME.
- **ENTER THE CAVE / PRESS PLAY** at the end is PLAY.
- **In the cave**, whatever PLAY would do there is written over the thing Rock is at. That writing, and a little
  under it toward the thing, is PLAY. The Hat's box of words is PLAY (its next page).

Files: `ac_intro.h` (`intro_draw`), `ac_cave.h` (`cave_draw`, `dlg_draw`).

### The settings

Everything under the settings is covered (`TCH_COVER`): the cave cannot be touched through them.

- Each line is a `TCH_LINE`. A tap goes to it, one detent a frame, until it is the selected line, then presses PLAY:
  PLAYER PROFILE opens, LANGUAGE steps to the next language, TEXT SIZE to the next size.
- A swipe right on a line is OCT-, the value back.
- A drag up or down the lines scrolls the selection (14 px a line).
- **ERASE EVERYTHING:** a tap only goes to it, and its warning box shows. Holding a finger still on it holds PLAY, and
  the bar fills exactly as with PLAY held. Lifting early does nothing.
- The VERSION line cannot be chosen, and is not a place.
- **GLO: CLOSE** at the foot is GLO.
- **ABOUT** is a page: tap or swipe left for on, swipe right for back.
- **START UNDERSONG OVER**'s question: each answer's row is its button (OCT- or OCT+); its last line is GLO.
- **The languages card** (no pack): a tap anywhere closes it, as any button does.

File: `ac_menu.h` (`menu_draw`, `lang_card_draw`).

### NAME YOUR ROCK

- Every drawn letter key is its key (typed, not stroked).
- Each place in the name is a `TCH_LINE` on SELECT: a tap moves the cursor there. A drag up or down on a place rolls
  its letter (PRESETS), going to the place first.
- The dice are FX. `PLAY: DONE` is PLAY, `OCT-: RUB OUT` is OCT-.

The whole profile screen covers the game. File: `ac_shop.h` (`name_draw` and its helpers, `pu_draw`).

### CRYSTAL ROAD

- **The road** (`TCH_ROAD`): a finger on it finds the lane under it, seen in the road's perspective (the lane at the
  finger's height, not at the line), and plays that lane's first key. Sliding across lanes plays each lane in turn.
- **The keyboard** drawn at the foot: every key is itself, stroked.
- **The card:**
  - The song's box: a swipe left is the next song, right the one before (one song per 80 px). The `←` and `→` are a
    tap each.
  - The three difficulties: a tap chooses one (KNOB 1, a step a frame); a locked one is not a place.
  - PRESS PLAY TO START is PLAY.
  - HOME FOR CONTROLS is HOME; REC: BACK TO THE ARCAVE is REC.
- **The first-visit HOME box** is HOME.
- **REC's box** over a game: the box is REC (to leave); its last line, PLAY plays on.

File: `ac_mach.h` (`road_draw`, `gh_kb`, `gh_card`, `home_big_draw`, `rec_box_draw`). The HOME box and REC's box
belong to every machine, so those two are done for all three.

### The geode

- **The rim** (`TCH_GEODE`, within 16 px of the shell): a finger knocks the part under it. That is the part's
  bottom-row key, found from the shell as it has turned just now, so a turning shell is knocked where it is.
- **Dragged round the rim** (once past 20°): SPIN, a detent every 24°, clockwise forwards. The knock is let go.
- **Inside the shell:** the stones are flicked that way (a top-row key, by where across).
- **The four bars** at the foot are KNOB 1-4 (a drag along, 5 px a detent). Whichever names they show are what they
  turn: with SEQ held (another finger on the word SEQ) they are SEQ's four.
- **The strip's words:** SEQ, ARP and LFO are their buttons, held while touched. The stones' name is PRESETS and the
  layout's name ALGORITHM: a tap for the next, a drag to go through them. HOME: ALL FOUR is HOME.

Files: `ac_geode.h` (`ge_draw`), `ac_room.h` (`rm_knobs`, `ri_strip`). The strip and the bars belong to every
instrument, so ROOTS, MUSHROOM RACK, CRYSTAL SEAM and loaded instruments already have them.

### The pool

- **A stone** (`TCH_STONE`): touched, it is taken in hand (SELECT round to it). Dragged far (up), it is quieter, and
  near (down) louder: its own KNOB, 7 px a level. Dragged left or right it moves left or right (PRESETS, 9 px a step,
  once it is the one in hand).
- **The 16 drawn keys** under the pool: a tap each (mute, solo, stop, live). The quick mix uses the same drawing,
  so it has them too.
- **The tempo** in the header (`120 BPM`): drag it left or right (ALGORITHM).
- **The strip:** CURRENT is LFO, DIVES ARP, LOOP SEQ; EDIT: MENU is EDIT; HOME: ROOM is HOME.
- **The four level bars** at the foot, as every instrument's.
- **The pool's EDIT menu** covers the pool, and its lines are O3's (in the table).

File: `ac_hall.h` (`mix_draw`, `mix_keymap`).

### NIGHT BLOOM (built too: the ring kind)

The jukebox's lamp and NIGHT BLOOM are both rings turned by knobs, and no kind did that. So that O3 has nothing to
design, I added `TCH_RING` and proved it on NIGHT BLOOM. A finger on a ring (within 8 px of it) drags the ring round,
and its petal follows: one click (a 24th of a turn, as the knob) per 15° of finger. Rings inside each other each answer only for their own
band. File: `ac_mach.h` (`bloom_draw`).

---

## How a screen is made touchable

### Where the note goes

Beside the drawing call, in the same function, with the same numbers:

```c
grect(bx, by, w, h, th->panel); gbox(bx, by, w, h, th->rim);
TCH_AT(bx, by, w, h, TCH_BTN, BTN_HOME);         /* (touch: the box is HOME) */
```

- `TCH_AT(x, y, w, h, kind, arg)`: a rectangle in the screen's 240 px.
- Words are measured **inside** the macro: `TCH_AT(x - 3, y, gtextw("SEQ", 1) + 6, 10, TCH_BTN, BTN_SEQ)`. On the
  FM-1 the arguments are never worked out, so measuring costs nothing there.
- Places drawn later are on top. `TCH_COVER()` at the start of anything laid over the game (a menu, a sheet, a box)
  removes everything under it.

### The one rule: never under an if

A place that is there only sometimes says so in its kind: `TCH_AT(..., TCH_IF(cond, TCH_BTN), BTN_PLAY)`. A cover
that is there only sometimes is `TCH_COVER_IF(cond)`.

**Never** write `if (cond) TCH_AT(...)`. The macro is empty on the FM-1, but an `if` with nothing in it still made the
compiler lay out `mach_draw` differently: 48 bytes, found and removed on 2026-11-26. `tests/touch_test.mjs` fails on
any place under an `if`, `else`, `for` or `while` of its own.

**After any change**, check that the FM-1's image is unchanged: `./build.sh` and `shasum -a 256 build/fm-arcave.bin`,
before and after. The image is built the same way every time, so the same sources give the same SHA-256.

### The kinds (`web/emu/touch_places.h`; what a finger does with each: `web/emu/touch.h`)

| Kind | Argument | What a finger does |
|---|---|---|
| `TCH_BTN` | `BTN_...` | Holds the button while it is on it. |
| `TCH_KEY` | key 0-26, `\| TCHK_ONLY` to type | Holds the key. A finger slid onto the next `TCH_KEY` plays that one, unless `TCHK_ONLY`. |
| `TCH_ENC` | `TCHE(enc, px, flags)` | A drag along it turns the knob a detent every `px`. Flags: `TCHE_V` (up and down, up is clockwise), `TCHE_NEG` (reversed), `TCHE_ONE` (a detent a frame at most, for knobs the game reads only for their sign), `TCHE_TAP` (a tap is a detent too), `TCHE_ROT` (round the place's middle, `px` degrees a detent; built but not yet tested on a screen: use `TCH_RING` for anything round), and with `TCHEB(enc, px, flags, button)` a tap is that button (O3). `px` 255 makes it tap only. |
| `TCH_LINE` | `TCHL(id, selected, move knob, drag knob, OK button, flags)` | A tap goes to the line (the move knob, a detent a frame, until this line is the one marked selected) and presses OK (`TCH_NOBTN`: only goes there). A drag up or down turns the drag knob (`TCH_NOENC`: none; the same knob: the list scrolls). Flags: `TCHL_HOLD` (held still 0.45 s, OK is held), `TCHL_BACK` (a swipe right is OCT-, left is OK). The line ids must rise in the direction the move knob turns. |
| `TCH_SWIPE` | `TCHS(tap, left, right)`, each `TCHB1(BTN_...)` or 0 | A page: a tap, a swipe left, a swipe right (30 px or more). |
| `TCH_ROLL` | `TCHXY(Rock's x, y on the screen)` | The course and the cave: the ground pushed, the air tapped. |
| `TCH_ROAD` | the lanes (4, 8, 16) | CRYSTAL ROAD's road. |
| `TCH_GEODE` | `cx \| cy << 8 \| r << 16` | The geode's shell. |
| `TCH_STONE` | the instrument 0-3 | A stone in the pool. |
| `TCH_RING` | `TCHR(cx, cy, r, enc, detents a whole turn)` | A ring dragged round, the knob a detent every 1/n of a turn; only its own band (± 8 px) is touched. |
| `TCH_KEYS` | `TCHKS(row, up, typed)` | A row of keys laid across the place: 0 the bottom row's 16, 1 the top row's 11, 2 the four colour zones (each zone's first key), left to right or (up) bottom to top; the key under the finger held, stroked as it slides unless typed. (O3) |
| `TCH_IF(cond, kind)` | | The kind if `cond`, else nothing (`TCH_NONE`). |

**A new kind** goes at the end of the enum in `touch_places.h`. Its gesture goes in `tc_down`, `tc_move` and `tc_up`
in `touch.h`, and a test in `tests/touch_test.mjs`. O3 should need none: everything in the table below uses these.

### The test

Each screen gets a block in `tests/touch_test.mjs`. It plays the screen with fingers alone (`g.tap`, `g.drag`,
`g.down`, `g.move`, `g.up` in screen pixels), finds places by kind (`g.find(K.LINE, ...)`), and reads the game back
(`web_peek`, `web_scene`, `web_mach`, `web_room`). `SHOTS=dir` keeps a picture of each screen with its places
outlined in magenta.

---

## Every screen (O3, 2026-11-26)

O3 (the same night, same session) worked through the table F4 left here. **Every screen is now done.** None of them
had to stop. Where I changed F4's plan while building, the change is listed under the table. Each row is tested in
`tests/touch_test.mjs` (fingers sent to the browser build in Node; UNDERSONG with two builds linked by their MIDI, as
the Link page links them). Rows marked **page** are also played in `tests/touch_page_test.mjs`, through the real
emulator page in headless Chrome: with the mouse alone in BIG SCREEN, then with a finger in a 375 × 740 upright window.

| Screen | Drawn in | What a finger does | Tested |
|---|---|---|---|
| The title, the wake-up, the course | `ac_intro.h` | (F4) a tap is PLAY (no swipe: the language is not on the title since 2026-12-13); the ground pushed, the air tapped; the controls box and its sign are HOME | node |
| HOME on the course: the controls lesson | `ac_tutor.h` `tutor_draw`, `tu_device`, `tp_foot` | while a step is shown, a tap skips it (as PLAY); the drawn FM-1's knobs are rings (all but MASTER and ALGORITHM), its 27 drawn keys are keys; the foot is the button it names (HOME, PLAY, REC) | node |
| The cave, the Hat's box, the prompts | `ac_cave.h` | (F4) | node |
| The well: lowering the bucket | `ac_cave.h` `cave_draw` | the knob drawn over the well is a ring on KNOB 1 | node, page |
| DOUBLE JUMP's cutscene: the cue and the charge | `ac_dj.h` `dj_cut_over` | the knob drawn by Rock is a ring on KNOB 1; the ground is not pushed then (a tap in the air would skip it) | node (`hud_ctx_test`) |
| The jukebox's lamp | `ac_juke.h` `lamp_draw` | each of the four rings dragged round (a notch a click, `LP_N` a turn); the note over the foot is HOME (held: the skip) | node, page |
| The lamp's hint page | `lamp_hint_draw` | a tap goes back to the rings (HOME); its last line is REC | node |
| The jukebox's welcome cards | `jk_intro_draw` | a tap or a swipe goes on (PLAY) | (by reading) |
| The dish: stirring | `dish_draw`, `jk_demo_draw` | the dish is the bottom row laid across it (`TCH_KEYS`): a finger slid along it is the hand; the drawn demo keyboard's keys are keys | node, page |
| The dish: the song | `dish_draw` | the four effects' columns dragged up or down (KNOB 1-4); the dish is the keys (top row over its middle, bottom row under it); each foot line its button: REC, EDIT, HOME; `PLAY: KEEP` left half, `REC: AGAIN` right half | node |
| The scores board | `ac_sheet.h` `sheet_draw` | a tap closes (PLAY); a swipe turns to CRYSTAL ROAD's page | node |
| The dish's effects page | `sheet_draw` | a tap returns (HOME); a drag up or down moves it | node |
| HELLO | `ac_shop.h` `hello_draw` | a tap goes on | node |
| The profile's card | `card_draw` | a line tapped is gone to and OK; GLO: CLOSE | node |
| The upgrades | `shop_draw` | a thing tapped is tried on; tapped again, PLAY (bought or put on); the shelf's name swiped, its arrows tapped (PRESETS); the four colours under Rock are their colours' keys; the foot is EDIT, the line over it PLAY | node |
| A machine's card (JUICE WORKS, NIGHT BLOOM, loaded) | `ac_mach.h` `mach_card` | its PLAY, HOME and REC lines | node, page |
| The tickets strip | `ac_deco.h` `tix_draw` | a tap goes to the sum (PLAY) | (by reading) |
| JUICE WORKS | `juice_draw` | each tank pulled down opens its tap (KNOB, 10 px a click), pushed up closes it; each bay is its colour's key (a glass put down, served as it is let go; held while another bay is tapped, moved) | node |
| NIGHT BLOOM | `bloom_draw` | (F4) its rings | node, page |
| A machine's HOME lesson, JUICE WORKS' shop front | `ac_mtutor.h` `mtutor_draw`, `mt_device` | while shown, a tap skips; the drawn FM-1's knobs (rings), keys and twelve buttons are themselves; the foot | (as the course's lesson) |
| A loaded machine (GLOW CAPS) | `ac_mmrun.h` `mm_draw` | plain: its picture is the keys, the top row along the top 40 px, the bottom row below | (by reading) |
| A loaded machine's HOME page | `mm_help_draw` | a tap is HOME; the foot REC | (by reading) |
| REC's box over a game | `rec_box_draw` | (F4) the box REC, its last line PLAY | node (UNDERSONG) |
| The music room's floor | `ac_hall.h` `room_draw_in` | the floor pushed and the air tapped, as in the cave; each station's plate is its button (straight there); the box over a station: PLAY (R3: no HOW TO PLAY line); the way out: PLAY | node, page |
| The quick mix (GLO held) | `rq_draw` | GLO is held on the strip; each row's name is its button (straight there), its bar its level's KNOB; its keys; its PLAY line | node |
| The room's settings | `rsm_draw` | as the settings: a line, a drag, a swipe back; GLO: CLOSE | node |
| The Hat (HOME held; R1, 2026-12-03: HOW IT WORKS and the lessons went) | `ac_rhat.h` `rhat_draw` | the room under him untouched; a tap anywhere is PLAY (on, yes); the YES/NO tag is REC; in his list a row tapped is that topic; the QR code (MORE QUESTIONS?) is a `TCH_LINK`: in the browser a click or tap opens the manual (the site's own `machines/#manual`, or the site online) in a new tab, with CLICK ME / TAP ME at its left (`web/emu/panel.js`), and the game is not touched | node, page |
| ROOTS | `ac_roots.h` `roo_draw` | each pod, where it hangs now, is its key; the roof, the top row (a puff of wind there) | node |
| THE GEODE | `ac_geode.h` | (F4) | node, page |
| MUSHROOM RACK | `ac_rack.h` `rak_draw` | each cap's column is its key; the air above, the top row (typed) | node |
| CRYSTAL SEAM | `ac_seam.h` `sea_draw` | each crystal's column is its key; the rock under the seam, the top row (typed) | node |
| THE SPRING and any loaded instrument | `ac_mirun.h` `mi_draw_` | plain: the top row along its top 30 px, the bottom row below; the shared strip and bars | (by reading) |
| An instrument's EDIT | `ri_strip` | the parts as ever (held, they stay in hand); the hint's ARP and EDIT | node |
| The scatter menu | `ac_room.h` `ri_menu_draw` | each kind's box its top key (typed); a row gone to, its value dragged (KNOB 1); its foot PLAY | node |
| REC in an instrument, the pool | `rm_head` | the header's right corner (where REC's dot shows) is REC | node |
| THE POOL | `ac_hall.h` `mix_draw` | (F4) | node, page |
| The pool's EDIT menu | `mix_draw` (`mx.menu`) | a row gone to (PLAY on the last two); its value dragged (KNOB 1), or on the four bars' rows each bar its own KNOB; EDIT: CLOSE | node |
| UNDERSONG: waiting in the well | `ac_duo.h` `du_fall` | the screen is the bottom row (Rock hops as he falls); on the last page, "REC: back" is REC | node |
| UNDERSONG: the list | `duo_draw` | a game's line tapped is gone to and opened | node |
| UNDERSONG: a card, an opening | `duo_draw` | an opening: a tap skips it; the foot is PLAY (on, or ready); TWIN ROAD's song box swiped, its arrows tapped | node |
| POTION CHOIR | `du_potion` | for the one who pours: a rock tapped takes the potion over it; the rock it is over, tapped again, is poured on | node |
| POTION CHOIR's lesson | `ac_potlesson.h` `pl_draw` | as the machines' lessons (the drawn FM-1); its foot PLAY | (as the lessons) |
| TWIN ROAD, ECHO STEPS | `rd_field`, `du_echo_world` | the keyboard drawn at the foot (`gh_kb`): its keys | node |
| NOTE RALLY | `du_rally_hall` | your four cushions, a tap goes there (KNOB 1); the air is a key (the note sent back); its keyboard | node |
| ROCK-OFF | `du_field` | each of its four lanes is its colour's key; its keyboard | node |
| ONE VOICE | `ac_onevoice.h` `hm_world` | the height: the tunnel is four heights low to high, each its colour's key, held; the shape: the Hum twisted round (a ring, a twelfth of a turn a shape) | node |
| The result, the finale, someone gone | `duo_draw` | a tap is PLAY | (by reading) |
| Teleport's beam, the banner, PLAY WITH MY FM-1's screens | | none (nothing asked, or on the FM-1) | |
| The jukebox's NORMAL / ADVANCED cards and the advanced dish (F8 stage 8, 2026-11-30) | `ac_adv.h` | A card tapped: picked and on. THE STEPS: the dish dragged up or down, the track; the strip along, the step; the foot tapped, PLAY, swiped left SEQ (the pages), right EDIT (the tabs). The tabs (VOICE or THE KIT, MIX, CHAMBERS, SONG) and the rhythm pages' tabs tapped; a row tapped is in hand, dragged up or down turns its value (PRESETS); THE KIT's hits tapped are their keys. RHYTHMS: where from and which by a swipe, the beads tapped heard, the line under them tapped laid. EUCLID: a value dragged up or down, its knob; a hit's name tapped, in hand. MORE: an amount dragged along. THE BARS: a bar's column tapped, in hand, dragged, its pattern; a track's name tapped. The four cards: a tap the next; every question: a tap PLAY, a swipe left REC, right HOME | `touch_test.mjs` (the cards, the dish, the strip, the foot, SONG's tab, SWING dragged, EUCLID's tab) |

**Changes from F4's table while building** (all mine):

- **`TCH_KEYS`, a new kind:** a row of keys laid across a place, the finger's position picking the key. F4's table
  asked for "15 px columns" and "bands" in several screens; one kind does them all: the dish, ROOTS' roof, the rack's
  air, the seam's rock, loaded machines and instruments, the waiting screen, and ONE VOICE's heights (laid upwards).
- **`TCHE_TAPB`:** a knob place whose tap is a button. The scores board and the effects page each needed one place
  that both scrolls and closes.
- **ECHO STEPS and TWIN ROAD** use the keyboard they already draw at the foot (`gh_kb`, already touchable since F4),
  not new bands or lanes on the road: a player sees the keys there, and the keys are what the game asks for.
- **The upgrades:** one tap tries a thing on, a second tap on the same thing is PLAY (buy or put on), rather than the
  table's one tap. A single tap must never spend tickets.
- **The lessons' drawn FM-1:** every drawn knob is a ring (all but MASTER, and in the course's lesson also
  ALGORITHM), not only the knob the step lights. The machines' lessons' drawn buttons are touchable too.
- **POTION CHOIR:** each rock has two places, so the potion can be steered to a rock (its line) and the selected rock
  poured on (its key).
- **The lamp's hint page and the well's knob** came out a little different from the table's sizes. Their behaviour
  is as the table said.

### What still needs the strip

On no screen does the picture itself carry every control. A player who uses only the picture still needs the big
screen's strip and knobs (always shown around the picture in BIG SCREEN; in FULL SCREEN, brought back by a finger
held on the picture) for these. Each is an ordinary button or knob that the screen does not draw:

| Where | Needs | Why not on the picture |
|---|---|---|
| The cave, the course, the room's floor | **GLO** (the settings), **FX** (an effect), **EDIT** (the upgrades), **ALGORITHM** (the jukebox's song, in the cave) | the game draws no button for them there |
| The course, once its controls box is behind | **HOME** (the lesson) | the box stays where it stands on the course |
| The jukebox's lamp | **HOME** to leave (before a minute: no note is shown) | nothing drawn says HOME |
| The dish while recording | **OCT- / OCT+** (the keys' octave) | shown only for a moment after it changes |
| The course, the cave, the machines (O7) | **OCT- / OCT+** (the keys' octave) | the octave shows on the FM-1's key lights and OCT's own light, nothing on the picture to touch |
| UNDERSONG, anywhere (O7) | **OCT- / OCT+** (the emotes, "hey!" and "yay!") | the emote has no words and no drawn button; a tap on your own Rock was not made an emote, since he stands where the games' own places are |
| An instrument | **PLAY** (start, stop), **SAVE**, **OCT- / OCT+**, **SEL** (the scales), **ENV** and **FX** held (their knob pages), **SELECT** (the next instrument; with ARP held the fifth law, e.g. the geode's tilt), **HOME held** (the Hat) | the instrument's screen draws only SEQ, ARP, LFO, its stones and its layout |
| The pool | **PLAY** (all stop or start), **SAVE**, **OCT**, **SEL** (the scales), **ENV** and **FX** held | as an instrument |
| Anywhere in the room | **GLO held** (the quick mix) | it is a held button by design |
| A machine or UNDERSONG mid-game | **REC** to open REC's box (the box itself is then touchable) | the game shows nothing to tap until REC is pressed |
| A loaded machine or instrument | everything but its keys | it cannot name its places yet: `mm.h` / `mi.h` would have to grow (Ben's decision) |

## Choices to overrule

All mine (Ben was asleep). Each is in the code as a single place to change.

1. **The scheme**: places named in the drawing code, compiled away on the FM-1, plus a few shared gestures. The
   alternative, all geometry kept in the browser's code, was rejected as bound to drift.
2. **Touching the FM-1's sources**: one empty-macro note per place in the game's draw functions (about 190 lines after
   O3, each marked `(touch: ...)`), with the image proven byte-identical. F4 said the touch work "belongs to the
   browser build"; this reading keeps every byte of behaviour there, but the notes are in `firmware/src/arcave`.
3. **The course and the cave**: the ground pushed, the air tapped. A hop on touch-down, not lift. A big hop at 56 px
   or more above Rock. The key by where across. A flick up off the ground hops too.
4. **One tap on a settings line both chooses and confirms it**, as on a phone. ERASE EVERYTHING still needs a
   three-second hold, and a tap only goes to it.
5. **A swipe left is "next"** (the carousel's way) on the song box and the ABOUT pages; a swipe right on a settings
   value is OCT-.
6. **Between two things: nothing**, with a grey ring, rather than the nearer guess.
7. **A second finger on a knob is left out**; on a key or button, both hold it.
8. **Buttons not drawn** stay on the strip; in FULL SCREEN a finger held 0.6 s on nothing brings the controls back.
   Without this, FULL SCREEN would have no GLO, FX or EDIT.
9. **Leaving FULL SCREEN**: a double click or tap now only works on the black at the sides, since on the picture
   two taps are two hops. Esc still works, and so does the FULL SCREEN OFF button that comes back with the controls.
10. **What shows that the screen can be touched**: a drawn finger tapping, the first three times BIG SCREEN opens
    (counted in the browser's storage, `fm-arcave-emu-touch-hint`); rings; the mouse's outline and hand pointer; the
    help line.
11. **Numbers**: 4 px a roll detent; 5 px a bar detent; 14 px a list line; 24° a geode spin step; 15° a NIGHT BLOOM
    click (as the knob); 9 px reach for small places; 50 ms the least a tap holds; 0.45 s to hold a line, 0.6 s to
    bring the controls back.
12. **Typed keys** (the name's letters, the pool's mute keys) do not slide on to the next key; played keys do.
13. **The song box** turns one song per 80 px of swipe; its arrows are taps only.

---

## Not tested, and not done

- **No real phone or tablet.** Touch was tested as Chrome's emulated touch (DevTools) and as fingers sent straight to
  the game in Node. Untried: iOS Safari and Android Chrome on a device, real latency, palm and edge touches, iOS's
  own double-tap zoom and its back-swipe at the screen's edges.
- **The ring of a finger is drawn into the game's own canvas** at 240 px, so it is pixelated like the game. On a
  phone it may be hidden under the finger; the outline under the mouse is mouse-only.
- **Loaded machines and instruments** can be touched only plainly (as keys) until `mm.h` / `mi.h` give them a way to
  name places. That is an API addition (`MM_API` / `MI_API` +1) and a change in what the bank holds, so it is a
  decision for Ben, not O3.
- **The places are a frame behind**: a finger finds what the last picture drew, up to 40 ms old. For a fast-turning
  geode the knocked part can be one off at the highest SPIN.
- **The rows marked "by reading"** in the O3 table have their places but no test reaches them (the welcome cards, the tickets strip, loaded machines and instruments, UNDERSONG's result and finale).
- **PLAY WITH MY FM-1**: a finger and the linked FM-1's controls add together as the panel's do, but this was not
  run with a real FM-1.
- **None of this runs on the FM-1**, by design.

---

## Where it is

| File | What |
|---|---|
| `web/emu/touch_places.h` | The kinds of place and how their arguments are packed; the browser's `TCH_AT`. |
| `web/emu/touch.h` | The core: the places of the last picture, the fingers, each kind's gesture, the knob detents handed over a frame at a time, the lists' steering, `web_touch`, `web_touch_places`, `web_peek` (tests). |
| `web/emu/web_host.c` | What the page holds and what fingers hold, told to the game together (`w_apply`); the core called before each frame, and after it to swap the places. |
| `web/emu/worklet.js`, `web/emu/index.html` | A finger to the game, what it landed on back, and the places with each frame when they change. |
| `web/emu/panel.js` | The pointer on the drawn screen (captured), the rings, the outline, the drawn finger, the controls brought back in FULL SCREEN, and leaving it. |
| `firmware/src/arcave/ac_base.h` | `TCH_AT`, `TCH_COVER`, `TCH_COVER_IF`: nothing, on the FM-1. |
| `firmware/src/arcave/*.h` | The places, beside what they are drawn by (about 190 lines in 24 files, each marked `(touch: ...)`). |
| `tests/touch_test.mjs` | Every screen played by fingers alone (UNDERSONG by two linked builds), the cases, and the rule against a place under an `if`. |
| `tests/touch_page_test.mjs` | Through the real page in headless Chrome: the mouse alone in BIG SCREEN, then a finger in a 375 × 740 upright window (about 100 s; left out by `--quick`). |
| `tests/panel_test.mjs` | The page's side in headless Chrome: BIG SCREEN and FULL SCREEN, the mouse, two fingers, one slid off, the rings, the controls brought back, the drawn finger counted. |
| `docs/touch/` | The GIFs and their scripts. |
