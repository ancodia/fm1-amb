/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* AMB-1 project: one flash object (OBJ_PROJ). A project of another format, or none, gives the
 * defaults. Part of the unity build, after app.h.
 *
 * The pieces (their recipes are the engine's, en_piece): each keeps its own settings as you leave it;
 * Tune and MIDI out are global. */
project_t proj;

const char *piece_name(int i) { return en_piece_name(i); }

static int global_par(int p) { return p == P_TUNE || p == P_MIDI || p == P_CTLCH || p == P_CCOUT || (p >= P_MPAD && p <= P_MPULSE); }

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

/* settings this build has and the saved project (format 5) does not: their defaults, everywhere */
static void fill_new(void)
{
    int i, p;
    for (p = proj.npar; p < P_NPARAMS; p++) {
        proj.par[p] = en_param_info(p)->def;
        for (i = 0; i < NPIECES; i++)
            proj.slot[i].par[p] = en_param_info(p)->def;
    }
    if (proj.npar < P_NPARAMS)
        proj.npar = P_NPARAMS;
}

int project_load(void)
{
    static union {
        project_t now;
        project_v3_t v3;
        project_v4_t v4;
    } buf;
    int n;
    memset(&buf, 0, sizeof buf);
    n = plat_store_load(OBJ_PROJ, &buf, sizeof buf);
    if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 3u) {
        from_v3(&buf.v3);
    } else if (n >= 8 && buf.now.magic == PROJ_MAGIC && buf.now.format == 4u) {
        from_v4(&buf.v4);
    } else {
        proj = buf.now;
        if (n >= 8 && proj.magic == PROJ_MAGIC && proj.format == PROJ_FORMAT && proj.npar >= V4_NPARAMS &&
            proj.npar <= PROJ_NPAR_MAX)
            fill_new();
        else
            proj.format = 0;
    }
    if (n >= 8 && project_valid()) {
        for (n = P_MPAD; n <= P_MPULSE; n++)         /* a mute is a performance switch: a start is never silent */
            proj.par[n] = 0;
        return 0;
    }
    project_defaults();
    return -1;
}

int project_save(void)
{
    keep();
    return plat_store_save(OBJ_PROJ, &proj, sizeof proj);
}

void project_piece(int i)
{
    keep();
    proj.piece = (uint8_t)((i % NPIECES + NPIECES) % NPIECES);
    take(&proj.slot[proj.piece]);
}

void project_piece_reset(void)
{
    slot_t s;
    recipe(proj.piece, &s);
    take(&s);
}

void project_apply(void)
{
    int i;
    for (i = 0; i < P_NPARAMS; i++)
        en_set(i, proj.par[i]);
    en_pool(proj.pool);
}
