# FM-ARCAVE

**The Mystic Arcave on the M-VAVE FM-1: a music game you play with the knobs and the keys.**

<p align="center"><img src="docs/screen.gif" width="240" alt="FM-ARCAVE's title: a wizard's hat with one eye over the name, its brim moving"></p>

Wake up Rock, roll down to the cave, and mend the jukebox with a song of your own. Then the Arcave is yours: three
machines, a music room of four instruments and a mixer, a well that leads down to a game for two or three, and a
jukebox on the ALGORITHM knob. Friends can join in from the next room or the other side of the world.

## Contents

1. [Preface](#preface)
2. [Where to find it](#where-to-find-it)
3. [Status](#status)
4. [The controls everywhere](#the-controls-everywhere)
5. [The game](#the-game)
   - [The opening roll](#the-opening-roll)
   - [The cave](#the-cave)
   - [The jukebox](#the-jukebox)
   - [Free play and the machines](#free-play-and-the-machines)
   - [The music room](#the-music-room)
   - [UNDERSONG](#undersong)
   - [Tickets, upgrades and the profile](#tickets-upgrades-and-the-profile)
6. [Playing together](#playing-together)
7. [Mystic machines and instruments: the slots](#mystic-machines-and-instruments-the-slots)
8. [Your save](#your-save)
9. [The website and the browser FM-1](#the-website-and-the-browser-fm-1)
10. [Installing it on an FM-1](#installing-it-on-an-fm-1)
11. [Building it](#building-it)
12. [How the code is laid out](#how-the-code-is-laid-out)
13. [Tests](#tests)
14. [Releasing](#releasing)
15. [Documents](#documents)
16. [Credits and licence](#credits-and-licence)

## Preface

FM-ARCAVE is made by one person, me, working with a great deal of Claude Code: I decide what the game is, play it
and say what is wrong with it, and Claude writes most of the code, the tests and the pages from that. The world and
its ideas (Rock, the Hat, the cave of arcade machines, music you play by moving through a place) come from **Mystic
Arcave**, the art installation game project I started in the fall of 2024. This firmware carries that world onto a
small synth you can hold in your hands.

## Where to find it

| | |
| --- | --- |
| **The page** | <https://mystic-arcave.github.io/FM-Arcave/>: what the game is, with pictures and the newest version |
| **Play it in the browser** | [the emulator](https://mystic-arcave.github.io/FM-Arcave/emu/): the firmware's own code built for the web, the FM-1 drawn around it |
| **Install it on an FM-1** | [the installer](https://mystic-arcave.github.io/FM-Arcave/install/), over USB from Chrome or Edge |
| **Mystic machines** | [the MACHINES page](https://mystic-arcave.github.io/FM-Arcave/machines/): which machine stands on each ledge, and which instrument in each place of the music room |
| **Back up your save** | [the SAVES page](https://mystic-arcave.github.io/FM-Arcave/save/) |
| **Play together** | [the Link page](https://mystic-arcave.github.io/FM-Arcave/link/) (LOCAL: FM-1s on one computer; ONLINE: a lobby code shared with friends) |
| **Releases** | [GitHub releases](https://github.com/mystic-arcave/FM-Arcave/releases): the `.fwsc` package, with a build attestation |

## Status

**Version 0.34, the winter skin.** The whole game in snow for the season, UNDERSONG included, with carols in the tunes'
places and two looks, FROST OPAL and SNOW GLASS, where BLACK OPAL and SLOW GLASS were; the rules, the words and the save
are 0.33.3's ([docs/WINTER.md](docs/WINTER.md)). It has run in the browser build and in scripted runs only, not yet on an
FM-1.

0.33: the music room's instruments play through **MUTABLE**, Mutable Instruments' Plaits, with a voice for
each instrument, up to 24 notes at once, on both of the FM-1's processor cores (the settings' MUSIC ROOM line has
ARCAVE, the game's own sound). FX, SEL, ENV, LFO, ARP and SEQ stay held by themselves after a second, SELECT goes to the
next instrument, the keys can play the chosen one in ALL FOUR, ROOTS' wind has a direction, and what is not heard is
drawn in black and white. **SLING BELLS**, a sixth loadable machine, stands on the lowest ledge of a new install, in
CRYSTAL ROAD's place. The FM-1's own screen shows waves while a page plays the game with it, and the language is chosen
in the settings or at install. The new music room was played on an FM-1 before release; SLING BELLS has run in the
browser build and in scripted runs only. Releases up to 0.30 have been installed and played on real FM-1s (the newer FM-1, the one with
M-VAVE printed under the screen), UNDERSONG among them on two FM-1s at once. 0.32 keeps the music room's tempo locked
to real time however long a picture takes (on an FM-1, ALL FOUR used to slow the music down); gives each box of ALL
FOUR a loudness bar at its outer edge, with a mark across it where that instrument's volume is set, in place of the
whole box dimming; names a loaded instrument on the pool's knobs; eases THE GEODE's shell round instead of snapping
it; puts the music room Hat's words back at the small size; adds HATS ON (nothing pressed for 20 seconds in the
Arcave, and the Hat comes to sit on Rock) and SERPENTINE, a fifth loadable machine. The tempo, the loudness bars and
the pool's names were played on an FM-1 before release; HATS ON and SERPENTINE have run in the browser build and in
scripted runs only. 0.31 added the **double jump** (play three different machines and Rock
powers up in the cave: a second jump in the air); the Hat showing Rock round the music room, in place of the room's
lessons; three loadable instruments for the music room, played on an FM-1 before release: THE DRUM MILL (a drum
machine), THE CASCADE (four streams down a cliff, nine singing bowls) and MOTH LANTERN (drones and pads); REC on an
instrument's own screen keeping its last bars as a slab; and CRYSTAL ROAD, JUICE WORKS and NIGHT BLOOM moved out of
the firmware into the ledges' slots, which the installer fills as its second step. 0.30 brought the music room's launcher (ALL FOUR, slabs, ambers, scenes, THE PATH) and THE SLAB
EDITOR, THE GROUNDS' held sounds, the jukebox's ADVANCED recording, held notes and new sounds, the SOUND MIXER,
language packs, touch on the screen, the keys' octave everywhere, a cleaner font. Some parts have so far been tested
in the browser build and in scripted runs (see [Tests](#tests)), not yet on an FM-1:

- the launcher and THE SLAB EDITOR, the jukebox's ADVANCED recording, the SOUND MIXER;
- the installer's second step (the three machines sent after the firmware) and those machines running from the
  FM-1's flash;
- the double jump and its scene, the cave's ledges further apart, the Hat in the music room;
- the music room with friends (up to four), watching a friend's instrument and swapping it;
- UNDERSONG's ONE VOICE, and the opening roll's rescue hop;
- the SAVES page and the spare copy of the save against a real FM-1.

Installing is at your own risk. The way back is any other firmware's installer, or OCT- held at power-on (the USB
rescue).

## The controls everywhere

| | |
| --- | --- |
| **Knobs** | roll Rock (any of the seven); in a machine or an instrument they are its controls |
| **Knobs in menus** | SELECT goes left and right through pages or shelves, ALGORITHM up and down, PRESETS through the options of the row chosen (KNOB 1 and KNOB 2 as before; [docs/KNOBS.md](docs/KNOBS.md) has every screen) |
| **Keys** | jump: the bottom row a hop, the top row a big one. In the cave and NIGHT BLOOM every key plays its note in the tune's key |
| **GLO** | the settings, over the paused game: the player's profile, a teleport, language (the line with the globe, its name turning through all seven languages), text size, child ear protection, look, LINK, Bluetooth, about, replay the intro, skip to the Mystic Arcave, UNDERSONG's story again, FX HELPERS, the version, and last, erasing everything (PLAY held three seconds on that line, and nowhere else). In there PLAY or OCT+ confirms. The FM-1's battery level is in their corner; a low battery flashes there on any screen |
| **OCT- / OCT+** | On the course, in the cave and in the machines, the keys' octave: what the keys play (Rock's key voice, the note a machine sounds from a key) moves down one or up two octaves; a quarter of the keys glows a moment to show which, and OCT+ or OCT- stays lit while the keys are moved that way; kept in the save. In UNDERSONG, a sung "yay!" (OCT+) or "hey!" (OCT-) in your key voice, your Rock bouncing on every player's screen. Elsewhere they belong to the screen they are on: the music room's octave, the jukebox's keys, the settings' steps, NAME YOUR ROCK, a loaded machine's own buttons |
| **HOME** | how it is played: the controls on the course, a lesson in each machine; in the music room, HOME held brings the Hat |
| **EDIT** | the upgrades (outside the music room) |
| **FX** | one of a dozen effects, picture and sound. Held half a second: latched, the chosen one on the beat until FX is tapped; held, the knobs set it: PRESETS which, SELECT how often (every 2 bars to every 16th), ALGORITHM a glitch, KNOB 4 its volume, KNOB 3 and 2 two qualities, KNOB 1 its strength ([docs/FX.md](docs/FX.md)) |
| **REC** | in the middle of any game, a box: REC again leaves for the Arcave, PLAY plays on |

## The game

### The opening roll

The title, then "press PLAY to wake up Rock" as PLAY breathes. Then Rock rolls down a long hill to the cave, and the hill is a piece of music: 28
bars laid along the course, from FIRST LIGHT through THE VALLEY and THE POOLS to THE CLIMB. Where Rock is sets the
chord; how well he rolls (his speed, the launch pads, spores, jelly caps and star rings he takes) brings the layers in,
from slow notes to the full melody and its sixteenths. The keys play the chord's notes and a jumping key adds a run up
the scale; the pictures follow the music (the hill's rim in the chord's colour, mushrooms popping on the arpeggio, the
melody as stars joined across the sky).

The opening is smooth: two long downhill runs into ramps to build up speed, then the bumps come back gently. If Rock
cannot make a hill, every key lights and any key hops him over its crest. HOME on the course plays the controls as a
loop of little scenes: a line drawing of the FM-1 with its own screen playing a tiny copy of the game, and drawn hands
doing each control in turn. Behind the start a rock face hides the third of the game's three secrets.

### The cave

A platforming hub with no music, only a low hum and the sounds Rock makes. Both ends of the floor are ramps with a
booster; springy caps and the boosters reach what is high up. Someone calls from off the screen: the Hat, a wizard's
hat with no body. The jukebox that powered the three arcade machines has gone out.

- **The gift shop.** The unmarked left booster throws Rock up to a ledge and a room with a stall under a striped
  awning, its keeper asleep behind the counter until Rock comes. PLAY there opens the upgrades. Past it is the door
  back outside: the way out is through the gift shop, and through it Rock is back at the start of the course, to roll
  it down to the Arcave again.
- **The scores board** hangs on the small ledge high on the right wall: the best scores and the time played. Beside
  it, a tunnel leads down to the **music room**.
- **The well** appears, a surprise, once the jukebox is mended: UNDERSONG.
- **The double jump.** Once three different machines have been played, Rock stands shimmering in the cave: TURN A
  KNOB TO POWER UP. The knob charges him, the picture closes in and the cave goes dark, and at full charge he bursts
  out with a second jump. From then on a jump in the air jumps again, once each time in the air, in the cave, on the
  course in free play and on the music room's floor; a knob turned just after it bends the jump
  ([docs/DOUBLE-JUMP.md](docs/DOUBLE-JUMP.md)).
- **Secrets:** a row of chimes, a ring, and the hollow behind the start of the course.

### The jukebox

Four rings of glass, each with a crack: KNOB 1, 2, 3, 4 turn them until the light gets out. Two neighbouring cracks
in line lock together, and a locked ring stays put. Stuck a minute, and HOME gives a hint; stuck two, and holding HOME
three seconds glides the rings into line. Then the dish: slide a hand along the keys to spin it at the hand's speed,
hold a speed for eight beats, and that is your tempo. ALGORITHM picks the SOUND and PRESETS the VOLUME you play at
(each note keeps its own). SELECT turns KNOB 1-4 between FX LEVELS (echo, reverb, distortion, SHIMMER) and SOUND
QUALITIES (four of the SOUND chosen, docs/KNOBS.md).
REC, and two bars of keys are your first song. The power comes back with it; PLAY at the jukebox records the song
again the same way.

### Free play and the machines

ALGORITHM changes the tune, each in its own key (YOUR SONG, the song you recorded at the dish and keep with your
rock; SPORE DRIFT, CRYSTAL STEPS, MYCELIUM NIGHTS, OPAL TIDE, ROLL ON; and the MUSIC ROOM LOOP once you keep one), and
the keyboard plays along in it. In the cave the list's last is MUSIC ROOM LIVE: the music room as it sounds right now,
its loop and its instruments (and friends linked to it), heard while you are out of it. Each machine stands in a slight dip that holds a slow Rock. In a
machine PLAY starts, HOME teaches it (an interactive lesson: WATCH, then YOUR TURN with the real controls, then a tick),
REC goes back to the Arcave. Every round ends with a strip of tickets.

| | |
| --- | --- |
| **CRYSTAL ROAD** | a song's melody comes down a road as crystals and the keys play it, Rock leaping to wherever a key is pressed. Each jukebox tune has a melody written for it; SELECT, PRESETS or ALGORITHM picks the song, KNOB 1-4 the difficulty (PEBBLE, then ROCK, then CRYSTAL), and the start card plays the song as a perfect player would. Every song keeps a best score and up to three crystals in each difficulty |
| **JUICE WORKS** | four taps of mushroom juice on KNOB 1-4; glasses put down, moved and served with the keys; tickets show the layered drink to pour. Each juice is a part of the jukebox's tune: its tank and bubbles move with it, an open tap leans on it; SELECT stirs, ARP shakes, SEQ held hushes the drums. ROCK and CRYSTAL: mixed drinks at once, less patience, exact fills, drinks wanted two or three times ([docs/MACHINE-MUSIC.md](docs/MACHINE-MUSIC.md)). Its lesson opens at the shop's front, where a rock orders a drink from Rock the barista |
| **NIGHT BLOOM** | KNOB 1, then SELECT, then ALGORITHM each turn a petal, and KNOB 2 joins once fifty spores are caught; catch each spore on its own colour. Each ring is a part of the tune and its knob leans on it; the keys add sparkle, SEQ hushes the drums for a bar, LFO held is a breeze. ROCK and CRYSTAL (KNOB 1 on the card): faster, a wind on the petals, and in CRYSTAL spores in disguise |
| **GLOW CAPS** | a fourth machine: loaded from the MACHINES page onto a ledge ([slots](#mystic-machines-and-instruments-the-slots)) |
| **SERPENTINE** | a fifth, loaded the same way: Rock rolls over a bar of the song and gathers its melody note by note. Each note joins the line behind him and plays in the song from then on; he must never roll into that line. The song is chosen as on CRYSTAL ROAD, its tempo is the speed, and it speeds up as it is gathered. The left three knobs roll up and down, the right four left and right, or the four lit keys at either end of the keyboard; power-ups pulse in the buttons FX to LFO |
| **SLING BELLS** | a sixth, loaded the same way: a big jellyfish holds Rock in its tentacles. The knobs pull him back (KNOB 1-4 back and forth, SELECT and PRESETS up and down), any key lets go, and he flies into a reef of stones where little jellyfish sleep: touch them, knock the stones from under them, bounce off the big jellyfish's bells, which ring the tune's notes. A key under way is a hop, a knob rolls him on. Let go on the beat, or with a key of a sleeper's colour, and it counts double. PEBBLE, ROCK and CRYSTAL |

### The music room

Down the tunnel from the cave's high right ledge, through a crystal door: the inside of a great geode. On the way
down the tunnel the jukebox's tune fades into the room's own sound, the room alone by the door. Rock rolls about
it (two crystal slides, springy caps, a booster, bubbles off the pool that carry him up to seven chimes, a floor that
is a marimba), and four instruments stand along it with THE POOL, the mixer, in the middle. Every instrument is
silent by itself: a sound comes only when something in it meets something else, so each is a little world you set up
and listen to. Each has a button of its own while Rock is loose in the room:

| Button | | |
| --- | --- | --- |
| **FX** | **ROOTS** | sixteen roots hang from the roof, a pod at each tip (a shaker, a woodblock, a bell, a drum, a snare); the wind swings them and they knock together |
| **SEL** | **THE GEODE** | a turning shell with stones loose inside; bare rock clicks, crystal rings, mushrooms throw back an acid bass, moss is noise, ooze plays a chord; a plectrum keeps time |
| **ENV** | **THE POOL** | the mixer: each instrument is a stone afloat, near the front loud, left and right are left and right; the current, dives, the loop, the echo, the tempo; SEQ: THE STEPPING STONES, the loop arranged bar by bar ([docs/ARRANGE.md](docs/ARRANGE.md)) |
| **LFO** | **MUSHROOM RACK** | spore pods bounce along a row of sixteen caps, each landing an acid bass note; the cap's kind is the bounce |
| **EDIT** | **CRYSTAL SEAM** | sixteen crystals grow out of a slope; full-grown and stressed one breaks, rings, and throws shards that set off others |

Inside an instrument the bottom row of keys is its sixteen parts, KNOB 1-4 its laws, PRESETS and the layouts ready-made
lines, REC records onto the room's loop, SAVE keeps the whole room, SELECT goes to the next instrument (with ARP held it
sets the instrument's fifth law). An instrument that is not heard, muted or with another solo, is drawn in black and
white. Anywhere in the room:

- **GLO held: THE QUICK MIX**, gone when GLO is let go. Four bottom keys for each instrument (mute, solo, stop, wipe its
  loop), KNOB 1-4 the levels, PLAY stops or starts everything. **FX, SEL, ENV, LFO or EDIT goes straight to that
  instrument**, from the floor or from another instrument.
- **A tap on GLO:** the settings, whose first line here is MUSIC ROOM: Rock's sounds, the count-in,
  the volume, whether the instruments play when Rock comes in, playing together, and I HEAR. The room
  plays on under the settings, wherever in it GLO was tapped.
- **HOME: ALL FOUR**, from the floor or an instrument: the screen in four boxes, each an instrument's own picture at half
  size, moving as it plays, a bar up its outer edge for how loud it is with a mark across it where its volume is set, a thin bar for where it sits left to right; the pool's dish in the middle. SELECT chooses a
  box or the dish, and KNOB 1-4 then do what they do with that one open. A tap on PLAY starts or stops the chosen
  one as PLAY is let go; PLAY held opens it full screen (the dish: THE POOL). HOME again: THE POOL, and once more: the room.
- **The Hat** drifts in the first time Rock comes into the room and asks whether to show him around (PLAY yes, REC
  no; he asks once). **HOME held**, anywhere in the room, brings him back: his list of topics, THE INSTRUMENTS, THE
  POOL, ALL FOUR AT ONCE, MORE QUESTIONS? and THAT'S ALL (SELECT or any knob moves, PLAY picks, REC is THAT'S ALL).
  Each topic is a few pages; he goes in on an instrument, the pool or the four-way view to show what he means, and
  the buttons he names blink. The music plays on while he talks; only PLAY and REC answer him. MORE QUESTIONS?
  shows a QR code of the manual online. A topic heard is ticked until the FM-1 is switched off
  (`firmware/src/arcave/ac_rhat.h`; the room's lessons, the HOW IT WORKS topics and the LESSONS setting are gone
  since 2026-12-03).

The four places are slots: each holds its own instrument or one loaded from the MACHINES page (THE SPRING is the first:
vents, bubbles, lily pads and a frog).

### UNDERSONG

An old well in the Arcave, a bucket on its rope. PLAY and Rock hops into the bucket; a knob lowers him until the rope
snaps and down he goes, into a waiting screen until a friend's FM-1 is found ([Playing together](#playing-together)).
Each player sees the other's rock, keys and dial, all on one clock.

The story, four chapters played together, each with a little story of its own as it opens:

| | |
| --- | --- |
| **POTION CHOIR** | rocks, no two alike, in another order on each screen: one sees who needs the potion and describes them, the other pours. Six, then eight, then twelve rocks. It has an animated lesson |
| **TWIN ROAD** | a song split between the two on an oncoming road, each player with their own note shapes, the big notes both at once |
| **ECHO STEPS** | a cave of chasms: one plays a path across in a bar, each note a stepping stone; the Echo, a small long-eared creature, counts 4, 3, 2, 1 and the other plays it back |
| **NOTE RALLY** | the floor of the giant's hall: one note kept in the air over mossy cushions, a knob rolls you under it, a key sends it back on the beat |

Once the story is told the four can be played again for the best score, TWIN ROAD on any of five songs. **ROCK-OFF**
is the one game against each other. **ONE VOICE** (new in 0.29, for two): the two players are one creature, a Hum,
on its way home down a tunnel; one holds a key for how high it floats, the other turns a knob for its shape (round,
square, spiky), and both must be right as each crystal wall arrives. After eight walls they swap jobs.

With three FM-1s in the well, the story and ROCK-OFF are played for three: ECHO STEPS' other two echo together, TWIN
ROAD is split three ways, POTION CHOIR's two tellers each see half of the rock, NOTE RALLY's note goes round the three,
ROCK-OFF is all against all. Anyone who leaves stops the game with a message that says who.

Anywhere in the well, OCT+ sings "yay!" and OCT- "hey!" to the others, in your keys' voice, and your Rock bounces on
every screen (where he is not drawn, he peeks up from the foot of it). It never stops a game, and a few at once is the
most: three, then one every two seconds.

### Tickets, upgrades and the profile

Every round on a machine (and every game of UNDERSONG) ends with a strip of tickets: more the better it went.
**EDIT** spends them: stones, hats, faces and trails for Rock, and for each of the keyboard's four colours a light, a
spark, a voice and a way of jumping (how high and far a jump goes stays the same for everyone). What is under the
cursor is tried on before it is bought; the Hat takes the tickets. The settings' first line is the **player's
profile**: the first time, NAME YOUR ROCK (a letter on every key, the knobs to move along the name, FX for a rock name
off the dice), after that a card with Rock as he is worn, his tickets, the upgrades and the high scores. Everything
that can be unlocked is one line of a table: `firmware/src/arcave/ac_prof.h` says how to add to it.

## Playing together

FM-1s find each other through the **Link page**, which relays MIDI between them: by USB or Bluetooth to one computer
(LOCAL), or through a lobby server to friends elsewhere (ONLINE: one makes a lobby, the others type its six-letter
code). Emulator windows in one browser find each other by themselves. The protocol is in [docs/LINK.md](docs/LINK.md).

- **LINK** (the settings): tempo, beat and bar the same on every FM-1, each keeping its own scene and tune.
- **UNDERSONG:** two or three players in the well.
- **The music room:** up to four, an instrument each. Whoever has TOGETHER on (it is, unless turned off) and is in
  their music room is in. The room is the first one's: the others get all of it sent over (TUNING IN, a few seconds),
  and their own room is kept as it was for the next time they are alone (SAVE in a friend's room keeps it as one's
  own). Every FM-1 plays the whole room itself on one shared clock, and only what the players change is sent. I HEAR:
  MY OWN has each FM-1 sound only its own player's instrument, for one room with four loudspeakers.
  - **One player an instrument.** A friend's instrument does not answer the others.
  - **Watching.** GLO held and a friend's instrument's button goes onto it anyway, to watch: "WATCHING" and their name,
    and they are told who is watching them; a strip on both screens says so while it lasts. Nothing there answers the
    one watching but HOME.
  - **Swapping.** OCT- and OCT+ pressed together by both of them, at about the same time, and they swap: the one
    watching plays, the one playing watches. When the player leaves, it is the watcher's.
  - **The same instruments.** Every FM-1 needs the same instrument in each place; one with other instruments loaded
    steps out ("OTHER INSTRUMENTS") and plays its own room while that one is there.

## Mystic machines and instruments: the slots

As presets go into a synth, machines and instruments go into the FM-1's slots. The [MACHINES
page](https://mystic-arcave.github.io/FM-Arcave/machines/) chooses which machine stands on each of the Arcave's three
ledges and which instrument stands in each of the music room's four places, and loads them by USB or Bluetooth (or
into the browser's game). The FM-1 has seven slots of 40 KiB in its flash, one for each ledge and each place. The
three machines of a new install (SLING BELLS, JUICE WORKS, NIGHT BLOOM; until 0.33 CRYSTAL ROAD in SLING BELLS' place,
now loaded from the MACHINES page) are loaded machines since 0.31: the INSTALL
page sends them into the ledges' slots after the firmware, and a ledge with nothing in its slot shows an empty
cabinet. The room's four instruments (ROOTS, THE GEODE, MUSHROOM RACK, CRYSTAL SEAM) stay in the firmware to go back
to. Each keeps its own scores, layout and settings in the save, whichever stands there.

A machine or an instrument is one C file against a small API (`firmware/src/arcave/mm.h`, `mi.h`): no globals, the
firmware's drawing and sound through a table of functions. `tools/mm_build.py` makes the files the page loads
(`.mmach`, `.minst`). [docs/MACHINES.md](docs/MACHINES.md) tells how to write one; GLOW CAPS
(`firmware/machines/`) and THE SPRING (`firmware/instruments/`) are the examples.

## Languages

English is built into the firmware; German, Danish, French, Spanish, Turkish and Dutch are language packs of about
16 KB that the FM-1 keeps beside it, one at a time. The installer asks for the language and sends its pack when the
install is done; the [LANGUAGES page](https://mystic-arcave.github.io/FM-Arcave/languages/) sends another later, by USB or
Bluetooth. The browser game carries them all. Each language is one translation file (`firmware/lang/<tag>.po`) a
translator can open in any translation tool; [docs/LANGUAGES.md](docs/LANGUAGES.md) has the format, how to correct a
translation or add a language, and where a new text goes.

## Your save

The FM-1 keeps one save: the story, the scores, the music room, the profile, UNDERSONG's chapters, what stands in
each slot. It also keeps a spare copy, made at each power-on, which is used if a save is cut short by the power going.

The [SAVES page](https://mystic-arcave.github.io/FM-Arcave/save/) backs a save up: an FM-1's (USB or Bluetooth) or the
browser game's, into a list kept in the browser and to a file. PUT BACK puts one onto the same FM-1 or another, or
into the browser's game; what was there is copied first. A save from an older version is brought up to date.

## The website and the browser FM-1

The site (`web/site`, `web/install`, `web/link`, `web/emu`) is rebuilt from `main` on every push. The emulator is the
firmware itself compiled to WebAssembly, the FM-1 drawn around it; it keeps its own save in the browser.

- **The first screen** asks how to play: with the keyboard, mouse or touch, or with your FM-1 as the controller (it
  needs FM-ARCAVE on it). For the FM-1: whose save, this browser's (the FM-1 only controls) or the FM-1's (what you
  play goes back to it); then USB (Web MIDI) or Bluetooth (Web Bluetooth). A choice the browser cannot make is greyed,
  saying why.
- **PLAY WITH MY FM-1** (USB or Bluetooth): a real FM-1 becomes the controller and the game shows on the computer,
  from the FM-1's own save, which keeps what you play.
- **COMPUTER KEYS:** the computer's two bottom rows of letters are the FM-1's two rows of keys, every key and button
  labelled with its own.
- **BIG SCREEN:** the game fills the window, its knobs (all but MASTER) beside it and its keys and buttons below.
- **The wide screen:** in a window wider than it is tall, BIG SCREEN (and FULL SCREEN) draws the picture wider too, up
  to 21:9, with what an FM-1's square screen cannot show at its left and right: more of the course, the cave and the
  music room, each machine's and UNDERSONG's land and sky going on, menus and pages on their own background to the
  edges. The middle 240 columns are what an FM-1 shows, pixel for pixel, and the sides change only the picture, never
  the game, so a wide browser and an FM-1 play UNDERSONG together in step. An upright phone stays square. None of it is
  in the FM-1's build ([docs/WIDE.md](docs/WIDE.md)).
- **Stir the plate:** hold the mouse button or a finger down and move along the keys: each key you come onto plays,
  on the drawn FM-1 and on the big screen alike, every finger on its own.
- **Touch the screen:** a finger or the mouse on the game's own picture plays it. Tap what is drawn (a word naming a
  button, a key, a line of the settings); push the ground to roll Rock and tap the air over him to jump; drag a knob's
  bar, the geode's rim, a stone in the pool. Every screen of the game can be touched; what a screen does not draw (GLO,
  FX, EDIT, SAVE ...) is on the big screen's strip, and in FULL SCREEN a finger held on the picture brings the controls
  back. Several fingers at once. Not one byte of it is in the FM-1's own build ([docs/TOUCH.md](docs/TOUCH.md)).

## Installing it on an FM-1

The [installer](https://mystic-arcave.github.io/FM-Arcave/install/) updates an FM-1 over USB from Chrome or Edge,
with the newest release. The package's identity is `FM-1_272283` (`FM-1_989` up to 0.33). FM-ARCAVE does not read
other firmwares' projects or samples: save what you want to keep first. To go back, use any other firmware's
installer, or hold OCT- at power-on for the USB rescue.

## Building it

The tools: Python 3 with Pillow, Emscripten's `emcc` for the browser build, Node for the tests, and Docker for the
FM-1 build (JieLi's toolchain runs in a container; [docs/MAKE-IT-YOURS.md](docs/MAKE-IT-YOURS.md)).

```
python3 tools/gen_tables.py && python3 tools/gen_course.py   # the tables (already in firmware/gen)
tests/run_arcave.sh intro            # the game on this computer: build/host/intro.png (screens), intro.wav
web/emu/build.sh 0.34                # the browser build
./build.sh                           # the FM-1 package build/fm-arcave.fwsc
python3 tools/winter_mm.py           # the loadable machines and instruments (build/machines)
python3 tools/make_site.py 0.34 build/fm-arcave.fwsc  # the whole site in build/site
sh tests/run_arcave_tests.sh         # every test; none needs an FM-1
```

The chip has no floating point and no 64-bit division, so the game is whole numbers throughout
([docs/RULES.md](docs/RULES.md)). The picture is drawn into RAM and only the rows that changed go to the screen.
Space: `./build.sh` fails if the image passes 581,564 bytes (0.29 was about 578 KB; with the languages as packs, about 488 KB) or RAM passes 96 KiB.

## How the code is laid out

```
firmware/src/arcave/     the game, one unity build (arcave.c includes the rest), everything static
  ac_base.h              drawing, font, input           ac_synth.h   voices, filter, echo, the clock
  ac_music.h             the tunes                      ac_text.h    the English; ac_lang.h the packs
  ac_intro.h             the opening roll               ac_rollmus.h the roll's music
  ac_tutor.h, ac_mtutor.h   the controls shown, the machines' lessons
  ac_cave.h              the cave, the well, the gift shop, the tunnel
  ac_juke.h              the rings and the dish         ac_mach.h    the three machines
  ac_room.h              the music room's shared controls, sounds and loop
  ac_roots.h, ac_geode.h, ac_rack.h, ac_seam.h   the four instruments
  ac_hall.h              the room itself, THE POOL, the quick mix, the room's settings
  ac_rhat.h              the Hat in the room            ac_roomnet.h the music room with friends
  ac_duo.h               UNDERSONG; ac_duoplace.h its places, ac_potlesson.h POTION CHOIR's lesson, ac_onevoice.h ONE VOICE
  ac_prof.h, ac_deco.h, ac_shop.h   the profile, Rock dressed, the upgrades
  ac_sync.h              LINK                           ac_remote.h  PLAY WITH MY FM-1
  ac_slots.h, mm.h, mi.h, ac_mmrun.h, ac_mirun.h   the slots: the bank, the APIs, loaded ones running
  ac_menu.h              the settings
firmware/machines/, instruments/   the loadable ones (GLOW CAPS, SERPENTINE, SLING BELLS, THE SPRING)
firmware/lang/           the other six languages, a .po file each (tools/gen_lang.py makes the packs)
firmware/gen/            tables made by tools/ (the course, the curves, the browser's copy of the language packs)
firmware/src/fm_arcave.c the FM-1 app: Dinghy's platform under the game
firmware/src/, hal/      Dinghy's platform (updates, USB rescue, MIDI, audio, keys, screen, storage); dinghy.c is its sample app
firmware/bt/, src/bt.c   Bluetooth LE MIDI: the stack and the radio's driver
web/emu/                 the browser FM-1 (web_host.c, worklet.js, panel.js); remote.js PLAY WITH MY FM-1, saves.js the saves, machines.js the slots, langs.js the packs
web/site/, install/, link/   the pages (link/undersong.js the relay, lobby.js the online lobby, ble.js Bluetooth)
server/                  the online lobby (a Cloudflare Worker; node.mjs runs it locally)
tools/                   gen_course.py (the opening's land), gen_tables.py, gen_lang.py (the language packs), mm_build.py, make_site.py, build.py
tests/                   host.c (the game on a computer), scripts/ (scripted playthroughs), *_test.mjs (browser builds together)
```

## Tests

`sh tests/run_arcave_tests.sh` runs everything (about four and a half minutes on a ten-core Mac, two of them the
online test in real time) and needs no FM-1. Each set of build settings is built once and kept
in `build/host/bin` until the sources change; the playthroughs then run side by side, one per core (`JOBS=n` sets
it). Smaller runs:

```
sh tests/run_arcave_tests.sh undersong        # one area: course, cave, machines, room, undersong, link
sh tests/run_arcave_tests.sh duovoice spring  # tests by name (a log's or a script's name)
sh tests/run_arcave_tests.sh --changed        # the areas of what changed since the last commit (all, for a shared file)
sh tests/run_arcave_tests.sh --quick          # without the three slow browser tests (UNDERSONG between browsers, online, touch through the page)
sh tests/run_arcave_tests.sh --list           # every test with its area and name
```

The whole game is one program, so a change in one area can still move another; before a release, run them all
(GitHub runs them all before the site and every release). What the suite holds:

- **scripted playthroughs** (`tests/scripts/*.txt`, run by `tests/run_arcave.sh NAME STORY SCENE`): the game built for
  the computer, fed knobs, keys and buttons on a timeline; each writes its log, screens and sound to `build/host/`
  and the suite checks the log's lines. Switches such as `DUO=`, `NP=3`, `MOD=` and `INS=` set the scene up;
  `tests/run_arcave.sh`'s head lists them;
- **browser builds together** (`tests/*_test.mjs`): several WebAssembly builds wired through the Link page's own relay
  code: UNDERSONG for two and three, the music room for four (with a delay as online), the online lobby, PLAY WITH MY
  FM-1 by USB and Bluetooth, the slots, the saves, the language packs (`tests/langs_test.mjs`: an FM-1 with only English, packs sent, cut off, older and newer); and the emulator's panel in headless Chrome (`tests/panel_test.mjs`:
  the big screen's knobs in five window sizes, stroking the keys with the mouse and two fingers, the drawn screen
  touched in BIG SCREEN and FULL SCREEN; it runs where a Chrome is found, or `CHROME=` names one); and touch on the
  drawn screen (`tests/touch_test.mjs`: every screen played by fingers alone, UNDERSONG by two linked builds;
  `tests/touch_page_test.mjs`: through the real page, the mouse in BIG SCREEN and a finger in an upright phone's window);
- **the language packs' sources** (`tests/lang_check.sh`): `tools/gen_lang.py --check` and `--selftest`. `TLANG=n` starts a
  playthrough in a language, `FM1LANG=1` (with `PACK=n`) plays it as an FM-1 without the built-in packs;
- **the FM-1 build's own checks**: the image's size, RAM, code that must run from RAM, register access only in `hal/`.

## Releasing

Pushing a tag `vX.Y` builds the package, runs the tests and publishes a release with a build attestation
(`.github/workflows/release.yml`). Every push to `main` publishes the site with the emulator
(`.github/workflows/pages.yml`, its version from the newest tag; after tagging a commit already on `main`, run that
workflow again). The online lobby is deployed separately: `npx wrangler deploy` in `server/`.

## Documents

| | |
| --- | --- |
| [docs/LINK.md](docs/LINK.md) | every message between FM-1s, the Link pages, Bluetooth, PLAY WITH MY FM-1 |
| [docs/MACHINES.md](docs/MACHINES.md) | the slots, and how to write a machine or an instrument |
| [docs/MACHINE-MUSIC.md](docs/MACHINE-MUSIC.md) | the machines and the music: the tune watched (the tap) and touched (the nudges), the three difficulties, MM_API 2 |
| [docs/LANGUAGES.md](docs/LANGUAGES.md) | the language packs: the format, translating, adding a language, where a new text goes |
| [docs/TOUCH.md](docs/TOUCH.md) | touch on the drawn screen in the browser: the scheme, the places each screen names, the screens still to do |
| [docs/RULES.md](docs/RULES.md) | the chip's habits |
| [docs/API.md](docs/API.md) | what Dinghy's platform gives an app |
| [docs/MAKE-IT-YOURS.md](docs/MAKE-IT-YOURS.md) | the toolchain, a release, the Firmware Hub |
| [docs/SMK37.md](docs/SMK37.md) | Dinghy on the SMK-37 keyboard |
| [LICENSING.md](LICENSING.md) | who made what |

## Credits and licence

FM-ARCAVE is by benjamuels (Mystic Arcave), from the Mystic Arcave installation, written with Claude Code. It is
built on [Dinghy](https://github.com/zvenson/dinghy) by zvenson, which carries the platform of
[Felucca](https://github.com/hugelton/Felucca) by Leo Kuroshita (Hügelton Instruments) as
[SLOOP](https://github.com/isod89/sloop-fm1) (isod89) has it. The rings and the dish are after UMBRA OBSCURA.
Everything is GPL-3.0-only; [LICENSING.md](LICENSING.md) says who made what.

FM-ARCAVE is not made or endorsed by M-VAVE.
