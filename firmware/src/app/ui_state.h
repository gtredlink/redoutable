/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Shared UI state between ui_input.c and ui_draw.c. */
#pragma once
#include <stdint.h>

#ifndef RED_VERSION
#define RED_VERSION "0.0.1"
#endif

typedef enum {
    RED_VIEW_MAIN  = 0,
    RED_VIEW_DRAFT = 1,
    RED_VIEW_GLO   = 2,
    RED_VIEW_HELP  = 3
} red_view_t;

typedef struct {
    uint8_t  view;             /* red_view_t */
    uint8_t  prev_view;        /* view to return to when closing HELP */
    uint8_t  sel_track;        /* 0..3 */
    uint8_t  sel_slot;         /* 0=SRC, 1=B1, 2=B2, 3=B3 */
    int8_t   piano_oct;        /* -2..+2 octave shift for mini-keyboard */
    uint8_t  help_page;        /* 0..RED_HELP_PAGES-1 */
    uint32_t prev_btn;
    uint32_t prev_keys;
    uint32_t sel_hold_ms;      /* long-press SEL -> ROM Help */
    uint8_t  sel_long_fired;
    uint32_t saved_hash;       /* last saved FNV-1a hash (avoid redundant Flash erase) */
    uint32_t toast_until_ms;
    char     toast_msg[28];
    /* Dirty-check signatures (avoid wasted 60 Hz SPI transfers) */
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
        red_synth_set_track_params(t, red_track_get_tone(t), red_track_get_level(t));
    }
    red_synth_set_drive(red_engine_get_drive());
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
    if (h == g_ui.saved_hash && g_ui.saved_hash != 0u) {
        return 1; /* already clean, skip Flash erase */
    }
    void *buf = plat_store_buf();
    uint32_t len = red_state_save(buf, PLAT_STORE_MAX);
    if (!len) return -1;
    int rc = plat_store_save(OBJ_PROJ, buf, len);
    if (rc == 0) {
        g_ui.saved_hash = h;
    }
    return rc;
}
