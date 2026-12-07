/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * C bridge for the pure C++11 4-track pattern & pipeline engine. */
#pragma once
#include "strudel_types.h"
#include "scales.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Lifecycle & global transport */
void     red_engine_init(void);
void     red_engine_set_bpm(float bpm);
float    red_engine_get_bpm(void);
void     red_engine_set_playing(int playing);
int      red_engine_is_playing(void);
float    red_engine_get_phase(void);
uint32_t red_engine_get_cycle(void);

/* FoxDot global scale, language (0=EN, 1=FR) & master drive (0..100) */
void     red_engine_set_global_scale(uint8_t root_pc, uint8_t scale_id);
uint8_t  red_engine_get_global_root(void);
uint8_t  red_engine_get_global_scale(void);
void     red_engine_set_lang(uint8_t lang);
uint8_t  red_engine_get_lang(void);
void     red_engine_set_drive(uint8_t drive);
uint8_t  red_engine_get_drive(void);

/* Track SRC parameters (K1:Cycles, K2:Transpose, K3:Tone, K4:Level) */
void     red_track_adjust_src_param(uint8_t trk, uint8_t k, int32_t delta);
int16_t  red_track_get_src_param(uint8_t trk, uint8_t k);
uint8_t  red_track_get_tone(uint8_t trk);
uint8_t  red_track_get_level(uint8_t trk);
void     red_track_format_src_param(uint8_t trk, uint8_t k, char *out, uint32_t cap);

/* Flash persistence (fits inside PLAT_STORE_MAX = 3840 B, OBJ_PROJ 0xFC000) */
uint32_t red_state_save(void *dst, uint32_t max_len);
int      red_state_load(const void *src, uint32_t len);
uint32_t red_state_hash(void);

/* Audio-ISR tick: advances phase, evaluates all 4 tracks & pipelines */
uint32_t red_engine_advance(uint32_t num_samples, float sample_rate,
                            red_note_event_t *out_events, uint32_t max_events);

/* Track state & mute/solo */
void     red_track_set_mute(uint8_t trk, int muted);
int      red_track_is_muted(uint8_t trk);
uint8_t  red_track_active_leaf(uint8_t trk);
int      red_track_has_pending(uint8_t trk);

/* Block access (slot = 0..2 for BLOC 1..3) */
uint8_t     red_block_get_type(uint8_t trk, uint8_t slot);
void        red_block_set_type(uint8_t trk, uint8_t slot, uint8_t type);
void        red_block_adjust_param(uint8_t trk, uint8_t slot, uint8_t k, int32_t delta);
int16_t     red_block_get_param(uint8_t trk, uint8_t slot, uint8_t k);
const char *red_block_type_name(uint8_t type);
const char *red_block_param_label(uint8_t trk, uint8_t slot, uint8_t k);
void        red_block_format_param(uint8_t trk, uint8_t slot, uint8_t k, char *out, uint32_t cap);

/* One-liner formatting: e.g. "0 2 [4 5] ~ | EUC 5/8 | EV4 REV"
 * Optionally outputs highlight byte span [hl_start, hl_end) for active playhead leaf. */
void red_track_format_line(uint8_t trk, char *out, uint32_t cap,
                           uint16_t *hl_start, uint16_t *hl_end);
void red_track_format_src(uint8_t trk, char *out, uint32_t cap,
                          uint16_t *hl_start, uint16_t *hl_end);

/* ---- Draft Editor ("Piano -> Code" for SRC) ---- */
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

void red_draft_begin(uint8_t trk, uint8_t mode); /* mode: 1=Step, 2=Live */
void red_draft_cancel(void);
void red_draft_commit(void); /* Sonic Pi hot-swap at next cycle boundary (or instant if stopped) */
void red_draft_adjust_knob(uint8_t k, int32_t delta); /* K1..K4 */
void red_draft_step_note(int8_t midi_note, uint8_t vel);
void red_draft_step_rest(void);
void red_draft_step_hold(void);
void red_draft_step_undo(void);
void red_draft_live_record(int8_t midi_note, uint8_t vel, float duration_cycles);
void red_draft_live_undo(void);
void red_draft_live_clear(void);
void red_draft_get_info(red_draft_info_t *out);
void red_draft_format_preview(char *out, uint32_t cap);
/* Visual MusicLab grid preview: fills out_types[0..grid_len-1] & out_vals[0..grid_len-1] */
uint32_t red_draft_get_grid(uint8_t *out_types, int8_t *out_vals, uint32_t max_slots);

#ifdef __cplusplus
}
#endif
