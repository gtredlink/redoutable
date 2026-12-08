/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE v0.2.0 core unit tests. */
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

static void test_clean_blank_boot_and_autoseed() {
    red_engine_init();
    CHECK(red_pack_get_active() == 0, "boots on pack 0 (INIT)");
    CHECK(red_engine_get_prog() == RED_PROG_OFF, "boots with chord progression OFF");
    CHECK(red_engine_is_playing() == 0, "boots stopped & silent");
    CHECK(red_track_is_empty(0) == 1, "T1 is cleanly empty at boot");

    /* TEST audition works even on an empty track while PLAY is stopped! */
    red_engine_trigger_test(0, 0);
    CHECK(red_engine_is_testing() == 1, "TEST starts even when stopped");
    red_note_event_t ev[RED_MAX_EVENTS];
    uint32_t total = 0;
    for (uint32_t s = 0; s < 100000; s += 256) {
        total += red_engine_advance(256, 44100.0f, ev, RED_MAX_EVENTS);
    }
    CHECK(total >= 2u, "TEST emitted audio events on empty track");
    CHECK(red_engine_is_testing() == 0, "TEST auto-stopped cleanly after 1 cycle");
    CHECK(red_track_is_empty(0) == 1, "TEST did not mutate empty track");

    /* Auto-seed activates when applying a function on an empty track */
    CHECK(red_track_ensure_seed(0) == 1, "ensure_seed seeds empty track");
    CHECK(red_track_is_empty(0) == 0, "T1 now has starter motif");
    CHECK(red_track_ensure_seed(0) == 0, "second ensure_seed is a no-op");
}

static void test_6blocks_strudel_and_stepedit() {
    red_engine_init();
    red_pack_load(1); /* CYBER */
    CHECK(RED_NUM_BLOCKS == 12u, "dynamic chain supports up to 12 blocks per track");
    CHECK(red_track_active_block_count(0) == 0u && red_track_active_block_count(1) == 1u,
          "active block count tracks dynamic slots cleanly");

    /* Chain 8 blocks across B1..B8 on T2 and verify dynamic count */
    red_snippet_apply(1, 0, 13); /* .jux(5TH) */
    red_snippet_apply(1, 1, 17); /* .ply(3) */
    red_snippet_apply(1, 2, 9);  /* .chd(TRI) */
    red_snippet_apply(1, 3, 21); /* .iter(4) */
    red_snippet_apply(1, 7, 45); /* B8: .gat(0.25) */
    CHECK(red_track_active_block_count(1) == 8u, "dynamic active block count grows to B8");
    red_block_set_type(1, 7, RED_BLK_NONE);
    CHECK(red_track_active_block_count(1) == 4u, "dynamic active block count shrinks back when B8 cleared");

    char code[96];
    red_track_format_code(1, code, sizeof(code), nullptr, nullptr);
    std::printf("  6-BLK T2: %s\n", code);
    CHECK(std::strstr(code, ".jux(5th)") != nullptr, "formats .jux(5th)");
    CHECK(std::strstr(code, ".ply(3)") != nullptr, "formats .ply(3)");
    CHECK(std::strstr(code, ".chd(tri)") != nullptr, "formats .chd(tri)");
    CHECK(std::strstr(code, ".iter(4)") != nullptr, "formats .iter(4)");

    /* Test expanded parameter ranges: DEGRADE 4x/8x, EUC 13/32, PLY 8x */
    red_block_set_type(0, 0, RED_BLK_DEGRADE);
    red_block_adjust_param(0, 0, 0, 4); /* index 4 (1x) + 4 = 8 (4x!) */
    char spd_s[12];
    red_block_format_param(0, 0, 0, spd_s, sizeof(spd_s));
    CHECK(std::strcmp(spd_s, "4x") == 0, "DEGRADE supports 4x speed");
    red_block_adjust_param(0, 0, 0, 2); /* index 10 = 8x! */
    red_block_format_param(0, 0, 0, spd_s, sizeof(spd_s));
    CHECK(std::strcmp(spd_s, "8x") == 0, "DEGRADE supports up to 8x speed");
    red_track_format_code(0, code, sizeof(code), nullptr, nullptr);
    CHECK(std::strstr(code, ".fast(8)") != nullptr, "formats .fast(8)");

    red_block_set_type(0, 1, RED_BLK_EUC);
    red_block_adjust_param(0, 1, 1, 24); /* 8 + 24 = 32 steps */
    red_block_adjust_param(0, 1, 0, 8);  /* 5 + 8 = 13 pulses */
    CHECK(red_block_get_param(0, 1, 0) == 13 && red_block_get_param(0, 1, 1) == 32, "EUC supports up to 32 steps");

    /* Test all 8 new v0.3.0 blocks: CHUNK, FILL, ECHO, ARP (chained after CHORD!), MASK, ADD, WALK, GATE */
    CHECK(RED_BLK_COUNT == 17u && RED_NUM_SNIP_CATS == 12u && RED_NUM_SNIPPETS == 49u,
          "16 block types + 48 ALGO recipes across 12 categories");

    red_snippet_apply(2, 0, 9);  /* T3 B1: .chd(TRI) */
    red_snippet_apply(2, 1, 37); /* T3 B2: .arp(UP,16) — arpeggiates the CHORD! */
    red_snippet_apply(2, 2, 33); /* T3 B3: .ech(3,1/8) */
    red_snippet_apply(2, 3, 41); /* T3 B4: .add(EPIC) */
    red_snippet_apply(2, 4, 43); /* T3 B5: .wlk(25%) */
    red_snippet_apply(2, 5, 47); /* T3 B6: .dyn(CRES) */
    red_track_format_code(2, code, sizeof(code), nullptr, nullptr);
    std::printf("  v0.3.0 T3: %s\n", code);
    CHECK(std::strstr(code, ".arp(up)") != nullptr && std::strstr(code, ".ech(3,1/8)") != nullptr &&
          std::strstr(code, ".wlk(25)") != nullptr && std::strstr(code, ".dyn(crs)") != nullptr,
          "formats CHORD+ARP+ECHO+ADD+WALK+GATE pipeline");

    red_snippet_apply(3, 0, 25); /* T4 B1: .chk(4,rev) */
    red_snippet_apply(3, 1, 29); /* T4 B2: .fil(4,r4) */
    red_snippet_apply(3, 2, 39); /* T4 B3: .msk(CLAV) */
    red_engine_trigger_test(3, 0);
    CHECK(red_engine_test_cycles() == 2u, "TEST auto-uses 2 cycles for FILL block");
    red_engine_stop_test();

    /* Run 2 cycles and verify rich CHORD->ARP + ECHO + CHUNK + FILL + MASK event output */
    red_engine_set_playing(1);
    red_note_event_t ev[RED_MAX_EVENTS];
    uint32_t t2_ev = 0, t3_ev = 0, t4_ev = 0;
    for (uint32_t s = 0; s < 160000; s += 256) {
        uint32_t n = red_engine_advance(256, 44100.0f, ev, RED_MAX_EVENTS);
        for (uint32_t i = 0; i < n; i++) {
            if (ev[i].track == 1u) t2_ev++;
            else if (ev[i].track == 2u) t3_ev++;
            else if (ev[i].track == 3u) t4_ev++;
        }
    }
    CHECK(t2_ev >= 12u, "JUX+PLY+CHORD+ITER generates rich polyphonic events");
    CHECK(t3_ev >= 16u, "CHORD+ARP+ECHO+ADD+WALK+GATE generates live arpeggiated echoes");
    CHECK(t4_ev >= 4u,  "CHUNK+FILL+MASK generates masked drum fills");

    /* In-place Step Note Editor (EDIT 2/3) */
    red_stepedit_sync(0);
    CHECK(red_stepedit_len() == 8u, "step editor unpacks 8 steps");
    int8_t aud = red_stepedit_set_note(0, 2, 5);
    CHECK(aud > 0, "step editor writes degree 5 and returns audition MIDI note");
    uint8_t ty = 0, vel = 0; int8_t val = 0;
    red_stepedit_get(2, &ty, &val, &vel);
    CHECK(ty == RED_NODE_NOTE && val == 5, "step 3 updated to degree 5");
}

static void test_25_packs_64_voices_and_v4_persist() {
    red_engine_init();
    /* Verify all 13 Pack Categories and 73 Packs (INIT + 72 genres across 12 styles x 6!) */
    CHECK(RED_NUM_PACK_CATS == 13u && RED_NUM_PACKS == 73u, "72 genre packs across 12 styles + INIT");
    for (uint8_t c = 0; c < RED_NUM_PACK_CATS; c++) {
        uint8_t first = red_pack_first_in_cat(c);
        CHECK(red_pack_cat(first) == c, "pack category jump matches");
    }
    for (uint8_t p = 0; p < RED_NUM_PACKS; p++) {
        red_pack_load(p);
        CHECK(red_pack_get_active() == p, "all 73 packs load cleanly");
    }
    /* Verify SPACE/BERLIN (#61) loads dual blocks CHORD + ARP on T2! */
    red_pack_load(61);
    CHECK(red_block_get_type(1, 0) == RED_BLK_CHORD && red_block_get_type(1, 1) == RED_BLK_ARP,
          "BERLIN pack chains CHORD + ARP on T2 automatically");
    /* Verify MODUL/TURING (#43) uses Math Formula voice WaveF (>= 8) + WALK */
    red_pack_load(43);
    CHECK(red_track_get_voice(0) >= 8u && red_block_get_type(1, 0) == RED_BLK_WALK,
          "TURING pack uses Math Formula engine + Turing WALK");

    /* Verify all 12 Snippet Categories and 49 Snippets */
    for (uint8_t c = 0; c < RED_NUM_SNIP_CATS; c++) {
        uint8_t first = red_snippet_first_in_cat(c);
        CHECK(red_snippet_cat(first) == c, "snippet category jump matches");
    }

    /* Load DUB (pack 13), test all 8 scenes A..H, 12-block persistence & dual-object v6 Flash save */
    red_pack_load(13);
    CHECK(RED_NUM_SCENES == 8u && RED_SONG_LEN == 16u, "8 scenes A..H and 16-step song chain");
    red_scene_select(6); /* Scene G Peak */
    red_track_set_mute(4, 1); /* Mute T5 only on Scene G */
    red_scene_select(1); /* Back to Scene B */
    CHECK(red_track_is_muted(4) == 1, "Scene B keeps its own muteMask");
    red_scene_select(7); /* Scene H Outro */
    CHECK(red_track_is_muted(0) == 1 && red_track_is_muted(5) == 0, "Scene H keeps its own muteMask");
    red_scene_select(6);
    CHECK(red_track_is_muted(4) == 1 && red_track_is_muted(0) == 0, "Scene G retained custom mute on T5");

    red_synth_param_adjust(0, 0, 8); /* Switch T1 to Math Formula WaveF */
    red_math_param_adjust(0, 0, 6);
    red_math_param_adjust(0, 1, 8);
    red_snippet_apply(0, 2, 25); /* CHUNK on T1 B3 */
    red_snippet_apply(0, 9, 44); /* WALK LOCK on T1 B10 (tests > 8 blocks in v6!) */
    red_fx_adjust(1, 4); /* Delay div up to 1/2 */
    red_fx_adjust(4, 5); /* Reverb Mix */
    red_fx_adjust(6, 4); /* Chorus */
    red_engine_set_lang(0);
    uint32_t h1 = red_state_hash();

    uint8_t buf0[3840], buf1[3840];
    uint32_t len0 = red_state_save_part(0, buf0, sizeof(buf0));
    uint32_t len1 = red_state_save_part(1, buf1, sizeof(buf1));
    std::printf("  persist v6 dual-slot (8trk x 8scn x 12blk + Math + FX): P0=%u B, P1=%u B (max 3840 B each)\n",
                (unsigned)len0, (unsigned)len1);
    CHECK(len0 > 100u && len0 <= 3840u, "part 0 (globals + A..D) fits in OBJ_PROJ");
    CHECK(len1 > 100u && len1 <= 3840u, "part 1 (E..H) fits in OBJ_BANKB");
    CHECK(red_state_check_part(0, buf0, len0) == 0, "slot part 0 header is valid");
    CHECK(red_state_check_part(1, buf1, len1) == 0, "slot part 1 header is valid");
    {
        uint16_t pbpm = 0;
        uint8_t ppack = 255, pscene = 255;
        CHECK(red_state_peek_part0(buf0, len0, &pbpm, &ppack, &pscene) == 0,
              "slot metadata peek succeeds");
        CHECK(pbpm > 0u && ppack == red_pack_get_active() && pscene == red_scene_get_active(),
              "slot metadata reports pack, scene and BPM");
    }

    red_engine_init();
    CHECK(red_state_load_part(0, buf0, len0) == 0, "v6 part 0 reload succeeds");
    CHECK(red_state_load_part(1, buf1, len1) == 0, "v6 part 1 reload succeeds");
    CHECK(red_engine_get_lang() == 0 && red_track_get_voice(0) >= 8u, "Math Formula voice & lang restored");
    CHECK(red_block_get_type(0, 9) == RED_BLK_WALK, "B10 block restored across Flash v6 16-bit bmask");
    CHECK(red_scene_get_active() == 6 && red_track_is_muted(4) == 1, "Scene G & mute restored across Flash v6");
    CHECK(red_state_hash() == h1, "FNV-1a hash identical after full v6 dual-part roundtrip");
}

int main() {
    std::printf("=== REDOUTABLE v0.2.0 Core Tests ===\n");
    test_clean_blank_boot_and_autoseed();
    test_6blocks_strudel_and_stepedit();
    test_25_packs_64_voices_and_v4_persist();
    if (g_failures == 0) {
        std::printf("ALL v0.2.0 CORE TESTS PASSED!\n");
        return 0;
    }
    std::printf("FAILED: %d errors\n", g_failures);
    return 1;
}
