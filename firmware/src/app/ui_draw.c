/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * 3-band Canvas UI renderer (240x240 RGB565, zero black strips, dirty-hash SPI throttling). */

/* ---- REDOUTABLE Submarine Terminal Color Palette ---- */
#define R_BG       RGB(8, 12, 18)      /* deep abyssal background */
#define R_HDR      RGB(12, 22, 34)     /* sonar header bar */
#define R_CARD     RGB(16, 26, 38)     /* knob / panel card */
#define R_CARD_HI  RGB(24, 42, 60)     /* active card / selected slot */
#define R_BORDER   RGB(36, 56, 76)     /* crisp 1px rule */
#define R_TXT      RGB(235, 244, 250)  /* primary bright white-cyan */
#define R_DIM      RGB(108, 126, 144)  /* secondary labels */
#define R_MUTE     RGB(62, 72, 84)     /* muted track text */
#define R_ACCENT   RGB(64, 212, 248)   /* sonar cyan */
#define R_REC      RGB(248, 76, 76)    /* live record red */
#define R_SWAP     RGB(255, 198, 64)   /* Sonic Pi pending hot-swap gold */

static const uint16_t R_TRK_COL[RED_NUM_TRACKS] = {
    RGB(64, 212, 248),  /* T1 BASS  - Sonar Cyan */
    RGB(255, 182, 64),  /* T2 PLUCK - Warm Amber */
    RGB(192, 134, 255), /* T3 LEAD  - Electric Violet */
    RGB(86, 232, 142),  /* T4 DRUMS - Seafoam Green */
};

static const char *const R_TRK_TAG[RED_NUM_TRACKS] = {"T1", "T2", "T3", "T4"};
static const char *const R_TRK_NAME[RED_NUM_TRACKS] = {"BAS", "PLK", "LED", "DRM"};

/* Pure ASCII string helpers (no snprintf) */
static char *r_cpy(char *p, char *end, const char *s)
{
    while (*s && p < end) *p++ = *s++;
    *p = '\0';
    return p;
}

static char *r_int(char *p, char *end, int32_t v)
{
    char tmp[12];
    int n = 0;
    if (v < 0) { if (p < end) *p++ = '-'; v = -v; }
    if (v == 0) { if (p < end) *p++ = '0'; *p = '\0'; return p; }
    while (v > 0 && n < 11) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n > 0 && p < end) *p++ = tmp[--n];
    *p = '\0';
    return p;
}

static void cv_text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    int32_t w = text_w(f, s);
    cv_text(cx - w / 2, y, f, s, c);
}

static void cv_text_r(int32_t rx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    int32_t w = text_w(f, s);
    cv_text(rx - w, y, f, s, c);
}

static void cv_box_outline(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}

static uint32_t fnv_mix(uint32_t h, uint32_t v)
{
    return (h ^ v) * 16777619u;
}

/* ==================== BAND 1: HEADER + SONAR BAR (y = 0, h = 36) ==================== */
static void draw_header_band(void)
{
    int playing = red_engine_is_playing();
    uint32_t cyc = red_engine_get_cycle();
    float ph = red_engine_get_phase();
    uint32_t sonar_px = playing ? (uint32_t)(ph * 240.0f) : 0u;
    if (sonar_px > 240u) sonar_px = 240u;

    int has_toast = (g_ui.toast_msg[0] && (int32_t)(g_ui.toast_until_ms - plat_ms()) > 0);

    uint32_t sig = 2166136261u;
    sig = fnv_mix(sig, g_ui.view);
    sig = fnv_mix(sig, g_ui.sel_track);
    sig = fnv_mix(sig, (uint32_t)playing);
    sig = fnv_mix(sig, (uint32_t)red_engine_get_bpm());
    sig = fnv_mix(sig, red_engine_get_global_root());
    sig = fnv_mix(sig, red_engine_get_global_scale());
    sig = fnv_mix(sig, sonar_px >> 1); /* 2px step resolution keeps SPI traffic light */
    sig = fnv_mix(sig, cyc);
    sig = fnv_mix(sig, (uint32_t)has_toast);
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        sig = fnv_mix(sig, (uint32_t)(red_track_is_muted(t) | (red_track_has_pending(t) << 1)));
    }
    if (!g_ui.force_redraw && sig == g_ui.sig_hdr) return;
    g_ui.sig_hdr = sig;

    cv_begin(240, 36, R_HDR);

    /* Left: Track selector pills T1..T4 (or toast banner!) */
    if (has_toast) {
        cv_rect(4, 4, 146, 22, R_CARD_HI);
        cv_box_outline(4, 4, 146, 22, R_ACCENT);
        cv_text_c(77, 8, &FONT_U2, g_ui.toast_msg, R_TXT);
    } else {
        for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
            int32_t x = 4 + (int32_t)t * 34;
            int muted = red_track_is_muted(t);
            int sel   = (t == g_ui.sel_track);
            int pend  = red_track_has_pending(t);
            uint16_t col = muted ? R_MUTE : R_TRK_COL[t];
            uint16_t bg  = sel ? col : R_CARD;
            uint16_t fg  = sel ? R_BG : col;
            cv_rect(x, 5, 30, 20, bg);
            if (!sel) cv_box_outline(x, 5, 30, 20, muted ? R_BORDER : col);
            cv_text_c(x + 15, 8, &FONT_U2, R_TRK_TAG[t], fg);
            if (pend) {
                /* Small gold pip indicating Sonic Pi hot-swap queued for next cycle */
                cv_rect(x + 24, 6, 4, 4, R_SWAP);
            }
        }
    }

    /* Right: Global Scale + BPM + Play/Rec state */
    {
        char b[24];
        char *p = b, *end = b + sizeof(b) - 1;
        p = r_cpy(p, end, RED_NOTE_NAMES[red_engine_get_global_root() % 12u]);
        p = r_cpy(p, end, " ");
        p = r_cpy(p, end, RED_SCALES[red_engine_get_global_scale() % RED_SCALE_COUNT].name);
        cv_text_r(235, 3, &FONT_U2, b, R_DIM);

        p = b;
        red_draft_info_t di;
        red_draft_get_info(&di);
        if (di.active == 2) {
            p = r_cpy(p, end, "REC ");
        } else if (playing) {
            p = r_cpy(p, end, ">");
            p = r_int(p, end, (int32_t)(cyc % 99u) + 1);
            p = r_cpy(p, end, " ");
        } else {
            p = r_cpy(p, end, "|| ");
        }
        p = r_int(p, end, (int32_t)red_engine_get_bpm());
        uint16_t sc = (di.active == 2) ? R_REC : (playing ? R_ACCENT : R_TXT);
        cv_text_r(235, 17, &FONT_U2, b, sc);
    }

    /* Bottom 3px Sonar Phase Progress Bar */
    cv_rect(0, 32, 240, 4, RGB(14, 24, 34));
    if (sonar_px > 0) {
        cv_rect(0, 33, (int32_t)sonar_px, 2, R_TRK_COL[g_ui.sel_track]);
        /* Bright sonar head */
        int32_t hx = (int32_t)sonar_px - 3;
        if (hx < 0) hx = 0;
        cv_rect(hx, 32, 4, 4, R_TXT);
    }
    cv_blit(0, 0);
}

/* ==================== BAND 2: WORKSPACE (y = 36, h = 124) ==================== */
static void draw_body_main(void)
{
    uint8_t st = g_ui.sel_track;
    uint16_t tcol = R_TRK_COL[st];
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);

    /* 1. Compact 4-track overview rows (y = 2..57, 14px each) */
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        int32_t y = 2 + (int32_t)t * 14;
        int is_sel = (t == st);
        int muted  = red_track_is_muted(t);
        if (is_sel) {
            cv_rect(2, y, 236, 13, RGB(16, 28, 42));
            cv_rect(2, y, 3, 13, muted ? R_MUTE : R_TRK_COL[t]);
        } else {
            cv_rect(2, y + 2, 2, 9, muted ? R_MUTE : R_TRK_COL[t]);
        }
        cv_text(8, y - 1, &FONT_U2, R_TRK_NAME[t], muted ? R_MUTE : R_TRK_COL[t]);

        char line[64];
        red_track_format_line(t, line, sizeof(line), 0, 0);
        /* Truncate neatly if > 32 chars */
        if (line[31]) { line[31] = '.'; line[32] = '\0'; }
        cv_text(38, y - 1, &FONT_U2, muted ? "(MUTE)" : line,
                muted ? R_MUTE : (is_sel ? R_TXT : R_DIM));
    }

    /* Separator */
    cv_rect(0, 60, 240, 1, R_BORDER);

    /* 2. Pipeline Strip: [SRC] > [B1] > [B2] > [B3] (y = 64..84) */
    for (uint8_t s = 0; s < 4u; s++) {
        int32_t x = 4 + (int32_t)s * 59;
        int is_slot = (s == g_ui.sel_slot);
        char label[12];
        if (s == 0) {
            r_cpy(label, label + sizeof(label) - 1, "SRC");
        } else {
            uint8_t bt = red_block_get_type(st, (uint8_t)(s - 1u));
            r_cpy(label, label + sizeof(label) - 1, bt ? red_block_type_name(bt) : "---");
        }
        uint16_t bg = is_slot ? tcol : R_CARD;
        uint16_t fg = is_slot ? R_BG : ((s == 0 || red_block_get_type(st, (uint8_t)(s - 1u))) ? R_TXT : R_DIM);
        cv_rect(x, 64, 54, 19, bg);
        if (!is_slot) cv_box_outline(x, 64, 54, 19, R_BORDER);
        cv_text_c(x + 27, 66, &FONT_U2, label, fg);
        if (s < 3u) {
            cv_text(x + 54, 66, &FONT_U2, ">", R_DIM);
        }
    }

    /* 3. Enlarged Focus One-Liner with live AST playhead highlight (y = 87..109) */
    {
        char line[80];
        uint16_t hl0 = 0, hl1 = 0;
        red_track_format_line(st, line, sizeof(line), &hl0, &hl1);

        cv_rect(4, 86, 232, 22, RGB(12, 20, 30));
        cv_box_outline(4, 86, 232, 22, tcol);

        const felucca_font_t *f = (text_w(&FONT_U1, line) <= 222) ? &FONT_U1 : &FONT_U2;
        int32_t tx = 10;
        int32_t ty = (f == &FONT_U1) ? 89 : 90;

        /* Highlight box under active AST leaf while playing */
        if (red_engine_is_playing() && hl1 > hl0 && hl1 <= 79u) {
            char pre[80], tok[24];
            uint32_t i;
            for (i = 0; i < hl0; i++) pre[i] = line[i];
            pre[hl0] = '\0';
            uint32_t tlen = hl1 - hl0;
            if (tlen > 22u) tlen = 22u;
            for (i = 0; i < tlen; i++) tok[i] = line[hl0 + i];
            tok[tlen] = '\0';
            int32_t px = tx + text_w(f, pre);
            int32_t pw = text_w(f, tok);
            if (px + pw < 234) {
                cv_rect(px - 2, 88, pw + 4, 18, RGB(34, 68, 92));
            }
        }
        cv_text(tx, ty, f, line, R_TXT);
    }

    /* 4. Context hint footer (y = 110..123) */
    cv_text_c(120, 110, &FONT_U2,
              fr ? "EDIT:Pas ` REC:Live ` Hold SEL:Aide"
                 : "EDIT:Step ` REC:Live ` Hold SEL:Help",
              R_DIM);

    cv_blit(0, 36);
}

static void draw_body_draft(void)
{
    red_draft_info_t di;
    red_draft_get_info(&di);
    uint16_t tcol = R_TRK_COL[di.track % RED_NUM_TRACKS];
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);

    /* Top mode banner */
    {
        char hdr[40];
        char *p = hdr, *end = hdr + sizeof(hdr) - 1;
        if (di.active == 1) {
            p = r_cpy(p, end, fr ? "PAS " : "STEP ");
            p = r_cpy(p, end, R_TRK_TAG[di.track]);
            p = r_cpy(p, end, " [");
            p = r_int(p, end, (int32_t)di.step_cursor);
            p = r_cpy(p, end, "]");
        } else {
            p = r_cpy(p, end, fr ? "LIVE REC " : "LIVE REC ");
            p = r_cpy(p, end, R_TRK_TAG[di.track]);
            p = r_cpy(p, end, " (");
            p = r_int(p, end, (int32_t)di.raw_count);
            p = r_cpy(p, end, ")");
        }
        cv_text(6, 2, &FONT_U2, hdr, (di.active == 2) ? R_REC : tcol);
        cv_text_r(234, 2, &FONT_U2, fr ? "SAVE:OK ` HOME:Annul" : "SAVE:OK ` HOME:Cancel", R_DIM);
    }

    /* MusicLab Visual Grid Timeline (y = 18..76, height = 58px) */
    {
        uint8_t types[16];
        int8_t  vals[16];
        uint32_t gsz = red_draft_get_grid(types, vals, 16);
        if (gsz == 0) gsz = 8;

        cv_rect(4, 18, 232, 56, RGB(12, 18, 26));
        cv_box_outline(4, 18, 232, 56, R_BORDER);

        int32_t cell_w = 228 / (int32_t)gsz;
        int32_t x0 = 6 + (228 - cell_w * (int32_t)gsz) / 2;

        for (uint32_t i = 0; i < gsz; i++) {
            int32_t cx = x0 + (int32_t)i * cell_w;
            /* Beat divider every 4 steps (or 3 for 12-grid) */
            uint32_t beat = (gsz == 12u) ? 3u : 4u;
            if (i > 0 && (i % beat) == 0) {
                cv_rect(cx - 1, 19, 1, 54, RGB(32, 48, 66));
            }
            /* Step cursor highlight in Step-Capture mode */
            if (di.active == 1 && (i == (di.step_cursor % gsz))) {
                cv_rect(cx, 19, cell_w - 1, 54, RGB(24, 38, 52));
            }
            if (types[i] == RED_NODE_NOTE) {
                /* Height proportional to pitch/degree */
                int v = (int)vals[i];
                int norm = (v >= 0 && v <= 24) ? (v % 12) : ((v & 15) % 12);
                int32_t bar_h = 12 + (norm * 36) / 11;
                if (bar_h > 48) bar_h = 48;
                cv_rect(cx + 1, 72 - bar_h, cell_w - 2, bar_h, tcol);
                cv_rect(cx + 1, 72 - bar_h, cell_w - 2, 3, R_TXT);
            } else if (types[i] == RED_NODE_HOLD) {
                cv_rect(cx, 54, cell_w - 1, 8, RGB(50, 110, 140));
            } else {
                /* Rest dot */
                cv_rect(cx + cell_w / 2 - 1, 66, 2, 2, R_BORDER);
            }
        }

        /* Live sonar playhead across timeline */
        if (red_engine_is_playing()) {
            int32_t px = x0 + (int32_t)(red_engine_get_phase() * (float)(cell_w * (int32_t)gsz));
            cv_rect(px, 19, 2, 54, R_TXT);
        }
    }

    /* Live Compressed One-Liner Preview (y = 78..104) */
    {
        char prev[72];
        red_draft_format_preview(prev, sizeof(prev));
        cv_rect(4, 78, 232, 26, RGB(14, 24, 36));
        cv_box_outline(4, 78, 232, 26, tcol);
        const felucca_font_t *f = (text_w(&FONT_U1, prev) <= 220) ? &FONT_U1 : &FONT_U2;
        cv_text_c(120, (f == &FONT_U1) ? 83 : 84, f, prev, R_TXT);
    }

    /* Bottom shortcut hint */
    cv_text_c(120, 108, &FONT_U2,
              (di.active == 1)
                  ? (fr ? "SEL:~  ENV:_  GLO:Undo  FX:Vider" : "SEL:~  ENV:_  GLO:Undo  FX:Clear")
                  : (fr ? "Clavier:Rec  GLO:Undo  FX:Vider" : "Keys:Rec  GLO:Undo  FX:Clear"),
              R_DIM);

    cv_blit(0, 36);
}

static void draw_body_global(void)
{
    int fr = (red_engine_get_lang() != 0);
    cv_begin(240, 124, R_BG);

    cv_text(8, 4, &FONT_U1, "GLOBAL", R_ACCENT);
    {
        char ver[24];
        char *p = r_cpy(ver, ver + sizeof(ver) - 1, "REDOUTABLE v");
        r_cpy(p, ver + sizeof(ver) - 1, RED_VERSION);
        cv_text_r(232, 5, &FONT_U2, ver, R_DIM);
    }
    cv_rect(4, 24, 232, 1, R_BORDER);

    /* System & Flash telemetry */
    {
        char line[48];
        char *p = r_cpy(line, line + sizeof(line) - 1, "CPU0: ");
        p = r_int(p, line + sizeof(line) - 1, (int32_t)plat_cpu_pct());
        p = r_cpy(p, line + sizeof(line) - 1, "%   RAM: ");
        p = r_int(p, line + sizeof(line) - 1, (int32_t)(plat_ram_used() / 1024u));
        p = r_cpy(p, line + sizeof(line) - 1, "/98 KB");
        cv_text(8, 32, &FONT_U2, line, R_TXT);
    }
    {
        char line[48];
        int clean = (g_ui.saved_hash != 0u && g_ui.saved_hash == red_state_hash());
        r_cpy(line, line + sizeof(line) - 1,
              clean ? (fr ? "Flash: Projet sauvegarde (OK)" : "Flash: Project saved (clean)")
                    : (fr ? "Flash: Modifie (appuyer SAVE)" : "Flash: Modified (press SAVE)"));
        cv_text(8, 52, &FONT_U2, line, clean ? R_TRK_COL[3] : R_SWAP);
    }
    cv_text(8, 72, &FONT_U2,
            fr ? "MIDI Out: USB + TRS (Canaux 1 a 4)"
               : "MIDI Out: USB + TRS (Channels 1..4)",
            R_DIM);
    cv_text(8, 90, &FONT_U2,
            fr ? "Gamme FoxDot partagee sur T1..T3"
               : "FoxDot global scale shared on T1..T3",
            R_DIM);
    cv_text_c(120, 108, &FONT_U2,
              fr ? "SAVE:Sauver Flash ` ARP:Aide ` HOME:Retour"
                 : "SAVE:Save Flash ` ARP:Help ` HOME:Back",
              R_ACCENT);

    cv_blit(0, 36);
}

static void draw_body_help(void)
{
    int fr = (red_engine_get_lang() != 0);
    const red_help_card_t *card = &RED_HELP_CARDS[g_ui.help_page % RED_HELP_PAGES];

    cv_begin(240, 124, R_BG);
    cv_rect(4, 2, 232, 20, R_CARD_HI);
    cv_box_outline(4, 2, 232, 20, R_ACCENT);
    cv_text(10, 5, &FONT_U2, fr ? card->title_fr : card->title_en, R_ACCENT);
    cv_text_r(230, 5, &FONT_U2, fr ? "[FR]" : "[EN]", R_SWAP);

    for (uint32_t i = 0; i < RED_HELP_LINES; i++) {
        const char *ln = fr ? card->fr[i] : card->en[i];
        cv_text(8, 26 + (int32_t)i * 16, &FONT_U2, ln, (i == 0) ? R_TXT : RGB(200, 218, 232));
    }
    cv_blit(0, 36);
}

static void draw_body_band(void)
{
    uint32_t sig = 2166136261u;
    sig = fnv_mix(sig, g_ui.view);
    sig = fnv_mix(sig, g_ui.sel_track);
    sig = fnv_mix(sig, g_ui.sel_slot);
    sig = fnv_mix(sig, g_ui.help_page);
    sig = fnv_mix(sig, red_engine_get_lang());
    sig = fnv_mix(sig, red_state_hash());
    sig = fnv_mix(sig, (uint32_t)red_engine_is_playing());
    if (g_ui.view == RED_VIEW_MAIN) {
        sig = fnv_mix(sig, red_track_active_leaf(g_ui.sel_track));
    } else if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di;
        red_draft_get_info(&di);
        sig = fnv_mix(sig, (uint32_t)di.active | ((uint32_t)di.grid_idx << 4) |
                           ((uint32_t)di.cycles_idx << 8) | ((uint32_t)di.relative_mode << 12) |
                           ((uint32_t)di.legato_pct << 16) | ((uint32_t)di.step_cursor << 24));
        sig = fnv_mix(sig, di.raw_count);
        if (red_engine_is_playing()) {
            sig = fnv_mix(sig, (uint32_t)(red_engine_get_phase() * 64.0f));
        }
    } else if (g_ui.view == RED_VIEW_GLO) {
        sig = fnv_mix(sig, plat_cpu_pct());
        sig = fnv_mix(sig, g_ui.saved_hash);
    }

    if (!g_ui.force_redraw && sig == g_ui.sig_body) return;
    g_ui.sig_body = sig;

    if (g_ui.view == RED_VIEW_DRAFT) draw_body_draft();
    else if (g_ui.view == RED_VIEW_GLO) draw_body_global();
    else if (g_ui.view == RED_VIEW_HELP) draw_body_help();
    else draw_body_main();
}

/* ==================== BAND 3: 4 KNOB CARDS K1..K4 (y = 160, h = 80) ==================== */
static void draw_knobs_band(void)
{
    uint8_t st = g_ui.sel_track;
    uint8_t sl = g_ui.sel_slot;
    int fr = (red_engine_get_lang() != 0);

    uint32_t sig = 2166136261u;
    sig = fnv_mix(sig, g_ui.view);
    sig = fnv_mix(sig, st);
    sig = fnv_mix(sig, sl);
    sig = fnv_mix(sig, g_ui.help_page);
    sig = fnv_mix(sig, red_engine_get_lang());
    sig = fnv_mix(sig, red_state_hash());
    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di;
        red_draft_get_info(&di);
        sig = fnv_mix(sig, (uint32_t)di.grid_idx | ((uint32_t)di.cycles_idx << 4) |
                           ((uint32_t)di.relative_mode << 8) | ((uint32_t)di.legato_pct << 12));
    }
    if (!g_ui.force_redraw && sig == g_ui.sig_knobs) return;
    g_ui.sig_knobs = sig;

    cv_begin(240, 80, RGB(6, 10, 15));
    cv_rect(0, 0, 240, 1, R_BORDER);

    if (g_ui.view == RED_VIEW_HELP) {
        /* Help navigation bar */
        cv_rect(6, 10, 228, 60, R_CARD);
        cv_box_outline(6, 10, 228, 60, R_BORDER);
        cv_text_c(120, 18, &FONT_U2,
                  fr ? "SELECT / OCT- / OCT+ : Changer page"
                     : "SELECT / OCT- / OCT+ : Change page",
                  R_TXT);
        cv_text_c(120, 36, &FONT_U2,
                  fr ? "K1 : Langue FR / EN" : "K1 : Language EN / FR",
                  R_SWAP);
        cv_text_c(120, 52, &FONT_U2,
                  fr ? "HOME / ARP / SEL : Fermer l'aide"
                     : "HOME / ARP / SEL : Close help",
                  R_DIM);
        cv_blit(0, 160);
        return;
    }

    const char *labels[4] = {"---", "---", "---", "---"};
    char vals[4][12];
    int32_t pct[4] = {0, 0, 0, 0};
    uint16_t accent = R_TRK_COL[st];

    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di;
        red_draft_get_info(&di);
        static const char *const G_STR[4] = {"4", "8", "12", "16"};
        static const char *const C_STR[4] = {"0.5", "1", "2", "4"};
        labels[0] = fr ? "GRIL" : "GRID";
        labels[1] = "CYC";
        labels[2] = "MODE";
        labels[3] = "LEG";
        r_cpy(vals[0], vals[0] + 11, G_STR[di.grid_idx % 4u]);
        r_cpy(vals[1], vals[1] + 11, C_STR[di.cycles_idx % 4u]);
        r_cpy(vals[2], vals[2] + 11, di.relative_mode ? "REL" : "ABS");
        char *p = r_int(vals[3], vals[3] + 11, (int32_t)di.legato_pct);
        r_cpy(p, vals[3] + 11, "%");
        pct[0] = (di.grid_idx + 1) * 25;
        pct[1] = (di.cycles_idx + 1) * 25;
        pct[2] = di.relative_mode ? 100 : 30;
        pct[3] = di.legato_pct;
        if (di.active == 2) accent = R_REC;
    } else if (g_ui.view == RED_VIEW_GLO) {
        accent = R_ACCENT;
        labels[0] = "ROOT";
        labels[1] = fr ? "GAMM" : "SCL";
        labels[2] = "LANG";
        labels[3] = "DRIV";
        r_cpy(vals[0], vals[0] + 11, RED_NOTE_NAMES[red_engine_get_global_root() % 12u]);
        r_cpy(vals[1], vals[1] + 11, RED_SCALES[red_engine_get_global_scale() % RED_SCALE_COUNT].name);
        r_cpy(vals[2], vals[2] + 11, fr ? "FR" : "EN");
        char *p = r_int(vals[3], vals[3] + 11, (int32_t)red_engine_get_drive());
        r_cpy(p, vals[3] + 11, "%");
        pct[0] = (red_engine_get_global_root() * 100) / 11;
        pct[1] = (red_engine_get_global_scale() * 100) / (RED_SCALE_COUNT - 1);
        pct[2] = fr ? 100 : 35;
        pct[3] = red_engine_get_drive();
    } else if (sl == 0) {
        /* SRC slot parameters */
        labels[0] = "CYC";
        labels[1] = "TRNS";
        labels[2] = "TONE";
        labels[3] = "LVL";
        for (uint8_t k = 0; k < 4u; k++) {
            red_track_format_src_param(st, k, vals[k], sizeof(vals[k]));
        }
        pct[0] = (red_track_get_src_param(st, 0) + 1) * 25;
        pct[1] = ((red_track_get_src_param(st, 1) + 12) * 100) / 24;
        pct[2] = red_track_get_src_param(st, 2);
        pct[3] = red_track_get_src_param(st, 3);
    } else {
        /* Block B1..B3 parameters */
        uint8_t bidx = (uint8_t)(sl - 1u);
        uint8_t bt = red_block_get_type(st, bidx);
        for (uint8_t k = 0; k < 4u; k++) {
            labels[k] = red_block_param_label(st, bidx, k);
            red_block_format_param(st, bidx, k, vals[k], sizeof(vals[k]));
            int16_t raw = red_block_get_param(st, bidx, k);
            if (bt == RED_BLK_EUC) {
                pct[k] = (k == 3) ? raw : ((raw * 100) / 16);
            } else if (bt == RED_BLK_SCALE) {
                if (k == 0) pct[k] = (raw * 100) / (RED_SCALE_COUNT - 1);
                else if (k == 1) pct[k] = (raw * 100) / 11;
                else if (k == 2) pct[k] = ((raw + 12) * 100) / 24;
                else pct[k] = ((raw + 2) * 100) / 4;
            } else if (bt == RED_BLK_EVERY) {
                if (k == 0) pct[k] = (raw * 100) / 8;
                else if (k == 1) pct[k] = ((raw + 1) * 25);
                else if (k == 2) pct[k] = raw;
                else pct[k] = (raw * 100) / 7;
            } else if (bt == RED_BLK_DEGRADE) {
                if (k == 0) pct[k] = (raw + 1) * 33;
                else if (k == 1) pct[k] = raw ? 100 : 0;
                else pct[k] = raw;
            } else {
                pct[k] = 0;
            }
        }
    }

    for (uint8_t k = 0; k < 4u; k++) {
        int32_t x = 3 + (int32_t)k * 59;
        cv_rect(x, 6, 56, 68, R_CARD);
        cv_rect(x, 6, 56, 3, accent);

        char ktag[4] = {'K', (char)('1' + k), 0, 0};
        cv_text(x + 4, 12, &FONT_U2, ktag, R_DIM);
        cv_text_r(x + 52, 12, &FONT_U2, labels[k], R_TXT);

        const felucca_font_t *vf = (text_w(&FONT_S, vals[k]) <= 50) ? &FONT_S : &FONT_U2;
        cv_text_c(x + 28, (vf == &FONT_S) ? 32 : 35, vf, vals[k], accent);

        /* Horizontal bar gauge */
        int32_t p = pct[k];
        if (p < 0) p = 0;
        if (p > 100) p = 100;
        cv_rect(x + 5, 62, 46, 5, RGB(10, 16, 24));
        if (p > 0) {
            cv_rect(x + 5, 62, (46 * p) / 100, 5, accent);
        }
    }
    cv_blit(0, 160);
}

static void ui_say(const char *line1, const char *line2)
{
    cv_begin(240, 80, R_HDR);
    cv_box_outline(8, 8, 224, 64, R_ACCENT);
    cv_text_c(120, 18, &FONT_S, line1, R_TXT);
    cv_text_c(120, 44, &FONT_S, line2, R_ACCENT);
    cv_blit(0, 80);
    lcd_sync();
    g_ui.force_redraw = 1;
}

static void ui_draw_all(void)
{
    draw_header_band();
    draw_body_band();
    draw_knobs_band();
    g_ui.force_redraw = 0;
}
