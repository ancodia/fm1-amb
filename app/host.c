/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* KHR-1 in fm1-base's host simulator (host/plat_host.c, which includes app.c and so this): KHR-1's checks for
 * "expect", its command, a reboot and the screen reader's dump.
 *
 * KHR-1's checks: menu_dups menu_missing (the menus' audit) playing frozen view piece pool dirty sixteenths ext pad_level bass_level chordroot chordN loopnotes
 * parN battery (fm1-base's own: store_writes clocks_out midi_out peak_db_max peak_db_min). Its commands: storev3 N
 * (the project as the first build before the layer pages wrote it, format 3, the playing piece's Pad at N); storev4 N
 * (the same as format 4, which had 28 settings and no count); storev5 N (format 5 as it was before the drum kit: 129 settings, the
 * thump's decay at N); storekit1 N (the kit object of 160 settings, track 5's decay at N); battery N (the
 * battery read as N, plat.h's plat_battery: -1..4; "battery off" the simulator's own, full). */

/* the audit of the menus (menu_dups, menu_missing): how many pages show each setting. A knob that is a role of the drum track is its setting of
 * track 0 (the sound's eight: when some machine has it). More than one page: a duplicate. A setting the editor's cards have (MENU_NEED, made by
 * tools/gen_menu.mjs) or the track has, on no page: missing. */
#undef MENU_WANT_TABLE
#define MENU_WANT_AUDIT
#include "menu.gen.h"
static int audit_id(int k)
{
    static const struct { uint16_t role; uint8_t dp; } R[] = {{K_THITS, DP_GHITS}, {K_TSTEPS, DP_STEPS}, {K_TTURN, DP_GTURN}, {K_TCHOKE, DP_CHOKES},
        {K_TLEVEL, DP_LEVEL}, {K_TPAN, DP_PAN}, {K_TREVERB, DP_REVERB}, {K_TECHO, DP_ECHO}, {K_TNOTE, DP_NOTE}};
    unsigned i;
    if (k < K_LEDS)
        return k;
    for (i = 0; i < sizeof R / sizeof R[0]; i++)
        if (R[i].role == k)
            return P_TRK(0, R[i].dp);
    if (k == K_TFILT || k == K_TCRUSH)
        return P_DFX + (k == K_TCRUSH);
    if (k >= K_TSND0 && k <= K_TSND7) {
        int m;
        for (m = 1; m < DM_N; m++)
            if (MACH_LABEL[m][k - K_TSND0][0])
                return P_TRK(0, DP_PITCH + k - K_TSND0);
    }
    return -1;
}
static int menu_audit(int which)
{
    static uint8_t cnt[P_NPARAMS];
    int v, i, n = 0;
    memset(cnt, 0, sizeof cnt);
    for (v = 0; v < NVIEWS; v++)
        for (i = 0; i < 4; i++) {
            const int id = audit_id(view_knob(v, i));
            if (id >= 0 && id < P_NPARAMS && cnt[id] < 255) {
                if (cnt[id]++ == 1 && which == 0)
                    printf("  menu: %s shown on more than one page (again on %s)\n", en_param_info(id)->name, view_name(v));
            }
        }
    if (which == 0) {
        for (i = 0; i < P_NPARAMS; i++)
            n += cnt[i] > 1;
        return n;
    }
    for (i = 0; i < (int)(sizeof MENU_NEED / sizeof MENU_NEED[0]); i++)
        if (!cnt[MENU_NEED[i]]) {
            printf("  menu: %s is on no page\n", en_param_info(MENU_NEED[i])->name);
            n++;
        }
    for (i = P_DFX; i <= P_DFX + 1; i++)
        if (!cnt[i]) {
            printf("  menu: %s is on no page\n", en_param_info(i)->name);
            n++;
        }
    for (i = DP_PITCH; i <= DP_GTURN; i++)
        if (!cnt[P_TRK(0, i)] && i != DP_HLO && i != DP_HHI && i != DP_ALO && i != DP_AHI) {
            printf("  menu: track setting %s is on no page\n", en_param_info(P_TRK(0, i))->name);
            n++;
        }
    return n;
}

int app_expect(const char *what, int *got)
{
    int g;
    if (!strcmp(what, "playing"))
        g = en_playing;
    else if (!strcmp(what, "frozen"))
        g = en_frozen;
    else if (!strcmp(what, "view"))
        g = nav.view;
    else if (!strcmp(what, "msg_on"))             /* a message is on the screen (what a setting from the computer says) */
        g = plat_ms() < ui.msg_until;
    else if (!strcmp(what, "scope_src"))          /* what the scope is on (en_scope), and the loudest byte of its ring */
        g = ui.scope_src;
    else if (!strcmp(what, "scope_peak")) {
        uint32_t w, i;
        const int8_t *b = en_scope_buf(&w);
        g = 0;
        for (i = 0; i < EN_SCOPE_N; i++)
            g = (b[i] < 0 ? -b[i] : b[i]) > g ? (b[i] < 0 ? -b[i] : b[i]) : g;
    }
    else if (!strcmp(what, "backdrop_n"))        /* the backdrop's clock: ticks while it moves, stands while it is still or off */
        g = (int)mdl_n;
    else if (!strcmp(what, "menu_dups"))
        g = menu_audit(0);
    else if (!strcmp(what, "menu_missing"))
        g = menu_audit(1);
    else if (!strcmp(what, "stutter"))
        g = ui.stutter;
    else if (!strcmp(what, "piece"))
        g = proj.piece;
    else if (!strcmp(what, "pool"))               /* the scale, relative to the root (hex ok) */
        g = proj.pool;
    else if (!strcmp(what, "battery"))
        g = batt();
    else if (!strcmp(what, "dirty"))
        g = ui.dirty;
    else if (!strcmp(what, "sixteenths"))
        g = (int)en_bars;
    else if (!strcmp(what, "ext"))
        g = en_ext;
    else if (!strcmp(what, "own"))                /* the layers played or guided from MIDI in (en_own) */
        g = en_own;
    else if (!strcmp(what, "pad_amp"))            /* the loudest pad voice, percent */
        g = (int)(fmaxf(fmaxf(en_pad_amp[0], en_pad_amp[1]), fmaxf(en_pad_amp[2], en_pad_amp[3])) * 100.0f);
    else if (!strcmp(what, "chord_n"))
        g = en_chord_n;
    else if (!strcmp(what, "ext_bpm"))
        g = en_ext_bpm;
    else if (!strcmp(what, "clk_ticks"))
        g = (int)ui.clk_n[EN_CLK_TICK];
    else if (!strcmp(what, "pad_level"))
        g = (int)(en_pad_level * 100.0f);
    else if (!strcmp(what, "bass_level"))
        g = (int)(en_bass_level * 100.0f);
    else if (!strcmp(what, "chordroot"))
        g = en_chord_root;
    else if (!strncmp(what, "chord", 5))          /* chordN: pad voice N's note */
        g = en_chord[atoi(what + 5) & 3];
    else if (!strcmp(what, "loopnotes")) {        /* the notes in all the loops */
        int l, i;
        g = 0;
        for (l = 0; l < EN_NLOOP; l++)
            for (i = 0; i < EN_LOOP_MAX; i++)
                g += en_loop_note[l][i] >= 0;
    } else if (!strcmp(what, "nlocks"))            /* the step locks of the piece playing */
        g = proj.nlock[proj.piece];
    else if (!strncmp(what, "lockm", 5))          /* lockmT: the steps of track T that show a lock (a mask) */
        g = en_drum_lockm[atoi(what + 5) % EN_NDRUM];
    else if (!strncmp(what, "lock", 4))           /* lockN: the step lock with key N (amb.h LOCK_KEY), -32768 none */
        g = project_lock_get(atoi(what + 4));
    else if (!strncmp(what, "par", 3))          /* parN: parameter N (amb.h P_*) */
        g = proj.par[atoi(what + 3)];
    else
        return 0;
    *got = g;
    return 1;
}

int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    (void)b, (void)c, (void)d;
    if (!strcmp(cmd, "splash")) {                /* splash: the start-up screen, drawn as at power-on (then `shot` it) */
        app_splash();
        return 1;
    }
    if (!strcmp(cmd, "battery")) {               /* battery N: plat_battery as N (-1..4), "battery off" its own */
        batt_host = (int8_t)(strcmp(a, "off") ? atoi(a) : -2);
        return 1;
    }
    if (!strcmp(cmd, "lock")) {                  /* lock KEY VALUE: a step lock set as the editor would ("none" takes it away) */
        project_lock_set(atoi(a), strcmp(b, "none") ? atoi(b) : LOCK_NONE);
        ui.dirty = 1;
        return 1;
    }
    if (!strcmp(cmd, "storev3")) {
        static project_v3_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 3u;
        for (k = 0; k < V3_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V3_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev4")) {
        static project_v4_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = 4u;
        for (k = 0; k < V4_NPARAMS; k++)
            o.par[k] = proj.par[k];
        o.par[P_PAD] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < V4_NPARAMS; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
        }
        o.slot[proj.piece].par[P_PAD] = o.par[P_PAD];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storev5")) {               /* the project as the build before the drum kit wrote it: 129 settings (no kit object), the thump's decay at N */
        static project_disk_t o;
        int i, k;
        memset(&o, 0, sizeof o);
        o.magic = PROJ_MAGIC;
        o.format = PROJ_FORMAT;
        o.npar = P_DMODE;
        for (k = 0; k < P_DMODE; k++)
            o.par[k] = proj.par[k];
        o.par[P_KDECAY] = (int16_t)atoi(a);
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (i = 0; i < NPIECES; i++) {
            for (k = 0; k < P_DMODE; k++)
                o.slot[i].par[k] = proj.slot[i].par[k];
            o.slot[i].pool = proj.slot[i].pool;
        }
        o.slot[proj.piece].par[P_KDECAY] = o.par[P_KDECAY];
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    if (!strcmp(cmd, "storekit1")) {             /* the project as the build with 320 settings wrote it (the kit object of 160): track 5's decay at N */
        static project_disk_t o;
        static kit_disk_v1_t kv;
        const int dk = P_TRK(4, DP_DECAY), n = P_NPARAMS < PROJ_NPAR_DISK + KIT_NPAR_V1 ? P_NPARAMS : PROJ_NPAR_DISK + KIT_NPAR_V1;
        int i, k;
        memset(&o, 0, sizeof o);
        memset(&kv, 0, sizeof kv);
        o.magic = PROJ_MAGIC;
        o.format = PROJ_FORMAT;
        o.npar = PROJ_NPAR_DISK;
        o.seq = 77;
        o.pool = proj.pool;
        o.leds = proj.leds;
        o.piece = proj.piece;
        for (k = 0; k < PROJ_NPAR_DISK; k++) {
            o.par[k] = proj.par[k];
            for (i = 0; i < NPIECES; i++)
                o.slot[i].par[k] = proj.slot[i].par[k];
        }
        for (i = 0; i < NPIECES; i++)
            o.slot[i].pool = proj.slot[i].pool;
        kv.magic = KIT_MAGIC;
        kv.seq = 77;
        kv.npar = (uint16_t)n;
        for (k = PROJ_NPAR_DISK; k < n; k++) {
            kv.par[k - PROJ_NPAR_DISK] = proj.par[k];
            for (i = 0; i < NPIECES; i++)
                kv.slot[i][k - PROJ_NPAR_DISK] = proj.slot[i].par[k];
        }
        kv.par[dk - PROJ_NPAR_DISK] = (int16_t)atoi(a);
        kv.slot[proj.piece][dk - PROJ_NPAR_DISK] = (int16_t)atoi(a);
        strcpy(kv.name[2], "Old kit");
        plat_store_save(OBJ_KIT, &kv, sizeof kv);
        plat_store_save(OBJ_PROJ, &o, sizeof o);
        return 1;
    }
    return 0;
}

void app_host_reboot(void) { memset(&proj, 0, sizeof proj); }

void app_speak_dump(void) { speak_dump(); }
