/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE Phase 3 pipeline & blocks unit tests. */
#include <cstdio>
#include <cstring>
#include "engine_bridge.h"
#include "blocks.h"

using namespace red;

static int g_failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        std::printf("FAIL [%s:%d]: %s\n", __FILE__, __LINE__, (msg)); \
        g_failures++; \
    } \
} while (0)

static void test_euclid_patterns() {
    /* Classic E(5,8) Cinquillo: 5 pulses in 8 steps */
    int hits = 0;
    for (uint32_t s = 0; s < 8; s++) {
        if (euclidHit(s, 5, 8, 0)) hits++;
    }
    CHECK(hits == 5, "E(5,8) must have exactly 5 pulses");

    /* Classic E(3,8) Tresillo: 3 pulses in 8 steps, beat 0 is a pulse */
    hits = 0;
    for (uint32_t s = 0; s < 8; s++) {
        if (euclidHit(s, 3, 8, 0)) hits++;
    }
    CHECK(hits == 3 && euclidHit(0, 3, 8, 0), "E(3,8) has 3 pulses starting at step 0");

    /* Rotation shifts beat 0 to beat 1 */
    CHECK(!euclidHit(0, 1, 4, 1) && euclidHit(1, 1, 4, 1), "E(1,4,rot=1) fires at step 1");
}

static void test_scales() {
    /* C Minor (root=0, MIN, oct=4): deg 0=C4(60), deg 2=Eb4(63), deg 4=G4(67) */
    CHECK(red_scale_degree_to_midi(0, 0, RED_SCALE_MIN, 4) == 60, "C4 = 60");
    CHECK(red_scale_degree_to_midi(2, 0, RED_SCALE_MIN, 4) == 63, "Eb4 = 63");
    CHECK(red_scale_degree_to_midi(4, 0, RED_SCALE_MIN, 4) == 67, "G4 = 67");
    CHECK(red_scale_degree_to_midi(-1, 0, RED_SCALE_MIN, 4) == 58, "Bb3 = 58");
}

static void test_default_groove_and_oneliners() {
    red_engine_init();
    char line[96];
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        red_track_format_line(t, line, sizeof(line), nullptr, nullptr);
        std::printf("  T%u: %s\n", (unsigned)(t + 1), line);
    }
    red_track_format_line(1, line, sizeof(line), nullptr, nullptr);
    CHECK(std::strcmp(line, "0 2 [4 5] ~ | EUC 5/8 | EV4 REV") == 0,
          "Track 2 default one-liner matches '0 2 [4 5] ~ | EUC 5/8 | EV4 REV'");

    red_track_format_line(3, line, sizeof(line), nullptr, nullptr);
    CHECK(std::strcmp(line, "x - o [- *] | EV4 F2") == 0,
          "Track 4 default drum one-liner matches 'x - o [- *] | EV4 F2'");
}

static void test_engine_playback_and_hotswap() {
    red_engine_init();
    red_engine_set_bpm(120.0f);
    red_engine_set_playing(1);

    /* Advance 1 full cycle (2.0 seconds at 120 BPM = 88200 samples at 44100 Hz) */
    uint32_t counts[4] = {0, 0, 0, 0};
    red_note_event_t ev[RED_MAX_EVENTS];
    const uint32_t BLK = 256;
    for (uint32_t s = 0; s < 88200; s += BLK) {
        uint32_t n = red_engine_advance(BLK, 44100.0f, ev, RED_MAX_EVENTS);
        for (uint32_t i = 0; i < n; i++) {
            if (ev[i].track < 4) counts[ev[i].track]++;
        }
    }
    std::printf("  1-cycle events: T1=%u T2=%u T3=%u T4=%u (cycle=%u)\n",
                counts[0], counts[1], counts[2], counts[3], red_engine_get_cycle());
    CHECK(counts[0] >= 3, "T1 Bass fired at least 3 notes");
    CHECK(counts[1] >= 3, "T2 Pluck (EUC 5/8) fired at least 3 notes");
    CHECK(counts[3] >= 5, "T4 Drums fired at least 5 hits");

    /* Test Sonic Pi live_loop hot-swap on Track 0 while playing */
    red_draft_begin(0, 1); /* Step-Capture on T1 */
    red_draft_step_note(60, 110);
    red_draft_step_note(67, 110);
    red_draft_commit();
    CHECK(red_track_has_pending(0) == 1, "pending hot-swap queued while playing");

    /* Advance another full cycle to cross cycle boundary */
    for (uint32_t s = 0; s < 88200; s += BLK) {
        red_engine_advance(BLK, 44100.0f, ev, RED_MAX_EVENTS);
    }
    CHECK(red_track_has_pending(0) == 0, "hot-swap applied cleanly at cycle boundary");
}

static void test_persistence_roundtrip() {
    red_engine_init();
    red_engine_set_bpm(134.5f);
    red_engine_set_global_scale(7, RED_SCALE_DOR);
    red_engine_set_lang(0);
    red_engine_set_drive(55);
    red_track_adjust_src_param(1, 2, 4); /* tone +20 */
    uint32_t h1 = red_state_hash();

    uint8_t buf[3840];
    uint32_t len = red_state_save(buf, sizeof(buf));
    std::printf("  persist blob: %u B / 3840 B\n", (unsigned)len);
    CHECK(len > 0 && len <= 3840u, "persist blob fits in PLAT_STORE_MAX");

    /* Re-init and reload */
    red_engine_init();
    CHECK(red_state_load(buf, len) == 0, "state reload succeeds");
    CHECK(red_engine_get_global_root() == 7 && red_engine_get_global_scale() == RED_SCALE_DOR,
          "global scale restored");
    CHECK(red_engine_get_lang() == 0 && red_engine_get_drive() == 55, "lang & drive restored");
    CHECK(red_state_hash() == h1, "FNV-1a hash identical after roundtrip");
}

int main() {
    std::printf("=== REDOUTABLE Phase 3 Tests ===\n");
    test_euclid_patterns();
    test_scales();
    test_default_groove_and_oneliners();
    test_engine_playback_and_hotswap();
    test_persistence_roundtrip();
    if (g_failures == 0) {
        std::printf("ALL PHASE 3 TESTS PASSED!\n");
        return 0;
    }
    std::printf("FAILED: %d errors\n", g_failures);
    return 1;
}
