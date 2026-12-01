#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# docs/SOUND-MIXER.md's pictures: tests/scripts/mixer.txt in English, German and French; the SOUND MIXER as it opens and
# with REC held (CHILD EAR PROTECTION's bar filling), each doubled in size
cd "$(dirname "$0")/../.." || exit 1
for l in 0:en 1:de 3:fr; do
    n=${l#*:}
    TLANG=${l%:*} AS=mixdoc-$n tests/run_arcave.sh mixer 4 > /dev/null 2>&1 || exit 1
    python3 -c "
from PIL import Image
import sys
for t, out in (('5200', 'open'), ('24000', 'rec-held')):
    Image.open('build/host/mixdoc-$n-%s.ppm' % t).resize((480, 480), Image.NEAREST).save('docs/sound-mixer/%s-$n.png' % out)"
done
