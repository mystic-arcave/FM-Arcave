#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# docs/SONG-REMIX.md's example: tests/scripts/remix.txt played (a take and a part kept at the dish, then 17 passes of
# YOUR SONG on the cave's jukebox); remix.m4a is the sound from the moment it is kept, passes.txt what each pass did.
# macOS (afconvert); elsewhere remix.wav is left instead
cd "$(dirname "$0")/../.." || exit 1
AS=remixdoc tests/run_arcave.sh remix 4 2 > build/host/remixdoc.log 2>&1 || exit 1
python3 - build/host/remixdoc.log build/host/remixdoc.wav docs/song-remix <<'PY'
import re, sys, wave
log, wav, out = sys.argv[1:4]
t = open(log).read()
kept = int(re.search(r'(\d+) ms  dish: the take is 14 notes', t).group(1))
start = int(re.search(r'(\d+) ms  remix: pass 0', t).group(1))
lines = [l.strip() for l in t.splitlines() if 'remix:' in l or 'dish: the take is' in l]
with open(f"{out}/passes.txt", "w") as f:
    f.write("# docs/SONG-REMIX.md: the test song's passes (ms from power-on; the sound file starts at the first, "
            f"{start} ms). Notes are MIDI numbers.\n")
    f.write("\n".join(lines) + "\n")
w = wave.open(wav); r = w.getframerate()
w.setpos(start * r // 1000 - r // 2)
data = w.readframes(w.getnframes())
o = wave.open(f"{out}/remix.wav", "wb"); o.setnchannels(w.getnchannels()); o.setsampwidth(w.getsampwidth()); o.setframerate(r)
o.writeframes(data); o.close()
PY
if command -v afconvert >/dev/null 2>&1; then
    afconvert -f m4af -d aac -b 128000 docs/song-remix/remix.wav docs/song-remix/remix.m4a && rm docs/song-remix/remix.wav
fi
