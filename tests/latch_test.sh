#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# (2026-12-16) Ben's round after 0.32-notes-2, read from the logs of tests/scripts/latch.txt, rootsbusy.txt, stopquiet.txt, tunnel.txt
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
H=build/host; fail=0
say() { echo "FAIL  latch: $*"; fail=1; }
L=$H/latch.log
FWSTATE=1 LPLOG=1 AS=latch ENGDEF=1 tests/run_arcave.sh latch 4 11 > $L 2>&1 || say "the run"
st() { awk -v t="$1" '/room state/ && $1 <= t {l = $0} END {print l}' $L; }   # what the knobs had set by then
st 8500 | grep -q "ROOTS k12,5,4,4 .* e6,4,4,4 s3" || say "ENV latched: KNOB 1 is not ATTACK"
st 9900 | grep -q "ROOTS k13,5,4,4 " || say "ENV tapped: KNOB 1 is not WIND again"
for m in "button 4 stays held" "let go, tapped" "button 11 stays held" "button 10 stays held" "let go, another button"; do grep -q "latch: $m" $L || say "no '$m'"; done
grep -q "button [25] stays held" $L && say "a button latched that should not (a knob turned, or held 0.8 s only)"
grep -q "12601 ms  SELECT: THE GEODE" $L || say "SEQ latched: SELECT does not go on"
st 13400 | grep -q "THE GEODE k[0-9,]* l0,0,0,0 e4,4,4,4 s[0-9]" || say "the geode"
[ "$(grep -c "SEL held, the scales up" $L)" -ge 2 ] || say "SEL: the scales"
grep -q "the keys are the chosen one's" $L && grep -q "the keys are the slots" $L || say "EDIT in ALL FOUR"
grep -q "LP key 2: ROOTS slot 2" $L || say "the keys are not the slots again"
[ "$(grep -c "LP key" $L)" = 1 ] || say "a key played a slot while the keys were the chosen one's"
MVSTAT=1 ENGDEF=1 tests/run_arcave.sh rootsbusy 4 11 > $H/rootsbusy.log 2>&1 || say "the busy roots' run"
grep "MVSTAT" $H/rootsbusy.log | tail -5 | awk '{split($5, a, "R"); if (a[2] + 0 < 100 || a[2] + 0 > 400 || /R<[GKS]/) bad = 1} END {exit bad}' || { say "ROOTS: too many knocks, or it takes the others' notes"; grep MVSTAT $H/rootsbusy.log; }
for l in 1 2 4; do                               # ROOTS at its busiest, the FM-1's time guards as on one: next to no note of another's faded (one that has the most itself may), none taken for it
    LOADSIM=1 ROOTLAB="$l 12 5 5 0 0" MVSTAT=1 AS=rootlab ENGDEF=1 tests/run_arcave.sh rootlab 4 11 > $H/rootlab.log 2>&1
    grep MVSTAT $H/rootlab.log | tail -4 | awk '/R<[GKS]/ {bad = 1} /faded/ {if ($0 !~ / G[0-2] K[0-2] S[0-2];/) bad = 1} END {exit bad}' || { say "layout $l: the others' notes cut for ROOTS"; grep MVSTAT $H/rootlab.log; }
done
for w in 14 16; do                               # strong wind alone, the beetle asleep: pods knock, 10 to 50 a second
    ROOTLAB="2 $w 3 5 4 0 1" HITLOG=1 AS=rootlab ENGDEF=1 tests/run_arcave.sh rootlab 4 11 > $H/rootlab.log 2>&1
    awk '/room hit: 0/ && $1 > 6000 {n++} END {exit !(n > 200 && n < 1000)}' $H/rootlab.log || say "wind $w: too sparse, or too thick"
done
ENGDEF=1 tests/run_arcave.sh stuckrack 4 11 > $H/stuckrack.log 2>&1   # (2026-12-16) PODS down with a pod on a STICKY cap: its note let go
awk '/rack: pod [0-9] held/ {h[$5] = 1} /rack: pod [0-9] off/ {h[$5] = 0} END {for (p in h) bad += h[p]; exit bad > 0}' $H/stuckrack.log || say "a note of MUSHROOM RACK's stays held"
tests/run_arcave.sh stopquiet 4 11 > $H/stopquiet.log 2>&1
grep -q "ui sound 50 kept quiet" $H/stopquiet.log || say "STOP sounds with UI SOUNDS at 0"
AT=840,96 AS=tunnelmut ENGDEF=1 tests/run_arcave.sh tunnel 4 9 > $H/tunnelmut.log 2>&1
awk '/sound engine MUTABLE/ {m = 1} /through the door/ {exit !m; } ' $H/tunnelmut.log || say "from outside the door the room is not through MUTABLE"
[ $fail = 0 ] && echo "ok    latch: ROOTS, the latch, the scales, the keys, STOP, the sound outside"
exit $fail
