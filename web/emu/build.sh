#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The browser emulator: firmware/src/arcave through web/emu/web_host.c -> build/emu (fm-arcave.wasm and the page).
# -DAC_MX=160: the wide picture BIG SCREEN shows (docs/WIDE.md); the FM-1 build has none.
# EMU_DEFS: more -D for both (EMU_DEFS=-DFMV_RING=1: THE RING in place of THE WAVES, ac_fmv.h)
#   web/emu/build.sh [VERSION]        needs emcc (Emscripten) on the PATH, or EMCC=/path/to/emcc
set -e
cd "$(dirname "$0")/../.."
V="${1:-dev}"
mkdir -p build/emu
python3 tools/gen_tables.py >/dev/null
python3 tools/gen_course.py >/dev/null
python3 tools/gen_lang.py >/dev/null           # (the language packs: built into the browser game, firmware/gen/arcave_lang.h)
# the MUTABLE engine (docs/MUTABLE.md): Mutable Instruments' DSP, a C++ unit of its own, linked into each build
MV=build/emu-mv.o; mkdir -p build
"$(printf '%s' "${EMCC:-emcc}" | sed 's/emcc$/em++/')" -O2 -std=c++11 -fno-exceptions -fno-rtti -fno-threadsafe-statics -ffp-contract=off -DTEST -w \
    -Ifirmware/mutable/compat -Ifirmware/mutable/third_party -Ifirmware/mutable -c firmware/mutable/mv_unity.cpp -o "$MV"
"${EMCC:-emcc}" -O2 -std=gnu99 -w "-DAPP_VER=\"$V\"" -DAC_MX=160 $EMU_DEFS '-Dsection(x)=' -Ifirmware/gen -Ifirmware/src/arcave --no-entry \
    -sSTANDALONE_WASM -sSTACK_SIZE=262144 -sINITIAL_MEMORY=4194304 -sFILESYSTEM=0 -o build/emu/fm-arcave.wasm web/emu/web_host.c "$MV"
# the same with every note playing itself, for tests/duo_test.mjs only (never published)
mkdir -p build/emu-catch
"${EMCC:-emcc}" -O2 -std=gnu99 -w "-DAPP_VER=\"$V\"" -DAC_MX=160 -DAC_TEST_CATCH=1 $EMU_DEFS '-Dsection(x)=' -Ifirmware/gen -Ifirmware/src/arcave --no-entry \
    -sSTANDALONE_WASM -sSTACK_SIZE=262144 -sINITIAL_MEMORY=4194304 -sFILESYSTEM=0 -o build/emu-catch/fm-arcave.wasm web/emu/web_host.c "$MV"
sed -e "s/@VERSION@/$V/g" web/emu/index.html > build/emu/index.html
cp web/emu/*.js web/link/ble.js build/emu/          # (every module of the page: panel.js, hud*.js, worklet.js ...)
if [ -d web/emu/app ]; then rm -rf build/emu/app; cp -R web/emu/app build/emu/app; fi   # (the app shell: manifest, icons)
echo "emu: build/emu ($(wc -c < build/emu/fm-arcave.wasm | tr -d ' ') B wasm, $V)"
