#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# REDOUTABLE in the browser: the host simulator (host/red_host.c) compiled to
# WebAssembly (Emscripten). Same sources and flags as host/build_host.sh.
#   [RED_VERSION=0.2.0] web/emu/build.sh -> build/emu/{red.wasm,...}
set -e
cd "$(dirname "$0")/../.."
mkdir -p build/gen build/emu build/emu-core
[ -f build/gen/felucca_font.h ] || python3 tools/gen_font.py build/gen/felucca_font.h >/dev/null
INC="-Ifirmware/src -Ifirmware/src/dsp -Ifirmware/src/app -Icore -Ibuild/gen"
CFLAGS="-O3 -ffp-contract=off -std=gnu99 -Wall -Wno-unused-function -Wno-unused-parameter -Wno-unused-variable -DOM_HOST -DRED_WEB"
CXXFLAGS="-O3 -ffp-contract=off -std=c++11 -fno-exceptions -fno-rtti -DOM_HOST -Icore"

emcc $CFLAGS $INC -c web/emu/red_web.c -o build/emu-core/red_web.o
emcc $CFLAGS $INC -c firmware/src/dsp/synth.c -o build/emu-core/synth.o
objs=""
for f in core/engine.cc core/blocks.cc core/pattern_compress.cc core/pattern_tree.cc; do
    o=build/emu-core/$(basename "$f" .cc).o
    em++ $CXXFLAGS -c "$f" -o "$o"
    objs="$objs $o"
done
em++ -O3 --no-entry -sSTANDALONE_WASM -sSTACK_SIZE=1048576 -sINITIAL_MEMORY=33554432 -sFILESYSTEM=0 \
    -o build/emu/red.wasm build/emu-core/red_web.o build/emu-core/synth.o $objs
cp web/emu/index.html web/emu/worklet.js build/emu/ 2>/dev/null || true
echo "emu: build/emu ($(wc -c < build/emu/red.wasm) B wasm)"
