/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Shared scale definitions (FoxDot global scale + SCALE block). */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    RED_SCALE_MAJ = 0,
    RED_SCALE_MIN,
    RED_SCALE_DOR,
    RED_SCALE_PHRYG,
    RED_SCALE_LYD,
    RED_SCALE_MIXO,
    RED_SCALE_PENTA_MAJ,
    RED_SCALE_PENTA_MIN,
    RED_SCALE_CHROM,
    RED_SCALE_COUNT
} red_scale_id_t;

typedef struct {
    const char *name;
    uint8_t     len;
    uint8_t     intervals[12];
} red_scale_def_t;

static const red_scale_def_t RED_SCALES[RED_SCALE_COUNT] = {
    {"MAJ",  7, {0, 2, 4, 5, 7, 9, 11, 0, 0, 0, 0, 0}},
    {"MIN",  7, {0, 2, 3, 5, 7, 8, 10, 0, 0, 0, 0, 0}},
    {"DOR",  7, {0, 2, 3, 5, 7, 9, 10, 0, 0, 0, 0, 0}},
    {"PHRY", 7, {0, 1, 3, 5, 7, 8, 10, 0, 0, 0, 0, 0}},
    {"LYD",  7, {0, 2, 4, 6, 7, 9, 11, 0, 0, 0, 0, 0}},
    {"MIXO", 7, {0, 2, 4, 5, 7, 9, 10, 0, 0, 0, 0, 0}},
    {"PMAJ", 5, {0, 2, 4, 7, 9, 0,  0, 0, 0, 0, 0, 0}},
    {"PMIN", 5, {0, 3, 5, 7, 10, 0, 0, 0, 0, 0, 0, 0}},
    {"CHRM", 12,{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
};

static const char *const RED_NOTE_NAMES[12] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

/* Map a relative scale degree (can be negative) to MIDI note. */
static inline int8_t red_scale_degree_to_midi(int8_t degree, uint8_t root_pc,
                                              uint8_t scale_id, int8_t base_oct)
{
    if (scale_id >= RED_SCALE_COUNT) scale_id = RED_SCALE_MAJ;
    const red_scale_def_t *sc = &RED_SCALES[scale_id];
    int len = (int)sc->len;
    int oct = (int)base_oct;
    int d = (int)degree;
    while (d < 0) { d += len; oct--; }
    while (d >= len) { d -= len; oct++; }
    int midi = (oct + 1) * 12 + (int)(root_pc % 12u) + (int)sc->intervals[d];
    if (midi < 0) midi = 0;
    if (midi > 127) midi = 127;
    return (int8_t)midi;
}

/* Quantize an absolute MIDI note to the nearest relative degree in the given scale. */
static inline int8_t red_midi_to_scale_degree(int8_t midi, uint8_t root_pc,
                                              uint8_t scale_id, int8_t base_oct)
{
    if (scale_id >= RED_SCALE_COUNT) scale_id = RED_SCALE_MAJ;
    const red_scale_def_t *sc = &RED_SCALES[scale_id];
    int base_midi = ((int)base_oct + 1) * 12 + (int)(root_pc % 12u);
    int rel = (int)midi - base_midi;
    int oct = 0;
    while (rel < 0) { rel += 12; oct--; }
    while (rel >= 12) { rel -= 12; oct++; }
    int best_i = 0, best_dist = 99;
    for (int i = 0; i < (int)sc->len; i++) {
        int dist = rel - (int)sc->intervals[i];
        if (dist < 0) dist = -dist;
        if (dist < best_dist) {
            best_dist = dist;
            best_i = i;
        }
    }
    int deg = oct * (int)sc->len + best_i;
    if (deg < -12) deg = -12;
    if (deg > 24) deg = 24;
    return (int8_t)deg;
}

#ifdef __cplusplus
}
#endif
