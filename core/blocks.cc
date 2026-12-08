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
        (b.type == RED_BLK_ITER && (paramIdx == 2 || paramIdx == 3))) {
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
        "OFF", "EUC", "SCALE", "EVERY", "DEGRD", "JUX", "PLY", "CHORD", "ITER"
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
    default:
        break;
    }
    *p = '\0';
}

} // namespace red
