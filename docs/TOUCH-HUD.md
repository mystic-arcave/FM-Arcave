# The touch HUD in FULL SCREEN

Ben's request (2026-12-02), in short: in FULL SCREEN on a phone the FX button and everything the FX latch gives, GLO for
the settings, OCT- and OCT+ and the keyboard are lost; the controls should use the empty left and right sides, appear
when needed and then disappear, let the player choose as little HUD as possible while still giving every control the
picture does not draw, and show touching hints after 10 seconds. *"It should be intuitive so I want to try it without
extra instructions."*

**Round 2** (the same day, after Ben played round 1 on his phone held sideways): the opening was the tricky part. OCT-
and OCT+ came and went quickly on the title, then came again over the HUD's PLAY; the first lesson says to turn the knob
on the left of the FM-1 but the HUD's knob was on the right. His words: the HUD's controls *"timed with the firmware's
on screen tips and don't disappear unless the action has been taken, it is cancelled out, or dismissed by the user by
swiping away"*; the sides switchable, *"by default ... the knobs on the left and the keyboard half on the right"*; a
layout for each part of the game, *"a specific number of knobs between 1-7 ... on the left and a different set ... on
the right, with important buttons or keyboard keys underneath where it makes sense"*; the HUD 75 % opaque by default
with an opacity slider from 10 % to 100 %. [Round 2](#round-2-tips-layouts-opacity) says what that became.

The plan and the module contract are in `fm-1 arcave/touch-hud-prompts.md`. Round 1 was built by seven helpers (H1 core,
H2 the game's context, H3 like an app; H4 FX deck, H5 keyboard, H6 hints; H7 the whole), round 2 by three (H8 the
game's tips and the layouts, H9 the layout engine, H10 the opening and the whole again). **Nothing here is in the
FM-1's image**: `firmware/src/` is untouched, everything is the browser's. **Every choice below that is not in Ben's
words is a helper's or the lead's and may be overruled** ([Choices](#choices-to-overrule)).

![the opening at 844 x 390](touch-hud/sheet-opening.png)

![the walk at 844 x 390](touch-hud/sheet-844x390.png)

The pictures are the real page and the real game in headless Chrome with touch. The opening
([`touch-hud/opening/`](touch-hud/opening/)) at 844 x 390, 667 x 375 and with KNOBS: RIGHT, as a new player with empty
storage who touches only the HUD; the walk by `tests/hud_page_test.mjs` (`SHOTS=docs/touch-hud/844x390`); a tablet's size
([sheet](touch-hud/sheet-1180x820.png), **round 1's pictures, not taken again**). The sheets are made by
`tools/hud_sheet.py`.

## Contents

- [Round 2: tips, layouts, opacity](#round-2-tips-layouts-opacity)
- [The opening, tip by tip](#the-opening-tip-by-tip)
- [What it is, part by part](#what-it-is-part-by-part)
- [The settings](#the-settings)
- [The contract as built](#the-contract-as-built)
- [Tests](#tests)
- [Choices to overrule](#choices-to-overrule)
- [Not tested, and what a first-time player may still stumble on](#not-tested-and-what-a-first-time-player-may-still-stumble-on)
- [Where it is](#where-it-is)

---

## Round 2: tips, layouts, opacity

### The tips rule

A control that answers a tip the game is showing on the picture (the game's own words naming a button, a knob or the
keys) **comes at its home when the tip's first frame is drawn and stays while the tip is drawn**. It goes only when
1. the player did it (the game takes the tip away),
2. the game no longer asks (the tip is gone, the screen changed), or
3. the player flicks it toward its edge (a chip or a knob sideways, outward; a half of the keys flicked out past its
   outer edge, 60 px within 0.3 s). It then stays away for as long as that tip lasts; the tab still reaches it.

There is no 4 s tuck for these. Controls the game is *not* asking for keep round 1's quiet behaviour (an entry chip for
4 s, a light's chip; see below), except in **the opening** (the title, the course, its controls lesson), where nothing
comes that the picture does not ask for: no entry chips, no light's chips, no KEYS chip. FX latched stays at rest
everywhere (it is the player's own doing, and its way off).

**A control never moves while it shows, and a later one never takes its place.** Each layout gives each button a fixed
cell: the cells fill from the side's foot upward, the first at the outer edge (nearest the thumb), two to a row. A
button a screen does not have takes no cell, except the ones a layout keeps (PLAY's cell, where the prompts come and go:
FX latched beside it does not shift when PLAY comes) and a deliberate gap. Anything else a side holds (the screen's other
buttons, the knobs, the octave) lies *above* the layout's own cells, so it never pushes them. When a side has more cells
than room, it keeps the first ones whatever is called; a called one that was cut shows on the other side.

The game says which tips are showing through the `web_hud` block (`web/emu/web_host.c` `hud_tips()`, from the very
conditions the draw code uses), and `describe()` (`hud_ctx.js`) marks them `buttons[id].tip`, `knobs[id].tip`,
`keysTip`; a tipped control is always offered. The tips exported (H8): the title's CHANGE LANGUAGE (OCT- / OCT+) and its
fade in the wide shot; PRESS PLAY TO WAKE UP ROCK; FOR CONTROLS PRESS THE HOME BUTTON; the controls lesson (its foot:
PRESS HOME TO RETURN and PLAY: SKIP THIS STEP; ROLL: PRESETS; HOP and BIG HOP: the keys; the jump: both); ENTER ARCAVE /
PRESS PLAY; the cave's PLAY prompts and the Hat's page; the well's TURN A KNOB TO GO DOWN; DOUBLE JUMP's TURN A KNOB TO POWER UP (PRESETS: POWER UP); the lamp's KNOB 1-4 and its
hint page; the dish's helper pairs; a machine's card (PLAY, REC, HOME, ALGO KNOB, KNOB 1) and REC's box; the room's floor
boxes and HOME held (the Hat); the settings' foot; KEEP YOUR SONG; GLO held to the music room.

### The layouts

Every part of the game has a layout (`LAYOUTS` and `layoutName()` in `web/emu/hud_ctx.js`, made by H8): which knobs sit
on the left, which on the right, and what sits under them on each side: buttons, a half of the keyboard, or nothing. A
list names where each control lives; only those the screen says do something are kept, so one layout serves several
screens. A tipped control the layout does not name gets a home on the side that has its kind. Every other control is
still reachable (MORE, ALL KNOBS). The sides below are KNOBS: LEFT (Ben's default).

| layout | where | left | right | why |
|---|---|---|---|---|
| `title` | the title, the wide shot | OCT- | OCT+ at the foot, PLAY above it | the picture draws `<- OCT-` at the left and `OCT+ ->` at the right under CHANGE LANGUAGE; PLAY is the FM-1's right hand |
| `roll-keys` | the course, its controls lesson | PRESETS, a tall wheel | PLAY and HOME over a half of the keys | the lesson draws the left hand turning PRESETS and the right thumb on the keys: roll with one hand, jump with the other |
| `roll` | the cave, the well, the Hat, the room's floor | PRESETS, ALGORITHM | PLAY, GLO, FX, EDIT, HOME, SAVE, REC | roll with the left thumb (ALGORITHM, the jukebox's song, under it); the right on the prompts' PLAY and the buttons; the air over Rock is the jump |
| `card` | a game's card, a lesson's foot, a list | ALGORITHM, SELECT, PRESETS | KNOB 1 over PLAY, HOME, REC, GLO, EDIT | as the card reads: ALGO KNOB: CHOOSE SONG, KNOB 1: DIFFICULTY, then PRESS PLAY / REC |
| `menu` | settings, sheets, questions, the profile | ALGORITHM, SELECT, PRESETS, KNOB 1-4 | PLAY, GLO, HOME, REC, OCT, EDIT, SAVE, FX | ALGORITHM moves and PRESETS changes (the FM-1's left); OK, close and the answers at the right |
| `rings` | the jukebox's lamp | HOME, REC | KNOB 1-4 | the lamp says TURN 4 KNOBS ON RIGHT with its own arrow |
| `dish` | the jukebox's dish | ALGORITHM, PRESETS, SELECT over REC, PLAY, EDIT, OCT, HOME | KNOB 1-4 | the knobs as the FM-1 has them; REC with one hand, the dish's own drawn keys with the other (no keyboard half) |
| `split` | an instrument, the pool, ALL FOUR, the quick mix, the advanced dish | SELECT, ALGORITHM, PRESETS over PLAY, SEL, ENV, LFO, FX, SEQ, ARP ... | KNOB 1-4 | the seven split as on the FM-1; the buttons that give the knobs other work held by the left thumb while the right turns |
| `fx` | FX held, anywhere | the deck's seven | FX | held with one hand, set with the other |
| `play-keys` | JUICE WORKS played | KNOB 1-4 (the taps), SELECT | REC, ARP, SEQ over a half of the keys | the taps at the left, the keys under the taps at the right |
| `play` | a game played whose keys are drawn | its knobs | REC (pause), SEQ, LFO, ARP, HOME, OCT | the game's knobs at the left, its buttons at the right |
| `quiet` | anything else | what the screen offers: knobs | buttons | the contract's default |

The HUD switches layout when the context does, never under a finger: the side a finger holds stays as it is (and lets
go with it), the other side takes the new layout's knobs at once (GLO held: the quick mix's levels at the other side),
and the whole new layout comes when the finger lifts (H9).

**A half of the keys** that a layout puts under a side comes with the game's ask (`keysTip`), even where the picture
also draws keys (the lesson's little FM-1), and stays while it asks. It is **only as wide as its side**: the keys that
would reach over the FM-1's own screen are left out (at 844 x 390 five bottom keys and three top ones; at 667 x 375
four and two). Any key jumps, and both rows are there for HOP and BIG HOP. The whole keyboard, from the KEYS tool, is
always whole.

### KNOBS: LEFT / RIGHT

The setting KNOBS (in TOUCH CONTROLS) mirrors every layout: the knobs to the right, the buttons and keys to the left.
Default LEFT (Ben). One exception: on the title OCT- stays at the left and OCT+ at the right, where the picture's arrows
point.

### OPACITY

The whole HUD is 75 % opaque by default (Ben); OPACITY in TOUCH CONTROLS is a slider from 10 % to 100 % in steps of 5,
its value shown, dragged or tapped, kept in the browser. The see-through rules of round 1 (the keys at rest, a quiet
chip) multiply with it. The settings sheet itself, the notes and the hints' hand are not dimmed, so a player at 10 % can
still find the slider.

## The opening, tip by tip

What a new player meets, played by finger on the HUD alone at 844 x 390 (and checked at 667 x 375 and with KNOBS: RIGHT),
and what was wrong in round 2 as merged (H8 + H9) before H10:

| tip on the picture | the HUD now | what was wrong, and the change |
|---|---|---|
| (the title, 0-3 s) | nothing | - |
| CHANGE LANGUAGE `<- OCT-  OCT+ ->`, from 3.2 s ([01](touch-hud/opening/01-title-language.png)) | OCT- at the lower left, OCT+ at the lower right, level with each other, under the drawn line | OCT+ stood higher than OCT-, then **moved up a row** when the wide shot came (the screen's other buttons were in the same grid, filling from the top). Now the layout's own cells are fixed from the foot up |
| PRESS PLAY TO WAKE UP ROCK, with the language tip still fading ([02](touch-hud/opening/02-wake-play.png)) | PLAY above OCT+; OCT- / OCT+ stay where they were until the language tip's last frame | PLAY came beside OCT+ in the same row, OCT+ having moved (Ben's "interrupting the HUD's play button"). Now PLAY has its own cell above OCT+ |
| (Rock waking) | nothing | a KEYS chip (SHOW KEYBOARD) came for 5 s, asked for by nothing. Now no KEYS chip in the opening |
| FOR CONTROLS PRESS THE HOME BUTTON ([03](touch-hud/opening/03-course-home.png)) | HOME at the right | - |
| the lesson: ROLL, TURN KNOB TO ROLL ([04](touch-hud/opening/04-lesson-roll.png)) | PRESETS / ROLL, a tall wheel at the left, where the lesson's drawn hand turns it; HOME / CLOSE and PLAY / SKIP STEP at the right | **PLAY came exactly where HOME had just been tapped** (HOME moved one cell when PLAY joined the list): a second tap would skip a step. Now HOME keeps its cell and PLAY has its own. PLAY said NEXT STEP; the picture says SKIP THIS STEP: now SKIP STEP |
| HOP: BOTTOM KEYS, BIG HOP: TOP KEYS ([05](touch-hud/opening/05-lesson-hop.png)) | a half of the keys at the lower right, five bottom keys and three top ones, inside the side | **no keys came at all** (the lesson draws a little FM-1 with keys, and a half was only brought where the picture draws none); the hint hand then pointed at HOME / CLOSE, leading out of the lesson. Now the layout's half comes with the ask, cut to its side so the drawn FM-1 and the hand on its keys stay clear, and the hint shows the keys first (exits last) |
| HOP WHEN ROLLING OVER WHITE KEYS ([06](touch-hud/opening/06-lesson-jump.png)) | the knob at the left and the keys at the right together | - |
| ALL DONE: PRESS HOME TO RETURN ([07](touch-hud/opening/07-lesson-end.png)) | HOME alone | - |
| (the course) | nothing; the hints show the ground pushed and the air tapped after 10 s | - |
| ENTER ARCAVE / PRESS PLAY ([08](touch-hud/opening/08-cave-mouth.png)) | PLAY / GO IN at the right, in the same cell as the lesson's PLAY | - |
| (the cave) | GLO / SETTINGS for 4 s (round 1's entry chip: outside the opening) | - |

Using each control did the thing: the HUD's PRESETS rolled Rock and finished ROLL; a bottom key and a top key finished
HOP and BIG HOP; PLAY skipped the jump; HOME closed the lesson; PLAY went into the cave. `tests/hud_page_test.mjs` checks
all of this at every 150 ms look, the KNOBS: RIGHT mirror (the knob right, PLAY and the keys left) and OPACITY.
With KNOBS: RIGHT ([09](touch-hud/opening/09-lesson-knobs-right.png)) and at 667 x 375
([10](touch-hud/opening/10-lesson-667.png)) the same holds; at 667 x 375 a side is 146 px and the rails' 164 px reach
9 px over the edge of the FM-1's screen (the black frame round its picture), for chips at least 44 px wide.

## What it is, part by part

The HUD is on only in FULL SCREEN on a touch device (a coarse pointer, or a finger seen). A mouse on a computer keeps
the old "peek" (hold the button on an empty place). Outside FULL SCREEN nothing changes: the drawn FM-1, BIG SCREEN with
its strip and knobs.

**At rest: two slim tabs** at the middle of the left and right edges (moved up or down out of the way of a chip at
rest or a half of the keys on their side), nothing else
([13-cave-rest](touch-hud/844x390/13-cave-rest.png)). The FM-1's own 240 middle columns are never covered unless the
player opens something.

**Chips come by themselves, and go** ([12-cave-entry](touch-hud/844x390/12-cave-entry.png)). A chip is a button with
its name and, small under it, what it does here (`GLO` / `SETTINGS`), at its home in the layout. It comes:
- while a tip on the picture names it, until done, no longer asked, or flicked away ([round 2](#the-tips-rule));
- while the game makes a button's light breathe, the picture does not draw that button and the game offers it here (it
  pulses with the light, and goes when the light goes; round 2: a breathing light alone, on a button the game does not
  offer, brings nothing - OCT- / OCT+ breathe for seconds after the language tip has gone);
- for 4 s on entering a screen, for a button the game offers there (prio 2) that the picture does not draw - **unless
  the player has already used that button where it did the same thing** (H7);
- for 4 s when a light comes on and stays on for half a second, on a button that does something here (H7);
- while FX is latched (`FX` / `LATCHED`, [17](touch-hud/844x390/17-cave-fx-latched.png)), and while a chip is locked.

**The sides.** A tap on a tab, or a drag in from the edge, opens that side over the scenery; its panel comes up behind
the controls already at their homes, and the rest of the side shows round them. A side closes 4 s after its last touch
(never under a finger), at a tap on its handle, or dragged back to the edge. The picture stays playable. Which side holds
what is the layout's ([round 2](#the-layouts)); by default the knobs are at the left and the buttons at the right.
- **The buttons' side** ([10](touch-hud/844x390/10-course-left-rail.png)): those that do something here, each with
  what it does, offered first, then those the picture does not draw; OCT- and OCT+ with the keys' octave between them
  where it means something; MORE (all fourteen as the FM-1 has them, each with what it does here,
  [30](touch-hud/844x390/30-all-four.png)); at its head the tools KEYS, HUD (the settings) and EXIT (EXIT FULL
  SCREEN). When the screen has more buttons than the side holds, MORE says how many more are here
  ([28](touch-hud/844x390/28-instrument-sel-held.png)); the list never runs off the window and the tools never move.
- **The knobs** ([26](touch-hud/844x390/26-room-quick-mix.png)): a thumbwheel for each knob the layout puts on a side
  (one alone is a tall wheel, two or three stand side by side, more in two columns), named with what it turns
  (`PRESETS` / `ROLL`), dragged up (clockwise) or down, a detent every 9 px; ALL KNOBS for the seven.
- **Held buttons.** A chip is held as long as the finger is on it; dragged toward the middle and let go it stays held
  (HELD, pink); a tap lets it go. A button that does something when held shows a small ring mark; held, the chip says
  what holding does (QUICK MIX, SHAPE KNOBS, HOW TO PLAY ...), and where holding gives the knobs other work (an
  instrument's SEL / ENV / LFO / ARP / SEQ / FX, GLO's quick mix) the knobs' side opens by itself with their new names.

**FX** (H4, [16](touch-hud/844x390/16-cave-fx-held.png), [18](touch-hud/844x390/18-cave-fx-deck.png)). Held, a ring
runs round the chip for the 500 ms that latch; when the game latches, the chip says LATCHED and stays at rest, its lamp
flashing on each firing. While FX is held the knobs' side becomes the deck: the effect (its name large, the twelve as
dots, tapped or scrubbed), HOW OFTEN (SELECT), STRENGTH, the effect's two qualities by their own names, VOLUME and
GLITCH. A tap on the lit chip unlatches. The game's rules (docs/FX.md) are kept as they are: a hold of 500 ms with no
knob turned latches, so holding FX to open the deck and then setting it leaves it latched; a tap lets it go.

**The keyboard** (H5, [11](touch-hud/844x390/11-course-keyboard.png)). Half at the lower left, half at the lower right,
the middle left free (123 px at 844 x 390), stroked as the panel's keys are, showing the keys' lights, see-through until
touched. It comes by the KEYS tool, and is offered (the tool pulses; the first time on a kind of screen a KEYS chip comes
at the buttons' side's lower corner for 5 s, above any chip at rest there; never in the opening) where keys play and the
picture draws none. What the player chose is kept for that kind of screen. With it up, the octave row (OCT- [octave]
OCT+, the buttons' side's own) is called beside it. Round 2: a layout may own one half, which comes alone with the
game's ask, cut to its side ([the layouts](#the-layouts)).

**Hints** (H6, [14](touch-hud/844x390/14-cave-hint-follow.png)). When for 10 s nothing that does anything has been
touched, Ben's pointing hand shows one thing that can be touched now, in this order: what a tip on the picture asks for
(round 2, H10: a button that takes the player on, then the knob, then the keys, and last a button that only closes,
skips or leaves); a chip whose light breathes; on the
course and in the cave the ground pushed and a tap over Rock; a button offered here and never used; the most useful
drawn place (a row of drawn keys is brushed along, H7); the KEYS tool where keys play and none are drawn; a knob offered
here and drawn nowhere (H7). A hint that taps a tab leads on: when that rail is then opened, the hand goes straight to
the button, tool or knob it was about (H7). The same hint three times with nothing right touched: the next one; after a
full round, the buttons' rail opens once. Near the window's foot the hand points down from above (H7).

**Like an app** (H3): no zoom, scroll, selection or long-press menu in FULL SCREEN; the screen kept awake; sound resumed
when the page comes back; landscape locked where allowed; installable (`web/emu/app/`); on an iPhone the picture as large
as the window allows and a tip to add it to the home screen. `tools/serve_https.py` serves a build to a phone on the
same Wi-Fi.

**Upright** ([34](touch-hud/844x390/34-upright.png)-[36](touch-hud/844x390/36-upright-keyboard.png)). The page first
asks to turn the phone (TAP TO PLAY UPRIGHT INSTEAD). Upright, the buttons and knobs that do something here are laid
out under the square picture, no rails; the FX deck lays its five faders in one row; with the keyboard up the controls
above it scroll with a finger (H7).

## The settings

The HUD tool opens TOUCH CONTROLS (it fits a phone on its side whole, H7), kept in the browser
(`localStorage` `fm-arcave-hud`):

| | | |
|---|---|---|
| HUD | **AUTO** / QUIET / HIDDEN | QUIET: tabs fainter, chips only for tips, breathing lights and FX latched, no entry chips. HIDDEN: nothing at rest, not even tabs, not even a tip's control; a drag in from either edge still opens the sides (a note says so once, when HIDDEN is chosen or FULL SCREEN entered at HIDDEN: a new player, at AUTO, never sees it) |
| HINTS | **ON** / OFF | |
| KEYBOARD | **OFFERED** / WHEN ASKED | |
| KNOBS | **LEFT** / RIGHT | round 2: which side the knobs are on in every layout (the buttons and keys take the other); RIGHT mirrors every layout (round 1 had BUTTONS: LEFT / RIGHT, buttons left by default) |
| SIZE | S / **M** / L | chips 44 / 48 / 56 px |
| OPACITY | 10 % - **75 %** - 100 % | round 2: a slider, steps of 5; the settings sheet, notes and the hints' hand are not dimmed |

Whatever the level, every button and knob can be reached from the edges: `tests/hud_page_test.mjs` opens MORE and ALL
KNOBS and finds all 14 buttons and 7 knobs whole on the window on the course, in the cave, the upgrades, the room's
floor, an instrument, and in the cave at HIDDEN with FX latched (by edge swipes).

Other things kept in the browser: `fm-arcave-hud-keys` (the keyboard per kind of screen), `fm-arcave-hud-known` (the
buttons used where they did a thing: no entry chip, no hint for them again), `fm-arcave-hud-hint-used`,
`fm-arcave-hud-hidden-note`.

## The contract as built

`touch-hud-prompts.md`, "The contract between the modules", with "After phase 1" and "After phase 2", is right; these
are the additions since:
- `web/emu/hud.js` `mountHud(host, api)` -> `hud`: fed by `panel.js` (`active`, `leds`, `places`, `ctx`, `touch`);
  events `active leds places ctx touch pref used rail oct`; `hud.state` (`active leds places ctx level oct roll`);
  `pref`/`setPref`, `zone(left|right|bl|br|over|deck)`, `tool(name, svg, onTap)` -> `{pulse, lit, el}`, `chipRect(id)`,
  `press`, `turn`, `key`, `rail(side, on)`, `railOpen(side)`, `settings(on)`, `usedAt()`, `releaseAll()`, `emit`,
  `keep(id, on)`; **H7:** `knows(id)` (used where it did what it does now), `forgetKnown()`.
- `web/emu/hud_ctx.js` `describe(raw)` -> the context (`scene id modal buttons knobs keys keysDrawn keysBy oct held fx`)
  from the game's block `web_hud()` (`web/emu/web_host.c`), sent by the worklet as `frame.hud` when it changes.
- `web/emu/hud_fx.js` (H4) adds `hud.octPair()` and the `"oct"` event; `hud_keys.js` (H5) leaves `hud.keyboard`
  `{shown(), set(on), tool, chip, keyAt}` and now shows `hud.octPair()` above its left half; `hud_hint.js` (H6) leaves
  `hud.hints` `{time, log, showing, idle, candidates, pose, show, forget, canvas}`.
- `web/emu/appshell.js` (H3) `appShell({fm, isFull, audio})`, CSS variables `--sal --sar --sat --sab --app-w --app-h`.
- The real page in a test: `document.getElementById("fm").fmHud`; the worklet's `call` hook reaches screens.
- **Round 2.** `describe()` adds `buttons[id].tip`, `knobs[id].tip`, `keysTip` and `layout` `{name, left, right}`, each
  side `{knobs, under: "buttons" | "keys" | "none", buttons, slots}`: `slots` (H10) is `buttons` as the HUD's cells, in
  the layout's order, `null` an empty cell (a gap, or a kept cell whose button this screen lacks). With no `layout` the
  HUD uses the contract's default. `hud.js` adds `hud.layout()` (the layout as shown, sides mirrored already),
  `hud.homeSide(key)`, `hud.knobRect(enc)`, `hud.called()` (the controls at rest now: `b7`, `e2`, `oct`),
  `hud.dismiss(key)` and the events `"layout"`, `"called"`, `"dismiss"` (`"keys"` when a half of the keys is flicked
  away); `OPACITY` and `resolveLayout(ctx, knobsRight)` are exported.

## Tests

| test | what |
|---|---|
| `tests/hud_test.mjs` | the core with the panel alone (H1) |
| `tests/hud_ctx_test.mjs` | the context, the wasm in Node (H2) |
| `tests/appshell_test.mjs` | like an app (H3) |
| `tests/hud_fx_test.mjs` | the FX deck, held buttons, the octave, on the real page (H4) |
| `tests/hud_keys_test.mjs` | the keyboard (H5) |
| `tests/hud_hint_test.mjs` | the hints (H6) |
| `tests/hud_layout_test.mjs` | round 2's layouts, tips, flicks, a switch under a held button, OPACITY, with made-up contexts (H9) |
| `tests/hud_page_test.mjs` | **the opening** (H10): as a new player, looked at every 150 ms from the title to the course after the lesson - each tip's control at rest at its home and staying, nothing untipped, no KEYS chip, nothing moving, overlapping or over the FM-1's screen, OCT- left / OCT+ right and level, PLAY apart from them, HOME right, the lesson's knob left and its keys right and inside their side, the hint on the keys, the HUD's knob and keys doing the lesson's steps, the end card's HOME; KNOBS: RIGHT mirrored; OPACITY 75 % by default, 10 % at the slider's foot, 75 % kept. Then **the whole walk** (H7), about 3.5 minutes in all on an idle machine (each part says its time; the run's cap is 10 minutes; the game's pictures a second are measured and too few fail the run): from LANDSCAPE by finger through the title, the course (roll, jump, the keyboard, a key hops, OCT), the cave (GLO's chip, the GLO hint and its follow-on, the settings and back, FX tapped / latched / unlatched, the deck, EDIT), the dish (spun by its knob strip, REC, a song on the keyboard), a machine (started, paused and left by REC), the room (HOME held, GLO held, an instrument's strip, SEL held, OCT+, the pool, ALL FOUR and PLAY held), reachability, QUIET and HIDDEN with FX latched, upright and back, the browser's back, EXIT |

All are in `tests/run_arcave_tests.sh` (area `link`).

## Choices to overrule

Ben's own (round 1): the sides for the controls, controls that come when needed and go, a choice of how much HUD, the
keyboard as an optional overlay split lower left / lower right, hints after 10 s, his pointing hand. **Round 2**: the
HUD's controls timed with the game's tips, gone only when done, no longer asked or swiped away; the sides switchable,
knobs left and the keyboard half right by default; a layout per part of the game (one to seven knobs a side, buttons or
keys under them); 75 % opaque by default with an opacity slider from 10 % to 100 %.

The lead's, round 2 (the plan): controls the game is not asking for keep round 1's quiet behaviour; a chip never moves
and a later one never takes an earlier one's place, one home per layout; the setting named `KNOBS: LEFT / RIGHT`
mirroring every layout; OPACITY in steps of 5, the settings sheet and the hand not dimmed; QUIET still shows tips,
HIDDEN does not.

H8's: the tips exported and their conditions (`web_host.c` `hud_tips()`); the twelve layouts and which screen has which
([the table](#the-layouts)); in the opening every untipped control lowered so nothing else is offered; rolling named on
PRESETS (the knob the lesson draws).

H9's: the layout engine (the room for knobs: one a tall wheel, two or three side by side, more in two columns); a
called chip at rest waits 90 ms before it presses so a flick toward the edge sends it away unpressed; a breathing light
alone brings no chip once the game's context exists; a layout switch under a finger changes only the other side; the
slider's look.

H10's (this round's last helper):
- the layout's own buttons in fixed cells, filled from the side's foot upward, the first at the outer edge; a button
  a screen lacks takes no cell, except a cell the layout keeps (PLAY's, the dish's REC and PLAY, the lamp's HOME, a
  game's REC); everything else the side holds lies above them; on a side too short, the first cells are kept whatever
  is called;
- the title: OCT- and OCT+ level at the foot under the drawn line, PLAY above OCT+; on the title OCT- stays left and
  OCT+ right with KNOBS: RIGHT;
- a layout's half of the keys comes with the game's ask even where the picture draws keys, cut to its side (the keys
  over the FM-1's screen left out); flicked out past its outer edge (60 px in 0.3 s) it goes for that ask;
- no KEYS chip in the opening; the KEYS chip lifted above chips at rest; tabs kept off chips at rest and off a half of
  the keys;
- the hint order for tips: a button that takes the player on, the knob, the keys, then a button that only closes,
  skips or leaves;
- words: the lesson's PLAY says SKIP STEP (the picture: PLAY: SKIP THIS STEP); a game card's KNOB 1 says DIFFICULTY
  (the picture: KNOB 1: DIFFICULTY);
- the emulator page's help line: knobs left, buttons and keys right, the controls the game asks for come by themselves.

The lead's (round 1 plan): left thumb buttons / right thumb knobs (round 2: reversed by Ben); tabs, chips and rails; chips that lock when dragged in;
the FX deck; the keyboard offered where keys play and none are drawn, remembered per kind of screen; AUTO / QUIET /
HIDDEN and the other settings; the look (dark see-through panels, thin grey outlines, white names with a small grey line,
teal for what is on).

The helpers' (from the code; their reports have more):
- H1: tabs 44 x 104 with a 6 x 56 bar; rails close after 4 s; a chip locks after 36 px inward; entry chips 4 s; the
  settings' words (`CONTROLS COME WHEN NEEDED, THEN GO` ...); the HIDDEN note; upright without rails.
- H2: every screen's table of what each button and knob does, and the 14-letter names.
- H3: no service worker; the turn-your-phone screen; the iPhone tip.
- H4: the deck's layout; the ring for a hold; the LATCHED lamp on the beat; the hold mark.
- H5: keys at least 40 px on a phone on its side, halves reaching inward (the whole keyboard; round 2's layout half is
  cut to its side); see-through at a quarter; solid 2 s after a touch; the KEYS chip for 5 s.
- H6: the order of hints; 2.6 s a hint; three times then the next; the round opening the buttons' rail.
- **H7:**
  - a button used where it did a thing is not offered again by an entry chip or a hint there (storage `fm-arcave-hud-known`);
  - a light's chip only for a button the game says does something here, and only after 0.5 s steady (the dish's effect
    lights made SEL, ENV, LFO chips flicker);
  - the buttons' rail holds what fits, undrawn before drawn; the rest under MORE, which now says what each does;
  - chips keep their places while the rail is open; MORE and ALL KNOBS stay open while their rail is;
  - one octave pair (H4's) beside the keyboard;
  - the keyboard is not offered on the title nor where the picture is the keys or the air (the course and the cave:
    the hints already teach the tap over Rock), and the KEYS chip waits for a screen to settle 1.2 s; it is not laid
    over a picture that is a keyboard unless asked for there, and then it lasts for that kind of screen;
  - **the keyboard over the ground** (settle point 3): kept as H5 made it. Rolling between the halves (123 px at
    844 x 390) and above them works, a key hops Rock, and Rock rolls above the keys; the test checks rolling with the
    keyboard up. Since the course does not offer the keyboard, it is there only when asked for;
  - hints lead on from a tab to the thing; knob hints where a knob is offered and drawn nowhere; drawn key rows
    brushed; the hand flipped near the foot;
  - the BIG SCREEN ghost hand is not drawn when a phone goes straight to FULL SCREEN with the HUD (two hands
    disagreed), and its count is given back;
  - upright scrolls by finger; the deck's faders in one row there;
  - the emulator page's help line about touch.
- Settle point 7, names: the game's own FX helper boxes say SIZE and MOTION for KNOB 3 and KNOB 2 while the deck uses
  each effect's own names (WIDTH, SPEED ...). Left as it is (the game's text is the firmware's).

## Not tested, and what a first-time player may still stumble on

Not tested: **real phones** (all of this is headless Chrome with touch emulation; nothing of round 2 has been on a phone), **iOS Safari** (no full screen for
pages, `:has()` and `touch-action` behaviour, the home-screen app), **Android Chrome** (the back press, the address bar,
the wake lock, landscape lock), real multi-touch timing, sound on a phone.

Android's back press (settle point 6): in headless Chrome `history.back()` in FULL SCREEN leaves the page in FULL
SCREEN with the game running (the app shell's guard entry is taken). What a real Android back gesture does (it may
first leave the browser's full screen) is not known.

What a player who has never seen it may still stumble on:
- the two tabs are faint; nothing says "touch me" until a chip comes or a hint taps one (by design, Ben's "not
  obtrusive"; the first hint comes after 10 s);
- holding FX to open the deck latches the effect after half a second (the game's rule); a tap on the lit FX chip
  unlatches, but nothing says so except LATCHED;
- the knob strips are vertical: a sideways drag does nothing;
- MORE holds the buttons a busy screen (an instrument) has no room for in the first list;
- at 667 x 375 the keyboard's keys are 29 px wide (eight in each half do not fit at 40 px); the lesson's half there has
  four bottom keys and two top ones;
- the sides' panels are at least 164 px wide, so at 667 x 375 (146 px a side) a chip at rest reaches 9 px over the black
  frame round the FM-1's picture;
- flicking a control away is not taught anywhere (a flick toward the edge); a half of the keys goes only with a quick
  flick out past its outer edge, which a quick glissando to the edge would also do;
- round 2 tips not exported (H8's list): UNDERSONG's lines, the advanced dish's footers, the profile and shop footers,
  JUICE WORKS' in-play hints, NIGHT BLOOM's tune line, the room's instrument lessons (gone since R1), ALL FOUR's footers, the scores
  sheet's foot. There, controls come only by round 1's rules;
- the note "TOUCH IN FULL SCREEN IS NOT ALL TESTED YET ..." (Ben's, 2026-12-01) shows over the top of the picture for
  7 s on the first FULL SCREEN of a visit: for a new player that is over the title's art (not over a tip).
- upright, the controls under the picture scroll, but nothing shows a scroll bar;
- locking a chip by dragging it inward is not taught anywhere.

## Where it is

`web/emu/hud.js`, `hud_ctx.js`, `hud_fx.js`, `hud_keys.js`, `hud_hint.js`, `appshell.js`, `app/`, `panel.js` (mounts
and feeds it), `index.html` (passes `frame.hud`, the app shell), `web/emu/web_host.c` and `worklet.js` (the context's
block), `tools/serve_https.py`, `tools/hud_sheet.py`, the tests above, `docs/touch-hud/`.
