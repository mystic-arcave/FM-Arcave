#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The cave's ledges spread (Ben, 2026-12-03; docs/reports/cave-ledges-REPORT.md): every way up still works with single
# jumps, as the cave's own physics decide (the host's log says where each time in the air ends: "cave: Rock lands on").
#   the climb (ledgeclimb): ground, the cap by ledge 1, ledge 1, a big hop onto ledge 2, off its end onto the cap for
#     ledge 3, ledge 3, a big hop onto the high right ledge, the tunnel, PLAY: the music room; in that order, never down
#   the right booster (ledgeboost): thrown up the wall onto the high right ledge
#   no shortcuts (ledgeshort): the biggest single hop from the ground under ledge 2, or from ledge 1 under ledge 3, falls
#     back where it started
#   the chimes (ledgechime0-3): a pass each from the high left ledge by its cap; the four ring all five, as before
# (the ring: ringjump, the left booster: boost, the gift shop: giftshop, the tunnel: tunnel, each its own test)
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
O=build/host
env AT=500,380 tests/run_arcave.sh ledgeclimb 4 9 > $O/ledgeclimb.log 2>&1 &
env AT=600,380 tests/run_arcave.sh ledgeboost 4 9 > $O/ledgeboost.log 2>&1 &
env AT=440,380 AS=ledgeshort2 tests/run_arcave.sh ledgeshort 4 9 > $O/ledgeshort2.log 2>&1 &
env AT=700,314 AS=ledgeshort3 tests/run_arcave.sh ledgeshort 4 9 > $O/ledgeshort3.log 2>&1 &
wait
for c in 0 1 2 3; do env AT=40,181 tests/run_arcave.sh ledgechime$c 4 9 > $O/ledgechime$c.log 2>&1 & done
wait
bad=0
no() { echo "ledges_test: $*"; bad=1; }
for n in ledgeclimb ledgeboost ledgeshort2 ledgeshort3 ledgechime0 ledgechime1 ledgechime2 ledgechime3; do grep -q '^sound' $O/$n.log || no "$n did not run ($O/$n.log)"; done
ends() { grep -oE 'cave: Rock (lands|bounces) on [a-z0-9 ]+ at x' "$1" | sed -E 's/cave: Rock (lands|bounces) on //; s/ at x$//' | grep -v '^the ground$' | tr '\n' ',' ; }
want="the cap by ledge 1,ledge 1,ledge 2,the cap for ledge 3,ledge 3,the high right ledge,"
[ "$(ends $O/ledgeclimb.log)" = "$want" ] || no "the climb did not go ground, cap, 1, 2, cap, 3, high right ledge (it went: $(ends $O/ledgeclimb.log))"
[ "$(grep -c 'cave: Rock lands on the ground' $O/ledgeclimb.log)" -le 1 ] || no "the climb fell to the ground on the way"
grep -q 'cave: through the door into the music room' $O/ledgeclimb.log || no "the climb did not end in the music room"
grep -q 'cave: the right booster throws Rock up' $O/ledgeboost.log || no "the right booster did not throw"
[ "$(ends $O/ledgeboost.log)" = "the high right ledge," ] || no "the right booster did not land Rock on the high right ledge ($(ends $O/ledgeboost.log))"
hop() { sed -n '/cave: Rock hops big/,$p' "$1" > "$1.hop"; ends "$1.hop"; }   # (where the big hop ended)
grep -q 'cave: Rock hops big' $O/ledgeshort2.log && [ "$(hop $O/ledgeshort2.log)" = "" ] || no "a big hop from the ground under ledge 2 reached something ($(hop $O/ledgeshort2.log))"
grep -q 'cave: Rock hops big' $O/ledgeshort3.log && [ "$(hop $O/ledgeshort3.log)" = "ledge 1," ] || no "a big hop from ledge 1 under ledge 3 did not come back down on ledge 1 ($(hop $O/ledgeshort3.log))"
for k in 0 1 2 3 4; do cat $O/ledgechime[0-3].log | grep -q "cave: chime $k rung" || no "chime $k was not rung"; done
[ $bad = 0 ] && echo "ledges_test: the climb in order with single jumps to the music room, the right booster, no shortcuts, all five chimes"
exit $bad
