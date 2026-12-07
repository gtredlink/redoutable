/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Lightweight 4-track internal synth (pure float, zero heap, AC7911 SVF guardrails). */
#pragma once
#include <stdint.h>
#include "strudel_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void red_synth_init(void);
void red_synth_trigger(uint8_t track, int8_t pitch, uint8_t velocity, float gate_sec);
void red_synth_set_track_params(uint8_t track, uint8_t tone_0_100, uint8_t level_0_100);
void red_synth_set_drive(uint8_t drive_0_100);
void red_synth_panic(void);
void red_synth_render(int32_t *out_stereo_i24, uint32_t num_frames,
                      uint32_t master_q12, float sample_rate);

#ifdef __cplusplus
}
#endif
