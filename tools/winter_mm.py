#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The winter skin's machine files and their catalogue (docs/WINTER.md): tools/mm_build.py as it is, with every
machine and instrument of the catalogue (the skin redraws them all since 2026-12-22) at the version its source says
in this branch: main's version and 100 more. An FM-1 that already holds main's files in its ledges or its music room then takes the
winter ones as an update when the winter firmware is installed. On a firmware without the skin they draw the game as it
always was. When the season is over, the files that follow need versions above these (101 and up), or an FM-1 that holds
the winter ones will not take them.

    tools/winter_mm.py [--browser-only]        (the same arguments as tools/mm_build.py)
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import mm_build  # noqa: E402

for kind in ("MACHINES", "INSTRUMENTS"):
    setattr(mm_build, kind, [(name, mid, title, ver + 100, *more) for name, mid, title, ver, *more in getattr(mm_build, kind)])
if __name__ == "__main__":
    sys.exit(mm_build.main())
