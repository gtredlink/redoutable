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
static const char *const R_SC_CHAR[9] = {"A", "B", "C", "D", "E", "F", "G", "H", "-"};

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
    int testing = red_engine_is_testing();
    uint32_t cyc = red_engine_get_cycle();
    float ph = red_engine_get_phase();
    uint32_t sonar_px = (playing || testing) ? (uint32_t)(ph * 240.0f) : 0u;
    if (sonar_px > 240u) sonar_px = 240u;

    int has_toast = (g_ui.toast_msg[0] && (int32_t)(g_ui.toast_until_ms - plat_ms()) > 0);
    uint8_t sc = red_scene_get_active();
    int8_t  ps = red_scene_get_pending();

    uint32_t sig = 2166136261u;
    sig = fnv_mix(sig, g_ui.view | ((uint32_t)g_ui.sel_track << 4) | ((uint32_t)sc << 8) | ((uint32_t)(uint8_t)ps << 12));
    sig = fnv_mix(sig, (uint32_t)playing | ((uint32_t)red_song_is_enabled() << 1) | ((uint32_t)has_toast << 2) | ((uint32_t)testing << 3));
    if (has_toast) {
        for (const char *s = g_ui.toast_msg; *s; s++) sig = fnv_mix(sig, (uint8_t)*s);
    }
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
        /* Active Scene badge [A..H] + Song indicator */
        int32_t sx = 130;
        uint16_t scol = red_song_is_enabled() ? R_SWAP : R_ACCENT;
        cv_rect(sx, 5, 26, 20, R_CARD_HI);
        cv_box_outline(sx, 5, 26, 20, (ps >= 0) ? R_SWAP : scol);
        char sb[4] = {R_SC_CHAR[sc % RED_NUM_SCENES][0], red_song_is_enabled() ? '*' : 0, 0, 0};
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
        else if (testing)        p = r_cpy(p, end, "TST ");
        else if (playing) { p = r_cpy(p, end, ">"); p = r_int(p, end, (int32_t)(cyc % 99u) + 1); p = r_cpy(p, end, " "); }
        else                     p = r_cpy(p, end, "|| ");
        p = r_int(p, end, (int32_t)red_engine_get_bpm());
        cv_text_r(235, 17, &FONT_U2, b, (di.active == 2) ? R_REC : (testing ? R_SWAP : (playing ? R_ACCENT : R_TXT)));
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

    /* Title bar: LIVE CODE + Cat/Pack + Scene + Active Bank */
    uint8_t bank_base = (g_ui.sel_track >= 4u) ? 4u : 0u;
    {
        uint8_t pk = red_pack_get_active();
        char hdr[44];
        char *p = r_cpy(hdr, hdr + sizeof(hdr) - 1, "// ");
        if (pk > 0u) {
            p = r_cpy(p, hdr + sizeof(hdr) - 1, red_pack_cat_name(red_pack_cat(pk)));
            p = r_cpy(p, hdr + sizeof(hdr) - 1, "/");
        }
        p = r_cpy(p, hdr + sizeof(hdr) - 1, red_pack_name(pk));
        p = r_cpy(p, hdr + sizeof(hdr) - 1, " [");
        p = r_cpy(p, hdr + sizeof(hdr) - 1, R_SC_CHAR[red_scene_get_active() % RED_NUM_SCENES]);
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
              fr ? "B1-8:T1-8 ` SEL+B:Mute ` PRESET:Style | ALGO:Pack"
                 : "B1-8:T1-8 ` SEL+B:Mute ` PRESET:Style | ALGO:Pack",
              R_DIM);
    cv_blit(0, 36);
}

/* 2. SEQ: 8 Scenes (A..H) & 16-step Song Arranger */
static void draw_body_seq(void)
{
    int fr = (red_engine_get_lang() != 0);
    uint8_t cur = red_scene_get_active();
    int8_t  pnd = red_scene_get_pending();
    int song = red_song_is_enabled();

    cv_begin(240, 124, R_BG);
    cv_text(6, 1, &FONT_U2, fr ? "CHAINE SONG & SCENES A-H" : "SONG CHAIN & SCENES A-H", R_ACCENT);
    cv_text_r(234, 1, &FONT_U2, song ? "SONG ON" : "LOOP SCEN", song ? R_SWAP : R_DIM);

    /* 8 Scene Cards A..H in compact 2x4 grid (y = 17..61) */
    static const char *const SC_DESC[RED_NUM_SCENES] = {
        "INTRO", "GROOV", "BREAK", "DROP", "RHYTH", "MELO", "PEAK", "OUTRO"
    };
    for (uint8_t s = 0; s < RED_NUM_SCENES; s++) {
        int32_t col = s % 4u, row = s / 4u;
        int32_t x = 4 + col * 59;
        int32_t y = 58 + row * 22;
        int is_act = (s == cur);
        int is_pnd = (s == pnd);
        cv_rect(x, y, 55, 19, is_act ? R_CARD_HI : R_CARD);
        cv_box_outline(x, y, 55, 19, is_pnd ? R_SWAP : (is_act ? R_ACCENT : R_BORDER));
        cv_text(x + 4, y + 3, &FONT_U2, R_SC_CHAR[s], is_act ? R_ACCENT : R_TXT);
        cv_text_r(x + 51, y + 3, &FONT_U2, SC_DESC[s], is_pnd ? R_SWAP : (is_act ? R_TXT : R_DIM));
    }

    /* 16-step Song Chain Strip (scrolling 8-step window 1..8 or 9..16, y = 64..104) */
    uint8_t win = (g_ui.song_edit_pos >= 8u) ? 8u : 0u;
    cv_text(6, 15, &FONT_U2,
            win ? (fr ? "CHAINE SONG (9-16 / 16):" : "SONG CHAIN (9-16 / 16):")
                : (fr ? "CHAINE SONG (1-8 / 16):"  : "SONG CHAIN (1-8 / 16):"),
            R_DIM);
    cv_text_r(234, 15, &FONT_U2, win ? "< 1-8" : "9-16 >", R_SWAP);
    uint8_t spos = red_song_get_pos();
    for (uint8_t j = 0; j < 8u; j++) {
        uint8_t i = (uint8_t)(win + j);
        int32_t x = 4 + (int32_t)j * 29;
        uint8_t sv = red_song_get_step(i);
        int is_play = (song && i == spos);
        int is_edit = (i == g_ui.song_edit_pos);
        cv_rect(x, 28, 26, 25, is_play ? R_SWAP : (is_edit ? R_CARD_HI : R_CARD));
        cv_box_outline(x, 28, 26, 25, is_edit ? R_ACCENT : R_BORDER);
        cv_text_c(x + 13, 33, &FONT_U1, R_SC_CHAR[sv % (RED_NUM_SCENES + 1u)], is_play ? R_BG : R_TXT);
    }

    cv_text_c(120, 106, &FONT_U2,
              fr ? "N1-8:Scene ` K4:Lettre du pas ` OCT:Pas"
                 : "T1-8:Scene ` K4:Step letter ` OCT:Step",
              R_DIM);
    cv_blit(0, 36);
}

/* 2b. SAVE: 8 project slots (long-press SAVE), quick-save target highlighted */
static void draw_body_save(void)
{
    int fr = (red_engine_get_lang() != 0);
    cv_begin(240, 124, R_BG);
    cv_text(6, 2, &FONT_U2, fr ? "SAUVEGARDE & SLOTS" : "SAVE & SLOTS", R_ACCENT);
    cv_text_r(234, 2, &FONT_U2, "8 SLOTS", R_SWAP);

    for (uint8_t s = 0; s < RED_SAVE_SLOTS; s++) {
        int32_t col = s % 2u, row = s / 2u;
        int32_t x = 4 + col * 118;
        int32_t y = 16 + row * 25;
        int sel = (s == g_ui.save_slot);
        int used = ((g_ui.save_used >> s) & 1u) != 0;
        int confirm = (g_ui.save_confirm == s);
        int del = (g_ui.save_delete == s);
        uint16_t edge = del ? R_REC : (confirm ? R_SWAP : (sel ? R_ACCENT : R_BORDER));

        cv_rect(x, y, 114, 23, sel ? R_CARD_HI : R_CARD);
        cv_box_outline(x, y, 114, 23, edge);
        cv_rect(x + 4, y + 3, 14, 17, del ? R_REC : (sel ? R_ACCENT : R_CARD_HI));
        {
            char nb[3] = {(char)('1' + s), 0, 0};
            cv_text_c(x + 11, y + 6, &FONT_U2, nb, (sel || del) ? R_BG : R_TXT);
        }
        if (used) {
            char line[20];
            char *p = r_cpy(line, line + 19, red_pack_name(g_ui.save_meta_pack[s]));
            p = r_cpy(p, line + 19, "/");
            r_cpy(p, line + 19, R_SC_CHAR[g_ui.save_meta_scene[s] % RED_NUM_SCENES]);
            cv_text(x + 22, y + 2, &FONT_U2, line, sel ? R_TXT : R_DIM);
            char bb[6];
            r_int(bb, bb + 5, (int32_t)g_ui.save_meta_bpm[s]);
            cv_text_r(x + 110, y + 12, &FONT_U2, bb, R_DIM);
        } else {
            cv_text(x + 22, y + 6, &FONT_U2, fr ? "VIDE" : "EMPTY", R_MUTE);
        }
    }
    cv_blit(0, 36);
}

/* 3. EDIT 1/3: Dynamic Track Pipeline [SRC > B1..B12 +] + 48 ALGO Recipes */
static void draw_body_edit(void)
{
    uint8_t st = g_ui.sel_track;
    uint16_t tcol = R_TRK_COL[st];
    int fr = (red_engine_get_lang() != 0);
    int show_snip = (g_ui.sel_slot > 0 && (int32_t)(g_ui.snippet_until_ms - plat_ms()) > 0);
    uint8_t nact = red_track_active_block_count(st);
    uint8_t vis_slots = (uint8_t)(1u + (nact < RED_NUM_BLOCKS ? (nact + 1u) : RED_NUM_BLOCKS));
    if (g_ui.sel_slot >= vis_slots) g_ui.sel_slot = (uint8_t)(vis_slots - 1u);

    cv_begin(240, 124, R_BG);

    /* Active track header + voice name + dynamic block counter (e.g. "2/12 1/3") */
    {
        char hdr[40];
        char *p = r_cpy(hdr, hdr + sizeof(hdr) - 1, R_TRK_TAG[st]);
        p = r_cpy(p, hdr + sizeof(hdr) - 1, " ");
        p = r_cpy(p, hdr + sizeof(hdr) - 1, R_TRK_NAME[st]);
        p = r_cpy(p, hdr + sizeof(hdr) - 1, " : ");
        r_cpy(p, hdr + sizeof(hdr) - 1, red_track_voice_name(st, red_track_get_voice(st)));
        cv_text(6, 2, &FONT_U2, hdr, tcol);

        char pg[20];
        p = r_int(pg, pg + sizeof(pg) - 1, (int32_t)nact);
        p = r_cpy(p, pg + sizeof(pg) - 1, "/");
        p = r_int(p, pg + sizeof(pg) - 1, (int32_t)RED_NUM_BLOCKS);
        r_cpy(p, pg + sizeof(pg) - 1, " [1/3]");
        cv_text_r(234, 2, &FONT_U2, pg, R_SWAP);
    }

    /* Dynamic scrolling 4-slot window over [SRC, B1..Bn, +] (up to 12 blocks!) */
    uint8_t show_n = (vis_slots < 4u) ? vis_slots : 4u;
    uint8_t win0 = 0u;
    if (vis_slots > 4u && g_ui.sel_slot >= 3u) {
        win0 = (uint8_t)(g_ui.sel_slot - 2u);
        if (win0 + 4u > vis_slots) win0 = (uint8_t)(vis_slots - 4u);
    }
    for (uint8_t i = 0; i < show_n; i++) {
        uint8_t s = (uint8_t)(win0 + i);
        int32_t x = 6 + (int32_t)i * 58;
        int is_slot = (s == g_ui.sel_slot);
        int is_add  = (s > nact);
        char label[12];
        if (s == 0u) {
            r_cpy(label, label + 11, "SRC");
        } else {
            uint8_t bt = red_block_get_type(st, (uint8_t)(s - 1u));
            if (bt) {
                r_cpy(label, label + 11, red_block_type_name(bt));
            } else {
                char *lp = r_cpy(label, label + 11, is_add ? "+ B" : "B");
                r_int(lp, label + 11, (int32_t)s);
            }
        }
        cv_rect(x, 20, 52, 21, is_slot ? tcol : R_CARD);
        if (!is_slot) cv_box_outline(x, 20, 52, 21, is_add ? R_SWAP : R_BORDER);
        cv_text_c(x + 26, 23, &FONT_U2, label, is_slot ? R_BG : (is_add ? R_SWAP : R_TXT));
        if (i + 1u < show_n) cv_text(x + 53, 23, &FONT_U2, ">", R_DIM);
    }
    if (win0 > 0u) cv_text(1, 23, &FONT_U2, "<", R_SWAP);
    if (win0 + show_n < vis_slots) cv_text(234, 23, &FONT_U2, ">", R_SWAP);

    /* Enlarged Focus One-Liner with live playhead (y = 46..72) */
    {
        char line[80];
        uint16_t hl0 = 0, hl1 = 0;
        red_track_format_line(st, line, sizeof(line), &hl0, &hl1);
        cv_rect(4, 46, 232, 26, RGB(12, 20, 30));
        cv_box_outline(4, 46, 232, 26, tcol);
        const felucca_font_t *f = (text_w(&FONT_U1, line) <= 220) ? &FONT_U1 : &FONT_U2;
        int32_t tx = 10, ty = (f == &FONT_U1) ? 51 : 52;
        if ((red_engine_is_playing() || red_engine_is_testing()) && hl1 > hl0 && hl1 <= 79u) {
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

    /* Live Categorized Strudel/Sonic Pi Autocomplete Box on ALGO (y = 76..106) */
    cv_rect(4, 76, 232, 30, show_snip ? RGB(22, 38, 54) : R_CARD);
    cv_box_outline(4, 76, 232, 30, show_snip ? R_SWAP : R_BORDER);
    if (g_ui.sel_slot == 0) {
        cv_text(10, 79, &FONT_U2, fr ? "EDIT:Notes 2/3 ` ALGO:+Fn (max 12)" : "EDIT:Notes 2/3 ` ALGO:+Fn (max 12)", R_TXT);
        cv_text(10, 93, &FONT_U2, fr ? "N10:TEST solo ` ARP:Generer motif" : "T10:TEST solo ` ARP:Gen pattern", R_DIM);
    } else {
        char sc[48];
        char *p = r_cpy(sc, sc + sizeof(sc) - 1, "[");
        p = r_cpy(p, sc + sizeof(sc) - 1, red_snippet_cat_name(red_snippet_cat(g_ui.snippet_idx)));
        p = r_cpy(p, sc + sizeof(sc) - 1, "] ALGO: ");
        r_cpy(p, sc + sizeof(sc) - 1, red_snippet_code(g_ui.snippet_idx));
        cv_text(10, 78, &FONT_U2, sc, R_SWAP);
        cv_text(10, 92, &FONT_U2, red_snippet_desc(g_ui.snippet_idx, (uint8_t)fr), R_TXT);
    }

    cv_text_c(120, 110, &FONT_U2,
              fr ? "OCT:Slot ` ALGO:Fn(SEL:Cat) ` N10:TEST"
                 : "OCT:Slot ` ALGO:Fn(SEL:Cat) ` T10:TEST",
              R_DIM);
    cv_blit(0, 36);
}

/* 3b. EDIT 2/3: In-place Step-by-Step Note Editor on existing track SRC! */
static void draw_body_stepedit(void)
{
    uint8_t st = g_ui.sel_track;
    uint16_t tcol = R_TRK_COL[st];
    int fr = (red_engine_get_lang() != 0);
    int is_drum = ((st & 3u) == 3u);
    static const char *const DGL[4] = {"x", "o", "-", "*"};

    cv_begin(240, 124, R_BG);
    {
        char hdr[40];
        char *p = r_cpy(hdr, hdr + 39, fr ? "NOTES " : "NOTES ");
        p = r_cpy(p, hdr + 39, R_TRK_TAG[st]);
        p = r_cpy(p, hdr + 39, " ");
        r_cpy(p, hdr + 39, R_TRK_NAME[st]);
        cv_text(6, 2, &FONT_U2, hdr, tcol);
        cv_text_r(234, 2, &FONT_U2, "EDIT 2/3", R_SWAP);
    }

    /* 8 Step Cells (y = 20..64) */
    uint8_t len = red_stepedit_len();
    for (uint8_t i = 0; i < len && i < 8u; i++) {
        int32_t x = 4 + (int32_t)i * 29;
        uint8_t ty = 0, vel = 100;
        int8_t val = 0;
        red_stepedit_get(i, &ty, &val, &vel);
        int is_cur = (i == g_ui.step_cursor);
        cv_rect(x, 22, 26, 42, is_cur ? tcol : (ty == RED_NODE_NOTE ? R_CARD_HI : R_CARD));
        if (!is_cur) cv_box_outline(x, 22, 26, 42, ty == RED_NODE_NOTE ? tcol : R_BORDER);
        char idx_s[4] = {(char)('1' + i), 0, 0, 0};
        cv_text_c(x + 13, 24, &FONT_U2, idx_s, is_cur ? R_BG : R_DIM);
        char ns[8];
        if (ty == RED_NODE_REST) r_cpy(ns, ns + 7, "~");
        else if (ty == RED_NODE_HOLD) r_cpy(ns, ns + 7, "_");
        else if (is_drum) r_cpy(ns, ns + 7, DGL[val & 3]);
        else r_int(ns, ns + 7, val);
        cv_text_c(x + 13, 42, &FONT_U1, ns, is_cur ? R_BG : R_TXT);
    }

    /* Live Compressed Strudel One-Liner (y = 70..100) */
    {
        char line[80];
        uint16_t h0 = 0, h1 = 0;
        red_track_format_line(st, line, sizeof(line), &h0, &h1);
        cv_rect(4, 72, 232, 28, RGB(12, 20, 30));
        cv_box_outline(4, 72, 232, 28, R_BORDER);
        const felucca_font_t *f = (text_w(&FONT_U1, line) <= 220) ? &FONT_U1 : &FONT_U2;
        cv_text_c(120, (f == &FONT_U1) ? 78 : 79, f, line, R_TXT);
    }

    cv_text_c(120, 108, &FONT_U2,
              fr ? "OCT:Pas ` K2:Note ` B9-16:Ecrire ` N10:TEST"
                 : "OCT:Step ` K2:Note ` B9-16:Write ` T10:TEST",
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

/* 5. ENV 1/2 (64 Voices: Classic 1..8 / Math 9..16) & ENV 2/2 (Math Formula Sculpt) */
static void draw_body_env(void)
{
    uint8_t st = g_ui.sel_track;
    uint16_t tcol = R_TRK_COL[st];
    uint8_t cur_v = red_track_get_voice(st);
    int is_math = (cur_v >= 8u);
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);
    if (g_ui.env_page == 0u) {
        char hdr[44];
        char *p = r_cpy(hdr, hdr + 43, R_TRK_TAG[st]);
        p = r_cpy(p, hdr + 43, " ");
        p = r_cpy(p, hdr + 43, R_TRK_NAME[st]);
        r_cpy(p, hdr + 43, is_math ? " [MATH 9-16]" : " [CLAS 1-8]");
        cv_text(6, 2, &FONT_U2, hdr, is_math ? R_SWAP : tcol);
        cv_text_r(234, 2, &FONT_U2, "ENV 1/2", R_DIM);

        uint8_t base = is_math ? 8u : 0u;
        for (uint8_t i = 0; i < 8u; i++) {
            uint8_t v = (uint8_t)(base + i);
            int32_t col = i % 4u, row = i / 4u;
            int32_t x = 4 + col * 59, y = 20 + row * 34;
            int sel = (v == cur_v);
            uint16_t sc = is_math ? R_SWAP : tcol;
            cv_rect(x, y, 55, 30, sel ? sc : R_CARD);
            if (!sel) cv_box_outline(x, y, 55, 30, R_BORDER);
            char num[4] = {(char)('1' + i), 0, 0, 0};
            cv_text(x + 4, y + 1, &FONT_U2, num, sel ? R_BG : R_DIM);
            cv_text_c(x + 28, y + 13, &FONT_U2, red_track_voice_name(st, v), sel ? R_BG : R_TXT);
        }

        /* Active formula preview strip */
        cv_rect(4, 90, 232, 16, RGB(12, 20, 30));
        cv_box_outline(4, 90, 232, 16, is_math ? R_SWAP : R_BORDER);
        cv_text_c(120, 91, &FONT_U2, red_track_voice_formula(st, cur_v), is_math ? R_SWAP : R_DIM);

        cv_text_c(120, 109, &FONT_U2,
                  fr ? "SEL+K1/B1-8:Math ` ENV:Sculpt ` N10:TEST"
                     : "SEL+K1/B1-8:Math ` ENV:Sculpt ` T10:TEST",
                  R_DIM);
    } else {
        /* ENV 2/2: Mathematical Formula Sculptor */
        char hdr[44];
        char *p = r_cpy(hdr, hdr + 43, "MATH ");
        p = r_cpy(p, hdr + 43, R_TRK_TAG[st]);
        p = r_cpy(p, hdr + 43, ": ");
        r_cpy(p, hdr + 43, red_track_voice_name(st, cur_v));
        cv_text(6, 2, &FONT_U2, hdr, R_SWAP);
        cv_text_r(234, 2, &FONT_U2, "ENV 2/2", R_ACCENT);

        /* Equation banner */
        cv_rect(4, 20, 232, 24, RGB(12, 20, 30));
        cv_box_outline(4, 20, 232, 24, R_SWAP);
        cv_text_c(120, 25, &FONT_U2, red_track_voice_formula(st, cur_v), R_TXT);

        /* 4 sculpt meters */
        static const char *const ML[4] = {"MOD/RAT", "FOLD/SHP", "PITCH-ENV", "NOISE/SUB"};
        for (uint8_t k = 0; k < 4u; k++) {
            int32_t y = 49 + (int32_t)k * 14;
            int8_t v = red_track_get_math_param(st, k);
            int32_t pct = (k == 2u) ? (v + 50) : v;
            if (pct < 0) pct = 0;
            if (pct > 100) pct = 100;
            cv_text(6, y, &FONT_U2, ML[k], R_DIM);
            cv_rect(78, y + 3, 126, 8, R_CARD);
            if (pct > 0) cv_rect(78, y + 3, (126 * pct) / 100, 8, (k == 2u) ? R_ACCENT : R_SWAP);
            char vb[8]; char *vp = vb;
            if (k == 2u && v > 0) vp = r_cpy(vp, vb + 7, "+");
            r_int(vp, vb + 7, v);
            cv_text_r(234, y, &FONT_U2, vb, R_TXT);
        }

        cv_text_c(120, 108, &FONT_U2,
                  fr ? "K1-4:Model ` B9-16:Jouer ` N10:TEST"
                     : "K1-4:Sculpt ` B9-16:Play ` T10:TEST",
                  R_DIM);
    }
    cv_blit(0, 36);
}

/* 6. FX 1/2 (Delay/DJ/Crush) & FX 2/2 (Stereo Reverb/Chorus/Punch) */
static void draw_body_fx(void)
{
    red_fx_cfg_t fx;
    red_fx_get(&fx);
    int fr = (red_engine_get_lang() != 0);

    cv_begin(240, 124, R_BG);
    if (g_ui.fx_page == 0u) {
        cv_text(6, 2, &FONT_U2, fr ? "FX DELAY & FILTRE" : "FX DELAY & FILTER", R_ACCENT);
        cv_text_r(234, 2, &FONT_U2, "FX 1/2", R_SWAP);
        char fc[64];
        char *p = r_cpy(fc, fc + 63, "with_fx :dly, ");
        p = r_cpy(p, fc + 63, red_fx_div_name(fx.dly_div));
        p = r_cpy(p, fc + 63, ", mix: ");
        p = r_int(p, fc + 63, fx.dly_mix);
        r_cpy(p, fc + 63, "%");
        cv_rect(4, 20, 232, 24, RGB(12, 20, 30));
        cv_box_outline(4, 20, 232, 24, R_ACCENT);
        cv_text_c(120, 25, &FONT_U2, fc, R_TXT);
    } else {
        cv_text(6, 2, &FONT_U2, fr ? "FX REVERB & CHORUS" : "FX REVERB & CHORUS", R_SWAP);
        cv_text_r(234, 2, &FONT_U2, "FX 2/2", R_ACCENT);
        char fc[64];
        char *p = r_cpy(fc, fc + 63, "with_fx :rev ");
        p = r_int(p, fc + 63, fx.rev_mix);
        p = r_cpy(p, fc + 63, "%, :chr ");
        p = r_int(p, fc + 63, fx.chorus);
        r_cpy(p, fc + 63, "%");
        cv_rect(4, 20, 232, 24, RGB(12, 20, 30));
        cv_box_outline(4, 20, 232, 24, R_SWAP);
        cv_text_c(120, 25, &FONT_U2, fc, R_TXT);
    }

    /* Delay/Rev Sends for all 8 tracks T1..T8 (TOP 1-8 toggle!) */
    cv_text(6, 48, &FONT_U2, fr ? "SENDS FX T1-T8 (NOIRES 1-8):" : "FX SENDS T1-T8 (TOP 1-8):", R_DIM);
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
              fr ? "FX / OCT:Page 1-2 ` N1-8:Send ` B9-16:Jouer"
                 : "FX / OCT:Page 1-2 ` T1-8:Send ` B9-16:Play",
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
              fr ? "K1-K4:Regler ` N10:TEST ` SAVE:Appliquer"
                 : "K1-K4:Tweak ` T10:TEST ` SAVE:Apply",
              R_DIM);
    cv_blit(0, 36);
}

/* 9. GLO 1/2 (Tempo, Scale & Chords) & GLO 2/2 (System, Lang & Flash) */
static void draw_body_global(void)
{
    int fr = (red_engine_get_lang() != 0);
    cv_begin(240, 124, R_BG);

    if (g_ui.glo_page == 0u) {
        cv_text(6, 2, &FONT_U2, fr ? "TEMPO, GAMME & ACCORDS" : "TEMPO, SCALE & CHORDS", R_ACCENT);
        cv_text_r(234, 2, &FONT_U2, "GLO 1/2", R_SWAP);

        /* Big BPM + Scale Card */
        cv_rect(4, 20, 232, 34, RGB(12, 20, 30));
        cv_box_outline(4, 20, 232, 34, R_ACCENT);
        {
            char bpm_s[24];
            char *p = r_int(bpm_s, bpm_s + 23, (int32_t)red_engine_get_bpm());
            r_cpy(p, bpm_s + 23, " BPM");
            cv_text(14, 28, &FONT_U1, bpm_s, R_SWAP);

            char scl_s[24];
            p = r_cpy(scl_s, scl_s + 23, RED_NOTE_NAMES[red_engine_get_global_root() % 12u]);
            p = r_cpy(p, scl_s + 23, " ");
            r_cpy(p, scl_s + 23, RED_SCALES[red_engine_get_global_scale() % RED_SCALE_COUNT].name);
            cv_text_r(226, 28, &FONT_U1, scl_s, R_TXT);
        }

        /* Chord Progression readout */
        {
            char line[48];
            char *p = r_cpy(line, line + 47, fr ? "Accords: " : "Chords: ");
            p = r_cpy(p, line + 47, red_prog_name(red_engine_get_prog()));
            p = r_cpy(p, line + 47, " [");
            p = r_int(p, line + 47, (int32_t)red_engine_get_prog_step() + 1);
            r_cpy(p, line + 47, "/4]");
            cv_text(8, 62, &FONT_U2, line, R_TXT);
        }
        cv_text(8, 82, &FONT_U2,
                fr ? "GLO court:Page 2/2 ` GLO long:Aide ROM"
                   : "Short GLO:Page 2/2 ` Hold GLO:ROM Help",
                R_DIM);
        cv_text_c(120, 108, &FONT_U2,
                  fr ? "K1:BPM ` K2:Note ` K3:Gamme ` K4:Accords"
                     : "K1:BPM ` K2:Root ` K3:Scale ` K4:Chords",
                  R_ACCENT);
    } else {
        cv_text(6, 2, &FONT_U2, fr ? "SYSTEME, LANG & FLASH" : "SYSTEM, LANG & FLASH", R_SWAP);
        cv_text_r(234, 2, &FONT_U2, "GLO 2/2", R_ACCENT);
        {
            char ver[24];
            char *p = r_cpy(ver, ver + 23, "REDOUTABLE v");
            r_cpy(p, ver + 23, RED_VERSION);
            cv_text(8, 22, &FONT_U2, ver, R_TXT);
        }
        {
            char line[48];
            char *p = r_cpy(line, line + 47, "CPU0: ");
            p = r_int(p, line + 47, (int32_t)plat_cpu_pct());
            p = r_cpy(p, line + 47, "%   RAM: ");
            p = r_int(p, line + 47, (int32_t)(plat_ram_used() / 1024u));
            r_cpy(p, line + 47, "/98 KB");
            cv_text(8, 42, &FONT_U2, line, R_TXT);
        }
        {
            int clean = (g_ui.saved_hash != 0u && g_ui.saved_hash == red_state_hash());
            cv_text(8, 62, &FONT_U2,
                    clean ? (fr ? "Flash v6: Sauve (OK)" : "Flash v6: Saved (clean)")
                          : (fr ? "Flash v6: Modifie (SAVE)" : "Flash v6: Modified (SAVE)"),
                    clean ? R_TRK_COL[3] : R_SWAP);
        }
        cv_text(8, 82, &FONT_U2, "USB: REDOUTABLE FM-1 ` MIDI Ch 1-8", R_DIM);
        cv_text_c(120, 108, &FONT_U2,
                  fr ? "Hold GLO:Aide ROM ` OCT-+ 5s:UBOOT"
                     : "Hold GLO:ROM Help ` OCT-+ 5s:UBOOT",
                  R_ACCENT);
    }
    cv_blit(0, 36);
}

/* 10. HELP: Bilingual ROM Help (10 cards, 0 B RAM) */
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
    sig = fnv_mix(sig, g_ui.env_page | ((uint32_t)g_ui.fx_page << 2) | ((uint32_t)g_ui.glo_page << 4) | ((uint32_t)g_ui.step_cursor << 8));
    sig = fnv_mix(sig, g_ui.song_edit_pos | ((uint32_t)g_ui.snippet_idx << 8) | ((uint32_t)red_pack_get_active() << 16));
    sig = fnv_mix(sig, (uint32_t)g_ui.save_slot | ((uint32_t)g_ui.save_used << 8) |
                       ((uint32_t)g_ui.save_confirm << 16) | ((uint32_t)g_ui.save_delete << 24));
    for (uint8_t s = 0; s < RED_SAVE_SLOTS; s++)
        sig = fnv_mix(sig, (uint32_t)g_ui.save_meta_bpm[s] |
                           ((uint32_t)g_ui.save_meta_pack[s] << 8) |
                           ((uint32_t)g_ui.save_meta_scene[s] << 16));
    sig = fnv_mix(sig, red_state_hash());
    sig = fnv_mix(sig, (uint32_t)red_engine_is_playing() | ((uint32_t)red_engine_is_testing() << 1) | ((uint32_t)red_song_get_pos() << 4) | ((uint32_t)red_engine_get_prog_step() << 8));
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
    case RED_VIEW_HOME:     draw_body_home();     break;
    case RED_VIEW_SEQ:      draw_body_seq();      break;
    case RED_VIEW_EDIT:     draw_body_edit();     break;
    case RED_VIEW_STEPEDIT: draw_body_stepedit(); break;
    case RED_VIEW_DRAFT:    draw_body_draft();    break;
    case RED_VIEW_ENV:      draw_body_env();      break;
    case RED_VIEW_FX:       draw_body_fx();       break;
    case RED_VIEW_LFO:      draw_body_lfo();      break;
    case RED_VIEW_ARP:      draw_body_arp();      break;
    case RED_VIEW_GLO:      draw_body_global();   break;
    case RED_VIEW_HELP:     draw_body_help();     break;
    case RED_VIEW_SAVE:     draw_body_save();     break;
    default:                draw_body_home();     break;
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
    sig = fnv_mix(sig, g_ui.env_page | ((uint32_t)g_ui.fx_page << 2) | ((uint32_t)g_ui.glo_page << 4) | ((uint32_t)g_ui.step_cursor << 8));
    sig = fnv_mix(sig, (uint32_t)g_ui.save_slot | ((uint32_t)g_ui.save_used << 8) |
                       ((uint32_t)g_ui.save_confirm << 16) | ((uint32_t)g_ui.save_delete << 24));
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
        cv_text_c(120, 18, &FONT_U2, fr ? "K1 : Page precedente / suivante" : "K1 : Previous / next page", R_TXT);
        cv_text_c(120, 36, &FONT_U2, fr ? "K4 : Langue FR / EN" : "K4 : Language EN / FR", R_SWAP);
        cv_text_c(120, 52, &FONT_U2, fr ? "HOME / GLO : Fermer l'aide" : "HOME / GLO : Close help", R_DIM);
        cv_blit(0, 160);
        return;
    }

    if (g_ui.view == RED_VIEW_SAVE) {
        char line[48];
        char *p = r_cpy(line, line + 47, "K1: SLOT ");
        p = r_int(p, line + 47, (int32_t)g_ui.save_slot + 1);
        p = r_cpy(p, line + 47, " / 8  `  ");
        r_cpy(p, line + 47, fr ? "BLANCHES 1-8: CHOISIR" : "WHITE 1-8: PICK");
        int armed = (g_ui.save_confirm == g_ui.save_slot) &&
                    (int32_t)(g_ui.save_confirm_until_ms - plat_ms()) > 0;
        int del = (g_ui.save_delete == g_ui.save_slot) &&
                  (int32_t)(g_ui.save_delete_until_ms - plat_ms()) > 0;
        cv_rect(6, 8, 228, 64, R_CARD);
        cv_box_outline(6, 8, 228, 64, del ? R_REC : (armed ? R_SWAP : R_BORDER));
        cv_text_c(120, 14, &FONT_U2, line, R_TXT);
        cv_text_c(120, 32, &FONT_U2,
                  fr ? "SAVE: ECRIRE ` PLAY: CHARGER" : "SAVE: WRITE ` PLAY: LOAD",
                  R_ACCENT);
        cv_text_c(120, 50, &FONT_U2,
                  del ? (fr ? "SEL+SAVE ENCORE: EFFACER?" : "SEL+SAVE AGAIN: DELETE?")
                      : armed ? (fr ? "SAVE ENCORE: ECRASER" : "SAVE AGAIN: OVERWRITE")
                              : (fr ? "SEL+SAVE: EFFACER ` HOME/GLO: FERMER"
                                    : "SEL+SAVE: DELETE ` HOME/GLO: CLOSE"),
                  del ? R_REC : (armed ? R_SWAP : R_DIM));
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
        r_cpy(vals[1], vals[1] + 11, R_SC_CHAR[red_scene_get_active() % RED_NUM_SCENES]);
        char *p = vals[2];
        if (fx.dj_filter > 0) p = r_cpy(p, vals[2] + 11, "+");
        r_int(p, vals[2] + 11, fx.dj_filter);
        p = r_int(vals[3], vals[3] + 11, fx.dly_mix);
        r_cpy(p, vals[3] + 11, "%");
        pct[0] = ((red_pack_get_active() + 1) * 100) / RED_NUM_PACKS;
        pct[1] = ((red_scene_get_active() + 1) * 100) / RED_NUM_SCENES;
        pct[2] = (fx.dj_filter + 100) / 2;
        pct[3] = fx.dly_mix;
        break;
    }
    case RED_VIEW_SEQ: {
        static const char *const B_STR[5] = {"1", "2", "4", "8", "16"};
        accent = R_SWAP;
        labels[0] = "MODE"; labels[1] = "BARS"; labels[2] = "STEP"; labels[3] = "SCEN";
        r_cpy(vals[0], vals[0] + 11, red_song_is_enabled() ? "SONG" : "SCEN");
        r_cpy(vals[1], vals[1] + 11, B_STR[red_song_get_bars_idx() % 5u]);
        r_int(vals[2], vals[2] + 11, (int32_t)g_ui.song_edit_pos + 1);
        r_cpy(vals[3], vals[3] + 11, R_SC_CHAR[red_song_get_step(g_ui.song_edit_pos) % (RED_NUM_SCENES + 1u)]);
        pct[0] = red_song_is_enabled() ? 100 : 30;
        pct[1] = (red_song_get_bars_idx() + 1) * 20;
        pct[2] = ((g_ui.song_edit_pos + 1) * 100) / RED_SONG_LEN;
        pct[3] = ((red_song_get_step(g_ui.song_edit_pos) + 1) * 100) / (RED_NUM_SCENES + 1);
        break;
    }
    case RED_VIEW_EDIT:
        if (sl == 0) {
            labels[0] = "CYC"; labels[1] = "TRNS"; labels[2] = "TONE"; labels[3] = "LVL";
            for (uint8_t k = 0; k < 4u; k++) red_track_format_src_param(st, k, vals[k], 12);
            pct[0] = ((red_track_get_src_param(st, 0) + 1) * 100) / 6;
            pct[1] = ((red_track_get_src_param(st, 1) + 24) * 100) / 48;
            pct[2] = red_track_get_src_param(st, 2);
            pct[3] = red_track_get_src_param(st, 3);
        } else {
            uint8_t bidx = (uint8_t)(sl - 1u);
            uint8_t bt = red_block_get_type(st, bidx);
            for (uint8_t k = 0; k < 4u; k++) {
                labels[k] = red_block_param_label(st, bidx, k);
                red_block_format_param(st, bidx, k, vals[k], 12);
                int16_t raw = red_block_get_param(st, bidx, k);
                if (bt == RED_BLK_EUC) pct[k] = (k == 3) ? raw : ((raw * 100) / 32);
                else if (bt == RED_BLK_SCALE) pct[k] = (k == 0) ? ((raw * 100) / (RED_SCALE_COUNT - 1)) : (k == 1) ? ((raw * 100) / 11) : (k == 2) ? (((raw + 24) * 100) / 48) : (((raw + 3) * 100) / 6);
                else if (bt == RED_BLK_EVERY) pct[k] = (k == 0) ? ((raw * 100) / 16) : (k == 1) ? (((raw + 1) * 100) / 10) : (k == 2) ? raw : ((raw * 100) / 15);
                else if (bt == RED_BLK_DEGRADE) pct[k] = (k == 0) ? (((raw + 1) * 100) / 11) : (k == 1) ? (raw ? 100 : 0) : raw;
                else if (bt == RED_BLK_JUX) pct[k] = (k == 0) ? (((raw + 1) * 100) / 10) : (k == 2) ? (((raw + 1) * 100) / 9) : raw;
                else if (bt == RED_BLK_PLY) pct[k] = (k == 0) ? (((raw + 1) * 100) / 8) : (k == 2) ? (((raw + 7) * 100) / 14) : raw;
                else if (bt == RED_BLK_CHORD) pct[k] = (k == 0) ? (((raw + 1) * 100) / 9) : (k == 1) ? (((raw + 1) * 100) / 4) : (k == 2) ? (((raw + 1) * 100) / 7) : raw;
                else if (bt == RED_BLK_ITER) pct[k] = (k == 0) ? (((raw + 1) * 100) / 5) : (k == 1) ? (((raw + 1) * 100) / 8) : raw;
                else if (bt == RED_BLK_CHUNK) pct[k] = (k == 0) ? (((raw + 1) * 100) / 6) : (k == 1) ? (((raw + 1) * 100) / 8) : (k == 2) ? (((raw + 1) * 100) / 3) : raw;
                else if (bt == RED_BLK_FILL) pct[k] = (k == 0) ? (((raw + 1) * 100) / 6) : (k == 1) ? (((raw + 1) * 100) / 5) : (k == 2) ? (((raw + 1) * 100) / 8) : raw;
                else if (bt == RED_BLK_ECHO) pct[k] = (k == 0) ? ((raw * 100) / 8) : (k == 1) ? (((raw + 1) * 100) / 8) : (k == 2) ? raw : (((raw + 12) * 100) / 24);
                else if (bt == RED_BLK_ARP) pct[k] = (k == 0) ? (((raw + 1) * 100) / 7) : (k == 1) ? (((raw + 1) * 100) / 7) : (k == 2) ? ((raw * 100) / 3) : raw;
                else if (bt == RED_BLK_MASK) pct[k] = (k == 0) ? (((raw + 1) * 100) / 12) : (k == 1) ? (((raw + 1) * 100) / 4) : (k == 2) ? ((raw * 100) / 15) : (raw ? 100 : 25);
                else if (bt == RED_BLK_ADD) pct[k] = (k == 0) ? (((raw + 1) * 100) / 12) : (k == 1) ? (((raw + 1) * 100) / 5) : (k == 2) ? raw : (((raw + 12) * 100) / 24);
                else if (bt == RED_BLK_WALK) pct[k] = (k == 0) ? raw : (k == 1) ? ((raw * 100) / 14) : (k == 2) ? (((raw + 1) * 100) / 5) : ((raw * 100) / 31);
                else if (bt == RED_BLK_GATE) pct[k] = (k == 0) ? (((raw + 1) * 100) / 9) : (k == 1) ? (((raw + 1) * 100) / 6) : raw;
                else pct[k] = 0;
            }
        }
        break;
    case RED_VIEW_STEPEDIT: {
        uint8_t ty = 0, vel = 100; int8_t val = 0;
        red_stepedit_get(g_ui.step_cursor, &ty, &val, &vel);
        static const char *const DGL[4] = {"x", "o", "-", "*"};
        labels[0] = fr ? "PAS" : "STEP"; labels[1] = "NOTE"; labels[2] = "TYPE"; labels[3] = "VEL";
        r_int(vals[0], vals[0] + 11, (int32_t)g_ui.step_cursor + 1);
        if (ty != RED_NODE_NOTE) r_cpy(vals[1], vals[1] + 11, (ty == RED_NODE_HOLD) ? "_" : "~");
        else if ((st & 3u) == 3u) r_cpy(vals[1], vals[1] + 11, DGL[val & 3]);
        else r_int(vals[1], vals[1] + 11, val);
        r_cpy(vals[2], vals[2] + 11, (ty == RED_NODE_NOTE) ? "NOTE" : (ty == RED_NODE_HOLD) ? "HOLD" : "REST");
        r_int(vals[3], vals[3] + 11, vel);
        pct[0] = ((g_ui.step_cursor + 1) * 100) / red_stepedit_len();
        pct[1] = (ty == RED_NODE_NOTE) ? (((val + 7) * 100) / 21) : 0;
        pct[2] = (ty == RED_NODE_NOTE) ? 100 : (ty == RED_NODE_HOLD) ? 55 : 20;
        pct[3] = (vel * 100) / 127;
        break;
    }
    case RED_VIEW_DRAFT: {
        red_draft_info_t di; red_draft_get_info(&di);
        static const char *const G_STR[4] = {"4", "8", "12", "16"};
        static const char *const C_STR[6] = {"0.25", "0.5", "1", "2", "4", "8"};
        if (di.active == 2) accent = R_REC;
        labels[0] = fr ? "GRIL" : "GRID"; labels[1] = "CYC"; labels[2] = "MODE"; labels[3] = "LEG";
        r_cpy(vals[0], vals[0] + 11, G_STR[di.grid_idx % 4u]);
        r_cpy(vals[1], vals[1] + 11, C_STR[di.cycles_idx % 6u]);
        r_cpy(vals[2], vals[2] + 11, di.relative_mode ? "REL" : "ABS");
        char *p = r_int(vals[3], vals[3] + 11, di.legato_pct); r_cpy(p, vals[3] + 11, "%");
        pct[0] = (di.grid_idx + 1) * 25; pct[1] = ((di.cycles_idx + 1) * 100) / 6;
        pct[2] = di.relative_mode ? 100 : 30; pct[3] = di.legato_pct;
        break;
    }
    case RED_VIEW_ENV: {
        if (g_ui.env_page == 0u) {
            labels[0] = "VOIX"; labels[1] = "TONE"; labels[2] = "DECY"; labels[3] = "LVL";
            r_cpy(vals[0], vals[0] + 11, red_track_voice_name(st, red_track_get_voice(st)));
            char *p = r_int(vals[1], vals[1] + 11, red_track_get_tone(st)); r_cpy(p, vals[1] + 11, "%");
            p = r_int(vals[2], vals[2] + 11, red_track_get_decay(st)); r_cpy(p, vals[2] + 11, "%");
            p = r_int(vals[3], vals[3] + 11, red_track_get_level(st)); r_cpy(p, vals[3] + 11, "%");
            pct[0] = ((red_track_get_voice(st) + 1) * 100) / RED_NUM_VOICES;
            pct[1] = red_track_get_tone(st); pct[2] = red_track_get_decay(st); pct[3] = red_track_get_level(st);
        } else {
            accent = R_SWAP;
            labels[0] = "MOD"; labels[1] = "FOLD"; labels[2] = "PENV"; labels[3] = "NOIS";
            for (uint8_t k = 0; k < 4u; k++) {
                int8_t v = red_track_get_math_param(st, k);
                char *p = vals[k];
                if (k == 2u && v > 0) p = r_cpy(p, vals[k] + 11, "+");
                p = r_int(p, vals[k] + 11, v);
                if (k != 2u) r_cpy(p, vals[k] + 11, "%");
                pct[k] = (k == 2u) ? (v + 50) : v;
            }
        }
        break;
    }
    case RED_VIEW_FX: {
        red_fx_cfg_t fx; red_fx_get(&fx);
        if (g_ui.fx_page == 0u) {
            accent = R_ACCENT;
            labels[0] = "DLY"; labels[1] = "TIME"; labels[2] = "FILT"; labels[3] = "CRSH";
            char *p = r_int(vals[0], vals[0] + 11, fx.dly_mix); r_cpy(p, vals[0] + 11, "%");
            r_cpy(vals[1], vals[1] + 11, red_fx_div_name(fx.dly_div));
            p = vals[2]; if (fx.dj_filter > 0) p = r_cpy(p, vals[2] + 11, "+");
            r_int(p, vals[2] + 11, fx.dj_filter);
            p = r_int(vals[3], vals[3] + 11, fx.crush_drive); r_cpy(p, vals[3] + 11, "%");
            pct[0] = fx.dly_mix; pct[1] = ((fx.dly_div + 1) * 100) / 8;
            pct[2] = (fx.dj_filter + 100) / 2; pct[3] = fx.crush_drive;
        } else {
            accent = R_SWAP;
            labels[0] = "REV"; labels[1] = "SIZE"; labels[2] = "CHOR"; labels[3] = "PNCH";
            char *p = r_int(vals[0], vals[0] + 11, fx.rev_mix); r_cpy(p, vals[0] + 11, "%");
            p = r_int(vals[1], vals[1] + 11, fx.rev_size); r_cpy(p, vals[1] + 11, "%");
            p = r_int(vals[2], vals[2] + 11, fx.chorus); r_cpy(p, vals[2] + 11, "%");
            p = r_int(vals[3], vals[3] + 11, fx.punch); r_cpy(p, vals[3] + 11, "%");
            pct[0] = fx.rev_mix; pct[1] = fx.rev_size; pct[2] = fx.chorus; pct[3] = fx.punch;
        }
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
        pct[0] = ((lfo.rate_idx + 1) * 100) / 8; pct[1] = (lfo.wave + 1) * 25;
        pct[2] = lfo.depth; pct[3] = ((lfo.target + 1) * 100) / RED_LFO_TGT_COUNT;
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
        pct[1] = (a.density * 100) / 16;
        pct[2] = (a.range * 100) / 3;
        pct[3] = (a.seed * 100) / 63;
        break;
    }
    case RED_VIEW_GLO: {
        if (g_ui.glo_page == 0u) {
            accent = R_ACCENT;
            labels[0] = "BPM"; labels[1] = "ROOT"; labels[2] = fr ? "GAMM" : "SCL"; labels[3] = "PROG";
            r_int(vals[0], vals[0] + 11, (int32_t)red_engine_get_bpm());
            r_cpy(vals[1], vals[1] + 11, RED_NOTE_NAMES[red_engine_get_global_root() % 12u]);
            r_cpy(vals[2], vals[2] + 11, RED_SCALES[red_engine_get_global_scale() % RED_SCALE_COUNT].name);
            static const char *const PS[RED_PROG_COUNT] = {"OFF", "i-VI", "i-iv", "I-V", "ii-V", "Anda"};
            r_cpy(vals[3], vals[3] + 11, PS[red_engine_get_prog() % RED_PROG_COUNT]);
            pct[0] = (((int32_t)red_engine_get_bpm() - 40) * 100) / 200;
            pct[1] = (red_engine_get_global_root() * 100) / 11;
            pct[2] = (red_engine_get_global_scale() * 100) / (RED_SCALE_COUNT - 1);
            pct[3] = (red_engine_get_prog() * 100) / (RED_PROG_COUNT - 1);
        } else {
            accent = R_SWAP;
            labels[0] = "LANG"; labels[1] = "BPM"; labels[2] = "BANK"; labels[3] = "PANC";
            r_cpy(vals[0], vals[0] + 11, fr ? "FR" : "EN");
            r_int(vals[1], vals[1] + 11, (int32_t)red_engine_get_bpm());
            r_cpy(vals[2], vals[2] + 11, (st >= 4u) ? "T5-8" : "T1-4");
            r_cpy(vals[3], vals[3] + 11, "STOP");
            pct[0] = fr ? 100 : 35;
            pct[1] = (((int32_t)red_engine_get_bpm() - 40) * 100) / 200;
            pct[2] = (st >= 4u) ? 100 : 50;
            pct[3] = 25;
        }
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
