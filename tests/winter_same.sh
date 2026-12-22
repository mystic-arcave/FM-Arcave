#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The winter skin changes nothing of the game as main has it (docs/WINTER.md): with -DAC_WINTER=0 every C source of this
# branch must come out of the preprocessor exactly as the base's does (the tag winter-base-0333: 0.33.3),
# for the game on this computer (tests/host.c), the browser's (web/emu/web_host.c, the wide picture), the FM-1's own
# (fm_arcave.c with none of the host's switches) and each loadable machine and instrument compiled on its own. The same
# text after the preprocessor is the same program, whatever the compiler. Files that are not C (pages, tools, tests) are
# held to "unchanged" by name, but for the lists below (tools/build.py: its threshold, checked by --device).
#   tests/winter_same.sh            prints what differs; exit 0 when nothing does
#   tests/winter_same.sh --device   also builds the FM-1 image with -DAC_WINTER=0 (Docker) and compares it with the base
#                                   image kept in build/winter-base/fm-arcave.bin, byte for byte
set -e
cd "$(dirname "$0")/.."
BASE=winter-base-0333
T="${TMPDIR:-/tmp}/winter_same.$$"; mkdir -p "$T/base"; trap 'rm -rf "$T"' EXIT
git archive "$BASE" firmware tests/host.c web/emu | tar -x -C "$T/base"
mkdir -p "$T/base/firmware/gen"; cp firmware/gen/* "$T/base/firmware/gen/" 2>/dev/null || true
bad=0
pp() {   # pp NAME FILE DEFINES...: the file through the preprocessor here and in the base, compared
    name="$1"; f="$2"; shift 2
    cc -E -P -w "$@" -DAC_WINTER=0 -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -Ifirmware/src/arcave "$f" 2>"$T/here.err" | grep -v '^[[:space:]]*$' > "$T/here.i" || true
    ( cd "$T/base" && cc -E -P -w "$@" -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -Ifirmware/src/arcave "$f" 2>"$T/base.err" | grep -v '^[[:space:]]*$' > "$T/base.i" ) || true
    if [ ! -s "$T/here.i" ] || [ ! -s "$T/base.i" ]; then echo "  ??    $name: did not preprocess ($(head -1 "$T/here.err"))"; bad=1
    elif cmp -s "$T/here.i" "$T/base.i"; then echo "  same  $name ($(wc -l < "$T/here.i" | tr -d ' ') lines)"
    else echo "  DIFF  $name:"; diff "$T/base.i" "$T/here.i" | head -12; bad=1; fi
}
pp "the game on this computer" firmware/src/fm_arcave.c -DDINGHY_HOST '-Dsection(x)=' '-DAPP_VER="dev"'
pp "the same, the wide picture" firmware/src/fm_arcave.c -DDINGHY_HOST '-Dsection(x)=' '-DAPP_VER="dev"' -DAC_MX=160
pp "the browser's game" web/emu/web_host.c '-Dsection(x)=' '-DAPP_VER="dev"' -DAC_MX=160
pp "the FM-1's game (no host switches)" firmware/src/arcave/arcave.c '-Dsection(x)=' '-DAPP_VER="0.0"' -DMM_XIP=1
for f in firmware/machines/*.c firmware/instruments/*.c; do
    [ -f "$T/base/$f" ] || { echo "  new   $f (not in the base)"; continue; }
    pp "$f on its own" "$f" -DMM_MODULE=1 -ffreestanding
done
# everything that is not the firmware's C: unchanged, but for what the skin may add or must touch
git diff --name-only "$BASE" -- . ':!firmware/src/arcave' ':!firmware/machines' ':!firmware/instruments' ':!docs' ':!tests' ':!README.md' ':!tools/winter_*' ':!web/emu/build_winter.sh' ':!tools/build.py' ':!web/site' ':!web/emu/app' ':!web/emu/index.html' ':!web/install/index.html' ':!web/link/index.html' ':!web/link/online/index.html' ':!.github' ':!fmhub.json' ':!CHANGELOG.md' ':!.claude' > "$T/other" || true
if [ -s "$T/other" ]; then echo "  DIFF  other files changed against $BASE:"; sed 's/^/          /' "$T/other"; bad=1; else echo "  same  everything outside firmware/src/arcave, firmware/machines, firmware/instruments, web/site, .github, docs, tests"; fi
if [ "$1" = --device ]; then
    [ -f build/winter-base/fm-arcave.bin ] || { echo "  ??    no build/winter-base/fm-arcave.bin (build the base once: git worktree at $BASE, ./build.sh --name cmp: the name is in the image)"; exit 1; }
    DINGHY_DEFS=-DAC_WINTER=0 ./build.sh --name cmp > "$T/dev.log" 2>&1 || { tail -5 "$T/dev.log"; exit 1; }
    if cmp -s build/fm-arcave.bin build/winter-base/fm-arcave.bin; then echo "  same  the FM-1 image with -DAC_WINTER=0 ($(wc -c < build/fm-arcave.bin | tr -d ' ') B)"
    else echo "  DIFF  the FM-1 image with -DAC_WINTER=0 is not the base's"; bad=1; fi
fi
[ "$bad" = 0 ] && echo "winter_same: the game as main has it is untouched" || { echo "winter_same: FAILED"; exit 1; }
