#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# What the music room's pictures send to the screen (2026-12-08, Ben, of ALL FOUR slowing the FM-1 down: "if there are
# cost saving measures"). A pixel sent costs the FM-1 0.8 us, and ALL FOUR sent about 33,000 a picture: every box went
# grey and dim with its loudness, so all of it changed. With the loudness bar at each box's edge in place of that
# (ac_hall.h) and a band's two sides sent apart when its middle is still (ac_present, ac_base.h) it is about 20,000;
# THE GEODE alone about 10,500 (18,500 before). tests/scripts/roomcost.txt walks the room, ALL FOUR and each
# instrument open with ROOMCOST=1; the pixels are counted as they go out, the same on every run.
cd "$(dirname "$0")/.."
ROOMCOST=1 tests/run_arcave.sh roomcost 4 11 > build/host/roomcost.log 2>&1 || { echo "FAIL roomcost: the run"; exit 1; }
awk '/room cost: / { v = $0; sub(/.*room cost: /, "", v); sub(/: .*/, "", v); p = $0; sub(/ pixels sent each.*/, "", p); sub(/.* /, "", p); n[v]++; s[v] += p }
     END {
         a = n["ALL FOUR"] ? s["ALL FOUR"] / n["ALL FOUR"] : 0; g = n["THE GEODE"] ? s["THE GEODE"] / n["THE GEODE"] : 0
         if (n["ALL FOUR"] < 8 || n["THE GEODE"] < 3) { print "FAIL roomcost: too few lines (ALL FOUR " n["ALL FOUR"] + 0 ", THE GEODE " n["THE GEODE"] + 0 ")"; exit 1 }
         if (a > 22000) { printf "FAIL roomcost: ALL FOUR sends %d pixels a picture (to be under 22,000; 33,000 with the boxes going grey, 24,000 with a band sent whole)\n", a; bad = 1 }
         if (g > 13000) { printf "FAIL roomcost: THE GEODE sends %d pixels a picture (to be under 13,000; 18,500 with a band sent whole)\n", g; bad = 1 }
         if (bad) exit 1
         printf "ok roomcost: ALL FOUR sends %d pixels a picture, THE GEODE %d\n", a, g
     }' build/host/roomcost.log
