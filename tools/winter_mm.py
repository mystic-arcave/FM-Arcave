#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The winter skin's machine files and their catalogue (docs/WINTER.md): tools/mm_build.py as it is, with the four
machines the skin redraws (CRYSTAL ROAD, JUICE WORKS, NIGHT BLOOM, SLING BELLS: numbers 0 to 2 and 18) at the version their sources say
in this branch: main's version and 100 more. An FM-1 that already holds main's files in its ledges then takes the
winter ones as an update when the winter firmware is installed from the winter test site; main's pages leave them
standing afterwards (on main's firmware they draw the game as it always was), and EMPTY THIS SLOT on the MACHINES page
brings main's own files back.

    tools/winter_mm.py [--browser-only]        (the same arguments as tools/mm_build.py)
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mm_build  # noqa: E402

WINTER = " WINTER SKIN: drawn in snow when FROST OPAL or SNOW GLASS is the look; the game is the same."
mm_build.MACHINES = [(name, mid, title, ver + 100, about + WINTER, *more) if mid in (0, 1, 2, 18) else (name, mid, title, ver, about, *more)
                     for name, mid, title, ver, about, *more in mm_build.MACHINES]
if __name__ == "__main__":
    sys.exit(mm_build.main())
