#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The winter skin's test site (docs/WINTER.md), for this computer only: the FM-1 package as 0.33.3-winter, the
# machines' and instruments' winter files with their catalogue (tools/winter_mm.py), the browser game, and the site's pages round them
# (tools/make_site.py). It is never published: the winter skin stays out of main and is never pushed.
#   tools/winter_site.sh [OUT]        OUT defaults to build/site-winter; then: python3 -m http.server 8886 -d OUT
# Needs what build.sh and web/emu/build.sh need (the FM-1 toolchain with Docker, emcc on the PATH or EMCC=...).
set -e
cd "$(dirname "$0")/.."
V=0.33.3-winter
OUT="${1:-build/site-winter}"
PY="${PYTHON:-python3}"
./build.sh --release "$V"
"$PY" tools/winter_mm.py
web/emu/build.sh "$V"
"$PY" tools/make_site.py "$V" "build/fm-arcave-$V.fwsc" "$OUT"
echo "winter site: $OUT (serve it on this computer only)"
