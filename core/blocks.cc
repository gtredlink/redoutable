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
        b.p[0] = 5;   /* Pulses 0..32 */
        b.p[1] = 8;   /* Steps 1..32 */
        b.p[2] = 0;   /* Rotation 0..31 */
        b.p[3] = 100; /* Probability % */
        break;
    case RED_BLK_SCALE:
        b.p[0] = RED_SCALE_MIN; /* Scale */
        b.p[1] = 0;             /* Root C */
        b.p[2] = 0;             /* Transpose -24..+24 */
        b.p[3] = 0;             /* Octave -3..+3 */
        break;
    case RED_BLK_EVERY:
        b.p[0] = 4;          /* Every 1..16 cycles */
        b.p[1] = EVERY_REV;  /* 10 Actions */
        b.p[2] = 100;        /* Intensity/Param */
        b.p[3] = 0;          /* Offset 0..15 */
        break;
    case RED_BLK_DEGRADE:
        b.p[0] = 4;  /* Speed idx 0..10: 0.25x..8x (4 = 1x!) */
        b.p[1] = 0;  /* Reverse: 0=OFF, 1=ON */
        b.p[2] = 20; /* Drop prob % */
        b.p[3] = 0;  /* Swing % */
        break;
    case RED_BLK_JUX:
        b.p[0] = JUX_5TH; /* 10 Parallel actions */
        b.p[1] = 75;      /* Ghost velocity 10..100% */
        b.p[2] = 0;       /* 9 Canon offsets 0..1/2 */
        b.p[3] = 100;     /* Prob % */
        break;
    case RED_BLK_PLY:
        b.p[0] = 1;   /* 8 Repeats: 2x,3x,4x,5x,6x,8x,12x,16x (1 = 3x) */
        b.p[1] = 25;  /* Velocity decay 0..95% */
        b.p[2] = 0;   /* Pitch ramp -7..+7 deg */
        b.p[3] = 100; /* Chance 5..100% */
        break;
    case RED_BLK_CHORD:
        b.p[0] = CHORD_TRI; /* 9 Voicings */
        b.p[1] = 0;         /* Inversion 0..3 */
        b.p[2] = 0;         /* 7 Strum speeds OFF..1/8 */
        b.p[3] = 75;        /* Chord vel 20..100% */
        break;
    case RED_BLK_ITER:
        b.p[0] = ITER_SHIFT; /* 5 Modes */
        b.p[1] = 2;          /* 8 Steps: 2,3,4,5,6,8,12,16 (2 = 4) */
        b.p[2] = 30;         /* Accent % */
        b.p[3] = 15;         /* Humanize % */
        break;
    case RED_BLK_CHUNK:
        b.p[0] = 2;          /* Div idx 0..5: 2,3,4,6,8,16 (2 = 4) */
        b.p[1] = CHUNK_REV;  /* 8 Actions */
        b.p[2] = 0;          /* Dir: 0=FWD, 1=BACK, 2=PING */
        b.p[3] = 100;        /* Prob % */
        break;
    case RED_BLK_FILL:
        b.p[0] = 1;          /* Bar idx 0..5: 2,4,6,8,12,16 (1 = 4) */
        b.p[1] = 1;          /* Window 0..4: 1/8, 1/4, 1/2, 3/4, 1 (1 = 1/4) */
        b.p[2] = FILL_ROLL4; /* 8 Fill actions */
        b.p[3] = 100;        /* Prob % */
        break;
    case RED_BLK_ECHO:
        b.p[0] = 3;          /* Repeats 1..8 */
        b.p[1] = 3;          /* Div idx 0..7: 1/32..1/2 (3 = 1/8) */
        b.p[2] = 70;         /* Feedback vel retention 10..95% */
        b.p[3] = 0;          /* Transpose per echo -12..+12 */
        break;
    case RED_BLK_ARP:
        b.p[0] = ARPBLK_UP;  /* 7 Arp modes */
        b.p[1] = 4;          /* Rate idx 0..6: 1/4..1/32 (4 = 1/16) */
        b.p[2] = 1;          /* Octaves 1..3 */
        b.p[3] = 70;         /* Gate 15..100% */
        break;
    case RED_BLK_MASK:
        b.p[0] = 3;          /* Pattern 0..11 (3 = CLAV) */
        b.p[1] = 1;          /* Steps idx 0..3: 4,8,12,16 (1 = 8) */
        b.p[2] = 0;          /* Rotation 0..15 */
        b.p[3] = 0;          /* Invert 0=NORM, 1=INV */
        break;
    case RED_BLK_ADD:
        b.p[0] = 1;          /* Sequence 0..11 (1 = EPIC) */
        b.p[1] = 2;          /* Rate idx 0..4: 1/4c, 1/2c, 1c, 2c, 4c (2 = 1c) */
        b.p[2] = 100;        /* Prob % */
        b.p[3] = 0;          /* Base offset -12..+12 */
        break;
    case RED_BLK_WALK:
        b.p[0] = 25;         /* Mutation 0..100% (0 = Turing lock!) */
        b.p[1] = 5;          /* Span 1..14 scale degrees */
        b.p[2] = 2;          /* Loop len idx 0..4: 4,6,8,12,16 (2 = 8) */
        b.p[3] = 0;          /* Seed 0..31 */
        break;
    case RED_BLK_GATE:
        b.p[0] = 4;          /* Gate idx 0..8: 0.15x..3x (4 = 1.0x) */
        b.p[1] = GDYN_FLAT;  /* 6 Dynamic profiles */
        b.p[2] = 50;         /* Dynamics depth 0..100% */
        b.p[3] = 35;         /* Min vel floor 10..100% */
        break;
    default:
        b.p[0] = b.p[1] = b.p[2] = b.p[3] = 0;
        break;
    }
}

void blockClamp(Block &b) {
    switch ((red_block_type_t)b.type) {
    case RED_BLK_EUC:
        b.p[1] = clamp16(b.p[1], 1, 32);
        b.p[0] = clamp16(b.p[0], 0, b.p[1]);
        b.p[2] = clamp16(b.p[2], 0, 31);
        b.p[3] = clamp16(b.p[3], 0, 100);
        break;
    case RED_BLK_SCALE:
        b.p[0] = clamp16(b.p[0], 0, (int16_t)(RED_SCALE_COUNT - 1));
        b.p[1] = clamp16(b.p[1], 0, 11);
        b.p[2] = clamp16(b.p[2], -24, 24);
        b.p[3] = clamp16(b.p[3], -3, 3);
        break;
    case RED_BLK_EVERY:
        b.p[0] = clamp16(b.p[0], 1, 16);
        b.p[1] = clamp16(b.p[1], 0, (int16_t)(EVERY_COUNT - 1));
        b.p[2] = clamp16(b.p[2], 0, 100);
        b.p[3] = clamp16(b.p[3], 0, 15);
        break;
    case RED_BLK_DEGRADE:
        b.p[0] = clamp16(b.p[0], 0, 10);
        b.p[1] = clamp16(b.p[1], 0, 1);
        b.p[2] = clamp16(b.p[2], 0, 100);
        b.p[3] = clamp16(b.p[3], 0, 100);
        break;
    case RED_BLK_JUX:
        b.p[0] = clamp16(b.p[0], 0, (int16_t)(JUX_COUNT - 1));
        b.p[1] = clamp16(b.p[1], 10, 100);
        b.p[2] = clamp16(b.p[2], 0, 8);
        b.p[3] = clamp16(b.p[3], 0, 100);
        break;
    case RED_BLK_PLY:
        b.p[0] = clamp16(b.p[0], 0, 7);
        b.p[1] = clamp16(b.p[1], 0, 95);
        b.p[2] = clamp16(b.p[2], -7, 7);
        b.p[3] = clamp16(b.p[3], 5, 100);
        break;
    case RED_BLK_CHORD:
        b.p[0] = clamp16(b.p[0], 0, (int16_t)(CHORD_COUNT - 1));
        b.p[1] = clamp16(b.p[1], 0, 3);
        b.p[2] = clamp16(b.p[2], 0, 6);
        b.p[3] = clamp16(b.p[3], 20, 100);
        break;
    case RED_BLK_ITER:
        b.p[0] = clamp16(b.p[0], 0, (int16_t)(ITER_COUNT - 1));
        b.p[1] = clamp16(b.p[1], 0, 7);
        b.p[2] = clamp16(b.p[2], 0, 100);
        b.p[3] = clamp16(b.p[3], 0, 100);
        break;
    case RED_BLK_CHUNK:
        b.p[0] = clamp16(b.p[0], 0, 5);
        b.p[1] = clamp16(b.p[1], 0, (int16_t)(CHUNK_COUNT - 1));
        b.p[2] = clamp16(b.p[2], 0, 2);
        b.p[3] = clamp16(b.p[3], 0, 100);
        break;
    case RED_BLK_FILL:
        b.p[0] = clamp16(b.p[0], 0, 5);
        b.p[1] = clamp16(b.p[1], 0, 4);
        b.p[2] = clamp16(b.p[2], 0, (int16_t)(FILL_COUNT - 1));
        b.p[3] = clamp16(b.p[3], 0, 100);
        break;
    case RED_BLK_ECHO:
        b.p[0] = clamp16(b.p[0], 1, 8);
        b.p[1] = clamp16(b.p[1], 0, 7);
        b.p[2] = clamp16(b.p[2], 10, 95);
        b.p[3] = clamp16(b.p[3], -12, 12);
        break;
    case RED_BLK_ARP:
        b.p[0] = clamp16(b.p[0], 0, (int16_t)(ARPBLK_COUNT - 1));
        b.p[1] = clamp16(b.p[1], 0, 6);
        b.p[2] = clamp16(b.p[2], 1, 3);
        b.p[3] = clamp16(b.p[3], 15, 100);
        break;
    case RED_BLK_MASK:
        b.p[0] = clamp16(b.p[0], 0, 11);
        b.p[1] = clamp16(b.p[1], 0, 3);
        b.p[2] = clamp16(b.p[2], 0, 15);
        b.p[3] = clamp16(b.p[3], 0, 1);
        break;
    case RED_BLK_ADD:
        b.p[0] = clamp16(b.p[0], 0, 11);
        b.p[1] = clamp16(b.p[1], 0, 4);
        b.p[2] = clamp16(b.p[2], 0, 100);
        b.p[3] = clamp16(b.p[3], -12, 12);
        break;
    case RED_BLK_WALK:
        b.p[0] = clamp16(b.p[0], 0, 100);
        b.p[1] = clamp16(b.p[1], 1, 14);
        b.p[2] = clamp16(b.p[2], 0, 4);
        b.p[3] = clamp16(b.p[3], 0, 31);
        break;
    case RED_BLK_GATE:
        b.p[0] = clamp16(b.p[0], 0, 8);
        b.p[1] = clamp16(b.p[1], 0, (int16_t)(GDYN_COUNT - 1));
        b.p[2] = clamp16(b.p[2], 0, 100);
        b.p[3] = clamp16(b.p[3], 10, 100);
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
        (b.type == RED_BLK_DEGRADE && (paramIdx == 2 || paramIdx == 3)) ||
        (b.type == RED_BLK_JUX && (paramIdx == 1 || paramIdx == 3)) ||
        (b.type == RED_BLK_PLY && (paramIdx == 1 || paramIdx == 3)) ||
        (b.type == RED_BLK_CHORD && paramIdx == 3) ||
        (b.type == RED_BLK_ITER && (paramIdx == 2 || paramIdx == 3)) ||
        (b.type == RED_BLK_CHUNK && paramIdx == 3) ||
        (b.type == RED_BLK_FILL && paramIdx == 3) ||
        (b.type == RED_BLK_ECHO && paramIdx == 2) ||
        (b.type == RED_BLK_ARP && paramIdx == 3) ||
        (b.type == RED_BLK_ADD && paramIdx == 2) ||
        (b.type == RED_BLK_WALK && paramIdx == 0) ||
        (b.type == RED_BLK_GATE && (paramIdx == 2 || paramIdx == 3))) {
        step = 5;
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
    return ((s * (uint32_t)pulses) % usteps) < (uint32_t)pulses;
}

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
    static const char *const N[RED_BLK_COUNT] = {
        "OFF", "EUC", "SCALE", "EVERY", "DEGRD", "JUX", "PLY", "CHORD", "ITER",
        "CHUNK", "FILL", "ECHO", "ARP", "MASK", "ADD", "WALK", "GATE"
    };
    return (type < RED_BLK_COUNT) ? N[type] : "OFF";
}

const char *blockParamLabel(uint8_t type, uint8_t paramIdx) {
    if (paramIdx >= 4u) return "";
    static const char *const L[RED_BLK_COUNT][4] = {
        {"---",  "---",  "---",  "---"},
        {"PULS", "STEP", "ROT",  "PROB"},
        {"SCL",  "ROOT", "TRNS", "OCT"},
        {"CYC",  "ACT",  "AMT",  "OFFS"},
        {"SPD",  "REV",  "DROP", "SWNG"},
        {"ACT",  "VEL",  "OFF",  "PROB"},
        {"REP",  "DEC",  "RAMP", "PROB"},
        {"VOIC", "INV",  "STRM", "VEL"},
        {"MODE", "STEP", "ACNT", "HUMN"},
        {"DIV",  "ACT",  "DIR",  "PROB"},
        {"BARS", "WIN",  "ACT",  "PROB"},
        {"REPS", "TIME", "FB",   "TRNS"},
        {"MODE", "RATE", "OCT",  "GATE"},
        {"PAT",  "STEP", "ROT",  "INV"},
        {"SEQ",  "RATE", "PROB", "OFFS"},
        {"MUT",  "SPAN", "LEN",  "SEED"},
        {"GATE", "DYN",  "AMT",  "MINV"},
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
            static const char *const A[EVERY_COUNT] = {
                "REV", "FST2", "FST3", "FST4", "SLOW", "OCT+", "OCT-", "MUTE", "PAL", "ITER"
            };
            p = putStr(p, end, A[v % EVERY_COUNT]);
        } else if (paramIdx == 2) {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        } else {
            p = putInt(p, end, v);
        }
        break;
    case RED_BLK_DEGRADE:
        if (paramIdx == 0) {
            static const char *const S[11] = {
                "0.25x", "0.33x", "0.5x", "0.75x", "1x", "1.5x", "2x", "3x", "4x", "6x", "8x"
            };
            p = putStr(p, end, S[v % 11]);
        } else if (paramIdx == 1) {
            p = putStr(p, end, v ? "ON" : "OFF");
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        }
        break;
    case RED_BLK_JUX:
        if (paramIdx == 0) {
            static const char *const JA[JUX_COUNT] = {
                "OCT+", "OCT-", "5TH", "3RD", "7TH", "2OCT", "REV", "FST2", "FST3", "SLOW"
            };
            p = putStr(p, end, JA[v % JUX_COUNT]);
        } else if (paramIdx == 2) {
            static const char *const OF[9] = {
                "0", "1/32", "1/16", "1/12", "1/8", "3/16", "1/4", "1/3", "1/2"
            };
            p = putStr(p, end, OF[v % 9]);
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        }
        break;
    case RED_BLK_PLY:
        if (paramIdx == 0) {
            static const char *const RP[8] = {"2x", "3x", "4x", "5x", "6x", "8x", "12x", "16x"};
            p = putStr(p, end, RP[v % 8]);
        } else if (paramIdx == 2) {
            if (v > 0) p = putStr(p, end, "+");
            p = putInt(p, end, v);
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        }
        break;
    case RED_BLK_CHORD:
        if (paramIdx == 0) {
            static const char *const CV[CHORD_COUNT] = {
                "5TH", "TRI", "7TH", "9TH", "11TH", "SUS2", "SUS4", "OCT2", "DROP"
            };
            p = putStr(p, end, CV[v % CHORD_COUNT]);
        } else if (paramIdx == 1) {
            if (v > 0) p = putStr(p, end, "+");
            p = putInt(p, end, v);
        } else if (paramIdx == 2) {
            static const char *const ST[7] = {"OFF", "1/64", "1/32", "1/24", "1/16", "1/12", "1/8"};
            p = putStr(p, end, ST[v % 7]);
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        }
        break;
    case RED_BLK_ITER:
        if (paramIdx == 0) {
            static const char *const IM[ITER_COUNT] = {"ITER", "PALN", "SHUF", "MIRR", "BACK"};
            p = putStr(p, end, IM[v % ITER_COUNT]);
        } else if (paramIdx == 1) {
            static const char *const IS[8] = {"2", "3", "4", "5", "6", "8", "12", "16"};
            p = putStr(p, end, IS[v % 8]);
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        }
        break;
    case RED_BLK_CHUNK:
        if (paramIdx == 0) {
            static const char *const CD[6] = {"2", "3", "4", "6", "8", "16"};
            p = putStr(p, end, CD[v % 6]);
        } else if (paramIdx == 1) {
            static const char *const CA[CHUNK_COUNT] = {"REV", "OCT+", "OCT-", "5TH", "FST2", "MUTE", "ACNT", "PLY2"};
            p = putStr(p, end, CA[v % CHUNK_COUNT]);
        } else if (paramIdx == 2) {
            static const char *const DR[3] = {"FWD", "BACK", "PING"};
            p = putStr(p, end, DR[v % 3]);
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        }
        break;
    case RED_BLK_FILL:
        if (paramIdx == 0) {
            static const char *const FB[6] = {"2", "4", "6", "8", "12", "16"};
            p = putStr(p, end, FB[v % 6]);
        } else if (paramIdx == 1) {
            static const char *const FW[5] = {"1/8", "1/4", "1/2", "3/4", "ALL"};
            p = putStr(p, end, FW[v % 5]);
        } else if (paramIdx == 2) {
            static const char *const FA[FILL_COUNT] = {"ROL2", "ROL4", "SNAR", "OCT+", "REV", "DROP", "RISE", "GLCH"};
            p = putStr(p, end, FA[v % FILL_COUNT]);
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        }
        break;
    case RED_BLK_ECHO:
        if (paramIdx == 0) {
            p = putInt(p, end, v); p = putStr(p, end, "x");
        } else if (paramIdx == 1) {
            static const char *const ED[8] = {"1/32", "1/16", "1/12", "1/8", "3/16", "1/4", "1/3", "1/2"};
            p = putStr(p, end, ED[v % 8]);
        } else if (paramIdx == 2) {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        } else {
            if (v > 0) p = putStr(p, end, "+");
            p = putInt(p, end, v);
        }
        break;
    case RED_BLK_ARP:
        if (paramIdx == 0) {
            static const char *const AM[ARPBLK_COUNT] = {"UP", "DOWN", "UPDN", "CONV", "DIV", "RND", "OCT"};
            p = putStr(p, end, AM[v % ARPBLK_COUNT]);
        } else if (paramIdx == 1) {
            static const char *const AR[7] = {"1/4", "1/6", "1/8", "1/12", "1/16", "1/24", "1/32"};
            p = putStr(p, end, AR[v % 7]);
        } else if (paramIdx == 2) {
            p = putInt(p, end, v); p = putStr(p, end, "o");
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        }
        break;
    case RED_BLK_MASK:
        if (paramIdx == 0) {
            static const char *const MP[12] = {"4/4", "OFFB", "TRES", "CLAV", "RUMB", "SYNC", "BRK1", "BRK2", "HALF", "HAL2", "TRIP", "SPAR"};
            p = putStr(p, end, MP[v % 12]);
        } else if (paramIdx == 1) {
            static const char *const MS[4] = {"4", "8", "12", "16"};
            p = putStr(p, end, MS[v % 4]);
        } else if (paramIdx == 2) {
            p = putInt(p, end, v);
        } else {
            p = putStr(p, end, v ? "INV" : "NORM");
        }
        break;
    case RED_BLK_ADD:
        if (paramIdx == 0) {
            static const char *const AS[12] = {"UP3", "EPIC", "MIN", "POP", "OCT8", "WALK", "5THS", "ANDA", "ASC7", "NEO", "DRP8", "PNT"};
            p = putStr(p, end, AS[v % 12]);
        } else if (paramIdx == 1) {
            static const char *const AD[5] = {"1/4c", "1/2c", "1c", "2c", "4c"};
            p = putStr(p, end, AD[v % 5]);
        } else if (paramIdx == 2) {
            p = putInt(p, end, v); p = putStr(p, end, "%");
        } else {
            if (v > 0) p = putStr(p, end, "+");
            p = putInt(p, end, v);
        }
        break;
    case RED_BLK_WALK:
        if (paramIdx == 0) {
            if (v == 0) p = putStr(p, end, "LOCK");
            else { p = putInt(p, end, v); p = putStr(p, end, "%"); }
        } else if (paramIdx == 1) {
            p = putStr(p, end, "+-"); p = putInt(p, end, v);
        } else if (paramIdx == 2) {
            static const char *const WL[5] = {"4", "6", "8", "12", "16"};
            p = putStr(p, end, WL[v % 5]);
        } else {
            p = putInt(p, end, v);
        }
        break;
    case RED_BLK_GATE:
        if (paramIdx == 0) {
            static const char *const GT[9] = {"0.15", "0.25", "0.4", "0.6", "1.0", "1.3", "1.6", "2.0", "3.0"};
            p = putStr(p, end, GT[v % 9]); p = putStr(p, end, "x");
        } else if (paramIdx == 1) {
            static const char *const GD[GDYN_COUNT] = {"FLAT", "CRES", "DECR", "DOWN", "OFFB", "RND"};
            p = putStr(p, end, GD[v % GDYN_COUNT]);
        } else {
            p = putInt(p, end, v); p = putStr(p, end, "%");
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
        static const char *const A[EVERY_COUNT] = {
            "REV", "F2", "F3", "F4", "SLW", "O+", "O-", "MUT", "PAL", "ITR"
        };
        p = putStr(p, end, "EV");
        p = putInt(p, end, b.p[0]);
        p = putStr(p, end, " ");
        p = putStr(p, end, A[b.p[1] % EVERY_COUNT]);
        break;
    }
    case RED_BLK_DEGRADE: {
        static const char *const S[11] = {
            "0.25x", "0.33x", "0.5x", "0.75x", "1x", "1.5x", "2x", "3x", "4x", "6x", "8x"
        };
        if (b.p[1]) p = putStr(p, end, "REV ");
        if (b.p[0] != 4) p = putStr(p, end, S[b.p[0] % 11]);
        else {
            p = putStr(p, end, "DEG ");
            p = putInt(p, end, b.p[2]);
            p = putStr(p, end, "%");
        }
        break;
    }
    case RED_BLK_JUX: {
        static const char *const JA[JUX_COUNT] = {
            "O+", "O-", "5TH", "3RD", "7TH", "2O", "REV", "F2", "F3", "SLW"
        };
        p = putStr(p, end, b.p[2] ? "OFF " : "JUX ");
        p = putStr(p, end, JA[b.p[0] % JUX_COUNT]);
        break;
    }
    case RED_BLK_PLY: {
        static const char *const RP[8] = {"2", "3", "4", "5", "6", "8", "12", "16"};
        p = putStr(p, end, b.p[1] > 0 ? "STUT " : "PLY ");
        p = putStr(p, end, RP[b.p[0] % 8]);
        break;
    }
    case RED_BLK_CHORD: {
        static const char *const CV[CHORD_COUNT] = {
            "5TH", "TRI", "7TH", "9TH", "11", "S2", "S4", "O2", "DRP"
        };
        p = putStr(p, end, "CHD ");
        p = putStr(p, end, CV[b.p[0] % CHORD_COUNT]);
        break;
    }
    case RED_BLK_ITER: {
        static const char *const IM[ITER_COUNT] = {"ITER ", "PALIN", "SHUF ", "MIRR", "BACK "};
        p = putStr(p, end, IM[b.p[0] % ITER_COUNT]);
        if (b.p[0] == ITER_SHIFT || b.p[0] == ITER_SHUF || b.p[0] == ITER_BACK) {
            static const char *const IS[8] = {"2", "3", "4", "5", "6", "8", "12", "16"};
            p = putStr(p, end, IS[b.p[1] % 8]);
        }
        break;
    }
    case RED_BLK_CHUNK: {
        static const char *const CD[6] = {"2", "3", "4", "6", "8", "16"};
        static const char *const CA[CHUNK_COUNT] = {"REV", "O+", "O-", "5TH", "F2", "MUT", "ACC", "P2"};
        p = putStr(p, end, "CHK"); p = putStr(p, end, CD[b.p[0] % 6]);
        p = putStr(p, end, " "); p = putStr(p, end, CA[b.p[1] % CHUNK_COUNT]);
        break;
    }
    case RED_BLK_FILL: {
        static const char *const FB[6] = {"2", "4", "6", "8", "12", "16"};
        static const char *const FA[FILL_COUNT] = {"R2", "R4", "SNR", "O+", "REV", "DRP", "RIS", "GLC"};
        p = putStr(p, end, "FIL"); p = putStr(p, end, FB[b.p[0] % 6]);
        p = putStr(p, end, " "); p = putStr(p, end, FA[b.p[2] % FILL_COUNT]);
        break;
    }
    case RED_BLK_ECHO: {
        static const char *const ED[8] = {"1/32", "1/16", "1/12", "1/8", "3/16", "1/4", "1/3", "1/2"};
        p = putStr(p, end, "ECH"); p = putInt(p, end, b.p[0]);
        p = putStr(p, end, " "); p = putStr(p, end, ED[b.p[1] % 8]);
        break;
    }
    case RED_BLK_ARP: {
        static const char *const AM[ARPBLK_COUNT] = {"UP", "DN", "UD", "CNV", "DIV", "RND", "OCT"};
        p = putStr(p, end, "ARP "); p = putStr(p, end, AM[b.p[0] % ARPBLK_COUNT]);
        break;
    }
    case RED_BLK_MASK: {
        static const char *const MP[12] = {"4/4", "OFFB", "TRES", "CLAV", "RUMB", "SYNC", "BRK1", "BRK2", "HALF", "HAL2", "TRIP", "SPAR"};
        p = putStr(p, end, b.p[3] ? "!MSK " : "MSK "); p = putStr(p, end, MP[b.p[0] % 12]);
        break;
    }
    case RED_BLK_ADD: {
        static const char *const AS[12] = {"UP3", "EPIC", "MIN", "POP", "OCT8", "WALK", "5THS", "ANDA", "ASC7", "NEO", "DRP8", "PNT"};
        p = putStr(p, end, "ADD "); p = putStr(p, end, AS[b.p[0] % 12]);
        break;
    }
    case RED_BLK_WALK:
        p = putStr(p, end, "WLK ");
        if (b.p[0] == 0) p = putStr(p, end, "LOCK");
        else { p = putInt(p, end, b.p[0]); p = putStr(p, end, "%"); }
        break;
    case RED_BLK_GATE: {
        static const char *const GT[9] = {"0.15", "0.25", "0.4", "0.6", "1.0", "1.3", "1.6", "2.0", "3.0"};
        static const char *const GD[GDYN_COUNT] = {"FLT", "CRS", "DEC", "DWN", "OFF", "RND"};
        if (b.p[1] != GDYN_FLAT) { p = putStr(p, end, "DYN "); p = putStr(p, end, GD[b.p[1] % GDYN_COUNT]); }
        else { p = putStr(p, end, "GAT "); p = putStr(p, end, GT[b.p[0] % 9]); p = putStr(p, end, "x"); }
        break;
    }
    default:
        break;
    }
    *p = '\0';
}

} // namespace red
