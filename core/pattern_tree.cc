/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1 */
#include "pattern_tree.h"

namespace red {

PatternTree::PatternTree()
    : root_(RED_NO_NODE), count_(0), cycles_(1.0f) {
    clear();
}

void PatternTree::clear() {
    root_ = RED_NO_NODE;
    count_ = 0;
    for (uint32_t i = 0; i < RED_MAX_TREE_NODES; i++) {
        nodes_[i].type         = RED_NODE_EMPTY;
        nodes_[i].value        = 0;
        nodes_[i].velocity     = 0;
        nodes_[i].flags        = 0;
        nodes_[i].first_child  = RED_NO_NODE;
        nodes_[i].next_sibling = RED_NO_NODE;
        nodes_[i].child_count  = 0;
        nodes_[i]._pad         = 0;
    }
}

uint8_t PatternTree::allocNode(red_node_type_t type, int8_t value,
                               uint8_t velocity, bool isRelative) {
    if (count_ >= RED_MAX_TREE_NODES) {
        return RED_NO_NODE;
    }
    uint8_t idx = count_++;
    red_node_t &n = nodes_[idx];
    n.type         = (uint8_t)type;
    n.value        = value;
    n.velocity     = velocity;
    n.flags        = isRelative ? RED_NODE_FLAG_REL : 0u;
    n.first_child  = RED_NO_NODE;
    n.next_sibling = RED_NO_NODE;
    n.child_count  = 0;
    n._pad         = 0;
    return idx;
}

bool PatternTree::addChild(uint8_t parentIdx, uint8_t childIdx) {
    if (parentIdx >= count_ || childIdx >= count_) return false;
    red_node_t &p = nodes_[parentIdx];
    if (p.type != RED_NODE_SUBGROUP) return false;
    if (p.first_child == RED_NO_NODE) {
        p.first_child = childIdx;
    } else {
        uint8_t cur = p.first_child;
        uint32_t guard = 0;
        while (nodes_[cur].next_sibling != RED_NO_NODE && guard < RED_MAX_TREE_NODES) {
            cur = nodes_[cur].next_sibling;
            guard++;
        }
        nodes_[cur].next_sibling = childIdx;
    }
    nodes_[childIdx].next_sibling = RED_NO_NODE;
    p.child_count++;
    return true;
}

void PatternTree::setRoot(uint8_t rootIdx) {
    root_ = (rootIdx < count_) ? rootIdx : RED_NO_NODE;
}

void PatternTree::copyFrom(const PatternTree &other) {
    root_   = other.root_;
    count_  = other.count_;
    cycles_ = other.cycles_;
    for (uint32_t i = 0; i < RED_MAX_TREE_NODES; i++) {
        nodes_[i] = other.nodes_[i];
    }
}

void PatternTree::evalWindow(uint8_t idx, float tStart, float tEnd,
                             float wStart, float wEnd, bool includeStart,
                             EvalEvent *out, uint32_t maxOut,
                             uint32_t &outCount) const {
    if (idx >= count_ || outCount >= maxOut) return;
    /* Reject intervals completely outside window */
    if (includeStart) {
        if (tEnd <= wStart || tStart >= wEnd) return;
    } else {
        if (tEnd < wStart || tStart > wEnd) return;
    }

    const red_node_t &n = nodes_[idx];

    if (n.type == RED_NODE_NOTE) {
        const bool hit = includeStart
            ? (tStart >= wStart && tStart < wEnd)
            : (tStart >  wStart && tStart <= wEnd);
        if (hit && outCount < maxOut) {
            /* Compute gate: own slice + any consecutive HOLD siblings */
            float sliceDur = tEnd - tStart;
            float gate = sliceDur;
            uint8_t sib = n.next_sibling;
            uint32_t guard = 0;
            while (sib < count_ && nodes_[sib].type == RED_NODE_HOLD &&
                   guard < RED_MAX_TREE_NODES) {
                gate += sliceDur;
                sib = nodes_[sib].next_sibling;
                guard++;
            }
            EvalEvent &ev = out[outCount++];
            ev.value      = n.value;
            ev.velocity   = n.velocity;
            ev.flags      = n.flags;
            ev.nodeIdx    = idx;
            ev.gateCycles = gate * cycles_;
        }
        return;
    }

    if (n.type == RED_NODE_SUBGROUP && n.child_count > 0) {
        float span = (tEnd - tStart) / (float)n.child_count;
        uint8_t c = n.first_child;
        uint32_t i = 0;
        while (c < count_ && i < n.child_count) {
            float cs = tStart + (float)i * span;
            float ce = (i + 1u == n.child_count) ? tEnd : (cs + span);
            evalWindow(c, cs, ce, wStart, wEnd, includeStart, out, maxOut, outCount);
            c = nodes_[c].next_sibling;
            i++;
        }
    }
}

uint8_t PatternTree::findActiveLeaf(uint8_t idx, float tStart, float tEnd,
                                    float phase) const {
    if (idx >= count_) return RED_NO_NODE;
    const red_node_t &n = nodes_[idx];
    if (n.type != RED_NODE_SUBGROUP || n.child_count == 0) {
        return idx;
    }
    float span = (tEnd - tStart) / (float)n.child_count;
    uint8_t c = n.first_child;
    uint32_t i = 0;
    while (c < count_ && i < n.child_count) {
        float cs = tStart + (float)i * span;
        float ce = (i + 1u == n.child_count) ? tEnd : (cs + span);
        if (phase >= cs && (phase < ce || i + 1u == n.child_count)) {
            return findActiveLeaf(c, cs, ce, phase);
        }
        c = nodes_[c].next_sibling;
        i++;
    }
    return idx;
}

uint32_t PatternTree::evaluate(float prevPhase, float currPhase, bool justStarted,
                               EvalEvent *out, uint32_t maxOut,
                               uint8_t *activeLeafOut) const {
    if (root_ == RED_NO_NODE) {
        if (activeLeafOut) *activeLeafOut = RED_NO_NODE;
        return 0u;
    }
    uint32_t outCount = 0u;

    if (justStarted) {
        /* First tick from 0.0f: include events at exact 0.0f */
        evalWindow(root_, 0.0f, 1.0f, prevPhase, currPhase, true, out, maxOut, outCount);
    } else if (currPhase >= prevPhase) {
        /* Normal advance within same cycle: (prevPhase, currPhase] */
        evalWindow(root_, 0.0f, 1.0f, prevPhase, currPhase, false, out, maxOut, outCount);
    } else {
        /* Wrap-around across cycle boundary:
         * 1) tail of old cycle: (prevPhase, 1.0f)
         * 2) head of new cycle: [0.0f, currPhase] (inclusive of 0.0f!) */
        evalWindow(root_, 0.0f, 1.0f, prevPhase, 1.0f, false, out, maxOut, outCount);
        evalWindow(root_, 0.0f, 1.0f, 0.0f, currPhase + 1e-6f, true, out, maxOut, outCount);
    }

    if (activeLeafOut) {
        *activeLeafOut = findActiveLeaf(root_, 0.0f, 1.0f, currPhase);
    }
    return outCount;
}

} // namespace red
