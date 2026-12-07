/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1 */
#include "blocks.h"

namespace red {

static inline int16_t clamp16(int32_t v, int16_t lo, int16_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return (int16_t)v;
}

void blockInit(Block &b, red_block_type_t type) {
    b.type = (uint8_t)type;
    switch (type) {
    case RED_BLK_EUC:
        b.p[0] = 5;   /* Pulses */
        b.p[1] = 8;   /* Steps */
        b.p[2] = 0;   /* Rotation */
        b.p[3] = 100; /* Probability % */
        break;
    case RED_BLK_SCALE:
        b.p[0] = RED_SCALE_MIN; /* Scale */
        b.p[1] = 0;             /* Root C */
        b.p[2] = 0;             /* Transpose */
        b.p[3] = 0;             /* Octave */
        break;
    case RED_BLK_EVERY:
        b.p[0] = 4;          /* Every N cycles */
        b.p[1] = EVERY_REV;  /* Action */
        b.p[2] = 100;        /* Intensity/Param */
        b.p[3] = 0;          /* Offset */
        break;
    case RED_BLK_DEGRADE:
        b.p[0] = 1;  /* Speed: 0=0.5x, 1=1x, 2=2x */
        b.p[1] = 0;  /* Reverse: 0=OFF, 1=ON */
        b.p[2] = 20; /* Drop prob % */
        b.p[3] = 0;  /* Swing / Humanize % */
        break;
    default:
        b.p[0] = b.p[1] = b.p[2] = b.p[3] = 0;
        break;
    }
}

void blockClamp(Block &b) {
    switch ((red_block_type_t)b.type) {
    case RED_BLK_EUC:
        b.p[1] = clamp16(b.p[1], 1, 16);
        b.p[0] = clamp16(b.p[0], 0, b.p[1]);
        b.p[2] = clamp16(b.p[2], 0, 15);
        b.p[3] = clamp16(b.p[3], 0, 100);
        break;
    case RED_BLK_SCALE:
        b.p[0] = clamp16(b.p[0], 0, (int16_t)(RED_SCALE_COUNT - 1));
        b.p[1] = clamp16(b.p[1], 0, 11);
        b.p[2] = clamp16(b.p[2], -12, 12);
        b.p[3] = clamp16(b.p[3], -2, 2);
        break;
    case RED_BLK_EVERY:
        b.p[0] = clamp16(b.p[0], 1, 8);
        b.p[1] = clamp16(b.p[1], 0, (int16_t)(EVERY_COUNT - 1));
        b.p[2] = clamp16(b.p[2], 0, 100);
        b.p[3] = clamp16(b.p[3], 0, 7);
        break;
    case RED_BLK_DEGRADE:
        b.p[0] = clamp16(b.p[0], 0, 2);
        b.p[1] = clamp16(b.p[1], 0, 1);
        b.p[2] = clamp16(b.p[2], 0, 100);
        b.p[3] = clamp16(b.p[3], 0, 100);
        break;
    default:
        break;
    }
}

void blockAdjust(Block &b, uint8_t paramIdx, int32_t delta) {
    if (paramIdx >= 4u) return;
    int32_t step = 1;
    if ((b.type == RED_BLK_EUC && paramIdx == 3) ||
        (b.type == RED_BLK_EVERY && paramIdx == 2) ||
        (b.type == RED_BLK_DEGRADE && (paramIdx == 2 || paramIdx == 3))) {
        step = 5; /* 5% increments for smooth encoder feel */
    }
    b.p[paramIdx] = (int16_t)(b.p[paramIdx] + delta * step);
    blockClamp(b);
}

bool euclidHit(uint32_t step, int32_t pulses, int32_t steps, int32_t rot) {
    if (steps <= 0 || pulses <= 0) return false;
    if (pulses >= steps) return true;
    uint32_t usteps = (uint32_t)steps;
    uint32_t r = (uint32_t)((rot % steps + steps) % steps);
    uint32_t s = (step + usteps - r) % usteps;
    /* Classic Bresenham / Bjorklund Euclidean rhythm: pulse on beat 0 */
    return ((s * (uint32_t)pulses) % usteps) < (uint32_t)pulses;
}

/* ---- Pure ASCII formatters ---- */

static char *putStr(char *p, char *end, const char *s) {
    while (*s && p < end) *p++ = *s++;
    return p;
}

static char *putInt(char *p, char *end, int32_t v) {
    char tmp[12];
    int n = 0;
    if (v < 0) {
        if (p < end) *p++ = '-';
        v = -v;
    }
    if (v == 0) {
        if (p < end) *p++ = '0';
        return p;
    }
    while (v > 0 && n < 11) {
        tmp[n++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (n > 0 && p < end) *p++ = tmp[--n];
    return p;
}

const char *blockTypeName(uint8_t type) {
    static const char *const N[RED_BLK_COUNT] = {"OFF", "EUC", "SCALE", "EVERY", "DEGRD"};
    return (type < RED_BLK_COUNT) ? N[type] : "OFF";
}

const char *blockParamLabel(uint8_t type, uint8_t paramIdx) {
    if (paramIdx >= 4u) return "";
    static const char *const L[RED_BLK_COUNT][4] = {
        {"---", "---", "---", "---"},
        {"PULS", "STEP", "ROT",  "PROB"},
        {"SCL",  "ROOT", "TRNS", "OCT"},
        {"CYC",  "ACT",  "AMT",  "OFFS"},
        {"SPD",  "REV",  "DROP", "SWNG"},
    };
    return (type < RED_BLK_COUNT) ? L[type][paramIdx] : "---";
}

void blockFormatParam(const Block &b, uint8_t paramIdx, char *out, uint32_t cap) {
    if (!out || cap == 0 || paramIdx >= 4u) return;
    char *p = out, *end = out + cap - 1;
    int16_t v = b.p[paramIdx];
    switch ((red_block_type_t)b.type) {
    case RED_BLK_EUC:
        p = putInt(p, end, v);
        if (paramIdx == 3) p = putStr(p, end, "%");
        break;
    case RED_BLK_SCALE:
        if (paramIdx == 0) {
            p = putStr(p, end, RED_SCALES[v % RED_SCALE_COUNT].name);
        } else if (paramIdx == 1) {
            p = putStr(p, end, RED_NOTE_NAMES[v % 12]);
        } else {
            if (v > 0) p = putStr(p, end, "+");
            p = putInt(p, end, v);
        }
        break;
    case RED_BLK_EVERY:
        if (paramIdx == 1) {
            static const char *const A[EVERY_COUNT] = {"REV", "FST2", "OCT+", "MUTE"};
            p = putStr(p, end, A[v % EVERY_COUNT]);
        } else if (paramIdx == 2) {
            p = putInt(p, end, v);
            p = putStr(p, end, "%");
        } else {
            p = putInt(p, end, v);
        }
        break;
    case RED_BLK_DEGRADE:
        if (paramIdx == 0) {
            static const char *const S[3] = {"0.5x", "1x", "2x"};
            p = putStr(p, end, S[v % 3]);
        } else if (paramIdx == 1) {
            p = putStr(p, end, v ? "ON" : "OFF");
        } else {
            p = putInt(p, end, v);
            p = putStr(p, end, "%");
        }
        break;
    default:
        p = putStr(p, end, "-");
        break;
    }
    *p = '\0';
}

void blockFormatTag(const Block &b, char *out, uint32_t cap) {
    if (!out || cap == 0) return;
    char *p = out, *end = out + cap - 1;
    switch ((red_block_type_t)b.type) {
    case RED_BLK_EUC:
        p = putStr(p, end, "EUC ");
        p = putInt(p, end, b.p[0]);
        p = putStr(p, end, "/");
        p = putInt(p, end, b.p[1]);
        break;
    case RED_BLK_SCALE:
        p = putStr(p, end, RED_NOTE_NAMES[b.p[1] % 12]);
        p = putStr(p, end, " ");
        p = putStr(p, end, RED_SCALES[b.p[0] % RED_SCALE_COUNT].name);
        break;
    case RED_BLK_EVERY: {
        static const char *const A[EVERY_COUNT] = {"REV", "F2", "OCT+", "MUTE"};
        p = putStr(p, end, "EV");
        p = putInt(p, end, b.p[0]);
        p = putStr(p, end, " ");
        p = putStr(p, end, A[b.p[1] % EVERY_COUNT]);
        break;
    }
    case RED_BLK_DEGRADE:
        if (b.p[1]) p = putStr(p, end, "REV ");
        if (b.p[0] == 0) p = putStr(p, end, "0.5x");
        else if (b.p[0] == 2) p = putStr(p, end, "2x");
        else {
            p = putStr(p, end, "DEG ");
            p = putInt(p, end, b.p[2]);
            p = putStr(p, end, "%");
        }
        break;
    default:
        break;
    }
    *p = '\0';
}

} // namespace red
