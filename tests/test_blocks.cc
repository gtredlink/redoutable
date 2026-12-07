/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE v0.1.0 core unit tests. */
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

static void test_clean_blank_boot() {
    red_engine_init();
    CHECK(red_pack_get_active() == 0, "boots on pack 0 (INIT)");
    CHECK(red_engine_get_prog() == RED_PROG_OFF, "boots with chord progression OFF");
    CHECK(red_engine_is_playing() == 0, "boots stopped & silent");
    char code[64];
    red_track_format_code(0, code, sizeof(code), nullptr, nullptr);
    CHECK(std::strcmp(code, "bas(\"~\")") == 0, "track 1 starts cleanly blank bas(\"~\")");
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        for (uint8_t b = 0; b < RED_NUM_BLOCKS; b++) {
            CHECK(red_block_get_type(t, b) == RED_BLK_NONE, "no pre-applied blocks at boot");
        }
    }
}

static void test_packs_code_and_snippets() {
    red_engine_init();
    /* Load Pack 1 (CYBER) and verify all 8 tracks & global chain */
    red_pack_load(1);
    char code[96];
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        red_track_format_code(t, code, sizeof(code), nullptr, nullptr);
        std::printf("  CYBER T%u: %s\n", (unsigned)(t + 1), code);
    }
    red_format_global_chain(code, sizeof(code));
    std::printf("  GLOBAL  : %s\n", code);
    CHECK(std::strstr(code, "i-VI-III-VII") != nullptr, "CYBER pack activates i-VI-III-VII");

    /* Apply autocomplete snippet .euc(3,8) on T1 B1 */
    red_snippet_apply(0, 0, 2);
    CHECK(red_block_get_type(0, 0) == RED_BLK_EUC && red_block_get_param(0, 0, 0) == 3,
          "snippet .euc(3,8) applied cleanly");

    /* Verify all 9 packs (0:INIT + 1..8 genres) load cleanly */
    for (uint8_t p = 0; p < RED_NUM_PACKS; p++) {
        red_pack_load(p);
        CHECK(red_pack_get_active() == p, "pack active matches");
    }
}

static void test_scenes_song_and_arp() {
    red_engine_init();
    red_pack_load(1); /* CYBER */
    red_song_set_bars_idx(0); /* 1 cycle per scene */
    red_song_set_enabled(1);
    red_engine_set_bpm(120.0f);
    red_engine_set_playing(1);
    CHECK(red_scene_get_active() == 0, "song starts on Scene A");

    red_note_event_t ev[RED_MAX_EVENTS];
    for (uint32_t s = 0; s < 90000; s += 256) {
        red_engine_advance(256, 44100.0f, ev, RED_MAX_EVENTS);
    }
    CHECK(red_scene_get_active() == 1, "song auto-advanced to Scene B after 1 cycle");

    red_arp_open(1);
    red_arp_adjust(0, 2);
    char prev[64];
    red_arp_format_preview(prev, sizeof(prev));
    CHECK(prev[0] != '\0', "ARP produces valid pattern");
    red_arp_commit();
    CHECK(red_track_has_pending(1) == 1, "ARP hot-swap queued while playing");
}

static void test_compact_v3_persistence() {
    red_engine_init();
    red_pack_load(4); /* DUB */
    red_engine_set_lang(0);
    red_fx_adjust(0, 4);
    red_lfo_adjust(2, 6);
    uint32_t h1 = red_state_hash();

    uint8_t buf[3840];
    uint32_t len = red_state_save(buf, sizeof(buf));
    std::printf("  persist v3 (4 scenes x 8 tracks + song + FX + LFO): %u B / 3840 B\n", (unsigned)len);
    CHECK(len > 100u && len <= 3840u, "compact v3 blob fits in PLAT_STORE_MAX");

    red_engine_init();
    CHECK(red_state_load(buf, len) == 0, "v3 reload succeeds");
    CHECK(red_engine_get_lang() == 0 && red_engine_get_prog() == RED_PROG_MINOR, "DUB prog & lang restored");
    CHECK(red_state_hash() == h1, "FNV-1a hash identical after full 8-track roundtrip");
}

int main() {
    std::printf("=== REDOUTABLE v0.1.0 Core Tests ===\n");
    test_clean_blank_boot();
    test_packs_code_and_snippets();
    test_scenes_song_and_arp();
    test_compact_v3_persistence();
    if (g_failures == 0) {
        std::printf("ALL v0.1.0 CORE TESTS PASSED!\n");
        return 0;
    }
    std::printf("FAILED: %d errors\n", g_failures);
    return 1;
}
