#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# HATS ON, the Arcave's idle (0.32, firmware/src/arcave/ac_idle.h; Ben: "only after 20 seconds of no input, and only in
# the Arcave"):
#   left alone in the cave (a song on): nothing at 19 s, the Hat looks at 20 s, flies, sits, keeps time
#   three visits, each ended by another kind of input, the press still doing what it does: a key (Rock hops), a knob
#     (ALGORITHM: the jukebox's next tune), a button (EDIT: the upgrades open); the three ways: SWAY, HOP, TIP
#   no song (the jukebox not mended): the slow sway
#   never in the music room, a machine, the settings, the upgrades, a box (the Hat talking), the well's bucket,
#     DOUBLE JUMP's scene (its cue waiting for a knob), whatever 26 s of nothing
#   up on a ledge far from his post: his flight starts at the screen's edge, short
#   the seats (IDLE_SEATS): on every hat with every face the shop sells, his brim on the top of what Rock wears
#   (a finger on the drawn screen: tests/idle_touch_test.mjs, the browser build)
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
say() { echo "idle_test: $1"; exit 1; }
H=build/host
r() { L=$H/$1.log; shift; "$@" > $L 2>&1 || say "a run did not build or play ($L)"; grep -q '^sound' $L || say "a run did not finish ($L)"; }
at() { grep "idle: $1" $L | head -1 | awk '{print $1}'; }   # when a line first came, ms

# left alone: 20 s to the ms, not before
r idlestill env AT=300,380 AS=idlestill IDLE_SEATS="$PWD/$H/idle-seats.ppm" tests/run_arcave.sh idlestill 4 9
t=$(at 'the Hat looks'); [ -n "$t" ] || say "left alone 28 s, no Hat"
[ "$t" -ge 20000 ] && [ "$t" -le 20060 ] || say "the Hat looked at $t ms, not at 20 s"
awk '/idle: the Hat looks/ {l = 1} l && /idle: the Hat flies to Rock/ {f = 1} f && /idle: hats on/ {ok = 1} END {exit !ok}' $L || say "he did not look, fly and sit, in that order"
grep -q 'idle: keeping time: SWAY' $L || say "the first visit did not SWAY to the song"
grep -q 'idle: woken' $L && say "woken with nothing pressed"
# the seats: bare-headed 7 px down over his dome; on every hat (the tallest face with it) 3 px into its top
n=0; for h in 0 1 2 3 4 5 6 7 8 9 10; do
    d=$(grep "idle seat: hat $h:" $L | sed 's/.*: \(-*[0-9]*\) px into it/\1/')
    [ -n "$d" ] || say "no seat measured for hat $h"
    if [ $h = 0 ]; then [ "$d" -ge 5 ] && [ "$d" -le 8 ] || say "bare-headed, his brim is $d px into Rock's dome"
    else [ "$d" -ge 1 ] && [ "$d" -le 4 ] || say "on hat $h his brim is $d px into it (not sitting on it)"; fi
    n=$((n + 1))
done

# three visits, three kinds of input, three ways of keeping time; the press acts the moment he is woken
r idlewake env AT=300,380 AS=idlewake tests/run_arcave.sh idlewake 4 9
[ "$(grep -c 'idle: woken\|idle: the Hat is home at once' $L)" = 3 ] || say "not woken three times ($(grep -c 'idle: woken' $L))"
[ "$(grep 'idle: keeping time' $L | sed 's/.*keeping time: //' | tr '\n' ,)" = "SWAY,HOP,TIP," ] || say "the visits did not keep time SWAY, HOP, TIP ($(grep 'idle: keeping time' $L | tr '\n' ,))"
grep -q 'idle: HOP, he lands' $L || say "HOP: no landing on a beat"
grep -q 'idle: TIP, a note off his curl' $L || say "TIP: no note off his curl on the bar"
w1=$(grep 'idle: woken' $L | sed -n 1p | awk '{print $1}'); w2=$(grep 'idle: woken' $L | sed -n 2p | awk '{print $1}'); w3=$(grep 'idle: woken\|idle: the Hat is home at once' $L | sed -n 3p | awk '{print $1}')
[ "$w1" -ge 25000 ] && [ "$w1" -le 25050 ] || say "the key at 25 s did not wake him then ($w1)"
awk -v w="$w1" '$1 >= w && $1 <= w + 50 && /cave: Rock hops/ {ok = 1} END {exit !ok}' $L || say "the key that woke him did not make Rock hop"
[ "$w2" -ge 49500 ] && [ "$w2" -le 49550 ] || say "the knob at 49.5 s did not wake him then ($w2)"
awk -v w="$w2" '$1 >= w && $1 <= w + 50 && /jukebox: track/ {ok = 1} END {exit !ok}' $L || say "the knob (ALGORITHM) that woke him did not turn the jukebox"
[ "$w3" -ge 75000 ] && [ "$w3" -le 75050 ] || say "the button at 75 s did not wake him then ($w3)"
awk -v w="$w3" '$1 >= w && $1 <= w + 50 && /EDIT: UPGRADES open/ {ok = 1} END {exit !ok}' $L || say "EDIT, which woke him, did not open the upgrades"
awk -v w="$w3" '$1 >= w && /idle: the Hat is home/ {ok = 1} END {exit !ok}' $L || say "under the upgrades he did not go home"
t=$(awk '/idle: the Hat looks/ {n++; if (n == 2) print $1}' $L)
[ "$t" -ge 45060 ] && [ "$t" -le 45160 ] || say "after the key let go at 25.1 s, he came again at $t ms, not 20 s later"

# no song: the slow sway
r idlenosong env AT=300,380 NOSONG=1 AS=idlenosong tests/run_arcave.sh idlestill 2 9
grep -q 'idle: keeping time: the slow sway (no song)' $L || say "with no song he did not sway slowly"

# never anywhere else, nor while something is up
r idleroom env AS=idleroom tests/run_arcave.sh idlesit 4 11
grep -q 'idle:' $L && say "the Hat came in the music room"
r idlemach env AS=idlemach tests/run_arcave.sh idlesit 4 3
grep -q 'idle:' $L && say "the Hat came in a machine"
r idlemenu env AT=300,380 AS=idlemenu tests/run_arcave.sh idlemenu 4 9
grep -q 'GLO let go: the settings' $L || say "the settings did not open"
grep -q 'idle:' $L && say "the Hat came under the settings"
r idleshop env AT=300,380 AS=idleshop tests/run_arcave.sh idleshop 4 9
grep -q 'EDIT: UPGRADES open' $L || say "the upgrades did not open"
grep -q 'idle:' $L && say "the Hat came under the upgrades"
r idlebox env AT=392,390 AS=idlebox tests/run_arcave.sh idlebox 4 9
grep -q "the Hat's line" $L || say "the Hat did not talk"
grep -q 'idle:' $L && say "the Hat came while his box was up"
r idlewell env AT=246,380 AS=idlewell tests/run_arcave.sh idlebox 4 9
grep -q 'idle:' $L && say "the Hat came while Rock sat in the well's bucket"
r idledj env AT=300,380 DJ=2 AS=idledj tests/run_arcave.sh idlesit 4 9
grep -q 'double jump: the cutscene at x' $L || say "DOUBLE JUMP's scene did not start"
grep -q 'idle:' $L && say "the Hat came during DOUBLE JUMP's scene"

# up on ledge 1, far from his post: his flight starts at the screen's edge and is short
r idleledge env AT=750,314 AS=idleledge tests/run_arcave.sh idlestill 4 9
l=$(grep 'idle: the Hat flies to Rock' $L | head -1)
[ -n "$l" ] || say "no flight to Rock on the ledge"
echo "$l" | awk '{x = $11; y = $13 + 0; sx0 = $17; sx1 = $19; sy0 = $21; sy1 = $23 + 0; d = $24 + 0;
                  if (x < sx0 - 28 || x > sx1 + 28 || y < sy0 - 28 || y > sy1 + 28 || d > 1600) exit 1}' || say "on the ledge his flight did not start at the screen's edge, short ($l)"
grep -q 'idle: hats on' $L || say "he did not sit on Rock on the ledge"
echo "idle_test: all pass"
