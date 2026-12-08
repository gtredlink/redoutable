/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * 32-voice 4-track synth (8 per track) + Stereo Cycle-Synced Delay + DJ Filter + LFO. */
#pragma once
#include <stdint.h>
#include "strudel_types.h"
#include "engine_bridge.h"

#ifdef __cplusplus
extern "C" {
#endif

void red_synth_init(void);
void red_synth_trigger(uint8_t track, int8_t pitch, uint8_t velocity, float gate_sec);
void red_synth_set_track(uint8_t track, uint8_t voice, uint8_t tone, uint8_t decay, uint8_t level);
void red_synth_set_track_math(uint8_t track, uint8_t mod, uint8_t fold, int8_t penv, uint8_t noise);
void red_synth_set_fx(const red_fx_cfg_t *fx, float bpm);
void red_synth_set_lfo(uint8_t target, float lfo_val);
void red_synth_panic(void);
void red_synth_render(int32_t *out_stereo_i24, uint32_t num_frames,
                      uint32_t master_q12, float sample_rate);

#ifdef __cplusplus
}
#endif
