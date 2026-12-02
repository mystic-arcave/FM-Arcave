# The touch HUD in FULL SCREEN

Ben's request (2026-12-02), in short: in FULL SCREEN on a phone the FX button and everything the FX latch gives, GLO for
the settings, OCT- and OCT+ and the keyboard are lost; the controls should use the empty left and right sides, appear
when needed and then disappear, let the player choose as little HUD as possible while still giving every control the
picture does not draw, and show touching hints after 10 seconds. *"It should be intuitive so I want to try it without
extra instructions."*

The plan and the module contract are in `fm-1 arcave/touch-hud-prompts.md`. It was built by seven helpers in three
phases (H1 core, H2 the game's context, H3 like an app; H4 FX deck, H5 keyboard, H6 hints; H7 the whole, tested and
polished). **Nothing here is in the FM-1's image**: `firmware/src/` is untouched, everything is the browser's.
**Every choice below that is not in Ben's words is a helper's or the lead's and may be overruled**
([Choices](#choices-to-overrule)).

![the walk at 844 x 390](touch-hud/sheet-844x390.png)

The pictures are the real page and the real game in headless Chrome with touch, taken by `tests/hud_page_test.mjs`
(`SHOTS=docs/touch-hud/844x390`) and at a tablet's size ([sheet](touch-hud/sheet-1180x820.png)); the sheets are made by
`tools/hud_sheet.py`.

## Contents

- [What it is, part by part](#what-it-is-part-by-part)
- [The settings](#the-settings)
- [The contract as built](#the-contract-as-built)
- [Tests](#tests)
- [Choices to overrule](#choices-to-overrule)
- [Not tested, and what a first-time player may still stumble on](#not-tested-and-what-a-first-time-player-may-still-stumble-on)
- [Where it is](#where-it-is)

---

## What it is, part by part

The HUD is on only in FULL SCREEN on a touch device (a coarse pointer, or a finger seen). A mouse on a computer keeps
the old "peek" (hold the button on an empty place). Outside FULL SCREEN nothing changes: the drawn FM-1, BIG SCREEN with
its strip and knobs.

**At rest: two slim tabs** at the middle of the left and right edges, nothing else
([07-cave-rest](touch-hud/844x390/07-cave-rest.png)). The FM-1's own 240 middle columns are never covered unless the
player opens something.

**Chips come by themselves, and go** ([06-cave-entry](touch-hud/844x390/06-cave-entry.png)). A chip is a button with
its name and, small under it, what it does here (`GLO` / `SETTINGS`). It comes:
- while the game makes a button's light breathe and the picture does not draw that button (it pulses with the light,
  and goes when the light goes: HOME / ALL FOUR on the room's floor, [19](touch-hud/844x390/19-room-floor.png));
- for 4 s on entering a screen, for a button the game offers there (prio 2) that the picture does not draw - **unless
  the player has already used that button where it did the same thing** (H7);
- for 4 s when a light comes on and stays on for half a second, on a button that does something here (H7);
- while FX is latched (`FX` / `LATCHED`, [11](touch-hud/844x390/11-cave-fx-latched.png)), and while a chip is locked.

**The rails.** A tap on a tab, or a drag in from the edge, opens that side over the scenery. A rail closes 4 s after
its last touch (never under a finger), at a tap on its handle, or dragged back to the edge. The picture stays playable.
- **Left, the buttons** ([04](touch-hud/844x390/04-course-left-rail.png)): those that do something here, each with
  what it does, offered first, then those the picture does not draw; OCT- and OCT+ with the keys' octave between them
  where it means something; MORE (all fourteen as the FM-1 has them, each with what it does here,
  [24](touch-hud/844x390/24-all-four.png)); at the foot the tools KEYS, HUD (the settings) and EXIT (EXIT FULL
  SCREEN). When the screen has more buttons than the rail holds, MORE says how many more are here
  ([22](touch-hud/844x390/22-instrument-sel-held.png)); the list never runs off the window and the tools never move.
- **Right, the knobs** ([20](touch-hud/844x390/20-room-quick-mix.png)): a strip for each knob that does something
  here, named with what it turns (`KNOB 1` / `ROLL`), dragged up (clockwise) or down, a detent every 9 px; ALL KNOBS
  for the seven.
- **Held buttons.** A chip is held as long as the finger is on it; dragged toward the middle and let go it stays held
  (HELD, pink); a tap lets it go. A button that does something when held shows a small ring mark; held, the chip says
  what holding does (QUICK MIX, SHAPE KNOBS, HOW IT WORKS ...), and where holding gives the knobs other work (an
  instrument's SEL / ENV / LFO / ARP / SEQ / FX, GLO's quick mix) the knobs' side opens by itself with their new names.

**FX** (H4, [10](touch-hud/844x390/10-cave-fx-held.png), [12](touch-hud/844x390/12-cave-fx-deck.png)). Held, a ring
runs round the chip for the 500 ms that latch; when the game latches, the chip says LATCHED and stays at rest, its lamp
flashing on each firing. While FX is held the knobs' side becomes the deck: the effect (its name large, the twelve as
dots, tapped or scrubbed), HOW OFTEN (SELECT), STRENGTH, the effect's two qualities by their own names, VOLUME and
GLITCH. A tap on the lit chip unlatches. The game's rules (docs/FX.md) are kept as they are: a hold of 500 ms with no
knob turned latches, so holding FX to open the deck and then setting it leaves it latched; a tap lets it go.

**The keyboard** (H5, [05](touch-hud/844x390/05-course-keyboard.png)). Half at the lower left, half at the lower right,
the middle left free (123 px at 844 x 390), stroked as the panel's keys are, showing the keys' lights, see-through until
touched. It comes by the KEYS tool, and is offered (the tool pulses; the first time on a kind of screen a KEYS chip comes
at the lower left for 5 s) where keys play and the picture draws none. What the player chose is kept for that kind of
screen. It folds a half away while the rail on its side is open. Above the left half, the same OCT- [octave] OCT+ pair
the rest of the HUD uses (one pair, hidden while the buttons' rail is open).

**Hints** (H6, [08](touch-hud/844x390/08-cave-hint-follow.png)). When for 10 s nothing that does anything has been
touched, Ben's pointing hand shows one thing that can be touched now, in this order: a chip whose light breathes; on the
course and in the cave the ground pushed and a tap over Rock; a button offered here and never used; the most useful
drawn place (a row of drawn keys is brushed along, H7); the KEYS tool where keys play and none are drawn; a knob offered
here and drawn nowhere (H7). A hint that taps a tab leads on: when that rail is then opened, the hand goes straight to
the button, tool or knob it was about (H7). The same hint three times with nothing right touched: the next one; after a
full round, the buttons' rail opens once. Near the window's foot the hand points down from above (H7).

**Like an app** (H3): no zoom, scroll, selection or long-press menu in FULL SCREEN; the screen kept awake; sound resumed
when the page comes back; landscape locked where allowed; installable (`web/emu/app/`); on an iPhone the picture as large
as the window allows and a tip to add it to the home screen. `tools/serve_https.py` serves a build to a phone on the
same Wi-Fi.

**Upright** ([28](touch-hud/844x390/28-upright.png)-[30](touch-hud/844x390/30-upright-keyboard.png)). The page first
asks to turn the phone (TAP TO PLAY UPRIGHT INSTEAD). Upright, the buttons and knobs that do something here are laid
out under the square picture, no rails; the FX deck lays its five faders in one row; with the keyboard up the controls
above it scroll with a finger (H7).

## The settings

The HUD tool opens TOUCH CONTROLS (it fits a phone on its side whole, H7), kept in the browser
(`localStorage` `fm-arcave-hud`):

| | | |
|---|---|---|
| HUD | **AUTO** / QUIET / HIDDEN | QUIET: tabs fainter, chips only for breathing lights and FX latched, no entry chips. HIDDEN: nothing at rest, not even tabs; a drag in from either edge still opens the rails (a first-time note says so) |
| HINTS | **ON** / OFF | |
| KEYBOARD | **OFFERED** / WHEN ASKED | |
| BUTTONS | **LEFT** / RIGHT | which side has the buttons (the knobs take the other) |
| SIZE | S / **M** / L | chips 44 / 48 / 56 px |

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

## Tests

| test | what |
|---|---|
| `tests/hud_test.mjs` | the core with the panel alone (H1) |
| `tests/hud_ctx_test.mjs` | the context, the wasm in Node (H2) |
| `tests/appshell_test.mjs` | like an app (H3) |
| `tests/hud_fx_test.mjs` | the FX deck, held buttons, the octave, on the real page (H4) |
| `tests/hud_keys_test.mjs` | the keyboard (H5) |
| `tests/hud_hint_test.mjs` | the hints (H6) |
| `tests/hud_page_test.mjs` | **the whole walk** (H7), about 2.5 minutes: from LANDSCAPE by finger through the title, the course (roll, jump, the keyboard, a key hops, OCT), the cave (GLO's chip, the GLO hint and its follow-on, the settings and back, FX tapped / latched / unlatched, the deck, EDIT), the dish (spun by its knob strip, REC, a song on the keyboard), a machine (started, paused and left by REC), the room (HOME held, GLO held, an instrument's strip, SEL held, OCT+, the pool, ALL FOUR and PLAY held), reachability, QUIET and HIDDEN with FX latched, upright and back, the browser's back, EXIT |

All are in `tests/run_arcave_tests.sh` (area `link`).

## Choices to overrule

Ben's own: the sides for the controls, controls that come when needed and go, a choice of how much HUD, the keyboard
as an optional overlay split lower left / lower right, hints after 10 s, his pointing hand.

The lead's (the plan): left thumb buttons / right thumb knobs; tabs, chips and rails; chips that lock when dragged in;
the FX deck; the keyboard offered where keys play and none are drawn, remembered per kind of screen; AUTO / QUIET /
HIDDEN and the other settings; the look (dark see-through panels, thin grey outlines, white names with a small grey line,
teal for what is on).

The helpers' (from the code; their reports have more):
- H1: tabs 44 x 104 with a 6 x 56 bar; rails close after 4 s; a chip locks after 36 px inward; entry chips 4 s; the
  settings' words (`CONTROLS COME WHEN NEEDED, THEN GO` ...); the HIDDEN note; upright without rails.
- H2: every screen's table of what each button and knob does, and the 14-letter names.
- H3: no service worker; the turn-your-phone screen; the iPhone tip.
- H4: the deck's layout; the ring for a hold; the LATCHED lamp on the beat; the hold mark.
- H5: keys at least 40 px on a phone on its side, halves reaching inward; see-through at a quarter; solid 2 s after a
  touch; the KEYS chip for 5 s.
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

Not tested: **real phones** (all of this is headless Chrome with touch emulation), **iOS Safari** (no full screen for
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
- at 667 x 375 the keyboard's keys are 29 px wide (eight in each half do not fit at 40 px);
- upright, the controls under the picture scroll, but nothing shows a scroll bar;
- locking a chip by dragging it inward is not taught anywhere.

## Where it is

`web/emu/hud.js`, `hud_ctx.js`, `hud_fx.js`, `hud_keys.js`, `hud_hint.js`, `appshell.js`, `app/`, `panel.js` (mounts
and feeds it), `index.html` (passes `frame.hud`, the app shell), `web/emu/web_host.c` and `worklet.js` (the context's
block), `tools/serve_https.py`, `tools/hud_sheet.py`, the tests above, `docs/touch-hud/`.
