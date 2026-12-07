/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Input handling, Piano -> Code Draft Editor, ROM Help & LED feedback. */

static void ui_init(void)
{
    memset(&g_ui, 0, sizeof(g_ui));
    g_ui.view      = RED_VIEW_MAIN;
    g_ui.sel_track = 1; /* Start on T2 (Pluck: 0 2 [4 5] ~ | EUC 5/8 | EV4 REV) */
    g_ui.sel_slot  = 1; /* B1 (EUC) ready for immediate K1-K4 tweaking */
    g_ui.piano_oct = 0;
    g_ui.force_redraw = 1;
    palette_set(2);
    red_sync_synth_params();
    lcd_fill(0, 0, 240, 240, R_BG);
    lcd_sync();
}

static void ui_open_help(void)
{
    if (g_ui.view == RED_VIEW_HELP) {
        g_ui.view = g_ui.prev_view;
    } else {
        g_ui.prev_view = g_ui.view;
        g_ui.view = RED_VIEW_HELP;
    }
    g_ui.force_redraw = 1;
}

static void ui_audition_note(uint8_t trk, int8_t midi_note)
{
    uint32_t f = irq_save();
    if (trk == 3u) {
        int d = (midi_note - 53) % 4;
        if (d < 0) d += 4;
        red_synth_trigger(3u, (int8_t)d, 110u, 0.25f);
    } else {
        red_synth_trigger(trk, midi_note, 105u, 0.30f);
    }
    irq_restore(f);
}

static void ui_input_only(void)
{
    uint32_t now  = plat_ms();
    uint32_t btn  = plat_buttons();
    uint32_t keys = plat_keys();
    uint32_t rise_btn  = btn & ~g_ui.prev_btn;
    uint32_t fall_btn  = ~btn & g_ui.prev_btn;
    uint32_t rise_keys = keys & ~g_ui.prev_keys;
    g_ui.prev_btn  = btn;
    g_ui.prev_keys = keys;

    int fr = (red_engine_get_lang() != 0);

    /* ---- Global transport: PLAY works from any view ---- */
    if (rise_btn & (1u << B_PLAY)) {
        uint32_t f = irq_save();
        red_engine_set_playing(!red_engine_is_playing());
        irq_restore(f);
        g_ui.force_redraw = 1;
    }

    /* ---- Long-press SEL (>= 450 ms): toggle ROM Help from anywhere ---- */
    if (rise_btn & (1u << B_SEL)) {
        g_ui.sel_hold_ms = now;
        g_ui.sel_long_fired = 0;
    }
    if ((btn & (1u << B_SEL)) && !g_ui.sel_long_fired && (now - g_ui.sel_hold_ms >= 450u)) {
        g_ui.sel_long_fired = 1;
        ui_open_help();
    }
    int sel_short = ((fall_btn & (1u << B_SEL)) && !g_ui.sel_long_fired);

    /* ---- ARP button: direct toggle for ROM Help ---- */
    if (rise_btn & (1u << B_ARP)) {
        ui_open_help();
    }

    /* ---- ALGO encoder: always BPM (40..240) ---- */
    {
        int32_t d = plat_enc(EN_ALGO);
        if (d) {
            uint32_t f = irq_save();
            red_engine_set_bpm(red_engine_get_bpm() + (float)d);
            irq_restore(f);
        }
    }

    /* ==================== HELP VIEW ==================== */
    if (g_ui.view == RED_VIEW_HELP) {
        int32_t ds = plat_enc(EN_SELECT);
        if (ds || (rise_btn & (1u << B_OCTUP)) || (rise_btn & (1u << B_OCTDN))) {
            int delta = ds ? (ds > 0 ? 1 : -1) : ((rise_btn & (1u << B_OCTUP)) ? 1 : -1);
            int p = (int)g_ui.help_page + delta;
            if (p < 0) p = (int)RED_HELP_PAGES - 1;
            if (p >= (int)RED_HELP_PAGES) p = 0;
            g_ui.help_page = (uint8_t)p;
        }
        int32_t dk1 = plat_enc(EN_K1);
        if (dk1) {
            red_engine_set_lang(dk1 > 0 ? 1u : 0u);
        }
        if ((rise_btn & (1u << B_HOME)) || sel_short) {
            g_ui.view = g_ui.prev_view;
            g_ui.force_redraw = 1;
        }
        /* Consume other encoders so they don't accumulate */
        (void)plat_enc(EN_PRESET);
        (void)plat_enc(EN_K2); (void)plat_enc(EN_K3); (void)plat_enc(EN_K4);
        return;
    }

    /* ==================== DRAFT VIEW (Piano -> Code) ==================== */
    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di;
        red_draft_get_info(&di);

        /* HOME: cancel draft */
        if (rise_btn & (1u << B_HOME)) {
            red_draft_cancel();
            g_ui.view = RED_VIEW_MAIN;
            red_ui_toast(fr ? "ANNULE" : "CANCELLED", 900);
            return;
        }
        /* SAVE: commit draft (Sonic Pi quantized hot-swap at next cycle if playing) */
        if (rise_btn & (1u << B_SAVE)) {
            uint32_t f = irq_save();
            red_draft_commit();
            irq_restore(f);
            g_ui.view = RED_VIEW_MAIN;
            red_ui_toast(red_engine_is_playing()
                             ? (fr ? "SWAP AU CYCLE!" : "SWAP NEXT CYC!")
                             : (fr ? "MOTIF APPLIQUE" : "PATTERN APPLIED"),
                         1100);
            return;
        }
        /* OCT- / OCT+ shift piano octave */
        if (rise_btn & (1u << B_OCTDN)) {
            if (g_ui.piano_oct > -2) g_ui.piano_oct--;
        }
        if (rise_btn & (1u << B_OCTUP)) {
            if (g_ui.piano_oct < 2) g_ui.piano_oct++;
        }
        /* Step-Capture specific shortcuts */
        if (di.active == 1) {
            if (sel_short) red_draft_step_rest();
            if (rise_btn & (1u << B_ENV)) red_draft_step_hold();
            if (rise_btn & (1u << B_GLO)) red_draft_step_undo();
            if (rise_btn & (1u << B_FX))  red_draft_live_clear();
        } else if (di.active == 2) {
            if (rise_btn & (1u << B_GLO)) red_draft_live_undo();
            if (rise_btn & (1u << B_FX))  red_draft_live_clear();
        }

        /* K1..K4: Grid, Cycles, Mode (Rel/Abs), Legato */
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) red_draft_adjust_knob(k, d);
        }
        (void)plat_enc(EN_SELECT);
        (void)plat_enc(EN_PRESET);

        /* Mini-keyboard = full 27-key Piano -> Code capture + live audition! */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (rise_keys & (1u << k)) {
                    int m = 53 + (int)k + (int)g_ui.piano_oct * 12;
                    if (m < 24) m = 24;
                    if (m > 108) m = 108;
                    ui_audition_note(di.track, (int8_t)m);
                    if (di.active == 1) {
                        red_draft_step_note((int8_t)m, 110u);
                    } else if (di.active == 2) {
                        red_draft_live_record((int8_t)m, 110u, 0.125f);
                    }
                }
            }
        }
        return;
    }

    /* ==================== GLOBAL VIEW ==================== */
    if (g_ui.view == RED_VIEW_GLO) {
        if (rise_btn & (1u << B_HOME)) {
            g_ui.view = RED_VIEW_MAIN;
            g_ui.force_redraw = 1;
            return;
        }
        if (rise_btn & (1u << B_SAVE)) {
            int rc = red_project_save();
            if (rc == 0)      red_ui_toast(fr ? "SAUVE FLASH OK" : "SAVED TO FLASH", 1200);
            else if (rc == 1) red_ui_toast(fr ? "DEJA SAUVEGARDE" : "ALREADY SAVED", 900);
            else              red_ui_toast(fr ? "ERR FLASH SAVE" : "FLASH SAVE ERR", 1200);
        }
        int32_t d0 = plat_enc(EN_K1);
        if (d0) {
            int r = ((int)red_engine_get_global_root() + d0) % 12;
            if (r < 0) r += 12;
            red_engine_set_global_scale((uint8_t)r, red_engine_get_global_scale());
        }
        int32_t d1 = plat_enc(EN_K2);
        if (d1) {
            int s = ((int)red_engine_get_global_scale() + d1) % (int)RED_SCALE_COUNT;
            if (s < 0) s += (int)RED_SCALE_COUNT;
            red_engine_set_global_scale(red_engine_get_global_root(), (uint8_t)s);
        }
        int32_t d2 = plat_enc(EN_K3);
        if (d2) {
            red_engine_set_lang(d2 > 0 ? 1u : 0u);
        }
        int32_t d3 = plat_enc(EN_K4);
        if (d3) {
            int drv = (int)red_engine_get_drive() + d3 * 5;
            if (drv < 0) drv = 0;
            if (drv > 100) drv = 100;
            red_engine_set_drive((uint8_t)drv);
            red_sync_synth_params();
        }
        (void)plat_enc(EN_SELECT);
        (void)plat_enc(EN_PRESET);
        return;
    }

    /* ==================== MAIN VIEW (Live-Coding by Blocks) ==================== */
    if (rise_btn & (1u << B_GLO)) {
        g_ui.view = RED_VIEW_GLO;
        g_ui.force_redraw = 1;
        return;
    }
    if (rise_btn & (1u << B_EDIT)) {
        red_draft_begin(g_ui.sel_track, 1u); /* Step-Capture */
        g_ui.view = RED_VIEW_DRAFT;
        g_ui.force_redraw = 1;
        return;
    }
    if (rise_btn & (1u << B_REC)) {
        red_draft_begin(g_ui.sel_track, 2u); /* Live-Capture */
        if (!red_engine_is_playing()) {
            uint32_t f = irq_save();
            red_engine_set_playing(1);
            irq_restore(f);
        }
        g_ui.view = RED_VIEW_DRAFT;
        g_ui.force_redraw = 1;
        return;
    }
    if (sel_short) {
        g_ui.sel_slot = (uint8_t)((g_ui.sel_slot + 1u) % 4u);
    }
    if (rise_btn & (1u << B_ENV)) {
        g_ui.sel_slot = 0; /* Quick jump to SRC */
    }
    if (rise_btn & (1u << B_FX)) {
        red_track_set_mute(g_ui.sel_track, !red_track_is_muted(g_ui.sel_track));
    }
    if (rise_btn & (1u << B_SAVE)) {
        int rc = red_project_save();
        if (rc == 0)      red_ui_toast(fr ? "SAUVE FLASH OK" : "SAVED TO FLASH", 1200);
        else if (rc == 1) red_ui_toast(fr ? "DEJA SAUVEGARDE" : "ALREADY SAVED", 900);
        else              red_ui_toast(fr ? "ERR FLASH SAVE" : "FLASH SAVE ERR", 1200);
    }

    /* SELECT encoder: switch active track T1..T4 */
    {
        int32_t ds = plat_enc(EN_SELECT);
        if (ds) {
            int t = ((int)g_ui.sel_track + (ds > 0 ? 1 : -1)) % (int)RED_NUM_TRACKS;
            if (t < 0) t += (int)RED_NUM_TRACKS;
            g_ui.sel_track = (uint8_t)t;
        }
    }

    /* PRESET encoder: cycle block type when B1..B3 selected */
    {
        int32_t dp = plat_enc(EN_PRESET);
        if (dp && g_ui.sel_slot > 0) {
            uint8_t bidx = (uint8_t)(g_ui.sel_slot - 1u);
            int cur = (int)red_block_get_type(g_ui.sel_track, bidx);
            int nxt = (cur + (dp > 0 ? 1 : -1)) % (int)RED_BLK_COUNT;
            if (nxt < 0) nxt += (int)RED_BLK_COUNT;
            uint32_t f = irq_save();
            red_block_set_type(g_ui.sel_track, bidx, (uint8_t)nxt);
            irq_restore(f);
        }
    }

    /* K1..K4 encoders: adjust active slot (SRC or B1..B3) */
    for (uint8_t k = 0; k < 4u; k++) {
        int32_t d = plat_enc(EN_K1 + k);
        if (!d) continue;
        uint32_t f = irq_save();
        if (g_ui.sel_slot == 0) {
            red_track_adjust_src_param(g_ui.sel_track, k, d);
        } else {
            red_block_adjust_param(g_ui.sel_track, (uint8_t)(g_ui.sel_slot - 1u), k, d);
        }
        irq_restore(f);
        if (g_ui.sel_slot == 0 && (k == 2 || k == 3)) {
            red_sync_synth_params();
        }
    }

    /* Mini-keyboard in MAIN view:
     * Keys 0..3:   Select slot SRC / B1 / B2 / B3
     * Keys 4..7:   Select track T1..T4
     * Keys 8..11:  Toggle Mute T1..T4
     * Keys 12..26: Live audition on active track! */
    if (rise_keys) {
        for (uint32_t k = 0; k < NKEYS; k++) {
            if (!(rise_keys & (1u << k))) continue;
            if (k < 4u) {
                g_ui.sel_slot = (uint8_t)k;
            } else if (k < 8u) {
                g_ui.sel_track = (uint8_t)(k - 4u);
            } else if (k < 12u) {
                uint8_t t = (uint8_t)(k - 8u);
                red_track_set_mute(t, !red_track_is_muted(t));
            } else {
                int m = 53 + (int)(k - 12u) + (int)g_ui.piano_oct * 12;
                ui_audition_note(g_ui.sel_track, (int8_t)m);
            }
        }
    }
}

static void ui_update_leds(void)
{
    uint8_t bled[NB], kled[NKEYS];
    memset(bled, 0, sizeof(bled));
    memset(kled, 0, sizeof(kled));

    bled[B_PLAY] = red_engine_is_playing() ? 255 : 30;
    bled[B_HOME] = (g_ui.view == RED_VIEW_MAIN) ? 200 : 20;
    bled[B_GLO]  = (g_ui.view == RED_VIEW_GLO)  ? 220 : 20;
    bled[B_ARP]  = (g_ui.view == RED_VIEW_HELP) ? 255 : 20;

    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di;
        red_draft_get_info(&di);
        bled[B_EDIT] = (di.active == 1) ? 255 : 20;
        bled[B_REC]  = (di.active == 2) ? 255 : 20;
        bled[B_SAVE] = 180;
        for (uint32_t k = 0; k < NKEYS; k++) {
            kled[k] = (g_ui.prev_keys & (1u << k)) ? 255 : 24;
        }
    } else {
        /* Slot LEDs (0..3) */
        kled[g_ui.sel_slot] = 255;
        /* Track LEDs (4..7) */
        for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
            kled[4u + t] = (t == g_ui.sel_track) ? 255 : 35;
            kled[8u + t] = red_track_is_muted(t) ? 10 : 140;
        }
        for (uint32_t k = 12u; k < NKEYS; k++) {
            if (g_ui.prev_keys & (1u << k)) kled[k] = 255;
        }
    }
    plat_leds(bled, kled);
}

static void ui_frame(void)
{
    ui_input_only();
    ui_update_leds();
    ui_draw_all();
}
