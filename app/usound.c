/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* User sounds: voices the player made in the editor and saved in the device, for the pad, the bells, the bass and a drum track.
 * Part of the unity build, after project.c and before voices.c, which puts them first in each kind's library.
 *
 * Where: eight sectors of the flash's data area (0xC0000..0xC7FFF), read in place (plat_data), written as plat_data_write does
 * (bits go from 1 to 0 only, so a record is written whole, and then its state byte). A sector holds 16 records of 256 bytes:
 *   0 state (FF free, 7F used, 3F dead)   1 kind (VK_*)   2 machine (a drum's)   3 settings stored   4 id (the sound's number
 *   within its kind)   5 -   6..7 version (a changed sound is written again with the next, then the old one is marked dead)
 *   8..19 the name (up to 11 characters, 0 at the end)   20.. pairs of (setting 16 bits, value 16 bits), little endian
 * The settings are stored by number, a drum's as track 1's (and the tone and crush the same), so a sound made now still loads in a
 * later build that has more settings (they take their defaults) and on any drum track.
 * One sector is always erased (a spare): when the records run out it is filled from the sector with most dead ones, which is then
 * erased in its turn. At most US_CAP sounds live, so that there are always dead ones to take back. */
#define US_BASE 0xC0000u
#define US_NSEC 8
#define US_SECSZ 4096u
#define US_SLOT 256u
#define US_PER (US_SECSZ / US_SLOT)
#define US_NREC (US_NSEC * US_PER)
#define US_HDR 20
#define US_MAXPAIRS ((US_SLOT - US_HDR) / 4)
#define US_CAP 96                                /* sounds that may live in all */
#define US_KIND_MAX 32                           /* and of one kind */
#define US_NAME 11
enum { UST_FREE = 0xFF, UST_USED = 0x7F, UST_DEAD = 0x3F };

static uint8_t us_n[4];                          /* sounds of each kind (the cache of the records) and where they are, by id */
static uint8_t us_rec[4][US_KIND_MAX];
static uint8_t us_ready;
static int us_total;

static const uint8_t *us_ptr(int i) { return plat_data(US_BASE + (uint32_t)i * US_SLOT); }
static uint16_t us_ver(const uint8_t *r) { return (uint16_t)(r[6] | r[7] << 8); }

static int us_blank(int i)
{
    const uint8_t *r = us_ptr(i);
    uint32_t k;
    if (!r)
        return 0;
    for (k = 0; k < US_SLOT; k++)
        if (r[k] != 0xFF)
            return 0;
    return 1;
}

static int us_sector_erased(int s)
{
    int k;
    for (k = 0; k < (int)US_PER; k++)
        if (!us_blank(s * (int)US_PER + k))
            return 0;
    return 1;
}

/* the cache: every used record, the newest version of each sound, in id order */
static void us_scan(void)
{
    int i, kind;
    memset(us_n, 0, sizeof us_n);
    us_total = 0;
    for (i = 0; i < (int)US_NREC; i++) {
        const uint8_t *r = us_ptr(i);
        int kd, j, at;
        if (!r || r[0] != UST_USED || r[1] > 3 || r[3] > US_MAXPAIRS || r[4] >= US_KIND_MAX)
            continue;
        kd = r[1];
        for (j = 0; j < us_n[kd]; j++)          /* an older version of the same sound (a torn move): the newer one stays */
            if (us_ptr(us_rec[kd][j])[4] == r[4])
                break;
        if (j < us_n[kd]) {
            if (us_ver(us_ptr(us_rec[kd][j])) < us_ver(r))
                us_rec[kd][j] = (uint8_t)i;
            continue;
        }
        for (at = us_n[kd]; at > 0 && us_ptr(us_rec[kd][at - 1])[4] > r[4]; at--)
            us_rec[kd][at] = us_rec[kd][at - 1];
        us_rec[kd][at] = (uint8_t)i;
        us_n[kd]++;
        if (us_n[kd] >= US_KIND_MAX)
            break;
    }
    for (kind = 0; kind < 4; kind++)
        us_total += us_n[kind];
    us_ready = 1;
}
static void us_need(void)
{
    if (!us_ready)
        us_scan();
}

static int usounds_count(int kind)
{
    us_need();
    return kind >= 0 && kind < 4 ? us_n[kind] : 0;
}
static const uint8_t *us_get(int kind, int n)
{
    us_need();
    return kind >= 0 && kind < 4 && n >= 0 && n < us_n[kind] ? us_ptr(us_rec[kind][n]) : 0;
}
static int usound_id(int kind, int n) { const uint8_t *r = us_get(kind, n); return r ? r[4] : -1; }
static int usound_machine(int kind, int n) { const uint8_t *r = us_get(kind, n); return r ? r[2] : 0; }
static const char *usound_name(int kind, int n) { const uint8_t *r = us_get(kind, n); return r ? (const char *)r + 8 : ""; }
static int usound_find(int kind, int id)         /* the place of the sound with this id in its kind's list, or -1 */
{
    int n;
    us_need();
    for (n = 0; n < usounds_count(kind); n++)
        if (usound_id(kind, n) == id)
            return n;
    return -1;
}
/* a setting of a sound by the number it is stored under: 1 and *v if it has it */
static int usound_val(int kind, int n, int id, int16_t *v)
{
    const uint8_t *r = us_get(kind, n);
    int k;
    if (!r)
        return 0;
    for (k = 0; k < r[3]; k++) {
        const uint8_t *q = r + US_HDR + 4 * k;
        if ((q[0] | q[1] << 8) == id) {
            *v = (int16_t)(q[2] | q[3] << 8);
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------ writing --- */
static void us_mark(int i, uint8_t state)        /* a record's state byte: bits only go down */
{
    plat_data_write(US_BASE + (uint32_t)i * US_SLOT, &state, 1);
}

static int us_find_free(void)                    /* a free record in a sector that is in use (not the spare) */
{
    int s, k;
    for (s = 0; s < US_NSEC; s++) {
        if (us_sector_erased(s))
            continue;
        for (k = 0; k < (int)US_PER; k++) {
            const int i = s * (int)US_PER + k;
            const uint8_t *r = us_ptr(i);
            if (r[0] != UST_FREE)
                continue;
            if (us_blank(i))
                return i;
            us_mark(i, UST_DEAD);                /* (a write that was cut short: not to be used) */
        }
    }
    return -1;
}

static int us_gc(void)                           /* the sector with the most dead records into the spare, then erased: 0 ok */
{
    int s, k, best = -1, bd = 0, spare = -1, dst = 0;
    static uint8_t buf[US_SLOT];
    for (s = 0; s < US_NSEC; s++)
        if (us_sector_erased(s)) {
            spare = s;
            break;
        }
    if (spare < 0)
        return -1;
    for (s = 0; s < US_NSEC; s++) {
        int d = 0;
        if (s == spare)
            continue;
        for (k = 0; k < (int)US_PER; k++)
            d += us_ptr(s * (int)US_PER + k)[0] != UST_USED;
        if (d > bd) {
            bd = d;
            best = s;
        }
    }
    if (best < 0)
        return -1;
    for (k = 0; k < (int)US_PER; k++) {
        const int i = best * (int)US_PER + k;
        const uint8_t *r = us_ptr(i);
        if (r[0] != UST_USED)
            continue;
        memcpy(buf, r, US_SLOT);
        buf[0] = 0xFF;
        if (plat_data_write(US_BASE + (uint32_t)(spare * (int)US_PER + dst) * US_SLOT, buf, US_SLOT))
            return -2;
        us_mark(spare * (int)US_PER + dst, UST_USED);
        dst++;
    }
    return plat_data_erase(US_BASE + (uint32_t)best * US_SECSZ) ? -2 : 0;
}

static int us_alloc(void)                        /* a record to write: its number, or < 0 */
{
    int i = us_find_free(), s, ne = 0, first = -1;
    if (i >= 0)
        return i;
    for (s = 0; s < US_NSEC; s++)
        if (us_sector_erased(s)) {
            ne++;
            if (first < 0)
                first = s;
        }
    if (ne >= 2)
        return first * (int)US_PER;
    if (ne == 1) {
        const int rc = us_gc();
        if (rc)
            return rc;
        return us_alloc();                       /* (the spare is in use now, or there are two) */
    }
    return -1;
}

static int usound_names_ok(const char *name, int len)
{
    int i;
    if (len < 0 || len > US_NAME)
        return 0;
    for (i = 0; i < len; i++)
        if ((uint8_t)name[i] < 0x20 || (uint8_t)name[i] > 0x7E)
            return 0;
    return 1;
}

static void voices_changed(void);                /* voices.c: the library is built again */

/* Save the layer's sound (kind: VK_*, track: the drum track) as sound id (0xFF: a new one), under the name. The sound's id, or
 * -1 full (too many sounds), -2 the flash did not take it */
static int usound_save(int kind, int track, int id, const char *name, int len)
{
    static uint8_t buf[US_SLOT];
    int idx[VOICE_MAX], canon[VOICE_MAX], n, k, rec, old = -1, ver = 1, mach = 0;
    us_need();
    if (kind < 0 || kind > 3 || !usound_names_ok(name, len))
        return -3;
    if (id != 0xFF) {
        old = usound_find(kind, id);
        if (old < 0)
            return -3;
        ver = us_ver(us_get(kind, old)) + 1;
    } else {
        if (us_total >= US_CAP || us_n[kind] >= US_KIND_MAX)
            return -1;
        for (id = 0; id < US_KIND_MAX && usound_find(kind, id) >= 0; id++)
            ;
    }
    n = voice_idx(kind, kind == VK_DRUM ? track : 0, idx);
    voice_idx(kind, 0, canon);
    if (n > (int)US_MAXPAIRS)
        return -3;
    if (kind == VK_DRUM)
        mach = proj.par[P_TRK(track, DP_MACH)];
    memset(buf, 0xFF, sizeof buf);
    buf[1] = (uint8_t)kind;
    buf[2] = (uint8_t)mach;
    buf[3] = (uint8_t)n;
    buf[4] = (uint8_t)id;
    buf[5] = 0;
    buf[6] = (uint8_t)(ver & 0xFF);
    buf[7] = (uint8_t)(ver >> 8);
    memset(buf + 8, 0, 12);
    memcpy(buf + 8, name, (uint32_t)len);
    for (k = 0; k < n; k++) {
        const int v = proj.par[idx[k]];
        uint8_t *q = buf + US_HDR + 4 * k;
        q[0] = (uint8_t)(canon[k] & 0xFF), q[1] = (uint8_t)(canon[k] >> 8);
        q[2] = (uint8_t)(v & 0xFF), q[3] = (uint8_t)((v >> 8) & 0xFF);
    }
    rec = us_alloc();
    if (rec < 0)
        return rec == -1 ? -1 : -2;
    {
        const int oldrec = old >= 0 ? us_rec[kind][old] : -1;   /* (us_alloc may have moved records: look again) */
        const int oldid = id;
        buf[0] = 0xFF;
        if (plat_data_write(US_BASE + (uint32_t)rec * US_SLOT, buf, US_SLOT))
            return -2;
        us_mark(rec, UST_USED);
        (void)oldrec;
        us_scan();
        if (old >= 0) {                          /* the old version is dead now: every older record of this sound */
            int i;
            for (i = 0; i < (int)US_NREC; i++) {
                const uint8_t *r = us_ptr(i);
                if (i != rec && r[0] == UST_USED && r[1] == kind && r[4] == oldid)
                    us_mark(i, UST_DEAD);
            }
            us_scan();
        }
    }
    voices_changed();
    return id;
}

static int usound_delete(int kind, int id)
{
    int i;
    us_need();
    if (usound_find(kind, id) < 0)
        return -3;
    for (i = 0; i < (int)US_NREC; i++) {
        const uint8_t *r = us_ptr(i);
        if (r[0] == UST_USED && r[1] == kind && r[4] == id)
            us_mark(i, UST_DEAD);
    }
    us_scan();
    voices_changed();
    return id;
}

static int usound_rename(int kind, int id, const char *name, int len)    /* the same settings under another name: a new version */
{
    static uint8_t buf[US_SLOT];
    int n = usound_find(kind, id), rec, i;
    const uint8_t *r;
    if (n < 0 || !usound_names_ok(name, len))
        return -3;
    r = us_get(kind, n);
    memcpy(buf, r, US_SLOT);
    buf[0] = 0xFF;
    memset(buf + 8, 0, 12);
    memcpy(buf + 8, name, (uint32_t)len);
    {
        const int ver = us_ver(r) + 1;
        buf[6] = (uint8_t)(ver & 0xFF);
        buf[7] = (uint8_t)(ver >> 8);
    }
    rec = us_alloc();
    if (rec < 0)
        return rec == -1 ? -1 : -2;
    if (plat_data_write(US_BASE + (uint32_t)rec * US_SLOT, buf, US_SLOT))
        return -2;
    us_mark(rec, UST_USED);
    for (i = 0; i < (int)US_NREC; i++) {
        const uint8_t *q = us_ptr(i);
        if (i != rec && q[0] == UST_USED && q[1] == kind && q[4] == id)
            us_mark(i, UST_DEAD);
    }
    us_scan();
    voices_changed();
    return id;
}
