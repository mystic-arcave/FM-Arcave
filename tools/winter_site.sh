#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The whole site with the winter skin in it (docs/WINTER.md), as GitHub builds it, for a look on this computer: the FM-1
# package, the machines' and instruments' files with their catalogue (tools/winter_mm.py), the browser game, and the
# site's pages round them (tools/make_site.py).
#   tools/winter_site.sh [OUT]        OUT defaults to build/site-winter; then: python3 -m http.server 8886 -d OUT
# Needs what build.sh and web/emu/build.sh need (the FM-1 toolchain with Docker, emcc on the PATH or EMCC=...).
set -e
cd "$(dirname "$0")/.."
V="${VER:-0.34}"
OUT="${1:-build/site-winter}"
PY="${PYTHON:-python3}"
./build.sh --release "$V"
"$PY" tools/winter_mm.py
web/emu/build.sh "$V"
"$PY" tools/make_site.py "$V" "build/fm-arcave-$V.fwsc" "$OUT"
echo "winter site: $OUT"
