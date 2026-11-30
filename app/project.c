/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* AMB-1 project: one flash object (OBJ_PROJ). A project of another format, or none, gives the
 * defaults. Part of the unity build, after app.h.
 *
 * The pieces (their recipes are the engine's, en_piece): each keeps its own settings as you leave it;
 * Tune and MIDI out are global. */
project_t proj;

const char *piece_name(int i)
{
    i = (unsigned)i < NPIECES ? i : 0;
    return proj.name[i][0] ? proj.name[i] : en_piece_name(i);
}

static int global_par(int p) { return p == P_TUNE || p == P_MIDI || p == P_CTLCH || p == P_CCOUT || p == P_AOUT || p == P_ENTER || p == P_USBAUDIO || (p >= P_CLKIN && p <= P_GLOBAL_END) || (p >= P_MPAD && p <= P_MPULSE) || (p >= P_DMUTE && p <= P_DMUTE_END); }

static void recipe(int i, slot_t *s) { en_piece(i, s->par, &s->pool); }

static void take(const slot_t *s)                /* a piece's settings into play, the globals kept */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        if (!global_par(p))
            proj.par[p] = s->par[p];
    proj.pool = s->pool;
}

static void keep(void)                           /* the piece playing, into its slot */
{
    int p;
    for (p = 0; p < P_NPARAMS; p++)
        proj.slot[proj.piece].par[p] = proj.par[p];
    proj.slot[proj.piece].pool = proj.pool;
}

void project_defaults(void)
{
    int i;
    memset(&proj, 0, sizeof proj);
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.npar = P_NPARAMS;
    for (i = 0; i < NPIECES; i++)
        recipe(i, &proj.slot[i]);
    for (i = 0; i < P_NPARAMS; i++)
        proj.par[i] = en_param_info(i)->def;
    take(&proj.slot[0]);
    proj.leds = 1;
}

static int pool_ok(uint32_t p)                   /* the root and at least two more notes */
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return (p & 1u) && !(p >> 12) && n >= 3;
}

static int pars_ok(const int16_t *par)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++) {
        const en_param_t *p = en_param_info(i);
        if (par[i] < p->lo || par[i] > p->hi)
            return 0;
    }
    return 1;
}

static int project_valid(void)                  /* an older format: the recipes again */
{
    int i;
    if (proj.magic != PROJ_MAGIC || !pool_ok(proj.pool) || !pars_ok(proj.par))
        return 0;
    if (proj.format != PROJ_FORMAT || proj.piece >= NPIECES)
        return 0;
    for (i = 0; i < NPIECES; i++)
        if (!pool_ok(proj.slot[i].pool) || !pars_ok(proj.slot[i].par))
            return 0;
    return 1;
}

/* The older formats: format 3 (0.9 before the layer pages) saved 23 settings a piece, format 4 the 28 up to Hats.
 * Carried over: each piece's own, the new ones from its recipe */
#define V3_NPARAMS (P_PADTONE + 1)
#define V4_NPARAMS (P_HATS + 1)
typedef struct {
    int16_t par[V3_NPARAMS];
    uint16_t pool;
} slot_v3_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V3_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v3_t slot[NPIECES];
    uint8_t rsv[16];
} project_v3_t;
typedef struct {
    int16_t par[V4_NPARAMS];
    uint16_t pool;
} slot_v4_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[V4_NPARAMS];
    uint16_t pool;
    uint8_t leds, piece, rsv0[2];
    slot_v4_t slot[NPIECES];
    uint8_t rsv[16];
} project_v4_t;

/* an older project: its n settings (the playing piece's, and each slot's) over the recipes */
static void from_old(int n, const int16_t *cur, uint16_t pool, uint8_t leds, uint8_t piece, const int16_t *slot_par,
                     const uint16_t *slot_pool, int stride)
{
    slot_t r;
    int i, p;
    proj.magic = PROJ_MAGIC;
    proj.format = PROJ_FORMAT;
    proj.npar = P_NPARAMS;
    proj.pool = pool;
    proj.leds = leds;
    proj.piece = piece < NPIECES ? piece : 0;
    for (i = 0; i < NPIECES; i++) {
        recipe(i, &r);
        for (p = 0; p < P_NPARAMS; p++)
            proj.slot[i].par[p] = p < n ? slot_par[i * stride + p] : r.par[p];
        proj.slot[i].pool = slot_pool[i];
    }
    recipe(proj.piece, &r);
    for (p = 0; p < P_NPARAMS; p++)
        proj.par[p] = p < n ? cur[p] : r.par[p];
}

static void from_v3(const project_v3_t *o)
{
    uint16_t sp[NPIECES];
    int i;
    for (i = 0; i < NPIECES; i++)
        sp[i] = o->slot[i].pool;
    from_old(V3_NPARAMS, o->par, o->pool, o->leds, o->piece, o->slot[0].par, sp, (int)(sizeof o->slot[0] / 2));
}

static void from_v4(const project_v4_t *o)
{
    uint16_t sp[NPIECES];
    int i;
    for (i = 0; i < NPIECES; i++)
        sp[i] = o->slot[i].pool;
    from_old(V4_NPARAMS, o->par, o->pool, o->leds, o->piece, o->slot[0].par, sp, (int)(sizeof o->slot[0] / 2));
}

/* A save from before the drum kit has the thump's and hats' own settings (P_KDROP..P_HNOISE, now retired): they become the
 * kit's tracks 1 to 3 (the thump, the closed hat, the open hat), so a piece keeps its sound */
static void legacy_kit(int16_t *par)
{
    static const struct { int to, from; } MAP[] = {
        {P_TRK(0, DP_SWEEP), P_KDROP}, {P_TRK(0, DP_SWEEPT), P_KGLIDE}, {P_TRK(0, DP_DECAY), P_KDECAY}, {P_TRK(0, DP_LEVEL), P_KLVL},
        {P_TRK(1, DP_DECAY), P_HDECAY}, {P_TRK(1, DP_LEVEL), P_CLVL}, {P_TRK(2, DP_LEVEL), P_OLVL},
        {P_TRK(1, DP_COLOUR), P_HMETAL}, {P_TRK(2, DP_COLOUR), P_HMETAL}, {P_TRK(1, DP_SHAPE), P_HNOISE}, {P_TRK(2, DP_SHAPE), P_HNOISE},
    };
    unsigned i;
    for (i = 0; i < sizeof MAP / sizeof MAP[0]; i++) {
        const en_param_t *pi = en_param_info(MAP[i].to);
        int v = par[MAP[i].from];
        par[MAP[i].to] = (int16_t)(v < pi->lo ? pi->lo : v > pi->hi ? pi->hi : v);
    }
}

/* settings this build has and the saved project (format 5) does not: their defaults, everywhere */
static void fill_new(void)
{
    int i, p;
    const int had = proj.npar;
    for (p = proj.npar; p < P_NPARAMS; p++) {
        proj.par[p] = en_param_info(p)->def;
        for (i = 0; i < NPIECES; i++)
            proj.slot[i].par[p] = en_param_info(p)->def;
    }
    if (had > P_HNOISE && had <= P_DMODE) {      /* made before the kit: its pulse settings go to the tracks */
        legacy_kit(proj.par);
        for (i = 0; i < NPIECES; i++)
            legacy_kit(proj.slot[i].par);
    }
    if (proj.npar < P_NPARAMS)
        proj.npar = P_NPARAMS;
}

/* the stored project (format 5: the first PROJ_NPAR_DISK settings) and the kit object (the rest, if it is of the same save) */
static void from_disk(const project_disk_t *d, const kit_disk_t *k, int kit_n)
{
    int i, p;
    proj.magic = d->magic;
    proj.format = d->format;
    proj.pool = d->pool;
    proj.leds = d->leds;
    proj.piece = d->piece;
    proj.npar = d->npar;
    proj.seq = d->seq;
    for (p = 0; p < PROJ_NPAR_DISK; p++)
        proj.par[p] = d->par[p];
    for (i = 0; i < NPIECES; i++) {
        proj.slot[i].pool = d->slot[i].pool;
        for (p = 0; p < PROJ_NPAR_DISK; p++)
            proj.slot[i].par[p] = d->slot[i].par[p];
    }
    if (d->npar == PROJ_NPAR_DISK && kit_n >= (int)(sizeof(kit_disk_t) - sizeof k->name) && k->magic == KIT_MAGIC && k->seq == d->seq &&
        k->npar > PROJ_NPAR_DISK && k->npar <= PROJ_NPAR_MAX) {
        for (p = PROJ_NPAR_DISK; p < k->npar; p++) {
            proj.par[p] = k->par[p - PROJ_NPAR_DISK];
            for (i = 0; i < NPIECES; i++)
                proj.slot[i].par[p] = k->slot[i][p - PROJ_NPAR_DISK];
        }
        proj.npar = k->npar;
        if (kit_n >= (int)sizeof *k) {                 /* the names (an older object has none), kept if they are text */
            for (i = 0; i < NPIECES; i++) {
                int j, ok = 1;
                for (j = 0; j < PIECE_NAME; j++)
                    ok &= k->name[i][j] == 0 || (k->name[i][j] >= 0x20 && k->name[i][j] <= 0x7E);
                if (ok)
                    for (j = 0; j < PIECE_NAME; j++)
                        proj.name[i][j] = k->name[i][j];
            }
        }
    }
}

int project_load(void)
{
    static union {
        project_disk_t now;
        project_v3_t v3;
        project_v4_t v4;
    } buf;
    static kit_disk_t kit;
    int n;
    memset(&buf, 0, sizeof buf);
    memset(&kit, 0, sizeof kit);
    memset(&proj, 0, sizeof proj);
    n = plat_store_load(OBJ_PROJ, &buf, sizeof buf);
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 3u) {
        from_v3(&buf.v3);
    } else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 4u) {
        from_v4(&buf.v4);
    } else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == PROJ_FORMAT && buf.now.npar >= V4_NPARAMS &&
               buf.now.npar <= PROJ_NPAR_DISK) {
        from_disk(&buf.now, &kit, buf.now.npar == PROJ_NPAR_DISK ? plat_store_load(OBJ_KIT, &kit, sizeof kit) : -1);
        fill_new();
    } else {
        proj.format = 0;
    }
    if (n >= 8 && project_valid()) {
        for (n = P_MPAD; n <= P_MPULSE; n++)         /* a mute is a performance switch: a start is never silent */
            proj.par[n] = 0;
        for (n = P_DMUTE; n <= P_DMUTE_END; n++)
            proj.par[n] = 0;
        proj.par[P_STUTTER] = 0;                     /* (and a stutter is held, never kept) */
        return 0;
    }
    project_defaults();
    return -1;
}

int project_save(void)
{
    static project_disk_t d;
    static kit_disk_t k;
    int i, p, r;
    keep();
    proj.seq++;
    memset(&d, 0, sizeof d);
    d.magic = proj.magic;
    d.format = PROJ_FORMAT;
    d.pool = proj.pool;
    d.leds = proj.leds;
    d.piece = proj.piece;
    d.npar = (uint16_t)(P_NPARAMS < PROJ_NPAR_DISK ? P_NPARAMS : PROJ_NPAR_DISK);
    d.seq = proj.seq;
    for (p = 0; p < d.npar; p++)
        d.par[p] = proj.par[p];
    for (i = 0; i < NPIECES; i++) {
        d.slot[i].pool = proj.slot[i].pool;
        for (p = 0; p < d.npar; p++)
            d.slot[i].par[p] = proj.slot[i].par[p];
    }
    if (P_NPARAMS > PROJ_NPAR_DISK) {                /* the kit first: the project is what makes it count */
        memset(&k, 0, sizeof k);
        k.magic = KIT_MAGIC;
        k.seq = proj.seq;
        k.npar = (uint16_t)P_NPARAMS;
        for (i = 0; i < NPIECES; i++)
            for (p = 0; p < PIECE_NAME; p++)
                k.name[i][p] = proj.name[i][p];
        for (p = PROJ_NPAR_DISK; p < P_NPARAMS; p++) {
            k.par[p - PROJ_NPAR_DISK] = proj.par[p];
            for (i = 0; i < NPIECES; i++)
                k.slot[i][p - PROJ_NPAR_DISK] = proj.slot[i].par[p];
        }
        r = plat_store_save(OBJ_KIT, &k, sizeof k);
        if (r)
            return r;
    }
    return plat_store_save(OBJ_PROJ, &d, sizeof d);
}

void project_piece(int i)
{
    keep();
    proj.piece = (uint8_t)((i % NPIECES + NPIECES) % NPIECES);
    take(&proj.slot[proj.piece]);
}

void project_apply(void)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, proj.par[i]);
    en_pool(proj.pool);
}
