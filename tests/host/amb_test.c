/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* The instrument on the host: the pure parts (Euclid, scales, chords, voice leading, names) and the
 * render (sound, no NaN, bounded, the loops evolve, the chord drifts, freeze holds). */
#define _POSIX_C_SOURCE 200809L   /* popen: the sensitivity test renders in fresh processes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "amb.h"
#include "../../app/remote_core.c"   /* the remote protocol: no device in it */

static int fails;
#define CHECK(c, ...)                                                                                              \
    do {                                                                                                           \
        if (!(c)) {                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                            \
            printf(__VA_ARGS__);                                                                                   \
            printf("\n");                                                                                          \
            fails++;                                                                                               \
        }                                                                                                          \
    } while (0)

static uint32_t midi_count;
#define NCAP 4096
#define NCAP_B 2048
static int bcap, bn_n, b_on, b_off, bn_clk[NCAP_B], bn_note[NCAP_B], bn_vel[NCAP_B], boff_clk[NCAP_B];   /* the bass's notes out (channel 3): at which clock pulse, which, how hard; the ends */
static int cap_bells;                              /* 9997=1: the bells' notes are caught too (as 1000 + note) */
static int cap_n, cap_clk, cap_step[NCAP], cap_note[NCAP], cap_vel[NCAP];   /* the drum notes out: at which sixteenth, which, how hard */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    midi_count++;
    if (st == 0xF8u)
        cap_clk++;
    else if (bcap && st == 0x92u && d2 && bn_n < NCAP_B) {
        bn_clk[bn_n] = cap_clk;
        bn_note[bn_n] = (int)d1;
        bn_vel[bn_n++] = (int)d2;
        b_on++;
    } else if (bcap && (st == 0x82u || (st == 0x92u && !d2))) {
        if (b_off < NCAP_B)
            boff_clk[b_off] = cap_clk;
        b_off++;
    } else if (st == 0x91u && cap_bells && cap_n < NCAP) {
        cap_step[cap_n] = cap_clk / 6;
        cap_note[cap_n] = 1000 + (int)d1;
        cap_vel[cap_n++] = (int)d2;
    } else if (st == 0x99u && cap_n < NCAP) {
        cap_step[cap_n] = cap_clk / 6;
        cap_note[cap_n] = (int)d1;
        cap_vel[cap_n++] = (int)d2;
    }
}

static uint32_t pat(const char *s)
{
    uint32_t m = 0;
    int i;
    for (i = 0; s[i]; i++)
        if (s[i] == 'x')
            m |= 1u << i;
    return m;
}

static int popcount(uint32_t m)
{
    int c = 0;
    while (m) {
        c += (int)(m & 1u);
        m >>= 1;
    }
    return c;
}

static int32_t buf[2 * 256];
static float peak, sum2;
static int bad;
static void run(float secs)
{
    int blocks = (int)(secs * 44100.0f / 256.0f), b, j;
    for (b = 0; b < blocks; b++) {
        en_render(buf, 256, 2048);
        for (j = 0; j < 512; j++) {
            float x = (float)buf[j] / 8388608.0f;
            if (x != x)
                bad++;
            if (fabsf(x) > peak)
                peak = fabsf(x);
            sum2 += x * x;
        }
    }
}

/* "amb_test --hash P V S CP CV": a fresh engine with param CP (-1: none) at CV, then P (-1: none) at V, S seconds rendered, a hash of the audio */
static int hash_main(int p, int v, int secs, int cp, int cv)
{
    int b2, j;
    uint32_t h = 2166136261u;
    en_init();
    if (cp >= 0)
        en_set(cp, cv);
    if (p >= 0)
        en_set(p, v);
    en_play(1);
    for (b2 = 0; b2 < secs * 44100 / 256; b2++) {
        en_render(buf, 256, 2048);
        for (j = 0; j < 512; j++)
            h = (h ^ (uint32_t)buf[j]) * 16777619u;
    }
    printf("%lu\n", (unsigned long)h);
    return 0;
}

static unsigned long hash_run(const char *self, int p, int v, int secs, int cp, int cv)
{
    char cmd[512];
    unsigned long h = 0;
    FILE *f;
    snprintf(cmd, sizeof cmd, "\"%s\" --hash %d %d %d %d %d", self, p, v, secs, cp, cv);
    f = popen(cmd, "r");
    if (f) {
        if (fscanf(f, "%lu", &h) != 1)
            h = 0;
        pclose(f);
    }
    return h;
}

/* "amb_test --kit SECS P=V ...": a fresh engine, the drums alone (MIDI out on), the settings given, SECS rendered; prints the audio's
 * hash, rms, peak and NaNs, then the drum notes out as step:note:velocity */
static int kit_main(int secs, int n, char **kv)
{
    int b2, j, k;
    uint32_t h = 2166136261u;
    double e = 0.0, pk = 0.0;
    int nan = 0;
    en_init();
    en_set(P_MIDI, 1);
    en_set(P_PAD, 0);
    en_set(P_BELLS, 0);
    en_set(P_BASS, 0);
    en_set(P_PULSE, 100);
    for (k = 0; k < n; k++)
        if (atoi(kv[k]) == 9998)                      /* "9998=1": a new piece begins (en_regrow) */
            en_regrow();
        else if (atoi(kv[k]) == 9997)                      /* "9997=1": the bells' notes caught too */
            cap_bells = atoi(strchr(kv[k], '=') + 1);
        else if (atoi(kv[k]) == 9999)                      /* "9999=1": the stutter held from the start */
            en_stutter(atoi(strchr(kv[k], '=') + 1));
        else
            en_set(atoi(kv[k]), atoi(strchr(kv[k], '=') + 1));
    en_play(1);
    for (b2 = 0; b2 < secs * 44100 / 256; b2++) {
        en_render(buf, 256, 2048);
        for (j = 0; j < 512; j++) {
            double x = (double)buf[j] / 8388608.0;
            h = (h ^ (uint32_t)buf[j]) * 16777619u;
            e += x * x;
            nan += x != x;
            if (fabs(x) > pk)
                pk = fabs(x);
        }
    }
    printf("%lu %g %g %d %d", (unsigned long)h, sqrt(e / (secs * 44100 / 256 * 512.0)), pk, nan, cap_n);
    for (k = 0; k < cap_n; k++)
        printf(" %d:%d:%d", cap_step[k], cap_note[k], cap_vel[k]);
    printf("\n");
    return 0;
}

typedef struct {
    unsigned long hash;
    double rms, peak;
    int nan, n, step[NCAP], note[NCAP], vel[NCAP];
} kit_t;
static kit_t KA, KB, KC;                          /* three results to hold at once */
static const kit_t *kit_run(const char *self, int secs, const char *pairs, kit_t *out)   /* pairs: "130=1 135=4" (setting=value) */
{
    char cmd[1024], *t;
    static char line[NCAP * 12];
    FILE *f;
    int k = 0;
    kit_t *const kit_out_p = out;
    memset(out, 0, sizeof *out);
    snprintf(cmd, sizeof cmd, "\"%s\" --kit %d %s", self, secs, pairs);
    f = popen(cmd, "r");
    if (!f || !fgets(line, sizeof line, f)) {
        if (f)
            pclose(f);
        return kit_out_p;
    }
    pclose(f);
    t = strtok(line, " \n");
    for (; t; t = strtok(0, " \n"), k++) {
        if (k == 0)
            kit_out_p->hash = strtoul(t, 0, 10);
        else if (k == 1)
            kit_out_p->rms = atof(t);
        else if (k == 2)
            kit_out_p->peak = atof(t);
        else if (k == 3)
            kit_out_p->nan = atoi(t);
        else if (k == 4)
            kit_out_p->n = atoi(t);
        else if (k - 5 < NCAP)
            sscanf(t, "%d:%d:%d", &kit_out_p->step[k - 5], &kit_out_p->note[k - 5], &kit_out_p->vel[k - 5]);
    }
    return kit_out_p;
}

/* "amb_test --map": the settings as a markdown table (docs/REMOTE.md's, tools/gen_remote_doc.sh) */
static int map_main(int json)
{
    int p;
    if (json) {                                  /* the editor's table (web/editor/params.json) */
        printf("{\"version\":%d,\"hash\":%u,\"nrecipe\":%d,\"npieces\":%d,\"groups\":[", RC_VERSION, rc_table_hash(), P_NRECIPE, EN_NPIECES);
        for (p = 0; p < RC_NGROUPS; p++)
            printf("%s\"%s\"", p ? "," : "", RC_GROUP_NAME[p]);
        printf("],\"params\":[\n");
        for (p = 0; p < P_NPARAMS; p++) {
            const en_param_t *pi = en_param_info(p);
            printf("%s{\"i\":%d,\"name\":\"%s\",\"group\":%d,\"global\":%d,\"retired\":%d,\"cc\":%d,\"lo\":%d,\"hi\":%d,\"def\":%d}",
                   p ? ",\n" : "", p, pi->name, rc_group(p), rc_global(p), rc_retired(p),
                   rc_cc_of(p) < 0 ? 127 : rc_cc_of(p), pi->lo, pi->hi, pi->def);
        }
        printf("\n],\"pieces\":[\n");              /* the eight recipes, for the editor's simulated device (and its voice library) */
        for (p = 0; p < EN_NPIECES; p++) {
            int q;
            printf("%s{\"name\":\"%s\",\"v\":[", p ? ",\n" : "", en_piece_name(p));
            for (q = 0; q < P_NPARAMS; q++)
                printf("%s%d", q ? "," : "", en_piece_value(p, q));
            printf("]}");
        }
        printf("\n]}\n");
        return 0;
    }
    printf("| # | Setting | Group | Range | Default | CC | NRPN |\n|---|---|---|---|---|---|---|\n");
    for (p = 0; p < P_NPARAMS; p++) {
        const en_param_t *pi = en_param_info(p);
        int cc = rc_cc_of(p);
        char cs[8];
        if (cc >= 0)
            snprintf(cs, sizeof cs, "%d", cc);
        else
            snprintf(cs, sizeof cs, "-");
        printf("| %d | %s | %s | %d..%d | %d | %s | %d/%d |\n", p, pi->name, RC_GROUP_NAME[rc_group(p)], pi->lo, pi->hi, pi->def,
               cs, p >> 7, p & 0x7F);
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *self = argv[0];
    if (argc == 2 && !strcmp(argv[1], "--map"))
        return map_main(0);
    if (argc == 2 && !strcmp(argv[1], "--json"))
        return map_main(1);
    if (argc == 2 && !strcmp(argv[1], "--euclid")) {   /* a hash of every ring the kit can ask for (the editor's JS must make the same) */
        uint32_t h = 2166136261u;
        int k, n, r;
        for (k = 0; k <= 16; k++)
            for (n = 1; n <= 16; n++)
                for (r = 0; r < 16; r++)
                    h = (h ^ en_euclid(k, n, r)) * 16777619u;
        printf("%u\n", h);
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--gen")) {      /* the new patterns for some seeds and machines (the editor's JS must draw the same) */
        static const int M[2][EN_NDRUM] = {{1, 2, 3, 4, 5, 6}, {3, 0, 3, 1, 5, 2}};
        int16_t pr[P_NPARAMS];
        int seed, m, t, k;
        for (seed = 0; seed < 50; seed++)
            for (m = 0; m < 2; m++) {
                for (k = 0; k < P_NPARAMS; k++)
                    pr[k] = en_param_info(k)->def;
                for (t = 0; t < EN_NDRUM; t++)
                    pr[P_TRK(t, DP_MACH)] = (int16_t)M[m][t];
                en_generate(pr, (uint32_t)seed);
                for (t = 0; t < EN_NDRUM; t++)
                    printf(M[m][t] ? "%d,%d,%d;" : "-;", pr[P_TRK(t, DP_STEPS)], pr[P_TRK(t, DP_GHITS)], pr[P_TRK(t, DP_GTURN)]);
                printf("\n");
            }
        return 0;
    }
    if (argc >= 3 && !strcmp(argv[1], "--kit"))
        return kit_main(atoi(argv[2]), argc - 3, argv + 3);
    if (argc == 7 && !strcmp(argv[1], "--hash"))
        return hash_main(atoi(argv[2]), atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), atoi(argv[6]));
    int pcs[4], n, i;
    char name[16];

    /* Euclid: the classic patterns */
    CHECK(en_euclid(3, 8, 0) == pat("x..x..x."), "E(3,8) %x", en_euclid(3, 8, 0));
    CHECK(en_euclid(5, 8, 0) == pat("x.xx.xx."), "E(5,8) %x", en_euclid(5, 8, 0));
    CHECK(en_euclid(4, 16, 0) == pat("x...x...x...x..."), "E(4,16)");
    CHECK(en_euclid(0, 16, 0) == 0, "E(0,16)");
    CHECK(en_euclid(7, 7, 0) == 0x7Fu, "E(7,7)");
    for (i = 0; i <= 12; i++)
        CHECK(popcount(en_euclid(i, 12, 5)) == i, "E(%d,12) has %d hits", i, popcount(en_euclid(i, 12, 5)));
    CHECK(en_euclid(1, 7, 3) == 1u << 3, "rotation");

    /* scales and chords */
    {
        int st[12];
        CHECK(en_scale(EN_MODE_POOL[MODE_DORIAN], st) == 7 && st[2] == 3 && st[6] == 10, "Dorian steps");
        CHECK(en_scale(EN_MODE_POOL[MODE_PENT_MIN], st) == 5, "pentatonic minor has 5");
        CHECK(en_scale(0, st) == 1, "the root is always in");
    }
    n = en_chord_tones(EN_MODE_POOL[MODE_IONIAN], 0, 0, pcs);
    CHECK(n == 4 && pcs[0] == 0 && pcs[1] == 4 && pcs[2] == 7 && pcs[3] == 11, "C Ionian I = Cmaj7");
    CHECK(!strcmp(en_chord_name(pcs, n, name), "CM7"), "name %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_DORIAN], 2, 0, pcs);
    CHECK(!strcmp(en_chord_name(pcs, n, name), "Dm7"), "D Dorian i: %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_DORIAN], 2, 3, pcs);
    CHECK(!strcmp(en_chord_name(pcs, n, name), "G7"), "D Dorian IV: %s", name);
    n = en_chord_tones(EN_MODE_POOL[MODE_PENT_MAJ], 0, 0, pcs);
    CHECK(n == 3, "pentatonic chords have three tones (%d)", n);
    n = en_chord_tones(1u | 1u << 4 | 1u << 7 | 1u << 9, 0, 0, pcs);   /* four notes: no doubled tones */
    CHECK(n == 3 && pcs[0] != pcs[1] && pcs[1] != pcs[2] && pcs[0] != pcs[2], "4-note pool: distinct");
    n = en_chord_tones(1u | 1u << 4 | 1u << 7, 0, 1, pcs);
    CHECK(n == 3, "3-note pool: all three (%d)", n);

    /* voice leading: small moves, in range, no unisons */
    {
        int from[4] = {50, 57, 62, 66}, to[4], cm7[4] = {0, 4, 7, 11}, f7[4] = {5, 9, 0, 4}, tot = 0;
        en_voice_lead(from, cm7, 4, to, 48, 77);
        for (i = 0; i < 4; i++) {
            CHECK(to[i] >= 48 && to[i] <= 77, "range %d", to[i]);
            tot += abs(to[i] - from[i]);
        }
        CHECK(tot <= 8, "Cmaj7 from D-ish: moved %d", tot);
        memcpy(from, to, sizeof from);
        en_voice_lead(from, f7, 4, to, 48, 77);
        tot = 0;
        for (i = 0; i < 4; i++)
            tot += abs(to[i] - from[i]);
        CHECK(tot <= 6, "CM7 -> FM7 moved %d", tot);
        CHECK(to[0] != to[1] && to[1] != to[2] && to[2] != to[3] && to[0] != to[3], "no unisons");
    }

    /* texts */
    {
        char t[12];
        en_param_text(P_DRIFT, 0, t);
        CHECK(!strcmp(t, "20s"), "drift 0: %s", t);
        en_param_text(P_DRIFT, 100, t);
        CHECK(!strcmp(t, "5:00"), "drift 100: %s", t);
        en_param_text(P_ETIME, 3, t);
        CHECK(!strcmp(t, "1 bar"), "etime: %s", t);
        en_param_text(P_BOCT, 1, t);
        CHECK(!strcmp(t, "+1"), "boct: %s", t);
    }

    /* the render: silent at rest, sound when growing, never NaN, bounded */
    en_init();
    run(1.0f);
    CHECK(peak == 0.0f, "silent before play (%f)", (double)peak);
    en_play(1);
    peak = sum2 = 0.0f;
    run(20.0f);
    CHECK(!bad, "NaN in the output");
    CHECK(peak > 0.05f && peak < 0.99f, "peak %f", (double)peak);
    printf("  20 s playing: peak %.3f, rms %.4f, bars %u\n", (double)peak,
           (double)sqrtf(sum2 / (20.0f * 44100.0f * 2.0f)), en_bars / 16u);
    CHECK(en_bars / 16u >= 5u, "the grid ran (%u sixteenths)", en_bars);
    CHECK(en_pad_level > 0.5f, "the pad swelled (%f)", (double)en_pad_level);

    /* the chord drifts: with Drift at its shortest, a few changes in two minutes */
    {
        int changes = 0, last = en_chord_root * 16 + en_chord[0] % 16, k;
        en_set(P_DRIFT, 0);
        for (k = 0; k < 120; k++) {
            int now;
            run(1.0f);
            now = en_chord_root * 16 + en_chord[0] % 16;
            changes += now != last;
            last = now;
        }
        CHECK(changes >= 3, "chord changes in 2 min at Drift 0: %d", changes);
        printf("  chord changes in 2 min: %d\n", changes);
    }

    /* a chord change is heard: within 2 s no sounding voice sings a note outside the new chord */
    {
        int k, i, bad_s = 0, changes = 0, last = -1;
        en_set(P_DRIFT, 0);
        for (k = 0; k < 90 * 4; k++) {
            int sig = en_chord[0] | en_chord[1] << 7 | en_chord[2] << 14 | en_chord[3] << 21;
            static int since = -1;
            run(0.25f);
            if (sig != last) {
                if (last >= 0) {
                    changes++;
                    since = 0;
                }
                last = sig;
            } else if (since >= 0 && ++since == 8) {   /* 2 s after a change */
                uint32_t pcs = 0;
                for (i = 0; i < EN_NPAD; i++)
                    pcs |= 1u << (en_chord[i] % 12);
                for (i = 0; i < EN_NPAD; i++)
                    if (en_pad_amp[i] > 0.05f && !(pcs >> (en_pad_note[i] % 12) & 1u))
                        bad_s++;
                since = -1;
            }
        }
        CHECK(changes >= 3, "chord changes in 90 s at Drift 0: %d", changes);
        CHECK(!bad_s, "%d voices still off the new chord 2 s after a change", bad_s);
    }

    /* the loops evolve: with Evolve at 100, the phrases change */
    {
        int8_t before[EN_NLOOP][EN_LOOP_MAX];
        int diff = 0, l;
        en_set(P_EVOLVE, 100);
        en_set(P_DENSITY, 80);
        memcpy(before, (const void *)en_loop_note, sizeof before);
        run(90.0f);
        for (l = 0; l < EN_NLOOP; l++)
            for (i = 0; i < EN_LOOP_MAX; i++)
                diff += before[l][i] != en_loop_note[l][i];
        CHECK(diff > 0, "the loops evolved");
        for (l = 0; l < EN_NLOOP; l++)
            for (i = EN_LOOP_LEN[l]; i < EN_LOOP_MAX; i++)
                CHECK(en_loop_note[l][i] == -1, "loop %d slot %d past its end", l, i);
    }

    /* freeze: the chord holds */
    {
        int held = en_chord[0] + 128 * en_chord[1], k;
        en_freeze(1);
        for (k = 0; k < 60; k++) {
            run(1.0f);
            CHECK(en_chord[0] + 128 * en_chord[1] == held, "the chord moved while frozen");
        }
        en_freeze(0);
    }

    /* a new key while playing (a piece, the root, the scale): within 3 s no voice still sings the old
     * chord (a voice only takes its note at its next breath otherwise, up to a minute later) */
    {
        int k, stale = 0;
        en_freeze(0);
        en_set(P_ROOT, 6);                       /* a tritone away: nothing in common to hide behind */
        en_pool(EN_MODE_POOL[MODE_LYDIAN]);
        en_regrow();
        run(3.0f);
        for (k = 0; k < EN_NPAD; k++)
            if (en_pad_amp[k] > 0.02f && en_pad_note[k] != en_chord[k]) {
                printf("  voice %d sings %d, the chord has %d (amp %.2f)\n", k, en_pad_note[k], en_chord[k],
                       (double)en_pad_amp[k]);
                stale++;
            }
        CHECK(!stale, "%d voices still in the old key after 3 s", stale);
        en_set(P_ROOT, 2);
    }

    /* a pool change: the chord's tones are in it */
    {
        uint32_t pent = EN_MODE_POOL[MODE_PENT_MIN];
        en_pool(pent);
        run(0.1f);
        for (i = 0; i < 4; i++)
            CHECK(pent >> ((en_chord[i] - 2 + 120) % 12) & 1u, "chord note %d not in the pool", en_chord[i]);
    }

    /* every setting at its extremes: still bounded */
    {
        int p;
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, en_param_info(p)->hi);
        en_set(P_MIDI, 1);
        peak = 0.0f;
        run(30.0f);
        CHECK(!bad && peak < 1.0f, "all at max: peak %f", (double)peak);
        for (p = 0; p < P_NPARAMS; p++)
            en_set(p, en_param_info(p)->lo);
        en_set(P_TEMPO, 30);
        run(10.0f);
        CHECK(!bad, "all at min: NaN");
    }

    /* Bell tone and Bell oct are heard: brighter (zero crossings) and higher with them, bells alone */
    {
        float zc[3];
        int k;
        static const int TONE[3] = {0, 100, 0}, OCT[3] = {0, 0, 2};
        for (k = 0; k < 3; k++) {
            int b2, j;
            long z = 0;
            float prev = 0.0f;
            en_init();
            en_set(P_PAD, 0);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 0);
            en_set(P_ECHO, 0);
            en_set(P_REVERB, 0);
            en_set(P_DENSITY, 100);
            en_set(P_BTONE, TONE[k]);
            en_set(P_BOCT, OCT[k]);
            en_play(1);
            for (b2 = 0; b2 < 20 * 44100 / 256; b2++) {
                en_render(buf, 256, 2048);
                for (j = 0; j < 256; j++) {
                    float x = (float)buf[2 * j];
                    z += (x > 0.0f) != (prev > 0.0f);
                    prev = x;
                }
            }
            zc[k] = (float)z;
        }
        CHECK(zc[1] > 2.5f * zc[0], "Bell tone 100 not brighter: %.0f vs %.0f", (double)zc[1], (double)zc[0]);
        CHECK(zc[2] > 1.8f * zc[0], "Bell oct +2 not higher: %.0f vs %.0f", (double)zc[2], (double)zc[0]);
        en_init();
        en_play(1);
    }

    /* every remote-only setting is heard: 30 s from a fresh process (the engine's state is static, so a fresh
     * process is the one way to get the same garden twice) at its default and at each end must differ */
    {
        int p, k;
        unsigned long again, first = hash_run(self, -1, 0, 30, -1, 0);
        again = hash_run(self, -1, 0, 30, -1, 0);
        CHECK(first == again && first, "two fresh renders differ: the test cannot tell a setting's effect");
        for (p = P_NRECIPE; p < P_CTLCH; p++) {      /* (the control channel and CC out are heard by the computer, not the ear) */
            if (rc_retired(p))                        /* the kit's tracks have their own (below) */
                continue;
            /* some are heard only in a setting's company: the bass's release when it sits a chord out (long),
             * the modulator ratios only where Bell tone picks them (the first at 0, the last at 100), the pad's two colours'
             * own settings only in that colour */
            int heard = 0, secs = p == P_BREL ? 150 : 30, cp = -1, cv = 0;
            int slow = p == P_GBREST || (p >= P_CW0 && p <= P_CW0 + 6);
            unsigned long base;
            if (p == P_RAT0 || p == P_RAT0 + 4) {
                cp = P_BTONE;
                cv = p == P_RAT0 ? 0 : 100;
            } else if (p >= P_PQ1 && p <= P_PSINE) {      /* the formants and the waveform are Voices' (Pad tone 1) */
                cp = P_PADTONE;
                cv = 1;
            } else if (p >= P_RIDX0 && p <= P_RH2) {      /* and the index is the Rhodes' */
                cp = P_PADTONE;
                cv = 0;
            }
            if (slow) {                                   /* the chord's choices: many changes (Drift 0), the 7-note Dorian */
                secs = 300;
                cp = P_DRIFT;
                cv = 0;
            }
            base = hash_run(self, -1, 0, secs, cp, cv);
            for (k = 0; k < 2; k++)
                heard |= hash_run(self, p, k ? en_param_info(p)->hi : en_param_info(p)->lo, secs, cp, cv) != base;
            CHECK(heard, "%s (param %d) changes nothing at either end", en_param_info(p)->name, p);
        }
    }

    /* the remote protocol: the CC map is one to one, a value goes to a CC and back, an NRPN needs all its parts */
    {
        int p, cc, ncc = 0, bad_map = 0, bad_val = 0;
        rc_nrpn_t nr;
        int np, nv;
        for (p = 0; p < P_NPARAMS; p++) {
            cc = rc_cc_of(p);
            if (cc >= 0) {
                ncc++;
                bad_map += rc_param_of_cc(cc) != p;
            }
            if (cc >= 0) {
                int lo = en_param_info(p)->lo, hi = en_param_info(p)->hi, v;
                for (v = lo; v <= hi; v += (hi - lo) / 40 + 1)
                    bad_val += rc_value_of_cc(p, rc_cc_of_value(p, v)) < lo || rc_cc_of_value(p, v) > 127;
                bad_val += rc_value_of_cc(p, 0) != lo || rc_value_of_cc(p, 127) != hi;
            }
        }
        CHECK(ncc == 73, "73 free CCs, %d settings have one", ncc);
        CHECK(!bad_map, "%d settings whose CC maps to another", bad_map);
        CHECK(!bad_val, "%d values that leave their range through a CC", bad_val);
        CHECK(rc_param_of_cc(7) < 0 && rc_param_of_cc(64) < 0 && rc_param_of_cc(120) < 0, "reserved CCs are free");
        memset(&nr, 0, sizeof nr);
        CHECK(!rc_nrpn_cc(&nr, 6, 5, &np, &nv), "data entry with no NRPN selected took a setting");
        rc_nrpn_cc(&nr, 99, 0, &np, &nv);
        CHECK(!rc_nrpn_cc(&nr, 6, 5, &np, &nv), "data entry with half an NRPN took a setting");
        rc_nrpn_cc(&nr, 98, P_KDECAY, &np, &nv);
        CHECK(rc_nrpn_cc(&nr, 6, 5, &np, &nv) && np == P_KDECAY && nv == 50 + 5 * 128, "NRPN msb: %d %d", np, nv);
        CHECK(rc_nrpn_cc(&nr, 38, 10, &np, &nv) && nv == 50 + 650, "NRPN lsb: %d", nv);
        rc_nrpn_cc(&nr, 101, 0, &np, &nv);
        CHECK(!rc_nrpn_cc(&nr, 6, 5, &np, &nv), "an RPN's data entry took a setting");
        rc_nrpn_cc(&nr, 99, 2, &np, &nv);                /* the third bank: 256 + */
        rc_nrpn_cc(&nr, 98, 3, &np, &nv);
        CHECK(rc_nrpn_cc(&nr, 6, 0, &np, &nv) && np == 259 && nv == en_param_info(np)->lo, "NRPN in the third bank: %d", np);
        rc_nrpn_cc(&nr, 99, 2, &np, &nv);
        rc_nrpn_cc(&nr, 98, 120, &np, &nv);
        CHECK(!rc_nrpn_cc(&nr, 6, 0, &np, &nv), "a setting past the last was taken");
        rc_nrpn_cc(&nr, 99, 3, &np, &nv);
        rc_nrpn_cc(&nr, 98, 0, &np, &nv);
        CHECK(!rc_nrpn_cc(&nr, 6, 0, &np, &nv), "a fourth bank was taken");
    }
    {   /* SysEx: every setting's INFO says what the table does; GET carries the values; bad frames are refused */
        static uint8_t o[RC_MAX + 8];
        static rc_sets_t sets;
        static int16_t cur[P_NPARAMS];
        uint32_t n;
        int p, bad = 0;
        for (p = 0; p < P_NPARAMS; p++) {
            uint8_t q[6] = {0x7D, 0x41, 0x02, 0, 0, 0};
            const en_param_t *pi = en_param_info(p);
            int k;
            q[3] = (uint8_t)(p >> 7);
            q[4] = (uint8_t)(p & 0x7F);
            cur[p] = (int16_t)pi->def;
            if (!rc_sysex(q, 5, cur, o, &n, &sets) || o[3] != 0x02 || rc_get3(o + 9) != pi->lo || rc_get3(o + 12) != pi->hi ||
                rc_get3(o + 15) != pi->def || o[n - 1] != 0xF7)
                bad++;
            for (k = 0; pi->name[k] && k < 15; k++)
                bad += o[18 + k] != (uint8_t)pi->name[k];
            bad += (int)n != 19 + k;
        }
        CHECK(!bad, "%d settings whose INFO is not the table's", bad);
        {
            uint8_t g[3] = {0x7D, 0x41, 0x03}, g2[7] = {0x7D, 0x41, 0x03, 0, 0, 0, 0};
            int cnt = P_NPARAMS < RC_GET_MAX ? P_NPARAMS : RC_GET_MAX, first = P_NPARAMS > 100 ? 100 : 0;
            cur[P_KDECAY] = 2000;
            cur[P_TUNE] = -50;
            CHECK(rc_sysex(g, 3, cur, o, &n, &sets) && (int)n == 4 + 4 + 3 * cnt + 1 && rc_get2(o + 4) == 0 && rc_get2(o + 6) == cnt,
                  "GET length %u", n);
            CHECK(rc_get3(o + 8 + 3 * P_KDECAY) == 2000 && rc_get3(o + 8 + 3 * P_TUNE) == -50, "GET values");
            g2[3] = (uint8_t)(first >> 7), g2[4] = (uint8_t)(first & 0x7F);             /* from `first`, as many as it can */
            g2[5] = 1, g2[6] = 0;                                                       /* 128 asked for */
            cnt = P_NPARAMS - first < RC_GET_MAX ? P_NPARAMS - first : RC_GET_MAX;
            cur[first + cnt - 1] = 321;
            CHECK(rc_sysex(g2, 7, cur, o, &n, &sets) && rc_get2(o + 4) == first && rc_get2(o + 6) == cnt &&
                      rc_get3(o + 8 + 3 * (cnt - 1)) == 321,
                  "GET of a range: %d from %d", rc_get2(o + 6), rc_get2(o + 4));
            g2[3] = 3, g2[4] = 0;                                                       /* from past the last: none */
            CHECK(rc_sysex(g2, 7, cur, o, &n, &sets) && rc_get2(o + 4) == P_NPARAMS && rc_get2(o + 6) == 0 && o[n - 1] == 0xF7,
                  "GET from past the end");
        }
        {
            uint8_t s1[8] = {0x7D, 0x41, 0x04, 0, 1, 0, 0, 0};          /* SET of one, but the frame stops short */
            uint8_t s2[3] = {0x7D, 0x42, 0x01};                         /* not ours */
            CHECK(rc_sysex(s1, 8, cur, o, &n, &sets) && o[3] == 0x7F && o[4] == 2 && sets.n == 0, "a short SET is refused");
            CHECK(!rc_sysex(s2, 3, cur, o, &n, &sets) && n == 0, "another's frame was taken");
        }
    }

    /* mutes: each layer alone is heard, then silent a moment after its mute, and heard again after the unmute */
    {
        static const int LVL[4] = {P_PAD, P_BELLS, P_BASS, P_PULSE}, MUTE[4] = {P_MPAD, P_MBELLS, P_MBASS, P_MPULSE};
        int l, k;
        float heard;
        for (l = 0; l < 4; l++) {
            for (i = 0; i < P_NPARAMS; i++)
                en_set(i, en_param_info(i)->def);
            for (k = 0; k < 4; k++)
                en_set(LVL[k], k == l ? 100 : 0);
            en_set(P_HITS, 100);
            en_play(1);
            sum2 = 0.0f;
            run(60.0f);
            heard = sum2;
            CHECK(heard > 1e-3f, "layer %d is heard alone (%g)", l, (double)heard);
            en_set(MUTE[l], 1);
            run(0.5f);                                   /* the ramp, and what is still ringing */
            run(8.0f);
            sum2 = 0.0f;
            run(20.0f);
            CHECK(sum2 < heard * 1e-3f, "layer %d muted is silent (%g of %g)", l, (double)sum2, (double)heard);
            en_set(MUTE[l], 0);
            run(5.0f);
            sum2 = 0.0f;
            run(60.0f);
            CHECK(sum2 > heard * 0.05f, "layer %d unmuted is heard again (%g of %g)", l, (double)sum2, (double)heard);
            en_set(MUTE[l], 0);
            en_play(0);
            run(40.0f);
        }
    }

    /* the drum kit: the drawn patterns play as drawn (lengths, accents), each machine is heard and answers its settings,
     * a hit can cut another track short, the retired settings do nothing, and the editor's audition plays */
    {
        char a[1024];
        const kit_t *r, *r0 = &KB, *r1 = &KC;
        int k, m, bad_step, bad_note, nacc = 0, nplain = 0, accsum = 0, plainsum = 0;
#define TK(t, k) P_TRK(t, k)
        snprintf(a, sizeof a, "%d=1 %d=0 %d=0 %d=1 %d=0", P_DMODE, TK(1, DP_MACH), TK(2, DP_MACH), TK(0, DP_HLO), TK(0, DP_HHI));
        r = kit_run(self, 30, a, &KA);                    /* drawn: the kick on step 1 of 16 */
        for (k = 0, bad_step = bad_note = 0; k < r->n; k++) {
            bad_step += r->step[k] % 16 != 0;
            bad_note += r->note[k] != 36;
        }
        CHECK(r->n >= 7 && !bad_step && !bad_note, "drawn kick on step 1: %d hits, %d off the step, %d not the kick", r->n, bad_step, bad_note);
        snprintf(a, sizeof a, "%d=1 %d=0 %d=0 %d=1 %d=0 %d=5", P_DMODE, TK(1, DP_MACH), TK(2, DP_MACH), TK(0, DP_HLO), TK(0, DP_HHI), TK(0, DP_STEPS));
        r = kit_run(self, 30, a, &KA);                    /* a track of 5 steps: a hit every 5 sixteenths */
        for (k = 0, bad_step = 0; k < r->n; k++)
            bad_step += r->step[k] % 5 != 0;
        CHECK(r->n >= 25 && !bad_step, "5 steps: %d hits, %d off the grid of 5", r->n, bad_step);
        snprintf(a, sizeof a, "%d=1 %d=0 %d=0 %d=3 %d=0 %d=1", P_DMODE, TK(1, DP_MACH), TK(2, DP_MACH), TK(0, DP_HLO), TK(0, DP_HHI), TK(0, DP_ALO));
        r = kit_run(self, 60, a, &KA);                    /* steps 1 and 2 hit, step 1 accented */
        for (k = 0; k < r->n; k++) {
            if (r->step[k] % 16 == 0)
                accsum += r->vel[k], nacc++;
            else if (r->step[k] % 16 == 1)
                plainsum += r->vel[k], nplain++;
        }
        CHECK(nacc >= 10 && nplain >= 10 && accsum / nacc > plainsum / nplain + 15, "accent: %d hits at %d, %d plain at %d", nacc,
              nacc ? accsum / nacc : 0, nplain, nplain ? plainsum / nplain : 0);
        snprintf(a, sizeof a, "%d=1 %d=0", P_DMODE, P_HITS);
        r0 = kit_run(self, 20, a, &KB);
        snprintf(a, sizeof a, "%d=1 %d=100", P_DMODE, P_HITS);
        r1 = kit_run(self, 20, a, &KC);
        CHECK(r0->n > 0 && r0->hash == r1->hash, "drawn patterns follow Hits (%d notes)", r0->n);
        snprintf(a, sizeof a, "%d=0 %d=100", P_DMODE, P_HITS);
        r = kit_run(self, 30, a, &KA);                    /* generated: the thump and the hats, as ever */
        for (k = 0, bad_note = 0; k < r->n; k++)
            bad_note += r->note[k] != 36 && r->note[k] != 42 && r->note[k] != 46;
        CHECK(r->n > 20 && !bad_note, "generated drums: %d notes, %d not the thump or hats", r->n, bad_note);

        /* a drum track muted plays nothing (the others go on), stuttering or not */
        {
            int ks, c36 = 0, c_other = 0;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=1 9999=1", P_DMODE, P_HITS, P_DMUTE);
            r = kit_run(self, 12, a, &KA);
            for (ks = 0; ks < r->n; ks++) {
                c36 += r->note[ks] == 36;
                c_other += r->note[ks] != 36;
            }
            CHECK(c36 == 0 && c_other > 10, "a muted track plays nothing: %d notes from it, %d from the others", c36, c_other);
        }

        /* the stutter: held, the tracks that are on repeat their hits (more notes, each from a track that is on, within the step's
         * length), each to its own degree; the volume stays in bounds; not held, the patterns are as they were */
        {
            int n0, n1, n2, bad_note = 0, ks, hit[128] = {0};
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0", P_DMODE, P_HITS, P_DVARY);
            r0 = kit_run(self, 20, a, &KA);
            n0 = r0->n;
            snprintf(a + strlen(a), sizeof a - strlen(a), " 9999=1");
            r1 = kit_run(self, 20, a, &KB);
            n1 = r1->n;
            for (ks = 0; ks < r1->n; ks++) {
                bad_note += r1->note[ks] != 36 && r1->note[ks] != 42 && r1->note[ks] != 46;
                hit[r1->note[ks] & 127]++;
            }
            CHECK(n1 > n0 * 3 / 2 && !bad_note && !r1->nan && r1->peak < 1.0, "stutter: %d notes against %d, %d not from a track that is on, peak %g", n1, n0, bad_note, r1->peak);
            CHECK(hit[36] > 0 && hit[42] > 0 && hit[46] > 0, "stutter: every track that is on joins in (%d, %d, %d)", hit[36], hit[42], hit[46]);
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 9999=0", P_DMODE, P_HITS, P_DVARY);
            n2 = kit_run(self, 20, a, &KC)->n;
            CHECK(n2 == n0, "stutter off plays the patterns as ever (%d notes, %d)", n2, n0);
        }

        /* the auto stutter: Every 1 bar, Length 1/4, Random 0: the last quarter of every bar stutters (more notes there, the rest as they were);
         * Chance 0 and Auto stutter off play the patterns as ever; Length 1 bar is the stutter held all the time */
        {
            int n_off, early_off = 0, late_off = 0, early = 0, late = 0, ks, nfull;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120", P_DMODE, P_HITS, P_DVARY, P_TEMPO);
            r0 = kit_run(self, 20, a, &KA);
            n_off = r0->n;
            for (ks = 0; ks < r0->n; ks++)
                if (r0->step[ks] % 16 == 0)
                    continue;                          /* (the step after the last: a late hit or a repeat can spill into it) */
                else if (r0->step[ks] % 16 < 12)
                    early_off++;
                else
                    late_off++;
            snprintf(a + strlen(a), sizeof a - strlen(a), " %d=1 %d=1 %d=100 %d=2 %d=0", P_ASTUT, P_AEVERY, P_ACHANCE, P_ALEN, P_ARAND);
            r1 = kit_run(self, 20, a, &KB);
            for (ks = 0; ks < r1->n; ks++)
                if (r1->step[ks] % 16 == 0)
                    continue;
                else if (r1->step[ks] % 16 < 12)
                    early++;
                else
                    late++;
            CHECK(!r1->nan && r1->peak < 1.0 && late > late_off + 4 && early <= early_off + 4 && early >= early_off - 4,
                  "auto stutter: the last quarter of the bar stutters (%d notes there against %d, %d between the first step and the stutter against %d)", late, late_off, early, early_off);
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=1 %d=1 %d=0 %d=2 %d=0", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_ASTUT, P_AEVERY, P_ACHANCE, P_ALEN, P_ARAND);
            CHECK(kit_run(self, 20, a, &KC)->n == n_off, "auto stutter: Chance 0 never comes (%d notes, %d)", KC.n, n_off);
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=0 %d=1 %d=100 %d=2 %d=0", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_ASTUT, P_AEVERY, P_ACHANCE, P_ALEN, P_ARAND);
            CHECK(kit_run(self, 20, a, &KC)->n == n_off, "auto stutter off plays the patterns as ever (%d notes, %d)", KC.n, n_off);
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=1 %d=1 %d=100 %d=4 %d=0", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_ASTUT, P_AEVERY, P_ACHANCE, P_ALEN, P_ARAND);
            nfull = kit_run(self, 20, a, &KC)->n;
            CHECK(nfull > n_off * 3 / 2 && nfull > r1->n, "auto stutter: a whole bar of it is more than the last quarter (%d, %d, %d without)", nfull, r1->n, n_off);
        }

        /* drop-outs: with Drop drums all and 100 % a bar, tracks drop out (fewer notes, some still play); at 0 the drums play as ever */
        {
            int n_off, n_drop, n_zero;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120", P_DMODE, P_HITS, P_DVARY, P_TEMPO);
            n_off = kit_run(self, 30, a, &KA)->n;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=100 %d=2 %d=0 %d=0 %d=63", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_DROP, P_DRLEN, P_DRRND, P_DRLAY, P_DRDRM);
            n_drop = kit_run(self, 30, a, &KB)->n;
            CHECK(n_drop > n_off / 4 && n_drop < n_off * 9 / 10 && !KB.nan, "drop-outs: the drum tracks drop out for a while (%d notes against %d)", n_drop, n_off);
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=0 %d=2 %d=0 %d=0 %d=63", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_DROP, P_DRLEN, P_DRRND, P_DRLAY, P_DRDRM);
            n_zero = kit_run(self, 30, a, &KC)->n;
            CHECK(n_zero == n_off, "drop-outs at 0: the drums play as ever (%d notes, %d)", n_zero, n_off);
        }

        /* a new piece comes in gradually: with Fade in 4 bars the drums are quiet in the first bar and full later; with 0, no different */
        {
            int e0, e1, l0, l1;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=4 9998=1", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_ENTER);
            r = kit_run(self, 24, a, &KA);
            for (k = 0, e0 = l0 = 0; k < r->n; k++) {
                e0 += r->step[k] < 16;
                l0 += r->step[k] >= 100 && r->step[k] < 116;
            }
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=0 9998=1", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_ENTER);
            r = kit_run(self, 24, a, &KB);
            for (k = 0, e1 = l1 = 0; k < r->n; k++) {
                e1 += r->step[k] < 16;
                l1 += r->step[k] >= 100 && r->step[k] < 116;
            }
            CHECK(l0 >= 4 && e0 * 2 < l0 && e1 * 2 > l1, "fade in: %d notes in the first bar and %d later (fade off: %d and %d)", e0, l0, e1, l1);
        }


        /* Drum wait and Drum stagger: the first track comes in after the wait, each next one a stagger later (Auto follows Fade in) */
        {
            int first[128], seen[3] = {0, 0, 0}, nf = 0, f0 = 0;
            (void)f0;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=0 %d=1 %d=2 9998=1", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_ENTER, P_DWAIT, P_DSTAG);
            r = kit_run(self, 30, a, &KA);
            memset(first, 0, sizeof first);
            for (k = 0; k < r->n; k++) {
                const int idx = r->note[k] == 36 ? 0 : r->note[k] == 42 ? 1 : r->note[k] == 46 ? 2 : -1;
                if (idx >= 0 && !seen[idx]) {
                    seen[idx] = 1;
                    first[nf++] = r->step[k];
                }
            }
            for (k = 0; k < nf; k++)
                for (m = k + 1; m < nf; m++)
                    if (first[m] < first[k]) {
                        int t = first[k];
                        first[k] = first[m];
                        first[m] = t;
                    }
            CHECK(nf == 3 && first[0] >= 15 && first[1] >= 47 && first[2] >= 79,
                  "drum wait 1 bar, stagger 2: the tracks begin at step %d, %d, %d (not before 16, 48, 80)", first[0], first[1], first[2]);
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=120 %d=0 9998=1", P_DMODE, P_HITS, P_DVARY, P_TEMPO, P_ENTER);
            r = kit_run(self, 30, a, &KB);
            CHECK(r->n > 0 && r->step[0] < 4, "drum wait Auto with Fade in off: the drums begin at once (step %d)", r->n ? r->step[0] : -1);
        }

        /* the stutter per part: the drum tracks it is off for play as written; the bells re-strike only when Stutter bells is on; the pad and
         * the bass are chopped (quieter) only when theirs is on */
        {
            int c0[3] = {0, 0, 0}, c1[3] = {0, 0, 0}, cb[3] = {0, 0, 0}, b0, b1, b2;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 9999=1", P_DMODE, P_HITS, P_DVARY);
            r = kit_run(self, 20, a, &KA);
            for (k = 0; k < r->n; k++)
                c0[r->note[k] == 36 ? 0 : r->note[k] == 42 ? 1 : 2]++;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=1 9999=1", P_DMODE, P_HITS, P_DVARY, P_STDRUMS);
            r = kit_run(self, 20, a, &KB);
            for (k = 0; k < r->n; k++)
                c1[r->note[k] == 36 ? 0 : r->note[k] == 42 ? 1 : 2]++;
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0", P_DMODE, P_HITS, P_DVARY);
            r = kit_run(self, 20, a, &KC);
            for (k = 0; k < r->n; k++)
                cb[r->note[k] == 36 ? 0 : r->note[k] == 42 ? 1 : 2]++;
            CHECK(c1[0] > cb[0] + 3 && c1[1] == cb[1] && c1[2] == cb[2] && c0[1] > cb[1] + 3,
                  "stutter on track 1 only: its notes %d (%d played, %d with all), the others %d and %d as played (%d and %d)", c1[0], cb[0], c0[0], c1[1], c1[2], cb[1], cb[2]);
            snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=0 9999=1", P_DMODE, P_HITS, P_DVARY, P_STDRUMS);
            CHECK(kit_run(self, 20, a, &KA)->n == r->n, "stutter on no track: the drums play as written (%d notes against %d)", KA.n, r->n);
            snprintf(a, sizeof a, "%d=70 %d=0 %d=0 9997=1 %d=0", P_BELLS, P_PULSE, P_DENSITY, P_STBELLS);
            r = kit_run(self, 40, a, &KA);
            for (k = 0, b0 = 0; k < r->n; k++)
                b0 += r->note[k] >= 1000;
            snprintf(a, sizeof a, "%d=70 %d=0 %d=0 9997=1 %d=0 9999=1", P_BELLS, P_PULSE, P_DENSITY, P_STBELLS);
            r = kit_run(self, 40, a, &KB);
            for (k = 0, b1 = 0; k < r->n; k++)
                b1 += r->note[k] >= 1000;
            snprintf(a, sizeof a, "%d=70 %d=0 %d=0 9997=1 %d=1 9999=1", P_BELLS, P_PULSE, P_DENSITY, P_STBELLS);
            r = kit_run(self, 40, a, &KC);
            for (k = 0, b2 = 0; k < r->n; k++)
                b2 += r->note[k] >= 1000;
            CHECK(b1 <= b0 + 3 && b2 > 3 * b1 + 8, "stutter on the bells: %d notes without it on (%d with the stutter held and Stutter bells off), %d with it on", b0, b1, b2);
            snprintf(a, sizeof a, "%d=70 %d=0 %d=0 %d=0 %d=3 9999=1", P_PAD, P_PULSE, P_BELLS, P_BASS, P_STRATE);
            r0 = kit_run(self, 20, a, &KA);
            snprintf(a, sizeof a, "%d=70 %d=0 %d=0 %d=0 %d=3 %d=1 %d=100 %d=0 9999=1", P_PAD, P_PULSE, P_BELLS, P_BASS, P_STRATE, P_STPAD, P_STDEPTH, P_STBUILD);
            r = kit_run(self, 20, a, &KB);
            CHECK(r0->rms > 1e-4 && r->rms < r0->rms * 0.93 && !r->nan && r->peak < 1.0, "stutter on the pad: rms %g against %g without", r->rms, r0->rms);
            snprintf(a, sizeof a, "%d=0 %d=0 %d=0 %d=70 %d=3 9999=1", P_PAD, P_PULSE, P_BELLS, P_BASS, P_STRATE);
            r0 = kit_run(self, 20, a, &KA);
            snprintf(a, sizeof a, "%d=0 %d=0 %d=0 %d=70 %d=3 %d=1 %d=100 %d=0 9999=1", P_PAD, P_PULSE, P_BELLS, P_BASS, P_STRATE, P_STBASS, P_STDEPTH, P_STBUILD);
            r = kit_run(self, 20, a, &KB);
            CHECK(r0->rms > 1e-4 && r->rms < r0->rms * 0.93 && !r->nan && r->peak < 1.0, "stutter on the bass: rms %g against %g without", r->rms, r0->rms);
        }


        /* the newer sound settings are each heard, at the end that is not their default (some only in a companion's company), and keep the
         * sound in bounds; at their defaults they change nothing (the same hash as the garden alone: two fresh renders agree above) */
        {
            static const struct { int p, v, cp, cv; const char *what; } NEW[] = {
                {P_PVOWA, 5, P_PADTONE, 1, "vowel from"}, {P_PVOWB, 0, P_PADTONE, 1, "vowel to"}, {P_PVIB, 40, -1, 0, "vibrato"},
                {P_PVIBR, 80, P_PVIB, 30, "vibrato rate"}, {P_BWAVE, 2, -1, 0, "bass saw"}, {P_BWAVE, 3, -1, 0, "bass square"},
                {P_BWAVE, 1, -1, 0, "bass triangle"}, {P_BCUT, 20, -1, 0, "bass cutoff"}, {P_BRES, 100, P_BCUT, 40, "bass resonance"},
                {P_BFENV, 100, -1, 0, "bass filter env"}, {P_BDRIVE, 100, -1, 0, "bass drive"}, {P_B3LVL, 100, -1, 0, "op 3 level"},
                {P_B3RAT, 100, P_B3LVL, 60, "op 3 ratio"}, {P_BNOISE, 100, -1, 0, "strike noise"}};
            unsigned long base = hash_run(self, -1, 0, 40, -1, 0);
            unsigned i;
            for (i = 0; i < sizeof NEW / sizeof NEW[0]; i++) {
                unsigned long b = NEW[i].cp >= 0 ? hash_run(self, -1, 0, 40, NEW[i].cp, NEW[i].cv) : base;
                unsigned long h = hash_run(self, NEW[i].p, NEW[i].v, 40, NEW[i].cp, NEW[i].cv);
                CHECK(b && h && h != b, "%s changes the sound", NEW[i].what);
            }
            for (i = 0; i < 3; i++) {                     /* a drum track's tone (low-pass, high-pass) and crush */
                static const int V[3][2] = {{P_DFX, -100}, {P_DFX, 100}, {P_DFX + 1, 100}};
                snprintf(a, sizeof a, "%d=0 %d=100 %d=0 %d=%d", P_DMODE, P_HITS, P_DVARY, V[i][0], V[i][1]);
                r = kit_run(self, 12, a, &KB);
                snprintf(a, sizeof a, "%d=0 %d=100 %d=0", P_DMODE, P_HITS, P_DVARY);
                r0 = kit_run(self, 12, a, &KA);
                CHECK(r->hash != r0->hash && !r->nan && r->peak < 1.0 && r->n == r0->n, "track filter/crush %d at %d: heard (peak %g, %d notes against %d)", V[i][0], V[i][1], r->peak, r->n, r0->n);
            }
        }

        /* each machine on track 4: heard, bounded, and every setting that means something to it changes the sound */
        {
            static const char *const MN[DM_N] = {"off", "kick", "snare", "metal", "fm", "tone", "noise"};
            static const int USES[DM_N][8] = {{-1}, {DP_PITCH, DP_DECAY, DP_SWEEP, DP_SWEEPT, DP_COLOUR, DP_SHAPE, -1},
                                              {DP_PITCH, DP_DECAY, DP_SWEEP, DP_SWEEPT, DP_COLOUR, DP_SHAPE, DP_TONE, -1},
                                              {DP_PITCH, DP_DECAY, DP_COLOUR, DP_SHAPE, DP_TONE, -1},
                                              {DP_PITCH, DP_DECAY, DP_SWEEP, DP_SWEEPT, DP_COLOUR, DP_SHAPE, -1},
                                              {DP_PITCH, DP_DECAY, DP_SWEEP, DP_SWEEPT, DP_COLOUR, DP_SHAPE, -1},
                                              {DP_DECAY, DP_COLOUR, DP_SHAPE, DP_TONE, -1}};
            char base[512];
            (void)0;
            for (m = DM_KICK; m < DM_N; m++) {
                snprintf(base, sizeof base, "%d=1 %d=0 %d=0 %d=0 %d=%d %d=1 %d=0 %d=100 %d=100", P_DMODE, TK(0, DP_MACH), TK(1, DP_MACH),
                         TK(2, DP_MACH), TK(3, DP_MACH), m, TK(3, DP_HLO), TK(3, DP_HHI), TK(3, DP_LEVEL), P_PULSE);
                r0 = kit_run(self, 8, base, &KB);
                CHECK(r0->n >= 2 && r0->rms > 1e-4 && r0->peak < 1.0 && !r0->nan && r0->note[0] == 38,
                      "machine %s: %d hits, rms %g, peak %g, %d NaN", MN[m], r0->n, r0->rms, r0->peak, r0->nan);
                for (k = 0; USES[m][k] >= 0; k++) {
                    const en_param_t *pi = en_param_info(TK(3, USES[m][k]));
                    unsigned long h0 = r0->hash;
                    int lo = pi->lo < 0 ? 0 : pi->lo, heard = 0;
                    for (bad_step = 0; bad_step < 2; bad_step++) {
                        snprintf(a, sizeof a, "%s %d=%d", base, TK(3, USES[m][k]), bad_step ? pi->hi : lo);
                        heard |= kit_run(self, 8, a, &KC)->hash != h0;
                    }
                    CHECK(heard, "machine %s: %s changes nothing at either end", MN[m], pi->name);
                }
            }
            snprintf(a, sizeof a, "%s %d=0", base, TK(3, DP_LEVEL));
            CHECK(kit_run(self, 8, a, &KC)->rms < 1e-6, "a track at level 0 is heard");
        }

        /* a closed hat shuts the open one: T2 (step 4) chokes T3 (step 1, a long open hat) */
        snprintf(a, sizeof a, "%d=1 %d=0 %d=1 %d=0 %d=8 %d=0 %d=3000 %d=16 %d=16 %d=0 %d=200", P_DMODE, TK(0, DP_MACH), TK(2, DP_HLO),
                 TK(2, DP_HHI), TK(1, DP_HLO), TK(1, DP_HHI), TK(2, DP_DECAY), TK(1, DP_STEPS), TK(2, DP_STEPS), TK(1, DP_LEVEL), TK(2, DP_LEVEL));
        r1 = kit_run(self, 10, a, &KC);
        snprintf(a + strlen(a), sizeof a - strlen(a), " %d=0", TK(1, DP_CHOKES));
        r0 = kit_run(self, 10, a, &KB);
        CHECK(r0->rms > 0 && r1->rms < r0->rms * 0.99 && r1->hash != r0->hash, "a closed hat chokes the open one: rms %g with, %g without", r1->rms, r0->rms);

        /* the retired settings are ignored (their values live on in a save, and become the tracks'; see project.c) */
        r0 = kit_run(self, 20, "", &KB);
        snprintf(a, sizeof a, "%d=2000 %d=0 %d=100 %d=10 %d=200", P_KDECAY, P_KLVL, P_HMETAL, P_HNOISE, P_KDROP);
        r1 = kit_run(self, 20, a, &KC);
        CHECK(r0->hash && r0->hash == r1->hash, "the retired settings changed the sound");

        /* the audition: a hit with the engine stopped */
        for (k = 0; k < P_NPARAMS; k++)
            en_set(k, en_param_info(k)->def);
        en_play(0);
        run(20.0f);
        sum2 = 0.0f;
        run(0.3f);
        CHECK(sum2 < 1e-9f, "not silent before the audition (%g)", (double)sum2);
        en_trigger(0, 100);
        sum2 = 0.0f;
        run(0.5f);
        CHECK(sum2 > 1e-5f, "the audition plays a hit (%g)", (double)sum2);
        {
            static uint8_t o[RC_MAX + 8];
            static rc_sets_t sets;
            static int16_t cur[P_NPARAMS];
            uint8_t t1[5] = {0x7D, 0x41, 0x05, 3, 90}, t2[5] = {0x7D, 0x41, 0x05, 9, 90};
            uint32_t n;
            CHECK(rc_sysex(t1, 5, cur, o, &n, &sets) && sets.trig == 3 && sets.trig_vel == 90 && o[3] == 0x05 && o[4] == 3 && n == 6, "TRIG");
            CHECK(rc_sysex(t2, 5, cur, o, &n, &sets) && sets.trig == -1 && o[3] == 0x7F && o[4] == 3, "TRIG of a track that is not there");
        }
    }

    /* the drums' own life: a new set of patterns (en_generate) is repeatable and fits each machine, a track turned on plays,
     * Hits 0 plays the drawn patterns, Vary 0 holds the patterns still and Vary 100 moves them, within bounds */
    {
        int16_t a[P_NPARAMS], b[P_NPARAMS];
        int k, d, bar, moved, bad;
        uint32_t first[EN_NDRUM];
        for (k = 0; k < P_NPARAMS; k++)
            a[k] = en_param_info(k)->def;
        a[P_TRK(3, DP_MACH)] = DM_FM;
        a[P_TRK(4, DP_MACH)] = DM_NOISE;              /* track 6 stays off */
        memcpy(b, a, sizeof a);
        en_generate(a, 7);
        en_generate(b, 7);
        CHECK(!memcmp(a, b, sizeof a), "en_generate: the same seed gives the same patterns");
        en_generate(b, 8);
        CHECK(memcmp(a, b, sizeof a), "en_generate: another seed gives other patterns");
        for (d = 0, bad = 0; d < EN_NDRUM; d++) {
            const int n = a[P_TRK(d, DP_STEPS)], g = a[P_TRK(d, DP_GHITS)];
            if (a[P_TRK(d, DP_MACH)] == DM_OFF)
                bad += n != 16 || g != en_param_info(P_TRK(d, DP_GHITS))->def;
            else
                bad += n < 3 || n > 16 || g < 1 || g > n || a[P_TRK(d, DP_GTURN)] >= n;
        }
        CHECK(!bad, "en_generate: %d tracks out of their ranges (off tracks are left alone)", bad);
        a[P_TRK(5, DP_MACH)] = DM_TONE;
        a[P_TRK(5, DP_GHITS)] = 0;
        CHECK(en_track_on(a, 5) && a[P_TRK(5, DP_GHITS)] > 0 && !en_track_on(a, 5), "a track turned on gets hits (once)");

        for (k = 0; k < P_NPARAMS; k++)
            en_set(k, en_param_info(k)->def);
        for (k = P_DTRK; k <= P_DEND; k++)
            en_set(k, a[k]);
        en_set(P_HITS, 70);
        en_set(P_TEMPO, 120);
        en_set(P_DVARY, 0);
        en_play(1);
        run(6.0f);
        for (d = 0; d < EN_NDRUM; d++)
            first[d] = en_drum_pat[d];
        for (bar = 0, moved = 0; bar < 40; bar++) {
            run(2.0f);
            for (d = 0; d < EN_NDRUM; d++)
                moved += en_drum_pat[d] != first[d];
        }
        CHECK(!moved, "Vary 0: the patterns moved %d times", moved);
        en_set(P_DVARY, 100);
        for (bar = 0, moved = 0, bad = 0; bar < 80; bar++) {
            run(2.0f);
            for (d = 0; d < EN_NDRUM; d++) {
                int c = 0, c0 = 0;                    /* the hits now, and at the start: within two of it */
                uint32_t x = en_drum_pat[d], y = first[d];
                moved += x != y;
                for (; x; x &= x - 1u)
                    c++;
                for (; y; y &= y - 1u)
                    c0++;
                bad += c0 && (c < c0 - 2 || c > c0 + 2);
            }
        }
        CHECK(moved > 10, "Vary 100: the patterns moved only %d times in 80 bars", moved);
        CHECK(!bad, "Vary 100: %d patterns strayed more than two hits from where they began", bad);
        en_set(P_HITS, 0);
        run(0.2f);
        CHECK(en_drum_pat[0] == 0x1111u, "Hits 0 plays the drawn patterns (got %x)", (unsigned)en_drum_pat[0]);
        en_play(0);
        run(10.0f);
    }

    /* step locks: a step of a drawn pattern plays with its own pitch (and the MIDI note with it), velocity, chance, machine */
    {
        int k, c36, c43, c38, other, v36 = 0, v38 = 0, d;
        for (k = 0; k < P_NPARAMS; k++)
            en_set(k, en_param_info(k)->def);
        for (d = 1; d < EN_NDRUM; d++)
            en_set(P_TRK(d, DP_MACH), DM_OFF);
        en_set(P_TRK(0, DP_MACH), DM_KICK);
        en_set(P_TRK(0, DP_NOTE), 36);
        en_set(P_TRK(0, DP_PITCH), 40);
        en_set(P_TRK(0, DP_STEPS), 16);
        en_set(P_TRK(0, DP_HLO), 0x11);
        en_set(P_TRK(0, DP_HHI), 0x11);
        en_set(P_TRK(0, DP_ALO), 0);
        en_set(P_TRK(0, DP_AHI), 0);
        en_set(P_HITS, 0);
        en_set(P_TEMPO, 120);
        en_set(P_DVARY, 0);
        en_play(1);
        run(24.0f);
#define LOCK_COUNT()                                                                                               \
    do {                                                                                                           \
        c36 = c43 = c38 = other = 0;                                                                               \
        v36 = v38 = 0;                                                                                             \
        for (k = 0; k < cap_n; k++) {                                                                              \
            if (cap_note[k] == 36)                                                                                 \
                c36++, v36 += cap_vel[k];                                                                          \
            else if (cap_note[k] == 43)                                                                            \
                c43++;                                                                                             \
            else if (cap_note[k] == 38)                                                                            \
                c38++, v38 += cap_vel[k];                                                                          \
            else                                                                                                   \
                other++;                                                                                           \
        }                                                                                                          \
    } while (0)
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(c36 >= 28 && !c43 && !c38 && !other, "locks: unlocked, a drawn kick plays 4 a bar on its note (%d, %d %d %d)", c36, c43, c38, other);
        en_lock(LOCK_KEY(0, 4, DP_PITCH), 47);                    /* step 4: seven semitones up */
        en_lock(LOCK_KEY(0, 8, DP_PITCH), 42);                    /* step 8: two up, and soft */
        en_lock(LOCK_KEY(0, 8, LF_VEL), 20);
        en_lock(LOCK_KEY(0, 12, LF_PROB), 0);                     /* step 12: never */
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(c36 >= 6 && c43 >= 6 && c38 >= 6 && !other, "locks: a pitch lock moves its step's MIDI note only (%d, %d %d %d)", c36, c43, c38, other);
        CHECK(c36 + c43 + c38 <= 3 * (c36 + 2) && c43 <= c36 + 2 && c38 <= c36 + 2, "locks: Probability 0 silences its step (%d %d %d)", c36, c43, c38);
        CHECK(c38 && c36 && v38 * c36 * 2 < v36 * c38, "locks: a velocity lock sets the step's own (%d vs %d)", c38 ? v38 / c38 : 0, c36 ? v36 / c36 : 0);
        en_lock(LOCK_KEY(0, 0, DP_MACH), DM_OFF);                 /* step 0: no machine, no hit */
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(!c36 && c43 >= 6 && c38 >= 6, "locks: a machine lock to Off silences its step (%d, %d %d)", c36, c43, c38);
        en_locks_clear();
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(c36 >= 28 && !c43 && !c38 && !other, "locks: cleared, the track plays as it was (%d, %d %d %d)", c36, c43, c38, other);

        /* generated: Hits 100 and 4 hits in 16 steps are the ring on 0, 4, 8, 12 (Vary 0: it holds still) */
        en_set(P_HITS, 100);
        en_set(P_TRK(0, DP_GHITS), 4);
        en_set(P_TRK(0, DP_GTURN), 0);
        run(4.0f);
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(c36 >= 28 && !c43 && !other, "locks: the generated ring plays on the note (%d, %d %d)", c36, c43, c38);
        en_lock(LOCK_KEY(0, 4, DP_PITCH), 47);                    /* on the slot of the second hit */
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(c43 >= 6 && c36 >= 18 && !other, "locks: generated, a lock on a step plays on the hit that lands there (%d, %d)", c36, c43);
        en_set(P_TRK(0, DP_GTURN), 2);                            /* the ring turned: the hits are on 2, 6, 10, 14 */
        run(4.0f);
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(!c43 && c36 >= 28, "locks: generated, Lock follow Steps: a turn leaves the lock on its empty step (%d, %d)", c36, c43);
        en_locks_clear();
        en_lock(LOCK_KEY(0, 1, DP_PITCH), 47);                    /* the second hit (number 1) */
        en_set(P_LKFOLLOW, 1);
        run(4.0f);
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(c43 >= 6 && c36 >= 18 && !other, "locks: generated, Lock follow Hits: the lock went with its hit through the turn (%d, %d)", c36, c43);
        CHECK(en_drum_lockm[0] == (1u << 6), "locks: the screen's mask follows the hit (%x)", (unsigned)en_drum_lockm[0]);

        /* Variety: the generator's own pitch, level, chance and decay for each hit; the player's locks win */
        en_locks_clear();
        en_set(P_LKFOLLOW, 0);
        en_set(P_DVARIETY, 100);
        run(4.0f);
        cap_n = 0;
        run(32.0f);
        {
            int first = -1, kinds = 0;
            for (k = 0; k < cap_n; k++)
                if (cap_note[k] != first && (first < 0 || cap_note[k] != cap_note[0])) {
                    kinds++;
                    first = cap_note[k];
                }
            CHECK(cap_n > 0 && kinds > 0, "variety: hits play (%d)", cap_n);
        }
        LOCK_COUNT();
        CHECK(other + c43 + c38 > 0, "variety 100: the generator moves the hits' pitch (%d on the note of %d)", c36, cap_n);
        for (k = 0; k < 16; k += 2)
            en_lock(LOCK_KEY(0, k, DP_PITCH), 40);                  /* every hit's slot pinned to the track's own pitch */
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(c36 >= 8 && !c43 && !c38 && !other, "variety: a pitch the player locked is not moved (%d, %d %d %d)", c36, c43, c38, other);
        en_locks_clear();
        en_set(P_DVARIETY, 0);
        run(4.0f);
        cap_n = 0;
        run(16.0f);
        LOCK_COUNT();
        CHECK(c36 >= 28 && !c43 && !c38 && !other, "variety 0: the hits play on the note as before (%d, %d %d %d)", c36, c43, c38, other);
        en_play(0);
        run(10.0f);
    }

    /* the bass, sequenced: Arp, Pattern and Pulse over the chord, with Gate, Timing and Wander */
    {
        int k, i, ons, gaps12 = 0, offs_ok = 0, within;
        for (k = 0; k < P_NPARAMS; k++)
            en_set(k, en_param_info(k)->def);
        for (k = 0; k < EN_NDRUM; k++)
            en_set(P_TRK(k, DP_MACH), DM_OFF);
        en_set(P_TEMPO, 120);
        en_set(P_EVOLVE, 0);
        en_set(P_DRIFT, 100);                                 /* (the chord stays: five minutes) */
        en_set(P_BMODE, 1);                                   /* arp, up, an eighth (12 pulses), a quarter-step gate */
        en_set(P_BRATE, 1);
        en_set(P_BSHAPE, 0);
        en_set(P_BRANGE, 1);
        en_set(P_BGATE, 50);
        en_play(1);
        run(6.0f);
        bcap = 1;
        bn_n = b_on = b_off = 0;
        run(20.0f);
        ons = bn_n;
        CHECK(ons >= 76 && ons <= 84, "bass arp: an eighth is 12 pulses: %d notes in 20 s at 120 (want about 80)", ons);
        for (i = 1; i < bn_n; i++)
            gaps12 += bn_clk[i] - bn_clk[i - 1] == 12;
        CHECK(gaps12 >= ons - 4, "bass arp: the notes are on the grid, 12 pulses apart (%d of %d)", gaps12, ons - 1);
        for (i = 0, within = 0; i < b_off && i < bn_n; i++)
            within += boff_clk[i] - bn_clk[i] >= 5 && boff_clk[i] - bn_clk[i] <= 7;
        offs_ok = within;
        CHECK(offs_ok >= ons - 4, "bass arp: Gate 50 ends each note halfway to the next (%d of %d)", offs_ok, ons);
        CHECK(b_on - b_off <= 1 && b_on >= b_off, "bass arp: every note that starts ends (%d on, %d off)", b_on, b_off);
        {   /* up: within a chord the notes rise, then start over */
            int rises = 0;
            for (i = 1; i < bn_n; i++)
                rises += bn_note[i] > bn_note[i - 1];
            CHECK(rises > ons / 3, "bass arp: up rises through the chord (%d rises)", rises);
        }
        en_set(P_BSHAPE, 1);                                  /* down */
        run(4.0f);
        bn_n = b_on = b_off = 0;
        run(16.0f);
        {
            int falls = 0;
            for (i = 1; i < bn_n; i++)
                falls += bn_note[i] < bn_note[i - 1];
            CHECK(falls > bn_n / 3, "bass arp: down falls through the chord (%d falls of %d)", falls, bn_n);
        }
        /* a sixteenth with Timing 40 ms: late and never early; velocity varied */
        en_set(P_BSHAPE, 0);
        en_set(P_BRATE, 3);
        en_set(P_BHVEL, 100);
        run(2.0f);
        bn_n = b_on = b_off = 0;
        run(8.0f);
        {
            int lo = 127, hi = 0;
            for (i = 0; i < bn_n; i++)
                lo = bn_vel[i] < lo ? bn_vel[i] : lo, hi = bn_vel[i] > hi ? bn_vel[i] : hi;
            CHECK(bn_n >= 56 && hi - lo > 25, "bass: Velocity 100 varies the levels (%d..%d over %d notes)", lo, hi, bn_n);
        }
        en_set(P_BHVEL, 0);
        /* Wander 100: every note strays: dropped, an octave off, a neighbour in the scale: fewer notes, none on the arp's own */
        run(2.0f);
        bn_n = b_on = b_off = 0;
        run(8.0f);
        ons = bn_n;
        en_set(P_BWANDER, 100);
        run(2.0f);
        bn_n = b_on = b_off = 0;
        run(8.0f);
        CHECK(bn_n < ons - 10 && bn_n > 10, "bass: Wander 100 drops a third of the notes (%d against %d)", bn_n, ons);
        en_set(P_BWANDER, 0);
        /* Pattern: 8 of 16 sixteenths with Density 50, the same rhythm every bar; Pulse the same rhythm on the root */
        en_set(P_BMODE, 2);
        en_set(P_BDENS, 50);
        en_set(P_BGATE, 100);
        run(3.0f);
        bn_n = b_on = b_off = 0;
        run(16.0f);                                           /* 8 bars at 120 */
        CHECK(bn_n >= 56 && bn_n <= 72, "bass pattern: Density 50 plays 8 steps of 16 (%d notes in 8 bars)", bn_n);
        {
            int pos[16] = {0}, bad = 0;
            for (i = 0; i < bn_n; i++)
                pos[(bn_clk[i] / 6) % 16]++;
            for (k = 0; k < 16; k++)
                bad += pos[k] != 0 && pos[k] < 6;
            CHECK(!bad, "bass pattern: the same steps every bar");
        }
        en_set(P_DSEED, 4321);                                /* another seed, another line */
        run(2.0f);
        bn_n = b_on = b_off = 0;
        run(8.0f);
        CHECK(bn_n > 10, "bass pattern: a new seed still plays (%d)", bn_n);
        en_set(P_BMODE, 3);
        run(2.0f);
        bn_n = b_on = b_off = 0;
        run(16.0f);
        {
            int roots = 0;
            for (i = 0; i < bn_n; i++)
                roots += bn_note[i] % 12 == en_chord_root % 12;
            CHECK(bn_n > 30 && roots >= bn_n * 8 / 10, "bass pulse: the chord's root (%d of %d)", roots, bn_n);
        }
        /* Steps, Rotate, Accent and Leap: the line's own length, a turned rhythm, a stronger one, a line that keeps to the root */
        en_set(P_BMODE, 3);
        en_set(P_BDENS, 50);
        en_set(P_BSTEPS, 12);
        run(2.0f);
        bn_n = b_on = b_off = 0;
        run(16.0f);
        {
            int pos[12] = {0}, used = 0;
            for (i = 0; i < bn_n; i++)
                pos[(bn_clk[i] / 6) % 12]++;
            for (k = 0; k < 12; k++)
                used += pos[k] >= 3;
            CHECK(used == 6, "bass pulse: Steps 12 at Density 50 plays 6 steps of 12 (%d)", used);
        }
        {
            uint32_t m0 = 0, m3 = 0, r1, r2;
            int pos[16];
            en_set(P_BSTEPS, 16);
            en_set(P_BDENS, 25);
            en_set(P_BROT, 0);
            run(2.0f);
            bn_n = b_on = b_off = 0;
            run(16.0f);
            memset(pos, 0, sizeof pos);
            for (i = 0; i < bn_n; i++)
                pos[(bn_clk[i] / 6) % 16]++;
            for (k = 0; k < 16; k++)
                m0 |= (uint32_t)(pos[k] >= 3) << k;
            en_set(P_BROT, 3);
            run(2.0f);
            bn_n = b_on = b_off = 0;
            run(16.0f);
            memset(pos, 0, sizeof pos);
            for (i = 0; i < bn_n; i++)
                pos[(bn_clk[i] / 6) % 16]++;
            for (k = 0; k < 16; k++)
                m3 |= (uint32_t)(pos[k] >= 3) << k;
            r1 = ((m0 << 3) | (m0 >> 13)) & 0xFFFFu;
            r2 = ((m0 >> 3) | (m0 << 13)) & 0xFFFFu;
            CHECK(popcount(m0) == 4 && (m3 == r1 || m3 == r2) && m3 != m0, "bass pulse: Rotate 3 turns the rhythm (%04x -> %04x)", m0, m3);
            en_set(P_BROT, 0);
        }
        en_set(P_BDENS, 100);
        en_set(P_BACCENT, 100);
        run(2.0f);
        bn_n = b_on = b_off = 0;
        run(8.0f);
        {
            int lo = 127, hi = 0;
            for (i = 0; i < bn_n; i++)
                lo = bn_vel[i] < lo ? bn_vel[i] : lo, hi = bn_vel[i] > hi ? bn_vel[i] : hi;
            CHECK(bn_n > 30 && lo <= 42 && hi >= 118, "bass: Accent 100 leaves the line's first step alone loud (%d..%d)", lo, hi);
        }
        en_set(P_BACCENT, 8);
        en_set(P_BMODE, 2);
        en_set(P_BLEAP, 0);
        run(2.0f);
        bn_n = b_on = b_off = 0;
        run(16.0f);
        {
            int roots = 0;
            for (i = 0; i < bn_n; i++)
                roots += bn_note[i] % 12 == en_chord_root % 12;
            CHECK(bn_n > 30 && roots >= bn_n * 8 / 10, "bass pattern: Leap 0 keeps to the root (%d of %d)", roots, bn_n);
        }
        en_set(P_BLEAP, 50);
        en_set(P_BMODE, 0);                                   /* drone again: no more notes of its own */
        run(1.0f);
        bn_n = b_on = b_off = 0;
        run(8.0f);
        CHECK(bn_n <= 2, "bass drone: no steps (%d notes)", bn_n);
        bcap = 0;
        en_play(0);
        run(10.0f);
    }

    /* stop: the tails die away */
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, en_param_info(i)->def);
    en_play(0);
    run(40.0f);
    peak = 0.0f;
    run(1.0f);
    CHECK(peak < 0.01f, "quiet after stopping (%f)", (double)peak);
    CHECK(midi_count > 50u, "MIDI out (%u)", midi_count);

    /* 200 BPM: the drums, the stutter at quarters and a 1/16 bass arp all run clean (the step is 75 ms) */
    {
        int k;
        en_init();
        for (k = 0; k < P_NPARAMS; k++)
            en_set(k, en_param_info(k)->def);
        en_set(P_TEMPO, 200);
        en_set(P_HITS, 100);
        en_set(P_BMODE, 1);
        en_set(P_BRATE, 3);
        en_set(P_STRATE, 3);
        en_set(P_STUTTER, 1);
        en_play(1);
        peak = 0.0f;
        run(20.0f);
        CHECK(!bad && peak > 0.01f && peak < 1.0f, "200 BPM: peak %f", (double)peak);
    }

    /* the bass's second oscillator, detune and warp: each is heard, none is loud enough to clip, and Osc2 at level 0 is off */
    {
        float r[4];
        int k, c;
        static const int LVL[4] = {0, 100, 100, 0}, WARP2[4] = {50, 50, 50, 50}, WARP1[4] = {50, 50, 50, 10};
        for (c = 0; c < 4; c++) {
            en_init();
            for (k = 0; k < P_NPARAMS; k++)
                en_set(k, en_param_info(k)->def);
            en_set(P_PAD, 0);
            en_set(P_BELLS, 0);
            en_set(P_PULSE, 0);
            en_set(P_ECHO, 0);
            en_set(P_REVERB, 0);
            en_set(P_BASS, 100);
            en_set(P_BWAVE, 3);
            en_set(P_B2LVL, LVL[c]);
            en_set(P_BDETUNE, c == 2 ? 100 : 7);
            en_set(P_BWARP2, WARP2[c]);
            en_set(P_BWARP1, WARP1[c]);
            en_play(1);
            run(8.0f);
            peak = sum2 = 0.0f;
            run(8.0f);
            r[c] = sqrtf(sum2);
            CHECK(!bad && peak < 1.0f, "bass osc %d: peak %f", c, (double)peak);
        }
        {   /* Bass 100, alone, with and without Drive 100: heard, and clear of the master's limit */
            static const int D[2] = {0, 100};
            float rm[2];
            for (c = 0; c < 2; c++) {
                int k2;
                en_init();
                for (k2 = 0; k2 < P_NPARAMS; k2++)
                    en_set(k2, en_param_info(k2)->def);
                en_set(P_PAD, 0), en_set(P_BELLS, 0), en_set(P_PULSE, 0), en_set(P_ECHO, 0), en_set(P_REVERB, 0);
                en_set(P_BASS, 100), en_set(P_BDRIVE, D[c]);
                en_play(1);
                run(8.0f);
                peak = sum2 = 0.0f;
                run(8.0f);
                rm[c] = sqrtf(sum2);
                CHECK(!bad && peak < 0.9f, "bass 100, drive %d: peak %f stays clear of the limit", D[c], (double)peak);
            }
            CHECK(rm[0] > 0.01f, "bass at 100 is heard (%f)", (double)rm[0]);
        }
        CHECK(r[0] > 0.01f && r[1] > r[0] * 1.01f, "bass: Osc2 level 100 adds to the bass (a little: the oscillators pass a soft clip) (%f against %f)", (double)r[1], (double)r[0]);
        CHECK(fabsf(r[2] - r[1]) > r[1] * 0.0003f, "bass: the detune changes the sum (%f, %f)", (double)r[2], (double)r[1]);
        CHECK(fabsf(r[3] - r[0]) > r[0] * 0.03f, "bass: Osc1 warp 10 narrows the square (%f against %f)", (double)r[3], (double)r[0]);
    }

    /* drop-outs on a layer: the pad alone, dropped out most of the time, is quieter; its fade is clean */
    {
        float r[2];
        int k, c;
        for (c = 0; c < 2; c++) {
            en_init();
            for (k = 0; k < P_NPARAMS; k++)
                en_set(k, en_param_info(k)->def);
            en_set(P_BELLS, 0);
            en_set(P_BASS, 0);
            en_set(P_PULSE, 0);
            en_set(P_ECHO, 0);
            en_set(P_REVERB, 0);
            en_set(P_PAD, 100);
            en_set(P_TEMPO, 120);
            en_set(P_DROP, c ? 100 : 0);
            en_set(P_DRLEN, 3);
            en_set(P_DRLAY, 1);
            en_set(P_DRDRM, 0);
            en_play(1);
            run(8.0f);
            peak = sum2 = 0.0f;
            run(40.0f);
            r[c] = sqrtf(sum2);
            CHECK(!bad && peak < 1.0f, "pad drop-outs %d: peak %f", c, (double)peak);
        }
        CHECK(r[0] > 0.01f && r[1] < r[0] * 0.8f, "drop-outs: a pad that drops out is quieter (%f against %f)", (double)r[1], (double)r[0]);
    }

    printf(fails ? "amb: %d FAILED\n" : "amb: ok\n", fails);
    return fails != 0;
}
