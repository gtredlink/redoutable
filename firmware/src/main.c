/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Unity build for the Felucca platform & app; core C++11 units are compiled separately. */
#include <stdint.h>

#define FM1_CPU1 0
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_cpu1_stop.h"

static void plat_analog_sample(uint32_t col, uint32_t rowbit, uint32_t v, uint32_t driven);
static int  plat_analog_drive(uint32_t col, uint32_t rowbit);
static int  plat_analog_led_ok(uint32_t col, uint32_t rowbit);
#define FM1_INPUT_ANALOG(c, r, v, d) plat_analog_sample(c, r, v, d)
#define FM1_INPUT_DRIVE(c, r)        plat_analog_drive(c, r)
#define FM1_INPUT_LED_OK(c, r)       plat_analog_led_ok(c, r)
#include "fm1_input.h"
#include "fm1_timer.h"
#include "fm1_audio.h"
#include "fm1_adc.h"
#include "fm1_lcd_hw.h"
#include "fm1_flash.h"
#include "fm1_xip.h"
#include "fm1_perf.h"

#include "libc.c"
#include "lcd.c"
#include "gfx.c"

static volatile uint32_t fm1_ms;
static volatile uint32_t fm1_us, fm1_us_t;
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
static inline int32_t clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

#include "dsp/fastmath.h"
#include "app/plat.h"

#define FELUCCA_OTA 1
#define FELUCCA_CDC 0
#define FELUCCA_UAC 1
#ifndef FELUCCA_ID
#define FELUCCA_ID "FM-1_700"
#endif
#define MQ_NOW_US() (fm1_us + (fm1_ticks() - fm1_us_t) / FM1_TICKS_PER_US)
#include "usb.c"

#ifndef RED_TRS
#define RED_TRS 1
#endif
#if RED_TRS
#include "midi_uart.c"
#endif

static uint8_t flash_ok;
static void audio_silence(void);
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    uint8_t *d = dst;
    while (n) {
        uint32_t k = n > 256u ? 256u : n, f = irq_save();
        int rc = FL_FAR(fl_read_ram)(off, d, k);
        irq_restore(f);
        if (rc) return rc;
        off += k;
        d += k;
        n -= k;
    }
    return 0;
}
static int st_erase(uint32_t off)
{
    uint32_t took;
    if (!FL_STORE_OK(off, 0x1000u)) return -8;
    audio_silence();
    return fl_erase4k(off, &took);
}
static int st_prog(uint32_t off, const void *src, uint32_t n)
{
    if (!FL_STORE_OK(off, n)) return -8;
    return fl_write(off, src, n);
}
#include "storage.c"

struct bootguard_s { uint32_t magic, failed, pending; };
struct bootguard_s bootguard __attribute__((section(".noinit")));
#include "ota.c"
static uint32_t ota_now_ms(void) { return fm1_ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int ota_in_area(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    uint32_t took;
    if (!ota_in_area(off, 0x1000u) || (off & 0xFFFu)) return -8;
    audio_silence();
    return fl_erase4k(off, &took);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!ota_in_area(off, n)) return -8;
    return fl_write(off, p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n) { return st_read(off, p, n); }
static void ota_show(uint32_t step, int32_t code)
{
    static const char *const STEP[] = {"", "PACKAGE", "CHECK HEAD", "LOADER", "CONFIRM", "RESTART"};
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 92, 240, &FONT_S, "UPDATE", C_WHITE, 1);
    if (step < 9u) {
        draw_text_box(0, 124, 240, &FONT_S, STEP[step < 6u ? step : 0], C_HI, 1);
        return;
    }
    draw_text_box(0, 124, 240, &FONT_S, code == 1 ? "DRY RUN OK" : "FAILED", C_HI, 1);
    fm1_delay_ms(1500);
}
static void ota_commit(const uint8_t *parm)
{
    bootguard.pending = 0;
    bootguard.failed = 0;
    usb_detach();
    fm1_delay_ms(30);
    fm1_enter_update(parm);
}

#include "engine_bridge.h"
#include "dsp/synth.h"
#include "app/sense.c"
#include "app/panel.c"
#include "app/plat_fm1.c"
#include "app/help_rom.h"
#include "app/ui_state.h"
#include "app/ui_draw.c"
#include "app/ui_input.c"
#include "app/main_fm1.c"
