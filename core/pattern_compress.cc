/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1 */
#include "pattern_compress.h"
#include "scales.h"

namespace red {

void quantizeToGrid(const red_raw_event_t *raw, uint32_t rawCount,
                    uint32_t gridSize, float cycles,
                    bool relativeMode, uint8_t rootPc, uint8_t scaleId, int8_t baseOct,
                    uint8_t legatoPct, GridSlot *outGrid) {
    if (gridSize == 0) return;
    if (gridSize > RED_MAX_GRID_SLOTS) gridSize = RED_MAX_GRID_SLOTS;
    if (cycles <= 0.05f) cycles = 1.0f;

    for (uint32_t i = 0; i < gridSize; i++) {
        outGrid[i].type     = RED_NODE_REST;
        outGrid[i].value    = 0;
        outGrid[i].velocity = 0;
        outGrid[i].flags    = relativeMode ? RED_NODE_FLAG_REL : 0u;
    }

    const float slotDur = cycles / (float)gridSize;

    for (uint32_t i = 0; i < rawCount; i++) {
        float p = raw[i].phase;
        while (p < 0.0f) p += cycles;
        while (p >= cycles) p -= cycles;

        uint32_t idx = (uint32_t)((p / cycles) * (float)gridSize + 0.5f);
        if (idx >= gridSize) idx = 0; /* wrap around to beat 0 */

        int8_t val = raw[i].midi_note;
        if (relativeMode) {
            val = red_midi_to_scale_degree(raw[i].midi_note, rootPc, scaleId, baseOct);
        }

        outGrid[idx].type     = RED_NODE_NOTE;
        outGrid[idx].value    = val;
        outGrid[idx].velocity = raw[i].velocity ? raw[i].velocity : 100u;
        outGrid[idx].flags    = relativeMode ? RED_NODE_FLAG_REL : 0u;

        /* Mark HOLD slots covered by event duration */
        if (raw[i].duration > slotDur * 1.25f) {
            uint32_t span = (uint32_t)(raw[i].duration / slotDur + 0.5f);
            for (uint32_t s = 1; s < span && (idx + s) < gridSize; s++) {
                if (outGrid[idx + s].type == RED_NODE_REST) {
                    outGrid[idx + s].type = RED_NODE_HOLD;
                }
            }
        }
    }

    /* K4: Legato / Density pass — convert trailing RESTs after a NOTE/HOLD into HOLDs */
    if (legatoPct > 0) {
        /* Count max consecutive rests allowed to convert based on legatoPct */
        uint32_t maxFill = (legatoPct >= 100u) ? gridSize
                         : (uint32_t)((legatoPct * 4u) / 100u);
        if (maxFill == 0 && legatoPct >= 25u) maxFill = 1;
        uint32_t run = 0;
        bool seenNote = false;
        for (uint32_t i = 0; i < gridSize; i++) {
            if (outGrid[i].type == RED_NODE_NOTE) {
                seenNote = true;
                run = 0;
            } else if (outGrid[i].type == RED_NODE_HOLD) {
                run++;
            } else if (outGrid[i].type == RED_NODE_REST && seenNote) {
                if (run < maxFill) {
                    outGrid[i].type = RED_NODE_HOLD;
                    run++;
                }
            }
        }
    }
}

/* Helper: check if a slice is purely RESTs */
static bool isAllType(const GridSlot *grid, uint32_t start, uint32_t len, uint8_t type) {
    for (uint32_t i = 0; i < len; i++) {
        if (grid[start + i].type != type) return false;
    }
    return true;
}

uint8_t compressSlice(PatternTree &tree, const GridSlot *grid,
                      uint32_t start, uint32_t len) {
    if (len == 0) return RED_NO_NODE;

    /* Fast path: entire slice is REST -> single ~ */
    if (isAllType(grid, start, len, RED_NODE_REST)) {
        return tree.allocNode(RED_NODE_REST, 0, 0, false);
    }
    /* Fast path: entire slice is HOLD -> single _ */
    if (isAllType(grid, start, len, RED_NODE_HOLD)) {
        return tree.allocNode(RED_NODE_HOLD, 0, 0, false);
    }
    /* Base case: single slot */
    if (len == 1) {
        const GridSlot &s = grid[start];
        return tree.allocNode((red_node_type_t)s.type, s.value, s.velocity,
                              (s.flags & RED_NODE_FLAG_REL) != 0);
    }

    /* Fast path: NOTE followed exclusively by HOLDs -> single NOTE!
     * e.g. [0, _] -> 0, [0, _, _, _] -> 0 */
    if (grid[start].type == RED_NODE_NOTE && isAllType(grid, start + 1, len - 1, RED_NODE_HOLD)) {
        const GridSlot &s = grid[start];
        return tree.allocNode(RED_NODE_NOTE, s.value, s.velocity,
                              (s.flags & RED_NODE_FLAG_REL) != 0);
    }

    /* Choose subdivision factor:
     * - For 4, 8, 16, 32: split into 2 halves (and flatten equal-weight pairs below).
     * - For 3, 6, 12: split 3-way for 3, or 2-way for 6/12 (12 -> 6+6 -> (3+3)+(3+3)). */
    uint32_t parts = 2u;
    if (len % 2u != 0u) {
        if (len % 3u == 0u) parts = 3u;
        else if (len % 5u == 0u) parts = 5u;
        else parts = len;
    }

    uint32_t subLen = len / parts;
    uint8_t childIdx[8];
    uint32_t nChild = 0;

    for (uint32_t p = 0; p < parts && nChild < 8u; p++) {
        uint8_t c = compressSlice(tree, grid, start + p * subLen, subLen);
        if (c == RED_NO_NODE) return RED_NO_NODE;
        childIdx[nChild++] = c;
    }

    /* Rule [~ ~ ...] -> ~ */
    bool allRest = true;
    for (uint32_t i = 0; i < nChild; i++) {
        if (tree.node(childIdx[i]).type != RED_NODE_REST) { allRest = false; break; }
    }
    if (allRest) return childIdx[0];

    /* Rule [X _ _ ...] -> X (ONLY when X is a leaf NOTE/REST, never a SUBGROUP!) */
    if (nChild >= 2 && (tree.node(childIdx[0]).type == RED_NODE_NOTE ||
                        tree.node(childIdx[0]).type == RED_NODE_REST)) {
        bool tailHold = true;
        for (uint32_t i = 1; i < nChild; i++) {
            if (tree.node(childIdx[i]).type != RED_NODE_HOLD) { tailHold = false; break; }
        }
        if (tailHold) return childIdx[0];
    }

    /* Equal-weight flattening:
     * If every part is a SUBGROUP with the exact same child_count (e.g. [0 2] and [[4 5] ~],
     * both having 2 children), flattening them into one SUBGROUP of 4 children preserves
     * exact 1/4 timing while producing canonical `0 2 [4 5] ~` instead of `[[0 2] [[4 5] ~]]`! */
    bool canFlatten = (nChild >= 2);
    uint8_t commonCount = 0;
    for (uint32_t i = 0; i < nChild; i++) {
        const red_node_t &cn = tree.node(childIdx[i]);
        if (cn.type != RED_NODE_SUBGROUP || cn.child_count == 0) {
            canFlatten = false;
            break;
        }
        if (i == 0) commonCount = cn.child_count;
        else if (cn.child_count != commonCount) {
            canFlatten = false;
            break;
        }
    }

    if (canFlatten && (uint32_t)commonCount * nChild <= 16u) {
        /* Reuse childIdx[0] as the flattened parent (zero wasted nodes!) */
        uint8_t parent = childIdx[0];
        /* Find tail of childIdx[0]'s children */
        uint8_t tail = tree.node(parent).first_child;
        uint32_t guard = 0;
        while (tail != RED_NO_NODE && tree.node(tail).next_sibling != RED_NO_NODE &&
               guard < RED_MAX_TREE_NODES) {
            tail = tree.node(tail).next_sibling;
            guard++;
        }
        for (uint32_t i = 1; i < nChild; i++) {
            uint8_t donor = childIdx[i];
            if (tail != RED_NO_NODE) {
                tree.node(tail).next_sibling = tree.node(donor).first_child;
            }
            tree.node(parent).child_count += tree.node(donor).child_count;
            /* Advance tail */
            while (tail != RED_NO_NODE && tree.node(tail).next_sibling != RED_NO_NODE &&
                   guard < RED_MAX_TREE_NODES) {
                tail = tree.node(tail).next_sibling;
                guard++;
            }
            /* Mark donor slot unused */
            tree.node(donor).type = RED_NODE_EMPTY;
            tree.node(donor).first_child = RED_NO_NODE;
            tree.node(donor).child_count = 0;
        }
        return parent;
    }

    uint8_t grp = tree.allocNode(RED_NODE_SUBGROUP);
    if (grp == RED_NO_NODE) return childIdx[0];
    for (uint32_t i = 0; i < nChild; i++) {
        tree.addChild(grp, childIdx[i]);
    }
    return grp;
}

void buildCompressedTree(PatternTree &tree, const GridSlot *grid,
                         uint32_t gridSize, float cycles) {
    tree.clear();
    tree.setCycles(cycles);
    if (gridSize == 0) return;
    uint8_t root = compressSlice(tree, grid, 0, gridSize);
    tree.setRoot(root);
}

/* ---- Pure ASCII one-liner formatter (zero snprintf) ---- */

struct FmtCtx {
    char     *buf;
    uint32_t  pos;
    uint32_t  cap;
    bool      drumGlyphs;
    uint8_t   hlNode;
    uint16_t *hlStart;
    uint16_t *hlEnd;

    void putc(char c) {
        if (pos + 1u < cap) buf[pos++] = c;
    }
    void puts(const char *s) {
        while (*s) putc(*s++);
    }
    void putInt(int32_t v) {
        char tmp[12];
        int n = 0;
        if (v < 0) { putc('-'); v = -v; }
        if (v == 0) { putc('0'); return; }
        while (v > 0 && n < 11) {
            tmp[n++] = (char)('0' + (v % 10));
            v /= 10;
        }
        while (n > 0) putc(tmp[--n]);
    }
};

static char drumGlyphFor(int8_t v) {
    /* FoxDot-inspired drum glyphs: 0=x (Kick), 1=o (Snare), 2=- (Hat), 3=* (Perc) */
    int m = v % 4;
    if (m < 0) m += 4;
    static const char G[4] = {'x', 'o', '-', '*'};
    return G[m];
}

static void fmtNode(const PatternTree &tree, uint8_t idx, bool isRoot, FmtCtx &ctx) {
    if (idx >= tree.nodeCount()) return;
    const red_node_t &n = tree.node(idx);

    uint16_t startPos = (uint16_t)ctx.pos;

    switch ((red_node_type_t)n.type) {
    case RED_NODE_REST:
        ctx.putc('~');
        break;
    case RED_NODE_HOLD:
        ctx.putc('_');
        break;
    case RED_NODE_NOTE:
        if (ctx.drumGlyphs) {
            ctx.putc(drumGlyphFor(n.value));
        } else if (n.flags & RED_NODE_FLAG_REL) {
            ctx.putInt((int32_t)n.value);
        } else {
            /* Absolute MIDI -> e.g. C4, F#3 */
            int midi = (int)n.value;
            if (midi < 0) midi = 0;
            int pc = midi % 12;
            int oct = (midi / 12) - 1;
            ctx.puts(RED_NOTE_NAMES[pc]);
            ctx.putInt(oct);
        }
        break;
    case RED_NODE_SUBGROUP: {
        if (!isRoot) ctx.putc('[');
        uint8_t c = n.first_child;
        uint32_t i = 0;
        while (c < tree.nodeCount() && i < n.child_count) {
            if (i > 0) ctx.putc(' ');
            fmtNode(tree, c, false, ctx);
            c = tree.node(c).next_sibling;
            i++;
        }
        if (!isRoot) ctx.putc(']');
        break;
    }
    default:
        break;
    }

    if (idx == ctx.hlNode) {
        if (ctx.hlStart) *ctx.hlStart = startPos;
        if (ctx.hlEnd)   *ctx.hlEnd   = (uint16_t)ctx.pos;
    }
}

uint32_t formatOneLiner(const PatternTree &tree, char *out, uint32_t maxLen,
                        bool drumGlyphs, uint8_t highlightNodeIdx,
                        uint16_t *hlStart, uint16_t *hlEnd) {
    if (!out || maxLen == 0) return 0;
    if (hlStart) *hlStart = 0;
    if (hlEnd)   *hlEnd   = 0;
    if (tree.isEmpty()) {
        out[0] = '~';
        if (maxLen > 1) out[1] = '\0';
        return 1;
    }
    FmtCtx ctx{out, 0, maxLen, drumGlyphs, highlightNodeIdx, hlStart, hlEnd};
    fmtNode(tree, tree.root(), true, ctx);
    ctx.buf[ctx.pos] = '\0';
    return ctx.pos;
}

} // namespace red
