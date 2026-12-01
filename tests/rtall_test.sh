#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# HOW IT WORKS, every topic in every list (each instrument's and THE POOL's, ALL FOUR's order), started with PLAY and
# run step by step to its end, AN AMBER also left midway with HOME: tests/scripts/rtall*.txt (tests/rtall_gen.py), a new
# room and one with an amber kept and a slab playing (LCHOLD=1, an old room's loop in every slot 1), checked by
# tests/rtall_check.py. FRAMEBUDGET (tests/host.c): a game millisecond that takes 3 s, or a crash, stops the run with
# STOPPED, so an endless loop fails instead of hanging the suite. (Ben 2026-12-01: THE POOL's AN AMBER froze the browser.)
#   tests/rtall_test.sh --mutants   LCH_MUT 9 (the caption's lookup as it was: RD[] read past its end in the pool) and
#                                   10 (a step that never ends) must both be caught
cd "$(dirname "$0")/.."
PY="${PYTHON:-python3}"
NAMES="ROOTS|THE GEODE|THE POOL|MUSHROOM RACK|CRYSTAL SEAM"
TOPICS="21 21 15 21 22"
one() {   # one SEL KEPT [mutant]: the run and its check
    n=$(echo "$NAMES" | cut -d'|' -f$(($1 + 1))); t=$(echo $TOPICS | cut -d' ' -f$(($1 + 1)))
    sn=rtall; [ "$2" = 1 ] && sn=rtallk
    o=$sn$1${3:+-m$3}
    if [ "$2" = 1 ]; then FRAMEBUDGET=3000 LCHOLD=1 LPLOG=1 LPMUT=$3 AS=$o tests/run_arcave.sh $sn$1 4 11 > build/host/$o.log 2>&1
    else FRAMEBUDGET=3000 LPMUT=$3 AS=$o tests/run_arcave.sh $sn$1 4 11 > build/host/$o.log 2>&1; fi
    if [ "$2" = 1 ]; then "$PY" tests/rtall_check.py build/host/$o.log "$n" "$t" kept; else "$PY" tests/rtall_check.py build/host/$o.log "$n" "$t"; fi
}
if [ "$1" = --mutants ]; then
    f=0
    for m in 9 10; do
        if one 2 0 $m > build/host/rtall-m$m.check 2>&1; then echo "FAIL rtall: mutant $m passed the check"; f=1
        elif ! grep -q STOPPED build/host/rtall2-m$m.log; then echo "FAIL rtall: mutant $m failed, but not as STOPPED"; f=1
        else echo "ok   rtall mutant $m caught: $(grep -m1 STOPPED build/host/rtall2-m$m.log | sed 's/^ *//')"; fi
    done
    exit $f
fi
BUILD_ONLY=1 tests/run_arcave.sh rtall0 4 11 >/dev/null 2>&1   # (the one build all ten use, made once; then side by side)
for k in 0 1; do for s in 0 1 2 3 4; do ( one $s $k > build/host/rtall-$k$s.check 2>&1; echo $? > build/host/rtall-$k$s.rc ) & done; done
wait
f=0
for k in 0 1; do for s in 0 1 2 3 4; do cat build/host/rtall-$k$s.check; [ "$(cat build/host/rtall-$k$s.rc)" = 0 ] || f=1; done; done
exit $f
