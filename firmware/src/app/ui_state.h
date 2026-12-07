/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Shared UI state for all 10 intuitive views (v0.1.0). */
#pragma once
#include <stdint.h>

#ifndef RED_VERSION
#define RED_VERSION "0.1.0"
#endif

typedef enum {
    RED_VIEW_HOME  = 0,  /* Global Live Code Terminal (stack of 4 tracks + quick perf) */
    RED_VIEW_SEQ   = 1,  /* 4 Scenes A..D & 8-step Song Arranger */
    RED_VIEW_EDIT  = 2,  /* Active Track Pipeline [SRC > B1 > B2 > B3] + Snippets */
    RED_VIEW_DRAFT = 3,  /* Piano -> Code Draft Editor (Step / Live Capture) */
    RED_VIEW_ENV   = 4,  /* 32 Synth Voices / Drum Kits (8 per track) + Tone/Decay/Lvl */
    RED_VIEW_FX    = 5,  /* Stereo Cycle-Synced Delay, Master DJ Filter, Crush & Sends */
    RED_VIEW_LFO   = 6,  /* Cyclic LFO Modulator */
    RED_VIEW_ARP   = 7,  /* Instant Pattern / Arp Generator */
    RED_VIEW_GLO   = 8,  /* Global FoxDot Scale, Chord Progression, Lang & Flash Save */
    RED_VIEW_HELP  = 9   /* Built-in Bilingual ROM Help (8 cards, 0 B RAM) */
} red_view_t;

typedef struct {
    uint8_t  view;             /* red_view_t */
    uint8_t  prev_view;
    uint8_t  sel_track;        /* 0..3 */
    uint8_t  sel_slot;         /* 0=SRC, 1=B1, 2=B2, 3=B3 */
    uint8_t  song_edit_pos;    /* 0..7 in SEQ view */
    uint8_t  snippet_idx;      /* 0..RED_NUM_SNIPPETS-1 autocomplete cursor */
    uint32_t snippet_until_ms; /* shows live autocomplete suggestion banner */
    int8_t   piano_oct;        /* -2..+2 */
    uint8_t  help_page;        /* 0..RED_HELP_PAGES-1 */
    uint32_t prev_btn;
    uint32_t prev_keys;
    uint32_t sel_hold_ms;
    uint8_t  sel_long_fired;
    uint8_t  sel_combo_used;   /* 1 when SEL was used as SHIFT (e.g. SEL + BOT 1..8 Mute) */
    uint32_t saved_hash;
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
    }
    red_fx_cfg_t fx;
    red_fx_get(&fx);
    red_synth_set_fx(&fx, red_engine_get_bpm());
}

static void red_project_load(void)
{
    void *buf = plat_store_buf();
    int n = plat_store_load(OBJ_PROJ, buf, PLAT_STORE_MAX);
    if (n > 0 && red_state_load(buf, (uint32_t)n) == 0) {
        g_ui.saved_hash = red_state_hash();
        red_sync_synth_params();
    } else {
        g_ui.saved_hash = 0u;
    }
}

static int red_project_save(void)
{
    uint32_t h = red_state_hash();
    if (h == g_ui.saved_hash && g_ui.saved_hash != 0u) return 1;
    void *buf = plat_store_buf();
    uint32_t len = red_state_save(buf, PLAT_STORE_MAX);
    if (!len) return -1;
    int rc = plat_store_save(OBJ_PROJ, buf, len);
    if (rc == 0) g_ui.saved_hash = h;
    return rc;
}
