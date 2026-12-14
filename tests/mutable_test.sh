#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# THE MUTABLE ENGINE (docs/MUTABLE.md): the music room's instruments through Mutable Instruments' engines, beside
# FM-ARCAVE's own sound.
#   1. every pitched wave, held and struck, at A3, A5 and A1, through ARCAVE, AUTO and each engine
#      (tests/mutable_waves.py): as loud as ARCAVE's, HARMONIC, ANALOG and FM at the note's own pitch
#   2. every voice of the room's four instruments through AUTO and each engine chosen for all four (tests/mutable_level.py): as loud
#      as ARCAVE's, nothing clipped, no offset
#   3. the guard: the FM-1 out of time every fourth second (MVSHED=1), the Mutable notes go back to their own waves one
#      a block, and the room sounds on as loud as ARCAVE's, every second of it
#   4. the settings: SOUND ENGINE to MUTABLE, MUTABLE VOICE to CHOOSE, ROOTS to FORMANT and THE GEODE to SWARM, as the
#      synth hears it
cd "$(dirname "$0")/.." && mkdir -p build/host || exit 1
H=build/host
fail=0
say() { echo "FAIL  mutable: $*"; fail=1; }

# 1. the waves: a quiet run (no notes) to take the game's own sound away, then ARCAVE and every engine
# (0 ARCAVE, 1 AUTO, then each MUTABLE VOICE: 2 HARMONIC .. 8 BREATH; nine runs at a time)
V="0 1 2 3 4 5 6 7 8"
(AS=mt_q tests/run_arcave.sh mvwaves > $H/mt_q.out 2>&1) &
wait
for k in h t; do
    echo $V | tr ' ' '\n' | xargs -P 9 -I N sh -c "MVTIMED=$( [ $k = t ] && echo 1 ) MVWAVES=N AS=mt_${k}N tests/run_arcave.sh mvwaves > $H/mt_${k}N.out 2>&1"
    python3 tests/mutable_waves.py $H/mt_q $(for n in $V; do echo $H/mt_$k$n; done) || say "the waves $( [ $k = h ] && echo held || echo struck )"
done

# 2. the room's own voices
M="1 2 3 4 5 6 7 8"   # (MUT=n: 1 AUTO, else CHOOSE with every instrument on engine n - 1)
(RVOICE=1 AS=mt_rv0 tests/run_arcave.sh rvoices 4 11 > $H/mt_rv0.out 2>&1) &
echo $M | tr ' ' '\n' | xargs -P 8 -I N sh -c "MUT=N RVOICE=1 AS=mt_rvN tests/run_arcave.sh rvoices 4 11 > $H/mt_rvN.out 2>&1"
wait
for n in $M; do
    python3 tests/mutable_level.py $H/mt_rv0 $H/mt_rv$n > $H/mt_rv$n.lvl || { cat $H/mt_rv$n.lvl; say "the voices, MUT=$n"; }
    grep -q "sound engine MUTABLE" $H/mt_rv$n.out || say "MUT=$n: the room never on MUTABLE"
done
tail -1 $H/mt_rv1.lvl

# 3. the guard
(AS=mt_arc tests/run_arcave.sh room 4 11 > $H/mt_arc.out 2>&1) &
(MUT=1 MVSHED=1 AS=mt_shed tests/run_arcave.sh room 4 11 > $H/mt_shed.out 2>&1) &
wait
shed=$(grep -c "mutable: out of time, slot" $H/mt_shed.out)
late=$(awk '/mutable: out of time/ {t = $1} /  mutable [A-Z]+, slot/ && t && $1 > t + 1000 {n++} END {print n + 0}' $H/mt_shed.out)
[ "$shed" -ge 10 ] || say "the guard gave back $shed notes (10 or more wanted)"
[ "$late" -ge 10 ] || say "after the guard, only $late notes went through MUTABLE again"
python3 - $H/mt_arc $H/mt_shed <<'EOF' || say "the room under the guard"
import sys, wave, struct, math
def secs(b):
    w = wave.open(b + ".wav", "rb"); r = w.getframerate(); d = w.readframes(w.getnframes())
    a = struct.unpack("<%dh" % (len(d) // 2), d)
    return max(abs(x) for x in a), [math.sqrt(sum(x * x for x in a[i:i + 2 * r]) / (2 * r)) for i in range(0, len(a) - 2 * r, 2 * r)]
pa, A = secs(sys.argv[1]); pm, M = secs(sys.argv[2])
bad = [(i, 20 * math.log10(max(m, 1) / a)) for i, (a, m) in enumerate(zip(A, M)) if a > 100 and abs(20 * math.log10(max(m, 1) / a)) > 6]
print("ok    mutable guard: %d seconds, peak %d (ARCAVE %d), %d seconds further than 6 dB from ARCAVE" % (len(M), pm, pa, len(bad)))
for i, d in bad[:5]:
    print("      second %d: %+.1f dB" % (i, d))
sys.exit(1 if bad or pm >= 32767 else 0)
EOF
echo "ok    mutable guard: $shed notes given back, $late through MUTABLE after"

# 3b. the second core (2026-12-14): the room with the voices shared as on an FM-1 (C2=1), its work made at once and
#     made as late as it may be (C1LATE=1): the same sound to the bit
MUT=1 C2=1 AS=mt_c2 tests/run_arcave.sh room 4 11 > $H/mt_c2.out 2>&1 || say "the shared run"
MUT=1 C2=1 C1LATE=1 AS=mt_c2L tests/run_arcave.sh room 4 11 > $H/mt_c2L.out 2>&1 || say "the shared run, made late"
cmp -s $H/mt_c2.wav $H/mt_c2L.wav && echo "ok    mutable second core: the shared voices and the engine's notes the same made late" || say "the second core's work made late does not sound the same"

# 4. the settings
AS=mt_set tests/run_arcave.sh mutsettings 4 11 > $H/mt_set.out 2>&1 || say "the settings run"
for v in "MUTABLE, voice AUTO" "MUTABLE, voice CHOOSE ANALOG FORMANT HARMONIC ANALOG" "MUTABLE, voice CHOOSE FORMANT FORMANT HARMONIC ANALOG" \
         "MUTABLE, voice CHOOSE FORMANT SWARM HARMONIC ANALOG"; do
    grep -q "sound engine $v, 16 slots" $H/mt_set.out || say "the settings: no \"sound engine $v\" with 16 slots"
done

[ $fail = 0 ] && echo "ok    mutable: the waves, the room's voices, the guard and the settings"
exit $fail
