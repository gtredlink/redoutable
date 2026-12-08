/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * 8-track 64-voice synth (32 Classic Voices + 32 Sculptable Mathematical Formulas)
 * + Stereo Cycle-Synced Ping-Pong Delay, Schroeder Lush Reverb, BBD Chorus, DJ Filter,
 * Crush/Drive, Analog Punch & 6-Target Cyclic LFO.
 * Pure single-precision float, zero heap, zero libm, AC7911 SVF/Ladder safe. */
#include "synth.h"
#include "fastmath.h"

#define PLUCK_VOICES 2u     /* 2 poly voices per pluck/pad track (4 total across T2+T6) */
#define DLY_LEN      32768u /* 0.743 s stereo delay in .pool (131 KB, power-of-2 bitmask) */
#define DLY_MASK     (DLY_LEN - 1u)
#define CHOR_LEN     2048u  /* 46 ms stereo BBD chorus in .pool (8 KB) */
#define CHOR_MASK    (CHOR_LEN - 1u)

/* Schroeder/Moorer stereo reverb prime lengths (total ~11.8K int16 = 23.6 KB in .pool) */
#define REV_C0 1117u
#define REV_C1 1361u
#define REV_C2 1493u
#define REV_C3 1609u
#define REV_A0 227u
#define REV_A1 349u

#ifdef OM_HOST
#define RED_POOL
#else
#define RED_POOL __attribute__((section(".pool")))
#endif

static int16_t g_dly_l[DLY_LEN]  RED_POOL;
static int16_t g_dly_r[DLY_LEN]  RED_POOL;
static int16_t g_chr_l[CHOR_LEN] RED_POOL;
static int16_t g_chr_r[CHOR_LEN] RED_POOL;

static int16_t g_rc0[REV_C0] RED_POOL;
static int16_t g_rc1[REV_C1] RED_POOL;
static int16_t g_rc2[REV_C2] RED_POOL;
static int16_t g_rc3[REV_C3] RED_POOL;
static int16_t g_ra0[REV_A0] RED_POOL;
static int16_t g_ra1[REV_A1] RED_POOL;

static uint32_t g_dly_w, g_chr_w;
static float    g_chr_ph;
static uint32_t g_rc_i0, g_rc_i1, g_rc_i2, g_rc_i3, g_ra_i0, g_ra_i1;
static float    g_rc_lp0, g_rc_lp1, g_rc_lp2, g_rc_lp3;
static uint32_t g_math_lfsr = 0x52454437u;

typedef struct {
    float ph1, ph2, ph_sub, inc, target_inc;
    float env, fenv, gate_rem, vel;
    float svf_lp, svf_bp;
    float lad[4];
    float wob_ph;
    uint32_t bt;
    int   active;
} bass_voice_t;

typedef struct {
    float ph1, ph2, ph3, inc;
    float env, att, gate_rem, vel, pan;
    uint32_t bt;
    int   active;
} pluck_voice_t;

typedef struct {
    float ph1, ph2, inc1, inc2;
    float env, att, fenv, gate_rem, vel;
    float svf_lp, svf_bp;
    uint32_t bt;
    int   active;
} lead_voice_t;

typedef struct {
    float k_ph, k_env, k_penv, k_vel;
    float s_ph, s_env, s_nenv, s_vel, s_hp;
    float h_ph, h_env, h_vel, h_hp;
    float p_ph, p_mph, p_env, p_vel;
    uint32_t lfsr, bt;
} drum_kit_t;

static bass_voice_t  g_bass[2];
static pluck_voice_t g_pluck[2][PLUCK_VOICES];
static uint8_t       g_pluck_rr[2];
static lead_voice_t  g_lead[2];
static drum_kit_t    g_drums[2];

static uint8_t g_trk_voice[RED_NUM_TRACKS] = {0, 0, 0, 0, 7, 7, 4, 6};
static float   g_trk_tone[RED_NUM_TRACKS]  = {0.60f, 0.60f, 0.60f, 0.60f, 0.50f, 0.55f, 0.60f, 0.65f};
static float   g_trk_decay[RED_NUM_TRACKS] = {0.55f, 0.55f, 0.55f, 0.50f, 0.75f, 0.85f, 0.75f, 0.50f};
static float   g_trk_level[RED_NUM_TRACKS] = {0.85f, 0.85f, 0.85f, 0.85f, 0.72f, 0.70f, 0.68f, 0.72f};

static float   g_trk_mod[RED_NUM_TRACKS]   = {0.40f, 0.40f, 0.40f, 0.40f, 0.40f, 0.40f, 0.40f, 0.40f};
static float   g_trk_fold[RED_NUM_TRACKS]  = {0.35f, 0.35f, 0.35f, 0.35f, 0.35f, 0.35f, 0.35f, 0.35f};
static float   g_trk_penv[RED_NUM_TRACKS]  = {0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f,  0.0f};
static float   g_trk_noise[RED_NUM_TRACKS] = {0.15f, 0.15f, 0.15f, 0.15f, 0.15f, 0.15f, 0.15f, 0.15f};

static red_fx_cfg_t g_fx = {0, 1, 0, 0, (1u << 1) | (1u << 2) | (1u << 5) | (1u << 6), 0, 55, 0, 15};
static uint32_t     g_dly_tap_l = 16537u;
static uint32_t     g_dly_tap_r = 11025u;
static float        g_bpm = 120.0f;

static uint8_t g_lfo_tgt = 0;
static float   g_lfo_val = 0.0f;

static float g_dj_lp_l, g_dj_bp_l, g_dj_lp_r, g_dj_bp_r;
static float g_punch_lp_l, g_punch_lp_r;
static float g_crush_l, g_crush_r;
static uint8_t g_crush_cnt;

static inline float midi_to_hz(int8_t midi)
{
    return 440.0f * fm_exp2f(((float)midi - 69.0f) * (1.0f / 12.0f));
}

static inline float fast_noise(uint32_t *lfsr)
{
    uint32_t x = *lfsr;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *lfsr = x;
    return (float)((int32_t)(x >> 8) - 8388608) * (1.0f / 8388608.0f);
}

/* Pure mathematical melodic synthesis formulas (m = 0..7 -> WaveF, Phase, Karpl, RingM, AddHv, SyncS, Formt, ByteB) */
static inline float eval_math_melodic(uint8_t m, float ph1, float ph2, float env,
                                      float tn, float mod, float fold, float nsub, uint32_t *bt)
{
    float s = 0.0f;
    float f = 0.25f + fold * 0.75f;
    if (m == 0u) {
        /* WaveF: Chebyshev West-Coast Wavefolder */
        float ratio = 1.0f + (float)((int)(mod * 5.0f));
        float drv = 1.0f + f * 4.5f * (0.4f + 0.6f * env);
        s = fm_sinf(ph1 * FM_TWO_PI * drv + fm_sinf(ph1 * FM_TWO_PI * ratio) * (1.8f * mod * env));
        s = fm_tanhf(s * (1.2f + fold * 1.6f));
    } else if (m == 1u) {
        /* Phase: Casio-style Phase Distortion */
        float d = fm_clampf(0.50f - (0.38f * f * (0.35f + 0.65f * env)), 0.06f, 0.50f);
        float dp = (ph1 < d) ? (0.5f * ph1 / d) : (0.5f + 0.5f * (ph1 - d) / (1.0f - d));
        s = fm_sinf(dp * FM_TWO_PI) + 0.35f * mod * fm_sinf(dp * 2.0f * FM_TWO_PI);
    } else if (m == 2u) {
        /* Karpl: Spectral Karplus-Strong harmonic decay + pluck burst */
        float e2 = env * env;
        float damp = 0.3f + 0.7f * tn;
        s = 0.52f * fm_sinf(ph1 * FM_TWO_PI)
          + 0.28f * e2 * damp * fm_sinf(ph1 * 2.0f * FM_TWO_PI)
          + 0.18f * e2 * e2 * damp * fm_sinf(ph1 * 3.0f * FM_TWO_PI)
          + 0.14f * e2 * e2 * f * fm_sinf(ph1 * (4.0f + mod * 2.0f) * FM_TWO_PI);
        if (env > 0.88f) s += fast_noise(&g_math_lfsr) * (env - 0.88f) * 3.5f;
    } else if (m == 3u) {
        /* RingM: Inharmonic Ring Modulation */
        float r = 1.0f + mod * 5.5f;
        float a = fm_sinf(ph1 * FM_TWO_PI);
        float b = fm_sinf(ph2 * FM_TWO_PI * r);
        s = a * (1.0f - f * 0.7f + f * 0.9f * b);
    } else if (m == 4u) {
        /* AddHv: Additive Harmonic Series Morph */
        float tilt = 0.25f + 0.75f * mod;
        s = 0.48f * fm_sinf(ph1 * FM_TWO_PI)
          + 0.28f * tilt * fm_sinf(ph1 * 2.0f * FM_TWO_PI)
          + 0.20f * f * fm_sinf(ph1 * 3.0f * FM_TWO_PI)
          + 0.15f * tilt * f * fm_sinf(ph1 * 4.0f * FM_TWO_PI)
          + 0.11f * f * tn * fm_sinf(ph1 * 5.0f * FM_TWO_PI);
    } else if (m == 5u) {
        /* SyncS: Hard Oscillator Sync */
        float mult = 1.0f + (0.6f + 5.5f * mod) * (0.3f + 0.7f * env);
        float sp = ph1 * mult;
        sp -= (float)(int)sp;
        s = (sp * 2.0f - 1.0f) * (0.55f + 0.35f * f) + 0.30f * fm_sinf(ph1 * FM_TWO_PI);
    } else if (m == 6u) {
        /* Formt: VOSIM Vocal Formant Windowed Sine Burst */
        float form = 2.0f + mod * 7.5f + f * 2.0f * env;
        float win = 1.0f - ph1;
        win = win * win;
        s = fm_sinf(ph1 * FM_TWO_PI * form) * win * 1.25f;
    } else {
        /* ByteB: Quantized Bytebeat Algorithmic Formula */
        uint32_t t = (*bt)++;
        uint32_t m1 = 1u + (uint32_t)(mod * 7.0f);
        uint32_t sh = 2u + (uint32_t)(fold * 4.0f);
        uint32_t tp = (uint32_t)(ph1 * 64.0f) + (t >> 7);
        uint32_t bb = ((tp * m1) ^ (tp >> sh)) & 255u;
        s = ((float)bb * (1.0f / 128.0f) - 1.0f) * 0.65f + 0.30f * fm_sinf(ph1 * FM_TWO_PI);
    }
    if (nsub > 0.02f) {
        float sub = fm_sinf(ph1 * 0.5f * FM_TWO_PI);
        float nz  = fast_noise(&g_math_lfsr) * (0.25f + 0.5f * env);
        s = s * (1.0f - nsub * 0.25f) + nsub * (0.38f * sub + 0.22f * nz);
    }
    return fm_clampf(s, -1.4f, 1.4f);
}

static void update_delay_taps(void)
{
    float sec_per_cycle = 240.0f / (g_bpm > 30.0f ? g_bpm : 120.0f);
    static const float DIVS[8] = {0.0625f, 0.083333f, 0.125f, 0.1875f, 0.25f, 0.333333f, 0.375f, 0.50f};
    float sec = sec_per_cycle * DIVS[g_fx.dly_div % 8u];
    uint32_t smp = (uint32_t)(sec * 44100.0f);
    if (smp < 512u) smp = 512u;
    if (smp > DLY_LEN - 256u) smp = DLY_LEN - 256u;
    g_dly_tap_l = smp;
    uint32_t smp_r = (smp * 3u) / 4u;
    if (smp_r < 256u) smp_r = 256u;
    g_dly_tap_r = smp_r;
}

void red_synth_init(void)
{
    for (uint32_t b = 0; b < 2u; b++) {
        g_bass[b].active = 0;
        g_bass[b].svf_lp = g_bass[b].svf_bp = 0.0f;
        g_bass[b].lad[0] = g_bass[b].lad[1] = g_bass[b].lad[2] = g_bass[b].lad[3] = 0.0f;
        g_bass[b].wob_ph = 0.0f; g_bass[b].bt = 0;
        for (uint32_t i = 0; i < PLUCK_VOICES; i++) {
            g_pluck[b][i].active = 0;
            g_pluck[b][i].pan = ((b + i) & 1u) ? 0.72f : 0.28f;
            g_pluck[b][i].bt = 0;
        }
        g_pluck_rr[b] = 0;
        g_lead[b].active = 0;
        g_lead[b].svf_lp = g_lead[b].svf_bp = 0.0f; g_lead[b].bt = 0;
        g_drums[b].k_env = g_drums[b].s_env = g_drums[b].s_nenv = g_drums[b].h_env = g_drums[b].p_env = 0.0f;
        g_drums[b].s_hp = g_drums[b].h_hp = 0.0f;
        g_drums[b].lfsr = 0x52454431u ^ (b * 0x13579BDFu);
        g_drums[b].bt = 0;
    }
    g_dj_lp_l = g_dj_bp_l = g_dj_lp_r = g_dj_bp_r = 0.0f;
    g_punch_lp_l = g_punch_lp_r = 0.0f;
    g_crush_l = g_crush_r = 0.0f; g_crush_cnt = 0;
    g_dly_w = 0; g_chr_w = 0; g_chr_ph = 0.0f;
    g_rc_i0 = g_rc_i1 = g_rc_i2 = g_rc_i3 = g_ra_i0 = g_ra_i1 = 0;
    g_rc_lp0 = g_rc_lp1 = g_rc_lp2 = g_rc_lp3 = 0.0f;
    for (uint32_t i = 0; i < DLY_LEN; i++)  { g_dly_l[i] = 0; g_dly_r[i] = 0; }
    for (uint32_t i = 0; i < CHOR_LEN; i++) { g_chr_l[i] = 0; g_chr_r[i] = 0; }
    for (uint32_t i = 0; i < REV_C0; i++) g_rc0[i] = 0;
    for (uint32_t i = 0; i < REV_C1; i++) g_rc1[i] = 0;
    for (uint32_t i = 0; i < REV_C2; i++) g_rc2[i] = 0;
    for (uint32_t i = 0; i < REV_C3; i++) g_rc3[i] = 0;
    for (uint32_t i = 0; i < REV_A0; i++) g_ra0[i] = 0;
    for (uint32_t i = 0; i < REV_A1; i++) g_ra1[i] = 0;
    update_delay_taps();
}

void red_synth_panic(void) { red_synth_init(); }

void red_synth_set_track(uint8_t track, uint8_t voice, uint8_t tone, uint8_t decay, uint8_t level)
{
    if (track >= RED_NUM_TRACKS) return;
    g_trk_voice[track] = voice % RED_NUM_VOICES;
    g_trk_tone[track]  = (float)(tone > 100u ? 100u : tone) * 0.01f;
    g_trk_decay[track] = (float)(decay > 100u ? 100u : decay) * 0.01f;
    g_trk_level[track] = (float)(level > 100u ? 100u : level) * 0.01f;
}

void red_synth_set_track_math(uint8_t track, uint8_t mod, uint8_t fold, int8_t penv, uint8_t noise)
{
    if (track >= RED_NUM_TRACKS) return;
    g_trk_mod[track]   = (float)(mod > 100u ? 100u : mod) * 0.01f;
    g_trk_fold[track]  = (float)(fold > 100u ? 100u : fold) * 0.01f;
    g_trk_penv[track]  = fm_clampf((float)penv * 0.02f, -1.0f, 1.0f);
    g_trk_noise[track] = (float)(noise > 100u ? 100u : noise) * 0.01f;
}

void red_synth_set_fx(const red_fx_cfg_t *fx, float bpm)
{
    if (fx) g_fx = *fx;
    if (bpm >= 40.0f && bpm <= 240.0f) g_bpm = bpm;
    update_delay_taps();
}

void red_synth_set_lfo(uint8_t target, float lfo_val)
{
    g_lfo_tgt = target;
    g_lfo_val = lfo_val;
}

void red_synth_trigger(uint8_t track, int8_t pitch, uint8_t velocity, float gate_sec)
{
    if (track >= RED_NUM_TRACKS) return;
    const float fs = 44100.0f;
    float vel = (float)(velocity ? velocity : 100u) * (1.0f / 127.0f);
    if (gate_sec < 0.04f) gate_sec = 0.04f;
    if (gate_sec > 2.0f)  gate_sec = 2.0f;

    uint8_t b = (track >= 4u) ? 1u : 0u;
    uint8_t r = track & 3u;

    if (r == 0u) {
        bass_voice_t *bv = &g_bass[b];
        float inc = midi_to_hz(pitch) / fs;
        bv->target_inc = inc;
        if (!bv->active || g_trk_voice[track] != 7u) bv->inc = inc;
        bv->env = 1.0f; bv->fenv = 1.0f; bv->gate_rem = gate_sec * fs; bv->vel = vel; bv->bt = 0; bv->active = 1;
    } else if (r == 1u) {
        pluck_voice_t *v = &g_pluck[b][g_pluck_rr[b] % PLUCK_VOICES];
        g_pluck_rr[b] = (uint8_t)((g_pluck_rr[b] + 1u) % PLUCK_VOICES);
        v->inc = midi_to_hz(pitch) / fs;
        v->ph1 = v->ph2 = v->ph3 = 0.0f;
        v->env = 1.0f;
        v->att = (g_trk_voice[track] == 7u) ? 0.0f : 1.0f;
        v->gate_rem = gate_sec * fs; v->vel = vel; v->bt = 0; v->active = 1;
    } else if (r == 2u) {
        lead_voice_t *lv = &g_lead[b];
        float hz = midi_to_hz(pitch);
        lv->inc1 = hz / fs; lv->inc2 = (hz * 1.007f) / fs;
        lv->env = 1.0f;
        lv->att = (g_trk_voice[track] == 3u || g_trk_voice[track] == 4u) ? 0.0f : 1.0f;
        lv->fenv = 1.0f; lv->gate_rem = gate_sec * fs; lv->vel = vel; lv->bt = 0; lv->active = 1;
    } else {
        drum_kit_t *dk = &g_drums[b];
        int d = (int)pitch % 4; if (d < 0) d += 4;
        if (d == 0)      { dk->k_ph = 0.0f; dk->k_env = 1.0f; dk->k_penv = 1.0f; dk->k_vel = vel; }
        else if (d == 1) { dk->s_ph = 0.0f; dk->s_env = 1.0f; dk->s_nenv = 1.0f; dk->s_vel = vel; }
        else if (d == 2) { dk->h_ph = 0.0f; dk->h_env = 1.0f; dk->h_vel = vel; }
        else             { dk->p_ph = 0.0f; dk->p_mph = 0.0f; dk->p_env = 1.0f; dk->p_vel = vel; }
    }
}

static inline float ladder_step(float in, float g, float res, float *s)
{
    if (g > 0.34f) g = 0.34f;
    if (g < 0.02f) g = 0.02f;
    if (res > 1.60f) res = 1.60f;
    float fb = in - res * s[3];
    if (fb > 2.0f) fb = 2.0f;
    if (fb < -2.0f) fb = -2.0f;
    s[0] += g * (fb   - s[0]);
    s[1] += g * (s[0] - s[1]);
    s[2] += g * (s[1] - s[2]);
    s[3] += g * (s[2] - s[3]);
    return s[3];
}

void red_synth_render(int32_t *out_stereo_i24, uint32_t num_frames,
                      uint32_t master_q12, float sample_rate)
{
    (void)sample_rate;
    const float master_gain = ((float)master_q12 * (1.0f / 4096.0f)) * 0.62f;
    const float scale24 = 8388607.0f;

    const float lfo_tone = (g_lfo_tgt == RED_LFO_TGT_TONE) ? (g_lfo_val * 0.35f) : 0.0f;
    const float lfo_filt = (g_lfo_tgt == RED_LFO_TGT_FILT) ? (g_lfo_val * 0.35f) : 0.0f;
    const float lfo_dly  = (g_lfo_tgt == RED_LFO_TGT_DLY)  ? (g_lfo_val * 0.30f) : 0.0f;
    const float lfo_pan  = (g_lfo_tgt == RED_LFO_TGT_PAN)  ? (g_lfo_val * 0.40f) : 0.0f;
    const float lfo_rev  = (g_lfo_tgt == RED_LFO_TGT_REV)  ? (g_lfo_val * 0.30f) : 0.0f;
    const float lfo_chr  = (g_lfo_tgt == RED_LFO_TGT_CHOR) ? (g_lfo_val * 0.35f) : 0.0f;

    const float dly_mix  = fm_clampf((float)g_fx.dly_mix * 0.01f + lfo_dly, 0.0f, 0.85f);
    const float dly_fb   = 0.32f + dly_mix * 0.36f;
    const float rev_mix  = fm_clampf((float)g_fx.rev_mix * 0.01f + lfo_rev, 0.0f, 0.85f);
    const float rev_fb   = fm_clampf(0.50f + (float)g_fx.rev_size * 0.0034f, 0.45f, 0.84f);
    const float chr_mix  = fm_clampf((float)g_fx.chorus * 0.01f + lfo_chr, 0.0f, 0.85f);
    const float punch    = (float)g_fx.punch * 0.01f;
    const uint8_t smask  = g_fx.send_mask;

    const float dj = fm_clampf((float)g_fx.dj_filter * 0.01f + lfo_filt, -1.0f, 1.0f);
    const float drive = 1.0f + (float)g_fx.crush_drive * 0.018f + punch * 0.45f;
    const uint8_t crush_decim = (g_fx.crush_drive > 55u) ? (uint8_t)(1u + (g_fx.crush_drive - 55u) / 8u) : 1u;
    const float wob_inc = (g_bpm / 30.0f) * (1.0f / 44100.0f);

    static const float K_BASE[8] = {48.0f, 38.0f, 52.0f, 55.0f, 56.0f, 46.0f, 68.0f, 54.0f};
    static const float K_SWP[8]  = {130.0f,100.0f,110.0f,180.0f, 95.0f, 80.0f, 90.0f,160.0f};
    static const float S_BODY[8] = {195.0f,175.0f,210.0f,240.0f,185.0f,165.0f,310.0f,220.0f};
    static const float P_FREQ[8] = {145.0f,285.0f,190.0f,230.0f,130.0f,175.0f,160.0f,260.0f};

    for (uint32_t n = 0; n < num_frames; n++) {
        float mixL = 0.0f, mixR = 0.0f;
        float sendL = 0.0f, sendR = 0.0f;

        for (uint32_t b = 0; b < 2u; b++) {
            /* ---- Bass / Sub (T1 / T5) ---- */
            uint8_t tb = (uint8_t)(b * 4u);
            bass_voice_t *bv = &g_bass[b];
            if (bv->active) {
                uint8_t vc = g_trk_voice[tb];
                float tn = fm_clampf(g_trk_tone[tb] + lfo_tone, 0.05f, 1.0f);
                float lv = g_trk_level[tb];
                float dec = 0.9965f + g_trk_decay[tb] * 0.0033f;
                float pmod = 1.0f + g_trk_penv[tb] * bv->fenv * bv->fenv;
                if (pmod < 0.25f) pmod = 0.25f;
                if (vc == 7u) bv->inc += (bv->target_inc - bv->inc) * 0.0025f;
                float inc = bv->inc * pmod;
                float raw = 0.0f, s = 0.0f;
                if (vc >= 8u) {
                    raw = eval_math_melodic((uint8_t)(vc - 8u), bv->ph1, bv->ph2, bv->fenv,
                                            tn, g_trk_mod[tb], g_trk_fold[tb], g_trk_noise[tb], &bv->bt);
                    bv->ph2 += inc * 1.003f; if (bv->ph2 >= 1.0f) bv->ph2 -= 1.0f;
                } else if (vc == 0u || vc == 3u || vc == 4u) {
                    float ratio = (vc == 4u) ? 3.0f : (vc == 3u) ? 2.0f : 1.0f;
                    float idx = (vc == 4u ? 2.8f : vc == 3u ? 2.2f : 1.4f) * (0.3f + tn) * bv->fenv;
                    raw = fm_sinf(bv->ph1 * FM_TWO_PI + fm_sinf(bv->ph2 * FM_TWO_PI) * idx);
                    bv->ph2 += inc * ratio; if (bv->ph2 >= 1.0f) bv->ph2 -= 1.0f;
                } else if (vc == 1u || vc == 6u) {
                    float saw1 = bv->ph1 * 2.0f - 1.0f, saw2 = bv->ph2 * 2.0f - 1.0f;
                    raw = (vc == 1u) ? saw1 : (0.55f * saw1 + 0.45f * saw2);
                    bv->ph2 += inc * 1.004f; if (bv->ph2 >= 1.0f) bv->ph2 -= 1.0f;
                } else if (vc == 2u) {
                    raw = 0.35f * ((bv->ph1 * 2.0f - 1.0f) + (bv->ph2 * 2.0f - 1.0f)) + 0.45f * fm_sinf(bv->ph_sub * FM_TWO_PI);
                    bv->ph2 += inc * 1.012f; if (bv->ph2 >= 1.0f) bv->ph2 -= 1.0f;
                } else if (vc == 5u) {
                    raw = 0.55f * (bv->ph1 * 2.0f - 1.0f) + 0.60f * fm_sinf(bv->ph_sub * FM_TWO_PI);
                    bv->wob_ph += wob_inc; if (bv->wob_ph >= 1.0f) bv->wob_ph -= 1.0f;
                } else {
                    raw = fm_sinf(bv->ph1 * FM_TWO_PI) + 0.18f * tn * fm_sinf(bv->ph1 * 2.0f * FM_TWO_PI);
                }
                bv->ph1 += inc; if (bv->ph1 >= 1.0f) bv->ph1 -= 1.0f;
                bv->ph_sub += inc * 0.5f; if (bv->ph_sub >= 1.0f) bv->ph_sub -= 1.0f;
                if (vc == 1u || vc == 5u || vc == 6u) {
                    float mg = (vc == 5u) ? (0.06f + 0.22f * (0.5f + 0.5f * fm_sinf(bv->wob_ph * FM_TWO_PI)))
                                          : (0.06f + (0.10f + 0.18f * tn) * bv->fenv);
                    float res = (vc == 1u) ? (0.85f + 0.70f * tn) : (vc == 5u ? 1.15f : 0.70f);
                    s = ladder_step(raw, mg, res, bv->lad) * bv->env * bv->vel * 0.48f * lv;
                } else {
                    float fc = 0.06f + (0.14f + 0.24f * tn) * bv->fenv;
                    float hp = raw - bv->svf_lp - 0.75f * bv->svf_bp;
                    bv->svf_bp += fc * hp; bv->svf_lp += fc * bv->svf_bp;
                    s = bv->svf_lp * bv->env * bv->vel * 0.44f * lv;
                }
                mixL += s; mixR += s;
                if ((smask >> tb) & 1u) { sendL += s; sendR += s; }
                bv->fenv *= (vc == 3u ? 0.9986f : 0.9993f);
                if (bv->gate_rem > 0.0f) { bv->gate_rem -= 1.0f; bv->env *= 0.99985f; } else { bv->env *= dec; }
                if (bv->env < 1e-4f) bv->active = 0;
            }

            /* ---- Pluck / Pad (T2 / T6) ---- */
            uint8_t tp = (uint8_t)(b * 4u + 1u);
            uint8_t vp = g_trk_voice[tp];
            float tnp = fm_clampf(g_trk_tone[tp] + lfo_tone, 0.05f, 1.0f);
            float lvp = g_trk_level[tp];
            float decp = 0.9972f + g_trk_decay[tp] * 0.00265f;
            for (uint32_t i = 0; i < PLUCK_VOICES; i++) {
                pluck_voice_t *v = &g_pluck[b][i];
                if (!v->active) continue;
                if (v->att < 1.0f) { v->att += 0.0006f; if (v->att > 1.0f) v->att = 1.0f; }
                float pmod = 1.0f + g_trk_penv[tp] * v->env * v->env * 0.5f;
                if (pmod < 0.25f) pmod = 0.25f;
                float inc = v->inc * pmod;
                float s = 0.0f;
                if (vp >= 8u) {
                    s = eval_math_melodic((uint8_t)(vp - 8u), v->ph1, v->ph2, v->env,
                                          tnp, g_trk_mod[tp], g_trk_fold[tp], g_trk_noise[tp], &v->bt);
                    v->ph2 += inc * 1.004f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                } else if (vp == 0u || vp == 1u || vp == 2u || vp == 4u) {
                    static const float RATS[5] = {3.5f, 1.0f, 2.0f, 1.0f, 4.0f};
                    float idx = (vp == 1u ? 0.7f : vp == 0u ? 1.8f : 1.3f) * (0.3f + tnp) * v->env;
                    s = fm_sinf(v->ph1 * FM_TWO_PI + fm_sinf(v->ph2 * FM_TWO_PI) * idx);
                    v->ph2 += inc * RATS[vp]; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                } else if (vp == 3u) {
                    s = ((v->ph1 * 2.0f - 1.0f) + (v->ph2 * 2.0f - 1.0f) + (v->ph3 * 2.0f - 1.0f)) * 0.34f * (0.4f + 0.6f * tnp);
                    v->ph2 += inc * 1.1892f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                    v->ph3 += inc * 1.4983f; if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                } else if (vp == 5u) {
                    s = 0.55f * fm_sinf(v->ph1 * FM_TWO_PI) + 0.30f * tnp * fm_sinf(v->ph1 * 2.0f * FM_TWO_PI)
                      + 0.20f * tnp * fm_sinf(v->ph1 * 3.0f * FM_TWO_PI);
                } else if (vp == 6u) {
                    float bw = fm_sinf(v->ph1 * FM_TWO_PI);
                    s = bw + fm_sinf(v->ph2 * FM_TWO_PI) * 0.55f * tnp * v->env * (bw > 0.0f ? 1.0f : -0.4f);
                    v->ph2 += inc * 5.01f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                } else {
                    s = 0.55f * (fm_sinf(v->ph1 * FM_TWO_PI) + fm_sinf(v->ph2 * FM_TWO_PI));
                    v->ph2 += inc * 1.005f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                }
                v->ph1 += inc; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                s *= v->env * v->att * v->vel * 0.26f * lvp;
                float pL = 1.0f - v->pan * 0.5f, pR = 0.5f + v->pan * 0.5f;
                mixL += s * pL; mixR += s * pR;
                if ((smask >> tp) & 1u) { sendL += s * pL; sendR += s * pR; }
                if (v->gate_rem > 0.0f) { v->gate_rem -= 1.0f; v->env *= 0.99975f; } else { v->env *= decp; }
                if (v->env < 1e-4f) v->active = 0;
            }

            /* ---- Lead / Syn (T3 / T7) ---- */
            uint8_t tl = (uint8_t)(b * 4u + 2u);
            lead_voice_t *lv_v = &g_lead[b];
            if (lv_v->active) {
                uint8_t vl = g_trk_voice[tl];
                float tnl = fm_clampf(g_trk_tone[tl] + lfo_tone, 0.05f, 1.0f);
                float lvl = g_trk_level[tl];
                float decl = 0.9968f + g_trk_decay[tl] * 0.0030f;
                float pmod = 1.0f + g_trk_penv[tl] * lv_v->fenv * lv_v->fenv;
                if (pmod < 0.25f) pmod = 0.25f;
                if (lv_v->att < 1.0f) { lv_v->att += 0.0009f; if (lv_v->att > 1.0f) lv_v->att = 1.0f; }
                float raw = 0.0f;
                if (vl >= 8u) {
                    raw = eval_math_melodic((uint8_t)(vl - 8u), lv_v->ph1, lv_v->ph2, lv_v->fenv,
                                            tnl, g_trk_mod[tl], g_trk_fold[tl], g_trk_noise[tl], &lv_v->bt);
                } else if (vl == 0u || vl == 3u || vl == 6u) {
                    raw = ((lv_v->ph1 * 2.0f - 1.0f) + (lv_v->ph2 * 2.0f - 1.0f)) * 0.5f;
                } else if (vl == 1u) {
                    raw = ((lv_v->ph1 < 0.5f) ? 0.7f : -0.7f) + ((lv_v->ph2 < 0.35f) ? 0.3f : -0.3f);
                } else if (vl == 2u) {
                    raw = (lv_v->ph1 < 0.25f) ? 0.85f : -0.28f;
                } else if (vl == 4u) {
                    raw = 0.6f * fm_sinf(lv_v->ph1 * FM_TWO_PI) + 0.4f * fm_sinf(lv_v->ph2 * 2.0f * FM_TWO_PI);
                } else if (vl == 5u) {
                    raw = 0.78f * fm_sinf(lv_v->ph1 * FM_TWO_PI) + 0.22f * tnl * fm_sinf(lv_v->ph1 * 2.0f * FM_TWO_PI);
                } else {
                    raw = fm_sinf(lv_v->ph1 * FM_TWO_PI + fm_sinf(lv_v->ph2 * 3.0f * FM_TWO_PI) * (2.6f * tnl * lv_v->fenv));
                }
                lv_v->ph1 += lv_v->inc1 * pmod; if (lv_v->ph1 >= 1.0f) lv_v->ph1 -= 1.0f;
                lv_v->ph2 += lv_v->inc2 * pmod; if (lv_v->ph2 >= 1.0f) lv_v->ph2 -= 1.0f;
                float fc = 0.08f + (0.14f + 0.22f * tnl) * lv_v->fenv;
                float hp = raw - lv_v->svf_lp - 0.72f * lv_v->svf_bp;
                lv_v->svf_bp += fc * hp; lv_v->svf_lp += fc * lv_v->svf_bp;
                float s = lv_v->svf_lp * lv_v->env * lv_v->att * lv_v->vel * 0.26f * lvl;
                float pL = b ? 1.0f : 0.85f, pR = b ? 0.85f : 1.0f;
                mixL += s * pL; mixR += s * pR;
                if ((smask >> tl) & 1u) { sendL += s * pL; sendR += s * pR; }
                lv_v->fenv *= (vl == 6u ? 0.9985f : 0.9993f);
                if (lv_v->gate_rem > 0.0f) { lv_v->gate_rem -= 1.0f; lv_v->env *= 0.9998f; } else { lv_v->env *= decl; }
                if (lv_v->env < 1e-4f) lv_v->active = 0;
            }

            /* ---- Drums / Perc (T4 / T8: 0..7 Classic Kits + 8..15 Math Perc Formulas!) ---- */
            uint8_t td = (uint8_t)(b * 4u + 3u);
            drum_kit_t *dk = &g_drums[b];
            if (dk->k_env > 1e-4f || dk->s_env > 1e-4f || dk->s_nenv > 1e-4f || dk->h_env > 1e-4f || dk->p_env > 1e-4f) {
                uint8_t vd = g_trk_voice[td];
                uint8_t vbase = vd & 7u;
                int is_math = (vd >= 8u);
                float tnd  = fm_clampf(g_trk_tone[td] + lfo_tone, 0.05f, 1.0f);
                float md   = g_trk_mod[td];
                float fd   = g_trk_fold[td];
                float psc  = 1.0f + g_trk_penv[td] * 0.45f;
                if (psc < 0.4f) psc = 0.4f;
                float decd = 0.9986f + g_trk_decay[td] * 0.0011f;
                float dm = 0.0f;

                if (dk->k_env > 1e-4f) {
                    float khz = ((is_math ? (42.0f + 22.0f * md) : K_BASE[vbase]) + 12.0f * tnd) * psc
                              + (is_math ? (140.0f + 120.0f * fd) : K_SWP[vbase]) * dk->k_penv * dk->k_penv;
                    dk->k_ph += khz * (1.0f / 44100.0f); if (dk->k_ph >= 1.0f) dk->k_ph -= 1.0f;
                    float ks = fm_sinf(dk->k_ph * FM_TWO_PI);
                    if (is_math) {
                        if (vbase == 3u || vbase == 4u) ks = fm_tanhf(ks * (1.5f + 2.8f * fd));
                        else if (vbase == 2u) {
                            uint32_t t = (dk->bt++) >> 2;
                            ks = 0.55f * ks + 0.35f * (((float)(((t * 3u) ^ (t >> 3)) & 255u) / 128.0f) - 1.0f);
                        } else if (vbase == 1u) {
                            ks = 0.65f * ks + 0.35f * fm_sinf(dk->k_ph * 1.58f * FM_TWO_PI);
                        }
                    } else if (vbase == 7u) {
                        ks = (dk->k_ph < 0.5f) ? 0.7f : -0.7f;
                    }
                    dm += ks * dk->k_env * dk->k_vel * 0.56f;
                    dk->k_env *= (vbase == 1u ? 0.99955f : decd); dk->k_penv *= 0.9965f;
                }
                if (dk->s_env > 1e-4f || dk->s_nenv > 1e-4f) {
                    float shz = (is_math ? (160.0f + 130.0f * md) : S_BODY[vbase]) * psc;
                    dk->s_ph += shz * (1.0f / 44100.0f); if (dk->s_ph >= 1.0f) dk->s_ph -= 1.0f;
                    float body = fm_sinf(dk->s_ph * FM_TWO_PI) * dk->s_env * (vbase == 6u ? 0.42f : 0.28f);
                    if (is_math && (vbase == 1u || vbase == 6u)) {
                        body += fm_sinf(dk->s_ph * 1.47f * FM_TWO_PI) * dk->s_env * 0.26f;
                    }
                    float nz = fast_noise(&dk->lfsr);
                    float hp = nz - dk->s_hp; dk->s_hp += (vbase == 5u ? 0.14f : 0.25f) * hp;
                    dm += (body + hp * dk->s_nenv * (0.20f + 0.26f * tnd + 0.15f * g_trk_noise[td])) * dk->s_vel;
                    dk->s_env *= 0.9986f; dk->s_nenv *= (vbase == 2u ? 0.99935f : 0.9990f);
                }
                if (dk->h_env > 1e-4f) {
                    float nz = fast_noise(&dk->lfsr);
                    float hp = nz - dk->h_hp; dk->h_hp += (vbase == 5u ? 0.35f : 0.55f) * hp;
                    if (is_math && vbase == 5u) {
                        /* Metal: 4-square inharmonic ring */
                        dk->h_ph += (320.0f + 220.0f * md) * (1.0f / 44100.0f);
                        if (dk->h_ph >= 1.0f) dk->h_ph -= 1.0f;
                        float sq = ((dk->h_ph < 0.5f) ? 0.5f : -0.5f) * (((dk->h_ph * 1.41f) - (int)(dk->h_ph * 1.41f) < 0.5f) ? 1.0f : -1.0f);
                        hp = 0.55f * hp + 0.45f * sq;
                    }
                    dm += hp * dk->h_env * dk->h_vel * 0.24f;
                    dk->h_env *= (vbase == 6u ? 0.9985f : 0.9978f);
                }
                if (dk->p_env > 1e-4f) {
                    float phz = (is_math ? (135.0f + 145.0f * md) : P_FREQ[vbase]) * psc + 45.0f * tnd;
                    float rat = is_math ? (1.25f + 1.05f * fd) : (vbase == 1u ? 1.50f : 1.38f);
                    float m = fm_sinf(dk->p_mph * FM_TWO_PI) * ((is_math ? (1.4f + 2.2f * fd) : (vbase == 1u ? 2.4f : 1.5f)) * dk->p_env);
                    float ps = fm_sinf(dk->p_ph * FM_TWO_PI + m);
                    if (is_math && vbase == 1u) ps = 0.55f * ps + 0.45f * fm_sinf(dk->p_ph * 2.31f * FM_TWO_PI);
                    dm += ps * dk->p_env * dk->p_vel * 0.30f;
                    dk->p_ph += phz * (1.0f / 44100.0f); if (dk->p_ph >= 1.0f) dk->p_ph -= 1.0f;
                    dk->p_mph += (phz * rat) * (1.0f / 44100.0f); if (dk->p_mph >= 1.0f) dk->p_mph -= 1.0f;
                    dk->p_env *= 0.9984f;
                }
                dm *= g_trk_level[td];
                mixL += dm; mixR += dm;
                if ((smask >> td) & 1u) { sendL += dm; sendR += dm; }
            }
        }

        /* ---- Stereo Ping-Pong Delay (in .pool) ---- */
        if (dly_mix > 0.005f) {
            uint32_t rL = (g_dly_w - g_dly_tap_l) & DLY_MASK;
            uint32_t rR = (g_dly_w - g_dly_tap_r) & DLY_MASK;
            float dl = (float)g_dly_l[rL] * (1.0f / 32767.0f);
            float dr = (float)g_dly_r[rR] * (1.0f / 32767.0f);
            float wl = fm_clampf(sendL + dr * dly_fb, -0.98f, 0.98f);
            float wr = fm_clampf(sendR + dl * dly_fb, -0.98f, 0.98f);
            g_dly_l[g_dly_w] = (int16_t)(wl * 32767.0f);
            g_dly_r[g_dly_w] = (int16_t)(wr * 32767.0f);
            g_dly_w = (g_dly_w + 1u) & DLY_MASK;
            mixL += dl * dly_mix; mixR += dr * dly_mix;
        }

        /* ---- Stereo Lush Schroeder Reverb (4 damped combs + 2 allpass in .pool) ---- */
        if (rev_mix > 0.005f) {
            float rin = (sendL + sendR) * 0.35f + (mixL + mixR) * 0.12f;
            float c0 = (float)g_rc0[g_rc_i0] * (1.0f / 32767.0f);
            float c1 = (float)g_rc1[g_rc_i1] * (1.0f / 32767.0f);
            float c2 = (float)g_rc2[g_rc_i2] * (1.0f / 32767.0f);
            float c3 = (float)g_rc3[g_rc_i3] * (1.0f / 32767.0f);
            g_rc_lp0 = c0 * 0.65f + g_rc_lp0 * 0.35f;
            g_rc_lp1 = c1 * 0.65f + g_rc_lp1 * 0.35f;
            g_rc_lp2 = c2 * 0.65f + g_rc_lp2 * 0.35f;
            g_rc_lp3 = c3 * 0.65f + g_rc_lp3 * 0.35f;
            g_rc0[g_rc_i0] = (int16_t)(fm_clampf(rin + g_rc_lp0 * rev_fb, -0.98f, 0.98f) * 32767.0f);
            g_rc1[g_rc_i1] = (int16_t)(fm_clampf(rin + g_rc_lp1 * rev_fb, -0.98f, 0.98f) * 32767.0f);
            g_rc2[g_rc_i2] = (int16_t)(fm_clampf(rin + g_rc_lp2 * rev_fb, -0.98f, 0.98f) * 32767.0f);
            g_rc3[g_rc_i3] = (int16_t)(fm_clampf(rin + g_rc_lp3 * rev_fb, -0.98f, 0.98f) * 32767.0f);
            if (++g_rc_i0 >= REV_C0) g_rc_i0 = 0;
            if (++g_rc_i1 >= REV_C1) g_rc_i1 = 0;
            if (++g_rc_i2 >= REV_C2) g_rc_i2 = 0;
            if (++g_rc_i3 >= REV_C3) g_rc_i3 = 0;

            float sumL = (c0 + c2) * 0.5f;
            float sumR = (c1 + c3) * 0.5f;
            float a0 = (float)g_ra0[g_ra_i0] * (1.0f / 32767.0f);
            float a1 = (float)g_ra1[g_ra_i1] * (1.0f / 32767.0f);
            g_ra0[g_ra_i0] = (int16_t)(fm_clampf(sumL + a0 * 0.5f, -0.98f, 0.98f) * 32767.0f);
            g_ra1[g_ra_i1] = (int16_t)(fm_clampf(sumR + a1 * 0.5f, -0.98f, 0.98f) * 32767.0f);
            if (++g_ra_i0 >= REV_A0) g_ra_i0 = 0;
            if (++g_ra_i1 >= REV_A1) g_ra_i1 = 0;
            mixL += (a0 - sumL * 0.5f) * rev_mix * 0.85f;
            mixR += (a1 - sumR * 0.5f) * rev_mix * 0.85f;
        }

        /* ---- Stereo BBD Chorus / Ensemble (in .pool) ---- */
        if (chr_mix > 0.005f) {
            g_chr_l[g_chr_w] = (int16_t)(fm_clampf(mixL, -0.98f, 0.98f) * 32767.0f);
            g_chr_r[g_chr_w] = (int16_t)(fm_clampf(mixR, -0.98f, 0.98f) * 32767.0f);
            g_chr_ph += (0.45f / 44100.0f);
            if (g_chr_ph >= 1.0f) g_chr_ph -= 1.0f;
            float tri = (g_chr_ph < 0.5f) ? (g_chr_ph * 2.0f) : (2.0f - g_chr_ph * 2.0f);
            uint32_t tapL = 320u + (uint32_t)(tri * 280.0f);
            uint32_t tapR = 320u + (uint32_t)((1.0f - tri) * 280.0f);
            float cl = (float)g_chr_l[(g_chr_w - tapL) & CHOR_MASK] * (1.0f / 32767.0f);
            float cr = (float)g_chr_r[(g_chr_w - tapR) & CHOR_MASK] * (1.0f / 32767.0f);
            g_chr_w = (g_chr_w + 1u) & CHOR_MASK;
            mixL = mixL * (1.0f - chr_mix * 0.35f) + cl * chr_mix * 0.60f;
            mixR = mixR * (1.0f - chr_mix * 0.35f) + cr * chr_mix * 0.60f;
        }

        /* ---- Master DJ Filter (SVF safe) ---- */
        if (dj < -0.02f || dj > 0.02f) {
            float fc = (dj < 0.0f) ? (0.45f * (1.0f + dj * 0.88f)) : (0.04f + dj * 0.36f);
            if (fc > 0.45f) fc = 0.45f;
            if (fc < 0.03f) fc = 0.03f;
            float hpL = mixL - g_dj_lp_l - 0.72f * g_dj_bp_l;
            g_dj_bp_l += fc * hpL; g_dj_lp_l += fc * g_dj_bp_l;
            float hpR = mixR - g_dj_lp_r - 0.72f * g_dj_bp_r;
            g_dj_bp_r += fc * hpR; g_dj_lp_r += fc * g_dj_bp_r;
            if (dj < 0.0f) { mixL = g_dj_lp_l; mixR = g_dj_lp_r; }
            else           { mixL = hpL;       mixR = hpR; }
        }

        /* ---- Master Analog Punch (gentle low-shelf warmth) ---- */
        if (punch > 0.05f) {
            g_punch_lp_l += 0.028f * (mixL - g_punch_lp_l);
            g_punch_lp_r += 0.028f * (mixR - g_punch_lp_r);
            mixL += g_punch_lp_l * punch * 0.42f;
            mixR += g_punch_lp_r * punch * 0.42f;
        }

        if (lfo_pan != 0.0f) { mixL *= (1.0f - lfo_pan); mixR *= (1.0f + lfo_pan); }
        if (crush_decim > 1u) {
            if (++g_crush_cnt >= crush_decim) { g_crush_cnt = 0; g_crush_l = mixL; g_crush_r = mixR; }
            mixL = g_crush_l; mixR = g_crush_r;
        }

        float oL = fm_tanhf(mixL * drive * master_gain);
        float oR = fm_tanhf(mixR * drive * master_gain);
        out_stereo_i24[2u * n]      = (int32_t)(oL * scale24);
        out_stereo_i24[2u * n + 1u] = (int32_t)(oR * scale24);
    }
}
