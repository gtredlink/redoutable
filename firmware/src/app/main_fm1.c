/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 * Boot, audio ISR and main loop adapted from Felucca's main_fm1.c. */

extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
extern uint32_t _spare_start[], _spare_end[];
extern uint32_t _pool_start[], _pool_end[], _rt_start[], _rt_end[], _rt_load[];

#define HALF_FRAMES 256u
#define HALF_WORDS  (HALF_FRAMES * 2u)
#define FS          44100u

static int32_t abuf[2u * HALF_WORDS] __attribute__((aligned(4)));

#define BOOTGUARD_MAGIC 0x42474431u /* "BGD1" */
#define DBG_MAGIC 0x52454431u /* "RED1" */
struct red_dbg {
    uint32_t magic, halves, max_us, nested, in_audio, late, timer_irqs, ui_frames;
    uint32_t last_us, cpu_q8, boots;
} red_dbg __attribute__((section(".noinit")));

static uint8_t safe_mode;

/* MIDI Out gate tracker (Ch 1..8) for clean Note Offs */
static int8_t  g_midi_note[RED_NUM_TRACKS] = {-1, -1, -1, -1, -1, -1, -1, -1};
static int32_t g_midi_rem[RED_NUM_TRACKS]  = {0, 0, 0, 0, 0, 0, 0, 0};

static inline uint8_t drum_to_gm_midi(int8_t d)
{
    static const uint8_t GM[4] = {36, 38, 42, 47}; /* Kick, Snare, CHat, Perc */
    return GM[(uint8_t)d & 3u];
}

static void render_block(int32_t *o)
{
    uint32_t t0 = fm1_ticks(), us, budget = HALF_FRAMES * 1000000u / FS;
    red_note_event_t ev[RED_MAX_EVENTS];

    red_dbg.in_audio = 1;
#if FELUCCA_UAC
    uac_render_start();
#endif

    /* Expire active MIDI gates */
    for (uint8_t t = 0; t < RED_NUM_TRACKS; t++) {
        if (g_midi_note[t] >= 0) {
            g_midi_rem[t] -= (int32_t)HALF_FRAMES;
            if (g_midi_rem[t] <= 0) {
                uint8_t ch = t;
                uint8_t note = (uint8_t)g_midi_note[t];
                plat_midi_out(0x08u | ((uint32_t)(0x80u | ch) << 8) | ((uint32_t)note << 16));
                g_midi_note[t] = -1;
            }
        }
    }

    uint32_t nev = red_engine_advance(HALF_FRAMES, (float)FS, ev, RED_MAX_EVENTS);
    float sec_per_cycle = 240.0f / red_engine_get_bpm();
    for (uint32_t i = 0; i < nev; i++) {
        uint8_t t = ev[i].track;
        float gate_sec = ev[i].gate_cycles * sec_per_cycle;
        red_synth_trigger(t, ev[i].pitch, ev[i].velocity, gate_sec);

        /* USB / TRS MIDI Out on Channel (t + 1) */
        if (t < RED_NUM_TRACKS) {
            if (g_midi_note[t] >= 0) {
                plat_midi_out(0x08u | ((uint32_t)(0x80u | t) << 8) | ((uint32_t)g_midi_note[t] << 16));
            }
            uint8_t mnote = ((t & 3u) == 3u) ? drum_to_gm_midi(ev[i].pitch) : (uint8_t)ev[i].pitch;
            plat_midi_out(0x09u | ((uint32_t)(0x90u | t) << 8) |
                          ((uint32_t)mnote << 16) | ((uint32_t)ev[i].velocity << 24));
            g_midi_note[t] = (int8_t)mnote;
            g_midi_rem[t]  = (int32_t)(gate_sec * (float)FS);
        }
    }

    {
        red_lfo_cfg_t lfo;
        red_lfo_get(&lfo);
        red_synth_set_lfo(lfo.target, red_lfo_value());
    }
    red_synth_render(o, HALF_FRAMES, master_q12, (float)FS);

#if FELUCCA_UAC
    uac_tap(o, HALF_FRAMES);
#endif

    us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
    {
        static uint32_t cpu_acc;
        cpu_acc = cpu_acc - (cpu_acc >> 4) + (us * 4096u) / budget;
        red_dbg.cpu_q8 = (cpu_acc + 128u) >> 8;
    }
    audio_cpu_pct = (red_dbg.cpu_q8 * 100u) >> 8;
    red_dbg.halves++;
    red_dbg.last_us = us;
    if (us > red_dbg.max_us)
        red_dbg.max_us = us;
    red_dbg.in_audio = 0;
}

void fm1_alnk0_irq(void)
{
    uint8_t p = fm1_audio_pending();
    fm1_audio_ack_aux(p);
    if (p & FM1_AUDIO_HALF) {
        uint32_t half = fm1_audio_free_half();
        render_block(&abuf[half * HALF_WORDS]);
        fm1_audio_ack_half();
        if (fm1_audio_free_half() != half) {
            red_dbg.late++;
            audio_xruns++;
        }
    }
}
extern void isr_alnk0(void);

static void audio_init(void)
{
    for (uint32_t i = 0; i < 2u * HALF_WORDS; i++)
        abuf[i] = 0;
    fm1_audio_init(abuf, HALF_WORDS, isr_alnk0, 3);
}

static void audio_silence(void)
{
    for (uint32_t i = 0; i < sizeof abuf / sizeof abuf[0]; i++)
        abuf[i] = 0;
}

static uint8_t usb_due;
void fm1_timer5_irq(void)
{
    static uint32_t sub;
    fm1_timer5_ack();
    red_dbg.timer_irqs++;
    if (red_dbg.in_audio)
        red_dbg.nested++;
    fm1_input_tick();
    if (sub % (FM1_INPUT_HZ / 2000u) == 0u) {
        usb_due = 1;
#if FELUCCA_UAC
        if (red_dbg.in_audio)
            uac_service();
#endif
    }
    if (usb_due && !red_dbg.in_audio) {
        usb_due = 0;
        usb_poll();
#if RED_TRS
        uart_midi_poll();
#endif
    }
    if (++sub == 10u)
        sub = 0;
    {
        static uint32_t ms_sub;
        if (++ms_sub >= FM1_INPUT_HZ / 1000u) {
            ms_sub = 0;
            fm1_ms++;
            fm1_us += 1000u;
            fm1_us_t = fm1_ticks();
        }
    }
}
extern void isr_timer5(void);

static void fm1_fault(const fm1_crash_t *c)
{
    (void)c;
    fm1_reboot();
    for (;;)
        ;
}

static void enter_uboot(const char *msg)
{
    ui_say(msg, "WAIT...");
    bootguard.pending = 0;
    bootguard.failed = 0;
    usb_detach();
    fm1_delay_ms(50);
    fm1_enter_uboot();
}

static void safe_main(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 92, 240, &FONT_S, "SAFE MODE", RGB(255, 80, 60), 1);
    draw_text_box(0, 120, 240, &FONT_S, "USB OTA READY", C_WHITE, 1);
    usb_start();
    fm1_timer5_start(isr_timer5, 4);
    fm1_irq_enable_all();
    for (;;) {
        fm1_wdt_feed();
        usb_retry(fm1_ms);
        if (usb.ota_req) {
            usb.ota_req = 0;
            ota_session();
        }
        if (usb.uboot_req)
            enter_uboot("UBOOT (USB)");
    }
}

static void fm1_main(void)
{
    int32_t knob = 512 * 16;
    uint32_t last_frame = 0;
    {
        uint32_t f = irq_save();
        flash_ok = (uint8_t)fl_id_ok(FL_FAR(fl_jedec_ram)());
        irq_restore(f);
        if (flash_ok)
            ota_boot_cleanup();
    }

    lcd_init();
    palette_set(2);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    lcd_sync();

    if (red_dbg.magic != DBG_MAGIC) {
        memset(&red_dbg, 0, sizeof red_dbg);
        red_dbg.magic = DBG_MAGIC;
    }
    if (safe_mode)
        safe_main();
    red_dbg.boots++;
    red_dbg.max_us = 0;

    fm1_input_init();
    fm1_adc_init();
    panel_init();
    led_pos_init();
    plat_pressure_init();
    red_engine_init();
    red_synth_init();
    ui_init();              /* clears the UI state first ... */
    red_project_load();     /* ... then restore state, saved_hash and the selected slot */

    audio_init();
    usb_start();
#if RED_TRS
    uart_midi_init();
#endif
    fm1_timer5_start(isr_timer5, 4);
    fm1_guard_lock_top();
    fm1_irq_enable_all();
    fm1_delay_ms(30);
    if ((fm1_in.buttons & 3u) == 3u)
        panel_setup();

    /* Boot Splashscreen: Le Redoutable SNLE + Sonar + Version (~1.1 s, skippable on any button) */
    ui_draw_splash();
    {
        uint32_t t_sp = fm1_ms;
        while (fm1_ms - t_sp < 1100u) {
            fm1_wdt_feed();
            if (fm1_in.buttons && (fm1_ms - t_sp > 200u)) break;
        }
    }
    g_ui.force_redraw = 1;

    for (;;) {
        fm1_wdt_feed();
        usb_retry(fm1_ms);
        if (fm1_ms > 30000u && bootguard.pending) {
            bootguard.pending = 0;
            bootguard.failed = 0;
        }
        {
            int32_t a = fm1_an.master;
            knob += (a * 16 - knob) / 8;
            uint32_t k10 = (uint32_t)(knob / 16);
            master_q12 = k10 < 819u ? 3277u * k10 * k10 / (819u * 819u) : 3277u + (k10 - 819u) * 819u / 204u;
        }
        plat_pressure_poll();
        {   /* OCT- + OCT+ held 5 s: update mode */
            static uint32_t t0, shown;
            uint32_t both = (1u << panel.btn[B_OCTDN]) | (1u << panel.btn[B_OCTUP]);
            if ((fm1_in.buttons & both) != both) {
                if (shown)
                    ui_say("UPDATE MODE", "CANCELLED");
                shown = 0;
                t0 = fm1_ms;
            } else if (fm1_ms - t0 > 2000u && fm1_ms - t0 <= 5000u) {
                uint32_t left = (5000u - (fm1_ms - t0) + 999u) / 1000u;
                if (left != shown) {
                    char d[4] = {(char)('0' + left), '.', '.', 0};
                    ui_say("UPDATE MODE IN", d);
                    shown = left;
                }
            } else if (fm1_ms - t0 > 5000u) {
                enter_uboot("UBOOT");
            }
        }
        if (usb.ota_req) {
            usb.ota_req = 0;
            red_engine_set_playing(0);
            ota_session();
            ui_init();
            red_project_load();
        }
        if (usb.uboot_req)
            enter_uboot("UBOOT (USB)");

        if (fm1_ms - last_frame >= 16u) {
            last_frame = fm1_ms;
            red_dbg.ui_frames++;
            ui_frame();
        } else {
            ui_input_only();
        }
    }
}

void fm1_cstart(void)
{
    uint32_t *s, *d, p3, src, wdt, tries;
    fm1_cpu1_stop();
    fm1_time_init();
    fm1_reset_reason();
    p3  = fm1_boot.p3_rst;
    src = fm1_boot.rst_src;
    wdt = fm1_boot.wdt_con;
    fm1_wdt_arm(0x0D);
    for (tries = 0; tries < 3u && !(fm1_vdc14() == 7u && fm1_sysvdd() == 15u); tries++) {
        fm1_vdc14_raise(7);
        fm1_sysvdd_raise(15);
    }
    if (bootguard.magic != BOOTGUARD_MAGIC) {
        bootguard.magic = BOOTGUARD_MAGIC;
        bootguard.failed = 0;
        bootguard.pending = 0;
    }
    if (bootguard.pending)
        bootguard.failed++;
    bootguard.pending = 1;
    if (bootguard.failed >= 4u) {
        bootguard.failed = 0;
        bootguard.pending = 0;
        fm1_enter_uboot();
    }
    p3 |= (bootguard.failed >= 2u) << 8;
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++)
        *d = 0;
    for (d = _spare_start; d < _spare_end; d++)
        *d = 0;
    for (d = _pool_start; d < _pool_end; d++)
        *d = 0;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++)
        *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++)
        *d = *s;
    fm1_mailbox_clear();
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    safe_mode = (uint8_t)(p3 >> 8);
    fm1_boot.p3_rst  = (uint8_t)p3;
    fm1_boot.rst_src = src;
    fm1_boot.wdt_con = (uint8_t)wdt;
    fm1_main();
    for (;;)
        ;
}
