#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# FM-ARCAVE on this computer (tests/host.c): a script presses keys and turns knobs, out come the screens and the sound.
#   tests/run_arcave.sh NAME [STORY]     runs tests/scripts/NAME.txt -> build/host/NAME-<ms>.ppm, NAME.wav, NAME.png
#   tests/run_arcave.sh NAME STORY SCENE  STORY 0-4: start that far into the story (4: the jukebox mended);
#                                        SCENE 1 the rings, 2 the dish, 3-5 a machine, 6 out of the upper door, 7 the room by the door, 8 the ledge behind the start, 9 the cave at AT=X,Y, 10 UNDERSONG: straight there
#   PYTHON=/path/to/python3              a Python with Pillow, for the contact sheet (build/host/NAME.png)
#   AS=OTHER                             the screens, sound and sheet as build/host/OTHER* (two runs of one script side by side)
#   BUILD_ONLY=1                         only make the build for these settings (nothing if another run is making it)
#   tests/run_arcave.sh --srckey         prints the key of the sources (what the suite hands to each run as AC_SRC_KEY)
#   WIDE=M                               also the wide check (docs/WIDE.md): the same script played again in the wide build
#                                        (-DAC_MX=160) at margin M -> build/host/OTHER-wide*; the middle 240 columns of every
#                                        screen, the whole log (MIDI out, saves with their sums, the game's lines) and the
#                                        sound must be what margin 0 gave (tests/wide_check.py), or the run fails
# Builds are kept in build/host/bin, one per set of settings and sources: a run whose settings and sources were built
# before starts at once, and runs side by side with the same settings wait for one build.
# macOS: Mach-O refuses the ELF section names (".pool"), so they are defined away on the host.
set -e
cd "$(dirname "$0")/.."
hsh() { if command -v shasum >/dev/null 2>&1; then shasum | cut -c1-12; elif command -v sha1sum >/dev/null 2>&1; then sha1sum | cut -c1-12; else cksum | tr ' ' '-'; fi; }
srckey() { { cc --version 2>&1 | head -1; cat tests/run_arcave.sh tests/host.c; find firmware -type f | LC_ALL=C sort | while IFS= read -r f; do printf '%s\n' "$f"; cat "$f"; done; } | hsh; }
[ "$1" = --srckey ] && { srckey; exit 0; }
N="$1"; O="${AS:-$N}"; mkdir -p build/host/bin
D=; [ -n "$2" ] && D="-DAC_TEST_STORY=$2"
[ -n "$3" ] && D="$D -DAC_TEST_SCENE=$3"
[ -n "$CATCH" ] && D="$D -DAC_TEST_CATCH=1"       # CATCH=1: NIGHT BLOOM catches every spore
[ -n "$TSIZE" ] && D="$D -DAC_TEST_TSIZE=$TSIZE"   # TSIZE=0|1|2: the text size (default: medium, 1)
[ -n "$DUO" ] && D="$D -DAC_TEST_DUO=$DUO"       # DUO=0..4: UNDERSONG with a friend who never misses, that many chapters in
[ -n "$NP" ] && D="$D -DAC_TEST_NP=$NP"          # NP=3: with DUO, two such friends (UNDERSONG for three)
[ -n "$GONE" ] && D="$D -DAC_TEST_GONE=$GONE"    # GONE=ms: with DUO, the friends not heard from after that moment (someone gone)
[ -n "$AT" ] && D="$D -DAC_TEST_X=${AT%,*} -DAC_TEST_Y=${AT#*,}"   # AT=X,Y: with SCENE 9, Rock starts in the cave there
[ -n "$TICKETS" ] && D="$D -DAC_TEST_TICKETS=$TICKETS"   # TICKETS=n: that many tickets in the pocket
[ -n "$DONE" ] && D="$D -DAC_TEST_DONE=$DONE"   # DONE=bits: machines a round has been finished on (1 CRYSTAL ROAD, 2 JUICE WORKS, 4 NIGHT BLOOM)
[ -n "$WEAR" ] && D="$D -DAC_TEST_WEAR=$WEAR"   # WEAR=n: everything owned and a set of it on, trail n (1-6)
[ -n "$BT" ] && D="$D -DAC_TEST_BT=1"           # BT=1: a pretend radio, so the settings show BLUETOOTH
[ -n "$BIG" ] && D="$D -DAC_TEST_BIG=1"         # BIG=1: as on the emulator's BIG SCREEN (the text a size smaller)
[ -n "$JUKESONG" ] && D="$D -DAC_TEST_JUKESONG=1"   # JUKESONG=1: with STORY 4, its song kept as YOUR SONG already
[ -n "$INS" ] && D="$D -DAC_TEST_INS=$INS"         # INS=1|2|3|4: THE SPRING as if loaded into that place of the music room
[ -n "$INSID" ] && D="$D -DAC_TEST_INSID=$INSID"   # INSID=23: with INS, THE DRUM MILL there instead of THE SPRING (and its "RH MILL" lines in the log); 24 THE CASCADE (its "DR" lines); 25 MOTH LANTERN ("RH MOTH")
[ -n "$MOD" ] && D="$D -DAC_TEST_MOD=$MOD"         # MOD=1|2|3: GLOW CAPS as if loaded into that ledge's slot of the machine bank (SCENE 3-5: straight up to a ledge)
[ -n "$TLANG" ] && D="$D -DAC_TEST_LANG=$TLANG"   # TLANG=0..6: start in that language (0 English, then Deutsch, Dansk, Français, Español, Türkçe, Nederlands)
[ -n "$FM1LANG" ] && D="$D -DAC_TEST_FM1LANG=1"   # FM1LANG=1: as an FM-1, without the built-in language packs (English, and what is in its place)
[ -n "$PACK" ] && D="$D -DAC_TEST_PACK=$PACK"   # PACK=1..6: with FM1LANG, that language's pack in the place as if sent before
[ -n "$API2" ] && D="$D -DAC_TEST_API2=$API2"   # API2=2|1: with INS, THE SPRING sounds an FM bell with every voice, its header saying MI_API 2 (or 1: a sine)
[ -n "$HELD" ] && D="$D -DAC_TEST_HELD=$HELD"   # HELD=3|2: with INS, THE SPRING sounds a pad on each key, held while the key is (its header saying MI_API 3), or hit (saying 2)
[ -n "$TVER" ] && D="$D -DAC_TEST_VER=$TVER"   # TVER=n: with MOD or INS, the loaded file says version n (0: one from before versions)
[ -n "$MM2" ] && D="$D -DAC_TEST_MM2=$MM2"   # MM2=1: with MOD, the loaded machine is HUM TEST (firmware/machines/test_api2.c), built for MM_API 2; MM2=4: a file saying MM_API 4 (newer than the firmware: refused)
[ -n "$MM3" ] && D="$D -DAC_TEST_MM3=$MM3"   # MM3=1: with MOD, the loaded machine is LESSON TEST (firmware/machines/test_api3.c), MM_API 3: HOME is its own lesson (tests/mm3_test.sh)
[ -n "$TID" ] && D="$D -DAC_TEST_TID=$TID"   # TID=n: with MM3, LESSON TEST is loaded as number n (0 CRYSTAL ROAD, 1 JUICE WORKS, 2 NIGHT BLOOM: what the save keeps for that one is its)
[ -n "$MBL" ] && D="$D -DAC_TEST_MBL=$MBL"   # MBL=1: with MOD, the loaded machine is NIGHT BLOOM itself (firmware/machines/bloom.c, number 2), as the FM-1 gets it
[ -n "$MRD" ] && D="$D -DAC_TEST_MRD=$MRD"   # MRD=1: with MOD, the loaded machine is CRYSTAL ROAD itself (firmware/machines/road.c, number 0), as the FM-1 gets it
[ -n "$MSN" ] && D="$D -DAC_TEST_MSN=$MSN"   # MSN=1: with MOD, the loaded machine is SERPENTINE (firmware/machines/serpentine.c, number 17)
[ -n "$SNPLAY" ] && D="$D -DAC_TEST_SNPLAY=$SNPLAY"   # SNPLAY=1|2|3: SERPENTINE steers itself to each bright note (2: to a power-up first; 3: and presses a pulsing button two beats on)
[ -n "$SNMODE" ] && D="$D -DAC_TEST_SNMODE=$SNMODE"   # SNMODE=0|1|2: SERPENTINE plays in that mode whatever is open
[ -n "$NOSONG" ] && D="$D -DAC_TEST_NOSONG=1"   # NOSONG=1: the firmware does not read MMF_SONG or MMF_CAB and does not know MMW_TEMPO, as 0.31 and before (SERPENTINE must still play)
[ -n "$SNFLAT" ] && D="$D -DSN_SPEEDUP=0"        # SNFLAT=1: SERPENTINE built without its speed-up (SN_SPEEDUP 0): the song keeps its tempo
[ -n "$MSB" ] && D="$D -DAC_TEST_MSB=$MSB"   # MSB=1: with MOD, the loaded machine is SLING BELLS (firmware/machines/slingbells.c, number 18)
[ -n "$SBPLAY" ] && D="$D -DAC_TEST_SBPLAY=$SBPLAY"   # SBPLAY=1|2|3: SLING BELLS plays itself (3: as 1, dragging Rock to its pull click by click and letting go on the beat, for the film; 1: each sling the one of some hundreds tried that wakes the most; 2: a weak sling every time, which wakes nobody)
[ -n "$SBMODE" ] && D="$D -DAC_TEST_SBMODE=$SBMODE"   # SBMODE=0|1|2: SLING BELLS plays in that mode whatever the card says
[ -n "$MJU" ] && D="$D -DAC_TEST_MJU=$MJU"   # MJU=1: with MOD, the loaded machine is JUICE WORKS itself (firmware/machines/juice.c, number 1), as the FM-1 gets it
[ -n "$BUILT" ] && D="$D -DMACH_BUILTIN=$BUILT"   # BUILT=n: the machines this build carries itself, a bit each (1 CRYSTAL ROAD, 2 JUICE WORKS, 4 NIGHT BLOOM); the FM-1: 3 after M2, 1 after M3, 0 after M4, 4 since 0.33.3
[ -n "$NOBUILT" ] && D="$D -DMACH_BUILTIN=0"   # NOBUILT=1: none of the three machines built in, as the FM-1 will be: empty cabinets, the install lock
[ -n "$MODAT" ] && D="$D -DAC_TEST_MODAT=$MODAT"   # MODAT=ms: with MOD, the machine is loaded at that moment, not before the start (as the install page does)
[ -n "$TSCORE" ] && D="$D -DAC_TEST_SCORE=$TSCORE"   # TSCORE=n: a game of JUICE WORKS, NIGHT BLOOM or a loaded machine starts with n points
[ -n "$MZ" ] && D="$D -DAC_TEST_MZ=1"   # MZ=1: the tune touched and watched (tests/mz_test.sh); the run itself reads NUDGE=1..7 (that nudge leaned on at 3 s; 8: all at once; 9: all, again and again for 6 s; 10: all but HUSH so) and TAP=1 (the tap says what the tune does)
# (new switches for JUICE WORKS, NIGHT BLOOM and GLOW CAPS, changed side by side: each under its own line)
# -- JUICE WORKS:
[ -n "$JMODE" ] && D="$D -DAC_TEST_JMODE=$JMODE"   # JMODE=1|2: a game of JUICE WORKS is played in ROCK or CRYSTAL, whatever is open
#
# -- NIGHT BLOOM:
[ -n "$BMODE" ] && D="$D -DAC_TEST_BMODE=$BMODE"   # BMODE=1|2: every game of NIGHT BLOOM is played in ROCK or CRYSTAL (tests/bloom_test.sh)
[ -n "$BDEAF" ] && D="$D -DAC_TEST_BDEAF=1"   # BDEAF=1: NIGHT BLOOM draws as with another player's song on (mz_live() 0): the beat alone
#
# -- GLOW CAPS:
[ -n "$GCMODE" ] && D="$D -DAC_TEST_GCMODE=$GCMODE"   # GCMODE=0|1|2: with MOD, GLOW CAPS plays in that mode whatever its card says (the frame still counts it as PEBBLE)
[ -n "$GCPLAY" ] && D="$D -DAC_TEST_GCPLAY=$GCPLAY"   # GCPLAY=1|2|3: with MOD, GLOW CAPS plays itself (1: every cap held exactly while its light pours; 2: only for the second half of each light; 3: held from its light's start and never let go)
#
[ -n "$SAN" ] && D="$D -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"   # SAN=1: the address and undefined-behaviour checks (tests/adv_test.sh's EFXPAIRS)
[ -n "$JNV" ] && D="$D -DAC_JUMP_VOL=$JNV"   # JNV=n: the jump notes at n % of 0.29's level (the game: 75)
[ -n "$HOLD" ] && D="$D -DAC_TEST_HOLD=$HOLD"   # HOLD=1..8: held notes (3: their movement, 4: the waves with a TONE, 5: the song's SOUNDs, 6: its EFFECTs, 7: step 5's waves, 8: the EFFECT's level) played over the game (tests/hold_test.sh)
[ -n "$PACKFW" ] && D="$D -DAC_TEST_PACKFW=$PACKFW"   # PACKFW=n: with PACK, that pack as made for firmware n (2 GLOW THREAD): another firmware's
[ -n "$RVOICE" ] && D="$D -DAC_TEST_RVOICE=1"   # RVOICE=1: in the music room, every voice of its own instruments one by one (tests/rvoice_test.sh)
[ -n "$DJ" ] && D="$D -DAC_TEST_DJ=$DJ"   # DJ=1: DOUBLE JUMP unlocked and its cutscene seen; DJ=2: unlocked, the cutscene due (tests/dj_test.sh)
[ -n "$PXCOUNT" ] && D="$D -DAC_PXCOUNT=1"   # PXCOUNT=1: count the pixels each frame writes, solid and blended (host only; with PXSWEEP=1 in the lit cave, every view: cave_pxsweep)
[ -n "$NOSONG" ] && D="$D -DAC_TEST_NOSONG=1"   # NOSONG=1: with SCENE 9, no song in the cave (as before the jukebox is mended)
# IDLE=0 (read by the game itself, host only): HATS ON (ac_idle.h) never starts, for tests about something else that sit still in the cave
[ -n "$WINTER" ] && D="$D -DAC_WINTER=$WINTER"   # WINTER=0: the game as main has it (the winter skin compiled out); the default here is 1
[ -n "$LOOK" ] && D="$D -DAC_TEST_LOOK=$LOOK"   # LOOK=0..3: (the winter skin) the look whatever the save says: FROST OPAL, SNOW GLASS, BLACK OPAL, SLOW GLASS
[ -n "$TRACK" ] && D="$D -DAC_TEST_TRACK=$TRACK"   # TRACK=1..5: (the winter skin) the jukebox on that tune from the start
[ -n "$MUT" ] && D="$D -DAC_TEST_MUTABLE=$MUT"   # MUT=1: the music room's SOUND ENGINE on MUTABLE, voice AUTO; MUT=n: MUTABLE VOICE n-1 (firmware/mutable/mv.h MVM_); each note's engine in the log (docs/MUTABLE.md)
[ -z "$MUT$ENGDEF" ] && D="$D -DAC_TEST_ARCAVE=1"   # the room on ARCAVE unless MUT says otherwise (the tests' records are of it); ENGDEF=1: as the game starts, MUTABLE
[ -n "$MVWAVES" ] && D="$D -DAC_TEST_MVWAVES=$MVWAVES"   # MVWAVES=0|1|m+1: each pitched wave held as a room's note through ARCAVE, MUTABLE (AUTO) or MUTABLE VOICE m (tests/mutable_waves.py)
[ -n "$C1STARTS" ] && D="$D -DSY_C1_STARTS=$C1STARTS"   # C1STARTS=n: at most n MUTABLE notes begin in one block (ac_synth.h; 16: none wait)
[ -n "$BUDGET" ] && D="$D -DAC_TEST_BUDGET=1"   # BUDGET=1: every fourth second as if the FM-1 were out of time: the quietest tails fade (ac_synth.h sy_budget)
[ -n "$MVHALF" ] && D="$D -DSY_MV_HALF=$MVHALF"   # MVHALF=0: MUTABLE at the whole rate (the game: HARMONIC, ANALOG, FORMANT, SWARM at 22 kHz, mv.h mv_half)
[ -n "$C2" ] && D="$D -DAC_TEST_C2=1"   # C2=1: the voices in their own waves shared as with the FM-1's second core (ac_synth.h sy_c2_post)
[ -n "$C1LATE" ] && D="$D -DAC_TEST_C1LATE=1"   # C1LATE=1: the MUTABLE notes' job made only when taken back, as the FM-1's second core's (ac_synth.h sy_c1_post): the sound must be the same
[ -n "$MVTIMED" ] && D="$D -DAC_TEST_MVTIMED=1"   # MVTIMED=1: with MVWAVES, notes of 1 s, not held (tests/mutable_waves.py --timed)
[ -n "$MVSHED" ] && D="$D -DAC_TEST_MVSHED=1"   # MVSHED=1: with MUT, every fourth second the FM-1 as if out of time: the MUTABLE engine's guard gives its notes back to their own waves
[ -n "$LPMUT" ] && D="$D -DLCH_MUT=$LPMUT"   # LPMUT=1..10: THE LAUNCHER test with one thing broken on purpose (tests/launcher*_test.sh, tests/rtall_test.sh --mutants)
MVF="-O2 -std=c++11 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffp-contract=off -DTEST -w -Ifirmware/mutable/compat -Ifirmware/mutable/third_party -Ifirmware/mutable"
mkmv() {   # mkmv OBJ: the MUTABLE engine's unit (C++, docs/MUTABLE.md), once for these sources, whatever the settings
until [ -f "$1" ]; do
    if mkdir "$1.lock" 2>/dev/null; then
        c++ $MVF -c firmware/mutable/mv_unity.cpp -o "$1.tmp$$" && mv "$1.tmp$$" "$1"; rmdir "$1.lock"; [ -f "$1" ] || return 1
    else sleep 0.2; fi
done
}
mk() {   # mk BIN DEFINES: the build for those settings, made once (runs side by side with the same settings wait for it)
B="$1"; D="$2"
L="$B.lock"; w=0
until [ -x "$B" ]; do
    if mkdir "$L" 2>/dev/null; then                 # this run makes the build; any other with these settings waits
        trap 'rm -f "$B.tmp$$"; rmdir "$L" 2>/dev/null' EXIT
        mkmv "$K-mv.o" || exit 1
        cc -O2 -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-const-variable -Wno-empty-body -DDINGHY_HOST \
           '-Dsection(x)=' -DAPP_VER='"dev"' $D -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$B.tmp$$" firmware/src/fm_arcave.c "$K-mv.o"
        mv "$B.tmp$$" "$B"; rmdir "$L"; trap - EXIT
    elif [ -n "$BUILD_ONLY" ]; then exit 0           # another run is making it
    else sleep 0.2; w=$((w + 1)); [ "$w" -lt 1500 ] || { rmdir "$L" 2>/dev/null || true; w=0; }   # a build left half-done (5 min): take over
    fi
done
}
K="build/host/bin/${AC_SRC_KEY:-$(srckey)}"
B0="$K-$(printf '%s' "$D" | hsh)"
mk "$B0" "$D" || exit 0
if [ -n "$WIDE" ]; then BW="$K-$(printf '%s' "$D -DAC_MX=160" | hsh)"; mk "$BW" "$D -DAC_MX=160" || exit 0; fi
[ -n "$BUILD_ONLY" ] && exit 0
rm -f build/host/"$O"-[0-9]*.ppm
if [ -z "$WIDE" ]; then
"$B0" "build/host/$O" "tests/scripts/$N.txt" > "build/host/$O.run.out" || true
grep -v 'screen ->' "build/host/$O.run.out" || true
grep -q '^FAIL the picture' "build/host/$O.run.out" && exit 1   # (ac_present's check: a changed pixel not sent to the screen)
rm -f "build/host/$O.run.out"
else
rm -f build/host/"$O"-wide-[0-9]*.ppm
"$B0" "build/host/$O" "tests/scripts/$N.txt" > "build/host/$O.m0.out" || true
WIDE="$WIDE" "$BW" "build/host/$O-wide" "tests/scripts/$N.txt" > "build/host/$O-wide.out" || true
grep -v 'screen ->' "build/host/$O.m0.out" || true
grep -q '^FAIL the picture' "build/host/$O.m0.out" && exit 1
python3 tests/wide_check.py "build/host/$O" "$WIDE" || exit 1
fi
"${PYTHON:-python3}" tools/sheet.py "build/host/$O.png" $(ls build/host/"$O"-[0-9]*.ppm) 2>/dev/null || echo "(no contact sheet: Pillow missing)"
