/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 *
 * REDOUTABLE on the host: the whole app (UI, engine, synth) against a
 * simulated FM-1. Same sources as the firmware; only the device HAL is
 * replaced here (screen, panel, audio clock, flash store).
 *
 *   native:  build/host/red_host        (smoke test, optional pack)
 *   web:     web/emu/red_web.c includes this file and exposes the exports
 *            used by the AudioWorklet page.
 */
#define OM_HOST 1
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 199309L
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#define __attribute__(x)

/* ------------------------------------------------------------ screen --- */
#define RED_FB_W 240u
#define RED_FB_H 240u
static uint16_t fb[RED_FB_W * RED_FB_H];   /* RGB565, byte-swapped like the panel */
static uint32_t blits;
static void lcd_sync(void) {}

static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    uint16_t sc = (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8));
    for (j = y; j < y + h && j < RED_FB_H; j++)
        for (i = x; i < x + w && i < RED_FB_W; i++)
            fb[j * RED_FB_W + i] = sc;
}

static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    blits++;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < RED_FB_W && y + j < RED_FB_H)
                fb[(y + j) * RED_FB_W + x + i] = px[j * w + i];
}

#include "../firmware/src/gfx.c"

/* ---------------------------------------------------------- platform --- */
#include "../firmware/src/app/plat.h"

static uint32_t now_ms, held_btn, held_keys;
static int32_t enc_acc[NE];
static uint32_t lit_btn, lit_keys;
static uint8_t lvl_btn[NB], lvl_keys[NKEYS];
static uint32_t master = 4096u;

uint32_t plat_ms(void) { return now_ms; }
uint32_t plat_us(void) { return now_ms * 1000u; }
uint32_t plat_buttons(void) { return held_btn; }
#ifdef RED_WEB
static int phones = 1;
#else
static int phones = 0;
#endif
int plat_headphones(void) { return phones; }
uint32_t plat_keys(void) { return held_keys; }
int32_t plat_enc(int role)
{
    int32_t v = enc_acc[role];
    enc_acc[role] = 0;
    return v;
}
uint32_t plat_master(void) { return master; }
int plat_pressure(uint32_t k) { (void)k; return -1; }

void plat_leds(const uint8_t *b, const uint8_t *k)
{
    uint32_t i;
    lit_btn = lit_keys = 0;
    for (i = 0; i < NB; i++) {
        lvl_btn[i] = b[i];
        lit_btn |= (uint32_t)(b[i] >= 128u) << i;
    }
    for (i = 0; i < NKEYS; i++) {
        lvl_keys[i] = k[i];
        lit_keys |= (uint32_t)(k[i] >= 128u) << i;
    }
}

int plat_midi_in(uint32_t *pkt, uint32_t *us) { (void)pkt; (void)us; return 0; }
void plat_midi_out(uint32_t pkt) { (void)pkt; }

/* flash: one buffer per object, kept for the session */
static uint8_t store[OBJ_NOBJ][PLAT_STORE_MAX];
static int store_len[OBJ_NOBJ];
static uint32_t store_writes;
static uint32_t store_buf[PLAT_STORE_MAX / 4u];
void *plat_store_buf(void) { return store_buf; }
int plat_store_load(uint32_t obj, void *dst, uint32_t max)
{
    int n;
    if (obj >= OBJ_NOBJ || (n = store_len[obj]) <= 0)
        return -1;
    if ((uint32_t)n > max)
        n = (int)max;
    memcpy(dst, store[obj], (size_t)n);
    return n;
}
int plat_store_held(void) { return 0; }
int plat_store_save(uint32_t obj, const void *src, uint32_t len)
{
    if (obj >= OBJ_NOBJ || len > PLAT_STORE_MAX)
        return -1;
    memcpy(store[obj], src, len);
    store_len[obj] = (int)len;
    store_writes++;
    return 0;
}

static uint32_t cpu_pct;
uint32_t plat_cpu_pct(void) { return cpu_pct; }
uint32_t plat_cpu1_pct(void) { return cpu_pct / 2u; }
uint32_t plat_ram_used(void) { return 96u * 1024u; }
uint32_t plat_ram_total(void) { return 98u * 1024u; }
uint32_t plat_pool_used(void) { return 312u * 1024u; }
uint32_t plat_pool_total(void) { return 0x55500u; }
int plat_battery_mv(void) { return 3960; }
int plat_battery_pct(void) { return 73; }
uint32_t plat_xruns(void) { return 0; }

/* no interrupts on the host: the audio is rendered in order by run_ms() */
static inline uint32_t irq_save(void) { return 0; }
static inline void irq_restore(uint32_t f) { (void)f; }

/* -------------------------------------------------------------- app --- */
#include "../core/engine_bridge.h"
#include "../firmware/src/dsp/synth.h"
#include "../firmware/src/app/help_rom.h"
#include "../firmware/src/app/ui_state.h"
#include "../firmware/src/app/ui_draw.c"
#include "../firmware/src/app/ui_input.c"

/* --------------------------------------------------------- the device --- */
static double audio_due_ms;
static uint32_t ui_due;
static double render_ns_total, render_budget_ns_total;
static double now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
}

/* audio ring: run_ms fills it, web_render drains it (see red_web.c) */
#define RED_RING 8192u
static float ring[RED_RING * 2u];
static uint32_t ring_w, ring_r;
static void host_audio(const int32_t *blk, uint32_t n)
{
    uint32_t k;
    for (k = 0; k < n; k++) {
        uint32_t i = (ring_w++ % RED_RING) * 2u;
        ring[i] = (float)blk[2 * k] / 8388608.0f;
        ring[i + 1] = (float)blk[2 * k + 1] / 8388608.0f;
    }
}

static void boot(void)
{
    red_engine_init();
    red_synth_init();
    ui_init();
    red_project_load();     /* after ui_init: keeps saved_hash and the selected slot */
}

static uint32_t red_master_q12;

static void render_block(int32_t *o)
{
    uint32_t t0 = (uint32_t)now_ns();
    red_note_event_t ev[RED_MAX_EVENTS];
    uint32_t nev = red_engine_advance(256u, 44100.0f, ev, RED_MAX_EVENTS);
    float sec_per_cycle = 240.0f / red_engine_get_bpm();
    uint32_t i;

    for (i = 0; i < nev; i++) {
        uint8_t t = ev[i].track;
        float gate_sec = ev[i].gate_cycles * sec_per_cycle;
        red_synth_trigger(t, ev[i].pitch, ev[i].velocity, gate_sec);
    }
    {
        red_lfo_cfg_t lfo;
        red_lfo_get(&lfo);
        red_synth_set_lfo(lfo.target, red_lfo_value());
    }
    red_synth_render(o, 256u, red_master_q12, 44100.0f);
    {
        double dt = (double)((uint32_t)now_ns() - t0);
        render_ns_total += dt;
        render_budget_ns_total += 256.0 * 1e9 / 44100.0;
        cpu_pct = (uint32_t)(100.0 * dt / (256.0 * 1e9 / 44100.0));
    }
}

static void run_ms(uint32_t ms)
{
    static int32_t blk[512];
    uint32_t i;

    if (red_master_q12 == 0u)
        red_master_q12 = master;
    for (i = 0; i < ms; i++) {
        now_ms++;
        while (audio_due_ms <= (double)now_ms) {
            render_block(blk);
            host_audio(blk, 256u);
            audio_due_ms += 256.0 * 1000.0 / 44100.0;
        }
        if (now_ms >= ui_due) {
            ui_due = now_ms + 16u;
            ui_frame();
        } else {
            ui_input_only();
        }
    }
}

#ifndef RED_WEB
/* ------------------------------------------------------------ native --- */
static int wav_write(const char *path)
{
    FILE *f = fopen(path, "wb");
    uint32_t n = ring_w - ring_r, k;
    if (!f)
        return -1;
    {
        uint8_t h[44] = {0};
        uint32_t bytes = n * 4u, v;
        memcpy(h, "RIFF", 4);
        v = 36u + bytes; memcpy(h + 4, &v, 4);
        memcpy(h + 8, "WAVEfmt ", 8);
        v = 16u; memcpy(h + 16, &v, 4);
        h[20] = 1; h[22] = 2;             /* PCM, stereo */
        v = 44100u; memcpy(h + 24, &v, 4);
        v = 44100u * 4u; memcpy(h + 28, &v, 4);
        h[32] = 4; h[34] = 16;
        memcpy(h + 36, "data", 4);
        memcpy(h + 40, &bytes, 4);
        fwrite(h, 1, 44, f);
        for (k = 0; k < n; k++) {
            uint32_t i = (ring_r++ % RED_RING) * 2u;
            int16_t s[2];
            float l = ring[i], r = ring[i + 1];
            if (l > 1.0f) l = 1.0f; if (l < -1.0f) l = -1.0f;
            if (r > 1.0f) r = 1.0f; if (r < -1.0f) r = -1.0f;
            s[0] = (int16_t)(l * 32767.0f);
            s[1] = (int16_t)(r * 32767.0f);
            fwrite(s, 2, 2, f);
        }
    }
    fclose(f);
    return 0;
}

static int png_write(const char *path)
{
    static uint8_t raw[RED_FB_H * (1u + RED_FB_W * 3u)];
    FILE *f = fopen(path, "wb");
    uint32_t crc_t[256], i, j, k, n = 0, a = 1, b = 0, pos, len = sizeof raw;
    uint8_t hdr[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    if (!f)
        return -1;
    for (i = 0; i < 256; i++) {
        uint32_t c = i;
        for (k = 0; k < 8; k++)
            c = c & 1u ? 0xEDB88320u ^ (c >> 1) : c >> 1;
        crc_t[i] = c;
    }
    for (j = 0; j < RED_FB_H; j++) {
        raw[n++] = 0;
        for (i = 0; i < RED_FB_W; i++) {
            uint16_t p = fb[j * RED_FB_W + i];
            p = (uint16_t)((p >> 8) | (p << 8));
            raw[n++] = (uint8_t)(((p >> 11) & 31u) * 255u / 31u);
            raw[n++] = (uint8_t)(((p >> 5) & 63u) * 255u / 63u);
            raw[n++] = (uint8_t)((p & 31u) * 255u / 31u);
        }
    }
    for (i = 0; i < len; i++) {
        a = (a + raw[i]) % 65521u;
        b = (b + a) % 65521u;
    }
#define PUT32(v) do { uint8_t q_[4] = {(uint8_t)((v) >> 24), (uint8_t)((v) >> 16), (uint8_t)((v) >> 8), (uint8_t)(v)}; fwrite(q_, 1, 4, f); } while (0)
    fwrite(hdr, 1, 8, f);
    {
        uint8_t ih[17] = {'I', 'H', 'D', 'R', 0, 0, 0, 240, 0, 0, 0, 240, 8, 2, 0, 0, 0};
        uint32_t c = 0xFFFFFFFFu;
        PUT32(13u);
        fwrite(ih, 1, 17, f);
        for (i = 0; i < 17; i++)
            c = crc_t[(c ^ ih[i]) & 255u] ^ (c >> 8);
        PUT32(~c);
    }
    {
        uint32_t nblk = (len + 65534u) / 65535u, zlen = 2u + len + nblk * 5u + 4u, c = 0xFFFFFFFFu;
        uint8_t *z = malloc(zlen + 4u), *q = z;
        memcpy(q, "IDAT", 4); q += 4;
        *q++ = 0x78; *q++ = 0x01;
        for (pos = 0; pos < len;) {
            uint32_t m = len - pos > 65535u ? 65535u : len - pos;
            *q++ = pos + m >= len ? 1 : 0;
            *q++ = (uint8_t)m;
            *q++ = (uint8_t)(m >> 8);
            *q++ = (uint8_t)~m;
            *q++ = (uint8_t)(~m >> 8);
            memcpy(q, raw + pos, m);
            q += m;
            pos += m;
        }
        *q++ = (uint8_t)(b >> 8); *q++ = (uint8_t)b;
        *q++ = (uint8_t)(a >> 8); *q++ = (uint8_t)a;
        PUT32(zlen);
        fwrite(z, 1, zlen + 4u, f);
        for (i = 0; i < zlen + 4u; i++)
            c = crc_t[(c ^ z[i]) & 255u] ^ (c >> 8);
        PUT32(~c);
        free(z);
    }
    {
        uint8_t ie[4] = {'I', 'E', 'N', 'D'};
        uint32_t c = 0xFFFFFFFFu;
        PUT32(0u);
        fwrite(ie, 1, 4, f);
        for (i = 0; i < 4; i++)
            c = crc_t[(c ^ ie[i]) & 255u] ^ (c >> 8);
        PUT32(~c);
    }
    fclose(f);
    return 0;
#undef PUT32
}

int main(int argc, char **argv)
{
    int pack = argc > 1 ? atoi(argv[1]) : 0;
    int ms = argc > 2 ? atoi(argv[2]) : 2500;
    const char *wav = argc > 3 ? argv[3] : 0;
    const char *png = argc > 4 ? argv[4] : 0;

    boot();
    if (pack > 0 && pack < (int)RED_NUM_PACKS) {
        red_pack_load((uint8_t)pack);
        red_sync_synth_params();
        red_engine_set_playing(1);
    }
    run_ms((uint32_t)ms);
    printf("red_host: %u ms, %u blits, cpu %u%%, render %.1f%% of real time\n",
           now_ms, blits, cpu_pct,
           render_budget_ns_total > 0.0 ? 100.0 * render_ns_total / render_budget_ns_total : 0.0);
    if (wav)
        wav_write(wav);
    if (png)
        png_write(png);
    return 0;
}
#endif /* !RED_WEB */
