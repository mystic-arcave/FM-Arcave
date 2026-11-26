#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The language packs' sources (docs/LANGUAGES.md): tools/gen_lang.py --check (the texts' numbers kept, every .po file's
# marks, letters and widths, the browser's built-in copy and the card's QR code up to date) and --selftest (a pack
# read back as the firmware reads it: older, newer, a newer format, damaged, cut).
set -e
cd "$(dirname "$0")/.."
python3 tools/gen_lang.py --check
python3 tools/gen_lang.py --selftest
