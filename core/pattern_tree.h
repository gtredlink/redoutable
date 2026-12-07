/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Zero-allocation PatternTree AST & deterministic continuous-cycle evaluator. */
#pragma once
#include "strudel_types.h"

namespace red {

struct EvalEvent {
    int8_t  value;        /* MIDI note or relative degree */
    uint8_t velocity;     /* 0..127 */
    uint8_t flags;        /* RED_NODE_FLAG_REL */
    uint8_t nodeIdx;      /* AST leaf index for LCD playhead */
    float   gateCycles;   /* duration in cycles (including following HOLDs) */
};

class PatternTree {
public:
    PatternTree();

    void clear();

    uint8_t allocNode(red_node_type_t type, int8_t value = 0,
                      uint8_t velocity = 100, bool isRelative = true);
    bool    addChild(uint8_t parentIdx, uint8_t childIdx);
    void    setRoot(uint8_t rootIdx);
    uint8_t root() const { return root_; }
    uint8_t nodeCount() const { return count_; }
    bool    isEmpty() const { return root_ == RED_NO_NODE; }

    void  setCycles(float cycles) { cycles_ = (cycles > 0.1f) ? cycles : 1.0f; }
    float cycles() const { return cycles_; }

    const red_node_t &node(uint8_t idx) const { return nodes_[idx]; }
    red_node_t       &node(uint8_t idx)       { return nodes_[idx]; }

    /* Deterministic real-time evaluator over phase window [prevPhase, currPhase)
     * in normalized pattern time [0.0f, 1.0f). Handles wrap-around (prev > curr)
     * and inclusive start t = 0.0f when justStarted is true. */
    uint32_t evaluate(float prevPhase, float currPhase, bool justStarted,
                      EvalEvent *out, uint32_t maxOut,
                      uint8_t *activeLeafOut = nullptr) const;

    /* Copy another tree without heap allocation */
    void copyFrom(const PatternTree &other);

private:
    void evalWindow(uint8_t idx, float tStart, float tEnd,
                    float wStart, float wEnd, bool includeStart,
                    EvalEvent *out, uint32_t maxOut, uint32_t &outCount) const;

    uint8_t findActiveLeaf(uint8_t idx, float tStart, float tEnd, float phase) const;

    red_node_t nodes_[RED_MAX_TREE_NODES];
    uint8_t    root_;
    uint8_t    count_;
    float      cycles_;
};

} // namespace red
