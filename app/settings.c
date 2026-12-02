/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* KHR-1's settings: the one place a setting is read, ranged and written, whoever asks. Part of the unity build, included by ui.c.
 *
 *   settings_get / settings_range / settings_set   a knob (a setting, or a virtual knob: K_*): what it holds, its range, and a write that clamps,
 *                    is kept for UNDO, goes to the engine and marks the project unsaved. The panel, the editor and a DAW all write here.
 *   settings_put     a setting as the computer sets it (a mode brings its scale; a CC or NRPN lane is not kept as undo steps)
 *   settings_batch_begin / _end   writes between them are one undo step
 *   set_mode, set_piece, regenerate, lock_write ...   the larger writes (a mode, a piece, new patterns, a step lock)
 *   sctx             the panel's context a virtual knob is read in (the drum track and voice kind being set up, the steps held); the
 *                    panel moves it, an editor's write to a track knob uses what it was left at
 * What it tells the screen (say, warn, mark_dirty) is ui.c's, declared here. */
static void say_as(const char *a, const char *b, uint32_t flags);
static void say(const char *a, const char *b);
static void warn(const char *a, const char *b);
static void mark_dirty(void);
static void itoa_u(uint32_t v, char *b);
static void sp_piece(void);

/* the four knobs of each page: a parameter, or one of these; and what the knob is called there */
enum { K_LEDS = 400, K_CPU, K_SPK, K_NONE,              /* the knobs that are not engine settings: above any setting the project can hold */
       K_TRACK, K_VPAD, K_VBELLS, K_VBASS, K_VDRUM,   /* the drum track being set up; a voice of the pad, bells, bass, or the track's */
       K_THITS, K_TSTEPS, K_TTURN, K_TCHOKE, K_TLEVEL, K_TPAN,   /* the track's own settings, as P_TRK(track, ...) */
       K_VTYPE,                                        /* the kind of drum (machine) the voice list is of: 0 all */
       K_TREVERB, K_TECHO, K_TNOTE,
       K_TFILT, K_TCRUSH, K_TGLITCH,                    /* the track's tone and crush, and whether it takes the stutter (a bit of Stutter drums) */
       K_TSND0, K_TSND7 = K_TSND0 + 7,
       K_SL0, K_SL8 = K_SL0 + 8, K_SVEL, K_SPROB };   /* a held step's locks: its field of the track's sound (K_SL0 + DP_*), its level, its chance */               /* the track's pitch, follow, decay, sweep, sweep time, colour, shape, tone: what each is depends on its machine */
_Static_assert(PROJ_NPAR_MAX < K_LEDS, "a setting's number would be taken for a knob that is not one");
/* what each of those eight is called for each machine ("": the machine has no such setting) */
static const char *const MACH_LABEL[DM_N][8] = {
    {"", "", "", "", "", "", "", ""},
    {"Note", "Follow", "Decay", "Sweep", "Speed", "Click", "Drive", ""},
    {"Body", "", "Decay", "Sweep", "Speed", "Noise", "Snap", "N tone"},
    {"Tuning", "", "Decay", "", "", "Metal", "Noise", "Bright"},
    {"Note", "Follow", "Decay", "Sweep", "Speed", "Bend", "Ratio", ""},
    {"Note", "Follow", "Decay", "Sweep", "Speed", "2nd harm", "3rd harm", ""},
    {"", "", "Decay", "", "", "Reson", "Bursts", "N pitch"},
};

static struct {
    uint8_t vtype;                     /* the kind of drum (machine) the Kit page's voice list is of (0: all) */
    uint8_t track;                     /* the drum track the Kit and Drum pages are setting up (0..5) */
    uint16_t step_held, step_used;     /* the step keys held; those that were held for the Step page or a lock (no tap on release) */
    uint8_t vsel[4];                   /* the voice last picked in each kind (shown while the layer's sound is none of the list's) */
} sctx;

/* THE STEP PAGES: hold a step key on the Kit pages and the Step pages show that step's own sound, as locks over the track's: machine, pitch, level,
 * chance (Step), decay, colour, shape, sweep (Step 2), sweep speed, tone (Step 3). A knob's lowest place is "Track": not locked. With several steps held a
 * knob sets them all. A tap (let go within STEP_HOLD) still cycles off, hit, accent. */
#define STEP_HOLD 300u
static int step_generated(void) { return proj.par[P_HITS] > 0 && !proj.par[P_DMODE]; }
static int lock_slot(int t, int s)                /* the key's step for step s of track t: the slot, or (generated, Lock follow) its hit's number; -1: none */
{
    if (step_generated() && proj.par[P_LKFOLLOW])
        return en_drum_hit[t][s];
    return s;
}
static int step_first(void)
{
    int s;
    for (s = 0; s < 16; s++)
        if (sctx.step_held >> s & 1u)
            return s;
    return 0;
}
static int step_lock_get(int f)                   /* the first held step's lock on a field, LOCK_NONE if none */
{
    const int ks = lock_slot(sctx.track, step_first());
    return ks < 0 ? LOCK_NONE : project_lock_get(LOCK_KEY(sctx.track, ks, f));
}
static int step_machine(void)
{
    const int m = step_lock_get(DP_MACH);
    return m != LOCK_NONE ? m : proj.par[P_TRK(sctx.track, DP_MACH)];
}
static int is_step_knob(int k) { return k >= K_SL0 && k <= K_SPROB; }
static int step_field(int k) { return k == K_SVEL ? LF_VEL : k == K_SPROB ? LF_PROB : k - K_SL0; }
static void step_range(int k, int *lo, int *hi)   /* the values a lock can have (the knob has one more place under: Track) */
{
    const int f = step_field(k);
    if (f == LF_VEL) {
        *lo = 1;
        *hi = 100;
    } else if (f == LF_PROB) {
        *lo = 0;
        *hi = 100;
    } else {
        *lo = en_param_info(P_TRK(sctx.track, f))->lo;
        *hi = en_param_info(P_TRK(sctx.track, f))->hi;
    }
}

/* ------------------------------------------------------------ values --- */
/* the Drum page's knobs are the chosen track's own settings */
static int kres(int k)
{
    static const uint8_t DP[6] = {DP_GHITS, DP_STEPS, DP_GTURN, DP_CHOKES, DP_LEVEL, DP_PAN};
    if (k >= K_TSND0 && k <= K_TSND7) {          /* the sound's eight: those the track's machine has */
        const int m = proj.par[P_TRK(sctx.track, DP_MACH)];
        return MACH_LABEL[m < DM_N ? m : 0][k - K_TSND0][0] ? P_TRK(sctx.track, DP_PITCH + k - K_TSND0) : K_NONE;
    }
    if (is_step_knob(k)) {                       /* a held step's: the fields the effective machine has */
        const int f = step_field(k), m = step_machine();
        if (f >= DP_PITCH && f <= DP_TONE && !MACH_LABEL[m < DM_N ? m : 0][f - DP_PITCH][0])
            return K_NONE;
        return k;
    }
    if (k == K_TFILT || k == K_TCRUSH)
        return P_DFX + 2 * sctx.track + (k == K_TCRUSH);
    if (k == K_TREVERB || k == K_TECHO || k == K_TNOTE)
        return P_TRK(sctx.track, k == K_TREVERB ? DP_REVERB : k == K_TECHO ? DP_ECHO : DP_NOTE);
    return k >= K_THITS && k <= K_TPAN ? P_TRK(sctx.track, DP[k - K_THITS]) : k;
}
static int voice_kind(int k) { return k == K_VPAD ? VK_PAD : k == K_VBELLS ? VK_BELLS : k == K_VBASS ? VK_BASS : VK_DRUM; }
static int is_voice_knob(int k) { return k >= K_VPAD && k <= K_VDRUM; }
/* the drum voices, of one kind of drum at a time (the Type knob; 0: all of them): the entries of the library of that machine, in order */
static int dvoice_machine(int i)
{
    voice_t v;
    if (!voice_entry(VK_DRUM, i, &v))
        return 0;
    return v.piece < 0 ? v.track : en_piece_value(v.piece, P_TRK(v.track, DP_MACH));
}
static int dfilt_count(void)
{
    int i, n = 0;
    for (i = 0; i < voices_count(VK_DRUM); i++)
        n += !sctx.vtype || dvoice_machine(i) == sctx.vtype;
    return n;
}
static int dfilt_nth(int n)                      /* the library entry of the n-th voice of the kind, or -1 */
{
    int i;
    for (i = 0; i < voices_count(VK_DRUM); i++)
        if ((!sctx.vtype || dvoice_machine(i) == sctx.vtype) && n-- == 0)
            return i;
    return -1;
}
static int dfilt_pos(int entry)                  /* the place of a library entry in the list of the kind, or -1 */
{
    int i, n = 0;
    for (i = 0; i < voices_count(VK_DRUM); i++)
        if (!sctx.vtype || dvoice_machine(i) == sctx.vtype) {
            if (i == entry)
                return n;
            n++;
        }
    return -1;
}
static int vent(int kind, int pos) { return kind == VK_DRUM ? dfilt_nth(pos) : pos; }   /* a place in a voice list: its library entry */
/* a voice knob's value: the entry the sound is, else the last picked; the drum's has "Off" before the list */
static int voice_cur(int k, int *known)
{
    const int kind = voice_kind(k);
    int c = voice_current(kind, kind == VK_DRUM ? sctx.track : 0);
    if (kind == VK_DRUM && !proj.par[P_TRK(sctx.track, DP_MACH)]) {
        *known = 1;
        return 0;
    }
    if (kind == VK_DRUM && c >= 0)
        c = dfilt_pos(c);                        /* (a sound of another kind of drum than the list shows: Custom here) */
    *known = c >= 0;
    return c >= 0 ? c + (kind == VK_DRUM) : sctx.vsel[kind];
}

static int settings_get(int k)
{
    k = kres(k);
    if (k < P_NPARAMS)
        return proj.par[k];
    if (is_step_knob(k)) {                       /* the lock of the first step held; under its lowest, Track */
        int lo, hi;
        const int v = step_lock_get(step_field(k));
        step_range(k, &lo, &hi);
        return v == LOCK_NONE ? lo - 1 : v;
    }
    if (k == K_TRACK)
        return sctx.track;
    if (k == K_VTYPE)
        return sctx.vtype;
    if (is_voice_knob(k)) {
        int known;
        return voice_cur(k, &known);
    }
    if (k == K_LEDS)
        return proj.leds;
    if (k == K_CPU)
        return (int)plat_cpu_pct();
    if (k == K_SPK)                              /* the speaker is Audio out's other side: on unless USB only */
        return !proj.par[P_AOUT];
    if (k == K_TGLITCH)                          /* the track's bit of Stutter drums */
        return proj.par[P_STDRUMS] >> sctx.track & 1;
    return 0;
}
static void settings_range(int k, int *lo, int *hi)
{
    k = kres(k);
    if (is_step_knob(k)) {
        step_range(k, lo, hi);
        (*lo)--;
        return;
    }
    if (is_voice_knob(k)) {
        *lo = 0;
        *hi = voice_kind(k) == VK_DRUM ? dfilt_count() : voices_count(voice_kind(k)) - 1;
        return;
    }
    if (k == K_VTYPE) {
        *lo = 0;
        *hi = DM_N - 1;
        return;
    }
    if (k == K_TRACK) {
        *lo = 0;
        *hi = EN_NDRUM - 1;
        return;
    }
    if (k < P_NPARAMS) {
        *lo = en_param_info(k)->lo;
        *hi = en_param_info(k)->hi;
    } else {
        *lo = 0;
        *hi = k == K_LEDS ? 2 : k == K_CPU ? 100 : k == K_SPK || k == K_TGLITCH ? 1 : 0;
    }
}

/* UNDO and REDO (EDIT + the first two white keys). What the panel or the editor changes is kept as steps: a setting's old and new value.
 * A sweep of one knob (changes of the same setting less than UNDO_GAP apart) is one step, and so is anything that sets many at a time (a voice, new
 * patterns, clearing the piece: undo_begin .. undo_end). What comes in as a CC or NRPN is not kept (a DAW's lane would fill it), nor
 * are the mutes and the stutter (the hands' switches). A new piece starts with none. */
#define UNDO_N 128
#define UNDO_START 0x8000u                       /* an entry that starts a step */
#define UNDO_POOL 0x3FFu                         /* the scale, not a setting */
#define UNDO_LOCK 0x1000                         /* a step lock: this plus its key (the settings' ids are below it) */
#define UNDO_GAP 700u
static struct {
    uint16_t id;
    int16_t from, to;
} undo_e[UNDO_N];
static uint8_t undo_cnt, undo_cur;               /* the entries kept, and how many of them are in force (the rest can be redone) */
static uint8_t undo_hold, undo_fresh, undo_off;  /* a step is open, nothing written to it yet; recording off (undoing, a CC) */
static uint32_t undo_t;
static void undo_begin(void)
{
    undo_hold = 1;
    undo_fresh = 1;
}
static void undo_end(void)
{
    undo_hold = 0;
    undo_t = 0;
}
static void undo_clear(void) { undo_cnt = undo_cur = 0; }
static int untracked(int k) { return (k >= P_MPAD && k <= P_MPULSE) || (k >= P_DMUTE && k <= P_DMUTE_END) || k == P_STUTTER; }
static void undo_note(int id, int from, int to)
{
    const uint32_t now = plat_ms();
    int start;
    if (undo_off || from == to)
        return;
    if (undo_cur < undo_cnt)                     /* a change after an undo: what was undone can no longer be redone */
        undo_cnt = undo_cur;
    if (undo_hold) {
        start = undo_fresh;
        undo_fresh = 0;
    } else {
        start = !undo_cnt || !undo_t || now - undo_t > UNDO_GAP || id == (int)UNDO_POOL || (int)(undo_e[undo_cnt - 1].id & 0x7FFFu) != id;
    }
    undo_t = now;
    if (undo_cnt == UNDO_N) {                    /* full: the oldest step goes */
        unsigned g = 1, i;
        while (g < undo_cnt && !(undo_e[g].id & UNDO_START))
            g++;
        for (i = g; i < undo_cnt; i++)
            undo_e[i - g] = undo_e[i];
        undo_cnt = (uint8_t)(undo_cnt - g);
    }
    undo_e[undo_cnt].id = (uint16_t)(id | (start ? UNDO_START : 0));
    undo_e[undo_cnt].from = (int16_t)from;
    undo_e[undo_cnt].to = (int16_t)to;
    undo_cnt++;
    undo_cur = undo_cnt;
}
static void settings_set(int k, int v);
static void undo_apply(int id, int v)
{
    if (id >= UNDO_LOCK) {                       /* a step lock (the key under it) */
        project_lock_set(id - UNDO_LOCK, v);
        mark_dirty();
    } else if (id == (int)UNDO_POOL) {
        proj.pool = (uint16_t)v;
        en_pool(proj.pool);
        mark_dirty();
    } else {
        settings_set(id, v);
    }
}
static void undo_step(int dir)                   /* -1 undo, 1 redo */
{
    char t[16];
    int n = 0, e;
    if (dir < 0) {
        if (!undo_cur) {
            warn("NOTHING TO", "UNDO");
            return;
        }
        e = undo_cur - 1;
        while (e > 0 && !(undo_e[e].id & UNDO_START))
            e--;
        undo_off = 1;
        for (n = undo_cur - 1; n >= e; n--)
            undo_apply(undo_e[n].id & 0x7FFFu, undo_e[n].from);
        undo_off = 0;
        n = undo_cur - e;
        undo_cur = (uint8_t)e;
    } else {
        if (undo_cur >= undo_cnt) {
            warn("NOTHING TO", "REDO");
            return;
        }
        e = undo_cur;
        undo_off = 1;
        do {
            undo_apply(undo_e[e].id & 0x7FFFu, undo_e[e].to);
            e++;
            n++;
        } while (e < undo_cnt && !(undo_e[e].id & UNDO_START));
        undo_off = 0;
        undo_cur = (uint8_t)e;
    }
    undo_t = 0;
    itoa_u((uint32_t)n, t);
    {
        int l = 0;
        while (t[l])
            l++;
        memcpy(t + l, n == 1 ? " CHANGE" : " CHANGES", 9);
    }
    say(dir < 0 ? "UNDO" : "REDO", t);
}

static void step_lock_put(int k, int v);
static void settings_set(int k, int v)
{
    int lo, hi;
    if (k == K_CPU || k == K_NONE)
        return;
    k = kres(k);
    settings_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == settings_get(k)) {                      /* nothing to do, unless a voice knob shows its last pick while the sound is none of the list's */
        int known = 1;
        if (is_voice_knob(k))
            voice_cur(k, &known);
        if (known)
            return;
    }
    if (is_step_knob(k)) {
        step_lock_put(k, v);
        return;
    }
    if (k == K_SPK) {                            /* Audio out, the other way round (USB only counts while a computer has the FM-1) */
        settings_set(P_AOUT, !v);
        return;
    }
    if (k == K_TGLITCH) {
        settings_set(P_STDRUMS, v ? proj.par[P_STDRUMS] | 1 << sctx.track : proj.par[P_STDRUMS] & ~(1 << sctx.track));
        return;
    }
    if (k == K_TRACK) {                          /* the track to set up: it plays once, to be heard */
        sctx.track = (uint8_t)v;
        sctx.vtype = (uint8_t)proj.par[P_TRK(v, DP_MACH)];     /* the voice list is of the kind of drum it is */
        if (proj.par[P_TRK(v, DP_MACH)])
            en_trigger(v, 100);
        return;
    }
    if (k == K_VTYPE) {
        sctx.vtype = (uint8_t)v;
        return;
    }
    if (is_voice_knob(k)) {                      /* a voice from the library, into the layer */
        const int kind = voice_kind(k);
        undo_begin();
        sctx.vsel[kind] = (uint8_t)v;
        if (kind != VK_DRUM) {
            voice_apply(kind, v, 0);
        } else if (v == 0) {
            settings_set(P_TRK(sctx.track, DP_MACH), 0);
        } else if (dfilt_nth(v - 1) >= 0 && voice_apply(kind, dfilt_nth(v - 1), sctx.track)) {
            en_trigger(sctx.track, 100);
        }
        undo_end();
        return;
    }
    if (k < P_NPARAMS) {
        if (!untracked(k))
            undo_note(k, proj.par[k], v);
        proj.par[k] = (int16_t)v;
        en_set(k, v);
        if (k >= P_DTRK && k <= P_DEND && (k - P_DTRK) % DP_N == DP_MACH) {      /* a track turned on has hits to play */
            const int t = (k - P_DTRK) / DP_N;
            if (en_track_on(proj.par, t))
                en_set(P_TRK(t, DP_GHITS), proj.par[P_TRK(t, DP_GHITS)]);
        }
    } else if (k == K_LEDS) {
        proj.leds = (uint8_t)v;
    }
    mark_dirty();
}


static void set_mode(int m)
{
    m = (m % EN_NMODES + EN_NMODES) % EN_NMODES;
    undo_begin();
    undo_note(P_MODE, proj.par[P_MODE], m);
    undo_note((int)UNDO_POOL, proj.pool, EN_MODE_POOL[m]);
    undo_end();
    proj.par[P_MODE] = (int16_t)m;
    proj.pool = EN_MODE_POOL[m];
    en_set(P_MODE, m);
    en_pool(proj.pool);
    say("MODE", EN_MODE_NAME[m]);
    mark_dirty();
}

static void set_piece(int i)                    /* the piece playing kept as it is; piece i as it was left */
{
    undo_clear();
    project_piece(i);
    project_apply();
    en_seed(plat_ms());
    en_regrow();
    say_as("PATCH", piece_name(proj.piece), 0);
    sp_piece();                                  /* a screen reader: the piece with its key and tempo */
    mark_dirty();
}

/* SEL: new patterns for every drum track that is on (and Hits up from 0, where the drawn patterns play, so they are heard) */
static void regenerate(void)
{
    int16_t t[P_NPARAMS];
    int k;
    memcpy(t, proj.par, sizeof t);
    t[P_DSEED] = (int16_t)((proj.par[P_DSEED] * 7919 + 13 + (int)(plat_ms() & 0xFFFu)) % 10000);
    en_generate(t, (uint32_t)t[P_DSEED]);
    if (!t[P_HITS])
        t[P_HITS] = en_param_info(P_HITS)->def;
    undo_begin();
    for (k = 0; k < P_NPARAMS; k++)
        if ((k == P_HITS || k == P_DMODE || k == P_DSEED || (k >= P_DTRK && k <= P_DEND)) && t[k] != proj.par[k])
            settings_set(k, t[k]);
    undo_end();
    say("NEW PATTERN", 0);
}

static void set_masks(int t, uint32_t hits, uint32_t acc)
{
    settings_set(P_TRK(t, DP_HLO), (int)(hits & 255u));
    settings_set(P_TRK(t, DP_HHI), (int)(hits >> 8 & 255u));
    settings_set(P_TRK(t, DP_ALO), (int)(acc & 255u));
    settings_set(P_TRK(t, DP_AHI), (int)(acc >> 8 & 255u));
}
/* the step locks, written so that UNDO has them: a lock's old and new value under UNDO_LOCK + its key */
static void lock_write(int key, int v)
{
    const int old = project_lock_get(key);
    if (old == v)
        return;
    if (project_lock_set(key, v) < 0) {
        warn("STEP LOCKS", "FULL");
        return;
    }
    undo_note(UNDO_LOCK + key, old, v);
    mark_dirty();
}
static void locks_clear_step(int t, int ks)       /* every lock of a step (key step ks): a step that is off has none */
{
    int i, n = 0;
    uint16_t keys[LOCK_MAX];
    for (i = 0; i < proj.nlock[proj.piece]; i++) {
        const int key = proj.lock[proj.piece][i].key;
        if (key >> 9 == t && (key >> 5 & 15) == ks)
            keys[n++] = (uint16_t)key;
    }
    for (i = 0; i < n; i++)
        lock_write(keys[i], LOCK_NONE);
}
static void locks_clear_all(void)                 /* the piece's locks, all */
{
    int i, n = proj.nlock[proj.piece];
    uint16_t keys[LOCK_MAX];
    for (i = 0; i < n; i++)
        keys[i] = proj.lock[proj.piece][i].key;
    for (i = 0; i < n; i++)
        lock_write(keys[i], LOCK_NONE);
}
static void locks_to_slots(void)                  /* the patterns go from generated to drawn: a lock that followed its hit stays on the step the hit is on */
{
    lock_t l[LOCK_MAX];
    int i, n = proj.nlock[proj.piece];
    if (!proj.par[P_LKFOLLOW])
        return;
    memcpy(l, proj.lock[proj.piece], (uint32_t)n * sizeof l[0]);
    for (i = 0; i < n; i++)
        lock_write(l[i].key, LOCK_NONE);
    for (i = 0; i < n; i++) {
        const int t = l[i].key >> 9, hit = l[i].key >> 5 & 15, f = l[i].key & 31;
        int s;
        for (s = 0; s < 16; s++)
            if (en_drum_hit[t][s] == hit) {
                lock_write(LOCK_KEY(t, s, f), l[i].v);
                break;
            }
    }
    settings_set(P_LKFOLLOW, 0);
}

static void step_lock_put(int k, int v)
{
    int lo, hi, s;
    const int f = step_field(k), t = sctx.track;
    const uint32_t now = plat_ms(), sig = (uint32_t)f | (uint32_t)sctx.step_held << 8 | (uint32_t)t << 24;
    static uint32_t grp_t, grp_sig;               /* a sweep of one knob over the same steps is one undo step (as a setting's is) */
    step_range(k, &lo, &hi);
    undo_begin();
    if (undo_cnt && undo_cur == undo_cnt && now - grp_t < UNDO_GAP && sig == grp_sig)
        undo_fresh = 0;
    grp_t = now;
    grp_sig = sig;
    for (s = 0; s < 16; s++)
        if (sctx.step_held >> s & 1u) {
            const int ks = lock_slot(t, s);
            if (ks < 0)
                continue;
            if (v >= lo && !step_generated()) {
                const uint32_t hits = (uint32_t)(proj.par[P_TRK(t, DP_HHI)] << 8 | proj.par[P_TRK(t, DP_HLO)]),
                               acc = (uint32_t)(proj.par[P_TRK(t, DP_AHI)] << 8 | proj.par[P_TRK(t, DP_ALO)]);
                if (!(hits >> s & 1u) && s < proj.par[P_TRK(t, DP_STEPS)])
                    set_masks(t, hits | 1u << s, acc);
            }
            lock_write(LOCK_KEY(t, ks, f), v < lo ? LOCK_NONE : v);
        }
    undo_end();
    sctx.step_used |= sctx.step_held;
}

/* the interface for the other adapters (remote.c): a setting as the computer sets it. A mode brings its scale; live (a CC or NRPN lane) is not
 * kept as undo steps; a SysEx SET is. Writes between settings_batch_begin and _end are one undo step */
static void settings_put(int k, int v, int live)
{
    undo_off = (uint8_t)live;
    if (k == P_MODE)
        set_mode(v);
    else
        settings_set(k, v);
    undo_off = 0;
}
static void settings_batch_begin(void) { undo_begin(); }
static void settings_batch_end(void) { undo_end(); }
