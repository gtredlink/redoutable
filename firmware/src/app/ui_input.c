/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * 8-track input handler with juxtaposed physical WHITE (BOT 1..16) & BLACK (TOP 1..11) keys. */

/* Exact M-VAVE FM-1 27-key physical layout (F3 = 0 .. G5 = 26):
 * Bottom WHITE row (16 juxtaposed keys left-to-right): */
static const uint8_t K_BOT[16] = {
    0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26
};
/* Top BLACK row (11 juxtaposed keys left-to-right): */
static const uint8_t K_TOP[11] = {
    1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25
};

static int key_to_bot(uint32_t k)
{
    for (int i = 0; i < 16; i++) if (K_BOT[i] == (uint8_t)k) return i;
    return -1;
}

static int key_to_top(uint32_t k)
{
    for (int i = 0; i < 11; i++) if (K_TOP[i] == (uint8_t)k) return i;
    return -1;
}

static void ui_init(void)
{
    memset(&g_ui, 0, sizeof(g_ui));
    g_ui.view        = RED_VIEW_HOME;
    g_ui.sel_track   = 1;
    g_ui.sel_slot    = 1;
    g_ui.snippet_idx = 1;
    g_ui.force_redraw = 1;
    palette_set(2);
    red_sync_synth_params();
    lcd_fill(0, 0, 240, 240, R_BG);
    lcd_sync();
}

static uint8_t help_page_for_view(uint8_t view)
{
    switch ((red_view_t)view) {
    case RED_VIEW_HOME:  return 0;
    case RED_VIEW_SEQ:   return 1;
    case RED_VIEW_EDIT:  return 2;
    case RED_VIEW_DRAFT: return 3;
    case RED_VIEW_ENV:   return 4;
    case RED_VIEW_FX:
    case RED_VIEW_LFO:   return 5;
    case RED_VIEW_ARP:   return 6;
    case RED_VIEW_GLO:   return 7;
    default:             return 0;
    }
}

static void ui_open_help(void)
{
    if (g_ui.view == RED_VIEW_HELP) {
        g_ui.view = g_ui.prev_view;
    } else {
        g_ui.prev_view = g_ui.view;
        g_ui.help_page = help_page_for_view(g_ui.view);
        g_ui.view = RED_VIEW_HELP;
    }
    g_ui.force_redraw = 1;
}

static void ui_audition_note(uint8_t trk, int8_t midi_note)
{
    uint32_t f = irq_save();
    if ((trk & 3u) == 3u) {
        int d = (midi_note - 53) % 4;
        if (d < 0) d += 4;
        red_synth_trigger(trk, (int8_t)d, 110u, 0.25f);
    } else {
        red_synth_trigger(trk, midi_note, 105u, 0.30f);
    }
    irq_restore(f);
}

static void ui_do_flash_save(int fr)
{
    int rc = red_project_save();
    if (rc == 0)      red_ui_toast(fr ? "4 SCENES SAUVEES" : "4 SCENES SAVED", 1200);
    else if (rc == 1) red_ui_toast(fr ? "DEJA SAUVEGARDE" : "ALREADY SAVED", 900);
    else              red_ui_toast(fr ? "ERR FLASH SAVE" : "FLASH SAVE ERR", 1200);
}

static void ui_shift_bank(void)
{
    g_ui.sel_track ^= 4u; /* Flip T1..T4 <-> T5..T8 */
    if (g_ui.view == RED_VIEW_ARP) red_arp_open(g_ui.sel_track);
    red_ui_toast((g_ui.sel_track >= 4u) ? "BANK T5..T8" : "BANK T1..T4", 700);
}

static void ui_adjust_octave(int delta)
{
    int oct = (int)g_ui.piano_oct + delta;
    if (oct < -2) oct = -2;
    if (oct >  2) oct =  2;
    g_ui.piano_oct = (int8_t)oct;
    static const char *const OCT_LBL[5] = {"OCT 2", "OCT 3", "OCT 4", "OCT 5", "OCT 6"};
    red_ui_toast(OCT_LBL[oct + 2], 700);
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

    /* ---- Always-on Global Transport (PLAY) & BPM (ALGO encoder) ---- */
    if (rise_btn & (1u << B_PLAY)) {
        uint32_t f = irq_save();
        red_engine_set_playing(!red_engine_is_playing());
        irq_restore(f);
        g_ui.force_redraw = 1;
    }
    {
        int32_t d = plat_enc(EN_ALGO);
        if (d) {
            uint32_t f = irq_save();
            red_engine_set_bpm(red_engine_get_bpm() + (float)d);
            irq_restore(f);
            red_sync_synth_params();
        }
    }

    /* ---- Long-press SEL (>= 420 ms, only if no SHIFT combo used): contextual ROM Help ---- */
    int sel_held = ((btn & (1u << B_SEL)) != 0);
    if (rise_btn & (1u << B_SEL)) {
        g_ui.sel_hold_ms    = now;
        g_ui.sel_long_fired = 0;
        g_ui.sel_combo_used = 0;
    }
    if (sel_held && !g_ui.sel_long_fired && !g_ui.sel_combo_used && (now - g_ui.sel_hold_ms >= 420u)) {
        g_ui.sel_long_fired = 1;
        ui_open_help();
    }
    int sel_short = ((fall_btn & (1u << B_SEL)) && !g_ui.sel_long_fired && !g_ui.sel_combo_used);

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
        if (dk1) red_engine_set_lang(dk1 > 0 ? 1u : 0u);
        if ((rise_btn & (1u << B_HOME)) || sel_short) {
            g_ui.view = g_ui.prev_view;
            g_ui.force_redraw = 1;
        }
        (void)plat_enc(EN_PRESET);
        (void)plat_enc(EN_K2); (void)plat_enc(EN_K3); (void)plat_enc(EN_K4);
        return;
    }

    /* ==================== DRAFT VIEW (Full 27-Key Chromatic Piano -> Code) ==================== */
    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di; red_draft_get_info(&di);
        if (rise_btn & (1u << B_HOME)) {
            red_draft_cancel();
            g_ui.view = RED_VIEW_EDIT;
            red_ui_toast(fr ? "ANNULE" : "CANCELLED", 800);
            return;
        }
        if (rise_btn & (1u << B_SAVE)) {
            uint32_t f = irq_save();
            red_draft_commit();
            irq_restore(f);
            g_ui.view = RED_VIEW_HOME;
            red_ui_toast(red_engine_is_playing()
                             ? (fr ? "SWAP AU CYCLE!" : "SWAP NEXT CYC!")
                             : (fr ? "MOTIF APPLIQUE" : "PATTERN APPLIED"),
                         1100);
            return;
        }
        if (rise_btn & (1u << B_OCTDN)) { if (g_ui.piano_oct > -2) g_ui.piano_oct--; }
        if (rise_btn & (1u << B_OCTUP)) { if (g_ui.piano_oct < 2)  g_ui.piano_oct++; }
        if (di.active == 1) {
            if (sel_short) red_draft_step_rest();
            if (rise_btn & (1u << B_ENV)) red_draft_step_hold();
            if (rise_btn & (1u << B_GLO)) red_draft_step_undo();
            if (rise_btn & (1u << B_FX))  red_draft_live_clear();
        } else {
            if (rise_btn & (1u << B_GLO)) red_draft_live_undo();
            if (rise_btn & (1u << B_FX))  red_draft_live_clear();
        }
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) red_draft_adjust_knob(k, d);
        }
        (void)plat_enc(EN_SELECT); (void)plat_enc(EN_PRESET);
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (rise_keys & (1u << k)) {
                    int m = 53 + (int)k + (int)g_ui.piano_oct * 12;
                    if (m < 24) m = 24; if (m > 108) m = 108;
                    ui_audition_note(di.track, (int8_t)m);
                    if (di.active == 1) red_draft_step_note((int8_t)m, 110u);
                    else                red_draft_live_record((int8_t)m, 110u, 0.125f);
                }
            }
        }
        return;
    }

    /* ---- Direct 1-click Top-Level Page Navigation ---- */
    if (rise_btn & (1u << B_HOME)) { g_ui.view = RED_VIEW_HOME; g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_SEQ))  { g_ui.view = RED_VIEW_SEQ;  g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_ENV))  { g_ui.view = RED_VIEW_ENV;  g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_FX))   { g_ui.view = RED_VIEW_FX;   g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_LFO))  { g_ui.view = RED_VIEW_LFO;  g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_GLO))  { g_ui.view = RED_VIEW_GLO;  g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_ARP))  {
        red_arp_open(g_ui.sel_track);
        g_ui.view = RED_VIEW_ARP;
        g_ui.force_redraw = 1;
        return;
    }
    if (rise_btn & (1u << B_EDIT)) {
        if (g_ui.view == RED_VIEW_EDIT) {
            red_draft_begin(g_ui.sel_track, 1u);
            g_ui.view = RED_VIEW_DRAFT;
        } else {
            g_ui.view = RED_VIEW_EDIT;
        }
        g_ui.force_redraw = 1;
        return;
    }
    if (rise_btn & (1u << B_REC)) {
        red_draft_begin(g_ui.sel_track, 2u);
        if (!red_engine_is_playing()) {
            uint32_t f = irq_save();
            red_engine_set_playing(1);
            irq_restore(f);
        }
        g_ui.view = RED_VIEW_DRAFT;
        g_ui.force_redraw = 1;
        return;
    }

    /* SELECT encoder: cycles through all 8 tracks T1..T8 */
    {
        int32_t ds = plat_enc(EN_SELECT);
        if (ds) {
            int t = ((int)g_ui.sel_track + (ds > 0 ? 1 : -1)) % (int)RED_NUM_TRACKS;
            if (t < 0) t += (int)RED_NUM_TRACKS;
            g_ui.sel_track = (uint8_t)t;
            if (g_ui.view == RED_VIEW_ARP) red_arp_open(g_ui.sel_track);
        }
    }

    /* SAVE button */
    if (rise_btn & (1u << B_SAVE)) {
        if (g_ui.view == RED_VIEW_ARP) {
            uint32_t f = irq_save(); red_arp_commit(); irq_restore(f);
            g_ui.view = RED_VIEW_HOME;
            red_ui_toast(red_engine_is_playing()
                             ? (fr ? "ARP SWAP CYCLE!" : "ARP SWAP NEXT!")
                             : (fr ? "ARP APPLIQUE" : "ARP APPLIED"),
                         1100);
            return;
        } else {
            ui_do_flash_save(fr);
        }
    }

    /* ---- Universal Physical Top Black Key #9 (TOP 9 = Shift Bank T1-4 <-> T5-8),
     * TOP 10 = Audition active track, TOP 11 = Toggle Song Mode ---- */
    if (rise_keys) {
        if (rise_keys & (1u << K_TOP[8]))  ui_shift_bank();
        if (rise_keys & (1u << K_TOP[9]))  ui_audition_note(g_ui.sel_track, 60);
        if (rise_keys & (1u << K_TOP[10])) {
            red_song_set_enabled(!red_song_is_enabled());
            red_ui_toast(red_song_is_enabled() ? "SONG MODE ON" : "SCENE LOOP", 900);
        }
    }

    /* ==================== PER-VIEW KNOBS, PRESET & JUXTAPOSED KEYS ==================== */
    switch ((red_view_t)g_ui.view) {
    case RED_VIEW_HOME: {
        int32_t d0 = plat_enc(EN_K1), d1 = plat_enc(EN_K2), d2 = plat_enc(EN_K3), d3 = plat_enc(EN_K4);
        int32_t dp = plat_enc(EN_PRESET);
        if (d0 || dp) {
            int delta = d0 ? d0 : dp;
            int pk = ((int)red_pack_get_active() + (delta > 0 ? 1 : -1)) % (int)RED_NUM_PACKS;
            if (pk < 0) pk += (int)RED_NUM_PACKS;
            uint32_t f = irq_save(); red_pack_load((uint8_t)pk); irq_restore(f);
            red_sync_synth_params();
            red_ui_toast(red_pack_name((uint8_t)pk), 900);
        }
        if (d1) {
            int s = ((int)red_scene_get_active() + (d1 > 0 ? 1 : -1)) % (int)RED_NUM_SCENES;
            if (s < 0) s += (int)RED_NUM_SCENES;
            uint32_t f = irq_save(); red_scene_select((uint8_t)s); irq_restore(f);
        }
        /* OCT- / OCT+ on HOME: live keyboard octave (BOT 9..16) */
        if (rise_btn & (1u << B_OCTDN)) ui_adjust_octave(-1);
        if (rise_btn & (1u << B_OCTUP)) ui_adjust_octave(+1);
        if (d2) { red_fx_adjust(2, d2); red_sync_synth_params(); }
        if (d3) { red_fx_adjust(0, d3); red_sync_synth_params(); }
        if (sel_short) { g_ui.view = RED_VIEW_EDIT; g_ui.force_redraw = 1; }
        /* Juxtaposed Physical Keys on HOME:
         * BOT 1..8        = Select Track T1..T8 (bottom white left)
         * SEL + BOT 1..8  = Mute/Unmute T1..T8  (same keys with SEL Shift!)
         * BOT 9..16       = Play active track live in FoxDot global scale!
         * TOP 1..4        = Launch Scene A..D   (top black left) */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (b >= 0 && b < 8) {
                    if (sel_held) {
                        g_ui.sel_combo_used = 1;
                        red_track_set_mute((uint8_t)b, !red_track_is_muted((uint8_t)b));
                    } else {
                        g_ui.sel_track = (uint8_t)b;
                    }
                } else if (b >= 8 && b < 16) {
                    int8_t m = red_scale_degree_to_midi((int8_t)(b - 8), red_engine_get_global_root(),
                                                        red_engine_get_global_scale(),
                                                        (int8_t)(4 + g_ui.piano_oct));
                    ui_audition_note(g_ui.sel_track, m);
                } else if (tp >= 0 && tp < 4) {
                    uint32_t f = irq_save(); red_scene_select((uint8_t)tp); irq_restore(f);
                }
            }
        }
        break;
    }
    case RED_VIEW_SEQ: {
        int32_t d0 = plat_enc(EN_K1), d1 = plat_enc(EN_K2), d2 = plat_enc(EN_K3), d3 = plat_enc(EN_K4);
        (void)plat_enc(EN_PRESET);
        /* Hybrid OCT- / OCT+: Left/Right cursor across 8 Song Steps (SEL+OCT = live octave) */
        if (rise_btn & (1u << B_OCTDN)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(-1); }
            else g_ui.song_edit_pos = (uint8_t)((g_ui.song_edit_pos + RED_SONG_LEN - 1u) % RED_SONG_LEN);
        }
        if (rise_btn & (1u << B_OCTUP)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(+1); }
            else g_ui.song_edit_pos = (uint8_t)((g_ui.song_edit_pos + 1u) % RED_SONG_LEN);
        }
        if (d0) red_song_set_enabled(d0 > 0 ? 1 : 0);
        if (d1) {
            int b = (int)red_song_get_bars_idx() + (d1 > 0 ? 1 : -1);
            if (b < 0) b = 0; if (b > 3) b = 3;
            red_song_set_bars_idx((uint8_t)b);
        }
        if (d2) {
            int p = ((int)g_ui.song_edit_pos + (d2 > 0 ? 1 : -1)) % (int)RED_SONG_LEN;
            if (p < 0) p += (int)RED_SONG_LEN;
            g_ui.song_edit_pos = (uint8_t)p;
        }
        if (d3) {
            int v = ((int)red_song_get_step(g_ui.song_edit_pos) + (d3 > 0 ? 1 : -1)) % 5;
            if (v < 0) v += 5;
            red_song_set_step(g_ui.song_edit_pos, (uint8_t)v);
        }
        /* TOP 1..4 = Launch Scene A..D | TOP 5..8 = Copy active Scene to A..D
         * BOT 1..8 = Select Track T1..T8 (SEL + BOT 1..8 = Mute!) | BOT 9..16 = Play live */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (tp >= 0 && tp < 4) {
                    uint32_t f = irq_save(); red_scene_select((uint8_t)tp); irq_restore(f);
                } else if (tp >= 4 && tp < 8) {
                    uint32_t f = irq_save(); red_scene_copy(red_scene_get_active(), (uint8_t)(tp - 4)); irq_restore(f);
                    red_ui_toast(fr ? "SCENE COPIEE" : "SCENE COPIED", 900);
                } else if (b >= 0 && b < 8) {
                    if (sel_held) {
                        g_ui.sel_combo_used = 1;
                        red_track_set_mute((uint8_t)b, !red_track_is_muted((uint8_t)b));
                    } else {
                        g_ui.sel_track = (uint8_t)b;
                    }
                } else if (b >= 8 && b < 16) {
                    int8_t m = red_scale_degree_to_midi((int8_t)(b - 8), red_engine_get_global_root(),
                                                        red_engine_get_global_scale(),
                                                        (int8_t)(4 + g_ui.piano_oct));
                    ui_audition_note(g_ui.sel_track, m);
                }
            }
        }
        break;
    }
    case RED_VIEW_EDIT: {
        if (sel_short) g_ui.sel_slot = (uint8_t)((g_ui.sel_slot + 1u) % 4u);
        /* Hybrid OCT- / OCT+: Left/Right across [SRC <-> B1 <-> B2 <-> B3] (SEL+OCT = live octave) */
        if (rise_btn & (1u << B_OCTDN)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(-1); }
            else g_ui.sel_slot = (uint8_t)((g_ui.sel_slot + 3u) % 4u);
        }
        if (rise_btn & (1u << B_OCTUP)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(+1); }
            else g_ui.sel_slot = (uint8_t)((g_ui.sel_slot + 1u) % 4u);
        }
        int32_t dp = plat_enc(EN_PRESET);
        if (dp && g_ui.sel_slot > 0) {
            int sn = ((int)g_ui.snippet_idx + (dp > 0 ? 1 : -1)) % (int)RED_NUM_SNIPPETS;
            if (sn < 0) sn += (int)RED_NUM_SNIPPETS;
            g_ui.snippet_idx = (uint8_t)sn;
            g_ui.snippet_until_ms = now + 3500u;
            uint32_t f = irq_save();
            red_snippet_apply(g_ui.sel_track, (uint8_t)(g_ui.sel_slot - 1u), g_ui.snippet_idx);
            irq_restore(f);
        }
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (!d) continue;
            uint32_t f = irq_save();
            if (g_ui.sel_slot == 0) red_track_adjust_src_param(g_ui.sel_track, k, d);
            else red_block_adjust_param(g_ui.sel_track, (uint8_t)(g_ui.sel_slot - 1u), k, d);
            irq_restore(f);
            if (g_ui.sel_slot == 0 && (k == 2 || k == 3)) red_sync_synth_params();
        }
        /* TOP 1..4 = Slot [SRC B1 B2 B3] | BOT 1..8 = Track (SEL+BOT = Mute!) | BOT 9..16 = Play live */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (tp >= 0 && tp < 4) {
                    g_ui.sel_slot = (uint8_t)tp;
                } else if (b >= 0 && b < 8) {
                    if (sel_held) {
                        g_ui.sel_combo_used = 1;
                        red_track_set_mute((uint8_t)b, !red_track_is_muted((uint8_t)b));
                    } else {
                        g_ui.sel_track = (uint8_t)b;
                    }
                } else if (b >= 8 && b < 16) {
                    int8_t m = red_scale_degree_to_midi((int8_t)(b - 8), red_engine_get_global_root(),
                                                        red_engine_get_global_scale(),
                                                        (int8_t)(4 + g_ui.piano_oct));
                    ui_audition_note(g_ui.sel_track, m);
                }
            }
        }
        break;
    }
    case RED_VIEW_ENV: {
        int32_t dp = plat_enc(EN_PRESET);
        if (dp) { red_synth_param_adjust(g_ui.sel_track, 0, dp); red_sync_synth_params(); }
        if (rise_btn & (1u << B_OCTDN)) ui_adjust_octave(-1);
        if (rise_btn & (1u << B_OCTUP)) ui_adjust_octave(+1);
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) { red_synth_param_adjust(g_ui.sel_track, k, d); red_sync_synth_params(); }
        }
        /* BOT 1..8 = Pick Voice 1..8 (juxtaposed!) | BOT 9..16 = Audition scale | TOP 1..8 = Track T1..T8 */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (b >= 0 && b < 8) {
                    int diff = b - (int)red_track_get_voice(g_ui.sel_track);
                    red_synth_param_adjust(g_ui.sel_track, 0, diff);
                    red_sync_synth_params();
                    ui_audition_note(g_ui.sel_track, 60);
                } else if (b >= 8 && b < 16) {
                    int8_t m = red_scale_degree_to_midi((int8_t)(b - 8), red_engine_get_global_root(),
                                                        red_engine_get_global_scale(),
                                                        (int8_t)(4 + g_ui.piano_oct));
                    ui_audition_note(g_ui.sel_track, m);
                } else if (tp >= 0 && tp < 8) {
                    g_ui.sel_track = (uint8_t)tp;
                }
            }
        }
        break;
    }
    case RED_VIEW_FX: {
        (void)plat_enc(EN_PRESET);
        if (rise_btn & (1u << B_OCTDN)) ui_adjust_octave(-1);
        if (rise_btn & (1u << B_OCTUP)) ui_adjust_octave(+1);
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) { red_fx_adjust(k, d); red_sync_synth_params(); }
        }
        /* TOP 1..8 = Toggle Delay Send T1..T8 | BOT 1..8 = Track (SEL+BOT = Mute!) | BOT 9..16 = Play live */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (tp >= 0 && tp < 8)     { red_fx_toggle_send((uint8_t)tp); red_sync_synth_params(); }
                else if (b >= 0 && b < 8) {
                    if (sel_held) {
                        g_ui.sel_combo_used = 1;
                        red_track_set_mute((uint8_t)b, !red_track_is_muted((uint8_t)b));
                    } else {
                        g_ui.sel_track = (uint8_t)b;
                    }
                } else if (b >= 8 && b < 16) {
                    int8_t m = red_scale_degree_to_midi((int8_t)(b - 8), red_engine_get_global_root(),
                                                        red_engine_get_global_scale(),
                                                        (int8_t)(4 + g_ui.piano_oct));
                    ui_audition_note(g_ui.sel_track, m);
                }
            }
        }
        break;
    }
    case RED_VIEW_LFO: {
        (void)plat_enc(EN_PRESET);
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) red_lfo_adjust(k, d);
        }
        break;
    }
    case RED_VIEW_ARP: {
        int32_t dp = plat_enc(EN_PRESET);
        if (dp) red_arp_adjust(0, dp);
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) red_arp_adjust(k, d);
        }
        /* BOT 1..8 = Pick ARP Style 1..8 (juxtaposed!) | BOT 9..16 = Select Track T1..T8 */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k);
                if (b >= 0 && b < 8) {
                    red_arp_cfg_t a; red_arp_get(&a);
                    red_arp_adjust(0, (int32_t)b - (int32_t)a.style);
                } else if (b >= 8 && b < 16) {
                    g_ui.sel_track = (uint8_t)(b - 8);
                    red_arp_open(g_ui.sel_track);
                }
            }
        }
        break;
    }
    case RED_VIEW_GLO: {
        (void)plat_enc(EN_PRESET);
        int32_t d0 = plat_enc(EN_K1), d1 = plat_enc(EN_K2), d2 = plat_enc(EN_K3), d3 = plat_enc(EN_K4);
        if (d0) {
            int r = ((int)red_engine_get_global_root() + d0) % 12; if (r < 0) r += 12;
            red_engine_set_global_scale((uint8_t)r, red_engine_get_global_scale());
        }
        if (d1) {
            int s = ((int)red_engine_get_global_scale() + d1) % (int)RED_SCALE_COUNT; if (s < 0) s += (int)RED_SCALE_COUNT;
            red_engine_set_global_scale(red_engine_get_global_root(), (uint8_t)s);
        }
        if (d2) {
            int pr = ((int)red_engine_get_prog() + (d2 > 0 ? 1 : -1)) % (int)RED_PROG_COUNT; if (pr < 0) pr += (int)RED_PROG_COUNT;
            red_engine_set_prog((uint8_t)pr);
        }
        if (d3) red_engine_set_lang(d3 > 0 ? 1u : 0u);
        break;
    }
    default: break;
    }
}

static void ui_update_leds(void)
{
    uint8_t bled[NB], kled[NKEYS];
    memset(bled, 0, sizeof(bled));
    memset(kled, 0, sizeof(kled));

    bled[B_PLAY] = red_engine_is_playing() ? 255 : 30;
    bled[B_HOME] = (g_ui.view == RED_VIEW_HOME) ? 255 : 24;
    bled[B_SEQ]  = (g_ui.view == RED_VIEW_SEQ)  ? 255 : (red_song_is_enabled() ? 90 : 24);
    bled[B_EDIT] = (g_ui.view == RED_VIEW_EDIT) ? 255 : 24;
    bled[B_ENV]  = (g_ui.view == RED_VIEW_ENV)  ? 255 : 24;
    bled[B_FX]   = (g_ui.view == RED_VIEW_FX)   ? 255 : 24;
    bled[B_LFO]  = (g_ui.view == RED_VIEW_LFO)  ? 255 : 24;
    bled[B_ARP]  = (g_ui.view == RED_VIEW_ARP)  ? 255 : 24;
    bled[B_GLO]  = (g_ui.view == RED_VIEW_GLO)  ? 255 : 24;

    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di; red_draft_get_info(&di);
        bled[B_EDIT] = (di.active == 1) ? 255 : 20;
        bled[B_REC]  = (di.active == 2) ? 255 : 20;
        bled[B_SAVE] = 200;
        for (uint32_t k = 0; k < NKEYS; k++) kled[k] = (g_ui.prev_keys & (1u << k)) ? 255 : 24;
    } else if (g_ui.view == RED_VIEW_ENV) {
        kled[K_BOT[red_track_get_voice(g_ui.sel_track) % 8u]] = 255;
        kled[K_TOP[g_ui.sel_track % 8u]] = 255;
    } else if (g_ui.view == RED_VIEW_ARP) {
        red_arp_cfg_t a; red_arp_get(&a);
        kled[K_BOT[a.style % 8u]] = 255;
        kled[K_BOT[8u + (g_ui.sel_track % 8u)]] = 220;
    } else {
        /* Physical WHITE row:
         * While holding SEL (SHIFT): BOT 1..8 show live Mute states (bright=ON, dim=MUTE)!
         * Otherwise: BOT 1..8 show active track + active tracks, BOT 9..16 light on live press! */
        int sel_shift = ((g_ui.prev_btn & (1u << B_SEL)) != 0);
        for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
            if (sel_shift) {
                kled[K_BOT[t]] = red_track_is_muted(t) ? 10 : 255;
            } else {
                kled[K_BOT[t]] = (t == g_ui.sel_track) ? 255 : (red_track_is_muted(t) ? 0 : 45);
            }
            kled[K_BOT[8u + t]] = (g_ui.prev_keys & (1u << K_BOT[8u + t])) ? 255 : 22;
        }
        /* Physical BLACK row: TOP 1..4 = Scene A-D (or Slot in EDIT) | TOP 1..8 = Sends in FX */
        if (g_ui.view == RED_VIEW_EDIT) {
            kled[K_TOP[g_ui.sel_slot % 4u]] = 255;
        } else if (g_ui.view == RED_VIEW_FX) {
            red_fx_cfg_t fx; red_fx_get(&fx);
            for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) kled[K_TOP[t]] = ((fx.send_mask >> t) & 1u) ? 255 : 20;
        } else {
            kled[K_TOP[red_scene_get_active() % 4u]] = 255;
        }
        /* TOP 9 LED glows bright when Bank 2 (T5..T8) is shown */
        kled[K_TOP[8]] = (g_ui.sel_track >= 4u) ? 255 : 35;
    }
    plat_leds(bled, kled);
}

static void ui_frame(void)
{
    ui_input_only();
    ui_update_leds();
    ui_draw_all();
}
