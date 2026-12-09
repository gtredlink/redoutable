/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * v0.2.0 Input Handler:
 * - SEL = Pure SHIFT (SEL+BOT 1..8 Mute, PRESET Styles, ALGO packs, SEL+ALGO BPM/Math Bank, SEL+OCT Octave)
 * - Long-press GLO (>= 420 ms) = Context-Aware Bilingual ROM Help (10 cards)
 * - Multi-page numbered tabs: EDIT 1/3..3/3, ENV 1/2..2/2, FX 1/2..2/2, GLO 1/2..2/2
 * - Tempo (BPM) in GLO 1/2 K1 (+ SEL+ALGO quick shortcut); ALGO in EDIT 1/3 = Strudel Functions!
 * - Zero-flicker hardware LEDs: strictly 0 / 128 / 255 PWM levels! */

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

static void ui_toast2(const char *a, const char *b, uint32_t ms)
{
    char buf[28];
    char *p = r_cpy(buf, buf + sizeof(buf) - 1, a);
    r_cpy(p, buf + sizeof(buf) - 1, b);
    red_ui_toast(buf, ms);
}

static void ui_toast3(const char *a, const char *b, const char *c, uint32_t ms)
{
    char buf[28];
    char *p = r_cpy(buf, buf + sizeof(buf) - 1, a);
    p = r_cpy(p, buf + sizeof(buf) - 1, b);
    r_cpy(p, buf + sizeof(buf) - 1, c);
    red_ui_toast(buf, ms);
}

static void ui_init(void)
{
    memset(&g_ui, 0, sizeof(g_ui));
    g_ui.view        = RED_VIEW_HOME;
    g_ui.sel_track   = 1;
    g_ui.sel_slot    = 1;
    g_ui.snippet_idx = 1;
    g_ui.save_confirm = 0xFFu;
    g_ui.save_delete  = 0xFFu;
    g_ui.force_redraw = 1;
    palette_set(2);
    red_sync_synth_params();
    lcd_fill(0, 0, 240, 240, R_BG);
    lcd_sync();
}

static uint8_t help_page_for_view(uint8_t view)
{
    switch ((red_view_t)view) {
    case RED_VIEW_HOME:     return 2;   /* HOME-specific card */
    case RED_VIEW_SEQ:      return 3;
    case RED_VIEW_EDIT:
    case RED_VIEW_STEPEDIT: return 4;
    case RED_VIEW_DRAFT:    return 5;
    case RED_VIEW_ENV:      return 6;
    case RED_VIEW_FX:
    case RED_VIEW_LFO:      return 7;
    case RED_VIEW_ARP:      return 8;
    case RED_VIEW_SAVE:     return 10;  /* save-slot card */
    case RED_VIEW_GLO:      return 0;   /* general notation + quick start, only from GLO */
    default:                return 0;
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

static void ui_play_scale_deg(uint8_t trk, int8_t deg)
{
    if ((trk & 3u) == 3u) {
        ui_audition_note(trk, (int8_t)(53 + (deg & 3)));
    } else {
        int8_t m = red_scale_degree_to_midi(deg, red_engine_get_global_root(),
                                            red_engine_get_global_scale(),
                                            (int8_t)(4 + g_ui.piano_oct));
        ui_audition_note(trk, m);
    }
}

static void ui_toggle_mute(uint8_t trk, int fr)
{
    int m = !red_track_is_muted(trk);
    red_track_set_mute(trk, m);
    ui_toast2(R_TRK_TAG[trk], m ? " MUTE" : (fr ? " ACTIF" : " ON"), 900);
}

static void ui_trigger_test(int fr)
{
    int use_arp = (g_ui.view == RED_VIEW_ARP) ? 1 : 0;
    uint32_t f = irq_save();
    red_engine_trigger_test(g_ui.sel_track, use_arp);
    irq_restore(f);
    uint8_t cyc = red_engine_test_cycles();
    if (use_arp) {
        ui_toast2("TEST ARP ", R_TRK_TAG[g_ui.sel_track], 1100);
    } else {
        ui_toast3("TEST ", R_TRK_TAG[g_ui.sel_track],
                  (cyc >= 2u) ? (fr ? " (2 CYC)" : " (2 CYC)") : " (1 CYC)", 1100);
    }
}

static void ui_slot_label(char *buf, uint32_t cap, uint8_t slot)
{
    char *p = r_cpy(buf, buf + cap - 1u, "SLOT ");
    r_int(p, buf + cap - 1u, (int32_t)slot + 1);
}

static void ui_do_flash_save(int fr)
{
    uint8_t slot = (uint8_t)(g_ui.save_slot % RED_SAVE_SLOTS);
    int rc = red_save_current(slot);
    char sb[12];
    ui_slot_label(sb, sizeof sb, slot);
    if (rc == 0)      ui_toast2(sb, fr ? " SAUVE" : " SAVED", 1200);
    else if (rc == 1) ui_toast2(sb, fr ? " DEJA" : " SAVED", 900);
    else              ui_toast2(fr ? "ERR FLASH " : "FLASH ERR ", sb, 1300);
    g_ui.force_redraw = 1;
}

static void ui_open_save_menu(void)
{
    if (g_ui.view != RED_VIEW_SAVE) g_ui.prev_view = g_ui.view;
    g_ui.view = RED_VIEW_SAVE;
    g_ui.save_confirm = 0xFFu;
    g_ui.save_delete  = 0xFFu;
    red_slots_scan();
    g_ui.force_redraw = 1;
}

static void ui_save_menu_step(int dir)
{
    int s = (int)g_ui.save_slot + (dir > 0 ? 1 : -1);
    if (s < 0) s = (int)RED_SAVE_SLOTS - 1;
    if (s >= (int)RED_SAVE_SLOTS) s = 0;
    g_ui.save_slot = (uint8_t)s;
    g_ui.save_confirm = 0xFFu;
    g_ui.save_delete  = 0xFFu;
    g_ui.force_redraw = 1;
}

static void ui_save_menu_write(int fr)
{
    uint8_t slot = (uint8_t)(g_ui.save_slot % RED_SAVE_SLOTS);
    uint32_t now = plat_ms();
    char sb[12];
    ui_slot_label(sb, sizeof sb, slot);
    if ((g_ui.save_used & (uint8_t)(1u << slot)) &&
        !(g_ui.save_confirm == slot && (int32_t)(g_ui.save_confirm_until_ms - now) > 0)) {
        g_ui.save_confirm = slot;
        g_ui.save_delete  = 0xFFu;
        g_ui.save_confirm_until_ms = now + 2500u;
        ui_toast2(fr ? "ECRASER " : "OVERWRITE ", sb, 1500);
        g_ui.force_redraw = 1;
        return;
    }
    int rc = red_save_current(slot);
    g_ui.save_confirm = 0xFFu;
    g_ui.save_delete  = 0xFFu;
    red_slots_scan();
    if (rc == 0)      ui_toast2(fr ? "SAUVE " : "SAVED ", sb, 1200);
    else if (rc == 1) ui_toast2(sb, fr ? " DEJA" : " SAVED", 900);
    else              ui_toast2(fr ? "ERR FLASH " : "FLASH ERR ", sb, 1300);
    g_ui.force_redraw = 1;
}

static void ui_save_menu_delete(int fr)
{
    uint8_t slot = (uint8_t)(g_ui.save_slot % RED_SAVE_SLOTS);
    uint32_t now = plat_ms();
    char sb[12];
    ui_slot_label(sb, sizeof sb, slot);
    if (!(g_ui.save_used & (uint8_t)(1u << slot))) {
        red_ui_toast(fr ? "SLOT VIDE" : "SLOT EMPTY", 1000);
        g_ui.force_redraw = 1;
        return;
    }
    if (!(g_ui.save_delete == slot && (int32_t)(g_ui.save_delete_until_ms - now) > 0)) {
        g_ui.save_delete = slot;
        g_ui.save_delete_until_ms = now + 2500u;
        g_ui.save_confirm = 0xFFu;
        ui_toast2(fr ? "EFFACER " : "DELETE ", sb, 1500);
        g_ui.force_redraw = 1;
        return;
    }
    int rc = red_slot_erase(slot);
    g_ui.save_delete = 0xFFu;
    red_slots_scan();
    if (rc == 0) ui_toast2(fr ? "EFFACE " : "DELETED ", sb, 1200);
    else         ui_toast2(fr ? "ERR EFFACER " : "DELETE ERR ", sb, 1300);
    g_ui.force_redraw = 1;
}

static void ui_save_menu_load(int fr)
{
    uint8_t slot = (uint8_t)(g_ui.save_slot % RED_SAVE_SLOTS);
    char sb[12];
    ui_slot_label(sb, sizeof sb, slot);
    if (!(g_ui.save_used & (uint8_t)(1u << slot))) {
        red_ui_toast(fr ? "SLOT VIDE" : "SLOT EMPTY", 1000);
        g_ui.force_redraw = 1;
        return;
    }
    int rc = red_slot_load(slot);
    if (rc == 0) {
        int lfr = (red_engine_get_lang() != 0);
        ui_toast2(lfr ? "CHARGE " : "LOADED ", sb, 1200);
    } else {
        red_ui_toast(fr ? "ERR LECTURE SLOT" : "SLOT LOAD ERR", 1300);
    }
    g_ui.save_confirm = 0xFFu;
    g_ui.save_delete  = 0xFFu;
    red_slots_scan();
    g_ui.force_redraw = 1;
}

static void ui_shift_bank(void)
{
    g_ui.sel_track ^= 4u;
    if (g_ui.view == RED_VIEW_ARP) red_arp_open(g_ui.sel_track);
    if (g_ui.view == RED_VIEW_STEPEDIT) red_stepedit_sync(g_ui.sel_track);
    red_ui_toast((g_ui.sel_track >= 4u) ? "BANK T5..T8" : "BANK T1..T4", 800);
}

static void ui_adjust_octave(int delta)
{
    int oct = (int)g_ui.piano_oct + delta;
    if (oct < -2) oct = -2;
    if (oct >  2) oct =  2;
    g_ui.piano_oct = (int8_t)oct;
    static const char *const OCT_LBL[5] = {"OCT 2", "OCT 3", "OCT 4", "OCT 5", "OCT 6"};
    red_ui_toast(OCT_LBL[oct + 2], 800);
}

static void ui_select_scene(uint8_t sc, int fr)
{
    int playing = red_engine_is_playing();
    uint32_t f = irq_save();
    red_scene_select(sc);
    irq_restore(f);
    if (g_ui.view == RED_VIEW_STEPEDIT) red_stepedit_sync(g_ui.sel_track);
    ui_toast3(fr ? "SCENE " : "SCENE ", R_SC_CHAR[sc % RED_NUM_SCENES],
              playing ? " (NEXT)" : "", 950);
}

static void ui_load_pack(uint8_t pk)
{
    uint32_t f = irq_save();
    red_pack_load(pk);
    irq_restore(f);
    red_sync_synth_params();
    /* One notification for both axes: STYLE / PACK, whatever moved (PRESET, ALGO or K1).
     * No hidden second toast with a different format. */
    char b[28];
    char *p = r_cpy(b, b + 27, red_pack_cat_name(red_pack_cat(pk)));
    p = r_cpy(p, b + 27, " / ");
    r_cpy(p, b + 27, red_pack_name(pk));
    red_ui_toast(b, 1100);
}

/* HOME: PRESET steps the 12 styles, ALGO/K1 step the 6 packs inside the current style.
 * Keeping the two axes separate is what makes the left encoder a genre choice and the right one a fine
 * variation, instead of both walking the same 72-pack list. */
static void ui_pack_step_cat(int dir)
{
    int cat = ((int)red_pack_cat(red_pack_get_active()) + dir) % (int)RED_NUM_PACK_CATS;
    if (cat < 0) cat += (int)RED_NUM_PACK_CATS;
    ui_load_pack(red_pack_first_in_cat((uint8_t)cat));
}
static void ui_pack_step_fine(int dir)
{
    /* ALGO/K1 walk the 72 packs in order: after the sixth pack of a style comes the first pack of
     * the next style, then INIT wraps around. PRESET remains the fast style jump. */
    int pk = ((int)red_pack_get_active() + dir) % (int)RED_NUM_PACKS;
    if (pk < 0) pk += (int)RED_NUM_PACKS;
    ui_load_pack((uint8_t)pk);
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

    /* ---- Always-on Global Transport (PLAY) ---- */
    if (rise_btn & (1u << B_PLAY)) {
        int np = !red_engine_is_playing();
        uint32_t f = irq_save();
        red_engine_set_playing(np);
        irq_restore(f);
        if (np) {
            char b[20];
            char *p = r_cpy(b, b + 19, "PLAY ");
            p = r_int(p, b + 19, (int32_t)red_engine_get_bpm());
            r_cpy(p, b + 19, " BPM");
            red_ui_toast(b, 800);
        } else {
            red_ui_toast("STOP", 700);
        }
        g_ui.force_redraw = 1;
    }

    /* ---- SEL = Pure SHIFT key (never pops Help!) ---- */
    int sel_held = ((btn & (1u << B_SEL)) != 0);
    if (rise_btn & (1u << B_SEL)) g_ui.sel_combo_used = 0;
    int sel_short = ((fall_btn & (1u << B_SEL)) && !g_ui.sel_combo_used);

    /* ---- Long-press GLO (>= 420 ms): Context-Aware Bilingual ROM Help! ---- */
    int glo_held = ((btn & (1u << B_GLO)) != 0);
    if (rise_btn & (1u << B_GLO)) {
        g_ui.glo_hold_ms    = now;
        g_ui.glo_long_fired = 0;
    }
    if (glo_held && !g_ui.glo_long_fired && (now - g_ui.glo_hold_ms >= 420u)) {
        g_ui.glo_long_fired = 1;
        ui_open_help();
    }
    int glo_short = ((fall_btn & (1u << B_GLO)) && !g_ui.glo_long_fired);

    /* ---- Long-press SAVE (>= 450 ms): 8-slot save/load menu from any page.
     * A short press keeps the page's own SAVE role (quick-save, DRAFT commit, ARP apply). ---- */
    int save_held = ((btn & (1u << B_SAVE)) != 0);
    if (rise_btn & (1u << B_SAVE)) {
        g_ui.save_hold_ms    = now;
        g_ui.save_long_fired = 0;
    }
    if (save_held && !g_ui.save_long_fired) {
        /* Another button/key during the hold means the user is navigating, not
         * opening the slot menu: cancel the long press instead of popping it
         * open after they already pressed HOME/SEQ/... */
        if ((rise_btn & ~(1u << B_SAVE)) || rise_keys) {
            g_ui.save_long_fired = 1;
        } else if (g_ui.view != RED_VIEW_SAVE && g_ui.view != RED_VIEW_HELP &&
                   (now - g_ui.save_hold_ms >= 450u)) {
            g_ui.save_long_fired = 1;
            ui_open_save_menu();
        }
    }
    int save_short = ((fall_btn & (1u << B_SAVE)) && !g_ui.save_long_fired);

    /* ==================== SAVE / LOAD SLOTS ==================== */
    if (g_ui.view == RED_VIEW_SAVE) {
        int sfr = (red_engine_get_lang() != 0);
        if (g_ui.save_confirm != 0xFFu && (int32_t)(g_ui.save_confirm_until_ms - now) <= 0) {
            g_ui.save_confirm = 0xFFu;
            g_ui.force_redraw = 1;
        }
        if (g_ui.save_delete != 0xFFu && (int32_t)(g_ui.save_delete_until_ms - now) <= 0) {
            g_ui.save_delete = 0xFFu;
            g_ui.force_redraw = 1;
        }
        if (rise_btn & (1u << B_SAVE)) {
            if (sel_held) {
                g_ui.sel_combo_used = 1;
                ui_save_menu_delete(sfr);
            } else {
                ui_save_menu_write(sfr);
            }
            return;
        }
        if (rise_btn & (1u << B_PLAY)) { ui_save_menu_load(sfr);  return; }
        /* Every top-level page button leaves the slot menu immediately; a held
         * SAVE cannot trap the UI here. HOME goes HOME, not back to prev_view. */
        if (rise_btn & (1u << B_HOME)) { g_ui.view = RED_VIEW_HOME; g_ui.force_redraw = 1; return; }
        if (rise_btn & (1u << B_SEQ))  { g_ui.view = RED_VIEW_SEQ;  g_ui.force_redraw = 1; return; }
        if (rise_btn & (1u << B_LFO))  { g_ui.view = RED_VIEW_LFO;  g_ui.force_redraw = 1; return; }
        if (rise_btn & (1u << B_ARP))  {
            red_arp_open(g_ui.sel_track);
            g_ui.view = RED_VIEW_ARP; g_ui.force_redraw = 1; return;
        }
        if (rise_btn & (1u << B_ENV))  { g_ui.view = RED_VIEW_ENV;  g_ui.force_redraw = 1; return; }
        if (rise_btn & (1u << B_FX))   { g_ui.view = RED_VIEW_FX;   g_ui.force_redraw = 1; return; }
        if (rise_btn & (1u << B_EDIT)) { g_ui.view = RED_VIEW_EDIT; g_ui.force_redraw = 1; return; }
        if (rise_btn & (1u << B_REC)) {
            red_draft_begin(g_ui.sel_track, 2u);
            if (!red_engine_is_playing()) {
                uint32_t f = irq_save(); red_engine_set_playing(1); irq_restore(f);
            }
            g_ui.view = RED_VIEW_DRAFT; g_ui.force_redraw = 1; return;
        }
        if (glo_short) { g_ui.view = RED_VIEW_GLO; g_ui.glo_page = 0; g_ui.force_redraw = 1; return; }
        int32_t dk1 = plat_enc(EN_K1);
        if (dk1) ui_save_menu_step(dk1 > 0 ? 1 : -1);
        (void)plat_enc(EN_SELECT); (void)plat_enc(EN_ALGO); (void)plat_enc(EN_PRESET);
        (void)plat_enc(EN_K2); (void)plat_enc(EN_K3); (void)plat_enc(EN_K4);
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k);
                if (b >= 0 && b < (int)RED_SAVE_SLOTS) {
                    g_ui.save_slot = (uint8_t)b;
                    g_ui.save_confirm = 0xFFu;
                    g_ui.save_delete  = 0xFFu;
                    g_ui.force_redraw = 1;
                }
            }
        }
        return;
    }

    /* ==================== HELP VIEW ==================== */
    if (g_ui.view == RED_VIEW_HELP) {
        /* Help from the current page: K1 turns the pages, K4 switches EN/FR. */
        int32_t dk1 = plat_enc(EN_K1);
        if (dk1) {
            int p = (int)g_ui.help_page + (dk1 > 0 ? 1 : -1);
            if (p < 0) p = (int)RED_HELP_PAGES - 1;
            if (p >= (int)RED_HELP_PAGES) p = 0;
            g_ui.help_page = (uint8_t)p;
            g_ui.force_redraw = 1;
        }
        int32_t dk4 = plat_enc(EN_K4);
        if (dk4) {
            red_engine_set_lang(dk4 > 0 ? 1u : 0u);
            g_ui.force_redraw = 1;
        }
        if ((rise_btn & (1u << B_HOME)) || glo_short || sel_short) {
            g_ui.view = g_ui.prev_view;
            g_ui.force_redraw = 1;
        }
        (void)plat_enc(EN_SELECT); (void)plat_enc(EN_ALGO); (void)plat_enc(EN_PRESET);
        (void)plat_enc(EN_K2); (void)plat_enc(EN_K3);
        return;
    }

    /* ==================== EDIT 3/3 & REC: DRAFT VIEW (27-Key Piano -> Code) ==================== */
    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di; red_draft_get_info(&di);
        if (rise_btn & (1u << B_EDIT)) {
            red_draft_cancel();
            g_ui.view = RED_VIEW_EDIT; /* Cycle EDIT 3/3 -> EDIT 1/3 */
            g_ui.force_redraw = 1;
            return;
        }
        if (rise_btn & (1u << B_HOME)) {
            red_draft_cancel();
            g_ui.view = RED_VIEW_EDIT;
            red_ui_toast(fr ? "ANNULE" : "CANCELLED", 850);
            return;
        }
        if (save_short) {
            uint8_t dt = di.track;
            uint32_t f = irq_save();
            red_draft_commit();
            irq_restore(f);
            g_ui.view = RED_VIEW_HOME;
            ui_toast2(R_TRK_TAG[dt],
                      red_engine_is_playing()
                          ? (fr ? " SWAP CYCLE!" : " SWAP NEXT!")
                          : (fr ? " CODE APPLIQUE!" : " CODE APPLIED!"),
                      1300);
            return;
        }
        if (rise_btn & (1u << B_OCTDN)) ui_adjust_octave(-1);
        if (rise_btn & (1u << B_OCTUP)) ui_adjust_octave(+1);
        if (di.active == 1) {
            if (sel_short) red_draft_step_rest();
            if (rise_btn & (1u << B_ENV)) red_draft_step_hold();
            if (glo_short) red_draft_step_undo();
            if (rise_btn & (1u << B_FX))  red_draft_live_clear();
        } else {
            if (glo_short) red_draft_live_undo();
            if (rise_btn & (1u << B_FX))  red_draft_live_clear();
        }
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) red_draft_adjust_knob(k, d);
        }
        (void)plat_enc(EN_SELECT); (void)plat_enc(EN_ALGO); (void)plat_enc(EN_PRESET);
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (rise_keys & (1u << k)) {
                    int m = 53 + (int)k + (int)g_ui.piano_oct * 12;
                    if (m < 24) m = 24;
                    if (m > 108) m = 108;
                    ui_audition_note(di.track, (int8_t)m);
                    if (di.active == 1) red_draft_step_note((int8_t)m, 110u);
                    else                red_draft_live_record((int8_t)m, 110u, 0.125f);
                }
            }
        }
        return;
    }

    /* ---- Direct 1-Click & Numbered Multi-Page Navigation ---- */
    if (rise_btn & (1u << B_HOME)) { g_ui.view = RED_VIEW_HOME; g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_SEQ))  { g_ui.view = RED_VIEW_SEQ;  g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_LFO))  { g_ui.view = RED_VIEW_LFO;  g_ui.force_redraw = 1; return; }
    if (rise_btn & (1u << B_ARP))  {
        red_arp_open(g_ui.sel_track);
        g_ui.view = RED_VIEW_ARP;
        g_ui.force_redraw = 1;
        return;
    }
    /* ENV cycles 1/2 (Voices & Math Bank) <-> 2/2 (Math Formula Sculpt) */
    if (rise_btn & (1u << B_ENV)) {
        if (g_ui.view == RED_VIEW_ENV) g_ui.env_page ^= 1u;
        else { g_ui.view = RED_VIEW_ENV; }
        g_ui.force_redraw = 1;
        return;
    }
    /* FX cycles 1/2 (Delay/DJ/Crush) <-> 2/2 (Reverb/Chorus/Punch) */
    if (rise_btn & (1u << B_FX)) {
        if (g_ui.view == RED_VIEW_FX) g_ui.fx_page ^= 1u;
        else { g_ui.view = RED_VIEW_FX; }
        g_ui.force_redraw = 1;
        return;
    }
    /* GLO short-press cycles 1/2 (Tempo/Scale/Chords) <-> 2/2 (System/Lang/Flash) */
    if (glo_short) {
        if (g_ui.view == RED_VIEW_GLO) g_ui.glo_page ^= 1u;
        else { g_ui.view = RED_VIEW_GLO; g_ui.glo_page = 0; }
        g_ui.force_redraw = 1;
        return;
    }
    /* EDIT cycles 1/3 (6-Block Pipeline) -> 2/3 (Step Note Editor) -> 3/3 (Piano->Code) */
    if (rise_btn & (1u << B_EDIT)) {
        if (g_ui.view == RED_VIEW_EDIT) {
            red_stepedit_sync(g_ui.sel_track);
            g_ui.view = RED_VIEW_STEPEDIT;
        } else if (g_ui.view == RED_VIEW_STEPEDIT) {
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

    /* SELECT encoder: cycles through all 8 tracks T1..T8 everywhere */
    {
        int32_t ds = plat_enc(EN_SELECT);
        if (ds) {
            int t = ((int)g_ui.sel_track + (ds > 0 ? 1 : -1)) % (int)RED_NUM_TRACKS;
            if (t < 0) t += (int)RED_NUM_TRACKS;
            g_ui.sel_track = (uint8_t)t;
            if (g_ui.view == RED_VIEW_ARP) red_arp_open(g_ui.sel_track);
            if (g_ui.view == RED_VIEW_STEPEDIT) red_stepedit_sync(g_ui.sel_track);
        }
    }

    /* SAVE button: short press = quick-save to the selected slot.
     * Long press opened the 8-slot menu above; ARP keeps its pattern commit. */
    if (save_short) {
        if (g_ui.view == RED_VIEW_ARP) {
            red_arp_cfg_t a; red_arp_get(&a);
            uint32_t f = irq_save(); red_arp_commit(); irq_restore(f);
            g_ui.view = RED_VIEW_HOME;
            ui_toast3(R_TRK_TAG[a.track], " ARP: ", red_arp_style_name(a.style), 1300);
            return;
        } else {
            ui_do_flash_save(fr);
        }
    }

    /* ---- Universal Top Black Utility Cluster: TOP 9 Bank Shift | TOP 10 TEST | TOP 11 SONG ---- */
    if (rise_keys) {
        if (rise_keys & (1u << K_TOP[8])) {
            if (sel_held) {
                g_ui.sel_combo_used = 1;
                ui_select_scene((uint8_t)((red_scene_get_active() + 1u) % RED_NUM_SCENES), fr);
            } else {
                ui_shift_bank();
            }
        }
        if (rise_keys & (1u << K_TOP[9])) {
            ui_trigger_test(fr);
        }
        if (rise_keys & (1u << K_TOP[10])) {
            if (sel_held && g_ui.view == RED_VIEW_EDIT && g_ui.sel_slot > 0) {
                g_ui.sel_combo_used = 1;
                uint8_t sl = (uint8_t)(g_ui.sel_slot - 1u);
                uint32_t f = irq_save();
                red_block_set_type(g_ui.sel_track, sl, RED_BLK_NONE);
                irq_restore(f);
                char sb[10];
                char *sp = r_cpy(sb, sb + 9, "B");
                r_int(sp, sb + 9, (int32_t)(sl + 1u));
                ui_toast2(sb, fr ? " EFFACE" : " CLEARED", 1000);
            } else {
                red_song_set_enabled(!red_song_is_enabled());
                red_ui_toast(red_song_is_enabled() ? "SONG MODE ON" : "SCENE LOOP", 950);
            }
        }
    }

    /* ==================== PER-VIEW KNOBS, ALGO/PRESET, HYBRID OCT-/+ & KEYS ==================== */
    switch ((red_view_t)g_ui.view) {
    case RED_VIEW_HOME: {
        int32_t d0 = plat_enc(EN_K1), d1 = plat_enc(EN_K2), d2 = plat_enc(EN_K3), d3 = plat_enc(EN_K4);
        int32_t dp = plat_enc(EN_PRESET), da = plat_enc(EN_ALGO);
        if (dp) {
            /* PRESET = the 12 styles (INIT, CLUB, CHILL, ...), one click each. SEL only marks the
             * combo so releasing it does not open EDIT; there is no hidden second style shortcut. */
            if (sel_held) g_ui.sel_combo_used = 1;
            else ui_pack_step_cat(dp > 0 ? 1 : -1);
        }
        if (d0) {
            /* K1 = the same visible pack axis as ALGO, crossing styles at the end. */
            if (sel_held) g_ui.sel_combo_used = 1;
            else ui_pack_step_fine(d0 > 0 ? 1 : -1);
        }
        if (da) {
            /* ALGO = the six packs inside the current style; SEL+ALGO keeps the tempo shortcut. */
            if (sel_held) {
                g_ui.sel_combo_used = 1;
                uint32_t f = irq_save(); red_engine_set_bpm(red_engine_get_bpm() + (float)da); irq_restore(f);
                red_sync_synth_params();
            } else {
                ui_pack_step_fine(da > 0 ? 1 : -1);
            }
        }
        if (d1) {
            int s = ((int)red_scene_get_active() + (d1 > 0 ? 1 : -1)) % (int)RED_NUM_SCENES;
            if (s < 0) s += (int)RED_NUM_SCENES;
            ui_select_scene((uint8_t)s, fr);
        }
        if (rise_btn & (1u << B_OCTDN)) ui_adjust_octave(-1);
        if (rise_btn & (1u << B_OCTUP)) ui_adjust_octave(+1);
        if (d2) { red_fx_adjust(2, d2); red_sync_synth_params(); }
        if (d3) { red_fx_adjust(0, d3); red_sync_synth_params(); }
        if (sel_short) { g_ui.view = RED_VIEW_EDIT; g_ui.force_redraw = 1; }
        /* Bottom WHITE: BOT 1..8 = Track T1..T8 (SEL+BOT = Mute!), BOT 9..16 = Play live | TOP 1..8 = Scene A..H */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (b >= 0 && b < 8) {
                    if (sel_held) { g_ui.sel_combo_used = 1; ui_toggle_mute((uint8_t)b, fr); }
                    else          { g_ui.sel_track = (uint8_t)b; }
                } else if (b >= 8 && b < 16) {
                    ui_play_scale_deg(g_ui.sel_track, (int8_t)(b - 8));
                } else if (tp >= 0 && tp < (int)RED_NUM_SCENES) {
                    ui_select_scene((uint8_t)tp, fr);
                }
            }
        }
        break;
    }
    case RED_VIEW_SEQ: {
        int32_t d0 = plat_enc(EN_K1), d1 = plat_enc(EN_K2), d2 = plat_enc(EN_K3), d3 = plat_enc(EN_K4);
        (void)plat_enc(EN_PRESET); (void)plat_enc(EN_ALGO);
        if (rise_btn & (1u << B_OCTDN)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(-1); }
            else g_ui.song_edit_pos = (uint8_t)((g_ui.song_edit_pos + RED_SONG_LEN - 1u) % RED_SONG_LEN);
        }
        if (rise_btn & (1u << B_OCTUP)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(+1); }
            else g_ui.song_edit_pos = (uint8_t)((g_ui.song_edit_pos + 1u) % RED_SONG_LEN);
        }
        if (d0) {
            int on = (d0 > 0) ? 1 : 0;
            red_song_set_enabled(on);
            red_ui_toast(on ? "SONG MODE ON" : "SCENE LOOP", 900);
        }
        if (d1) {
            int b = (int)red_song_get_bars_idx() + (d1 > 0 ? 1 : -1);
            if (b < 0) b = 0;
            if (b > 4) b = 4;
            red_song_set_bars_idx((uint8_t)b);
        }
        if (d2) {
            int p = ((int)g_ui.song_edit_pos + (d2 > 0 ? 1 : -1)) % (int)RED_SONG_LEN;
            if (p < 0) p += (int)RED_SONG_LEN;
            g_ui.song_edit_pos = (uint8_t)p;
        }
        if (d3) {
            int nopt = (int)(RED_NUM_SCENES + 1u);
            int v = ((int)red_song_get_step(g_ui.song_edit_pos) + (d3 > 0 ? 1 : -1)) % nopt;
            if (v < 0) v += nopt;
            red_song_set_step(g_ui.song_edit_pos, (uint8_t)v);
        }
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (tp >= 0 && tp < (int)RED_NUM_SCENES) {
                    /* No scene-copy shortcut: the song chain stores the scene letter per step,
                     * and K4 sets that letter case by case. */
                    if (sel_held) g_ui.sel_combo_used = 1;
                    ui_select_scene((uint8_t)tp, fr);
                } else if (b >= 0 && b < 8) {
                    if (sel_held) { g_ui.sel_combo_used = 1; ui_toggle_mute((uint8_t)b, fr); }
                    else          { g_ui.sel_track = (uint8_t)b; }
                } else if (b >= 8 && b < 16) {
                    ui_play_scale_deg(g_ui.sel_track, (int8_t)(b - 8));
                }
            }
        }
        break;
    }
    case RED_VIEW_EDIT: {
        /* EDIT 1/3: Dynamic Strudel Chain [SRC > B1..B12 +] + 48 ALGO Recipes (SEL+ALGO = 12 Categories!) */
        uint8_t nact = red_track_active_block_count(g_ui.sel_track);
        uint8_t vis_slots = (uint8_t)(1u + (nact < RED_NUM_BLOCKS ? (nact + 1u) : RED_NUM_BLOCKS));
        if (g_ui.sel_slot >= vis_slots) g_ui.sel_slot = (uint8_t)(vis_slots - 1u);
        if (sel_short) g_ui.sel_slot = (uint8_t)((g_ui.sel_slot + 1u) % vis_slots);
        if (rise_btn & (1u << B_OCTDN)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(-1); }
            else g_ui.sel_slot = (uint8_t)((g_ui.sel_slot + vis_slots - 1u) % vis_slots);
        }
        if (rise_btn & (1u << B_OCTUP)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(+1); }
            else g_ui.sel_slot = (uint8_t)((g_ui.sel_slot + 1u) % vis_slots);
        }
        int32_t da = plat_enc(EN_ALGO);
        int32_t dp = plat_enc(EN_PRESET);
        int32_t fn_d = da ? da : dp;
        if (fn_d) {
            if (g_ui.sel_slot == 0u) g_ui.sel_slot = 1u; /* Turning ALGO on SRC jumps straight to B1! */
            if (sel_held) {
                /* SEL + ALGO / PRESET: jump across the 12 Strudel Function Categories! */
                g_ui.sel_combo_used = 1;
                int cat = ((int)red_snippet_cat(g_ui.snippet_idx) + (fn_d > 0 ? 1 : -1)) % (int)RED_NUM_SNIP_CATS;
                if (cat < 0) cat += (int)RED_NUM_SNIP_CATS;
                g_ui.snippet_idx = red_snippet_first_in_cat((uint8_t)cat);
            } else {
                int sn = ((int)g_ui.snippet_idx + (fn_d > 0 ? 1 : -1)) % (int)RED_NUM_SNIPPETS;
                if (sn < 0) sn += (int)RED_NUM_SNIPPETS;
                g_ui.snippet_idx = (uint8_t)sn;
            }
            g_ui.snippet_until_ms = now + 3500u;
            int seeded = 0;
            uint32_t f = irq_save();
            if (g_ui.snippet_idx > 0u) seeded = red_track_ensure_seed(g_ui.sel_track);
            red_snippet_apply(g_ui.sel_track, (uint8_t)(g_ui.sel_slot - 1u), g_ui.snippet_idx);
            irq_restore(f);
            if (sel_held) {
                ui_toast3(red_snippet_cat_name(red_snippet_cat(g_ui.snippet_idx)), ": ",
                          red_snippet_code(g_ui.snippet_idx), 1350);
            } else {
                char sb[10];
                char *sp = r_cpy(sb, sb + 9, "B");
                sp = r_int(sp, sb + 9, (int32_t)g_ui.sel_slot);
                r_cpy(sp, sb + 9, ": ");
                ui_toast2(seeded ? "AUTO+ " : sb, red_snippet_code(g_ui.snippet_idx), 1300);
            }
        }
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (!d) continue;
            if (g_ui.sel_slot == 0) {
                uint32_t f = irq_save();
                red_track_adjust_src_param(g_ui.sel_track, k, d);
                irq_restore(f);
                if (k == 2 || k == 3) red_sync_synth_params();
            } else {
                uint8_t sl = (uint8_t)(g_ui.sel_slot - 1u);
                uint8_t old_t = red_block_get_type(g_ui.sel_track, sl);
                int seeded = 0;
                uint32_t f = irq_save();
                red_block_adjust_param(g_ui.sel_track, sl, k, d);
                uint8_t new_t = red_block_get_type(g_ui.sel_track, sl);
                if (new_t != RED_BLK_NONE) seeded = red_track_ensure_seed(g_ui.sel_track);
                irq_restore(f);
                if (new_t != old_t) {
                    char sb[10];
                    char *sp = r_cpy(sb, sb + 9, "B");
                    sp = r_int(sp, sb + 9, (int32_t)(sl + 1u));
                    r_cpy(sp, sb + 9, ": ");
                    ui_toast2(seeded ? "AUTO+ " : sb, new_t ? red_block_type_name(new_t) : "OFF", 1100);
                } else if (seeded) {
                    ui_toast2("AUTO+ ", red_block_type_name(new_t), 1100);
                }
            }
        }
        /* TOP 1..8 = Jump Slot [SRC, B1..B7] | OCT-/+ = scroll all up to B12 | BOT 1..8 = Track (SEL+BOT = Mute!) */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (tp >= 0 && tp < 8 && tp < (int)vis_slots) {
                    g_ui.sel_slot = (uint8_t)tp;
                } else if (b >= 0 && b < 8) {
                    if (sel_held) { g_ui.sel_combo_used = 1; ui_toggle_mute((uint8_t)b, fr); }
                    else          { g_ui.sel_track = (uint8_t)b; }
                } else if (b >= 8 && b < 16) {
                    ui_play_scale_deg(g_ui.sel_track, (int8_t)(b - 8));
                }
            }
        }
        break;
    }
    case RED_VIEW_STEPEDIT: {
        /* EDIT 2/3: In-place Step-by-Step Note Editor on existing track SRC! */
        uint8_t len = red_stepedit_len();
        if (rise_btn & (1u << B_OCTDN)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(-1); }
            else g_ui.step_cursor = (uint8_t)((g_ui.step_cursor + len - 1u) % len);
        }
        if (rise_btn & (1u << B_OCTUP)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(+1); }
            else g_ui.step_cursor = (uint8_t)((g_ui.step_cursor + 1u) % len);
        }
        int32_t d0 = plat_enc(EN_K1), d1 = plat_enc(EN_K2), d2 = plat_enc(EN_K3), d3 = plat_enc(EN_K4);
        int32_t da = plat_enc(EN_ALGO); (void)plat_enc(EN_PRESET);
        if (d0) {
            int p = ((int)g_ui.step_cursor + (d0 > 0 ? 1 : -1)) % (int)len;
            if (p < 0) p += (int)len;
            g_ui.step_cursor = (uint8_t)p;
        }
        int32_t note_d = d1 ? d1 : da;
        if (note_d) {
            uint32_t f = irq_save();
            int8_t aud = red_stepedit_adjust(g_ui.sel_track, g_ui.step_cursor, 1u, note_d);
            irq_restore(f);
            if (aud >= 0) ui_audition_note(g_ui.sel_track, aud);
        }
        if (d2) {
            uint32_t f = irq_save();
            int8_t aud = red_stepedit_adjust(g_ui.sel_track, g_ui.step_cursor, 2u, d2);
            irq_restore(f);
            if (aud >= 0) ui_audition_note(g_ui.sel_track, aud);
        }
        if (d3) {
            uint32_t f = irq_save();
            red_stepedit_adjust(g_ui.sel_track, g_ui.step_cursor, 3u, d3);
            irq_restore(f);
        }
        /* BOT 1..8 = Track (SEL+BOT = Mute!) | BOT 9..16 = Write note into active step & audition! | TOP 1..8 = Pick Step 1..8 */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (tp >= 0 && tp < (int)len) {
                    g_ui.step_cursor = (uint8_t)tp;
                } else if (b >= 0 && b < 8) {
                    if (sel_held) { g_ui.sel_combo_used = 1; ui_toggle_mute((uint8_t)b, fr); }
                    else { g_ui.sel_track = (uint8_t)b; red_stepedit_sync(g_ui.sel_track); }
                } else if (b >= 8 && b < 16) {
                    uint32_t f = irq_save();
                    int8_t aud = red_stepedit_set_note(g_ui.sel_track, g_ui.step_cursor, (int8_t)(b - 8));
                    irq_restore(f);
                    if (aud >= 0) ui_audition_note(g_ui.sel_track, aud);
                    g_ui.step_cursor = (uint8_t)((g_ui.step_cursor + 1u) % len);
                }
            }
        }
        break;
    }
    case RED_VIEW_ENV: {
        int32_t dp = plat_enc(EN_PRESET), da = plat_enc(EN_ALGO);
        if (rise_btn & (1u << B_OCTDN)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(-1); }
            else g_ui.env_page ^= 1u;
        }
        if (rise_btn & (1u << B_OCTUP)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(+1); }
            else g_ui.env_page ^= 1u;
        }
        int32_t vd = da ? da : dp;
        if (vd) {
            if (sel_held) {
                /* SEL + ALGO/PRESET: instant flip Classic Bank (1..8) <-> Math Formulas Bank (9..16)! */
                g_ui.sel_combo_used = 1;
                uint8_t cur = red_track_get_voice(g_ui.sel_track);
                uint8_t nv = (uint8_t)(cur ^ 8u);
                red_synth_param_adjust(g_ui.sel_track, 0, (int32_t)nv - (int32_t)cur);
                red_sync_synth_params();
                ui_toast3((nv >= 8u) ? "MATH: " : "CLAS: ",
                          red_track_voice_name(g_ui.sel_track, nv), "", 1150);
            } else {
                red_synth_param_adjust(g_ui.sel_track, 0, vd);
                red_sync_synth_params();
                uint8_t nv = red_track_get_voice(g_ui.sel_track);
                ui_toast3((nv >= 8u) ? "MATH: " : "VOIX: ",
                          red_track_voice_name(g_ui.sel_track, nv), "", 950);
            }
        }
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (!d) continue;
            if (g_ui.env_page == 0u) {
                if (k == 0u && sel_held) {
                    g_ui.sel_combo_used = 1;
                    uint8_t cur = red_track_get_voice(g_ui.sel_track);
                    uint8_t nv = (uint8_t)(cur ^ 8u);
                    red_synth_param_adjust(g_ui.sel_track, 0, (int32_t)nv - (int32_t)cur);
                } else {
                    red_synth_param_adjust(g_ui.sel_track, k, d);
                }
                red_sync_synth_params();
                if (k == 0u) {
                    uint8_t nv = red_track_get_voice(g_ui.sel_track);
                    ui_toast3((nv >= 8u) ? "MATH: " : "VOIX: ",
                              red_track_voice_name(g_ui.sel_track, nv), "", 950);
                }
            } else {
                red_math_param_adjust(g_ui.sel_track, k, d);
                red_sync_synth_params();
            }
        }
        /* BOT 1..8 = Pick Voice 1..8 in active Bank (SEL+BOT = flip/pick Math 9..16!) | BOT 9..16 = Play live | TOP 1..8 = Track */
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (b >= 0 && b < 8) {
                    uint8_t cur = red_track_get_voice(g_ui.sel_track);
                    uint8_t bank = sel_held ? 8u : (cur & 8u);
                    if (sel_held) g_ui.sel_combo_used = 1;
                    uint8_t nv = (uint8_t)(bank + b);
                    red_synth_param_adjust(g_ui.sel_track, 0, (int32_t)nv - (int32_t)cur);
                    red_sync_synth_params();
                    ui_toast2((nv >= 8u) ? "MATH: " : "VOIX: ", red_track_voice_name(g_ui.sel_track, nv), 950);
                    ui_audition_note(g_ui.sel_track, 60);
                } else if (b >= 8 && b < 16) {
                    ui_play_scale_deg(g_ui.sel_track, (int8_t)(b - 8));
                } else if (tp >= 0 && tp < 8) {
                    if (sel_held) { g_ui.sel_combo_used = 1; ui_toggle_mute((uint8_t)tp, fr); }
                    else          { g_ui.sel_track = (uint8_t)tp; }
                }
            }
        }
        break;
    }
    case RED_VIEW_FX: {
        (void)plat_enc(EN_PRESET); (void)plat_enc(EN_ALGO);
        if (rise_btn & (1u << B_OCTDN)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(-1); }
            else g_ui.fx_page ^= 1u;
        }
        if (rise_btn & (1u << B_OCTUP)) {
            if (sel_held) { g_ui.sel_combo_used = 1; ui_adjust_octave(+1); }
            else g_ui.fx_page ^= 1u;
        }
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) {
                red_fx_adjust((uint8_t)(g_ui.fx_page * 4u + k), d);
                red_sync_synth_params();
            }
        }
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k), tp = key_to_top(k);
                if (tp >= 0 && tp < 8) {
                    red_fx_toggle_send((uint8_t)tp);
                    red_sync_synth_params();
                    red_fx_cfg_t fx; red_fx_get(&fx);
                    int on = ((fx.send_mask >> tp) & 1u) != 0;
                    ui_toast2(R_TRK_TAG[tp], on ? " FX SEND ON" : " FX SEND OFF", 950);
                } else if (b >= 0 && b < 8) {
                    if (sel_held) { g_ui.sel_combo_used = 1; ui_toggle_mute((uint8_t)b, fr); }
                    else          { g_ui.sel_track = (uint8_t)b; }
                } else if (b >= 8 && b < 16) {
                    ui_play_scale_deg(g_ui.sel_track, (int8_t)(b - 8));
                }
            }
        }
        break;
    }
    case RED_VIEW_LFO: {
        (void)plat_enc(EN_PRESET); (void)plat_enc(EN_ALGO);
        if (rise_btn & (1u << B_OCTDN)) ui_adjust_octave(-1);
        if (rise_btn & (1u << B_OCTUP)) ui_adjust_octave(+1);
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) red_lfo_adjust(k, d);
        }
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k);
                if (b >= 0 && b < 8) {
                    if (sel_held) { g_ui.sel_combo_used = 1; ui_toggle_mute((uint8_t)b, fr); }
                    else          { g_ui.sel_track = (uint8_t)b; }
                } else if (b >= 8 && b < 16) {
                    ui_play_scale_deg(g_ui.sel_track, (int8_t)(b - 8));
                }
            }
        }
        break;
    }
    case RED_VIEW_ARP: {
        int32_t dp = plat_enc(EN_PRESET), da = plat_enc(EN_ALGO);
        int32_t sd = da ? da : dp;
        if (sd) {
            red_arp_adjust(0, sd);
            red_arp_cfg_t a; red_arp_get(&a);
            ui_toast2("ARP: ", red_arp_style_name(a.style), 900);
        }
        if (rise_btn & (1u << B_OCTDN)) ui_adjust_octave(-1);
        if (rise_btn & (1u << B_OCTUP)) ui_adjust_octave(+1);
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t d = plat_enc(EN_K1 + k);
            if (d) {
                red_arp_adjust(k, d);
                if (k == 0) {
                    red_arp_cfg_t a; red_arp_get(&a);
                    ui_toast2("ARP: ", red_arp_style_name(a.style), 900);
                }
            }
        }
        if (rise_keys) {
            for (uint32_t k = 0; k < NKEYS; k++) {
                if (!(rise_keys & (1u << k))) continue;
                int b = key_to_bot(k);
                if (b >= 0 && b < 8) {
                    red_arp_cfg_t a; red_arp_get(&a);
                    red_arp_adjust(0, (int32_t)b - (int32_t)a.style);
                    ui_toast2("ARP: ", red_arp_style_name((uint8_t)b), 900);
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
        int32_t da = plat_enc(EN_ALGO);
        if (rise_btn & (1u << B_OCTDN)) g_ui.glo_page ^= 1u;
        if (rise_btn & (1u << B_OCTUP)) g_ui.glo_page ^= 1u;
        int32_t d0 = plat_enc(EN_K1), d1 = plat_enc(EN_K2), d2 = plat_enc(EN_K3), d3 = plat_enc(EN_K4);
        if (g_ui.glo_page == 0u) {
            /* GLO 1/2: K1=BPM (40..240), K2=ROOT, K3=SCALE, K4=CHORD PROG */
            int32_t bpm_d = d0 ? d0 : da;
            if (bpm_d) {
                uint32_t f = irq_save();
                red_engine_set_bpm(red_engine_get_bpm() + (float)bpm_d);
                irq_restore(f);
                red_sync_synth_params();
            }
            if (d1) {
                int r = ((int)red_engine_get_global_root() + d1) % 12; if (r < 0) r += 12;
                red_engine_set_global_scale((uint8_t)r, red_engine_get_global_scale());
            }
            if (d2) {
                int s = ((int)red_engine_get_global_scale() + d2) % (int)RED_SCALE_COUNT; if (s < 0) s += (int)RED_SCALE_COUNT;
                red_engine_set_global_scale(red_engine_get_global_root(), (uint8_t)s);
            }
            if (d3) {
                int pr = ((int)red_engine_get_prog() + (d3 > 0 ? 1 : -1)) % (int)RED_PROG_COUNT; if (pr < 0) pr += (int)RED_PROG_COUNT;
                red_engine_set_prog((uint8_t)pr);
                ui_toast2(fr ? "ACC: " : "PROG: ", red_prog_name((uint8_t)pr), 1100);
            }
        } else {
            /* GLO 2/2: K1=LANG (FR/EN), K2=BPM Fine, K3=BANK, K4=PANIC */
            if (d0) {
                red_engine_set_lang(d0 > 0 ? 1u : 0u);
                red_ui_toast(d0 > 0 ? "LANGUE: FR" : "LANGUAGE: EN", 900);
            }
            if (d1 || da) {
                int32_t bd = d1 ? d1 : da;
                uint32_t f = irq_save(); red_engine_set_bpm(red_engine_get_bpm() + (float)bd); irq_restore(f);
                red_sync_synth_params();
            }
            if (d2) ui_shift_bank();
            if (d3) {
                uint32_t f = irq_save(); red_synth_panic(); irq_restore(f);
                red_ui_toast("AUDIO PANIC OK", 900);
            }
        }
        break;
    }
    default: break;
    }
}

/* Zero-flicker Hardware LEDs: strictly 0 (OFF), 128 (50% solid), 255 (100% solid) — NEVER dim 10..45 PWM! */
static void ui_update_leds(void)
{
    uint8_t bled[NB], kled[NKEYS];
    memset(bled, 0, sizeof(bled));
    memset(kled, 0, sizeof(kled));

    bled[B_PLAY] = red_engine_is_playing() ? 255 : 0;
    bled[B_HOME] = (g_ui.view == RED_VIEW_HOME) ? 255 : 0;
    bled[B_SEQ]  = (g_ui.view == RED_VIEW_SEQ)  ? 255 : (red_song_is_enabled() ? 128 : 0);
    bled[B_EDIT] = (g_ui.view == RED_VIEW_EDIT || g_ui.view == RED_VIEW_STEPEDIT) ? 255 : 0;
    bled[B_ENV]  = (g_ui.view == RED_VIEW_ENV)  ? 255 : 0;
    bled[B_FX]   = (g_ui.view == RED_VIEW_FX)   ? 255 : 0;
    bled[B_LFO]  = (g_ui.view == RED_VIEW_LFO)  ? 255 : 0;
    bled[B_ARP]  = (g_ui.view == RED_VIEW_ARP)  ? 255 : 0;
    bled[B_GLO]  = (g_ui.view == RED_VIEW_GLO || g_ui.view == RED_VIEW_HELP) ? 255 : 0;

    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di; red_draft_get_info(&di);
        bled[B_EDIT] = (di.active == 1) ? 255 : 0;
        bled[B_REC]  = (di.active == 2) ? 255 : 0;
        bled[B_SAVE] = 255;
        for (uint32_t k = 0; k < NKEYS; k++) kled[k] = (g_ui.prev_keys & (1u << k)) ? 255 : 0;
    } else if (g_ui.view == RED_VIEW_ENV) {
        uint8_t vc = red_track_get_voice(g_ui.sel_track);
        kled[K_BOT[vc & 7u]] = 255;
        kled[K_TOP[g_ui.sel_track & 7u]] = 255;
        kled[K_TOP[9]] = red_engine_is_testing() ? 255 : 128;
    } else if (g_ui.view == RED_VIEW_ARP) {
        red_arp_cfg_t a; red_arp_get(&a);
        kled[K_BOT[a.style & 7u]] = 255;
        kled[K_BOT[8u + (g_ui.sel_track & 7u)]] = 255;
        kled[K_TOP[9]] = 255;
    } else if (g_ui.view == RED_VIEW_SAVE) {
        bled[B_SAVE] = 255;
        bled[B_PLAY] = (g_ui.save_used & (uint8_t)(1u << g_ui.save_slot)) ? 128 : 0;
        for (uint8_t s = 0; s < RED_SAVE_SLOTS; s++)
            kled[K_BOT[s]] = (s == g_ui.save_slot) ? 255
                            : ((g_ui.save_used >> s) & 1u) ? 128 : 0;
    } else {
        int sel_shift = ((g_ui.prev_btn & (1u << B_SEL)) != 0);
        for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
            if (sel_shift) {
                kled[K_BOT[t]] = red_track_is_muted(t) ? 0 : 255;
            } else {
                kled[K_BOT[t]] = (t == g_ui.sel_track) ? 255 : (red_track_is_muted(t) ? 0 : 128);
            }
            kled[K_BOT[8u + t]] = (g_ui.prev_keys & (1u << K_BOT[8u + t])) ? 255 : 0;
        }
        if (g_ui.view == RED_VIEW_EDIT) {
            if (g_ui.sel_slot < 8u) kled[K_TOP[g_ui.sel_slot]] = 255;
        } else if (g_ui.view == RED_VIEW_STEPEDIT) {
            kled[K_TOP[g_ui.step_cursor & 7u]] = 255;
        } else if (g_ui.view == RED_VIEW_FX) {
            red_fx_cfg_t fx; red_fx_get(&fx);
            for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) kled[K_TOP[t]] = ((fx.send_mask >> t) & 1u) ? 255 : 0;
        } else {
            kled[K_TOP[red_scene_get_active() & 7u]] = 255;
        }
        kled[K_TOP[8]]  = (g_ui.sel_track >= 4u) ? 255 : 0;
        kled[K_TOP[9]]  = (red_engine_is_testing() || g_ui.view == RED_VIEW_EDIT || g_ui.view == RED_VIEW_STEPEDIT) ? 255 : 0;
        kled[K_TOP[10]] = red_song_is_enabled() ? 255 : 0;
    }
    plat_leds(bled, kled);
}

static void ui_frame(void)
{
    ui_input_only();
    ui_update_leds();
    ui_draw_all();
}
