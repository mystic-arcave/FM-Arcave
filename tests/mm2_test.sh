#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# MM_API 2 (firmware/src/arcave/mm.h, docs/MACHINE-MUSIC.md), with HUM TEST (firmware/machines/test_api2.c), a machine
# built for it, as if loaded into the first ledge's slot:
#   held notes: a key held is a note held and let go with the key; whatever the machine still holds is let go by the
#   firmware when the game is held (REC's question), when it is over and when the machine is left, and after each of
#   those no voice of the synth is left held; a handle that died that way lets nothing go later (the machine's top key
#   keeps its dead handle and lets it go while another key's note is in its place)
#   the modes: MMF_MODES puts the three modes on its cards; a PEBBLE game worth five tickets opens ROCK and CRYSTAL;
#   c->mode reaches the machine (a key is worth 2 in ROCK); a best for each mode
#   the nudges and the tap reach it (KNOB 1 leans on the bass: the level rises)
#   a file that says MM_API 3 (newer than this firmware) is refused: the firmware's own machine stands on the ledge
#   GLOW CAPS (version 3, for MM_API 2 as well) holds its notes and has its modes; nothing is left held when its game
#   is over (its own test: tests/glow_test.sh)
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
L=build/host/mm2.log
MOD=1 MM2=1 TSCORE=8 MZ=1 tests/run_arcave.sh mm2 4 3 > $L 2>&1 || exit 1
grep -q '^sound' $L || { echo "mm2: no sound"; exit 1; }
say() { echo "mm2_test: $1"; exit 1; }
[ "$(grep -c 'machine: note [0-9]* held (handle' $L)" = 6 ] || say "six notes should have been held"
[ "$(grep -c 'machine: handle [0-9]* let go' $L)" = 1 ] || say "one note should have been let go by the machine itself"
grep -q 'machine: 1 held note let go by the firmware (the game is held)' $L || say "REC's question did not let the held note go"
grep -q 'machine: 2 held notes let go by the firmware (the game is over)' $L || say "the game's end did not let both held notes go"
[ "$(grep -c 'held notes* let go by the firmware (the game is held)' $L)" = 3 ] || say "each REC should have let the held note go"
# a handle the firmware has let go is dead: the machine letting it go later lets nothing go (the top key's, with
# another key's note in its place by then), and no handle is ever let go twice
awk '/machine: note [0-9]+ held \(handle/ { h = $8; sub(",", "", h); alive[h] = 1 }
     /let go by the firmware/ { for (k in alive) delete alive[k] }
     /machine: handle [0-9]+ let go/ { if (!alive[$5]) bad = 1; delete alive[$5] }
     END { exit bad }' $L || say "a dead handle let a note go"
# after every forced let-go the synth holds nothing (the very next count of held voices is 0), and at the end
awk '/let go by the firmware/ { want = 1; next } /synth: [0-9]+ voices held/ { last = $4; if (want) { if ($4 != 0) bad = 1; want = 0 } } END { exit !(last == 0 && !bad && !want) }' $L || say "a voice was left held after the firmware let go"
grep -q 'machine 3: game over in PEBBLE with 12, bests 12 0 0, ROCK and CRYSTAL open' $L || say "12 points in PEBBLE (a ticket for every 2: five tickets) did not open ROCK and CRYSTAL"
grep -q 'machine 3: game over in ROCK with 10, bests 12 10 0$' $L || say "a key in ROCK was not 2 points (c->mode), or ROCK's best was not kept beside PEBBLE's"
grep -q 'machine 3: mode ROCK (open)' $L || say "KNOB 1 did not choose ROCK"
grep -q 'nudge 1 up (level 128)' $L || say "the machine's nudge did not reach the tune"
grep -q 'nudge 1 back to nothing' $L || say "the nudge did not fall back"
# a file for a newer MM_API: refused, CRYSTAL ROAD stands on the first ledge as ever
MOD=1 MM2=3 AS=mm2newer tests/run_arcave.sh machver 4 3 > build/host/mm2newer.log 2>&1 || exit 1
grep -q 'chart tune 1 PEBBLE' build/host/mm2newer.log || say "a machine for a newer MM_API was not refused"
grep -q 'machine: note' build/host/mm2newer.log && say "a machine for a newer MM_API ran"
# GLOW CAPS version 3, the catalogue's machine, built for MM_API 2: it holds notes (the open voice and the hum), the
# firmware lets go what it holds at REC's question, and its game is one with modes
MOD=1 AS=mm2caps tests/run_arcave.sh glowcaps 4 3 > build/host/mm2caps.log 2>&1 || exit 1
grep -q 'tickets: [0-9]* paid out' build/host/mm2caps.log || say "GLOW CAPS did not play"
grep -q 'machine: note [0-9]* held (handle [0-9]*, wave 17)' build/host/mm2caps.log || say "GLOW CAPS held no note"
grep -q 'held note let go by the firmware (the game is held)' build/host/mm2caps.log || say "REC's question did not let GLOW CAPS' note go"
grep -q 'machine 3: game over in PEBBLE' build/host/mm2caps.log || say "GLOW CAPS has no modes"
echo "mm2_test: passed"
