/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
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
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2)
{
    (void)st;
    (void)d1;
    (void)d2;
    midi_count++;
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

/* "amb_test --map": the settings as a markdown table (docs/REMOTE.md's, tools/gen_remote_doc.sh) */
static int map_main(int json)
{
    int p;
    if (json) {                                  /* the editor's table (web/editor/params.json) */
        printf("{\"version\":%d,\"nrecipe\":%d,\"npieces\":%d,\"groups\":[", RC_VERSION, P_NRECIPE, EN_NPIECES);
        for (p = 0; p < RC_NGROUPS; p++)
            printf("%s\"%s\"", p ? "," : "", RC_GROUP_NAME[p]);
        printf("],\"params\":[\n");
        for (p = 0; p < P_NPARAMS; p++) {
            const en_param_t *pi = en_param_info(p);
            printf("%s{\"i\":%d,\"name\":\"%s\",\"group\":%d,\"global\":%d,\"cc\":%d,\"lo\":%d,\"hi\":%d,\"def\":%d}",
                   p ? ",\n" : "", p, pi->name, rc_group(p), rc_global(p),
                   rc_cc_of(p) < 0 ? 127 : rc_cc_of(p), pi->lo, pi->hi, pi->def);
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
        rc_nrpn_cc(&nr, 99, 1, &np, &nv);
        rc_nrpn_cc(&nr, 98, 120, &np, &nv);
        CHECK(!rc_nrpn_cc(&nr, 6, 0, &np, &nv), "a setting past the last was taken");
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
            cur[P_NPARAMS - 1] = 321;
            CHECK(rc_sysex(g, 3, cur, o, &n, &sets) && (int)n == 4 + 4 + 3 * cnt + 1 && rc_get2(o + 4) == 0 && rc_get2(o + 6) == cnt,
                  "GET length %u", n);
            CHECK(rc_get3(o + 8 + 3 * P_KDECAY) == 2000 && rc_get3(o + 8 + 3 * P_TUNE) == -50, "GET values");
            g2[3] = (uint8_t)(first >> 7), g2[4] = (uint8_t)(first & 0x7F);             /* from `first`, as many as it can */
            g2[5] = 1, g2[6] = 0;                                                       /* 128 asked for */
            CHECK(rc_sysex(g2, 7, cur, o, &n, &sets) && rc_get2(o + 4) == first && rc_get2(o + 6) == P_NPARAMS - first &&
                      rc_get3(o + 8 + 3 * (P_NPARAMS - 1 - first)) == 321,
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

    /* stop: the tails die away */
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, en_param_info(i)->def);
    en_play(0);
    run(40.0f);
    peak = 0.0f;
    run(1.0f);
    CHECK(peak < 0.01f, "quiet after stopping (%f)", (double)peak);
    CHECK(midi_count > 50u, "MIDI out (%u)", midi_count);

    printf(fails ? "amb: %d FAILED\n" : "amb: ok\n", fails);
    return fails != 0;
}
