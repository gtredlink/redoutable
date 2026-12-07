/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * 4-track internal synth: T1 Bass FM, T2 3-voice Pluck, T3 Lead, T4 Drums (x o - *).
 * Pure single-precision float, zero heap, zero libm. */
#include "synth.h"
#include "fastmath.h"

#define PLUCK_VOICES 3u

typedef struct {
    float ph_c, ph_m, inc_c;
    float env, fenv, gate_rem;
    float vel;
    float svf_lp, svf_bp;
    int   active;
} bass_voice_t;

typedef struct {
    float ph_c, ph_m, inc_c;
    float env, gate_rem;
    float vel, pan;
    int   active;
} pluck_voice_t;

typedef struct {
    float ph1, ph2, inc1, inc2;
    float env, fenv, gate_rem;
    float vel;
    float svf_lp, svf_bp;
    int   active;
} lead_voice_t;

typedef struct {
    /* Kick */
    float k_ph, k_env, k_penv, k_vel;
    /* Snare */
    float s_ph, s_env, s_nenv, s_vel, s_hp;
    /* Hat */
    float h_env, h_vel, h_hp;
    /* Perc */
    float p_ph, p_mph, p_env, p_vel;
    uint32_t lfsr;
} drum_kit_t;

static bass_voice_t  g_bass;
static pluck_voice_t g_pluck[PLUCK_VOICES];
static uint8_t       g_pluck_rr;
static lead_voice_t  g_lead;
static drum_kit_t    g_drums;
static float         g_trk_tone[RED_NUM_TRACKS]  = {0.60f, 0.60f, 0.60f, 0.60f};
static float         g_trk_level[RED_NUM_TRACKS] = {0.85f, 0.85f, 0.85f, 0.85f};
static float         g_master_drive              = 1.25f;

void red_synth_set_track_params(uint8_t track, uint8_t tone_0_100, uint8_t level_0_100)
{
    if (track >= RED_NUM_TRACKS) return;
    if (tone_0_100 > 100u) tone_0_100 = 100u;
    if (level_0_100 > 100u) level_0_100 = 100u;
    g_trk_tone[track]  = (float)tone_0_100 * 0.01f;
    g_trk_level[track] = (float)level_0_100 * 0.01f;
}

void red_synth_set_drive(uint8_t drive_0_100)
{
    if (drive_0_100 > 100u) drive_0_100 = 100u;
    g_master_drive = 1.0f + (float)drive_0_100 * 0.018f;
}

static inline float midi_to_hz(int8_t midi)
{
    return 440.0f * fm_exp2f(((float)midi - 69.0f) * (1.0f / 12.0f));
}

static inline float drum_noise(drum_kit_t *d)
{
    uint32_t x = d->lfsr;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    d->lfsr = x;
    return (float)((int32_t)(x >> 8) - 8388608) * (1.0f / 8388608.0f);
}

void red_synth_init(void)
{
    g_bass.active = 0;
    g_bass.svf_lp = g_bass.svf_bp = 0.0f;
    for (uint32_t i = 0; i < PLUCK_VOICES; i++) {
        g_pluck[i].active = 0;
        g_pluck[i].pan = (i == 0) ? 0.35f : (i == 1) ? 0.65f : 0.50f;
    }
    g_pluck_rr = 0;
    g_lead.active = 0;
    g_lead.svf_lp = g_lead.svf_bp = 0.0f;
    g_drums.k_env = g_drums.s_env = g_drums.s_nenv = g_drums.h_env = g_drums.p_env = 0.0f;
    g_drums.s_hp = g_drums.h_hp = 0.0f;
    g_drums.lfsr = 0x52454431u;
}

void red_synth_panic(void)
{
    red_synth_init();
}

void red_synth_trigger(uint8_t track, int8_t pitch, uint8_t velocity, float gate_sec)
{
    const float fs = 44100.0f;
    float vel = (float)(velocity ? velocity : 100u) * (1.0f / 127.0f);
    if (gate_sec < 0.04f) gate_sec = 0.04f;
    if (gate_sec > 2.0f)  gate_sec = 2.0f;

    if (track == 0u) {
        /* Bass FM 2-op */
        float hz = midi_to_hz(pitch);
        g_bass.inc_c    = hz / fs;
        g_bass.env      = 1.0f;
        g_bass.fenv     = 1.0f;
        g_bass.gate_rem = gate_sec * fs;
        g_bass.vel      = vel;
        g_bass.active   = 1;
    } else if (track == 1u) {
        /* 3-voice FM Pluck */
        pluck_voice_t *v = &g_pluck[g_pluck_rr % PLUCK_VOICES];
        g_pluck_rr = (uint8_t)((g_pluck_rr + 1u) % PLUCK_VOICES);
        float hz = midi_to_hz(pitch);
        v->inc_c    = hz / fs;
        v->ph_c     = 0.0f;
        v->ph_m     = 0.0f;
        v->env      = 1.0f;
        v->gate_rem = gate_sec * fs;
        v->vel      = vel;
        v->active   = 1;
    } else if (track == 2u) {
        /* Detuned Lead */
        float hz = midi_to_hz(pitch);
        g_lead.inc1     = hz / fs;
        g_lead.inc2     = (hz * 1.006f) / fs;
        g_lead.env      = 1.0f;
        g_lead.fenv     = 1.0f;
        g_lead.gate_rem = gate_sec * fs;
        g_lead.vel      = vel;
        g_lead.active   = 1;
    } else if (track == 3u) {
        /* Drums: 0=x Kick, 1=o Snare, 2=- Hat, 3=* Perc */
        int d = (int)pitch % 4;
        if (d < 0) d += 4;
        if (d == 0) {
            g_drums.k_ph   = 0.0f;
            g_drums.k_env  = 1.0f;
            g_drums.k_penv = 1.0f;
            g_drums.k_vel  = vel;
        } else if (d == 1) {
            g_drums.s_ph   = 0.0f;
            g_drums.s_env  = 1.0f;
            g_drums.s_nenv = 1.0f;
            g_drums.s_vel  = vel;
        } else if (d == 2) {
            g_drums.h_env  = 1.0f;
            g_drums.h_vel  = vel;
        } else {
            g_drums.p_ph   = 0.0f;
            g_drums.p_mph  = 0.0f;
            g_drums.p_env  = 1.0f;
            g_drums.p_vel  = vel;
        }
    }
}

void red_synth_render(int32_t *out_stereo_i24, uint32_t num_frames,
                      uint32_t master_q12, float sample_rate)
{
    (void)sample_rate;
    const float master_gain = ((float)master_q12 * (1.0f / 4096.0f)) * 0.65f * g_master_drive;
    const float scale24 = 8388607.0f;
    const float t0_tone = g_trk_tone[0], t0_lvl = g_trk_level[0];
    const float t1_tone = g_trk_tone[1], t1_lvl = g_trk_level[1];
    const float t2_tone = g_trk_tone[2], t2_lvl = g_trk_level[2];
    const float t3_tone = g_trk_tone[3], t3_lvl = g_trk_level[3];

    for (uint32_t n = 0; n < num_frames; n++) {
        float mixL = 0.0f, mixR = 0.0f;

        /* ---- T1: Bass FM 2-op + SVF (fc <= 0.44f, q >= 0.72f) ---- */
        if (g_bass.active) {
            float mod = fm_sinf(g_bass.ph_m * FM_TWO_PI) * ((0.8f + 2.0f * t0_tone) * g_bass.fenv);
            float raw = fm_sinf((g_bass.ph_c * FM_TWO_PI) + mod);
            g_bass.ph_c += g_bass.inc_c;
            if (g_bass.ph_c >= 1.0f) g_bass.ph_c -= 1.0f;
            g_bass.ph_m += g_bass.inc_c * 2.0f;
            if (g_bass.ph_m >= 1.0f) g_bass.ph_m -= 1.0f;

            float fc = 0.06f + (0.14f + 0.24f * t0_tone) * g_bass.fenv; /* <= 0.44f safe */
            float hp = raw - g_bass.svf_lp - 0.75f * g_bass.svf_bp;
            g_bass.svf_bp += fc * hp;
            g_bass.svf_lp += fc * g_bass.svf_bp;

            float s = g_bass.svf_lp * g_bass.env * g_bass.vel * 0.46f * t0_lvl;
            mixL += s;
            mixR += s;

            g_bass.fenv *= 0.9994f;
            if (g_bass.gate_rem > 0.0f) {
                g_bass.gate_rem -= 1.0f;
                g_bass.env *= 0.99985f;
            } else {
                g_bass.env *= 0.9985f;
            }
            if (g_bass.env < 1e-4f) g_bass.active = 0;
        }

        /* ---- T2: 3-Voice FM Pluck ---- */
        for (uint32_t i = 0; i < PLUCK_VOICES; i++) {
            pluck_voice_t *v = &g_pluck[i];
            if (!v->active) continue;
            float idx = (0.5f + 2.0f * t1_tone) * v->env * v->env;
            float mod = fm_sinf(v->ph_m * FM_TWO_PI) * idx;
            float s   = fm_sinf((v->ph_c * FM_TWO_PI) + mod) * v->env * v->vel * 0.28f * t1_lvl;
            v->ph_c += v->inc_c;
            if (v->ph_c >= 1.0f) v->ph_c -= 1.0f;
            v->ph_m += v->inc_c * 2.0f;
            if (v->ph_m >= 1.0f) v->ph_m -= 1.0f;

            mixL += s * (1.0f - v->pan * 0.5f);
            mixR += s * (0.5f + v->pan * 0.5f);

            if (v->gate_rem > 0.0f) {
                v->gate_rem -= 1.0f;
                v->env *= 0.9997f;
            } else {
                v->env *= 0.9991f;
            }
            if (v->env < 1e-4f) v->active = 0;
        }

        /* ---- T3: Detuned Lead + SVF ---- */
        if (g_lead.active) {
            float s1 = g_lead.ph1 * 2.0f - 1.0f;
            float s2 = (g_lead.ph2 < 0.5f) ? 0.8f : -0.8f;
            float raw = (s1 + s2) * 0.5f;
            g_lead.ph1 += g_lead.inc1;
            if (g_lead.ph1 >= 1.0f) g_lead.ph1 -= 1.0f;
            g_lead.ph2 += g_lead.inc2;
            if (g_lead.ph2 >= 1.0f) g_lead.ph2 -= 1.0f;

            float fc = 0.08f + (0.14f + 0.22f * t2_tone) * g_lead.fenv; /* <= 0.44f safe */
            float hp = raw - g_lead.svf_lp - 0.72f * g_lead.svf_bp;
            g_lead.svf_bp += fc * hp;
            g_lead.svf_lp += fc * g_lead.svf_bp;

            float s = g_lead.svf_lp * g_lead.env * g_lead.vel * 0.28f * t2_lvl;
            mixL += s * 0.85f;
            mixR += s * 1.0f;

            g_lead.fenv *= 0.9992f;
            if (g_lead.gate_rem > 0.0f) {
                g_lead.gate_rem -= 1.0f;
                g_lead.env *= 0.9998f;
            } else {
                g_lead.env *= 0.9985f;
            }
            if (g_lead.env < 1e-4f) g_lead.active = 0;
        }

        /* ---- T4: Synthesized Drums (x o - *) ---- */
        {
            float dm = 0.0f;
            if (g_drums.k_env > 1e-4f) {
                float khz = (44.0f + 16.0f * t3_tone) + 125.0f * g_drums.k_penv * g_drums.k_penv;
                g_drums.k_ph += khz * (1.0f / 44100.0f);
                if (g_drums.k_ph >= 1.0f) g_drums.k_ph -= 1.0f;
                dm += fm_sinf(g_drums.k_ph * FM_TWO_PI) * g_drums.k_env * g_drums.k_vel * 0.58f;
                g_drums.k_env  *= 0.99935f;
                g_drums.k_penv *= 0.9965f;
            }
            if (g_drums.s_env > 1e-4f || g_drums.s_nenv > 1e-4f) {
                g_drums.s_ph += 190.0f * (1.0f / 44100.0f);
                if (g_drums.s_ph >= 1.0f) g_drums.s_ph -= 1.0f;
                float body = fm_sinf(g_drums.s_ph * FM_TWO_PI) * g_drums.s_env * 0.28f;
                float nz = drum_noise(&g_drums);
                float hp = nz - g_drums.s_hp;
                g_drums.s_hp += 0.25f * hp;
                dm += (body + hp * g_drums.s_nenv * (0.20f + 0.26f * t3_tone)) * g_drums.s_vel;
                g_drums.s_env  *= 0.9986f;
                g_drums.s_nenv *= 0.9991f;
            }
            if (g_drums.h_env > 1e-4f) {
                float nz = drum_noise(&g_drums);
                float hp = nz - g_drums.h_hp;
                g_drums.h_hp += 0.55f * hp;
                dm += hp * g_drums.h_env * g_drums.h_vel * 0.26f;
                g_drums.h_env *= 0.9978f;
            }
            if (g_drums.p_env > 1e-4f) {
                /* Safe drum perc register (170..260 Hz, never high-pitched beep) */
                float phz = 170.0f + 90.0f * t3_tone;
                float m = fm_sinf(g_drums.p_mph * FM_TWO_PI) * (1.8f * g_drums.p_env);
                dm += fm_sinf(g_drums.p_ph * FM_TWO_PI + m) * g_drums.p_env * g_drums.p_vel * 0.30f;
                g_drums.p_ph  += phz * (1.0f / 44100.0f);
                g_drums.p_mph += (phz * 1.48f) * (1.0f / 44100.0f);
                if (g_drums.p_ph >= 1.0f) g_drums.p_ph -= 1.0f;
                if (g_drums.p_mph >= 1.0f) g_drums.p_mph -= 1.0f;
                g_drums.p_env *= 0.9984f;
            }
            dm *= t3_lvl;
            mixL += dm;
            mixR += dm;
        }

        /* Master soft clip (fm_tanhf) + 24-bit output */
        float oL = fm_tanhf(mixL * master_gain);
        float oR = fm_tanhf(mixR * master_gain);
        out_stereo_i24[2u * n]      = (int32_t)(oL * scale24);
        out_stereo_i24[2u * n + 1u] = (int32_t)(oR * scale24);
    }
}
