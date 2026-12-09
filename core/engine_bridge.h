/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * C bridge for the pure C++11 4-track live-coding engine (v0.1.0). */
#pragma once
#include "strudel_types.h"
#include "scales.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Lifecycle & Global Transport ---- */
void     red_engine_init(void);
void     red_engine_set_bpm(float bpm);
float    red_engine_get_bpm(void);
void     red_engine_set_playing(int playing);
int      red_engine_is_playing(void);
float    red_engine_get_phase(void);
uint32_t red_engine_get_cycle(void);

/* ---- Solo TEST / Function Audition (1-2 cycles, works even when stopped!) ---- */
void     red_engine_trigger_test(uint8_t trk, int use_arp_preview);
void     red_engine_stop_test(void);
int      red_engine_is_testing(void);
uint8_t  red_engine_test_cycles(void);

/* ---- FoxDot Global Scale, Chord Progression, Lang & Master Drive ---- */
void        red_engine_set_global_scale(uint8_t root_pc, uint8_t scale_id);
uint8_t     red_engine_get_global_root(void);
uint8_t     red_engine_get_global_scale(void);
void        red_engine_set_prog(uint8_t prog_id);
uint8_t     red_engine_get_prog(void);
const char *red_prog_name(uint8_t prog_id);
uint8_t     red_engine_get_prog_step(void);
void        red_engine_set_lang(uint8_t lang);
uint8_t     red_engine_get_lang(void);

/* ---- Audio-ISR Tick ---- */
uint32_t red_engine_advance(uint32_t num_samples, float sample_rate,
                            red_note_event_t *out_events, uint32_t max_events);

/* ---- Scenes (A..D) & Song Arranger (SEQ) ---- */
uint8_t  red_scene_get_active(void);
int8_t   red_scene_get_pending(void); /* -1 if none */
void     red_scene_select(uint8_t scene_idx); /* quantized at next cycle if playing */
void     red_scene_copy(uint8_t src_idx, uint8_t dst_idx);
int      red_song_is_enabled(void);
void     red_song_set_enabled(int enabled);
uint8_t  red_song_get_bars_idx(void); /* 0:1, 1:2, 2:4, 3:8 */
void     red_song_set_bars_idx(uint8_t idx);
uint8_t  red_song_get_pos(void);      /* current playing step 0..7 */
uint8_t  red_song_get_step(uint8_t pos); /* 0..3 = A..D, 4 = END */
void     red_song_set_step(uint8_t pos, uint8_t val);

/* ---- Track State, Synth Voice & SRC Params ---- */
void        red_track_set_mute(uint8_t trk, int muted);
int         red_track_is_muted(uint8_t trk);
int         red_track_is_empty(uint8_t trk);
int         red_track_ensure_seed(uint8_t trk); /* seeds musical starter motif if empty; returns 1 if seeded */
uint8_t     red_track_active_leaf(uint8_t trk);
int         red_track_has_pending(uint8_t trk);

void        red_track_adjust_src_param(uint8_t trk, uint8_t k, int32_t delta);
int16_t     red_track_get_src_param(uint8_t trk, uint8_t k);
void        red_track_format_src_param(uint8_t trk, uint8_t k, char *out, uint32_t cap);

#define RED_NUM_VOICES      16u  /* 8 Classic + 8 Mathematical Formula engines per family = 64 total! */
#define RED_NUM_PACK_CATS   13u  /* 0:INIT + 12 musical styles x 6 packs each! */
#define RED_NUM_PACKS       73u  /* 0:INIT (blank) + 72 complete 8-track genre packs */
#define RED_NUM_SNIP_CATS   12u  /* RHYTHM/TIME/HARMONY/JUX-OFF/GLITCH/EVOLVE/CHUNK/FILL/ECHO/ARP-MSK/MELODY/GROOVE */
#define RED_NUM_SNIPPETS    49u  /* 0:OFF + 48 live-coding Strudel/TidalCycles/Sonic Pi recipes */

/* ENV Page 1: K1:Voice(0..15), K2:Tone, K3:Decay, K4:Level
 * ENV Page 2 (Math Sculpt): K1:Mod/Ratio(0..100), K2:Fold/Shape(0..100), K3:PitchEnv(-50..+50), K4:Noise/Sub(0..100) */
void        red_synth_param_adjust(uint8_t trk, uint8_t k, int32_t delta);
void        red_math_param_adjust(uint8_t trk, uint8_t k, int32_t delta);
uint8_t     red_track_get_voice(uint8_t trk);
uint8_t     red_track_get_tone(uint8_t trk);
uint8_t     red_track_get_decay(uint8_t trk);
uint8_t     red_track_get_level(uint8_t trk);
int8_t      red_track_get_math_param(uint8_t trk, uint8_t k);
const char *red_track_voice_name(uint8_t trk, uint8_t voice_idx);
const char *red_track_voice_formula(uint8_t trk, uint8_t voice_idx);

/* ---- 24 Full-Track Genre Sound Packs across 6 Categories (+ 0:INIT) ---- */
void        red_pack_load(uint8_t pack_idx);
uint8_t     red_pack_get_active(void);
const char *red_pack_name(uint8_t pack_idx);
uint8_t     red_pack_cat(uint8_t pack_idx);
const char *red_pack_cat_name(uint8_t cat_idx);
uint8_t     red_pack_first_in_cat(uint8_t cat_idx);

/* ---- 24 Categorized Sonic Pi / Strudel Autocomplete Snippets (+ 0:OFF) ---- */
const char *red_snippet_code(uint8_t idx);
const char *red_snippet_desc(uint8_t idx, uint8_t lang);
uint8_t     red_snippet_cat(uint8_t idx);
const char *red_snippet_cat_name(uint8_t cat_idx);
uint8_t     red_snippet_first_in_cat(uint8_t cat_idx);
void        red_snippet_apply(uint8_t trk, uint8_t slot, uint8_t idx);

/* ---- FX (Page 1: Delay/DJ Filt/Crush | Page 2: Stereo Reverb/Chorus/Punch) ---- */
typedef struct {
    uint8_t dly_mix;       /* 0..100 */
    uint8_t dly_div;       /* 0:1/8, 1:3/16, 2:1/4, 3:1/3 */
    int8_t  dj_filter;     /* -100 (LP) .. 0 .. +100 (HP) */
    uint8_t crush_drive;   /* 0..100 */
    uint8_t send_mask;     /* bits 0..7 = tracks T1..T8 send to Delay/Rev */
    uint8_t rev_mix;       /* 0..100 Stereo Lush Reverb */
    uint8_t rev_size;      /* 0..100 Reverb Room Size / Decay */
    uint8_t chorus;        /* 0..100 Stereo BBD Chorus / Ensemble */
    uint8_t punch;         /* 0..100 Master Analog Warmth / Bass Punch */
} red_fx_cfg_t;

void        red_fx_adjust(uint8_t k, int32_t delta); /* k=0..3 Page 1, k=4..7 Page 2 */
void        red_fx_toggle_send(uint8_t trk);
void        red_fx_get(red_fx_cfg_t *out);
const char *red_fx_div_name(uint8_t div_idx);

/* ---- LFO (Cycle-Synced Cyclic Modulation) ---- */
typedef struct {
    uint8_t rate_idx;      /* 0:0.25x, 1:0.5x, 2:1x, 3:2x, 4:4x cycles */
    uint8_t wave;          /* red_lfo_wave_t */
    uint8_t depth;         /* 0..100 */
    uint8_t target;        /* red_lfo_target_t */
} red_lfo_cfg_t;

void        red_lfo_adjust(uint8_t k, int32_t delta);
void        red_lfo_get(red_lfo_cfg_t *out);
float       red_lfo_value(void); /* current [-1.0f, +1.0f] */
const char *red_lfo_rate_name(uint8_t rate_idx);
const char *red_lfo_wave_name(uint8_t wave);
const char *red_lfo_target_name(uint8_t target);

/* ---- Blocks (slot = 0..2 for B1..B3) ---- */
uint8_t     red_block_get_type(uint8_t trk, uint8_t slot);
uint8_t     red_track_active_block_count(uint8_t trk); /* index after last non-NONE block (0..RED_NUM_BLOCKS) */
void        red_block_set_type(uint8_t trk, uint8_t slot, uint8_t type);
void        red_block_adjust_param(uint8_t trk, uint8_t slot, uint8_t k, int32_t delta);
int16_t     red_block_get_param(uint8_t trk, uint8_t slot, uint8_t k);
const char *red_block_type_name(uint8_t type);
const char *red_block_param_label(uint8_t trk, uint8_t slot, uint8_t k);
void        red_block_format_param(uint8_t trk, uint8_t slot, uint8_t k, char *out, uint32_t cap);

/* ---- One-Liner & Global Strudel/Sonic Pi Code Formatters ---- */
void red_track_format_line(uint8_t trk, char *out, uint32_t cap,
                           uint16_t *hl_start, uint16_t *hl_end);
void red_track_format_code(uint8_t trk, char *out, uint32_t cap,
                           uint16_t *hl_start, uint16_t *hl_end);
void red_format_global_chain(char *out, uint32_t cap);

/* ---- Pattern Generator / Arpeggiator (ARP) ---- */
typedef struct {
    uint8_t track;
    uint8_t style;     /* red_arp_style_t */
    uint8_t density;   /* 1..8 */
    uint8_t range;     /* 1..2 octaves */
    uint8_t seed;      /* 0..31 */
} red_arp_cfg_t;

void        red_arp_open(uint8_t trk);
void        red_arp_adjust(uint8_t k, int32_t delta);
void        red_arp_commit(void);
void        red_arp_get(red_arp_cfg_t *out);
void        red_arp_format_preview(char *out, uint32_t cap);
const char *red_arp_style_name(uint8_t style);

/* ---- In-Place Step Note Editor (EDIT 2/3: edit existing preset notes step-by-step!) ---- */
void     red_stepedit_sync(uint8_t trk);
uint8_t  red_stepedit_len(void);
void     red_stepedit_get(uint8_t pos, uint8_t *out_type, int8_t *out_val, uint8_t *out_vel);
int8_t   red_stepedit_adjust(uint8_t trk, uint8_t pos, uint8_t k, int32_t delta); /* returns audition MIDI/drum or -1 */
int8_t   red_stepedit_set_note(uint8_t trk, uint8_t pos, int8_t deg_or_drum);

/* ---- Draft Editor ("Piano -> Code" for SRC, EDIT 3/3 & REC) ---- */
typedef struct {
    uint8_t  active;         /* 0=off, 1=Step-Capture, 2=Live-Capture */
    uint8_t  track;          /* 0..3 */
    uint8_t  grid_idx;       /* 0:4, 1:8, 2:12, 3:16 (K1) */
    uint8_t  cycles_idx;     /* 0:0.5, 1:1, 2:2, 3:4 (K2) */
    uint8_t  relative_mode;  /* 0:Abs MIDI, 1:Rel degree (K3) */
    uint8_t  legato_pct;     /* 0..100% (K4) */
    uint8_t  step_cursor;    /* Step-Capture cursor */
    uint8_t  raw_count;      /* Live-Capture event count */
} red_draft_info_t;

void     red_draft_begin(uint8_t trk, uint8_t mode);
void     red_draft_cancel(void);
void     red_draft_commit(void);
void     red_draft_adjust_knob(uint8_t k, int32_t delta);
void     red_draft_step_note(int8_t midi_note, uint8_t vel);
void     red_draft_step_rest(void);
void     red_draft_step_hold(void);
void     red_draft_step_undo(void);
void     red_draft_live_record(int8_t midi_note, uint8_t vel, float duration_cycles);
void     red_draft_live_undo(void);
void     red_draft_live_clear(void);
void     red_draft_get_info(red_draft_info_t *out);
void     red_draft_format_preview(char *out, uint32_t cap);
uint32_t red_draft_get_grid(uint8_t *out_types, int8_t *out_vals, uint32_t max_slots);

/* ---- Compact Variable-Length Flash Persistence (v5: 8 Scenes A..H split across OBJ_PROJ + OBJ_BANKB) ---- */
uint32_t red_state_save(void *dst, uint32_t max_len);
int      red_state_load(const void *src, uint32_t len);
uint32_t red_state_save_part(uint8_t part, void *dst, uint32_t max_len); /* part 0: Global+A..D, part 1: E..H */
int      red_state_load_part(uint8_t part, const void *src, uint32_t len);
int      red_state_check_part(uint8_t part, const void *src, uint32_t len); /* header only, no state change */
int      red_state_peek_part0(const void *src, uint32_t len, uint16_t *bpm, uint8_t *pack, uint8_t *scene);
uint32_t red_state_hash(void);

#ifdef __cplusplus
}
#endif
