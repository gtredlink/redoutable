/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Quantization, bottom-up recursive AST compression & ASCII one-liner formatter. */
#pragma once
#include "pattern_tree.h"

namespace red {

struct GridSlot {
    uint8_t type;      /* RED_NODE_REST, RED_NODE_HOLD, RED_NODE_NOTE */
    int8_t  value;     /* MIDI or relative degree */
    uint8_t velocity;  /* 0..127 */
    uint8_t flags;     /* RED_NODE_FLAG_REL */
};

/* Quantize raw live-capture events onto a grid of `gridSize` slots (4, 8, 12, 16, ... up to 64).
 * - relativeMode: converts MIDI notes to relative scale degrees using (rootPc, scaleId, baseOct).
 * - legatoPct (0..100): converts trailing RESTs after a NOTE into HOLDs for aggressive compression. */
void quantizeToGrid(const red_raw_event_t *raw, uint32_t rawCount,
                    uint32_t gridSize, float cycles,
                    bool relativeMode, uint8_t rootPc, uint8_t scaleId, int8_t baseOct,
                    uint8_t legatoPct, GridSlot *outGrid);

/* Recursive bottom-up compression of `grid[start .. start+len-1]` into `tree`:
 * - [~ ~] -> ~
 * - [X _] -> X
 * - [a b] preserved as SUBGROUP, with equal-weight sibling flattening so
 *   [0, _, 2, _, 4, 5, ~, ~] compresses cleanly to `0 2 [4 5] ~`. */
uint8_t compressSlice(PatternTree &tree, const GridSlot *grid,
                      uint32_t start, uint32_t len);

/* Convenience: build a complete compressed PatternTree from a GridSlot array. */
void buildCompressedTree(PatternTree &tree, const GridSlot *grid,
                         uint32_t gridSize, float cycles);

/* Pure ASCII formatter (no snprintf, zero heap):
 * - drumGlyphs: formats track 4 notes as FoxDot perc glyphs (x, o, -, *).
 * - highlightNodeIdx: if != RED_NO_NODE, optionally stores byte range [hlStart, hlEnd). */
uint32_t formatOneLiner(const PatternTree &tree, char *out, uint32_t maxLen,
                        bool drumGlyphs = false,
                        uint8_t highlightNodeIdx = RED_NO_NODE,
                        uint16_t *hlStart = nullptr,
                        uint16_t *hlEnd = nullptr);

} // namespace red
