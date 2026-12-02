/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* Remote control, the parts that need no device: which CC and NRPN a setting has, the values in and out, and the
 * SysEx the editor speaks. The device's side (what a message does, what is sent) is remote.c. Part of the unity
 * build (app.c), and the tests' (tests/host/amb_test.c), after amb.h.
 *
 * CC on the control channel (P_CTLCH): the first RC_NCC settings, in order, take the free controller numbers
 * (rc_cc_list). A CC's 0..127 is spread over the setting's range, so a DAW's lane has its whole travel.
 * NRPN, for every setting: CC 99 (MSB) 0, 1 or 2, CC 98 (LSB) the index (MSB 1: index + 128, 2: + 256), then the value in CC 6
 * (MSB) and CC 38 (LSB): 14 bits, the setting's value minus its lowest, exact.
 *
 * SysEx: F0 7D 41 CMD ... F7 (7D: non-commercial). A value is three 7-bit bytes, the value + 2^20, most significant
 * first. Commands (to the FM-1 / its answer, which has the same command):
 *   01 HELLO               -> 01 VERSION NPARAMS(2) NRECIPE(2) NPIECES [PIECE HASH(4)]   (the FM-1's reply adds the piece playing, then the settings'
 *                              table's hash, 28 bits: the same table, the same hash, so a computer that has the table need not ask for it by INFO)
 *   02 INFO IDX(2)         -> 02 IDX(2) FLAGS GROUP CC LO(3) HI(3) DEF(3) NAME... (CC 127: none; FLAGS bit 0: global, bit 1: retired)
 *   03 GET [IDX(2) N(2)]   -> 03 IDX(2) N(2) VALUE(3) x N  (the settings now, the piece playing; from IDX, at most
 *                              RC_GET_MAX of them; with no IDX and N: the first RC_GET_MAX)
 *   04 SET N(2) (IDX(2) VALUE(3)) x N   -> 04 N'(2) (how many were taken); each as the knob would
 *   05 TRIG TRACK VEL      -> 05 TRACK    (a drum track plays once, to hear its sound; VEL 0..127)
 *   06 REGEN               -> 06          (new patterns for every drum track that is on, as the panel's SEL; GET the settings after)
 *   07 VOICES KIND START(2) -> 07 KIND TOTAL(2) START(2) N, then N names (LEN, chars): the voice library's entries of a kind
 *                              (0 pad, 1 bells, 2 bass, 3 drums) from START, as many as fit (about 24); the drums' list is
 *                              preceded by "Off" as entry 0 on the panel, not here
 *   08 VOICE KIND ENTRY(2) TRACK -> 08 KIND ENTRY(2) TRACK   (entry ENTRY of the kind into the layer, or the drum TRACK; GET after)
 *   0A USOUNDS KIND        -> 0A KIND N, then N x (ID MACHINE LEN chars): the player's own sounds of a kind, in the order the library
 *                              lists them (first, before the factory's): the entry number of the Nth is N-1 in 07 and 08
 *   0C USAVE KIND TRACK ID LEN chars -> 0C KIND ID   (the layer's sound now, or the drum TRACK's, saved under the name; ID 7F: as a
 *                              new sound, else over that one; error 4: no room, 5: the flash did not take it)
 *   0D UDEL KIND ID        -> 0D KIND ID
 *   0E UNAME KIND ID LEN chars -> 0E KIND ID    (a new name for the sound)
 *   0F LOCKS               -> 0F N(2) (KEY(2) VALUE(3)) x N   (the step locks of the piece playing; also sent unasked when the panel changes them)
 *   10 LOCKSET N(2) (KEY(2) VALUE(3)) x N -> 0F ...   (each lock as the panel would set it: VALUE -32768 takes it away; answered with LOCKS)
 *                              KEY = TRACK << 9 | STEP << 5 | FIELD (TRACK 0..5, STEP 0..15; with generated patterns and Lock follow STEP is the hit's number):
 *                              FIELD 0..8 a track setting by its offset (machine, pitch, follow, decay, sweep, sweep time, colour, shape, tone),
 *                              24 the hit's velocity (1..100), 25 the chance it plays (0..100). amb.h LOCK_KEY
 *   7F ERR CODE            (1 unknown command, 2 short, 3 no such setting or sound, 4 no room for another sound, 5 flash failed)
 * 7-bit everywhere; no frame is longer than RC_MAX bytes. */
#include <stdint.h>

#define RC_VERSION 5                     /* 2: GET has a start and a count, and its answer says them; NRPN reaches 384 settings.
                                          * 3: REGEN, VOICES and VOICE. 4: USOUNDS, USAVE, UDEL, UNAME (the player's own sounds). 5: LOCKS, LOCKSET (step locks) */
#define RC_MAX 520                       /* a frame's most: GET of RC_GET_MAX settings is 4 + 4 + 384 + 1 */
#define RC_GET_MAX 128                   /* settings one GET answers */
#define RC_SETS 64                       /* settings one SET may carry */
#define RC_LOCKS 64                      /* step locks one LOCKSET may carry */

enum { RC_GLOBAL, RC_MACRO, RC_PAD, RC_BELLS, RC_BASS, RC_PULSE, RC_SPACE, RC_GEN, RC_GLITCH, RC_NGROUPS };
static const char *const RC_GROUP_NAME[RC_NGROUPS] = {"Global", "Macro", "Pad", "Lead", "Bass", "Drums", "FX", "Gen", "Glitch"};

/* a setting that is not part of a piece: the player's (the editor leaves it out of a piece's file) */
static int rc_global(int p) { return p == P_TUNE || p == P_MIDI || p == P_CTLCH || p == P_CCOUT || p == P_AOUT || p == P_ENTER || p == P_USBAUDIO || p == P_AUTOPLAY || p == P_BACKDROP || p == P_DEEP || (p >= P_CLKIN && p <= P_GLOBAL_END) || (p >= P_MPAD && p <= P_MPULSE) || (p >= P_DMUTE && p <= P_DMUTE_END); }

/* a setting a piece kept before the kit (the thump's and hats' own): its slot stays (the CC map is by position) but the engine
 * ignores it, and the editor hides it; a save that has it hands it to the kit's tracks (project.c) */
static int rc_retired(int p) { return (p >= P_KDROP && p <= P_HDECAY) || (p >= P_KLVL && p <= P_HNOISE); }

/* a setting's group, for the editor's layout */
static int rc_group(int p)
{
    if (p >= P_MPAD && p <= P_MPULSE)
        return RC_PAD + (p - P_MPAD);               /* pad, bells, bass, pulse: the groups are in that order */
    if (p == P_DWAIT || p == P_DSTAG)
        return RC_GLOBAL;
    if (p >= P_STUTTER && p <= P_GLOBAL_END)
        return RC_GLITCH;
    if (p == P_CTLCH || p == P_CCOUT || p == P_TUNE || p == P_MIDI || p == P_AOUT || p == P_ENTER || p == P_USBAUDIO || (p >= P_CLKIN && p <= P_DRUMIN))
        return RC_GLOBAL;
    if (p >= P_BMODE && p <= P_BWANDER)
        return RC_BASS;
    if (p == P_AUTOPLAY || p == P_BACKDROP || p == P_DEEP)
        return RC_GLOBAL;
    if (p >= P_DMODE)
        return RC_PULSE;                            /* the kit: the drum mode and the six tracks */
    if (p < P_NRECIPE) {
        if (p == P_PAD || p == P_PADTONE)
            return RC_PAD;
        if (p == P_BELLS || p == P_BTONE || p == P_BOCT)
            return RC_BELLS;
        if (p == P_BASS || p == P_BASSOCT || p == P_GLIDE || p == P_FIFTH)
            return RC_BASS;
        if (p == P_PULSE || p == P_HITS || p == P_SWING || p == P_HATS)
            return RC_PULSE;
        if (p == P_ECHO || p == P_ETIME || p == P_REVERB || p == P_SIZE)
            return RC_SPACE;
        return RC_MACRO;
    }
    if (p <= P_CHOKE || (p >= P_KLVL && p <= P_HNOISE))
        return RC_PULSE;
    if (p <= P_BVERB)
        return RC_BASS;
    if (p <= P_DRIVE)
        return RC_SPACE;
    if (p <= P_RAT4)
        return RC_BELLS;
    if (p <= P_PHI)
        return RC_PAD;
    return RC_GEN;
}

/* ---- the CC map: the free controller numbers, in order (not 0 and 1, 6/38 data, 7, 10, 32..63 the LSBs, 64..69,
 * 98..101 NRPN and RPN, 120.. the channel's modes) */
static int rc_cc_free(int cc)
{
    return (cc >= 2 && cc <= 5) || cc == 8 || cc == 9 || (cc >= 11 && cc <= 31) || (cc >= 70 && cc <= 97) ||
           (cc >= 102 && cc <= 119);
}

static int rc_cc_of(int p)                        /* the setting's CC, -1 none */
{
    int cc, n = 0;
    if (p < 0 || p >= P_NPARAMS || p >= P_CTLCH)
        return -1;
    for (cc = 0; cc < 128; cc++)
        if (rc_cc_free(cc)) {
            if (n == p)
                return cc;
            n++;
        }
    return -1;
}

static int rc_param_of_cc(int cc)                 /* the setting a CC sets, -1 none */
{
    int c, n = 0;
    if (!rc_cc_free(cc))
        return -1;
    for (c = 0; c < cc; c++)
        n += rc_cc_free(c);
    return n < P_CTLCH && n < P_NPARAMS ? n : -1;
}

static int rc_value_of_cc(int p, int cc)          /* 0..127 over the range, rounded */
{
    const en_param_t *i = en_param_info(p);
    int span = i->hi - i->lo;
    return i->lo + (cc * span + 63) / 127;
}

static int rc_cc_of_value(int p, int v)
{
    const en_param_t *i = en_param_info(p);
    int span = i->hi - i->lo;
    if (span <= 0)
        return 0;
    v = v < i->lo ? i->lo : v > i->hi ? i->hi : v;
    return ((v - i->lo) * 127 + span / 2) / span;
}

/* ---- NRPN in: the controllers fed one by one; 1 when a setting is complete (p, v: it, in range) */
typedef struct {
    uint8_t msb, lsb, dmsb, dlsb, valid;
} rc_nrpn_t;

static int rc_nrpn_cc(rc_nrpn_t *s, int cc, int val, int *p, int *v)
{
    int idx, i14;
    const en_param_t *pi;
    switch (cc) {
    case 99: s->msb = (uint8_t)val; s->valid |= 1u; s->dmsb = s->dlsb = 0; return 0;
    case 98: s->lsb = (uint8_t)val; s->valid |= 2u; s->dmsb = s->dlsb = 0; return 0;
    case 100: case 101: s->valid = 0; return 0;     /* an RPN is selected: the data entries are not ours */
    case 6: s->dmsb = (uint8_t)val; s->dlsb = 0; break;
    case 38: s->dlsb = (uint8_t)val; break;
    default: return 0;
    }
    if (s->valid != 3u || s->msb > 2)
        return 0;
    idx = (s->msb << 7) | s->lsb;
    if (idx >= P_NPARAMS)
        return 0;
    pi = en_param_info(idx);
    i14 = s->dmsb << 7 | s->dlsb;
    *p = idx;
    *v = pi->lo + (i14 > pi->hi - pi->lo ? pi->hi - pi->lo : i14);
    return 1;
}

/* ---- SysEx ---- */
static void rc_put3(uint8_t *o, int v)             /* a value: three bytes, v + 2^20, most significant first */
{
    uint32_t u = (uint32_t)(v + (1 << 20));
    o[0] = (uint8_t)(u >> 14 & 0x7Fu);
    o[1] = (uint8_t)(u >> 7 & 0x7Fu);
    o[2] = (uint8_t)(u & 0x7Fu);
}
static int rc_get3(const uint8_t *p) { return (int)((uint32_t)p[0] << 14 | (uint32_t)p[1] << 7 | p[2]) - (1 << 20); }
static void rc_put2(uint8_t *o, int v) { o[0] = (uint8_t)(v >> 7 & 0x7F); o[1] = (uint8_t)(v & 0x7F); }
static int rc_get2(const uint8_t *p) { return p[0] << 7 | p[1]; }

typedef struct {
    int n;
    int16_t p[RC_SETS], v[RC_SETS];                 /* what a SET asks for: the caller applies each as a knob would */
    int8_t trig;                                    /* a TRIG's track (-1: none) and velocity */
    uint8_t trig_vel;
    uint8_t regen;                                  /* a REGEN */
    uint8_t vcmd;                                   /* 7 VOICES or 8 VOICE: the caller answers (it has the library), from varg */
    int vkind, ventry, vtrack, vlen;
    char name[12];                                  /* 9 NAME: the characters (vkind 1: set it, vtrack of them), else just asked */
    uint8_t lcmd;                                   /* 0F LOCKS or 10 LOCKSET: the caller answers (it has the locks), after setting nl of them: */
    int nl;
    int16_t lkey[RC_LOCKS], lval[RC_LOCKS];
} rc_sets_t;

/* a hash of the table INFO would give (every setting's number, flags, group, CC, range, default and name) and of HELLO's counts: 28 bits (FNV-1a).
 * The editor's params.json holds it; when HELLO's is the same, the editor has the table already and does not ask for it. */
static uint32_t rc_table_hash(void)
{
    uint32_t h = 2166136261u;
    int i, k;
#define RC_H(x) (h = (h ^ (uint32_t)(x)) * 16777619u)
    RC_H(RC_VERSION), RC_H(P_NPARAMS), RC_H(P_NRECIPE), RC_H(EN_NPIECES);
    for (i = 0; i < P_NPARAMS; i++) {
        const en_param_t *pi = en_param_info(i);
        RC_H(rc_global(i) | rc_retired(i) << 1), RC_H(rc_group(i)), RC_H(rc_cc_of(i) < 0 ? 127 : rc_cc_of(i));
        RC_H(pi->lo & 0xFFFF), RC_H(pi->hi & 0xFFFF), RC_H(pi->def & 0xFFFF);
        for (k = 0; pi->name[k] && k < 15; k++)
            RC_H(pi->name[k] & 0x7F);
        RC_H(0);
    }
#undef RC_H
    return (h ^ h >> 28) & 0x0FFFFFFFu;
}

/* in: the bytes between F0 and F7 (n of them). 1 if the frame is ours (7D 41): out gets the answer, whole with its F0 and
 * F7, *out_n its length (0: none); a SET fills sets. cur: the settings now. */
static int rc_sysex(const uint8_t *in, uint32_t n, const int16_t *cur, uint8_t *out, uint32_t *out_n, rc_sets_t *sets)
{
    uint8_t *o = out;
    *out_n = 0;
    sets->n = 0;
    sets->trig = -1;
    sets->regen = sets->vcmd = sets->lcmd = 0;
    sets->nl = 0;
    if (n < 3 || in[0] != 0x7D || in[1] != 0x41)
        return 0;
#define BEGIN(cmd) (*o++ = 0xF0, *o++ = 0x7D, *o++ = 0x41, *o++ = (uint8_t)(cmd))
#define END() (*o++ = 0xF7, *out_n = (uint32_t)(o - out))
#define ERR(code) (BEGIN(0x7F), *o++ = (uint8_t)(code), END())
    switch (in[2]) {
    case 0x01:
        BEGIN(0x01);
        *o++ = RC_VERSION;
        rc_put2(o, P_NPARAMS), o += 2;
        rc_put2(o, P_NRECIPE), o += 2;
        *o++ = EN_NPIECES;
        END();
        break;
    case 0x02: {
        int i, k;
        const en_param_t *pi;
        if (n < 5) {
            ERR(2);
            break;
        }
        i = rc_get2(in + 3);
        if (i >= P_NPARAMS) {
            ERR(3);
            break;
        }
        pi = en_param_info(i);
        BEGIN(0x02);
        rc_put2(o, i), o += 2;
        *o++ = (uint8_t)(rc_global(i) | rc_retired(i) << 1);
        *o++ = (uint8_t)rc_group(i);
        k = rc_cc_of(i);
        *o++ = (uint8_t)(k < 0 ? 127 : k);
        rc_put3(o, pi->lo), o += 3;
        rc_put3(o, pi->hi), o += 3;
        rc_put3(o, pi->def), o += 3;
        for (k = 0; pi->name[k] && k < 15; k++)
            *o++ = (uint8_t)(pi->name[k] & 0x7F);
        END();
        break;
    }
    case 0x03: {
        int i, first = 0, cnt = RC_GET_MAX;
        if (n >= 7) {
            first = rc_get2(in + 3);
            cnt = rc_get2(in + 5);
        }
        first = first > P_NPARAMS ? P_NPARAMS : first;
        cnt = cnt > RC_GET_MAX ? RC_GET_MAX : cnt;
        cnt = first + cnt > P_NPARAMS ? P_NPARAMS - first : cnt;
        BEGIN(0x03);
        rc_put2(o, first), o += 2;
        rc_put2(o, cnt), o += 2;
        for (i = 0; i < cnt; i++, o += 3)
            rc_put3(o, cur[first + i]);
        END();
        break;
    }
    case 0x04: {
        int cnt, i;
        if (n < 5) {
            ERR(2);
            break;
        }
        cnt = rc_get2(in + 3);
        if (cnt > RC_SETS || n < 5u + 5u * (uint32_t)cnt) {
            ERR(2);
            break;
        }
        for (i = 0; i < cnt; i++) {
            int p = rc_get2(in + 5 + 5 * i), v = rc_get3(in + 7 + 5 * i);
            if (p < P_NPARAMS) {
                const en_param_t *pi = en_param_info(p);
                sets->p[sets->n] = (int16_t)p;
                sets->v[sets->n++] = (int16_t)(v < pi->lo ? pi->lo : v > pi->hi ? pi->hi : v);
            }
        }
        BEGIN(0x04);
        rc_put2(o, sets->n), o += 2;
        END();
        break;
    }
    case 0x05:
        if (n < 5) {
            ERR(2);
            break;
        }
        if (in[3] >= EN_NDRUM) {
            ERR(3);
            break;
        }
        sets->trig = (int8_t)in[3];
        sets->trig_vel = in[4];
        BEGIN(0x05);
        *o++ = in[3];
        END();
        break;
    case 0x06:
        sets->regen = 1;
        BEGIN(0x06);
        END();
        break;
    case 0x07: case 0x08:
        if (n < (in[2] == 0x07 ? 6u : 7u) || in[3] > 3) {
            ERR(in[3] > 3 && n >= 4 ? 3 : 2);
            break;
        }
        sets->vcmd = in[2];
        sets->vkind = in[3];
        sets->ventry = rc_get2(in + 4);
        sets->vtrack = in[2] == 0x08 ? in[6] : 0;
        break;
    case 0x09: {                                    /* NAME piece [len chars]: ask for, or set, a piece's name; the caller answers */
        uint32_t i, len = 0;
        if (n < 4 || in[3] >= EN_NPIECES) {
            ERR(n < 4 ? 2 : 3);
            break;
        }
        if (n > 4) {
            len = in[4];
            if (len > 11 || n != 5u + len) {
                ERR(2);
                break;
            }
            for (i = 0; i < len; i++)
                if (in[5 + i] < 0x20 || in[5 + i] > 0x7E)
                    break;
            if (i < len) {
                ERR(3);
                break;
            }
            for (i = 0; i < len; i++)
                sets->name[i] = (char)in[5 + i];
        }
        sets->name[len] = 0;
        sets->vcmd = 9;
        sets->vkind = n > 4;
        sets->ventry = in[3];
        sets->vtrack = (int)len;
        break;
    }
    case 0x0F:
        sets->lcmd = 0x0F;
        break;
    case 0x10: {
        int cnt, i;
        if (n < 5) {
            ERR(2);
            break;
        }
        cnt = rc_get2(in + 3);
        if (cnt > RC_LOCKS || n < 5u + 5u * (uint32_t)cnt) {
            ERR(2);
            break;
        }
        for (i = 0; i < cnt; i++) {
            const int key = rc_get2(in + 5 + 5 * i), v = rc_get3(in + 7 + 5 * i), f = key & 31;
            const int ok = key >> 9 < EN_NDRUM && (f <= DP_TONE || f == LF_VEL || f == LF_PROB) &&
                           (v == LOCK_NONE || (f == LF_VEL ? v >= 1 && v <= 100 : f == LF_PROB ? v >= 0 && v <= 100 : v >= en_param_info(P_DTRK + f)->lo && v <= en_param_info(P_DTRK + f)->hi));
            if (ok) {
                sets->lkey[sets->nl] = (int16_t)key;
                sets->lval[sets->nl++] = (int16_t)v;
            }
        }
        sets->lcmd = 0x10;
        break;
    }
    case 0x0A: case 0x0C: case 0x0D: case 0x0E: {  /* the player's sounds: the caller (it has the store) answers */
        const uint32_t cmd = in[2], base = cmd == 0x0A ? 4u : cmd == 0x0C ? 7u : cmd == 0x0D ? 5u : 6u;   /* bytes before the name, from in[0] */
        uint32_t i, len = 0;
        if (n < base || in[3] > 3) {
            ERR(n < base ? 2 : 3);
            break;
        }
        if (cmd == 0x0C || cmd == 0x0E) {
            len = in[base - 1];
            if (len > 11 || n != base + len) {
                ERR(2);
                break;
            }
            for (i = 0; i < len; i++)
                if (in[base + i] < 0x20 || in[base + i] > 0x7E)
                    break;
            if (i < len) {
                ERR(3);
                break;
            }
            for (i = 0; i < len; i++)
                sets->name[i] = (char)in[base + i];
        }
        sets->name[len] = 0;
        sets->vcmd = (uint8_t)cmd;
        sets->vkind = in[3];
        sets->vtrack = cmd == 0x0C ? in[4] : 0;
        sets->ventry = cmd == 0x0C ? in[5] : cmd == 0x0A ? 0 : in[4];
        sets->vlen = (int)len;
        if (sets->vtrack >= EN_NDRUM) {
            sets->vcmd = 0;
            ERR(3);
        }
        break;
    }
    default:
        ERR(1);
        break;
    }
#undef BEGIN
#undef END
#undef ERR
    return 1;
}
