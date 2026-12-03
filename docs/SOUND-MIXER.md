# The SOUND MIXER

Ben, 2026-12-01: *"In the settings menu there should be a simple game sound mixer for users. When selected players are
presented with the following 4 sliders each controlled by knob 1-4. They are "JUKEBOX" "UI SOUNDS" "ROCK SOUNDS"
"MASTER LEVEL". This sub menu can also absorb the CHILD EAR PROTECTION and be indicated that you can activate that via
a specified button press. This mixer control can then apply to the Music Room as well so the two settings in the Music
Room's own setting menu for rock and UI sounds can be removed."*

Everything below that Ben did not say is my choice (Claude's). The code is in `ac_menu.h` (the page) and `ac_synth.h`
(`sy_cls`, `sy_mxg`, `sy_master`).

| English | Deutsch | Français |
|---|---|---|
| ![](sound-mixer/open-en.png) | ![](sound-mixer/open-de.png) | ![](sound-mixer/open-fr.png) |
| ![](sound-mixer/rec-held-en.png) | ![](sound-mixer/rec-held-de.png) | ![](sound-mixer/rec-held-fr.png) |

The second row is REC being held: the bar fills, and at two seconds CHILD EAR PROTECTION turns on or off. Make the
pictures again with `docs/sound-mixer/make.sh`.

## The page

- **Where.** **SOUND MIXER** is the settings' fifth line, where CHILD EAR PROTECTION was. PLAY (or OCT+) opens its
  page. PLAY or OCT- goes back to the list, and GLO or HOME closes the settings.
- **The sliders.** KNOB 1-4 turn the four sliders, 0 to 8. A slider can also be dragged with a finger. Each turn makes
  a sound of that kind at its new level.
- **The steps.** Each step is 3 dB, from 8 (as loud as everything always was) down to 1 (21 dB under). 0 is silent.
- **CHILD EAR PROTECTION.** **REC held two seconds** turns it on or off, with a bar filling under the words. It is a
  hold so that a stray press, or a child, cannot turn it off. What it does is unchanged: everything 12 dB down and
  capped well under full scale.

## What each slider covers

- **JUKEBOX: the music.**
  - Every tune that plays by itself: the jukebox's five tunes and YOUR SONG wherever it goes round (the cave, behind the
    machines, CRYSTAL ROAD), ADVANCED songs, the opening roll's piece, and the lessons' songs.
  - The player's song as it is played on the keys at the dish.
  - CRYSTAL ROAD's melody notes as the player catches them.
- **UI SOUNDS.** The menus' and the buttons' blips. All the way down, they are not played at all, as the music room's
  UI SOUNDS OFF did, but now everywhere: going to an instrument by its button is quiet too.
- **ROCK SOUNDS.** Every other sound the game makes:
  - Rock rolling, jumping and landing, and the keys under the player's hands.
  - In the music room, the floor, caps, chimes and bubbles.
  - The machines' and UNDERSONG's game sounds.
- **MASTER LEVEL.** Everything the FM-1 plays, scaled at the very end, before CHILD EAR PROTECTION.
  - It works under the FM-1's own volume. MASTER LEVEL sets how loud the game is inside the FM-1, and the FM-1's volume
    then sets how loud that is in the headphones or the speaker.
  - At 8 nothing changes. At 0 the game is silent, whatever the FM-1's volume is.
- **Not on any slider: the music room's instruments.** They keep their own VOLUME in the room's settings, and so do
  loaded instruments.
- **On MASTER LEVEL only.** The cave's hum and rumble.

## The music room

Its own settings no longer have **ROCK'S SOUNDS** or **UI SOUNDS**: the SOUND MIXER covers the room too. METRONOME was
then the room's first line; it went in F1 (2026-12-03), and COUNT-IN is the first.

## Old saves

- **Where the levels are kept.** The levels go in three spare bytes of the save's part for the jukebox's SOUND
  QUALITIES (`tq_save_t`). A mark in the first byte says they are there. The save stays 3,560 B.
- **A save from before the SOUND MIXER** (no mark) starts with everything full, except what its music room's own
  settings had turned down:
  - ROCK'S SOUNDS SOFT becomes ROCK SOUNDS 5 (the old SOFT was a third, about 10 dB down; 5 is 9 dB down).
  - ROCK'S SOUNDS OFF becomes 0.
  - UI SOUNDS OFF becomes UI SOUNDS 0.

  Those were room-only before, so for such a player they now apply everywhere. I chose that because they are the only
  levels that player ever set.
- **CHILD EAR PROTECTION** keeps the state it had.
- **ERASE EVERYTHING** sets everything back to full.

## Tests

- `tests/mixer_test.sh` checks the levels by ear: JUKEBOX down takes the jukebox away, MASTER LEVEL down is silence,
  and the protection is quieter.
- `tests/mixer_test.mjs` checks the page, the hold, what is kept in the save, and what an old save carries over.
- The music room's `uisounds` and `quickmix` tests now use the SOUND MIXER.
