#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# DOUBLE JUMP (docs/DOUBLE-JUMP.md, firmware/src/arcave/ac_dj.h):
#   not unlocked: a second press in the air does nothing (cave, course, music room)
#   unlocked (DJ=1): one second jump a time in the air, back on landing; KNOB 2 in its boost moves the landing, the same
#     turns after the boost do not (the course: not at all; the cave: only its usual air steering)
#   the race back: no second jump (the best times stay fair); the music room's floor: it works
#   three different machines started (SAVEOUT -> SAVEIN between runs): the third unlocks it, the cutscene follows in
#     the cave, plays once, its bit kept; the same machine on another ledge counts once; a title left does not count
#   the cutscene (v2, Ben 2026-12-03): its cue waits for a knob as long as it takes (21 s here); turning charges it to
#     the burst (a steady turn: 3-4 s; a fast spin: no less than 2.8 s); stopped, the charge holds, then eases back a
#     little but not to nothing; after it, he is the player's with his second jump; left before the burst (the save
#     as it was then), it starts again
#   a save from before it with bests on three machines (made from the 0.30 fixture): the cutscene on the next visit
#   Ben's 0.30 save: read, its NIGHT BLOOM best counted toward it, nothing unlocked
#   the second jump's note at the jump notes' level (tests/dj_level.py)
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
say() { echo "dj_test: $1"; exit 1; }
H=build/host; S=$PWD/$H/dj
r() { L=$H/$1.log; shift; "$@" > $L 2>&1 || say "a run did not build or play ($L)"; grep -q '^sound' $L || say "a run did not finish ($L)"; }
landed() { grep 'double jump: landed at x' $L | head -1 | sed 's/.*landed at x //'; }

# not unlocked: nothing, anywhere
r djno_cave env AT=300,380 AS=djno_cave tests/run_arcave.sh djstill 4 9
grep -q 'double jump at' $L && say "not unlocked, a second jump in the cave"
r djno_course env AS=djno_course tests/run_arcave.sh djstill 4 8
grep -q 'course: a jump at x' $L || say "the course run did not jump"
grep -q 'double jump at' $L && say "not unlocked, a second jump on the course"
r djno_room env AS=djno_room tests/run_arcave.sh djroom 4 11
grep -q 'double jump at' $L && say "not unlocked, a second jump in the music room"

# unlocked: the cave
r djc_still env DJ=1 AT=300,380 AS=djc_still tests/run_arcave.sh djstill 4 9
[ "$(grep -c 'double jump at' $L)" = 1 ] || say "unlocked, no second jump in the cave"
x0=$(landed); [ "$x0" = 300 ] || say "with no knob the second jump did not land where it left ($x0)"
r djc_steer env DJ=1 AT=300,380 AS=djc_steer tests/run_arcave.sh djsteer 4 9
x1=$(landed)
r djc_late env DJ=1 AT=300,380 AS=djc_late tests/run_arcave.sh djlate 4 9
x2=$(landed)
echo "dj_test: cave landings: no knob $x0, knob in the boost $x1, the same after it $x2"
[ $((x1 - x0)) -ge 120 ] || say "KNOB 2 in the boost moved the cave landing only $((x1 - x0)) px"
[ $((x2 - x0)) -le 60 ] || say "KNOB 2 after the boost moved the cave landing $((x2 - x0)) px (more than the air's own steering)"
r djc_third env DJ=1 AT=300,380 AS=djc_third tests/run_arcave.sh djthird 4 9
[ "$(grep -c 'double jump at' $L)" = 2 ] || say "not one second jump a time in the air, back on landing ($(grep -c 'double jump at' $L))"
grep -q '^ *48[0-9][0-9] ms  double jump at' $L || say "the second jump did not come back after landing"

# the course
r djk_still env DJ=1 AS=djk_still tests/run_arcave.sh djstill 4 8
x0=$(landed); [ -n "$x0" ] || say "unlocked, no second jump on the course"
r djk_steer env DJ=1 AS=djk_steer tests/run_arcave.sh djsteer 4 8
x1=$(landed)
r djk_late env DJ=1 AS=djk_late tests/run_arcave.sh djlate 4 8
x2=$(landed)
echo "dj_test: course landings: no knob $x0, knob in the boost $x1, the same after it $x2"
[ $((x1 - x0)) -ge 120 ] || say "KNOB 2 in the boost moved the course landing only $((x1 - x0)) px"
[ "$x2" = "$x0" ] || say "KNOB 2 after the boost moved the course landing ($x0 -> $x2)"
r djk_race env DJ=1 AS=djk_race tests/run_arcave.sh djstill 4 6
grep -q 'course: a jump at x [0-9]* (race 1)' $L || say "the race run did not jump"
grep -q 'double jump at' $L && say "a second jump in the race back"

# the music room
r djr env DJ=1 AS=djr tests/run_arcave.sh djroom 4 11
grep -q 'double jump at' $L || say "unlocked, no second jump in the music room"

# the count: three different machines
rm -f "$S-a.bin" "$S-b.bin" "$S-c.bin"
r djm_a env "SAVEOUT=$S-a.bin" AS=djm_a tests/run_arcave.sh djmach 4 3
grep -q 'double jump: machine 0 started (counted)' $L || say "CRYSTAL ROAD's game was not counted"
r djm_same env "SAVEIN=$S-a.bin" MOD=2 MRD=1 AS=djm_same tests/run_arcave.sh djmach 4 4
grep -q 'CRYSTAL ROAD tune' $L || say "CRYSTAL ROAD loaded on the second ledge did not start"
grep -q 'double jump: machine .* started' $L && say "the same machine on another ledge was counted again"
r djm_title env "SAVEIN=$S-a.bin" AS=djm_title tests/run_arcave.sh djtitle 4 4
grep -q 'double jump: machine .* started' $L && say "a machine left at its title was counted"
r djm_b env "SAVEIN=$S-a.bin" "SAVEOUT=$S-b.bin" AS=djm_b tests/run_arcave.sh djmach 4 4
grep -q 'double jump: from the save 1, 0, flags 0' $L || say "the first machine was not kept in the save"
grep -q 'double jump: machine 1 started (counted)' $L || say "JUICE WORKS's game was not counted"
rm -f "$S-c0.bin"
r djm_c0 env "SAVEIN=$S-b.bin" "SAVEOUT=$S-c0.bin" AS=djm_c0 tests/run_arcave.sh djmachlong 4 5
grep -q 'double jump: machine 2 started (the third: unlocked)' $L || say "the third machine did not unlock it"
grep -q 'double jump: the cutscene at' $L || say "no cutscene back in the cave"
grep -q 'double jump: full\|the cutscene over' $L && say "the cutscene went on with no knob turned"
r djm_c1 env "SAVEIN=$S-c0.bin" AS=djm_c1 tests/run_arcave.sh djmach 4 5
grep -q 'double jump: from the save 1, 2, flags 1' $L || say "left before the burst: the save did not keep it unlocked and unseen"
grep -q 'double jump: the cutscene at' $L || say "left before the burst: the cutscene did not start again"
r djm_c env "SAVEIN=$S-b.bin" "SAVEOUT=$S-c.bin" AS=djm_c tests/run_arcave.sh djmachknob 4 5
grep -q 'double jump: from the save 1, 2, flags 0' $L || say "the first two machines were not kept in the save"
grep -q 'double jump: machine 2 started (the third: unlocked)' $L || say "the third machine did not unlock it"
grep -q 'double jump: the cutscene at' $L || say "no cutscene back in the cave"
grep -q 'double jump: full, the burst' $L || say "turning KNOB 2 did not charge it to the burst"
grep -q 'double jump: the cutscene over' $L || say "the cutscene did not end"
grep -A50 'the cutscene over' $L | grep -q 'settings 0 saved' || say "not saved after the cutscene"
r djm_d env "SAVEIN=$S-c.bin" AS=djm_d tests/run_arcave.sh djmachknob 4 5
grep -q 'double jump: from the save 1, 2, flags 3' $L || say "unlocked and seen were not kept"
grep -q 'the cutscene at' $L && say "the cutscene played a second time"
r djm_skip env DJ=2 AT=300,380 AS=djm_skip tests/run_arcave.sh djskip 4 9
grep -q 'double jump: the cutscene skipped' $L || say "PLAY after the first second did not skip the cutscene"
grep -q 'double jump: the cutscene at x 300' $L || say "the cutscene (DJ=2) did not start"

# the cutscene's cue waits for a knob, as long as it takes
r djc_wait env DJ=2 AT=300,380 AS=djc_wait tests/run_arcave.sh djwait 4 9
grep -q 'double jump: the cutscene at x 300' $L || say "the cutscene (DJ=2) did not start"
grep -q 'double jump: full\|the cutscene over\|the cutscene skipped\|double jump at' $L && say "with no knob turned the cutscene went on"
[ "$(grep 'double jump: charge' $L | grep -vc 'charge 0$')" = 0 ] || say "with no knob turned, a charge"
[ "$(grep -c 'double jump: charge 0$' $L)" -ge 80 ] || say "the cue did not wait 20 s"
# turned: the charge, its hold and easing back (djknob: clicks 1.5-3.2 s, none to 5.2 s, then again), the burst, the
# rest; then he jumps, a second jump with it
r djc_knob env DJ=2 AT=300,380 AS=djc_knob tests/run_arcave.sh djknob 4 9
python3 - $L <<'EOF' || say "the charge did not hold and ease back as it should"
import re, sys
q = [(int(m.group(1)), int(m.group(2))) for m in re.finditer(r'^ *(\d+) ms  double jump: charge (-?\d+)$', open(sys.argv[1]).read(), re.M)]
peak = max(v for t, v in q if t < 3800)
held = [v for t, v in q if 3500 <= t <= 3800]
eased = [v for t, v in q if 3800 < t <= 5250]
print("dj_test: charge at the stop %d, held %s, eased to %d (2/3: %d)" % (peak, held, min(eased), peak * 2 // 3))
assert peak > 300 and held and all(v == peak for v in held), "not held"
assert min(eased) < peak - 60, "did not ease back"
assert min(eased) >= peak * 2 // 3 - 1 and min(eased) > 0, "eased back too far"
EOF
grep -q 'double jump: full, the burst' $L || say "turning did not charge it to the burst"
grep -q 'double jump: the cutscene over' $L || say "the cutscene did not end after the burst"
[ "$(grep -A30 'the cutscene over' $L | grep -c 'double jump at')" = 1 ] || say "after the cutscene, no second jump in play"
# how long the charge takes: a steady turn (a click every 140 ms) 3-4 s; spun fast, never under 2.8 s
r djc_steady env DJ=2 AT=300,380 AS=djc_steady tests/run_arcave.sh djsteady 4 9
b=$(grep 'double jump: full, the burst' $L | sed 's/^ *\([0-9]*\) ms.*/\1/'); [ -n "$b" ] || say "a steady turn did not reach the burst"
echo "dj_test: a steady turn from 1000 ms: the burst at $b ms"
[ "$b" -ge 4000 ] && [ "$b" -le 5000 ] || say "a steady turn reached the burst in $((b - 1000)) ms (not 3-4 s)"
r djc_fast env DJ=2 AT=300,380 AS=djc_fast tests/run_arcave.sh djfast 4 9
b=$(grep 'double jump: full, the burst' $L | sed 's/^ *\([0-9]*\) ms.*/\1/'); [ -n "$b" ] || say "spun fast, no burst"
[ "$b" -ge 3300 ] || say "spun fast, the burst after only $((b - 500)) ms"
grep -q 'double jump: the cutscene over' $L || say "spun fast, the cutscene did not end"

# a save from before it, bests on three machines: Ben's 0.30 NIGHT BLOOM save, with CRYSTAL ROAD's and JUICE WORKS's
# bests written in (save_t: 4 bytes of the host's place, then magic, 8 bytes, the take (96), best[3] at 112)
python3 - "$PWD/tests/fixtures/save-0.30-bloom.bin" "$S-three.bin" <<'EOF' || say "could not make the three-bests save"
import sys, struct
b = bytearray(open(sys.argv[1], 'rb').read())
assert struct.unpack_from('<I', b, 4)[0] == 0x41434156 and struct.unpack_from('<I', b, 120)[0] == 204
struct.pack_into('<II', b, 112, 150, 99)
open(sys.argv[2], 'wb').write(b)
EOF
r djold3 env "SAVEIN=$S-three.bin" AT=300,380 AS=djold3 tests/run_arcave.sh djroom 4 9
grep -q 'double jump: from the save 1, 2, flags 1 (3 machines with a best)' $L || say "a save with bests on three machines did not unlock it"
grep -q 'double jump: the cutscene at' $L || say "no cutscene for a save with bests on three machines"
r djold1 env "SAVEIN=$PWD/tests/fixtures/save-0.30-bloom.bin" AS=djold1 tests/run_arcave.sh djtitle 4 4
grep -q 'double jump: from the save 3, 0, flags 0 (1 machines with a best)' $L || say "Ben's 0.30 save: NIGHT BLOOM's best was not counted (or more was)"

# its note at the jump notes' level
for v in 0 100; do
    r djlv_u$v env JNV=$v DJ=1 AT=300,380 AS=djlvu$v tests/run_arcave.sh djstill 4 9
    r djlv_l$v env JNV=$v AT=300,380 AS=djlvl$v tests/run_arcave.sh djstill 4 9
done
python3 tests/dj_level.py $H/djlvu0.wav $H/djlvu100.wav $H/djlvl0.wav $H/djlvl100.wav > $H/dj_level.log 2>&1 || { cat $H/dj_level.log; say "the second jump's note and the jump notes' level"; }
echo "dj_test: passed"
