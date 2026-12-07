#!/usr/bin/env bash
set -e
cd "$(dirname "$0")/.."
mkdir -p build/tests

CXX="${CXX:-g++}"
CXXFLAGS="-std=c++11 -O2 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -Icore"

$CXX $CXXFLAGS tests/test_pattern.cc core/pattern_tree.cc core/pattern_compress.cc -o build/tests/test_pattern
./build/tests/test_pattern

if [ -f tests/test_blocks.cc ]; then
    $CXX $CXXFLAGS tests/test_blocks.cc core/pattern_tree.cc core/pattern_compress.cc core/blocks.cc core/engine.cc -o build/tests/test_blocks
    ./build/tests/test_blocks
fi
