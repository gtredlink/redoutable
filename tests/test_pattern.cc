/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE Phase 2 unit tests. */
#include <cstdio>
#include <cstring>
#include <cmath>
#include "pattern_tree.h"
#include "pattern_compress.h"
#include "scales.h"

using namespace red;

static int g_failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        std::printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, (msg)); \
        g_failures++; \
    } \
} while (0)

static GridSlot mkNote(int8_t v, bool rel = true) {
    return GridSlot{RED_NODE_NOTE, v, 100, rel ? (uint8_t)RED_NODE_FLAG_REL : (uint8_t)0};
}
static GridSlot mkHold() { return GridSlot{RED_NODE_HOLD, 0, 0, 0}; }
static GridSlot mkRest() { return GridSlot{RED_NODE_REST, 0, 0, 0}; }

static void test_canonical_compression() {
    /* [0, _, 2, _, 4, 5, ~, ~] -> "0 2 [4 5] ~" */
    GridSlot grid[8] = {
        mkNote(0), mkHold(),
        mkNote(2), mkHold(),
        mkNote(4), mkNote(5),
        mkRest(),  mkRest()
    };
    PatternTree tree;
    buildCompressedTree(tree, grid, 8, 1.0f);

    char buf[64];
    formatOneLiner(tree, buf, sizeof(buf));
    std::printf("  compressed: \"%s\" (nodes=%u)\n", buf, (unsigned)tree.nodeCount());
    CHECK(std::strcmp(buf, "0 2 [4 5] ~") == 0, "expected exact '0 2 [4 5] ~'");

    /* Simulate 1 full cycle in 1000 fine steps and verify exact event timings */
    struct Hit { float t; int8_t val; float gate; };
    Hit hits[16];
    int nhits = 0;
    const int STEPS = 1000;
    for (int s = 0; s < STEPS; s++) {
        float prev = (float)s / (float)STEPS;
        float curr = (float)(s + 1) / (float)STEPS;
        EvalEvent ev[8];
        uint32_t n = tree.evaluate(prev, curr, s == 0, ev, 8);
        for (uint32_t i = 0; i < n && nhits < 16; i++) {
            hits[nhits++] = Hit{prev, ev[i].value, ev[i].gateCycles};
        }
    }
    CHECK(nhits == 4, "expected 4 note events in cycle");
    if (nhits == 4) {
        CHECK(hits[0].val == 0 && std::fabs(hits[0].t - 0.000f) < 0.002f && std::fabs(hits[0].gate - 0.25f) < 0.01f, "hit 0 @ 0.0");
        CHECK(hits[1].val == 2 && std::fabs(hits[1].t - 0.250f) < 0.002f && std::fabs(hits[1].gate - 0.25f) < 0.01f, "hit 1 @ 0.25");
        CHECK(hits[2].val == 4 && std::fabs(hits[2].t - 0.500f) < 0.002f && std::fabs(hits[2].gate - 0.125f) < 0.01f, "hit 2 @ 0.50");
        CHECK(hits[3].val == 5 && std::fabs(hits[3].t - 0.625f) < 0.002f && std::fabs(hits[3].gate - 0.125f) < 0.01f, "hit 3 @ 0.625");
    }
}

static void test_triplets_and_quintuplets() {
    /* 3-element triplet: 0 2 4 -> triggers at 0.0, 1/3, 2/3 */
    PatternTree tri;
    uint8_t r = tri.allocNode(RED_NODE_SUBGROUP);
    tri.addChild(r, tri.allocNode(RED_NODE_NOTE, 0));
    tri.addChild(r, tri.allocNode(RED_NODE_NOTE, 2));
    tri.addChild(r, tri.allocNode(RED_NODE_NOTE, 4));
    tri.setRoot(r);

    char buf[64];
    formatOneLiner(tri, buf, sizeof(buf));
    CHECK(std::strcmp(buf, "0 2 4") == 0, "triplet format '0 2 4'");

    float times[8];
    int nt = 0;
    const int STEPS = 3000;
    for (int s = 0; s < STEPS; s++) {
        float prev = (float)s / (float)STEPS;
        float curr = (float)(s + 1) / (float)STEPS;
        EvalEvent ev[4];
        uint32_t n = tri.evaluate(prev, curr, s == 0, ev, 4);
        for (uint32_t i = 0; i < n && nt < 8; i++) times[nt++] = prev;
    }
    CHECK(nt == 3, "triplet must fire 3 times");
    if (nt == 3) {
        CHECK(std::fabs(times[0] - 0.0f) < 0.002f, "triplet 0 @ 0.0");
        CHECK(std::fabs(times[1] - 1.0f/3.0f) < 0.002f, "triplet 1 @ 1/3");
        CHECK(std::fabs(times[2] - 2.0f/3.0f) < 0.002f, "triplet 2 @ 2/3");
    }

    /* 5-element quintuplet: 0 1 2 3 4 -> triggers at 0.0, 0.2, 0.4, 0.6, 0.8 */
    PatternTree quin;
    uint8_t qr = quin.allocNode(RED_NODE_SUBGROUP);
    for (int8_t k = 0; k < 5; k++) quin.addChild(qr, quin.allocNode(RED_NODE_NOTE, k));
    quin.setRoot(qr);
    nt = 0;
    for (int s = 0; s < STEPS; s++) {
        float prev = (float)s / (float)STEPS;
        float curr = (float)(s + 1) / (float)STEPS;
        EvalEvent ev[4];
        uint32_t n = quin.evaluate(prev, curr, s == 0, ev, 4);
        for (uint32_t i = 0; i < n && nt < 8; i++) times[nt++] = prev;
    }
    CHECK(nt == 5, "quintuplet must fire 5 times");
    if (nt == 5) {
        for (int k = 0; k < 5; k++) {
            CHECK(std::fabs(times[k] - (float)k * 0.2f) < 0.002f, "quintuplet exact phase");
        }
    }
}

static void test_wraparound_cycle() {
    /* Ensure phase wrap-around (0.98 -> 0.02) fires the note at t = 0.0f */
    GridSlot grid[4] = { mkNote(0), mkRest(), mkNote(4), mkRest() };
    PatternTree tree;
    buildCompressedTree(tree, grid, 4, 1.0f);

    EvalEvent ev[4];
    uint32_t n = tree.evaluate(0.98f, 0.02f, false, ev, 4);
    CHECK(n == 1 && ev[0].value == 0, "wrap-around must trigger beat 0 note");
}

static void test_live_capture_and_legato() {
    /* Live capture in C Major (root=0, scale=MAJ, baseOct=4 -> C4=60, E4=64, G4=67, A4=69) */
    red_raw_event_t raw[4] = {
        {0.01f, 60, 0.10f, 110}, /* slot 0 -> deg 0 */
        {0.26f, 64, 0.10f, 100}, /* slot 2 -> deg 2 */
        {0.49f, 67, 0.08f, 100}, /* slot 4 -> deg 4 */
        {0.63f, 69, 0.08f, 100}, /* slot 5 -> deg 5 */
    };
    GridSlot grid[8];
    /* With legatoPct=25 (fills 1 trailing rest per note -> slots 1, 3, 6 become HOLD) */
    quantizeToGrid(raw, 4, 8, 1.0f, true, 0, RED_SCALE_MAJ, 4, 25, grid);
    PatternTree tree;
    buildCompressedTree(tree, grid, 8, 1.0f);

    char buf[64];
    formatOneLiner(tree, buf, sizeof(buf));
    std::printf("  live-capture (legato 25%%): \"%s\"\n", buf);
    CHECK(std::strcmp(buf, "[0 2] [4 5 _ ~]") == 0,
          "live capture with legato 25% produces '[0 2] [4 5 _ ~]'");

    /* With legatoPct=100 -> slots 6, 7 both HOLD -> [4 5] _ -> compresses cleanly */
    quantizeToGrid(raw, 4, 8, 1.0f, true, 0, RED_SCALE_MAJ, 4, 100, grid);
    buildCompressedTree(tree, grid, 8, 1.0f);
    formatOneLiner(tree, buf, sizeof(buf));
    std::printf("  live-capture (legato 100%%): \"%s\"\n", buf);
    CHECK(std::strcmp(buf, "0 2 [4 5] _") == 0,
          "live capture with legato 100% produces '0 2 [4 5] _'");

    /* Pure rests collapse to single ~ */
    GridSlot empty[8];
    for (int i = 0; i < 8; i++) empty[i] = mkRest();
    buildCompressedTree(tree, empty, 8, 1.0f);
    formatOneLiner(tree, buf, sizeof(buf));
    CHECK(std::strcmp(buf, "~") == 0, "all rests collapse to '~'");

    /* FoxDot drum glyphs */
    GridSlot drums[4] = { mkNote(0), mkNote(2), mkNote(1), mkNote(3) };
    buildCompressedTree(tree, drums, 4, 1.0f);
    formatOneLiner(tree, buf, sizeof(buf), true);
    std::printf("  drum glyphs: \"%s\"\n", buf);
    CHECK(std::strcmp(buf, "x - o *") == 0, "FoxDot drum glyphs 'x - o *'");
}

static void test_pool_safety() {
    PatternTree tree;
    uint32_t allocated = 0;
    for (int i = 0; i < 100; i++) {
        uint8_t idx = tree.allocNode(RED_NODE_NOTE, (int8_t)(i % 12));
        if (idx != RED_NO_NODE) allocated++;
    }
    CHECK(allocated == RED_MAX_TREE_NODES, "pool caps cleanly at MAX_TREE_NODES (64)");
}

int main() {
    std::printf("=== REDOUTABLE Phase 2 Tests ===\n");
    test_canonical_compression();
    test_triplets_and_quintuplets();
    test_wraparound_cycle();
    test_live_capture_and_legato();
    test_pool_safety();
    if (g_failures == 0) {
        std::printf("ALL PHASE 2 TESTS PASSED!\n");
        return 0;
    }
    std::printf("FAILED: %d errors\n", g_failures);
    return 1;
}
