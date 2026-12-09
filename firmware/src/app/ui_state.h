/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Shared UI state for all 10 intuitive views (v0.1.0). */
#pragma once
#include <stdint.h>

#ifndef RED_VERSION
#define RED_VERSION "0.4.1"
#endif

#define RED_SAVE_SLOTS 8u
#define RED_CFG_MAGIC  0x47464352u   /* "RCFG" */

typedef enum {
    RED_VIEW_HOME     = 0,  /* Global Live Code Terminal (stack of 8 tracks + 24 packs) */
    RED_VIEW_SEQ      = 1,  /* 8 Scenes A..H & 16-step Song Arranger */
    RED_VIEW_EDIT     = 2,  /* EDIT 1/3: 6-block Pipeline [SRC > B1..B6] + ALGO Snippets */
    RED_VIEW_STEPEDIT = 3,  /* EDIT 2/3: In-place Step-by-Step Note Editor on preset SRC */
    RED_VIEW_DRAFT    = 4,  /* EDIT 3/3 & REC: 27-Key Piano -> Code Draft Editor */
    RED_VIEW_ENV      = 5,  /* ENV 1/2: 64 Voices/Math Formulas | ENV 2/2: Math Sculpt */
    RED_VIEW_FX       = 6,  /* FX 1/2: Delay/DJ/Crush | FX 2/2: Reverb/Chorus/Punch */
    RED_VIEW_LFO      = 7,  /* Cyclic LFO Modulator (6 targets) */
    RED_VIEW_ARP      = 8,  /* Instant Pattern / Arp Generator */
    RED_VIEW_GLO      = 9,  /* GLO 1/2: Tempo/Scale/Prog | GLO 2/2: System/Lang/Flash */
    RED_VIEW_HELP     = 10, /* Long-press GLO: Built-in Bilingual ROM Help (11 cards, 0 B RAM) */
    RED_VIEW_SAVE     = 11  /* Long-press SAVE: 8 project slots, save/load/overwrite */
} red_view_t;

typedef struct {
    uint8_t  view;             /* red_view_t */
    uint8_t  prev_view;
    uint8_t  sel_track;        /* 0..7 */
    uint8_t  sel_slot;         /* 0=SRC, 1..6=B1..B6 */
    uint8_t  step_cursor;      /* 0..7 in EDIT 2/3 Step Note Editor */
    uint8_t  env_page;         /* 0=1/2 Voices/Math, 1=2/2 Math Sculpt */
    uint8_t  fx_page;          /* 0=1/2 Delay/DJ/Crush, 1=2/2 Reverb/Chorus/Punch */
    uint8_t  glo_page;         /* 0=1/2 Tempo/Scale/Prog, 1=2/2 System/Lang/Flash */
    uint8_t  song_edit_pos;    /* 0..15 in SEQ view */
    uint8_t  snippet_idx;      /* 0..RED_NUM_SNIPPETS-1 autocomplete cursor */
    uint32_t snippet_until_ms; /* shows live autocomplete suggestion banner */
    int8_t   piano_oct;        /* -2..+2 */
    uint8_t  help_page;        /* 0..RED_HELP_PAGES-1 */
    uint32_t prev_btn;
    uint32_t prev_keys;
    uint32_t glo_hold_ms;
    uint8_t  glo_long_fired;
    uint8_t  sel_combo_used;   /* 1 when SEL was used as SHIFT */
    uint32_t saved_hash;
    int8_t   saved_slot;       /* slot matching saved_hash, -1 = working copy */
    uint8_t  save_slot;        /* quick-save target 0..7 */
    uint8_t  save_used;        /* bitmask of valid save slots */
    uint8_t  save_confirm;     /* slot armed for overwrite, 0xFF = none */
    uint8_t  save_delete;      /* slot armed for deletion, 0xFF = none */
    uint8_t  save_long_fired;  /* SAVE held long enough to open the slot menu */
    uint32_t save_confirm_until_ms;
    uint32_t save_delete_until_ms;
    uint32_t save_hold_ms;
    uint8_t  save_meta_bpm[RED_SAVE_SLOTS];
    uint8_t  save_meta_pack[RED_SAVE_SLOTS];
    uint8_t  save_meta_scene[RED_SAVE_SLOTS];
    uint32_t toast_until_ms;
    char     toast_msg[28];
    uint32_t sig_hdr;
    uint32_t sig_body;
    uint32_t sig_knobs;
    uint8_t  force_redraw;
} red_ui_t;

static red_ui_t g_ui;

static void red_ui_toast(const char *msg, uint32_t dur_ms)
{
    uint32_t i = 0;
    while (msg[i] && i + 1u < sizeof(g_ui.toast_msg)) {
        g_ui.toast_msg[i] = msg[i];
        i++;
    }
    g_ui.toast_msg[i] = '\0';
    g_ui.toast_until_ms = plat_ms() + dur_ms;
    g_ui.force_redraw = 1;
}

static void red_sync_synth_params(void)
{
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        red_synth_set_track(t, red_track_get_voice(t), red_track_get_tone(t),
                            red_track_get_decay(t), red_track_get_level(t));
        red_synth_set_track_math(t, (uint8_t)red_track_get_math_param(t, 0),
                                 (uint8_t)red_track_get_math_param(t, 1),
                                 red_track_get_math_param(t, 2),
                                 (uint8_t)red_track_get_math_param(t, 3));
    }
    red_fx_cfg_t fx;
    red_fx_get(&fx);
    red_synth_set_fx(&fx, red_engine_get_bpm());
}

typedef struct {
    uint32_t magic;
    uint8_t  slot;
    uint8_t  rsv[3];
} red_cfg_t;

static void red_cfg_save(uint8_t slot)
{
    red_cfg_t c;
    c.magic = RED_CFG_MAGIC;
    c.slot  = slot;
    c.rsv[0] = c.rsv[1] = c.rsv[2] = 0xFFu;
    (void)plat_store_save(OBJ_CFG, &c, sizeof c);
}

static uint8_t red_cfg_load(void)
{
    red_cfg_t c;
    if (plat_store_load(OBJ_CFG, &c, sizeof c) == (int)sizeof c &&
        c.magic == RED_CFG_MAGIC && c.slot < RED_SAVE_SLOTS)
        return c.slot;
    return 0u;
}

/* The "working" copy is what boots: quick SAVE keeps it in sync with the selected slot. */
static int red_project_store(void)
{
    void *buf = plat_store_buf();
    uint32_t len0 = red_state_save_part(0u, buf, PLAT_STORE_MAX);
    if (!len0) return -1;
    int rc0 = plat_store_save(OBJ_PROJ, buf, len0);
    if (rc0 != 0) return rc0;
    uint32_t len1 = red_state_save_part(1u, buf, PLAT_STORE_MAX);
    if (!len1) return -2;
    return plat_store_save(OBJ_BANKB, buf, len1);
}

static int red_slot_save(uint8_t slot)
{
    if (slot >= RED_SAVE_SLOTS) return -1;
    void *buf = plat_store_buf();
    uint32_t len0 = red_state_save_part(0u, buf, PLAT_STORE_MAX);
    if (!len0) return -1;
    int rc0 = plat_store_save(OBJ_SLOT_A(slot), buf, len0);
    if (rc0 != 0) return rc0;
    uint32_t len1 = red_state_save_part(1u, buf, PLAT_STORE_MAX);
    if (!len1) return -2;
    return plat_store_save(OBJ_SLOT_B(slot), buf, len1);
}

/* Delete = write a tiny tombstone through the normal A/B commit path: both parts
 * become invalid, so the slot reads EMPTY. A power cut after one part only hides
 * the slot (both parts must be valid), never resurrects half of it. */
static int red_slot_erase(uint8_t slot)
{
    if (slot >= RED_SAVE_SLOTS) return -1;
    uint8_t tomb = 0u;
    int rc = plat_store_save(OBJ_SLOT_A(slot), &tomb, 1u);
    if (rc != 0) return rc;
    rc = plat_store_save(OBJ_SLOT_B(slot), &tomb, 1u);
    if (rc != 0) return rc;
    if (g_ui.saved_slot == (int8_t)slot) g_ui.saved_slot = -1;
    if (g_ui.save_delete == slot) g_ui.save_delete = 0xFFu;
    return 0;
}

/* Save the live state to the selected slot and to the boot copy. Returns 0 saved,
 * 1 already there, < 0 flash/state error. */
static int red_save_current(uint8_t slot)
{
    uint32_t h = red_state_hash();
    if (h == g_ui.saved_hash && g_ui.saved_slot == (int8_t)slot) return 1;
    int rc = red_slot_save(slot);
    if (rc != 0) return rc;
    rc = red_project_store();
    if (rc != 0) return rc;
    g_ui.saved_hash = h;
    g_ui.saved_slot = (int8_t)slot;
    g_ui.save_slot  = slot;
    red_cfg_save(slot);
    return 0;
}

static int red_slot_load(uint8_t slot)
{
    if (slot >= RED_SAVE_SLOTS) return -1;
    void *buf = plat_store_buf();
    int n0 = plat_store_load(OBJ_SLOT_A(slot), buf, PLAT_STORE_MAX);
    if (n0 <= 0 || red_state_check_part(0u, buf, (uint32_t)n0) != 0) return -2;
    int n1 = plat_store_load(OBJ_SLOT_B(slot), buf, PLAT_STORE_MAX);
    if (n1 <= 0 || red_state_check_part(1u, buf, (uint32_t)n1) != 0) return -3;
    n0 = plat_store_load(OBJ_SLOT_A(slot), buf, PLAT_STORE_MAX);
    if (n0 <= 0 || red_state_load_part(0u, buf, (uint32_t)n0) != 0) return -4;
    n1 = plat_store_load(OBJ_SLOT_B(slot), buf, PLAT_STORE_MAX);
    if (n1 <= 0 || red_state_load_part(1u, buf, (uint32_t)n1) != 0) return -5;
    red_sync_synth_params();
    g_ui.saved_hash = red_state_hash();
    g_ui.saved_slot = (int8_t)slot;
    g_ui.save_slot  = slot;
    red_cfg_save(slot);
    (void)red_project_store();     /* the loaded slot becomes the next boot state */
    return 0;
}

/* Read every slot's header for the menu cards; only both-parts-valid slots count. */
static void red_slots_scan(void)
{
    g_ui.save_used = 0u;
    for (uint8_t s = 0; s < RED_SAVE_SLOTS; s++) {
        void *buf = plat_store_buf();
        uint16_t bpm = 0;
        uint8_t pack = 0, scene = 0;
        g_ui.save_meta_bpm[s] = 0;
        g_ui.save_meta_pack[s] = 0;
        g_ui.save_meta_scene[s] = 0;
        int n = plat_store_load(OBJ_SLOT_A(s), buf, PLAT_STORE_MAX);
        if (n <= 0 || red_state_peek_part0(buf, (uint32_t)n, &bpm, &pack, &scene) != 0)
            continue;
        n = plat_store_load(OBJ_SLOT_B(s), buf, PLAT_STORE_MAX);
        if (n <= 0 || red_state_check_part(1u, buf, (uint32_t)n) != 0)
            continue;
        g_ui.save_used |= (uint8_t)(1u << s);
        g_ui.save_meta_bpm[s] = (uint8_t)(bpm > 240u ? 240u : bpm);
        g_ui.save_meta_pack[s] = pack;
        g_ui.save_meta_scene[s] = scene;
    }
}

static void red_project_load(void)
{
    g_ui.save_slot = red_cfg_load();
    g_ui.saved_slot = -1;
    void *buf = plat_store_buf();
    int n0 = plat_store_load(OBJ_PROJ, buf, PLAT_STORE_MAX);
    if (n0 > 0 && red_state_load_part(0u, buf, (uint32_t)n0) == 0) {
        int n1 = plat_store_load(OBJ_BANKB, buf, PLAT_STORE_MAX);
        if (n1 > 0) (void)red_state_load_part(1u, buf, (uint32_t)n1);
        g_ui.saved_hash = red_state_hash();
        red_sync_synth_params();
    } else {
        g_ui.saved_hash = 0u;
    }
}


