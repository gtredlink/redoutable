/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 gtredlink — REDOUTABLE firmware for M-VAVE FM-1
 *
 * REDOUTABLE in the browser: host/red_host.c (the whole app against a
 * simulated FM-1) compiled to WebAssembly and driven by an AudioWorklet.
 */
#include <stdint.h>

#include "../../host/red_host.c"

#undef __attribute__

static float out_l[1024], out_r[1024];
__attribute__((used, visibility("default"))) float *web_out_l(void) { return out_l; }
__attribute__((used, visibility("default"))) float *web_out_r(void) { return out_r; }

__attribute__((used, visibility("default"))) void web_render(uint32_t n)
{
    uint32_t k;
    if (n > 1024u)
        n = 1024u;
    while (ring_w - ring_r < n)
        run_ms(1);
    for (k = 0; k < n; k++) {
        uint32_t i = (ring_r++ % RED_RING) * 2u;
        out_l[k] = ring[i];
        out_r[k] = ring[i + 1];
    }
}

__attribute__((used, visibility("default"))) void web_boot(void) { boot(); }
__attribute__((used, visibility("default"))) void web_buttons(uint32_t m) { held_btn = m; }
__attribute__((used, visibility("default"))) void web_keys(uint32_t m) { held_keys = m; }
__attribute__((used, visibility("default"))) void web_enc(int role, int32_t n)
{
    if (role >= 0 && role < NE)
        enc_acc[role] += n;
}
__attribute__((used, visibility("default"))) void web_master(uint32_t v)
{
    master = v > 4096u ? 4096u : v;
    red_master_q12 = master;
}
__attribute__((used, visibility("default"))) uint32_t web_lit_buttons(void) { return lit_btn; }
__attribute__((used, visibility("default"))) uint32_t web_lit_keys(void) { return lit_keys; }
__attribute__((used, visibility("default"))) uint8_t *web_btn_levels(void) { return lvl_btn; }
__attribute__((used, visibility("default"))) uint8_t *web_key_levels(void) { return lvl_keys; }
__attribute__((used, visibility("default"))) uint16_t *web_fb(void) { return fb; }
__attribute__((used, visibility("default"))) uint32_t web_blits(void) { return blits; }
__attribute__((used, visibility("default"))) uint32_t web_now(void) { return now_ms; }
__attribute__((used, visibility("default"))) uint32_t web_cpu(void) { return cpu_pct; }

__attribute__((used, visibility("default"))) uint8_t *web_store(uint32_t obj) { return obj < OBJ_NOBJ ? store[obj] : 0; }
__attribute__((used, visibility("default"))) int web_store_len(uint32_t obj) { return obj < OBJ_NOBJ ? store_len[obj] : -1; }
__attribute__((used, visibility("default"))) void web_store_set_len(uint32_t obj, int n)
{
    if (obj < OBJ_NOBJ)
        store_len[obj] = n < 0 ? -1 : n > (int)PLAT_STORE_MAX ? (int)PLAT_STORE_MAX : n;
}
__attribute__((used, visibility("default"))) uint32_t web_store_writes(void) { return store_writes; }
__attribute__((used, visibility("default"))) uint32_t web_nobj(void) { return OBJ_NOBJ; }
__attribute__((used, visibility("default"))) uint32_t web_store_max(void) { return PLAT_STORE_MAX; }

/* load a genre pack and start the transport: what the demo page does on boot */
__attribute__((used, visibility("default"))) void web_start_pack(uint32_t pack)
{
    if (pack < RED_NUM_PACKS) {
        red_pack_load((uint8_t)pack);
        red_sync_synth_params();
        red_engine_set_playing(1);
    }
}
__attribute__((used, visibility("default"))) void web_resume(void) { red_engine_set_playing(1); }
__attribute__((used, visibility("default"))) uint32_t web_active_pack(void) { return red_pack_get_active(); }
__attribute__((used, visibility("default"))) uint32_t web_playing(void) { return red_engine_is_playing() ? 1u : 0u; }
__attribute__((used, visibility("default"))) uint32_t web_num_packs(void) { return RED_NUM_PACKS; }
__attribute__((used, visibility("default"))) const char *web_pack_name(uint32_t pack)
{
    return pack < RED_NUM_PACKS ? red_pack_name((uint8_t)pack) : "";
}
