/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * 3-band Canvas UI renderer for all 10 intuitive views (v0.1.0). */

#define R_BG       RGB(8, 12, 18)
#define R_HDR      RGB(12, 22, 34)
#define R_CARD     RGB(16, 26, 38)
#define R_CARD_HI  RGB(24, 42, 60)
#define R_BORDER   RGB(36, 56, 76)
#define R_TXT      RGB(235, 244, 250)
#define R_DIM      RGB(108, 126, 144)
#define R_MUTE     RGB(62, 72, 84)
#define R_ACCENT   RGB(64, 212, 248)
#define R_REC      RGB(248, 76, 76)
#define R_SWAP     RGB(255, 198, 64)

static const uint16_t R_TRK_COL[RED_NUM_TRACKS] = {
    RGB(64, 212, 248),  /* T1 BAS - Sonar Cyan */
    RGB(255, 182, 64),  /* T2 PLK - Warm Amber */
    RGB(192, 134, 255), /* T3 LED - Electric Violet */
    RGB(86, 232, 142),  /* T4 DRM - Seafoam Green */
    RGB(80, 150, 255),  /* T5 SUB - Deep Cobalt */
    RGB(255, 138, 86),  /* T6 PAD - Coral Orange */
    RGB(245, 110, 210), /* T7 SYN - Neon Magenta */
    RGB(165, 240, 100), /* T8 PRC - Electric Lime */
};

static const char *const R_TRK_TAG[RED_NUM_TRACKS]  = {"T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8"};
static const char *const R_TRK_NAME[RED_NUM_TRACKS] = {"BAS", "PLK", "LED", "DRM", "SUB", "PAD", "SYN", "PRC"};
static const char *const R_SC_CHAR[5] = {"A", "B", "C", "D", "-"};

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
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

static void cv_text_r(int32_t rx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(rx - text_w(f, s), y, f, s, c);
}

static void cv_box_outline(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}

static uint32_t fnv_mix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

/* ==================== BAND 1: HEADER + SONAR PHASE BAR (y = 0, h = 36) ==================== */
static void draw_header_band(void)
{
    int playing = red_engine_is_playing();
    uint32_t cyc = red_engine_get_cycle();
    float ph = red_engine_get_phase();
    uint32_t sonar_px = playing ? (uint32_t)(ph * 240.0f) : 0u;
    if (sonar_px > 240u) sonar_px = 240u;

    int has_toast = (g_ui.toast_msg[0] && (int32_t)(g_ui.toast_until_ms - plat_ms()) > 0);
    uint8_t sc = red_scene_get_active();
    int8_t  ps = red_scene_get_pending();

    uint32_t sig = 2166136261u;
    sig = fnv_mix(sig, g_ui.view | ((uint32_t)g_ui.sel_track << 4) | ((uint32_t)sc << 8) | ((uint32_t)(uint8_t)ps << 12));
    sig = fnv_mix(sig, (uint32_t)playing | ((uint32_t)red_song_is_enabled() << 1) | ((uint32_t)has_toast << 2));
    sig = fnv_mix(sig, (uint32_t)red_engine_get_bpm() | ((uint32_t)red_engine_get_global_root() << 10) | ((uint32_t)red_engine_get_global_scale() << 16));
    sig = fnv_mix(sig, (sonar_px >> 1) | (cyc << 8));
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        sig = fnv_mix(sig, (uint32_t)(red_track_is_muted(t) | (red_track_has_pending(t) << 1)));
    }
    if (!g_ui.force_redraw && sig == g_ui.sig_hdr) return;
    g_ui.sig_hdr = sig;

    cv_begin(240, 36, R_HDR);

    if (has_toast) {
        cv_rect(4, 4, 152, 22, R_CARD_HI);
        cv_box_outline(4, 4, 152, 22, R_ACCENT);
        cv_text_c(80, 8, &FONT_U2, g_ui.toast_msg, R_TXT);
    } else {
        /* Track pills for active bank (T1..T4 or T5..T8) */
        uint8_t bank_base = (g_ui.sel_track >= 4u) ? 4u : 0u;
        for (uint8_t i = 0; i < 4u; i++) {
            uint8_t t = (uint8_t)(bank_base + i);
            int32_t x = 4 + (int32_t)i * 31;
            int muted = red_track_is_muted(t);
            int sel   = (t == g_ui.sel_track);
            int pend  = red_track_has_pending(t);
            uint16_t col = muted ? R_MUTE : R_TRK_COL[t];
            cv_rect(x, 5, 28, 20, sel ? col : R_CARD);
            if (!sel) cv_box_outline(x, 5, 28, 20, muted ? R_BORDER : col);
            cv_text_c(x + 14, 8, &FONT_U2, R_TRK_TAG[t], sel ? R_BG : col);
            if (pend) cv_rect(x + 22, 6, 4, 4, R_SWAP);
        }
        /* Active Scene badge [A..D] + Song indicator */
        int32_t sx = 130;
        uint16_t scol = red_song_is_enabled() ? R_SWAP : R_ACCENT;
        cv_rect(sx, 5, 26, 20, R_CARD_HI);
        cv_box_outline(sx, 5, 26, 20, (ps >= 0) ? R_SWAP : scol);
        char sb[4] = {R_SC_CHAR[sc][0], red_song_is_enabled() ? '*' : 0, 0, 0};
        cv_text_c(sx + 13, 8, &FONT_U2, sb, (ps >= 0) ? R_SWAP : scol);
    }

    /* Right: Global Scale + BPM / Play / Rec */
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
        if (di.active == 2)      p = r_cpy(p, end, "REC ");
        else if (playing) { p = r_cpy(p, end, ">"); p = r_int(p, end, (int32_t)(cyc % 99u) + 1); p = r_cpy(p, end, " "); }
        else                     p = r_cpy(p, end, "|| ");
        p = r_int(p, end, (int32_t)red_engine_get_bpm());
        cv_text_r(235, 17, &FONT_U2, b, (di.active == 2) ? R_REC : (playing ? R_ACCENT : R_TXT));
    }

    /* Bottom 4px Sonar Phase Bar */
    cv_rect(0, 32, 240, 4, RGB(14, 24, 34));
    if (sonar_px > 0) {
        cv_rect(0, 33, (int32_t)sonar_px, 2, R_TRK_COL[g_ui.sel_track]);
        int32_t hx = (int32_t)sonar_px - 3;
        if (hx < 0) hx = 0;
        cv_rect(hx, 32, 4, 4, R_TXT);
    }
    cv_blit(0, 0);
}

/* ==================== BAND 2: WORKSPACE (y = 36, h = 124) ==================== */

/* 1. HOME: Global Live Code Terminal (Strudel / Sonic Pi stack) */
static void draw_body_home(void)
{
    int fr = (red_engine_get_lang() != 0);
    int playing = red_engine_is_playing();
    cv_begin(240, 124, R_BG);

    /* Title bar: LIVE CODE + Pack name + Scene + Active Bank (1-4 or 5-8) */
    uint8_t bank_base = (g_ui.sel_track >= 4u) ? 4u : 0u;
    {
        char hdr[40];
        char *p = r_cpy(hdr, hdr + sizeof(hdr) - 1, "stack( // ");
        p = r_cpy(p, hdr + sizeof(hdr) - 1, red_pack_name(red_pack_get_active()));
        p = r_cpy(p, hdr + sizeof(hdr) - 1, " [");
        p = r_cpy(p, hdr + sizeof(hdr) - 1, R_SC_CHAR[red_scene_get_active()]);
        r_cpy(p, hdr + sizeof(hdr) - 1, red_song_is_enabled() ? " SONG]" : "]");
        cv_text(6, 1, &FONT_U2, hdr, R_ACCENT);
        cv_text_r(234, 1, &FONT_U2, bank_base ? "T5-8" : "T1-4", bank_base ? R_SWAP : R_DIM);
    }

    /* 4 Live Strudel/Sonic Pi Code Lines for the active bank (T1..T4 or T5..T8) */
    for (uint8_t i = 0; i < 4u; i++) {
        uint8_t t = (uint8_t)(bank_base + i);
        int32_t y = 17 + (int32_t)i * 19;
        int is_sel = (t == g_ui.sel_track);
        int muted  = red_track_is_muted(t);
        uint16_t col = muted ? R_MUTE : R_TRK_COL[t];

        if (is_sel) {
            cv_rect(2, y, 236, 18, RGB(14, 24, 36));
            cv_rect(2, y, 3, 18, col);
        } else {
            cv_rect(2, y + 2, 2, 14, col);
        }

        char code[80];
        uint16_t hl0 = 0, hl1 = 0;
        red_track_format_code(t, code, sizeof(code), &hl0, &hl1);
        /* Trim gently to fit 228 px */
        if (code[36]) { code[35] = '.'; code[36] = '.'; code[37] = '\0'; }

        if (playing && !muted && hl1 > hl0 && hl1 <= 36u) {
            char pre[40], tok[16];
            uint32_t i;
            for (i = 0; i < hl0; i++) pre[i] = code[i];
            pre[hl0] = '\0';
            uint32_t tl = hl1 - hl0;
            if (tl > 14u) tl = 14u;
            for (i = 0; i < tl; i++) tok[i] = code[hl0 + i];
            tok[tl] = '\0';
            int32_t px = 8 + text_w(&FONT_U2, pre);
            int32_t pw = text_w(&FONT_U2, tok);
            if (px + pw < 236) cv_rect(px - 1, y + 1, pw + 2, 15, RGB(32, 64, 88));
        }
        if (muted) {
            char mc[44];
            char *p = r_cpy(mc, mc + 42, "// ");
            r_cpy(p, mc + 42, code);
            if (mc[36]) { mc[35] = '.'; mc[36] = '.'; mc[37] = '\0'; }
            cv_text(8, y + 1, &FONT_U2, mc, R_MUTE);
        } else {
            cv_text(8, y + 1, &FONT_U2, code, is_sel ? R_TXT : col);
        }
    }

    /* Global FX & Chord Progression chain line */
    cv_rect(4, 94, 232, 16, RGB(12, 20, 30));
    cv_box_outline(4, 94, 232, 16, R_BORDER);
    {
        char gch[64];
        red_format_global_chain(gch, sizeof(gch));
        cv_text(8, 95, &FONT_U2, gch, R_SWAP);
    }

    cv_text_c(120, 111, &FONT_U2,
              fr ? "B1-8:T1-8 ` SEL+B:Mute ` B9-16:Jouer"
                 : "B1-8:T1-8 ` SEL+B:Mute ` B9-16:Play",
              R_DIM);
    cv_blit(0, 36);
}

/* 2. SEQ: 4 Scenes (A..D) & 8-step Song Arranger */
static void draw_body_seq(void)
{
    int fr = (red_engine_get_lang() != 0);
    uint8_t cur = red_scene_get_active();
    int8_t  pnd = red_scene_get_pending();
    int song = red_song_is_enabled();

    cv_begin(240, 124, R_BG);
    cv_text(6, 2, &FONT_U2, fr ? "SCENES A-D & MORCEAU" : "SCENES A-D & SONG", R_ACCENT);
    cv_text_r(234, 2, &FONT_U2, song ? "SONG ON" : "LOOP SCEN", song ? R_SWAP : R_DIM);

    /* 4 Scene Cards A..D (y = 20..56) */
    static const char *const SC_DESC[4] = {"INTRO", "GROOV", "BREAK", "DROP"};
    for (uint8_t s = 0; s < RED_NUM_SCENES; s++) {
        int32_t x = 4 + (int32_t)s * 59;
        int is_act = (s == cur);
        int is_pnd = (s == pnd);
        cv_rect(x, 20, 55, 36, is_act ? R_CARD_HI : R_CARD);
        cv_box_outline(x, 20, 55, 36, is_pnd ? R_SWAP : (is_act ? R_ACCENT : R_BORDER));
        cv_text_c(x + 27, 23, &FONT_U1, R_SC_CHAR[s], is_act ? R_ACCENT : R_TXT);
        cv_text_c(x + 27, 40, &FONT_U2, SC_DESC[s], is_pnd ? R_SWAP : R_DIM);
    }

    /* 8-step Song Chain Strip (y = 64..102) */
    cv_text(6, 60, &FONT_U2, fr ? "CHAINE MORCEAU (8 ETAPES):" : "SONG CHAIN (8 STEPS):", R_DIM);
    uint8_t spos = red_song_get_pos();
    for (uint8_t i = 0; i < RED_SONG_LEN; i++) {
        int32_t x = 4 + (int32_t)i * 29;
        uint8_t sv = red_song_get_step(i);
        int is_play = (song && i == spos);
        int is_edit = (i == g_ui.song_edit_pos);
        cv_rect(x, 76, 26, 26, is_play ? R_SWAP : (is_edit ? R_CARD_HI : R_CARD));
        cv_box_outline(x, 76, 26, 26, is_edit ? R_ACCENT : R_BORDER);
        cv_text_c(x + 13, 81, &FONT_U1, R_SC_CHAR[sv % 5u], is_play ? R_BG : R_TXT);
    }

    cv_text_c(120, 108, &FONT_U2,
              fr ? "TOP1-4:Scen ` 5-8:Copie ` OCT:Pas"
                 : "TOP1-4:Scen ` 5-8:Copy ` OCT:Step",
              R_DIM);
    cv_blit(0, 36);
}

/* 3. EDIT: Active Track Pipeline + Sonic Pi/Strudel Live Autocomplete Banner */
static void draw_body_edit(void)
{
    uint8_t st = g_ui.sel_track;
    uint16_t tcol = R_TRK_COL[st];
    int fr = (red_engine_get_lang() != 0);
    int show_snip = (g_ui.sel_slot > 0 && (int32_t)(g_ui.snippet_until_ms - plat_ms()) > 0);

    cv_begin(240, 124, R_BG);

    /* Active track header + voice name */
    {
        char hdr[40];
        char *p = r_cpy(hdr, hdr + sizeof(hdr) - 1, R_TRK_TAG[st]);
        p = r_cpy(p, hdr + sizeof(hdr) - 1, " ");
        p = r_cpy(p, hdr + sizeof(hdr) - 1, R_TRK_NAME[st]);
        p = r_cpy(p, hdr + sizeof(hdr) - 1, " : ");
        r_cpy(p, hdr + sizeof(hdr) - 1, red_track_voice_name(st, red_track_get_voice(st)));
        cv_text(6, 2, &FONT_U2, hdr, tcol);
        cv_text_r(234, 2, &FONT_U2, fr ? "EDITx2:Piano->Code" : "EDITx2:Piano->Code", R_SWAP);
    }

    /* Pipeline Strip: [SRC] > [B1] > [B2] > [B3] (y = 20..42) */
    for (uint8_t s = 0; s < 4u; s++) {
        int32_t x = 4 + (int32_t)s * 59;
        int is_slot = (s == g_ui.sel_slot);
        char label[12];
        if (s == 0) r_cpy(label, label + 11, "SRC");
        else {
            uint8_t bt = red_block_get_type(st, (uint8_t)(s - 1u));
            r_cpy(label, label + 11, bt ? red_block_type_name(bt) : "---");
        }
        cv_rect(x, 20, 54, 21, is_slot ? tcol : R_CARD);
        if (!is_slot) cv_box_outline(x, 20, 54, 21, R_BORDER);
        cv_text_c(x + 27, 23, &FONT_U2, label, is_slot ? R_BG : R_TXT);
        if (s < 3u) cv_text(x + 54, 23, &FONT_U2, ">", R_DIM);
    }

    /* Enlarged Focus One-Liner with live playhead (y = 46..72) */
    {
        char line[80];
        uint16_t hl0 = 0, hl1 = 0;
        red_track_format_line(st, line, sizeof(line), &hl0, &hl1);
        cv_rect(4, 46, 232, 26, RGB(12, 20, 30));
        cv_box_outline(4, 46, 232, 26, tcol);
        const felucca_font_t *f = (text_w(&FONT_U1, line) <= 220) ? &FONT_U1 : &FONT_U2;
        int32_t tx = 10, ty = (f == &FONT_U1) ? 51 : 52;
        if (red_engine_is_playing() && hl1 > hl0 && hl1 <= 79u) {
            char pre[80], tok[24];
            uint32_t i;
            for (i = 0; i < hl0; i++) pre[i] = line[i];
            pre[hl0] = '\0';
            uint32_t tl = hl1 - hl0; if (tl > 22u) tl = 22u;
            for (i = 0; i < tl; i++) tok[i] = line[hl0 + i];
            tok[tl] = '\0';
            int32_t px = tx + text_w(f, pre);
            int32_t pw = text_w(f, tok);
            if (px + pw < 234) cv_rect(px - 2, 48, pw + 4, 22, RGB(34, 68, 92));
        }
        cv_text(tx, ty, f, line, R_TXT);
    }

    /* Live Sonic Pi / Strudel Autocomplete Suggestion Box (y = 76..106) */
    cv_rect(4, 76, 232, 30, show_snip ? RGB(22, 38, 54) : R_CARD);
    cv_box_outline(4, 76, 232, 30, show_snip ? R_SWAP : R_BORDER);
    if (g_ui.sel_slot == 0) {
        cv_text(10, 79, &FONT_U2, fr ? "SRC: Appuyer EDIT ou REC pour jouer" : "SRC: Press EDIT or REC to capture", R_TXT);
        cv_text(10, 93, &FONT_U2, fr ? "Ou ARP pour generer un motif !" : "Or press ARP to generate a pattern!", R_DIM);
    } else {
        char sc[48];
        char *p = r_cpy(sc, sc + sizeof(sc) - 1, "PRESET: ");
        r_cpy(p, sc + sizeof(sc) - 1, red_snippet_code(g_ui.snippet_idx));
        cv_text(10, 78, &FONT_U2, sc, R_SWAP);
        cv_text(10, 92, &FONT_U2, red_snippet_desc(g_ui.snippet_idx, (uint8_t)fr), R_TXT);
    }

    cv_text_c(120, 110, &FONT_U2,
              fr ? "OCT-/+:Slot ` PRESET:Sugg ` B1-8:T1-8"
                 : "OCT-/+:Slot ` PRESET:Sugg ` B1-8:T1-8",
              R_DIM);
    cv_blit(0, 36);
}

/* 4. DRAFT: Piano -> Code with MusicLab Visual Timeline */
static void draw_body_draft(void)
{
    red_draft_info_t di;
    red_draft_get_info(&di);
    uint16_t tcol = R_TRK_COL[di.track % RED_NUM_TRACKS];
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);
    {
        char hdr[40];
        char *p = r_cpy(hdr, hdr + sizeof(hdr) - 1, (di.active == 1) ? (fr ? "PAS " : "STEP ") : "LIVE REC ");
        p = r_cpy(p, hdr + sizeof(hdr) - 1, R_TRK_TAG[di.track]);
        p = r_cpy(p, hdr + sizeof(hdr) - 1, " [");
        p = r_int(p, hdr + sizeof(hdr) - 1, (int32_t)((di.active == 1) ? di.step_cursor : di.raw_count));
        r_cpy(p, hdr + sizeof(hdr) - 1, "]");
        cv_text(6, 2, &FONT_U2, hdr, (di.active == 2) ? R_REC : tcol);
        cv_text_r(234, 2, &FONT_U2, fr ? "SAVE:OK ` HOME:Annul" : "SAVE:OK ` HOME:Cancel", R_DIM);
    }

    {
        uint8_t types[16]; int8_t vals[16];
        uint32_t gsz = red_draft_get_grid(types, vals, 16);
        if (gsz == 0) gsz = 8;
        cv_rect(4, 18, 232, 56, RGB(12, 18, 26));
        cv_box_outline(4, 18, 232, 56, R_BORDER);
        int32_t cw = 228 / (int32_t)gsz;
        int32_t x0 = 6 + (228 - cw * (int32_t)gsz) / 2;
        uint32_t beat = (gsz == 12u) ? 3u : 4u;
        for (uint32_t i = 0; i < gsz; i++) {
            int32_t cx = x0 + (int32_t)i * cw;
            if (i > 0 && (i % beat) == 0) cv_rect(cx - 1, 19, 1, 54, RGB(32, 48, 66));
            if (di.active == 1 && (i == (di.step_cursor % gsz))) cv_rect(cx, 19, cw - 1, 54, RGB(24, 38, 52));
            if (types[i] == RED_NODE_NOTE) {
                int v = (int)vals[i];
                int norm = (v >= 0 && v <= 24) ? (v % 12) : ((v & 15) % 12);
                int32_t bh = 12 + (norm * 36) / 11;
                if (bh > 48) bh = 48;
                cv_rect(cx + 1, 72 - bh, cw - 2, bh, tcol);
                cv_rect(cx + 1, 72 - bh, cw - 2, 3, R_TXT);
            } else if (types[i] == RED_NODE_HOLD) {
                cv_rect(cx, 54, cw - 1, 8, RGB(50, 110, 140));
            } else {
                cv_rect(cx + cw / 2 - 1, 66, 2, 2, R_BORDER);
            }
        }
        if (red_engine_is_playing()) {
            int32_t px = x0 + (int32_t)(red_engine_get_phase() * (float)(cw * (int32_t)gsz));
            cv_rect(px, 19, 2, 54, R_TXT);
        }
    }

    {
        char prev[72];
        red_draft_format_preview(prev, sizeof(prev));
        cv_rect(4, 78, 232, 26, RGB(14, 24, 36));
        cv_box_outline(4, 78, 232, 26, tcol);
        const felucca_font_t *f = (text_w(&FONT_U1, prev) <= 220) ? &FONT_U1 : &FONT_U2;
        cv_text_c(120, (f == &FONT_U1) ? 83 : 84, f, prev, R_TXT);
    }
    cv_text_c(120, 108, &FONT_U2,
              (di.active == 1)
                  ? (fr ? "SEL:~  ENV:_  GLO:Undo  FX:Vider" : "SEL:~  ENV:_  GLO:Undo  FX:Clear")
                  : (fr ? "Clavier:Rec  GLO:Undo  FX:Vider" : "Keys:Rec  GLO:Undo  FX:Clear"),
              R_DIM);
    cv_blit(0, 36);
}

/* 5. ENV: 32 Synth Voices / Drum Kits (8 per track, 2x4 grid) */
static void draw_body_env(void)
{
    uint8_t st = g_ui.sel_track;
    uint16_t tcol = R_TRK_COL[st];
    uint8_t cur_v = red_track_get_voice(st);
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);
    {
        char hdr[40];
        char *p = r_cpy(hdr, hdr + 39, fr ? "SYNTH / VOIX " : "SYNTH / VOICE ");
        p = r_cpy(p, hdr + 39, R_TRK_TAG[st]);
        p = r_cpy(p, hdr + 39, " (");
        p = r_cpy(p, hdr + 39, R_TRK_NAME[st]);
        r_cpy(p, hdr + 39, ")");
        cv_text(6, 2, &FONT_U2, hdr, tcol);
        cv_text_r(234, 2, &FONT_U2, "32 SONS", R_DIM);
    }

    /* 2x4 grid of the 8 voices for this track (y = 20..102) */
    for (uint8_t v = 0; v < RED_NUM_VOICES; v++) {
        int32_t col = v % 4u;
        int32_t row = v / 4u;
        int32_t x = 4 + col * 59;
        int32_t y = 22 + row * 40;
        int sel = (v == cur_v);
        cv_rect(x, y, 55, 34, sel ? tcol : R_CARD);
        if (!sel) cv_box_outline(x, y, 55, 34, R_BORDER);
        char num[4] = {(char)('1' + v), 0, 0, 0};
        cv_text(x + 4, y + 2, &FONT_U2, num, sel ? R_BG : R_DIM);
        cv_text_c(x + 28, y + 16, &FONT_U2, red_track_voice_name(st, v), sel ? R_BG : R_TXT);
    }

    cv_text_c(120, 108, &FONT_U2,
              fr ? "B1-8:Voix ` B9-16:Ecouter ` TOP1-8:T1-8"
                 : "B1-8:Voice ` B9-16:Audition ` TOP1-8:T1-8",
              R_DIM);
    cv_blit(0, 36);
}

/* 6. FX: Stereo Cycle-Synced Delay, Master DJ Filter, Crush & Sends */
static void draw_body_fx(void)
{
    red_fx_cfg_t fx;
    red_fx_get(&fx);
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);
    cv_text(6, 2, &FONT_U2, fr ? "EFFETS MASTER & SENDS DELAY" : "MASTER FX & DELAY SENDS", R_ACCENT);

    /* Sonic Pi / Strudel style live FX code readout */
    {
        char fc[64];
        char *p = r_cpy(fc, fc + 63, "with_fx :dly, ");
        p = r_cpy(p, fc + 63, red_fx_div_name(fx.dly_div));
        p = r_cpy(p, fc + 63, ", mix: ");
        p = r_int(p, fc + 63, fx.dly_mix);
        r_cpy(p, fc + 63, "%");
        cv_rect(4, 20, 232, 24, RGB(12, 20, 30));
        cv_box_outline(4, 20, 232, 24, R_ACCENT);
        cv_text_c(120, 25, &FONT_U2, fc, R_TXT);
    }

    /* Delay Sends for all 8 tracks T1..T8 (TOP 1-8 toggle!) */
    cv_text(6, 48, &FONT_U2, fr ? "SENDS DELAY T1-T8 (TOP 1-8):" : "DELAY SENDS T1-T8 (TOP 1-8):", R_DIM);
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        int32_t col = t % 4u, row = t / 4u;
        int32_t x = 4 + col * 59;
        int32_t y = 63 + row * 22;
        int on = ((fx.send_mask >> t) & 1u) != 0;
        cv_rect(x, y, 55, 19, on ? R_TRK_COL[t] : R_CARD);
        if (!on) cv_box_outline(x, y, 55, 19, R_BORDER);
        char lb[12];
        char *p = r_cpy(lb, lb + 11, R_TRK_NAME[t]);
        r_cpy(p, lb + 11, on ? " ON" : " --");
        cv_text_c(x + 27, y + 2, &FONT_U2, lb, on ? R_BG : R_DIM);
    }

    cv_text_c(120, 108, &FONT_U2,
              fr ? "K3:Filtre DJ (LP <-> HP) ` K4:Crush/Drive"
                 : "K3:DJ Filter (LP <-> HP) ` K4:Crush/Drive",
              R_DIM);
    cv_blit(0, 36);
}

/* 7. LFO: Cyclic Modulator with Live Waveform Visualizer */
static void draw_body_lfo(void)
{
    red_lfo_cfg_t lfo;
    red_lfo_get(&lfo);
    float val = red_lfo_value();
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);
    cv_text(6, 2, &FONT_U2, fr ? "LFO CYCLIQUE (SYNCHRO CYCLE)" : "CYCLIC LFO (CYCLE-SYNCED)", R_ACCENT);

    /* Waveform & live phase box (y = 20..88) */
    cv_rect(4, 20, 232, 68, RGB(12, 18, 26));
    cv_box_outline(4, 20, 232, 68, R_BORDER);
    cv_rect(6, 54, 228, 1, RGB(28, 42, 58)); /* zero line */

    /* Draw wave shape across 224 px */
    int32_t prev_y = 54;
    for (int32_t i = 0; i < 112; i++) {
        float p = (float)i / 112.0f;
        float w = 0.0f;
        if (lfo.wave == RED_LFO_SIN) {
            float x = p * 2.0f - 1.0f;
            float ax = x < 0.0f ? -x : x;
            w = 4.0f * x * (1.0f - ax);
        } else if (lfo.wave == RED_LFO_TRI) {
            w = (p < 0.5f) ? (p * 4.0f - 1.0f) : (3.0f - p * 4.0f);
        } else if (lfo.wave == RED_LFO_SQR) {
            w = (p < 0.5f) ? 1.0f : -1.0f;
        } else {
            static const float SH[8] = {0.7f, -0.4f, 0.9f, -0.8f, 0.2f, 0.6f, -0.6f, -0.1f};
            w = SH[(i * 8) / 112];
        }
        int32_t y = 54 - (int32_t)(w * 26.0f * ((float)lfo.depth * 0.01f));
        if (i > 0) cv_line(8 + (i - 1) * 2, prev_y, 8 + i * 2, y, R_ACCENT);
        prev_y = y;
    }

    /* Live output meter bar (y = 92..106) */
    cv_rect(4, 92, 232, 12, R_CARD);
    int32_t mid = 120;
    int32_t ofs = (int32_t)(val * 110.0f);
    if (ofs >= 0) cv_rect(mid, 94, ofs, 8, R_SWAP);
    else          cv_rect(mid + ofs, 94, -ofs, 8, R_ACCENT);

    cv_text_c(120, 108, &FONT_U2,
              fr ? "K3:Profondeur > 0% pour activer le LFO"
                 : "Set K3:Depth > 0% to enable LFO mod",
              R_DIM);
    cv_blit(0, 36);
}

/* 8. ARP: Instant Pattern / Arp Generator */
static void draw_body_arp(void)
{
    red_arp_cfg_t a;
    red_arp_get(&a);
    uint16_t tcol = R_TRK_COL[a.track % RED_NUM_TRACKS];
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);
    {
        char hdr[40];
        char *p = r_cpy(hdr, hdr + 39, fr ? "GENERATEUR ARP -> " : "ARP GENERATOR -> ");
        p = r_cpy(p, hdr + 39, R_TRK_TAG[a.track]);
        p = r_cpy(p, hdr + 39, " ");
        r_cpy(p, hdr + 39, R_TRK_NAME[a.track]);
        cv_text(6, 2, &FONT_U2, hdr, tcol);
        cv_text_r(234, 2, &FONT_U2, "SAVE:OK", R_SWAP);
    }

    /* Style pills */
    for (uint8_t s = 0; s < RED_ARP_COUNT; s++) {
        int32_t x = 4 + (int32_t)(s % 4u) * 59;
        int32_t y = 20 + (int32_t)(s / 4u) * 22;
        int sel = (s == a.style);
        cv_rect(x, y, 55, 19, sel ? tcol : R_CARD);
        if (!sel) cv_box_outline(x, y, 55, 19, R_BORDER);
        cv_text_c(x + 27, y + 2, &FONT_U2, red_arp_style_name(s), sel ? R_BG : R_DIM);
    }

    /* Generated One-Liner Live Preview (y = 68..102) */
    {
        char prev[72];
        red_arp_format_preview(prev, sizeof(prev));
        cv_rect(4, 68, 232, 34, RGB(12, 20, 30));
        cv_box_outline(4, 68, 232, 34, tcol);
        const felucca_font_t *f = (text_w(&FONT_U1, prev) <= 220) ? &FONT_U1 : &FONT_U2;
        cv_text_c(120, (f == &FONT_U1) ? 77 : 78, f, prev, R_TXT);
    }

    cv_text_c(120, 108, &FONT_U2,
              fr ? "Tourner K1-K4 ` SAVE:Appliquer au cycle"
                 : "Turn K1-K4 ` SAVE:Hot-swap on next cycle",
              R_DIM);
    cv_blit(0, 36);
}

/* 9. GLO: Global Scale, Chord Progression, Telemetry & Flash Save */
static void draw_body_global(void)
{
    int fr = (red_engine_get_lang() != 0);
    cv_begin(240, 124, R_BG);

    cv_text(8, 4, &FONT_U1, "GLOBAL", R_ACCENT);
    {
        char ver[24];
        char *p = r_cpy(ver, ver + 23, "REDOUTABLE v");
        r_cpy(p, ver + 23, RED_VERSION);
        cv_text_r(232, 5, &FONT_U2, ver, R_DIM);
    }
    cv_rect(4, 24, 232, 1, R_BORDER);

    {
        char line[48];
        char *p = r_cpy(line, line + 47, "CPU0: ");
        p = r_int(p, line + 47, (int32_t)plat_cpu_pct());
        p = r_cpy(p, line + 47, "%   RAM: ");
        p = r_int(p, line + 47, (int32_t)(plat_ram_used() / 1024u));
        r_cpy(p, line + 47, "/98 KB");
        cv_text(8, 30, &FONT_U2, line, R_TXT);
    }
    {
        char line[48];
        char *p = r_cpy(line, line + 47, fr ? "Accords: " : "Chords: ");
        p = r_cpy(p, line + 47, red_prog_name(red_engine_get_prog()));
        p = r_cpy(p, line + 47, " [");
        p = r_int(p, line + 47, (int32_t)red_engine_get_prog_step() + 1);
        r_cpy(p, line + 47, "/4]");
        cv_text(8, 50, &FONT_U2, line, R_SWAP);
    }
    {
        int clean = (g_ui.saved_hash != 0u && g_ui.saved_hash == red_state_hash());
        cv_text(8, 70, &FONT_U2,
                clean ? (fr ? "Flash: 4 Scenes sauvees (OK)" : "Flash: 4 Scenes saved (clean)")
                      : (fr ? "Flash: Modifie (appuyer SAVE)" : "Flash: Modified (press SAVE)"),
                clean ? R_TRK_COL[3] : R_SWAP);
    }
    cv_text(8, 88, &FONT_U2,
            fr ? "USB & TRS MIDI Out: Ch 1-8 ` USB: REDOUTABLE"
               : "USB & TRS MIDI Out: Ch 1-8 ` USB: REDOUTABLE",
            R_DIM);
    cv_text_c(120, 108, &FONT_U2,
              fr ? "SAVE:Sauver Flash ` Hold SEL:Aide ROM"
                 : "SAVE:Save Flash ` Hold SEL:ROM Help",
              R_ACCENT);
    cv_blit(0, 36);
}

/* 10. HELP: Bilingual ROM Help (8 cards, 0 B RAM) */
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
        cv_text(8, 26 + (int32_t)i * 16, &FONT_U2,
                fr ? card->fr[i] : card->en[i],
                (i == 0) ? R_TXT : RGB(200, 218, 232));
    }
    cv_blit(0, 36);
}

static void draw_body_band(void)
{
    uint32_t sig = 2166136261u;
    sig = fnv_mix(sig, g_ui.view | ((uint32_t)g_ui.sel_track << 4) | ((uint32_t)g_ui.sel_slot << 8) | ((uint32_t)g_ui.help_page << 12));
    sig = fnv_mix(sig, g_ui.song_edit_pos | ((uint32_t)g_ui.snippet_idx << 8) | ((uint32_t)red_pack_get_active() << 16));
    sig = fnv_mix(sig, red_state_hash());
    sig = fnv_mix(sig, (uint32_t)red_engine_is_playing() | ((uint32_t)red_song_get_pos() << 4) | ((uint32_t)red_engine_get_prog_step() << 8));
    if (g_ui.view == RED_VIEW_HOME || g_ui.view == RED_VIEW_EDIT) {
        for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) sig = fnv_mix(sig, red_track_active_leaf(t));
        sig = fnv_mix(sig, (int32_t)(g_ui.snippet_until_ms - plat_ms()) > 0 ? 1u : 0u);
    } else if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di; red_draft_get_info(&di);
        sig = fnv_mix(sig, di.active | ((uint32_t)di.grid_idx << 4) | ((uint32_t)di.cycles_idx << 8) | ((uint32_t)di.step_cursor << 16) | ((uint32_t)di.raw_count << 24));
        if (red_engine_is_playing()) sig = fnv_mix(sig, (uint32_t)(red_engine_get_phase() * 64.0f));
    } else if (g_ui.view == RED_VIEW_LFO) {
        sig = fnv_mix(sig, (uint32_t)(int32_t)(red_lfo_value() * 50.0f));
    } else if (g_ui.view == RED_VIEW_ARP) {
        red_arp_cfg_t a; red_arp_get(&a);
        sig = fnv_mix(sig, a.track | ((uint32_t)a.style << 4) | ((uint32_t)a.density << 8) | ((uint32_t)a.range << 12) | ((uint32_t)a.seed << 16));
    } else if (g_ui.view == RED_VIEW_GLO) {
        sig = fnv_mix(sig, plat_cpu_pct() ^ g_ui.saved_hash);
    }

    if (!g_ui.force_redraw && sig == g_ui.sig_body) return;
    g_ui.sig_body = sig;

    switch ((red_view_t)g_ui.view) {
    case RED_VIEW_HOME:  draw_body_home();   break;
    case RED_VIEW_SEQ:   draw_body_seq();    break;
    case RED_VIEW_EDIT:  draw_body_edit();   break;
    case RED_VIEW_DRAFT: draw_body_draft();  break;
    case RED_VIEW_ENV:   draw_body_env();    break;
    case RED_VIEW_FX:    draw_body_fx();     break;
    case RED_VIEW_LFO:   draw_body_lfo();    break;
    case RED_VIEW_ARP:   draw_body_arp();    break;
    case RED_VIEW_GLO:   draw_body_global(); break;
    case RED_VIEW_HELP:  draw_body_help();   break;
    default:             draw_body_home();   break;
    }
}

/* ==================== BAND 3: 4 KNOB CARDS K1..K4 (y = 160, h = 80) ==================== */
static void draw_knobs_band(void)
{
    uint8_t st = g_ui.sel_track;
    uint8_t sl = g_ui.sel_slot;
    int fr = (red_engine_get_lang() != 0);

    uint32_t sig = 2166136261u;
    sig = fnv_mix(sig, g_ui.view | ((uint32_t)st << 4) | ((uint32_t)sl << 8) | ((uint32_t)g_ui.song_edit_pos << 12));
    sig = fnv_mix(sig, red_state_hash() ^ ((uint32_t)red_pack_get_active() << 24));
    if (g_ui.view == RED_VIEW_DRAFT) {
        red_draft_info_t di; red_draft_get_info(&di);
        sig = fnv_mix(sig, di.grid_idx | ((uint32_t)di.cycles_idx << 4) | ((uint32_t)di.relative_mode << 8) | ((uint32_t)di.legato_pct << 12));
    } else if (g_ui.view == RED_VIEW_ARP) {
        red_arp_cfg_t a; red_arp_get(&a);
        sig = fnv_mix(sig, a.style | ((uint32_t)a.density << 4) | ((uint32_t)a.range << 8) | ((uint32_t)a.seed << 12));
    }
    if (!g_ui.force_redraw && sig == g_ui.sig_knobs) return;
    g_ui.sig_knobs = sig;

    cv_begin(240, 80, RGB(6, 10, 15));
    cv_rect(0, 0, 240, 1, R_BORDER);

    if (g_ui.view == RED_VIEW_HELP) {
        cv_rect(6, 10, 228, 60, R_CARD);
        cv_box_outline(6, 10, 228, 60, R_BORDER);
        cv_text_c(120, 18, &FONT_U2, fr ? "SELECT / OCT- / OCT+ : Page 1..8" : "SELECT / OCT- / OCT+ : Page 1..8", R_TXT);
        cv_text_c(120, 36, &FONT_U2, fr ? "K1 : Langue FR / EN" : "K1 : Language EN / FR", R_SWAP);
        cv_text_c(120, 52, &FONT_U2, fr ? "HOME / SEL : Fermer l'aide" : "HOME / SEL : Close help", R_DIM);
        cv_blit(0, 160);
        return;
    }

    const char *labels[4] = {"---", "---", "---", "---"};
    char vals[4][12];
    int32_t pct[4] = {0, 0, 0, 0};
    uint16_t accent = R_TRK_COL[st];

    switch ((red_view_t)g_ui.view) {
    case RED_VIEW_HOME: {
        red_fx_cfg_t fx; red_fx_get(&fx);
        accent = R_ACCENT;
        labels[0] = "PACK"; labels[1] = "SCEN"; labels[2] = "FILT"; labels[3] = "DLY";
        r_cpy(vals[0], vals[0] + 11, red_pack_name(red_pack_get_active()));
        r_cpy(vals[1], vals[1] + 11, R_SC_CHAR[red_scene_get_active()]);
        char *p = vals[2];
        if (fx.dj_filter > 0) p = r_cpy(p, vals[2] + 11, "+");
        r_int(p, vals[2] + 11, fx.dj_filter);
        p = r_int(vals[3], vals[3] + 11, fx.dly_mix);
        r_cpy(p, vals[3] + 11, "%");
        pct[0] = ((red_pack_get_active() + 1) * 100) / RED_NUM_PACKS;
        pct[1] = (red_scene_get_active() + 1) * 25;
        pct[2] = (fx.dj_filter + 100) / 2;
        pct[3] = fx.dly_mix;
        break;
    }
    case RED_VIEW_SEQ: {
        static const char *const B_STR[4] = {"1", "2", "4", "8"};
        accent = R_SWAP;
        labels[0] = "MODE"; labels[1] = "BARS"; labels[2] = "STEP"; labels[3] = "SCEN";
        r_cpy(vals[0], vals[0] + 11, red_song_is_enabled() ? "SONG" : "SCEN");
        r_cpy(vals[1], vals[1] + 11, B_STR[red_song_get_bars_idx() % 4u]);
        r_int(vals[2], vals[2] + 11, (int32_t)g_ui.song_edit_pos + 1);
        r_cpy(vals[3], vals[3] + 11, R_SC_CHAR[red_song_get_step(g_ui.song_edit_pos) % 5u]);
        pct[0] = red_song_is_enabled() ? 100 : 30;
        pct[1] = (red_song_get_bars_idx() + 1) * 25;
        pct[2] = ((g_ui.song_edit_pos + 1) * 100) / RED_SONG_LEN;
        pct[3] = ((red_song_get_step(g_ui.song_edit_pos) + 1) * 20);
        break;
    }
    case RED_VIEW_EDIT:
        if (sl == 0) {
            labels[0] = "CYC"; labels[1] = "TRNS"; labels[2] = "TONE"; labels[3] = "LVL";
            for (uint8_t k = 0; k < 4u; k++) red_track_format_src_param(st, k, vals[k], 12);
            pct[0] = (red_track_get_src_param(st, 0) + 1) * 25;
            pct[1] = ((red_track_get_src_param(st, 1) + 12) * 100) / 24;
            pct[2] = red_track_get_src_param(st, 2);
            pct[3] = red_track_get_src_param(st, 3);
        } else {
            uint8_t bidx = (uint8_t)(sl - 1u);
            uint8_t bt = red_block_get_type(st, bidx);
            for (uint8_t k = 0; k < 4u; k++) {
                labels[k] = red_block_param_label(st, bidx, k);
                red_block_format_param(st, bidx, k, vals[k], 12);
                int16_t raw = red_block_get_param(st, bidx, k);
                if (bt == RED_BLK_EUC) pct[k] = (k == 3) ? raw : ((raw * 100) / 16);
                else if (bt == RED_BLK_SCALE) pct[k] = (k == 0) ? (raw * 12) : (k == 1) ? (raw * 9) : (k == 2) ? ((raw + 12) * 4) : ((raw + 2) * 25);
                else if (bt == RED_BLK_EVERY) pct[k] = (k == 0) ? (raw * 12) : (k == 1) ? ((raw + 1) * 25) : (k == 2) ? raw : (raw * 14);
                else if (bt == RED_BLK_DEGRADE) pct[k] = (k == 0) ? ((raw + 1) * 33) : (k == 1) ? (raw ? 100 : 0) : raw;
                else pct[k] = 0;
            }
        }
        break;
    case RED_VIEW_DRAFT: {
        red_draft_info_t di; red_draft_get_info(&di);
        static const char *const G_STR[4] = {"4", "8", "12", "16"};
        static const char *const C_STR[4] = {"0.5", "1", "2", "4"};
        if (di.active == 2) accent = R_REC;
        labels[0] = fr ? "GRIL" : "GRID"; labels[1] = "CYC"; labels[2] = "MODE"; labels[3] = "LEG";
        r_cpy(vals[0], vals[0] + 11, G_STR[di.grid_idx % 4u]);
        r_cpy(vals[1], vals[1] + 11, C_STR[di.cycles_idx % 4u]);
        r_cpy(vals[2], vals[2] + 11, di.relative_mode ? "REL" : "ABS");
        char *p = r_int(vals[3], vals[3] + 11, di.legato_pct); r_cpy(p, vals[3] + 11, "%");
        pct[0] = (di.grid_idx + 1) * 25; pct[1] = (di.cycles_idx + 1) * 25;
        pct[2] = di.relative_mode ? 100 : 30; pct[3] = di.legato_pct;
        break;
    }
    case RED_VIEW_ENV: {
        labels[0] = "VOIX"; labels[1] = "TONE"; labels[2] = "DECY"; labels[3] = "LVL";
        r_cpy(vals[0], vals[0] + 11, red_track_voice_name(st, red_track_get_voice(st)));
        char *p = r_int(vals[1], vals[1] + 11, red_track_get_tone(st)); r_cpy(p, vals[1] + 11, "%");
        p = r_int(vals[2], vals[2] + 11, red_track_get_decay(st)); r_cpy(p, vals[2] + 11, "%");
        p = r_int(vals[3], vals[3] + 11, red_track_get_level(st)); r_cpy(p, vals[3] + 11, "%");
        pct[0] = ((red_track_get_voice(st) + 1) * 100) / RED_NUM_VOICES;
        pct[1] = red_track_get_tone(st); pct[2] = red_track_get_decay(st); pct[3] = red_track_get_level(st);
        break;
    }
    case RED_VIEW_FX: {
        red_fx_cfg_t fx; red_fx_get(&fx);
        accent = R_ACCENT;
        labels[0] = "DLY"; labels[1] = "TIME"; labels[2] = "FILT"; labels[3] = "CRSH";
        char *p = r_int(vals[0], vals[0] + 11, fx.dly_mix); r_cpy(p, vals[0] + 11, "%");
        r_cpy(vals[1], vals[1] + 11, red_fx_div_name(fx.dly_div));
        p = vals[2]; if (fx.dj_filter > 0) p = r_cpy(p, vals[2] + 11, "+");
        r_int(p, vals[2] + 11, fx.dj_filter);
        p = r_int(vals[3], vals[3] + 11, fx.crush_drive); r_cpy(p, vals[3] + 11, "%");
        pct[0] = fx.dly_mix; pct[1] = (fx.dly_div + 1) * 25;
        pct[2] = (fx.dj_filter + 100) / 2; pct[3] = fx.crush_drive;
        break;
    }
    case RED_VIEW_LFO: {
        red_lfo_cfg_t lfo; red_lfo_get(&lfo);
        accent = R_ACCENT;
        labels[0] = "RATE"; labels[1] = "WAVE"; labels[2] = "DPTH"; labels[3] = "TGT";
        r_cpy(vals[0], vals[0] + 11, red_lfo_rate_name(lfo.rate_idx));
        r_cpy(vals[1], vals[1] + 11, red_lfo_wave_name(lfo.wave));
        char *p = r_int(vals[2], vals[2] + 11, lfo.depth); r_cpy(p, vals[2] + 11, "%");
        r_cpy(vals[3], vals[3] + 11, red_lfo_target_name(lfo.target));
        pct[0] = (lfo.rate_idx + 1) * 20; pct[1] = (lfo.wave + 1) * 25;
        pct[2] = lfo.depth; pct[3] = (lfo.target + 1) * 25;
        break;
    }
    case RED_VIEW_ARP: {
        red_arp_cfg_t a; red_arp_get(&a);
        accent = R_TRK_COL[a.track % RED_NUM_TRACKS];
        labels[0] = "STYL"; labels[1] = "DENS"; labels[2] = "OCT"; labels[3] = "SEED";
        r_cpy(vals[0], vals[0] + 11, red_arp_style_name(a.style));
        r_int(vals[1], vals[1] + 11, a.density);
        r_int(vals[2], vals[2] + 11, a.range);
        r_int(vals[3], vals[3] + 11, a.seed);
        pct[0] = ((a.style + 1) * 100) / RED_ARP_COUNT;
        pct[1] = (a.density * 100) / 8;
        pct[2] = a.range * 50;
        pct[3] = (a.seed * 100) / 31;
        break;
    }
    case RED_VIEW_GLO: {
        accent = R_ACCENT;
        labels[0] = "ROOT"; labels[1] = fr ? "GAMM" : "SCL"; labels[2] = "PROG"; labels[3] = "LANG";
        r_cpy(vals[0], vals[0] + 11, RED_NOTE_NAMES[red_engine_get_global_root() % 12u]);
        r_cpy(vals[1], vals[1] + 11, RED_SCALES[red_engine_get_global_scale() % RED_SCALE_COUNT].name);
        static const char *const PS[RED_PROG_COUNT] = {"OFF", "i-VI", "i-iv", "I-V", "ii-V", "Anda"};
        r_cpy(vals[2], vals[2] + 11, PS[red_engine_get_prog() % RED_PROG_COUNT]);
        r_cpy(vals[3], vals[3] + 11, fr ? "FR" : "EN");
        pct[0] = (red_engine_get_global_root() * 100) / 11;
        pct[1] = (red_engine_get_global_scale() * 100) / (RED_SCALE_COUNT - 1);
        pct[2] = (red_engine_get_prog() * 100) / (RED_PROG_COUNT - 1);
        pct[3] = fr ? 100 : 35;
        break;
    }
    default: break;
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
        int32_t p = pct[k]; if (p < 0) p = 0; if (p > 100) p = 100;
        cv_rect(x + 5, 62, 46, 5, RGB(10, 16, 24));
        if (p > 0) cv_rect(x + 5, 62, (46 * p) / 100, 5, accent);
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

/* ==================== BOOT SPLASHSCREEN: LE REDOUTABLE SNLE + SONAR ==================== */
static void cv_circle_outline(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    int32_t x = r, y = 0, err = 1 - r;
    while (x >= y) {
        cv_pset(cx + x, cy + y, c); cv_pset(cx + y, cy + x, c);
        cv_pset(cx - y, cy + x, c); cv_pset(cx - x, cy + y, c);
        cv_pset(cx - x, cy - y, c); cv_pset(cx - y, cy - x, c);
        cv_pset(cx + y, cy - x, c); cv_pset(cx + x, cy - y, c);
        y++;
        if (err < 0) err += 2 * y + 1;
        else { x--; err += 2 * (y - x + 1); }
    }
}

static void ui_draw_splash(void)
{
    /* Band 1 (y=0..120): Abyssal Sonar Radar + Le Redoutable Submarine Silhouette */
    cv_begin(240, 120, RGB(5, 11, 20));
    /* Subtle sonar grid crosshairs & concentric radar rings */
    cv_rect(0, 66, 240, 1, RGB(12, 26, 40));
    cv_rect(120, 6, 1, 114, RGB(12, 26, 40));
    cv_circle_outline(120, 66, 54, RGB(14, 34, 52));
    cv_circle_outline(120, 66, 36, RGB(18, 46, 68));
    cv_circle_outline(120, 66, 18, RGB(24, 62, 88));
    /* Radar sweep line */
    cv_line(120, 66, 158, 28, RGB(34, 110, 140));

    /* Sleek SNLE Submarine Silhouette ("Le Redoutable") centered around y=68 */
    /* Periscope & masts */
    cv_rect(112, 34, 2, 14, R_ACCENT);
    cv_rect(112, 34, 7, 2, R_TXT);
    cv_rect(118, 39, 2, 9, RGB(44, 148, 188));
    /* Sail / Conning tower (kiosque) */
    cv_rect(104, 48, 22, 13, R_ACCENT);
    cv_rect(106, 46, 18, 2, R_TXT);
    /* Diving planes on sail */
    cv_rect(100, 53, 30, 2, R_TXT);
    /* Main submarine pressure hull */
    cv_rect(48, 61, 138, 16, R_ACCENT);
    cv_rect(42, 63, 150, 12, R_ACCENT);
    cv_rect(38, 66, 158, 6, R_ACCENT);
    /* Bow sonar dome highlight (right) */
    cv_rect(186, 64, 10, 10, R_TXT);
    cv_rect(194, 66, 5, 6, R_TXT);
    /* Hull spine specular reflection */
    cv_rect(54, 62, 126, 2, RGB(165, 238, 255));
    /* Hull dark keel shadow */
    cv_rect(52, 74, 130, 3, RGB(26, 98, 130));
    /* Stern tail fins & propeller (left) */
    cv_rect(34, 57, 6, 24, RGB(44, 148, 188));
    cv_rect(30, 64, 5, 10, R_SWAP); /* bronze propeller glow */
    /* Subtle sonar wave below keel */
    cv_line(56, 86, 184, 86, RGB(22, 60, 82));
    cv_line(76, 92, 164, 92, RGB(16, 44, 62));
    cv_blit(0, 0);

    /* Band 2 (y=120..240): Logo Typography + Version + Credits */
    cv_begin(240, 120, RGB(5, 11, 20));
    cv_text_c(120, 10, &FONT_L, "REDOUTABLE", R_TXT);
    {
        char vb[20];
        char *p = r_cpy(vb, vb + 19, "v");
        r_cpy(p, vb + 19, RED_VERSION);
        cv_rect(86, 48, 68, 22, R_CARD_HI);
        cv_box_outline(86, 48, 68, 22, R_ACCENT);
        cv_text_c(120, 50, &FONT_U1, vb, R_SWAP);
    }
    cv_text_c(120, 80, &FONT_U2, "8-TRACK LIVE-CODE SYNTH", R_ACCENT);
    cv_text_c(120, 98, &FONT_U2, "gtredlink ` M-VAVE FM-1", R_DIM);
    cv_blit(0, 120);
    lcd_sync();
}

static void ui_draw_all(void)
{
    draw_header_band();
    draw_body_band();
    draw_knobs_band();
    g_ui.force_redraw = 0;
}
