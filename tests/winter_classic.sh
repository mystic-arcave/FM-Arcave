#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The winter skin (docs/WINTER.md) leaves the game alone, played: the build without the skin (WINTER=0: main's game) and
# the winter one, given the same presses. Wherever no jukebox tune plays, the sound, sample for sample, and every line the
# game prints must be the same: the skin only draws. All of UNDERSONG is among these: it plays between FM-1s, and one with
# this firmware must play with one that has main's. (Where a tune plays, the notes are a carol's: there the lines that are
# not the tune's are compared, and what differs is shown to be looked at.) Until 2026-12-23 it also held BLACK OPAL inside
# the winter firmware to main's pictures; the classic looks are no longer in it.
#   tests/winter_classic.sh [quick]     exit 0 when all is the same; quick: the first four runs only
# A run: "NAME STORY SCENE songs ENV...": songs 1 when a jukebox tune, the title's or the roll's plays in it (mend:
# the mended jukebox plays; juke: a test scene keeps the title's tune under the rings).
set -e
cd "$(dirname "$0")/.."
RUNS='duosong 4 10 0 DUO=4 CATCH=1
duoecho 4 10 0 DUO=2 CATCH=1
duovoicehand 4 10 0 DUO=0
duopot 4 10 0 DUO=0
duolesson 4 10 0 DUO=0
duorallyplace 4 10 0 DUO=3 CATCH=1
duorally 4 10 0 DUO=3
duovoice 4 10 0 DUO=0 CATCH=1
duoemote 4 10 0 DUO=0
trio 4 10 0 NP=3 DUO=0 CATCH=1
duo 4 10 0 DUO=0 CATCH=1
intro - - 1
controls - - 1
lit 4 - 1
mend 3 - 1
juke 3 1 1
dishrec 3 2 0
giftshop 4 - 1 TICKETS=500
idlefilm 4 - 1
djfilm 4 - 1 DJ=2
road 4 3 1 CATCH=1
roaddemo 4 3 1
juicerock 4 4 1
bloom 4 5 1 CATCH=1
helpbloom 4 5 1
slingbells 4 3 1 MOD=1 MSB=1
mmcard 4 9 1 NOBUILT=1 MOD=1 AT=440,242
room 4 11 0
roots 4 11 0
rack 4 11 0
seam 4 11 0
fourway 4 11 0
pool 4 11 0
arrange 4 11 0
spring 4 11 0 INS=2
mill 4 11 0 INS=2 INSID=23
cascade 4 11 0 INS=2 INSID=24
moths 4 11 0 INS=2 INSID=25
glowplay 4 3 1 MOD=1
serpentine 4 3 1 MOD=1 MSN=1
serpcab 4 9 1 MOD=2 MSN=1 AT=440,242'
[ "$1" = quick ] && RUNS=$(printf '%s\n' "$RUNS" | head -4)
bad=0
[ "$1" = --one ] || rm -f build/host/wc_bad   # (a mark a stopped run left behind)
strip() { grep -v '^In file included from\|warning: \|^ *[0-9]* |\|^ *| *^\|warnings* generated\|settings [0-9]* saved\|^sound  ->\|profile: written' "$1" > "$1.s" || true; }
one() {   # one TAG NAME STORY SCENE ENV...: a run kept as build/host/wc_TAG_NAME*
    tag="$1"; n="$2"; st="$3"; sc="$4"; shift 4
    [ "$st" = - ] && st=; [ "$sc" = - ] && sc=
    rm -f build/host/wc_${tag}_${n}-*.ppm
    env "$@" AS="wc_${tag}_${n}" tests/run_arcave.sh "$n" $st $sc > "build/host/wc_${tag}_${n}.log" 2>&1 || { echo "  ??    $n ($tag) did not run"; bad=1; }
    strip "build/host/wc_${tag}_${n}.log"
}
check() {   # check N STORY SCENE SONGS ENV...: the two runs of one line of RUNS, compared
    n="$1"; st="$2"; sc="$3"; songs="$4"; shift 4; envs="$*"
    one base "$n" "$st" "$sc" WINTER=0 $envs
    one frost "$n" "$st" "$sc" $envs
    if [ "$songs" = 0 ]; then
        if cmp -s "build/host/wc_base_${n}.wav" "build/host/wc_frost_${n}.wav" && cmp -s "build/host/wc_base_${n}.log.s" "build/host/wc_frost_${n}.log.s"; then
            echo "  same  $n: in FROST OPAL the sound and the game's lines are main's (only the pictures differ)"
        else echo "  DIFF  $n: in FROST OPAL the sound or the game's lines differ from main's"; echo x >> build/host/wc_bad; fi
    else
        # a tune plays: the lines that are not the tune's must still be the same
        grep -v 'roll music\|roll key\|jukebox: track\|carol \|CRYSTAL ROAD tune\|key [0-9]* plays\|tap\|mz' "build/host/wc_base_${n}.log.s" > "build/host/wc_a_$n.s" || true
        grep -v 'roll music\|roll key\|jukebox: track\|carol \|CRYSTAL ROAD tune\|key [0-9]* plays\|tap\|mz' "build/host/wc_frost_${n}.log.s" > "build/host/wc_b_$n.s" || true
        if cmp -s build/host/wc_a_$n.s build/host/wc_b_$n.s; then echo "  same  $n: in FROST OPAL the game's lines but the tune's are main's"
        else echo "  note  $n: in FROST OPAL $(diff build/host/wc_a_$n.s build/host/wc_b_$n.s | grep -c '^[<>]') of the game's lines differ (a carol has other notes: look at them)"; fi
    fi
}
if [ "$1" = --one ]; then shift; check "$@"; exit 0; fi
printf '%s\n' "$RUNS" | xargs -P "${JOBS:-4}" -L 1 "$0" --one      # (JOBS lines at once, four by default)
if [ -f build/host/wc_bad ]; then rm -f build/host/wc_bad; echo "winter_classic: FAILED"; exit 1; fi
echo "winter_classic: the game under the skin is main's"
