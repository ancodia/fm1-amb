/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* The voice library: a voice is the group of settings that make a layer's sound (the pad's, the bells', the bass's) or one drum
 * track's. Every piece has its own; any voice of any piece can be taken into the piece playing, for the layer it came from or, for
 * a drum voice, any track. Picking copies the settings (levels, places and patterns stay); the engines are the same. Part of the
 * unity build, after project.c; the panel (ui.c) and the editor's SysEx (remote.c) use it.
 *
 * The entries of a layer: one per piece's recipe (named for it), the same sound as an earlier entry left out. Of the drums: the six
 * machines' stock voices, then every track that is on, in each piece's kit ("Kick 3.1": its machine, piece 3, track 1). The list
 * is the factory's, so it holds still while a piece is played and tweaked. */
#define VOICE_NAME 11                            /* characters of a name (the panel's knob value) */
enum { VK_PAD, VK_BELLS, VK_BASS, VK_DRUM, VK_N };

typedef struct {
    int8_t piece;                                /* the piece it comes from, -1: a machine's stock voice, -2: a user sound (usound.c) */
    int8_t track;                                /* the drum track (kind VK_DRUM), or the machine for a stock voice or a user drum sound */
    uint8_t uid;                                 /* a user sound's id in its kind */
} voice_t;

typedef struct {
    uint16_t a, b;                               /* settings a..b */
} span_t;
static const span_t SP_PAD[] = {{P_PADTONE, P_PADTONE}, {P_BRIGHT, P_BRIGHT}, {P_SWELL, P_SWELL}, {P_PRISE, P_PHI}, {P_PVOWA, P_PVIBR}};
static const span_t SP_BELLS[] = {{P_BTONE, P_BTONE}, {P_BOCT, P_BOCT}, {P_BIDX0, P_BHUM}, {P_LPAN0, P_LRAT3}, {P_RAT0, P_RAT0 + 4}, {P_B3RAT, P_BNOISE}};
static const span_t SP_BASS[] = {{P_BASSOCT, P_FIFTH}, {P_BFUND, P_BVERB}, {P_BWAVE, P_BDRIVE}};
static const span_t SP_DRUM[] = {{DP_MACH, DP_TONE}, {DP_REVERB, DP_ECHO}, {DP_NOTE, DP_NOTE}};   /* offsets in a track; not its level, place, choke or pattern */
static const span_t *const SPANS[VK_N] = {SP_PAD, SP_BELLS, SP_BASS, SP_DRUM};
static const uint8_t NSPAN[VK_N] = {5, 6, 3, 3};
#define VOICE_MAX 48

/* the settings a voice is made of, for the layer (track: the drum track): their numbers */
static int voice_idx(int kind, int track, int *idx)
{
    int n = 0, s, k;
    for (s = 0; s < NSPAN[kind]; s++)
        for (k = SPANS[kind][s].a; k <= SPANS[kind][s].b; k++)
            idx[n++] = kind == VK_DRUM ? P_TRK(track, k) : k;
    if (kind == VK_DRUM) {                       /* and the track's tone and crush */
        idx[n++] = P_DFX + 2 * track;
        idx[n++] = P_DFX + 2 * track + 1;
    }
    return n;
}
#include "usound.c"                              /* the user sounds, which the library puts first */

/* a machine's stock voice: pitch, follow, decay, sweep, sweep time, colour, shape, tone (web/editor/kit.js MACHINE_INFO) */
static const int16_t STOCK[DM_N][8] = {
    {0}, {36, 1, 450, 22, 12, 0, 0, -1}, {52, 0, 180, 15, 30, 60, 40, 50}, {60, 0, 60, 10, 12, 50, 60, -1},
    {72, 0, 300, 10, 12, 40, 40, -1}, {60, 0, 400, 10, 12, 30, 20, -1}, {60, 0, 150, 10, 12, 40, 0, 55}};

/* the library is the pieces' recipes (the factory voices): a list that does not move as a piece is played with. It is built on first use. */
#define VLIST_MAX 96
static voice_t vlist[VK_N][VLIST_MAX];
static uint8_t vcount[VK_N], vbuilt;

/* the values of an entry, in the order of voice_idx; the number of them */
static int voice_vals(int kind, const voice_t *v, int16_t *out)
{
    int idx[VOICE_MAX], n, k;
    if (v->piece == -1) {                        /* a stock drum voice: the track's sound for the machine */
        int16_t t[DP_N] = {0};
        t[DP_MACH] = v->track;
        for (k = 0; k < 8; k++)
            t[DP_PITCH + k] = STOCK[v->track][k];
        t[DP_REVERB] = 15;
        t[DP_ECHO] = 5;
        t[DP_NOTE] = (int16_t)(v->track == DM_KICK ? 36 : v->track == DM_SNARE ? 38 : v->track == DM_METAL ? 42 : 39);
        n = voice_idx(kind, 0, idx);
        for (k = 0; k < n; k++)
            out[k] = idx[k] >= P_DFX ? 0 : t[idx[k] - P_TRK(0, 0)];
        return n;
    }
    if (v->piece == -2) {                        /* a user sound: its stored settings, the defaults for those it has not */
        const int at = usound_find(kind, v->uid);
        n = voice_idx(kind, 0, idx);
        for (k = 0; k < n; k++) {
            int16_t x;
            out[k] = at >= 0 && usound_val(kind, at, idx[k], &x) ? x : (int16_t)en_param_info(idx[k])->def;
        }
        return n;
    }
    n = voice_idx(kind, kind == VK_DRUM ? v->track : 0, idx);
    for (k = 0; k < n; k++)
        out[k] = (int16_t)en_piece_value(v->piece, idx[k]);
    return n;
}

static void voices_build(void)
{
    int kind;
    for (kind = 0; kind < VK_N; kind++) {
        int e, ns = 0, u;
        for (u = 0; u < usounds_count(kind) && ns < VLIST_MAX; u++) {      /* the player's own sounds first */
            vlist[kind][ns].piece = -2;
            vlist[kind][ns].track = (int8_t)usound_machine(kind, u);
            vlist[kind][ns++].uid = (uint8_t)usound_id(kind, u);
        }
        for (e = 0; e < DM_N - 1 + NPIECES * EN_NDRUM && ns < VLIST_MAX; e++) {
            voice_t v;
            int16_t a[VOICE_MAX], b[VOICE_MAX];
            int n, j, same = 0;
            if (kind == VK_DRUM) {               /* the stock voices first, then each piece's tracks that are on */
                const int q = e - (DM_N - 1);
                v.uid = 0;
                if (q < 0) {
                    v.piece = -1;
                    v.track = (int8_t)(e + 1);
                } else {
                    v.piece = (int8_t)(q / EN_NDRUM);
                    v.track = (int8_t)(q % EN_NDRUM);
                    if (!en_piece_value(v.piece, P_TRK(v.track, DP_MACH)))
                        continue;
                }
            } else {
                if (e >= NPIECES)
                    break;
                v.piece = (int8_t)e;
                v.track = 0;
                v.uid = 0;
            }
            n = voice_vals(kind, &v, a);
            for (j = 0; j < ns && !same; j++) {  /* the same sound as an earlier entry: left out */
                int k;
                voice_vals(kind, &vlist[kind][j], b);
                for (k = 0, same = 1; k < n; k++)
                    same &= a[k] == b[k];
            }
            if (!same)
                vlist[kind][ns++] = v;
        }
        vcount[kind] = (uint8_t)ns;
    }
    vbuilt = 1;
}

static void voices_changed(void) { vbuilt = 0; }

static int voice_entry(int kind, int i, voice_t *out)
{
    if (!vbuilt)
        voices_build();
    if (kind < 0 || kind >= VK_N || i < 0 || i >= vcount[kind])
        return 0;
    *out = vlist[kind][i];
    return 1;
}

static int voices_count(int kind)
{
    if (!vbuilt)
        voices_build();
    return kind >= 0 && kind < VK_N ? vcount[kind] : 0;
}

/* a machine, or the piece: what the knob's cell shows (11 characters) */
static void voice_name(int kind, int i, char *b)
{
    voice_t v;
    const char *s;
    int k = 0;
    b[0] = 0;
    if (!voice_entry(kind, i, &v))
        return;
    if (v.piece == -2)
        s = usound_name(kind, usound_find(kind, v.uid));
    else
        s = kind == VK_DRUM ? en_machine_name(v.piece < 0 ? v.track : en_piece_value(v.piece, P_TRK(v.track, DP_MACH))) : en_piece_name(v.piece);
    while (*s && k < VOICE_NAME)
        b[k++] = *s++;
    b[k] = 0;
}

/* the whole name, for the list on the screen and the editor's menu: "Kick", "Kick - PATCH5", "Metal 2 - PATCH1" (the track's number,
 * when the piece has more than one of the machine); a pad, bells or bass voice: its piece. max: the buffer's size (24 is enough) */
#define VOICE_LABEL 24
static void voice_label(int kind, int i, char *b, int max)
{
    voice_t v;
    const char *s;
    int k = 0, same = 0, t, m;
    b[0] = 0;
    if (!voice_entry(kind, i, &v))
        return;
    if (v.piece == -2) {                         /* a user sound: its name, and for a drum its kind first ("Kick - Thud") */
        s = "";
        if (kind == VK_DRUM) {
            s = en_machine_name(v.track);
            while (*s && k < max - 1)
                b[k++] = *s++;
            s = " - ";
            while (*s && k < max - 1)
                b[k++] = *s++;
        }
        s = usound_name(kind, usound_find(kind, v.uid));
        while (*s && k < max - 1)
            b[k++] = *s++;
        b[k] = 0;
        return;
    }
    if (kind != VK_DRUM) {
        s = en_piece_name(v.piece);
        while (*s && k < max - 1)
            b[k++] = *s++;
        b[k] = 0;
        return;
    }
    m = v.piece < 0 ? v.track : en_piece_value(v.piece, P_TRK(v.track, DP_MACH));
    s = en_machine_name(m);
    while (*s && k < max - 1)
        b[k++] = *s++;
    if (v.piece >= 0) {
        for (t = 0; t < EN_NDRUM; t++)
            same += en_piece_value(v.piece, P_TRK(t, DP_MACH)) == m;
        if (same > 1 && k < max - 2) {
            b[k++] = ' ';
            b[k++] = (char)('1' + v.track);
        }
        s = " - ";
        while (*s && k < max - 1)
            b[k++] = *s++;
        s = en_piece_name(v.piece);
        while (*s && k < max - 1)
            b[k++] = *s++;
    }
    b[k] = 0;
}

/* the entry whose sound the layer (the drum track) has now; -1 if none */
static int voice_current(int kind, int track)
{
    int16_t a[VOICE_MAX], b[VOICE_MAX];
    int idx[VOICE_MAX], n, i, k;
    voice_t v;
    n = voice_idx(kind, track, idx);
    for (k = 0; k < n; k++)
        a[k] = proj.par[idx[k]];
    for (i = 0; voice_entry(kind, i, &v); i++) {
        voice_vals(kind, &v, b);
        for (k = 0; k < n && a[k] == b[k]; k++)
            ;
        if (k == n)
            return i;
    }
    return -1;
}

static void settings_set(int k, int v);              /* ui.c: sets a setting as a knob does */

/* take entry i into the layer (the drum track): 1 if there was such an entry */
static int voice_apply(int kind, int i, int track)
{
    int16_t a[VOICE_MAX];
    int idx[VOICE_MAX], n, k;
    voice_t v;
    if (kind < 0 || kind >= VK_N || track < 0 || track >= EN_NDRUM || !voice_entry(kind, i, &v))
        return 0;
    voice_vals(kind, &v, a);
    n = voice_idx(kind, track, idx);
    for (k = 0; k < n; k++)
        settings_set(idx[k], a[k]);
    return 1;
}
