#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Stage F1b (Ben 2026-12-03: "old layouts start with their stones STILL"). THE CASCADE version 1 kept RING (a stone's
# quality) at 3 and NOTE at 0 on every stone; version 2 rings a stone with RING above 0. The first time this firmware
# reads a save without mo.rsv[1] bit 7, every CASCADE stone in it gets RING STILL; then the bit is set. Pixel-free:
# the game's own lines (INS=2 INSID=24: the cascade in THE GEODE's place, its "DR" lines).
#   1  a save as version 1 left it (F1BOLD=1: made here, every stone NOTE 0, RING 3, no bit) loads STILL: no ring;
#      the firmware before F1b (F1BSKIP) rings the same save, so the test can fail
#   2  the bit is set after the first read: the save that run kept says so, and still nothing rings
#   3  a version-2 layout with RING set (NOTE 5, RING 7) keeps it across a save and load, and a second save and load
#   4  a CASCADE put by (F1BOLD=2: in is_.other, THE GEODE standing in its place) is made STILL too, and comes back so
#   5  Ben's 0.30 saves load (the four in tests/fixtures), the bit set on the first read
cd "$(dirname "$0")/.." && mkdir -p build/host/f1b || exit 1
say() { echo "FAIL fx_f1b: $1"; exit 1; }
H=build/host/f1b
has() { grep -q "$2" "$H/$1.log" || say "$3"; }
hasnt() { ! grep -q "$2" "$H/$1.log" || say "$3"; }
run() { log=$1; shift; env "$@" > $H/$log.log 2>&1 || say "the run $log failed"; grep -q '^sound' $H/$log.log || say "the run $log did not finish"; }

# 1. a version-1 save loads STILL
run v1 F1BOLD=1 INS=2 INSID=24 SAVEOUT="$PWD/$H/v1.bin" tests/run_arcave.sh f1casc 4 11
run v1b INS=2 INSID=24 SAVEIN="$PWD/$H/v1.bin" SAVEOUT="$PWD/$H/v1b.bin" AS=f1b_v1b tests/run_arcave.sh f1bkeep 4 11
has v1b 'cascade: old stones made STILL, the bit set (places 1, put by 0)' "the version-1 save's CASCADE was not made STILL"
hasnt v1b 'ring stone' "a stone of the version-1 save rang"
run v1m F1BSKIP=1 INS=2 INSID=24 SAVEIN="$PWD/$H/v1.bin" AS=f1b_v1m tests/run_arcave.sh f1bkeep 4 11
has v1m 'ring stone 1  note 0  ring 3' "without F1b the version-1 save did not ring (the test cannot tell)"

# 2. the bit is set after the first read
run v1c INS=2 INSID=24 SAVEIN="$PWD/$H/v1b.bin" AS=f1b_v1c tests/run_arcave.sh f1casc2 4 11
has v1c 'cascade: STILL done before (the save.s bit) (places 0, put by 0)' "the save kept after the first read has no bit"
hasnt v1c 'ring stone' "a stone rang after the first read"

# 3. version 2: RING as the player set it, across two saves
run v2 INS=2 INSID=24 SAVEOUT="$PWD/$H/v2.bin" AS=f1b_v2 tests/run_arcave.sh f1casc 4 11
run v2b INS=2 INSID=24 SAVEIN="$PWD/$H/v2.bin" SAVEOUT="$PWD/$H/v2b.bin" AS=f1b_v2b tests/run_arcave.sh f1bkeep 4 11
has v2b 'cascade: STILL done before' "a save of this firmware had no bit"
has v2b 'ring stone 1  note 5  ring 7' "the first save and load lost stone 1's NOTE 5 and RING 7"
run v2c INS=2 INSID=24 SAVEIN="$PWD/$H/v2b.bin" AS=f1b_v2c tests/run_arcave.sh f1casc2 4 11
has v2c 'ring stone 1  note 5  ring 7' "the second save and load lost stone 1's NOTE 5 and RING 7"

# 4. a CASCADE put by
run pb F1BOLD=2 INS=2 INSID=24 SAVEOUT="$PWD/$H/pb.bin" AS=f1b_pb tests/run_arcave.sh f1casc 4 11
run pbb INS=2 INSID=24 SAVEIN="$PWD/$H/pb.bin" AS=f1b_pbb tests/run_arcave.sh f1casc2 4 11
has pbb 'cascade: old stones made STILL, the bit set (places 0, put by 1)' "the CASCADE put by was not made STILL"
hasnt pbb 'ring stone' "a stone of the CASCADE put by rang when it came back"
run pbm F1BSKIP=1 INS=2 INSID=24 SAVEIN="$PWD/$H/pb.bin" AS=f1b_pbm tests/run_arcave.sh f1casc2 4 11
has pbm 'ring stone 1  note 0  ring 3' "without F1b the CASCADE put by did not come back ringing (the test cannot tell)"

# 5. Ben's 0.30 saves
for f in room-lessons-off bloom juice road; do
    run ben$f SAVEIN="$PWD/tests/fixtures/save-0.30-$f.bin" AS=f1b_ben$f tests/run_arcave.sh f1still 4 11
    has ben$f 'cascade: old stones made STILL, the bit set (places 0, put by 0)' "the 0.30 save $f: the first read did not set the bit"
done
echo "ok   fx_f1b: (1) a version-1 CASCADE in the save loads STILL, nothing rings; (2) the bit is set after the first read; (3) a version-2 RING is kept across two saves; (4) a CASCADE put by comes back STILL; (5) Ben's 0.30 saves load"
