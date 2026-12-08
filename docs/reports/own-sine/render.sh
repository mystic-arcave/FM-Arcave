#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The performances of docs/reports/own-sine/REPORT.md, played by the game on this computer (tests/host.c, built as
# tests/run_arcave.sh builds it) from one source tree:
#   sh docs/reports/own-sine/render.sh SRCROOT OUTDIR [NAME ...]
# SRCROOT holds firmware/ and tests/ (the repository, or an older commit's copy made by git archive); each performance
# gives OUTDIR/NAME.wav and a frame every 100 ms (OUTDIR/NAME-<ms>.ppm).
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"
SRC="$1"; OUT="$2"; shift 2
mkdir -p "$OUT"
perf() {   # perf NAME SCRIPT "DEFINES" [ENV=VALUE]
    n="$1"; s="$2"; d="$3"; e="$4"
    if [ $# -gt 0 ] && [ -n "$ONLY" ]; then case " $ONLY " in *" $n "*) ;; *) return 0 ;; esac; fi
    b="$OUT/host-$(printf '%s' "$d" | shasum | cut -c1-10)"
    if [ ! -x "$b" ]; then
        ( cd "$SRC" && cc -O2 -w -DDINGHY_HOST '-Dsection(x)=' -DAPP_VER='"dev"' $d \
            -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$b" firmware/src/fm_arcave.c ) || { echo "FAIL build $n"; exit 1; }
    fi
    rm -f "$OUT/$n"-[0-9]*.ppm
    ( cd "$SRC" && env $e "$b" "$OUT/$n" "$s" 10 > "$OUT/$n.out" ) || { echo "FAIL run $n"; exit 1; }
    grep -q '^sound' "$OUT/$n.out" || { echo "FAIL no sound $n"; exit 1; }
    echo "$n done"
}
ONLY="$*"
perf roll      tests/scripts/rollmusic.txt ""
perf jukebox   "$HERE/jukebox.txt" "-DAC_TEST_STORY=4 -DAC_TEST_SCENE=9 -DAC_TEST_X=522 -DAC_TEST_Y=380 -DAC_TEST_JUKESONG=1"
perf geode     tests/scripts/room.txt  "-DAC_TEST_STORY=4 -DAC_TEST_SCENE=11"
perf roots     tests/scripts/roots.txt "-DAC_TEST_STORY=4 -DAC_TEST_SCENE=11"
perf rack      tests/scripts/rack.txt  "-DAC_TEST_STORY=4 -DAC_TEST_SCENE=11"
perf seam      tests/scripts/seam.txt  "-DAC_TEST_STORY=4 -DAC_TEST_SCENE=11"
perf allfour   tests/scripts/fourway.txt "-DAC_TEST_STORY=4 -DAC_TEST_SCENE=11"
perf bloom     tests/scripts/bloom.txt "-DAC_TEST_STORY=4 -DAC_TEST_SCENE=5"
perf waves     tests/scripts/waves.txt "" HOLD=4
