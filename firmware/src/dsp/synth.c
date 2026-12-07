/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * 8-track 32-voice synth (T1/T5 Bass, T2/T6 Pluck/Pad, T3/T7 Lead, T4/T8 Drums)
 * + Stereo Cycle-Synced Ping-Pong Delay in .pool + Master DJ Filter + Crush + LFO.
 * Pure single-precision float, zero heap, zero libm, AC7911 SVF/Ladder safe. */
#include "synth.h"
#include "fastmath.h"

#define PLUCK_VOICES 2u     /* 2 poly voices per pluck/pad track (4 total across T2+T6) */
#define DLY_LEN      32768u /* 0.743 s stereo in .pool (131 KB, power-of-2 bitmask) */
#define DLY_MASK     (DLY_LEN - 1u)

#ifdef OM_HOST
static int16_t g_dly_l[DLY_LEN];
static int16_t g_dly_r[DLY_LEN];
#else
static int16_t g_dly_l[DLY_LEN] __attribute__((section(".pool")));
static int16_t g_dly_r[DLY_LEN] __attribute__((section(".pool")));
#endif
static uint32_t g_dly_w;

typedef struct {
    float ph1, ph2, ph_sub, inc, target_inc;
    float env, fenv, gate_rem, vel;
    float svf_lp, svf_bp;
    float lad[4];
    float wob_ph;
    int   active;
} bass_voice_t;

typedef struct {
    float ph1, ph2, ph3, inc;
    float env, att, gate_rem, vel, pan;
    int   active;
} pluck_voice_t;

typedef struct {
    float ph1, ph2, inc1, inc2;
    float env, att, fenv, gate_rem, vel;
    float svf_lp, svf_bp;
    int   active;
} lead_voice_t;

typedef struct {
    float k_ph, k_env, k_penv, k_vel;
    float s_ph, s_env, s_nenv, s_vel, s_hp;
    float h_ph, h_env, h_vel, h_hp;
    float p_ph, p_mph, p_env, p_vel;
    uint32_t lfsr;
} drum_kit_t;

static bass_voice_t  g_bass[2];                /* [0]=T1 BAS, [1]=T5 SUB */
static pluck_voice_t g_pluck[2][PLUCK_VOICES]; /* [0]=T2 PLK, [1]=T6 PAD */
static uint8_t       g_pluck_rr[2];
static lead_voice_t  g_lead[2];                /* [0]=T3 LED, [1]=T7 SYN */
static drum_kit_t    g_drums[2];               /* [0]=T4 DRM, [1]=T8 PRC */

static uint8_t g_trk_voice[RED_NUM_TRACKS] = {2, 0, 0, 0, 7, 7, 4, 6};
static float   g_trk_tone[RED_NUM_TRACKS]  = {0.60f, 0.60f, 0.60f, 0.60f, 0.50f, 0.55f, 0.60f, 0.65f};
static float   g_trk_decay[RED_NUM_TRACKS] = {0.55f, 0.55f, 0.55f, 0.50f, 0.75f, 0.85f, 0.75f, 0.50f};
static float   g_trk_level[RED_NUM_TRACKS] = {0.85f, 0.85f, 0.85f, 0.85f, 0.72f, 0.70f, 0.68f, 0.72f};

static red_fx_cfg_t g_fx = {28, 1, 0, 15, (1u << 1) | (1u << 2) | (1u << 5) | (1u << 6)};
static uint32_t     g_dly_tap_l = 16537u;
static uint32_t     g_dly_tap_r = 11025u;
static float        g_bpm = 120.0f;

static uint8_t g_lfo_tgt = 0;
static float   g_lfo_val = 0.0f;

static float g_dj_lp_l, g_dj_bp_l, g_dj_lp_r, g_dj_bp_r;
static float g_crush_l, g_crush_r;
static uint8_t g_crush_cnt;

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

static void update_delay_taps(void)
{
    float sec_per_cycle = 240.0f / (g_bpm > 30.0f ? g_bpm : 120.0f);
    static const float DIVS[4] = {0.125f, 0.1875f, 0.25f, 0.333333f};
    float sec = sec_per_cycle * DIVS[g_fx.dly_div % 4u];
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
        g_bass[b].wob_ph = 0.0f;
        for (uint32_t i = 0; i < PLUCK_VOICES; i++) {
            g_pluck[b][i].active = 0;
            g_pluck[b][i].pan = ((b + i) & 1u) ? 0.72f : 0.28f;
        }
        g_pluck_rr[b] = 0;
        g_lead[b].active = 0;
        g_lead[b].svf_lp = g_lead[b].svf_bp = 0.0f;
        g_drums[b].k_env = g_drums[b].s_env = g_drums[b].s_nenv = g_drums[b].h_env = g_drums[b].p_env = 0.0f;
        g_drums[b].s_hp = g_drums[b].h_hp = 0.0f;
        g_drums[b].lfsr = 0x52454431u ^ (b * 0x13579BDFu);
    }
    g_dj_lp_l = g_dj_bp_l = g_dj_lp_r = g_dj_bp_r = 0.0f;
    g_crush_l = g_crush_r = 0.0f;
    g_crush_cnt = 0;
    g_dly_w = 0;
    for (uint32_t i = 0; i < DLY_LEN; i++) { g_dly_l[i] = 0; g_dly_r[i] = 0; }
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
        bv->env = 1.0f; bv->fenv = 1.0f; bv->gate_rem = gate_sec * fs; bv->vel = vel; bv->active = 1;
    } else if (r == 1u) {
        pluck_voice_t *v = &g_pluck[b][g_pluck_rr[b] % PLUCK_VOICES];
        g_pluck_rr[b] = (uint8_t)((g_pluck_rr[b] + 1u) % PLUCK_VOICES);
        v->inc = midi_to_hz(pitch) / fs;
        v->ph1 = v->ph2 = v->ph3 = 0.0f;
        v->env = 1.0f;
        v->att = (g_trk_voice[track] == 7u) ? 0.0f : 1.0f;
        v->gate_rem = gate_sec * fs; v->vel = vel; v->active = 1;
    } else if (r == 2u) {
        lead_voice_t *lv = &g_lead[b];
        float hz = midi_to_hz(pitch);
        lv->inc1 = hz / fs; lv->inc2 = (hz * 1.007f) / fs;
        lv->env = 1.0f;
        lv->att = (g_trk_voice[track] == 3u || g_trk_voice[track] == 4u) ? 0.0f : 1.0f;
        lv->fenv = 1.0f; lv->gate_rem = gate_sec * fs; lv->vel = vel; lv->active = 1;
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

    const float dly_mix = fm_clampf((float)g_fx.dly_mix * 0.01f + lfo_dly, 0.0f, 0.85f);
    const float dly_fb  = 0.32f + dly_mix * 0.36f;
    const uint8_t smask = g_fx.send_mask;

    const float dj = fm_clampf((float)g_fx.dj_filter * 0.01f + lfo_filt, -1.0f, 1.0f);
    const float drive = 1.0f + (float)g_fx.crush_drive * 0.018f;
    const uint8_t crush_decim = (g_fx.crush_drive > 55u) ? (uint8_t)(1u + (g_fx.crush_drive - 55u) / 8u) : 1u;
    const float wob_inc = (g_bpm / 30.0f) * (1.0f / 44100.0f);

    static const float K_BASE[8] = {48.0f, 38.0f, 52.0f, 55.0f, 56.0f, 46.0f, 68.0f, 54.0f};
    static const float K_SWP[8]  = {130.0f,100.0f,110.0f,180.0f, 95.0f, 80.0f, 90.0f,160.0f};
    static const float S_BODY[8] = {195.0f,175.0f,210.0f,240.0f,185.0f,165.0f,310.0f,220.0f};
    static const float P_FREQ[8] = {145.0f,285.0f,190.0f,230.0f,130.0f,175.0f,160.0f,260.0f};

    for (uint32_t n = 0; n < num_frames; n++) {
        float mixL = 0.0f, mixR = 0.0f;
        float sendL = 0.0f, sendR = 0.0f;

        /* Render both Bank 1 (T1..T4) and Bank 2 (T5..T8) — only active voices run! */
        for (uint32_t b = 0; b < 2u; b++) {
            /* ---- Bass (T1 / T5) ---- */
            uint8_t tb = (uint8_t)(b * 4u);
            bass_voice_t *bv = &g_bass[b];
            if (bv->active) {
                uint8_t vc = g_trk_voice[tb];
                float tn = fm_clampf(g_trk_tone[tb] + lfo_tone, 0.05f, 1.0f);
                float lv = g_trk_level[tb];
                float dec = 0.9965f + g_trk_decay[tb] * 0.0033f;
                if (vc == 7u) bv->inc += (bv->target_inc - bv->inc) * 0.0025f;
                float raw = 0.0f, s = 0.0f;
                if (vc == 0u || vc == 3u || vc == 4u) {
                    float ratio = (vc == 4u) ? 3.0f : (vc == 3u) ? 2.0f : 1.0f;
                    float idx = (vc == 4u ? 2.8f : vc == 3u ? 2.2f : 1.4f) * (0.3f + tn) * bv->fenv;
                    raw = fm_sinf(bv->ph1 * FM_TWO_PI + fm_sinf(bv->ph2 * FM_TWO_PI) * idx);
                    bv->ph2 += bv->inc * ratio; if (bv->ph2 >= 1.0f) bv->ph2 -= 1.0f;
                } else if (vc == 1u || vc == 6u) {
                    float saw1 = bv->ph1 * 2.0f - 1.0f, saw2 = bv->ph2 * 2.0f - 1.0f;
                    raw = (vc == 1u) ? saw1 : (0.55f * saw1 + 0.45f * saw2);
                    bv->ph2 += bv->inc * 1.004f; if (bv->ph2 >= 1.0f) bv->ph2 -= 1.0f;
                } else if (vc == 2u) {
                    raw = 0.35f * ((bv->ph1 * 2.0f - 1.0f) + (bv->ph2 * 2.0f - 1.0f)) + 0.45f * fm_sinf(bv->ph_sub * FM_TWO_PI);
                    bv->ph2 += bv->inc * 1.012f; if (bv->ph2 >= 1.0f) bv->ph2 -= 1.0f;
                } else if (vc == 5u) {
                    raw = 0.55f * (bv->ph1 * 2.0f - 1.0f) + 0.60f * fm_sinf(bv->ph_sub * FM_TWO_PI);
                    bv->wob_ph += wob_inc; if (bv->wob_ph >= 1.0f) bv->wob_ph -= 1.0f;
                } else {
                    raw = fm_sinf(bv->ph1 * FM_TWO_PI) + 0.18f * tn * fm_sinf(bv->ph1 * 2.0f * FM_TWO_PI);
                }
                bv->ph1 += bv->inc; if (bv->ph1 >= 1.0f) bv->ph1 -= 1.0f;
                bv->ph_sub += bv->inc * 0.5f; if (bv->ph_sub >= 1.0f) bv->ph_sub -= 1.0f;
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
                float s = 0.0f;
                if (vp == 0u || vp == 1u || vp == 2u || vp == 4u) {
                    static const float RATS[5] = {3.5f, 1.0f, 2.0f, 1.0f, 4.0f};
                    float idx = (vp == 1u ? 0.7f : vp == 0u ? 1.8f : 1.3f) * (0.3f + tnp) * v->env;
                    s = fm_sinf(v->ph1 * FM_TWO_PI + fm_sinf(v->ph2 * FM_TWO_PI) * idx);
                    v->ph2 += v->inc * RATS[vp]; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                } else if (vp == 3u) {
                    s = ((v->ph1 * 2.0f - 1.0f) + (v->ph2 * 2.0f - 1.0f) + (v->ph3 * 2.0f - 1.0f)) * 0.34f * (0.4f + 0.6f * tnp);
                    v->ph2 += v->inc * 1.1892f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                    v->ph3 += v->inc * 1.4983f; if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                } else if (vp == 5u) {
                    s = 0.55f * fm_sinf(v->ph1 * FM_TWO_PI) + 0.30f * tnp * fm_sinf(v->ph1 * 2.0f * FM_TWO_PI)
                      + 0.20f * tnp * fm_sinf(v->ph1 * 3.0f * FM_TWO_PI);
                } else if (vp == 6u) {
                    float bw = fm_sinf(v->ph1 * FM_TWO_PI);
                    s = bw + fm_sinf(v->ph2 * FM_TWO_PI) * 0.55f * tnp * v->env * (bw > 0.0f ? 1.0f : -0.4f);
                    v->ph2 += v->inc * 5.01f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                } else {
                    s = 0.55f * (fm_sinf(v->ph1 * FM_TWO_PI) + fm_sinf(v->ph2 * FM_TWO_PI));
                    v->ph2 += v->inc * 1.005f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                }
                v->ph1 += v->inc; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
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
                if (lv_v->att < 1.0f) { lv_v->att += 0.0009f; if (lv_v->att > 1.0f) lv_v->att = 1.0f; }
                float raw = 0.0f;
                if (vl == 0u || vl == 3u || vl == 6u) raw = ((lv_v->ph1 * 2.0f - 1.0f) + (lv_v->ph2 * 2.0f - 1.0f)) * 0.5f;
                else if (vl == 1u) raw = ((lv_v->ph1 < 0.5f) ? 0.7f : -0.7f) + ((lv_v->ph2 < 0.35f) ? 0.3f : -0.3f);
                else if (vl == 2u) raw = (lv_v->ph1 < 0.25f) ? 0.85f : -0.28f;
                else if (vl == 4u) raw = 0.6f * fm_sinf(lv_v->ph1 * FM_TWO_PI) + 0.4f * fm_sinf(lv_v->ph2 * 2.0f * FM_TWO_PI);
                else if (vl == 5u) raw = 0.78f * fm_sinf(lv_v->ph1 * FM_TWO_PI) + 0.22f * tnl * fm_sinf(lv_v->ph1 * 2.0f * FM_TWO_PI);
                else raw = fm_sinf(lv_v->ph1 * FM_TWO_PI + fm_sinf(lv_v->ph2 * 3.0f * FM_TWO_PI) * (2.6f * tnl * lv_v->fenv));
                lv_v->ph1 += lv_v->inc1; if (lv_v->ph1 >= 1.0f) lv_v->ph1 -= 1.0f;
                lv_v->ph2 += lv_v->inc2; if (lv_v->ph2 >= 1.0f) lv_v->ph2 -= 1.0f;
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

            /* ---- Drums / Perc (T4 / T8) ---- */
            uint8_t td = (uint8_t)(b * 4u + 3u);
            drum_kit_t *dk = &g_drums[b];
            if (dk->k_env > 1e-4f || dk->s_env > 1e-4f || dk->s_nenv > 1e-4f || dk->h_env > 1e-4f || dk->p_env > 1e-4f) {
                uint8_t vd = g_trk_voice[td];
                float tnd = fm_clampf(g_trk_tone[td] + lfo_tone, 0.05f, 1.0f);
                float decd = 0.9986f + g_trk_decay[td] * 0.0011f;
                float dm = 0.0f;
                if (dk->k_env > 1e-4f) {
                    float khz = (K_BASE[vd] + 12.0f * tnd) + K_SWP[vd] * dk->k_penv * dk->k_penv;
                    dk->k_ph += khz * (1.0f / 44100.0f); if (dk->k_ph >= 1.0f) dk->k_ph -= 1.0f;
                    float ks = (vd == 7u) ? ((dk->k_ph < 0.5f) ? 0.7f : -0.7f) : fm_sinf(dk->k_ph * FM_TWO_PI);
                    dm += ks * dk->k_env * dk->k_vel * 0.56f;
                    dk->k_env *= (vd == 1u ? 0.99955f : decd); dk->k_penv *= 0.9965f;
                }
                if (dk->s_env > 1e-4f || dk->s_nenv > 1e-4f) {
                    dk->s_ph += S_BODY[vd] * (1.0f / 44100.0f); if (dk->s_ph >= 1.0f) dk->s_ph -= 1.0f;
                    float body = fm_sinf(dk->s_ph * FM_TWO_PI) * dk->s_env * (vd == 6u ? 0.42f : 0.28f);
                    float nz = drum_noise(dk); float hp = nz - dk->s_hp; dk->s_hp += (vd == 5u ? 0.14f : 0.25f) * hp;
                    dm += (body + hp * dk->s_nenv * (0.20f + 0.26f * tnd)) * dk->s_vel;
                    dk->s_env *= 0.9986f; dk->s_nenv *= (vd == 2u ? 0.99935f : 0.9990f);
                }
                if (dk->h_env > 1e-4f) {
                    float nz = drum_noise(dk); float hp = nz - dk->h_hp; dk->h_hp += (vd == 5u ? 0.35f : 0.55f) * hp;
                    dm += hp * dk->h_env * dk->h_vel * 0.24f;
                    dk->h_env *= (vd == 6u ? 0.9985f : 0.9978f);
                }
                if (dk->p_env > 1e-4f) {
                    float phz = P_FREQ[vd] + 45.0f * tnd;
                    float m = fm_sinf(dk->p_mph * FM_TWO_PI) * ((vd == 1u ? 2.4f : 1.5f) * dk->p_env);
                    dm += fm_sinf(dk->p_ph * FM_TWO_PI + m) * dk->p_env * dk->p_vel * 0.30f;
                    dk->p_ph += phz * (1.0f / 44100.0f); if (dk->p_ph >= 1.0f) dk->p_ph -= 1.0f;
                    dk->p_mph += (phz * (vd == 1u ? 1.50f : 1.38f)) * (1.0f / 44100.0f); if (dk->p_mph >= 1.0f) dk->p_mph -= 1.0f;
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

        /* ---- Master DJ Filter (SVF safe) ---- */
        if (dj < -0.02f || dj > 0.02f) {
            float fc = (dj < 0.0f) ? (0.45f * (1.0f + dj * 0.88f)) : (0.04f + dj * 0.36f);
            if (fc > 0.45f) fc = 0.45f; if (fc < 0.03f) fc = 0.03f;
            float hpL = mixL - g_dj_lp_l - 0.72f * g_dj_bp_l;
            g_dj_bp_l += fc * hpL; g_dj_lp_l += fc * g_dj_bp_l;
            float hpR = mixR - g_dj_lp_r - 0.72f * g_dj_bp_r;
            g_dj_bp_r += fc * hpR; g_dj_lp_r += fc * g_dj_bp_r;
            if (dj < 0.0f) { mixL = g_dj_lp_l; mixR = g_dj_lp_r; }
            else           { mixL = hpL;       mixR = hpR; }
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
