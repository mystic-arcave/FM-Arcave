#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The pictures in docs/wide (docs/WIDE.md): the opening played by docs/wide/roll.txt in the wide build (tests/host.c,
# -DAC_MX=160) at margin 0 (what an FM-1 shows), 93 (16:9) and 160 (21:9), and a sheet of each; the same at 21:9 in
# the look SLOW GLASS (roll_glass.txt). Then the places you walk through (docs/wide/places.txt: the cave, the gift
# shop, the tunnel, the music room's hall and its instruments), each from a test's script at its moment; and the
# machines (docs/wide/machines.txt: CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM, their cards and lessons, GLOW CAPS loaded,
# and GLOW CAPS as built before MM_REV 2, with plain sides), the same way; and UNDERSONG (docs/wide/undersong.txt: the
# waiting screen, the list, each game, its opening and POTION CHOIR's lesson, the finale), the same way; and the menus,
# lists, pages and lessons (docs/wide/o19.txt: the jukebox, the controls lesson, the profile's pages, the settings, FX,
# the music room's lessons and topics, someone gone), the same way. Last, sheet-all-16x9.png: every screen at 16:9
# (docs/wide/all.py), one sheet to read through.
#   sh docs/wide/make.sh              from the repo root; needs a Python with Pillow ($PYTHON, or python3)
set -e
cd "$(dirname "$0")/../.."
O=build/wide-docs; mkdir -p "$O"
cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_MX=160 -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
   -o "$O/arcave" firmware/src/fm_arcave.c
for m in 0 93 160; do
    rm -f "$O"/m$m-[0-9]*.ppm
    WIDE=$m "$O/arcave" "$O/m$m" docs/wide/roll.txt > "$O/m$m.log"
done
rm -f "$O"/g160-[0-9]*.ppm                      # (and at 21:9 in the other look, SLOW GLASS: docs/wide/roll_glass.txt)
WIDE=160 "$O/arcave" "$O/g160" docs/wide/roll_glass.txt > "$O/g160.log"
"${PYTHON:-python3}" docs/wide/sheet.py "$O" docs/wide

# the places (docs/wide/places.txt): a build for each line's settings, its script played at the three margins
grep -v '^#' docs/wide/places.txt | { while read -r name script story scene at tix ms rest; do
    [ -n "$name" ] || continue
    D="-DAC_TEST_STORY=$story"
    [ "$scene" != - ] && D="$D -DAC_TEST_SCENE=$scene"
    [ "$at" != - ] && D="$D -DAC_TEST_X=${at%,*} -DAC_TEST_Y=${at#*,}"
    [ "$tix" != - ] && D="$D -DAC_TEST_TICKETS=$tix"
    ( cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_MX=160 $D -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
         -o "$O/p-$name" firmware/src/fm_arcave.c
      for m in 0 93 160; do
          rm -f "$O/p-$name-m$m"-[0-9]*.ppm
          WIDE=$m "$O/p-$name" "$O/p-$name-m$m" "tests/scripts/$script.txt" > "$O/p-$name-m$m.log"
      done ) &
done; wait; }
"${PYTHON:-python3}" docs/wide/places.py "$O" docs/wide

# the machines (docs/wide/machines.txt): the same, with the test settings each line names (CATCH, MOD, TVER)
grep -v '^#' docs/wide/machines.txt | { while read -r name script story scene defs ms rest; do
    [ -n "$name" ] || continue
    D="-DAC_TEST_STORY=$story -DAC_TEST_SCENE=$scene"
    for kv in $(echo "$defs" | tr ',' ' '); do
        case "${kv%=*}" in
            CATCH) D="$D -DAC_TEST_CATCH=${kv#*=}" ;;
            MOD) D="$D -DAC_TEST_MOD=${kv#*=}" ;;
            TVER) D="$D -DAC_TEST_VER=${kv#*=}" ;;
        esac
    done
    ( cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_MX=160 $D -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
         -o "$O/p-$name" firmware/src/fm_arcave.c
      for m in 0 93 160; do
          rm -f "$O/p-$name-m$m"-[0-9]*.ppm
          WIDE=$m "$O/p-$name" "$O/p-$name-m$m" "tests/scripts/$script.txt" > "$O/p-$name-m$m.log"
      done ) &
done; wait; }
"${PYTHON:-python3}" docs/wide/places.py "$O" docs/wide machines.txt

# UNDERSONG (docs/wide/undersong.txt): the same, with the test settings each line names (DUO, CATCH, NP, AT)
grep -v '^#' docs/wide/undersong.txt | { while read -r name script story scene defs ms rest; do
    [ -n "$name" ] || continue
    D="-DAC_TEST_STORY=$story -DAC_TEST_SCENE=$scene"
    for kv in $(echo "$defs" | tr ',' ' '); do
        v=${kv#*=}
        case "${kv%%=*}" in
            DUO) D="$D -DAC_TEST_DUO=$v" ;;
            CATCH) D="$D -DAC_TEST_CATCH=$v" ;;
            NP) D="$D -DAC_TEST_NP=$v" ;;
            AT) D="$D -DAC_TEST_X=${v%:*} -DAC_TEST_Y=${v#*:}" ;;
        esac
    done
    ( cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_MX=160 $D -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
         -o "$O/p-$name" firmware/src/fm_arcave.c
      for m in 0 93 160; do
          rm -f "$O/p-$name-m$m"-[0-9]*.ppm
          WIDE=$m "$O/p-$name" "$O/p-$name-m$m" "tests/scripts/$script.txt" > "$O/p-$name-m$m.log"
      done ) &
done; wait; }
"${PYTHON:-python3}" docs/wide/places.py "$O" docs/wide undersong.txt

# O19 (docs/wide/o19.txt): the same, STORY and SCENE may be - , with the settings each line names
grep -v '^#' docs/wide/o19.txt | { while read -r name script story scene defs ms rest; do
    [ -n "$name" ] || continue
    D=
    [ "$story" != - ] && D="$D -DAC_TEST_STORY=$story"
    [ "$scene" != - ] && D="$D -DAC_TEST_SCENE=$scene"
    for kv in $(echo "$defs" | tr ',' ' '); do
        v=${kv#*=}
        case "${kv%%=*}" in
            DUO) D="$D -DAC_TEST_DUO=$v" ;;
            CATCH) D="$D -DAC_TEST_CATCH=$v" ;;
            GONE) D="$D -DAC_TEST_GONE=$v" ;;
            JUKESONG) D="$D -DAC_TEST_JUKESONG=$v" ;;
            FM1LANG) D="$D -DAC_TEST_FM1LANG=$v" ;;
            INS) D="$D -DAC_TEST_INS=$v" ;;
        esac
    done
    ( cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' -DAC_MX=160 $D -Ifirmware/hal -Ifirmware/src -Ifirmware/gen \
         -o "$O/p-$name" firmware/src/fm_arcave.c
      for m in 0 93 160; do
          rm -f "$O/p-$name-m$m"-[0-9]*.ppm
          WIDE=$m "$O/p-$name" "$O/p-$name-m$m" "tests/scripts/$script.txt" > "$O/p-$name-m$m.log"
      done ) &
done; wait; }
"${PYTHON:-python3}" docs/wide/places.py "$O" docs/wide o19.txt
"${PYTHON:-python3}" docs/wide/all.py docs/wide
