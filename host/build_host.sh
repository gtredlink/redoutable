#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# REDOUTABLE on this machine: the whole app (UI, engine, synth) against a
# simulated FM-1. Same sources as the firmware; only the device HAL differs.
set -e
cd "$(dirname "$0")/.."
CC="${CC:-cc}"
CXX="${CXX:-c++}"
mkdir -p build/gen build/host
[ -f build/gen/felucca_font.h ] || python3 tools/gen_font.py build/gen/felucca_font.h >/dev/null
INC="-Ifirmware/src -Ifirmware/src/dsp -Ifirmware/src/app -Icore -Ibuild/gen"
CFLAGS="-O2 -ffp-contract=off -std=gnu99 -Wall -Wno-unused-function -Wno-unused-parameter -Wno-unused-variable -DOM_HOST"
CXXFLAGS="-O2 -ffp-contract=off -std=c++11 -fno-exceptions -fno-rtti -DOM_HOST -Icore"

$CC $CFLAGS $INC -c host/red_host.c -o build/host/red_host.o
$CC $CFLAGS $INC -c firmware/src/dsp/synth.c -o build/host/synth.o
objs=""
for f in core/engine.cc core/blocks.cc core/pattern_compress.cc core/pattern_tree.cc; do
    o=build/host/$(basename "$f" .cc).o
    $CXX $CXXFLAGS -c "$f" -o "$o"
    objs="$objs $o"
done
$CXX -o build/host/red_host build/host/red_host.o build/host/synth.o $objs -lm
echo "host: build/host/red_host"
