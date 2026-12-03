#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# REC on an instrument's own screen (Ben 2026-12-03): tests/scripts/recslab.txt. Four REC taps keep slabs into THE GEODE's
# slots 1, 2, 3, 4 in that order; the fifth keeps nothing and says no slot is free; REC held + key 2 keeps over slot 2,
# and the key plays no note (without REC held the same key is heard at 15001 ms: RV live 1 kind 0 deg 1)
cd "$(dirname "$0")/.."
LPLOG=1 tests/run_arcave.sh recslab 4 11 > build/host/recslab.log 2>&1 || { echo "FAIL recslab: the run"; exit 1; }
got=$(grep -E "ALL FOUR: PLAY held|LP kept|LP no free|LP full" build/host/recslab.log | sed -E 's/^ *[0-9]+ ms  //; s/ at tick.*//')
want="ALL FOUR: PLAY held, THE GEODE full screen
LP kept THE GEODE slot 1
LP kept THE GEODE slot 2
LP kept THE GEODE slot 3
LP kept THE GEODE slot 4
LP no free slab: THE GEODE
LP kept THE GEODE slot 2"
note=$(awk '$1 >= 14990 && $1 <= 15100 && /RV live 1 kind 0 deg 1 /' build/host/recslab.log)
[ -z "$note" ] || { echo "FAIL recslab: key 2 played a note while REC was held: $note"; exit 1; }
if [ "$got" = "$want" ]; then echo "ok   recslab: REC taps fill slots 1-4, then no free slab, REC held + key 2 keeps over slot 2"
else printf 'FAIL recslab: got\n%s\nwanted\n%s\n' "$got" "$want"; exit 1; fi
