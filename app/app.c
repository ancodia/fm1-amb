/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* KHR-1 on fm1-base: the app's unity build (compiled into fm1-base's, after the platform) and the glue between
 * fm1-base's contract (app.h) and KHR-1's parts: the project (project.c), the UI (ui.c) and the engine (dsp/amb.c,
 * its own -O2 unit). */
#include "remote_core.c"
#include "project_disk.h"
#include "project.c"
#include "voices.c"
#include "ui.c"
#include "remote.c"

/* the engine's MIDI out (clock, notes when MIDI out is on): to USB */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2) { plat_midi_out(st >> 4 | st << 8 | d1 << 16 | d2 << 24); }

/* ---- the contract */
void app_init(void)
{
    en_init();
    power_up = 1;                        /* (ui_init: Autoplay decides whether it plays) */
    project_load();                      /* defaults when nothing (or another format) is saved */
    project_apply();
}
const int16_t *app_stems(void) { return en_stems_out(); }   /* the stems of the render just made (base/include/plat.h) */
volatile uint8_t app_spk_mute;
void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12)
{
    if (app_spk_mute) {                  /* USB only: the render is at full level (the platform's "full"); MASTER sets it here */
        const uint32_t m = plat_master();
        gain_q12 = m * m >> 12;
    }
    en_now(plat_ticks24());              /* (what MIDI clock's times are measured against) */
    en_render(lr, n, gain_q12);
}
void app_panic(void)
{
    en_play(0);
    en_panic();
}
void app_ui_init(void) { ui_init(); }
void app_frame(void) { ui_frame(); }
void app_input_only(void) { ui_input_only(); }
void app_say(const char *a, const char *b) { ui_say(a, b); }

#ifdef PLAT_HOST
#include "host.c"                        /* the host simulator's part: checks and commands */
#endif
