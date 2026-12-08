/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Transformation blocks: EUC, SCALE, EVERY, DEGRADE/TIME (4 params K1..K4). */
#pragma once
#include "strudel_types.h"
#include "scales.h"

namespace red {

enum EveryAction : int16_t {
    EVERY_REV   = 0,
    EVERY_FAST2 = 1,
    EVERY_FAST3 = 2,
    EVERY_FAST4 = 3,
    EVERY_SLOW  = 4,
    EVERY_OCTP  = 5,
    EVERY_OCTM  = 6,
    EVERY_MUTE  = 7,
    EVERY_PALIN = 8,
    EVERY_ITER  = 9,
    EVERY_COUNT = 10
};

enum JuxAction : int16_t {
    JUX_OCTP  = 0,
    JUX_OCTM  = 1,
    JUX_5TH   = 2,
    JUX_3RD   = 3,
    JUX_7TH   = 4,
    JUX_2OCT  = 5,
    JUX_REV   = 6,
    JUX_FAST2 = 7,
    JUX_FAST3 = 8,
    JUX_SLOW  = 9,
    JUX_COUNT = 10
};

enum ChordVoicing : int16_t {
    CHORD_5TH   = 0,
    CHORD_TRI   = 1,
    CHORD_7TH   = 2,
    CHORD_9TH   = 3,
    CHORD_11TH  = 4,
    CHORD_SUS2  = 5,
    CHORD_SUS4  = 6,
    CHORD_OCT2  = 7,
    CHORD_DROP  = 8,
    CHORD_COUNT = 9
};

enum IterMode : int16_t {
    ITER_SHIFT = 0,
    ITER_PALIN = 1,
    ITER_SHUF  = 2,
    ITER_MIRR  = 3,
    ITER_BACK  = 4,
    ITER_COUNT = 5
};

enum ChunkAction : int16_t {
    CHUNK_REV   = 0,
    CHUNK_OCTP  = 1,
    CHUNK_OCTM  = 2,
    CHUNK_5TH   = 3,
    CHUNK_FAST2 = 4,
    CHUNK_MUTE  = 5,
    CHUNK_ACC   = 6,
    CHUNK_PLY2  = 7,
    CHUNK_COUNT = 8
};

enum FillAction : int16_t {
    FILL_ROLL2  = 0,
    FILL_ROLL4  = 1,
    FILL_SNARE  = 2,
    FILL_OCTP   = 3,
    FILL_REV    = 4,
    FILL_DROP   = 5,
    FILL_RISE   = 6,
    FILL_GLITCH = 7,
    FILL_COUNT  = 8
};

enum ArpBlkMode : int16_t {
    ARPBLK_UP    = 0,
    ARPBLK_DOWN  = 1,
    ARPBLK_UPDN  = 2,
    ARPBLK_CONV  = 3,
    ARPBLK_DIV   = 4,
    ARPBLK_RND   = 5,
    ARPBLK_OCT   = 6,
    ARPBLK_COUNT = 7
};

enum GateDynMode : int16_t {
    GDYN_FLAT  = 0,
    GDYN_CRES  = 1,
    GDYN_DECR  = 2,
    GDYN_DOWN  = 3,
    GDYN_OFFB  = 4,
    GDYN_RND   = 5,
    GDYN_COUNT = 6
};

struct Block {
    uint8_t type;    /* red_block_type_t */
    int16_t p[4];    /* K1..K4 parameters */
};

/* Deterministic xorshift32 PRNG (no stdlib rand, no heap) */
struct Rng {
    uint32_t state;
    explicit Rng(uint32_t seed = 0x52454431u) : state(seed ? seed : 1u) {}
    uint32_t next() {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }
    /* Returns true with probability pct% (0..100) */
    bool chance(int32_t pct) {
        if (pct <= 0) return false;
        if (pct >= 100) return true;
        return (int32_t)(next() % 100u) < pct;
    }
};

void blockInit(Block &b, red_block_type_t type);
void blockClamp(Block &b);
void blockAdjust(Block &b, uint8_t paramIdx, int32_t delta);

/* Euclidean rhythm predicate: true if step `s` in [0..steps-1] is a pulse. */
bool euclidHit(uint32_t step, int32_t pulses, int32_t steps, int32_t rot);

/* UI formatting helpers (pure ASCII, no snprintf) */
const char *blockTypeName(uint8_t type);
const char *blockParamLabel(uint8_t type, uint8_t paramIdx);
void blockFormatParam(const Block &b, uint8_t paramIdx, char *out, uint32_t cap);
void blockFormatTag(const Block &b, char *out, uint32_t cap);

} // namespace red
