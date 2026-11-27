#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# FM-ARCAVE's tests, none of which needs an FM-1. From the repo root:
#   sh tests/run_arcave_tests.sh                 everything (what GitHub runs before the site and a release)
#   sh tests/run_arcave_tests.sh AREA|NAME ...   only those: an area, or a test by its name (its log's or its script's)
#        course      the title, the roll and the course, its lessons, the race back, languages, text sizes, settings
#        cave        the Arcave: the Hat, the rings, the jukebox, keys, the profile, the shop, tickets
#        machines    CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM, their lessons, the ledges' slots, GLOW CAPS
#        room        the music room, its instruments and lessons, THE SPRING, the tunnel, friends in the room
#        undersong   the well and UNDERSONG: every game, for two and three, between browsers and online
#        link        PLAY WITH MY FM-1, Bluetooth, saves, the browser build, the update path
#        wide        the wide picture (docs/WIDE.md): every game test above played again at margin 0 and in the wide
#                    build at margin 160; the middle 240 columns of every screen, the log, the saves and the sound
#                    must be the same (tests/wide_check.py). Each is named NAME_wide
#   --changed   the areas (and tests) of what changed since the last commit; everything if a shared file changed
#   --quick     without the three slow browser tests (UNDERSONG between browsers, UNDERSONG online, touch through the page)
#   --list      the tests, their areas and names; nothing is run
#   JOBS=n      that many game tests at once (default: one per core)
# 1. the game on the host: every script in tests/scripts plays through (title to the cave, the mending, each machine).
#    Each set of build settings is built once (tests/run_arcave.sh keeps it in build/host/bin until the sources
#    change), then the play-throughs run side by side.
# 2. the browser build in Node (when build/emu exists), one at a time: some run in real time.
# 3. the update path (when build/fm-arcave.fwsc exists): Dinghy's own tests of the M-UPGRADE entry and the loader
# (tests/run_tests.sh is Dinghy's suite for its sample app and the SMK-37; FM-ARCAVE builds for the FM-1 only.)
set -e
cd "$(dirname "$0")/.."
OUT=build/host; J=build/host/jobs
AREAS="course cave machines room undersong link wide"
SEL=; QUICK=; LIST=; CHANGED=
for x in "$@"; do
    case "$x" in
        --quick) QUICK=1 ;; --list) LIST=1 ;; --changed) CHANGED=1 ;;
        -h|--help) sed -n '3,21p' "$0" | cut -c3-; exit 0 ;;
        -*) echo "unknown option $x (--changed, --quick, --list)"; exit 2 ;;
        *) SEL="$SEL $x" ;;
    esac
done

# --changed: the areas (or tests) a changed file touches; a file every part reads: everything
touches() {
    case "$1" in
        docs/*|*.md|.github/*|LICENSE*|.gitignore) ;;
        firmware/src/arcave/ac_intro.h|firmware/src/arcave/ac_rollmus.h|firmware/src/arcave/ac_tutor.h) echo course touch_test touch_page_test ;;
        firmware/src/arcave/ac_cave.h|firmware/src/arcave/ac_juke.h|firmware/src/arcave/ac_prof.h|firmware/src/arcave/ac_shop.h) echo cave touch_test touch_page_test profile_test ;;
        firmware/src/arcave/ac_profrec.h|firmware/src/mystic_profile.h|tests/profile_test.c|tests/profile_format.sh) echo cave room link touch_test profile_test profile_format ;;
        firmware/src/arcave/ac_deco.h) echo cave undersong ;;
        firmware/src/arcave/ac_mach.h|firmware/src/arcave/ac_mirun.h|firmware/src/arcave/ac_mmrun.h|firmware/src/arcave/ac_mtutor.h|firmware/src/arcave/mm.h|firmware/machines/*) echo machines touch_test touch_page_test ;;
        firmware/src/arcave/ac_room.h|firmware/src/arcave/ac_roomnet.h|firmware/src/arcave/ac_rtutor.h|firmware/src/arcave/ac_geode.h) echo room touch_test touch_page_test ;;
        firmware/src/arcave/ac_hall.h|firmware/src/arcave/ac_rack.h|firmware/src/arcave/ac_roots.h|firmware/src/arcave/ac_seam.h|firmware/src/arcave/mi.h|firmware/instruments/*) echo room touch_test touch_page_test ;;
        firmware/src/arcave/ac_slots.h) echo machines room ;;
        server/account*|web/site/account/*|tests/account_test.*) echo account_test ;;
        firmware/src/arcave/ac_duo.h|firmware/src/arcave/ac_duoplace.h|firmware/src/arcave/ac_onevoice.h|firmware/src/arcave/ac_potlesson.h|server/*) echo undersong oct_test ;;
        firmware/src/arcave/ac_sync.h) echo room undersong link ;;
        firmware/src/arcave/ac_remote.h|firmware/bt/*|tests/*bt*|tests/*ble*|tests/ota_test.c|tests/ldr_test.c) echo link ;;
        tests/scripts/*.txt) x=${1##*/}; echo "${x%.txt}" ;;
        tests/*.mjs) x=${1##*/}; echo "${x%.mjs}" ;;
        web/*) echo account_test duo_test online_test room_test remote_test remote_ble_test machines_test save_test ble_web_test emu_test panel_test langs_test touch_test touch_page_test oct_test ;;
        *) echo ALL ;;
    esac
}

play() { tests/run_arcave.sh "$@" > "$OUT/$1.log" 2>&1 && grep -q '^sound' "$OUT/$1.log"; }
update_entry() { "$OUT/ota_test" build/fm-arcave.fwsc; }
update_loader() {
    head -c 60000 build/fm-arcave.bin > "$OUT/old_app.bin"
    python3 tools/fm1pkg_make.py "$OUT/old_app.bin" build/loader/ota.bin "$OUT/old.fwsc" >/dev/null
    $CC -o "$OUT/ldr_test" tests/ldr_test.c && "$OUT/ldr_test" "$OUT/old.fwsc" build/fm-arcave.fwsc
}

# run AREA "what it shows" COMMAND...: what the pass under way does with that test, if it is one of those picked
run() {
    a=$1; d=$2; shift 2
    for c; do last=$c; done
    game=; case "$1 $last" in play*|*run_arcave.sh*) game=1 ;; esac
    if [ "$1" = play ]; then id=$2; sc=$2
    elif [ -n "$game" ]; then id=${last#*build/host/}; id=${id%%.log*}; sc=${last#*run_arcave.sh }; sc=${sc%% *}
    elif [ "$1" = node ] || [ "$1" = sh ]; then id=${2##*/}; id=${id%.*}; sc=$id
    else id=$1; sc=$1; fi
    as=$id; wide=
    if [ -n "$WIDEV" ]; then              # the wide check's own copy of a game test (WIDE=160 in run_arcave.sh)
        [ -n "$game" ] || return 0
        a=wide; id=${id}_wide; sc=${sc}_wide; d="wide: $d"; wide=$WIDEV
    fi
    if [ "$PASS" = names ]; then echo "$a $id $sc"; return 0; fi
    if [ -n "$SEL" ]; then case " $SEL " in *" $a "*|*" $id "*|*" $sc "*) ;; *) return 0 ;; esac; fi
    if [ -n "$QUICK" ]; then case "$id" in online_test|duo_test|touch_page_test) [ "$PASS" = serial ] && echo "-- left out (--quick): $id"; return 0 ;; esac; fi
    case "$PASS" in
        list) printf '%-10s %-15s %.90s\n' "$a" "$id" "$d" ;;
        build) [ -n "$game" ] || return 0; slot; n=$((n + 1))
               ( BUILD_ONLY=1 AS=$as; export BUILD_ONLY AS; [ -z "$wide" ] || export WIDE=$wide; "$@" >/dev/null 2>&1 || true; : > "$J/$n.done" ) & ;;
        game) [ -n "$game" ] || return 0; slot; n=$((n + 1))
              ( AS=$as; export AS; [ -z "$wide" ] || export WIDE=$wide
                if "$@" > "$J/$n.out" 2>&1; then echo "== $d"; : > "$J/$n.ok"
                else printf '== %s\n   FAILED: %s (build/host/%s.log)\n' "$d" "$id" "$id"; echo "$a $id" > "$J/$n.failed"; fi
                : > "$J/$n.done" ) & ;;
        serial) [ -z "$game" ] || return 0; n=$((n + 1))
                if "$@"; then echo "== $d"; : > "$J/$n.ok"
                else printf '== %s\n   FAILED: %s\n' "$d" "$id"; echo "$a $id" > "$J/$n.failed"; fi ;;
    esac
}
slot() { while [ $((n - $(find "$J" -name '*.done' | wc -l))) -ge "$JOBS" ]; do sleep 0.1; done; }

tests() {
    run course "the intro: title, wake, roll, pads, the last stretch" play intro
    run course "the roll's music: the piece follows Rock along the course to the cave's own chord, the whole melody once he rolls well, a key playing the chord's notes (a step higher over G)" sh -c 'tests/run_arcave.sh rollmusic > build/host/rollmusic.log 2>&1 && grep -q "roll music: place 28, flow" build/host/rollmusic.log && grep -q "roll music: place 6, flow [0-9]*, melody 2" build/host/rollmusic.log && grep -q "roll key 12 plays 62 (place 0)" build/host/rollmusic.log && grep -q "roll key 12 plays 64 (place 23)" build/host/rollmusic.log && grep -q "roll music: place 29, flow" build/host/rollmusic.log'
    run course "the roll's music, standing still: the first chord only, no melody; the keys from C3 up to C6" sh -c 'tests/run_arcave.sh rollstill > build/host/rollstill.log 2>&1 && grep -q "roll music: place 28, flow 0, melody 0" build/host/rollstill.log && grep -q "roll key 0 plays 48 (place 28)" build/host/rollstill.log && grep -q "roll key 26 plays 84 (place 28)" build/host/rollstill.log && ! grep -q "roll music: place 0," build/host/rollstill.log'
    run course "power on: OCT- and OCT+ breathe three times from \"change language\", the words and PLAY on time beside them, then OCT dark" sh -c 'tests/run_arcave.sh octpulse > build/host/octpulse.log 2>&1 && grep -q "  3000 ms  lights: breathing 0000, PLAY 0" build/host/octpulse.log && grep -q "  4000 ms  lights: breathing 0003, PLAY 0" build/host/octpulse.log && grep -q "  9500 ms  lights: breathing 0003, PLAY 2" build/host/octpulse.log && grep -q " 10600 ms  lights: breathing 0000, PLAY 2" build/host/octpulse.log'
    run course "a language chosen over the title: no OCT breaths after it, PLAY as before" sh -c 'tests/run_arcave.sh octpulse2 > build/host/octpulse2.log 2>&1 && grep -q " 7000 ms  lights: breathing 0000, PLAY 0" build/host/octpulse2.log && grep -q " 8600 ms  lights: breathing 0000, PLAY 2" build/host/octpulse2.log'
    run course "the course, standing still: at a minute and a half \"keep going\" at the right edge, gone after five seconds" play keepgoing
    run course "the title in each language (OCT- OCT+ the language there, never the keys' octave)" sh -c 'tests/run_arcave.sh lang > build/host/lang.log 2>&1 && grep -q "^sound" build/host/lang.log && ! grep -q "the keys. octave" build/host/lang.log'
    run course "the controls box by the start, HOME: the controls lesson, each step shown then done by the player (roll, hop, big hop, the jump onto the bounce mushroom; the other grip only shown), ALL DONE" sh -c 'tests/run_arcave.sh controls > build/host/controls.log 2>&1 && grep -q "^sound" build/host/controls.log && grep -q "lesson: thrown from x 1[5-9][0-9] (the keys)" build/host/controls.log && [ "$(grep -c "lesson: down at x 2[2-6][0-9], on the bounce mushroom" build/host/controls.log)" -ge 2 ]'
    run course "the controls lesson, helped along: the wrong control brings a tip and flashes the right one (and so does waiting); doing a step during its demo takes it over; close to the white keys a top key is the rescue hop" sh -c 'tests/run_arcave.sh controlstip > build/host/controlstip.log 2>&1 && grep -q "^sound" build/host/controlstip.log && grep -q "lesson: thrown from x [0-9]* (the rescue hop)" build/host/controlstip.log'
    run course "the controls lesson: at YOUR TURN the row to tap breathes on the key lights until a key of it is tapped" sh -c 'tests/run_arcave.sh lessonpulse > build/host/lessonpulse.log 2>&1 && grep -qE "^ +1[34][0-9]{3} ms  lights: .*keys lit 5AD5AD5" build/host/lessonpulse.log && grep -qE "^ +1[34][0-9]{3} ms  lights: .*keys lit 0000000" build/host/lessonpulse.log && ! grep -qE "^ +1[56][0-9]{3} ms  lights: .*keys lit [^0]" build/host/lessonpulse.log && ! grep -qE "^ +1(5[5-9]|6)[0-9]{2} ms  lights: .*keys lit 5AD5AD5" build/host/lessonpulse.log'
    run course "the controls lesson in German: its end, the way back stacked with HOME boxed; the sign after it, ROLL ZUR / ARCAVE" env TLANG=1 AS=controls_de sh -c 'tests/run_arcave.sh controls > build/host/controls_de.log 2>&1 && grep -q "^sound" build/host/controls_de.log'
    run course "the controls lesson in French: its end, the way back stacked with HOME boxed; the sign after it, ROULE VERS / L ARCAVE" env TLANG=3 AS=controls_fr sh -c 'tests/run_arcave.sh controls > build/host/controls_fr.log 2>&1 && grep -q "^sound" build/host/controls_fr.log'
    run course "TEMP_JUMPVOL (this build only): KNOB 2 on the course sets the jump's level, shown at the left edge, never saved" sh -c 'tests/run_arcave.sh jumpvol > build/host/jumpvol.log 2>&1 && grep -q "TEMP_JUMPVOL jump volume 115%" build/host/jumpvol.log && grep -q "TEMP_JUMPVOL jump volume 70%" build/host/jumpvol.log'
    run course "the PLAY button drawn as the green button in the wake line" play playbtn
    run course "Turkish: the title, the tip fading as the wake text comes in, the controls sheet" play turkish
    run course "an FM-1 with English and no language pack: OCT+ on the title opens the languages card (the globe, each language by its own name, the QR code of the LANGUAGES page); a key closes it" env FM1LANG=1 sh -c 'tests/run_arcave.sh langcard > build/host/langcard.log 2>&1 && grep -q "^sound" build/host/langcard.log'
    run course "a save wanting Français on an FM-1 without the French pack: English, the languages card at power-on with FRANÇAIS lit" env FM1LANG=1 TLANG=3 sh -c 'tests/run_arcave.sh langmissing > build/host/langmissing.log 2>&1 && grep -q "language 3 wanted, no pack here: English shown" build/host/langmissing.log'
    run course "Français read from the FM-1's language place (no built-in packs): the title and the wake line in French" env FM1LANG=1 PACK=3 TLANG=3 sh -c 'tests/run_arcave.sh langpack > build/host/langpack.log 2>&1 && grep -qE "^ +1 ms  language 3$" build/host/langpack.log'
    run course "another firmware's French pack in the FM-1's language place (GLOW THREAD's, firmware 2): no pack here, English, the languages card at power-on with FRANÇAIS lit" env FM1LANG=1 PACK=3 PACKFW=2 TLANG=3 sh -c 'tests/run_arcave.sh langforeign > build/host/langforeign.log 2>&1 && grep -q "language place: another firmware.s pack: no pack here" build/host/langforeign.log && grep -q "language 3 wanted, no pack here: English shown" build/host/langforeign.log'
    run course "the hollow behind the start: hidden by a rock face until Rock is on the ledge and rolls in: the third secret" sh -c 'tests/run_arcave.sh hollow 0 8 > build/host/hollow.log 2>&1 && grep -q "cave secret 3 found" build/host/hollow.log'
    run course "the settings, line by line" play menu
    run course "Dutch: the title, the wake text, the controls sheet, the settings, ABOUT" play dutch
    run cave "Dutch: into the cave, the Hat, the rings, the dish, the jukebox" play dutchstory 1
    run cave "into the cave, the Hat, the jukebox, the settings" play story 1
    run cave "the jukebox past the Hat: its name at the screen's edge, Rock settling in its dip, PLAY: the rings" sh -c 'tests/run_arcave.sh juke 2 > build/host/juke.log 2>&1 && grep -q "^sound" build/host/juke.log'
    run machines "JUICE WORKS: HOME, the lesson played through (a glass, pouring to the ticket's line, serving, moving a glass)" play help 4 4
    run machines "HOME in a machine: PLAY skips a step (the language stays); left alone, a step is shown again; a knob during the replay goes straight to the turn" play helpknob 4 4
    run machines "JUICE WORKS: ORDER UP! at the start, the order sliding in; a hint after 5 s for the keys, then the knob, then serving" play juicehelp 4 4
    run machines "REC in a game: the box, the game held under it; PLAY on again; REC twice: back to the Arcave" play recask 4 4
    run machines "CRYSTAL ROAD: HOME, the lesson on its own song, on the beat (a low crystal, missed then caught; a high then a low; the miss only shown; KNOB 1 and ALGO)" play helprun 4 3
    run machines "NIGHT BLOOM: HOME, the lesson played through (KNOB 1's petal onto its spore; each on its colour only shown, a key goes on; SELECT's ring, ALGORITHM's ring)" play helpbloom 4 5
    run cave "a new song at the mended jukebox: a long slide, effects, their page, kept (and saved)" sh -c 'tests/run_arcave.sh newsong 4 2 > build/host/newsong.log 2>&1 && grep -q "settings 0 saved" build/host/newsong.log'
    run cave "a song with a part added: OCT+ (the keys an octave up), the two bars filling the strip, RECORDED!; EDIT plays it on while a second part goes over it, PART ADDED!; kept (and saved)" sh -c 'tests/run_arcave.sh newsongdub 4 2 > build/host/newsongdub.log 2>&1 && grep -q "settings 0 saved" build/host/newsongdub.log && ! grep -q "the keys. octave" build/host/newsongdub.log'
    run cave "the rings, stuck: a minute (the note, HOME breathing), the hint page and back (the note gone), two minutes (HOME held three seconds: the rings glide into line, the light)" play hint 2 1
    run cave "the rings lock as they come into line (the foot shows which), a locked knob does nothing, the light" play lock 2 1
    run cave "YOUR SONG: a new song at the dish, PLAY: KEEP keeps it as YOUR SONG at once (none kept yet); ALGORITHM back from it: MUSIC ROOM LIVE (the last in the cave), then the last tune (no MUSIC ROOM LOOP kept), on twice: YOUR SONG, first in the list" sh -c 'tests/run_arcave.sh keepsong 4 2 > build/host/keepsong.log 2>&1 && [ "$(grep -c "KEEP AS A SONG: the jukebox.s song as YOUR SONG: kept" build/host/keepsong.log)" = 1 ] && grep -q "jukebox: MUSIC ROOM LIVE" build/host/keepsong.log && grep -q "jukebox: track 5 (ROLL ON)" build/host/keepsong.log && grep -q "jukebox: track 0 (YOUR SONG)" build/host/keepsong.log && ! grep -q "MUSIC ROOM LOOP" build/host/keepsong.log'
    run cave "YOUR SONG replaced: a YOUR SONG kept already, a new song at the dish, PLAY: KEEP asks first; REC says no (nothing kept, the song still on the screen), PLAY: yes, kept" env JUKESONG=1 sh -c 'tests/run_arcave.sh keepask 4 2 > build/host/keepask.log 2>&1 && [ "$(grep -c "KEEP AS A SONG: the jukebox.s song as YOUR SONG: kept" build/host/keepask.log)" = 2 ] && grep -qE "^ *370[0-9]{2} ms  KEEP AS A SONG.*kept" build/host/keepask.log && ! grep -qE "^ *3[456][0-9]{3} ms  KEEP AS A SONG" build/host/keepask.log'
    run cave "the four rings, the dish, a song kept, the power back (and saved)" sh -c 'tests/run_arcave.sh mend 2 1 > build/host/mend.log 2>&1 && grep -q "settings 0 saved" build/host/mend.log'
    run cave "the light back: it swells into the dish, the two cards (PLAY breathing: it skips), then the hand brushing the keys" sh -c 'tests/run_arcave.sh welcome 2 1 > build/host/welcome.log 2>&1 && grep -q "  9800 ms  lights: breathing 0000, PLAY 2" build/host/welcome.log && grep -q " 12900 ms  lights: breathing 0000, PLAY 0" build/host/welcome.log'
    run cave "the welcome skipped by a key: the dish at once" sh -c 'tests/run_arcave.sh welcomeskip 2 1 > build/host/welcomeskip.log 2>&1 && grep -q "  6800 ms  lights: breathing 0000, PLAY 2" build/host/welcomeskip.log && grep -q "  7500 ms  lights: breathing 0000, PLAY 0" build/host/welcomeskip.log'
    run course "the settings: skip to the Mystic Arcave, OCT+ confirms (and saved); in the cave OCT+ leaves the language and is the keys' octave; LANGUAGE (with its globe) changes it" sh -c 'tests/run_arcave.sh skip > build/host/skip.log 2>&1 && grep -q "settings 0 saved" build/host/skip.log && ! grep -qE "^ +6[0-9]{3} ms  language" build/host/skip.log && grep -qE "^ +7[89][0-9]{2} ms  language 1$" build/host/skip.log && grep -qE "^ +68[0-9]{2} ms  the keys. octave 1$" build/host/skip.log && ! grep -qE "^ +[0-5][0-9]{3} ms  the keys. octave" build/host/skip.log'
    run cave "the lit cave, a tune changed" play lit 4
    run cave "the mended jukebox: its name only in front of it, the offer of a new song only after Rock has left it once" env AT=522,380 sh -c 'tests/run_arcave.sh jukeback 4 9 > build/host/jukeback.log 2>&1 && grep -q "^sound" build/host/jukeback.log'
    run cave "the machines up close, lit: a crystal, a juice press, a flower" env AT=740,330 sh -c 'tests/run_arcave.sh cabinets 4 9 > build/host/cabinets.log 2>&1 && grep -q "^sound" build/host/cabinets.log'
    run cave "the ring secret: only a big hop at full roll off the high right ledge reaches it" env AT=850,167 sh -c 'tests/run_arcave.sh ringjump 4 9 > build/host/ringjump.log 2>&1 && grep -q "cave secret 2 found" build/host/ringjump.log'
    run cave "the keyboard in the cave: every key its note, lowest key lowest, in each tune's own key; with LINK on, the shared key" env AT=466,274 sh -c 'tests/run_arcave.sh keys 4 9 > build/host/keys.log 2>&1 && grep -q "key 0 plays 48 (tune 1)" build/host/keys.log && grep -q "key 13 plays 62 (tune 2)" build/host/keys.log && grep -q "key 0 plays 50 (tune 3)" build/host/keys.log && grep -q "key 13 plays 69 (tune 4)" build/host/keys.log && grep -q "key 26 plays 79 (tune 5)" build/host/keys.log && grep -q "1[0-9]* ms  key 0 plays 45 (tune 3)" build/host/keys.log'
    run cave "the keys' octave in the cave (OCT- OCT+, O7): a step up an octave, up to two, the top a dull blip; down to one under, the bottom the same; back in the middle; kept (and saved)" env AT=466,274 sh -c 'tests/run_arcave.sh octave 4 9 > build/host/octave.log 2>&1 && grep -q " 1001 ms  key 13 plays 64 (tune 0)" build/host/octave.log && grep -q " 2001 ms  key 13 plays 76 (tune 0)" build/host/octave.log && grep -q " 3521 ms  key 0 plays 72 (tune 0)" build/host/octave.log && grep -q " 5601 ms  key 0 plays 36 (tune 0)" build/host/octave.log && grep -q " 6521 ms  key 13 plays 64 (tune 0)" build/host/octave.log && grep "the keys. octave" build/host/octave.log | awk "{print \$NF}" | tr "\n" " " | grep -q "^1 2 1 0 -1 0 $" && grep -q "settings 0 saved" build/host/octave.log'
    run cave "the battery: its level in the settings' corner; low, flashing in the corner on any screen" env AT=466,274 sh -c 'tests/run_arcave.sh batt 4 9 > build/host/batt.log 2>&1 && grep -q "^sound" build/host/batt.log'
    run cave "a booster, a secret high up; GLO held does nothing but open the settings as it is let go; on their last line PLAY held three seconds: the save wiped (and saved)" sh -c 'tests/run_arcave.sh boost 4 > build/host/boost.log 2>&1 && grep -q "the whole save wiped" build/host/boost.log && ! grep -q "1[0-7][0-9][0-9][0-9] ms  the whole save wiped" build/host/boost.log'
    run course "the room up on the left, its door, outside: over the start line" play door 4 7
    run course "the race back: cheering rock friends where the signs stood" play racecrowd 4 6
    run course "the race back, start to finish, downhill all the way (and the time saved)" sh -c 'tests/run_arcave.sh race 4 6 > build/host/race.log 2>&1 && grep -q "race back: over the finish" build/host/race.log && grep -q "settings 0 saved" build/host/race.log'
    run course "the race back, its start: out of the Arcave door at the top, the start line, the first drop" play racestart 4 6
    run course "the race back, its end: into the opening area, over the finish; the congratulations, the opening course back under them; then the short way down" sh -c 'tests/run_arcave.sh racefinish 4 6 > build/host/racefinish.log 2>&1 && grep -q "race back: the opening course back (Rock at x" build/host/racefinish.log'
    run machines "CRYSTAL ROAD, every note caught: the start card, SPORE DRIFT in PEBBLE to its end (ROCK and CRYSTAL open), KNOB 1 to CRYSTAL, HOME, EDIT: every song (and saved)" env CATCH=1 sh -c 'tests/run_arcave.sh road 4 3 > build/host/road.log 2>&1 && grep -q "CRYSTAL ROAD tune 1 mode 2: 23 notes" build/host/road.log && grep -q "settings 0 saved (3412 B)" build/host/road.log'
    run machines "CRYSTAL ROAD: all six songs, each its own road, SELECT turning the song" env CATCH=1 sh -c 'tests/run_arcave.sh roadsongs 4 3 > build/host/roadsongs.log 2>&1 && grep -q "CRYSTAL ROAD tune 0 mode 0" build/host/roadsongs.log'
    run machines "CRYSTAL ROAD's start card plays the song as a perfect player would, its keys lighting as each note plays" sh -c 'tests/run_arcave.sh roaddemo 4 3 > build/host/roaddemo.log 2>&1 && grep -q "demo: keys lit 00FE000 (tune 1, PEBBLE)" build/host/roaddemo.log'
    run machines "CRYSTAL ROAD, nobody playing: PEBBLE still reaches its end, a key on the result card replays it to practise, then ROCK: the hearts go, GAME OVER" sh -c 'tests/run_arcave.sh road2 4 3 > build/host/road2.log 2>&1 && grep -q "CRYSTAL ROAD tune 1 mode 1" build/host/road2.log && grep -q "PEBBLE) practice" build/host/road2.log'
    run machines "JUICE WORKS: a drink poured and served, a glass moved, a spill" env CATCH=1 sh -c 'tests/run_arcave.sh table 4 4 > build/host/table.log 2>&1 && grep -q "^sound" build/host/table.log'
    run course "FX latched to the beat: held half a second, latched; held with knobs, the effect set (helpers at the edges) and still latched; a tap unlatches; a hold with a knob never latches; kept in the save; FX HELPERS off in the settings" sh -c 'tests/run_arcave.sh fxlatch 4 1 > build/host/fxlatch.log 2>&1 && grep -q "1481 ms  FX latched: INVERTED" build/host/fxlatch.log && grep -q "FX: WAVE 2, glitch 20, volume 100, KNOB 3 65" build/host/fxlatch.log && grep -q "5521 ms  FX unlatched" build/host/fxlatch.log && [ "$(grep -c "FX latched" build/host/fxlatch.log)" = 2 ] && grep -q "11481 ms  FX latched: WAVE" build/host/fxlatch.log && grep -q "4721 ms  settings 0 saved (3412 B)" build/host/fxlatch.log'
    run course "FX a dozen times; child ear protection (and saved)" sh -c 'tests/run_arcave.sh fx 4 > build/host/fx.log 2>&1 && grep -q "settings 0 saved" build/host/fx.log'
    run cave "the profile: the settings' first line, NAME YOUR ROCK (keys type, PRESETS rolls a letter, OCT- rubs out, FX throws the dice), HELLO, the card, the upgrades and back (and saved)" env AT=466,274 sh -c 'tests/run_arcave.sh name 4 9 > build/host/name.log 2>&1 && grep -q "Rock is named" build/host/name.log && grep -q "settings 0 saved" build/host/name.log && ! grep -q "the keys. octave" build/host/name.log'
    run cave "EDIT: the upgrades with 600 tickets: a stone, a hat, glasses and a trail bought and worn, a light, a spark, a voice and a jump bought and given to key colours by a key, then too few tickets" env AT=466,274 TICKETS=600 sh -c 'tests/run_arcave.sh shop 4 9 > build/host/shop.log 2>&1 && grep -q "bought MOSSY for 15 tickets, 585 left" build/host/shop.log && grep -q "bought FLIP for 30 tickets, 160 left" build/host/shop.log && ! grep -q "bought STAR JUMP" build/host/shop.log'
    run cave "the tickets: CRYSTAL ROAD's PEBBLE song caught to its end pays 18; back in the Arcave the Hat calls and tells of them" env CATCH=1 sh -c 'tests/run_arcave.sh tickets 4 3 > build/host/tickets.log 2>&1 && grep -q "tickets: 18 paid out, 18 in the pocket" build/host/tickets.log'
    run cave "Ben's rule for menus: ALGORITHM moves down the settings; in the upgrades SELECT turns the shelves and ALGORITHM goes down one; a trail tried on is left behind Rock on his stage" env AT=466,274 TICKETS=600 sh -c 'tests/run_arcave.sh knobrule 4 9 > build/host/knobrule.log 2>&1 && grep -q "settings: line 3" build/host/knobrule.log && grep -qE "shop: trail NOTES tried on, [1-9]" build/host/knobrule.log && grep -qE "shop: trail BUBBLES tried on, [1-9]" build/host/knobrule.log'
    run cave "the Hat, the jukebox mended and nothing he must say: what the Arcave is, an arcade in a cave" env AT=392,390 sh -c 'tests/run_arcave.sh hatarcave 4 9 > build/host/hatarcave.log 2>&1 && grep -q "the Hat: what the Arcave is" build/host/hatarcave.log'
    run cave "the Hat's pool (O23): what the Arcave is first; spoken to again soon after, the same; five minutes of play later another of his tips and flavour lines" env AT=392,390 sh -c 'tests/run_arcave.sh hatpool 4 9 > build/host/hatpool.log 2>&1 && grep -q "  1001 ms  the Hat.s line 0 of the pool" build/host/hatpool.log && grep -q " 12001 ms  the Hat.s line 0 of the pool" build/host/hatpool.log && grep -qE "320001 ms  the Hat.s line [1-8] of the pool" build/host/hatpool.log'
    run room "GLO held in the cave (O23): at 1.5 s the count to the music room, 3 2 1 with a bar; held through it, the beam, Rock in the music room" env AT=466,274 sh -c 'tests/run_arcave.sh glotele 4 9 > build/host/glotele.log 2>&1 && grep -q "  2481 ms  GLO held: to the music room in 3" build/host/glotele.log && grep -q "  4881 ms  GLO held through the count: the beam" build/host/glotele.log && grep -q "teleported to the music room" build/host/glotele.log'
    run room "GLO held in the cave, let go during the count: called off, no settings; a tap after: the settings" env AT=466,274 sh -c 'tests/run_arcave.sh glocancel 4 9 > build/host/glocancel.log 2>&1 && grep -q "GLO let go: the teleport called off" build/host/glocancel.log && [ "$(grep -c "GLO let go: the settings" build/host/glocancel.log)" = 1 ] && grep -q "  4561 ms  GLO let go: the settings" build/host/glocancel.log && ! grep -q "teleported" build/host/glocancel.log'
    run cave "the four rings of glass, no knob 1-4 turned for 5 s: a little FM-1 with KNOB 1-4 lit and turning pops in; SELECT does not send it away, KNOB 3 does, and it does not come back" sh -c 'tests/run_arcave.sh ringknobs 2 1 > build/host/ringknobs.log 2>&1 && grep -q "  5001 ms  rings: no knob 1-4 turned" build/host/ringknobs.log && grep -q "  6601 ms  rings: a knob 1-4 turned" build/host/ringknobs.log && [ "$(grep -c "knobs. FM-1" build/host/ringknobs.log)" = 2 ]'
    run cave "the four rings of glass, KNOB 1 turned in the first seconds: the little FM-1 with KNOB 1-4 never comes (and the dish has none)" sh -c 'tests/run_arcave.sh ringknobs2 2 1 > build/host/ringknobs2.log 2>&1 && grep -q "^sound" build/host/ringknobs2.log && ! grep -q "knobs. FM-1" build/host/ringknobs2.log'
    run cave "the gift shop in the room up on the left: the stall and its keeper, Rock settles in front of it, PLAY: the upgrades, EDIT closes; a firm roll on to the door outside" env AT=-64,181 TICKETS=100 sh -c 'tests/run_arcave.sh giftshop 4 9 > build/host/giftshop.log 2>&1 && grep -q "^sound" build/host/giftshop.log'
    run cave "the Hat's compliment: one machine played, the tickets' talk; MOSSY bought on EDIT; away and back, the Hat calls and praises MOSSY by name on the stone shelf's line; a SPROUT bought later: no second compliment" env TSIZE=0 AT=560,380 DONE=1 TICKETS=100 sh -c 'tests/run_arcave.sh hatbuy 4 9 > build/host/hatbuy.log 2>&1 && grep -q "the Hat tells: 1" build/host/hatbuy.log && grep -q "bought MOSSY for 15" build/host/hatbuy.log && grep -q "the Hat on MOSSY: MOSSY! " build/host/hatbuy.log && grep -q "bought SPROUT" build/host/hatbuy.log && grep -c "the Hat tells: 3" build/host/hatbuy.log | grep -q "^1$"'
    run cave "two machines played and no name: the Hat calls from the left, Rock comes, it speaks" env AT=560,380 DONE=3 sh -c 'tests/run_arcave.sh hatcall 4 9 > build/host/hatcall.log 2>&1 && grep -q "the Hat tells: 1" build/host/hatcall.log'
    run link "the settings with a radio (a pretend one): BLUETOOTH on from the start; off, then on again: starting, waiting, connected" env BT=1 sh -c 'tests/run_arcave.sh btmenu 4 > build/host/btmenu.log 2>&1 && grep -q "settings 0 saved" build/host/btmenu.log'
    run machines "NIGHT BLOOM" play bloom 4 5
    run machines "the keys' octave in a machine (O7): NIGHT BLOOM's keys play along an octave over the cave's; OCT+ one more; OCT- twice, one under where they began" sh -c 'tests/run_arcave.sh octbloom 4 5 > build/host/octbloom.log 2>&1 && grep -q " 1521 ms  key 13 plays 74 (tune 2)" build/host/octbloom.log && grep -q " 2401 ms  key 13 plays 86 (tune 2)" build/host/octbloom.log && grep -q " 3601 ms  key 13 plays 62 (tune 2)" build/host/octbloom.log'
    run machines "NIGHT BLOOM, every spore caught: SELECT, ALGORITHM, then KNOB 2 at fifty-eight, each with its arrow" env CATCH=1 sh -c 'tests/run_arcave.sh bloom4 4 5 > build/host/bloom4.log 2>&1 && grep -q "^sound" build/host/bloom4.log'
    run machines "NIGHT BLOOM, every spore caught: as each new ring joins, its first spore comes in alone, ringed" env CATCH=1 sh -c 'tests/run_arcave.sh bloomlead 4 5 > build/host/bloomlead.log 2>&1 && grep -q "^sound" build/host/bloomlead.log'
    run machines "a machine's first visit: NIGHT BLOOM's start card in colour; HOME in a box, no HOME line under it; a knob sets it aside; HOME read: the line back (and saved)" sh -c 'tests/run_arcave.sh homebig 4 5 > build/host/homebig.log 2>&1 && grep -q "settings 0 saved" build/host/homebig.log'
    run machines "a machine's first visit, CRYSTAL ROAD: the HOME box over the card; KNOB 1 sets it aside for three seconds; PLAY: played once" sh -c 'tests/run_arcave.sh homebigtouch 4 3 > build/host/homebigtouch.log 2>&1 && grep -q "^sound" build/host/homebigtouch.log'
    run course "the emulator's BIG SCREEN: the text one size smaller than the setting" env BIG=1 sh -c 'tests/run_arcave.sh bigtext 4 4 > build/host/bigtext.log 2>&1 && grep -q "^sound" build/host/bigtext.log'
    run cave "EDIT: SUNGLASSES on the face shelf, tried on, bought, worn in the cave" env AT=466,274 TICKETS=600 sh -c 'tests/run_arcave.sh sunglasses 4 9 > build/host/sunglasses.log 2>&1 && grep -q "bought SUNGLASSES for 180 tickets, 420 left" build/host/sunglasses.log'
    run cave "EDIT: the bushy MOUSTACHE (no mouth) on the face shelf, bought, worn in the cave" env AT=466,274 TICKETS=600 sh -c 'tests/run_arcave.sh moustache 4 9 > build/host/moustache.log 2>&1 && grep -q "bought MOUSTACHE for 60 tickets, 540 left" build/host/moustache.log'
    run course "the small text size" env TSIZE=0 sh -c 'tests/run_arcave.sh story 1 > build/host/story0.log 2>&1 && grep -q "^sound" build/host/story0.log'
    run course "the large text size" env TSIZE=2 sh -c 'tests/run_arcave.sh story 1 > build/host/story2.log 2>&1 && grep -q "^sound" build/host/story2.log'
    run undersong "the well in the cave floor: an old well with a bucket; PLAY: Rock in the bucket, a knob lowers him, the rope snaps, down; REC comes back up" env AT=246,380 sh -c 'tests/run_arcave.sh well 4 9 > build/host/well.log 2>&1 && grep -q "MIDI out BF 110" build/host/well.log && grep -q "MIDI out BF 117 9" build/host/well.log'
    run undersong "UNDERSONG with a friend who never misses: the story's four chapters, the finale, the four games' scores, ROCK-OFF (and saved)" env DUO=0 CATCH=1 sh -c 'tests/run_arcave.sh duo 4 10 > build/host/duo.log 2>&1 && grep -q "UNDERSONG NOTE RALLY: 5900 of 3600, 3 stars, chapters 4" build/host/duo.log && grep -q "UNDERSONG ROCK-OFF: 11400 of 11400" build/host/duo.log && grep -q "settings 0 saved (3412 B)" build/host/duo.log'
    run undersong "UNDERSONG for three, beside two friends who never miss: the five games for three, each with its own score" env NP=3 DUO=0 CATCH=1 sh -c 'tests/run_arcave.sh trio 4 10 > build/host/trio.log 2>&1 && grep -q "UNDERSONG FOR THREE ECHO STEPS: 10500 of 10500, 3 stars, chapters 3" build/host/trio.log && grep -q "UNDERSONG FOR THREE TWIN ROAD: 14000 of 14000" build/host/trio.log && grep -q "UNDERSONG FOR THREE POTION CHOIR: 1800 of 1800" build/host/trio.log && grep -q "UNDERSONG FOR THREE ROCK-OFF: 11400 of 11400" build/host/trio.log'
    run undersong "UNDERSONG, nobody playing beside a friend who never misses: POTION CHOIR is not cleared, the story stays at its first chapter" env DUO=0 sh -c 'tests/run_arcave.sh duoidle 4 10 > build/host/duoidle.log 2>&1 && grep -q "UNDERSONG POTION CHOIR: .* 0 stars, chapters 0" build/host/duoidle.log'
    run room "the music room: SCL opens THE GEODE, its lesson step by step, then playing, the plectrum, EDIT, scatter" play room 4 11
    run room "the tunnel off the high right ledge: down it, the door opens, PLAY: into the music room, PLAY at its door: back in the tunnel" env AT=840,160 sh -c 'tests/run_arcave.sh tunnel 4 9 > build/host/tunnel.log 2>&1 && grep -q "^sound" build/host/tunnel.log'
    run room "the tunnel rolled into slowly: its floor holds Rock (it threw him to its roof), on down to the music room's door" env AT=840,160 sh -c 'tests/run_arcave.sh tunnelslow 4 9 > build/host/tunnelslow.log 2>&1 && grep -q "^sound" build/host/tunnelslow.log'
    run room "TELEPORT TO MUSIC ROOM in the settings, the story told: a beam out of the cave, a flash, Rock in the music room" env AT=466,274 sh -c 'tests/run_arcave.sh teleport 4 9 > build/host/teleport.log 2>&1 && grep -q "teleported to the music room" build/host/teleport.log'
    run room "down the tunnel (O22): the jukebox's tune goes down as the music room comes up, by the distance to the door; the room alone at the door, the tune alone again out of it" env AT=840,160 AS=tunnelfade sh -c 'tests/run_arcave.sh tunnel 4 9 > build/host/tunnelfade.log 2>&1 && grep -q "tunnel: the room 1[0-9][0-9]/256, the jukebox [0-9]*/256" build/host/tunnelfade.log && grep -q "tunnel: the room 256/256, the jukebox 0/256" build/host/tunnelfade.log && grep -q "tunnel: the room 0/256, the jukebox 256/256" build/host/tunnelfade.log'
    run cave "MUSIC ROOM LIVE (O22): ALGORITHM back from the jukebox's first track in the cave: the music room as it sounds now, heard out here (its instruments and loop); ALGORITHM on: the jukebox's own again" env AT=466,274 sh -c 'tests/run_arcave.sh musiclive 4 9 > build/host/musiclive.log 2>&1 && grep -q "  1001 ms  jukebox: MUSIC ROOM LIVE" build/host/musiclive.log && grep -qE "MUSIC ROOM LIVE over: [1-9][0-9]+ of the room" build/host/musiclive.log && grep -q "  7001 ms  jukebox: track 0 (YOUR SONG)" build/host/musiclive.log'
    run room "about the music room: the floor, the booster, a slide, a cap, a bubble up to the chimes" play hall 4 11
    run room "THE POOL, the mixer: levels, a mute, the current, its menu" play pool 4 11
    run room "ROOTS: its lesson, the wind, the beetle, EDIT" play roots 4 11
    run room "the room's lessons wait for the player: ROOTS' first step stays up its demonstration round again; SELECT on and back; ALGORITHM scrolls a long caption (large text)" env TSIZE=2 sh -c 'tests/run_arcave.sh roomwait 4 11 > build/host/roomwait.log 2>&1 && grep -q "21001 ms  lesson step 2 of 7" build/host/roomwait.log && grep -q "23001 ms  lesson step 1 of 7" build/host/roomwait.log && [ "$(grep -c "lesson step" build/host/roomwait.log)" = 2 ]'
    run room "the music room: GLO held is the quick mix (a mute, a solo, a stop, a level), gone when let go; a tap is the settings, MUSIC ROOM their first line: Rock's sounds, the metronome, the count-in (and saved); REC then waits for the bar" sh -c 'tests/run_arcave.sh quickmix 4 11 > build/host/quickmix.log 2>&1 && grep -q "mix key 0: ROOTS mute 1 solo 0 run 1" build/host/quickmix.log && grep -q "mix key 1: ROOTS mute 1 solo 1" build/host/quickmix.log && grep -q "mix key 6: THE GEODE mute 0 solo 0 run 0" build/host/quickmix.log && grep -q "room setting ROCK.S SOUNDS -> SOFT" build/host/quickmix.log && grep -q "room setting COUNT-IN -> ON" build/host/quickmix.log && grep -q "settings 0 saved" build/host/quickmix.log'
    run room "the music room's settings: UI SOUNDS under ROCK'S SOUNDS, ON until turned OFF (and saved); then the menus' blips and going to ROOTS or THE POOL by its button are quiet" sh -c 'tests/run_arcave.sh uisounds 4 11 > build/host/uisounds.log 2>&1 && grep -q "room setting UI SOUNDS -> OFF" build/host/uisounds.log && ! grep -qE "^ +1[0-9]{3} ms  ui sound" build/host/uisounds.log && grep -q "ui sound 67 kept quiet" build/host/uisounds.log && grep -q "station 1 opens, quietly" build/host/uisounds.log && grep -q "station 3 opens, quietly" build/host/uisounds.log && grep -q "settings 0 saved" build/host/uisounds.log'
    run room "the music room: GLO held and FX, ENV or EDIT goes straight to ROOTS, THE POOL, CRYSTAL SEAM, from the floor or another one; letting go of GLO opens no settings" sh -c 'tests/run_arcave.sh glojump 4 11 > build/host/glojump.log 2>&1 && grep -q "GLO + FX: station 1$" build/host/glojump.log && grep -q "GLO + ENV: station 3$" build/host/glojump.log && grep -q "GLO + EDIT: station 5$" build/host/glojump.log'
    run room "the music room: HOME held in an instrument is HOW IT WORKS, its lessons by topic; one of its own, one every instrument has (LFO), back to the list each time; then the pool's" sh -c 'tests/run_arcave.sh roomtopics 4 11 > build/host/roomtopics.log 2>&1 && grep -q "HOW IT WORKS: THE GEODE, 15 topics" build/host/roomtopics.log && grep -q "topic: SHELL AND STONE" build/host/roomtopics.log && grep -q "topic: LFO: SWINGS" build/host/roomtopics.log && grep -q "HOW IT WORKS: THE POOL, 9 topics" build/host/roomtopics.log && grep -q "topic: MUTE, SOLO, STOP" build/host/roomtopics.log'
    run room "MUSHROOM RACK: its lesson, the line, the reset, EDIT" play rack 4 11
    run room "CRYSTAL SEAM: its lesson, breaking and shards, the drip, EDIT" play seam 4 11
    run undersong "UNDERSONG, the story told: TWIN ROAD's card turned to another song, and that one is played and scored" env DUO=4 CATCH=1 sh -c 'tests/run_arcave.sh duosong 4 10 > build/host/duosong.log 2>&1 && grep -q "UNDERSONG TWIN ROAD on MYCELIUM NIGHTS: 11600 of 11600, 3 stars" build/host/duosong.log'
    run undersong "POTION CHOIR by hand: the friend pours, a knob and a key pour yours (the wrong rock), one round runs out of time" env DUO=0 sh -c 'tests/run_arcave.sh duopot 4 10 > build/host/duopot.log 2>&1 && grep -q "UNDERSONG POTION CHOIR: 600 of 1200, 0 stars, chapters 0" build/host/duopot.log && grep -q "the CPU friend says: THE ONE THAT NEEDS IT IS POINTED, BLUE, WITH TWO EYES, AN O FOR A MOUTH AND TWO CRYSTALS ON ITS HEAD." build/host/duopot.log'
    run undersong "NOTE RALLY by hand: a key serves, the note falls where Rock is not, it is served again" env DUO=3 sh -c 'tests/run_arcave.sh duorally 4 10 > build/host/duorally.log 2>&1 && grep -q "UNDERSONG NOTE RALLY: 400 of 3600, 0 stars, chapters 3" build/host/duorally.log'
    run undersong "the settings: START UNDERSONG OVER asks which; GLO: neither; OCT-: UNDERSONG's chapters back to none, its scores kept, the banner (and saved)" sh -c 'tests/run_arcave.sh duoreset 4 9 > build/host/duoreset.log 2>&1 && grep -q "UNDERSONG started over: chapters 0, scores kept" build/host/duoreset.log && grep -c "UNDERSONG started over" build/host/duoreset.log | grep -q "^1$" && grep -q "settings 0 saved" build/host/duoreset.log && ! grep -q "the keys. octave" build/host/duoreset.log'
    run undersong "the settings: START UNDERSONG OVER, OCT+: its chapters and its best scores both (and saved)" sh -c 'tests/run_arcave.sh duowipe 4 9 > build/host/duowipe.log 2>&1 && grep -q "UNDERSONG started over: chapters 0, scores cleared" build/host/duowipe.log && grep -q "settings 0 saved" build/host/duowipe.log && ! grep -q "the keys. octave" build/host/duowipe.log'
    run undersong "POTION CHOIR's opening runs to its end by itself (the well, the silent choir, the drop, Pink's gleam, Teal pours), then its lesson: two steps shown, a knob and a key at YOUR TURN, two more shown, ALL DONE; then ready and the game" env DUO=0 sh -c 'tests/run_arcave.sh duolesson 4 10 > build/host/duolesson.log 2>&1 && grep -q "lesson: step 3 of 6 done (at your turn)" build/host/duolesson.log && grep -q "lesson: step 4 of 6 done (at your turn)" build/host/duolesson.log && grep -q "lesson: all done" build/host/duolesson.log && grep -q "MIDI out BF 117 6" build/host/duolesson.log'
    run undersong "ECHO STEPS, the place: the story's opening runs to its end by itself, then a cave of chasms, each path made by whoever leads and followed by the other, to the Echo's family" env DUO=2 CATCH=1 sh -c 'tests/run_arcave.sh duoecho 4 10 > build/host/duoecho.log 2>&1 && grep -q "UNDERSONG ECHO STEPS: 3500 of 3500, 3 stars, chapters 3" build/host/duoecho.log'
    run undersong "ECHO STEPS by hand: PLAY skips the opening; a path of one note, so the Echo adds a stone; the friend's own path next" env DUO=2 sh -c 'tests/run_arcave.sh duopath 4 10 > build/host/duopath.log 2>&1 && grep -q "a stone in round 0, half beat 2, colour 1$" build/host/duopath.log && grep -q "a stone in round 0, half beat 0, colour 1 (the Echo.s)" build/host/duopath.log && grep -q "a stone in round 1, half beat 0" build/host/duopath.log'
    run undersong "NOTE RALLY, the place: the story's opening (the door, the giant asleep, the note), PLAY skips its end; the rally in the giant's hall" env DUO=3 CATCH=1 sh -c 'tests/run_arcave.sh duorallyplace 4 10 > build/host/duorallyplace.log 2>&1 && grep -q "^sound" build/host/duorallyplace.log'
    run undersong "ONE VOICE: the list's last line, its opening to the end, sixteen walls with both halves played by themselves, the swap, a best (and saved)" env DUO=0 CATCH=1 sh -c 'tests/run_arcave.sh duovoice 4 10 > build/host/duovoice.log 2>&1 && grep -q "UNDERSONG ONE VOICE: 4800 of 4800, 3 stars, chapters 0" build/host/duovoice.log && grep -c "ONE VOICE: wall .* rings" build/host/duovoice.log | grep -q "^16$" && grep -q "settings 0 saved" build/host/duovoice.log'
    run undersong "ONE VOICE by hand: a white key held rings the first wall; the knob never turned, the second breaks on its shape" env DUO=0 sh -c 'tests/run_arcave.sh duovoicehand 4 10 > build/host/duovoicehand.log 2>&1 && grep -q "ONE VOICE: wall 1 (height 1, shape 0) rings" build/host/duovoicehand.log && grep -q "ONE VOICE: wall 2 .* breaks: one half was wrong" build/host/duovoicehand.log'
    run undersong "UNDERSONG's emotes (O7): OCT+ a sung \"yay!\", OCT- a \"hey!\", each sent as op 0; one too soon after another let go by; three at once, then one every two seconds; never the keys' octave" env DUO=0 sh -c 'tests/run_arcave.sh duoemote 4 10 > build/host/duoemote.log 2>&1 && grep -q " 8001 ms  UNDERSONG: seat 0 sings yay!" build/host/duoemote.log && grep -c "UNDERSONG: seat 0 sings" build/host/duoemote.log | grep -q "^4$" && grep -c "MIDI out BF 117 0$" build/host/duoemote.log | grep -q "^4$" && grep -q "10281 ms  UNDERSONG: seat 0 sings hey!" build/host/duoemote.log && ! grep -q "the keys. octave" build/host/duoemote.log'
    if [ -f build/emu-catch/fm-arcave.wasm ]; then run undersong "UNDERSONG between browser builds wired to each other: seats, one clock, the story, ROCK-OFF, REC, a friend leaving; then three: all five games for three, one going dark" node tests/duo_test.mjs; fi
    if [ -f build/emu-catch/fm-arcave.wasm ]; then run undersong "UNDERSONG online: three browser builds through the lobby server (server/node.mjs) and the Online page's code, 80 ms each way: a lobby made, joined, refused; two games for two, a broken connection, ECHO STEPS for three, one leaving" node tests/online_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ]; then run room "the music room with friends: four browser builds through the Link page's relay code; one room sent to each who comes in, one player an instrument, knobs, layouts, the pool, the quick mix, one loop recorded by all, the host going dark, one turning TOGETHER off" node tests/room_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ]; then run room "the music room with friends, 150 ms each way (as online)" node tests/room_test.mjs 150; fi
    if [ -f build/emu/fm-arcave.wasm ]; then run link "PLAY WITH MY FM-1: a browser build as the FM-1, the page's remote.js, a made-up MIDI port: the save over and back, buttons, keys, knobs, lights, goodbye, silence, a save of another size, a damaged one" node tests/remote_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ]; then run link "PLAY WITH MY FM-1 (BLUETOOTH): the same over a made-up Bluetooth link, 15 ms a connection event, 20-octet packets: both saves whole, nothing dropped, no hello missed; a language pack the same way" node tests/remote_ble_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ]; then run link "PLAY WITH MY FM-1 (BLUETOOTH) as a Mac: writes taken at once, six packets an event, the FM-1's ring of 64 coming in now and then not read for 40 ms: the page's save paced by what the FM-1 says it has read" node tests/remote_ble_test.mjs mac; fi
    run machines "a loaded machine's version on its start card: GLOW CAPS, VERSION 1" env MOD=1 sh -c 'tests/run_arcave.sh machver 4 3 > build/host/machver.log 2>&1 && grep -q "slot 0 version 1" build/host/machver.log'
    run machines "a loaded machine from before versions (its header says 0): it loads and runs as ever, NO VERSION on its start card" env MOD=1 TVER=0 AS=machver0 sh -c 'tests/run_arcave.sh machver 4 3 > build/host/machver0.log 2>&1 && grep -q "slot 0 shows: NO VERSION" build/host/machver0.log && grep -q "^sound" build/host/machver0.log'
    run machines "GLOW CAPS, a machine loaded into the first ledge's slot: its start card over its own picture, HOME's page of its own words, a game, the card after it with its best and the tickets, REC back to the Arcave" env MOD=1 sh -c 'tests/run_arcave.sh glowcaps 4 3 > build/host/glowcaps.log 2>&1 && grep -q "tickets: [0-9]* paid out" build/host/glowcaps.log && grep -q "^sound" build/host/glowcaps.log'
    run machines "the cave with a loaded machine on its second ledge: its cabinet, its name over it" env MOD=2 AT=466,274 sh -c 'tests/run_arcave.sh cabinets 4 9 > build/host/cabinets-mod.log 2>&1 && grep -q "^sound" build/host/cabinets-mod.log'
    run room "a loaded instrument from before versions: THE SPRING with 0 in its header plays its lesson and the room as ever, NO VERSION under its box" env INS=2 TVER=0 AS=springver0 sh -c 'tests/run_arcave.sh spring 4 11 > build/host/springver0.log 2>&1 && grep -q "slot 4 shows: NO VERSION" build/host/springver0.log && grep -q "^sound" build/host/springver0.log'
    run room "THE SPRING, an instrument loaded into THE GEODE's place of the music room: its lesson of six steps, its knobs, lily pads, the frog, keys of both rows, EDIT, its topics under HOME held, the room with its basin (and saved)" env INS=2 sh -c 'tests/run_arcave.sh spring 4 11 > build/host/spring.log 2>&1 && grep -q "slot 4 version 1" build/host/spring.log && grep -q "HOW IT WORKS: THE SPRING, 15 topics" build/host/spring.log && grep -q "topic: DEPTH" build/host/spring.log && grep -q "settings 0 saved (3412 B)" build/host/spring.log'
    run room "the music room as ever with an instrument loaded into another place: THE GEODE's lesson and playing beside THE SPRING in ROOTS' place" env INS=1 sh -c 'tests/run_arcave.sh room 4 11 > build/host/room-ins.log 2>&1 && grep -q "^sound" build/host/room-ins.log'
    if [ -f build/emu/fm-arcave.wasm ]; then run machines "the mystic machines' slots: machine files read, moved and sealed; an FM-1's ledges read; GLOW CAPS loaded in pieces and played; damaged and foreign machines refused; the ledges chosen, kept over a restart; the music room's places the same way (THE SPRING loaded, played, swapped with THE GEODE, each as it was left); the browser game's own bank" node tests/machines_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ]; then run link "the save, backed up: what a save holds, an older one brought up to date, a backup as a file, the list in the browser, an FM-1's save read and put back, the FM-1's own spare copy" node tests/save_test.mjs; fi
    run link "the Mystic Arcave profile's format (tests/profile_test.c): records beside their old copy, the power cut at every byte, a damaged copy, a newer format, a third kind, sections and items a newer firmware wrote kept byte for byte, the songs' halves, the rescue" sh tests/profile_format.sh
    if [ -f build/emu/fm-arcave.wasm ]; then run link "the profile in the game (the browser build as the FM-1): the move from saves of 0.21-0.28, 0.29 and now, field by field, with the jukebox's song and the room's loop; again; cut off at each step; a newer firmware's profile rewritten keeping what it does not know; a damaged copy; a newer format, a section it must understand, a third kind; the mirror played on by 0.29; the rock backed up and put back over the link, a game backup and a page's play; into the browser's game; KEEP AS A SONG at the pool" node tests/profile_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ] && node --experimental-sqlite --no-warnings -e "require('node:sqlite')" >/dev/null 2>&1; then run link "the rock account (docs/ACCOUNT.md) against a local server and a stand-in mailer (nothing sent), by the ACCOUNT page's own code: only the site; a code and a link (its page a button); claims (age, the same name by its key, three an inbox, a claim a day); a new name, the email changed (two codes, or 7 days and UNDO); the monthly email and its way out; DOWNLOAD MY DATA; DELETE; sessions and unused accounts ending; the claim in the rock and the game's card" sh tests/account_test.sh; fi
    run link "the language packs' sources: the texts' numbers kept, each .po file's marks, letters and widths, the built-in copy and the card's QR code up to date; packs read back as the firmware reads them (older, newer, a newer format, damaged, cut)" sh tests/lang_check.sh
    if [ -f build/emu/fm-arcave.wasm ]; then run link "the language packs on an FM-1 that has only English (the browser build without its packs): the card; FRANCAIS sent and kept; a byte spoiled, a pack cut off halfway, German for an older and a newer firmware, a newer format, the place emptied, a save from another FM-1; the browser game with all seven" node tests/langs_test.mjs; fi
    run link "Bluetooth on the Link pages: the packets (and against the FM-1's codec when it is in the tree), two made-up FM-1s by Bluetooth on the LOCAL and ONLINE pages' own scripts" node tests/ble_web_test.mjs
    run link "the LINK page's clock: MIDI CLOCK IN followed (its tempo and START's bar one, sent to an FM-1), the clock stopped (the link runs on at its tempo), INTERNAL again; ABLETON LINK by MIDI clock" node tests/link_clock_test.mjs
    if [ -f build/emu/fm-arcave.wasm ]; then run link "the browser build in Node" node tests/emu_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ]; then run link "touch on the drawn screen (docs/TOUCH.md), the browser build played by fingers alone: the title, the course (the ground pushed, the air tapped), the cave (its PLAY prompt, the Hat's box), the settings (a line tapped, a drag, LANGUAGE stepped and back, ERASE EVERYTHING held), NAME YOUR ROCK, CRYSTAL ROAD (its card, the road lane by lane), the geode (its rim knocked and spun), the pool (a stone moved, its keys), NIGHT BLOOM's ring; a tap between two things, a finger off the screen, two on one key or knob, the panel and a finger together; no place under an if of its own" node tests/touch_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ]; then run link "OCT- and OCT+ outside the title (O7), the browser build: the keys' octave in the cave (its quarter of the keys lit, OCT+ or OCT- lit while moved, the ends, kept in the save); the title's language, the settings' OK and the music room's octave as before; UNDERSONG between two linked builds: a \"yay!\" and a \"hey!\" on both screens, Rock bouncing, ten pressed fast, four sent" node tests/oct_test.mjs; fi
    if [ -f build/emu/panel.js ] && node tests/panel_test.mjs --find >/dev/null 2>&1; then run link "the emulator's panel in headless Chrome: BIG SCREEN's knobs (all but MASTER, beside the screen, dragged and wheeled; in an upright phone and a phone on its side still all on the window), stirring the plate with the mouse and with two fingers at once on the panel and the strip, no scrolling; the drawn screen touched in BIG SCREEN and FULL SCREEN (the mouse, two fingers, one slid off, the rings, the controls brought back)" node tests/panel_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ] && node tests/panel_test.mjs --find >/dev/null 2>&1; then run link "the emulator page's first screen in headless Chrome: keyboard, mouse or touch; or the FM-1, whose save, USB or Bluetooth; BACK; greyed with why without Web MIDI and Web Bluetooth; a phone by finger" node tests/choose_page_test.mjs; fi
    if [ -f build/emu/fm-arcave.wasm ] && node tests/panel_test.mjs --find >/dev/null 2>&1; then run link "touch through the real emulator page in headless Chrome: the cave and the well, the settings, the lamp, the dish, CRYSTAL ROAD, NIGHT BLOOM, the music room, THE GEODE, the pool, played with the mouse alone in BIG SCREEN and with a finger in an upright phone's window" node tests/touch_page_test.mjs; fi
    run link "Bluetooth: the BLE-MIDI packets, the rings, and the platform's rules (the record, the one restart, the boot guard)" sh tests/run_bt_tests.sh
    if [ -f build/fm-arcave.fwsc ]; then
        run link "M-UPGRADE entry: the running firmware takes the package" update_entry
        run link "update loader: another app -> this build" update_loader
    fi
}

if [ -n "$CHANGED" ]; then
    t=$( { git diff --name-only HEAD; git ls-files --others --exclude-standard; } 2>/dev/null | sort -u |
         while IFS= read -r f; do touches "$f"; done | tr ' ' '\n' | sort -u | tr '\n' ' ')
    case " $t " in
        *" ALL "*) SEL=; echo "-- changed: a file every part reads, so everything" ;;
        "  ") [ -n "$SEL" ] || { echo "-- changed: nothing the tests cover"; exit 0; } ;;
        *) SEL="$SEL $t"; echo "-- changed: $t" ;;
    esac
fi
if [ -n "$SEL" ]; then
    names=" $AREAS $(PASS=names; tests | tr '\n' ' ') $(PASS=names; WIDEV=160; tests | tr '\n' ' ') "
    for x in $SEL; do case "$names" in *" $x "*) ;; *) echo "no area or test called $x (areas: $AREAS; --list names the tests)"; exit 2 ;; esac; done
fi
if [ -n "$LIST" ]; then PASS=list; tests; WIDEV=160; tests; exit 0; fi

JOBS=${JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}
start=$(date +%s)
rm -rf build/host/jobs; mkdir -p build/host/jobs build/host/bin
export AC_SRC_KEY="$(tests/run_arcave.sh --srckey)"
for b in build/host/bin/*; do          # builds of older sources go
    [ -e "$b" ] || continue
    case "${b##*/}" in "$AC_SRC_KEY"-*) ;; *) rm -rf "build/host/bin/${b##*/}" ;; esac
done
n=0; PASS=build; tests; WIDEV=160; tests; WIDEV=; wait   # each set of settings built once, side by side (the wide ones too)
built=$(date +%s); echo "-- built in $((built - start)) s ($JOBS at once)"
rm -f build/host/jobs/*.done; n=0; PASS=game; tests; wait   # the play-throughs, side by side
played=$(date +%s); echo "-- played in $((played - built)) s"
WIDEV=160; tests; WIDEV=; wait                  # the wide check: the same again at margin 0 and 160 (after: they share logs)
[ "$(date +%s)" -gt "$played" ] && echo "-- wide check in $(( $(date +%s) - played )) s"
if [ ! -f build/emu/fm-arcave.wasm ]; then echo "-- no build/emu: web/emu/build.sh first for the browser tests"
elif [ -n "$(find firmware -type f -newer build/emu/fm-arcave.wasm | head -1)" ]; then
    echo "-- build/emu is older than the firmware: the browser tests try the game as it was (web/emu/build.sh first)"; fi
if [ -f build/fm-arcave.fwsc ]; then
    CC="${CC:-cc} -O1 -Wall -Wno-unused-function"
    export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
    $CC -o "$OUT/ota_test" tests/ota_test.c
else echo "-- no build/fm-arcave.fwsc: ./build.sh first for the update-path tests"; fi
n=1000; PASS=serial; tests                       # the browser tests, one at a time (some run in real time)
ok=$(find "$J" -name '*.ok' | wc -l | tr -d ' '); bad=$(find "$J" -name '*.failed' | wc -l | tr -d ' ')
echo "-- $ok passed, $bad failed in $(( $(date +%s) - start )) s"
[ "$((ok + bad))" -gt 0 ] || { echo "no tests picked"; exit 1; }
[ "$bad" = 0 ] && echo "all passed" || { echo "some tests failed:"; cat "$J"/*.failed | sed 's/^/   /'; exit 1; }
