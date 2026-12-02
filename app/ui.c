/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* KHR-1 UI: the panel and the screen. Part of the unity build (after gfx.c and project.c); the host
 * simulator includes it too.
 *
 *   keys           the scale: each key adds or removes its note from the pitch set (the key note stays)
 *   PLAY           run / stop                       EDIT  the next chord, now (with F3 / G3: undo / redo)
 *   REC            HOLD: the chord stays, the reverb rings on     OCT- / OCT+   the lead's octave
 *   HOME ENV ARP LFO SEQ FX GLO   the layers: Song, Pad, Lead, Bass, Drums, FX, Setup. A layer's button opens its Play page (four knobs to
 *                  turn while it runs); pressed again, Shape (what the layer is), then Deep (set once), then Play again
 *   SELECT         the pages of the depth you are on, round (on Play: the next layer); with HOME held, the tempo
 *   SEL            click: down a depth; twice: up. With OCT: every page in turn. With a black key: that drum track's Kit page
 *   ALGORITHM      the scale     PRESETS the patch
 *   KNOB 1-4       the page's four values
 *   SAVE           saves (it also saves by itself a few seconds after a change, while stopped);
 *                  held 1.5 s: clear the patch (EDIT confirms) */
#include "fastmath.h"

#include "menu.gen.h"                      /* MENU_NGEN: the pages made from the editor's cards (tools/gen_menu.mjs) */
/* the pages. A layer's button opens its Play page: one page of four knobs to turn while it runs. Under it are Shape (what the layer is: its
 * sound and its line) and Deep (engine detail, set once). SELECT goes round the pages of the depth you are on, the layer's button steps Play,
 * Shape, Deep, SEL goes down a depth and SEL twice back up. The Play pages, the drum kit's and the hidden step ones are made here; the
 * Shape and Deep pages are made from the editor's cards (tools/gen_menu.mjs), so the device and the editor come from one list. */
enum { V_UNIVERSE, V_PAD, V_BELLS, V_BASS, V_DRUMS, V_FX, V_SETUP,   /* the layers' Play pages: a layer's number is its Play page's */
       V_KIT,                                   /* Shape, drums: the track, its kind of drum and voice */
       V_DRUM, V_DSND1, V_DSND2, V_DMIX, V_DFX, /* Deep, drums: the track's pattern, its sound (what its machine has), its mix, and its tone, crush and stutter */
       V_STEP, V_STEP2, V_STEP3,                /* while a step key is held on the kit pages: that step's own sound (not in the menu: depth 3) */
       V_NHAND, NVIEWS = V_NHAND + MENU_NGEN };
#define NLAYERS 7
static const char *const VIEW_NAME[V_NHAND] = {"Song", "Pad", "Lead", "Bass", "Drums", "FX", "Setup", "Kit", "Pattern", "Sound", "Sound 2", "Mix", "Track FX", "Step", "Step 2", "Step 3"};
static const char *const LAYER_NAME[NLAYERS] = {"SONG", "PAD", "LEAD", "BASS", "DRUMS", "FX", "SETUP"};
static const char *const DEPTH_NAME[4] = {"PLAY", "SHAPE", "DEEP", "STEP"};
/* each hand-made page's depth: 0 Play, 1 Shape, 2 Deep, 3 a step page */
static const uint8_t VIEW_DEPTH[V_NHAND] = {0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2, 2, 3, 3, 3};
/* a layer's button, and so its Play page */
static const uint8_t LAYER_BTN[NLAYERS] = {B_HOME, B_ENV, B_ARP, B_LFO, B_SEQ, B_FX, B_GLO};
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
#define MENU_WANT_TABLE
static const uint16_t VIEW_KNOB[V_NHAND][4] = {
    {P_TEMPO, P_DENSITY, P_EVOLVE, P_DRIFT},
    {P_PAD, P_BRIGHT, P_SWELL, P_PADTONE},
    {P_BELLS, P_BTONE, P_BRING, P_GLREST},
    {P_BASS, P_BCUT, P_BWANDER, P_GBREST},
    {P_PULSE, P_HITS, P_DVARY, P_DRREST},
    {P_ECHO, P_REVERB, P_SIZE, P_DRIVE},
    {P_TUNE, P_CTLCH, K_SPK, K_LEDS},
    {K_TRACK, K_VTYPE, K_VDRUM, K_THITS},
    {K_TSTEPS, K_TTURN, K_TCHOKE, K_TNOTE},
    {K_TSND0, K_TSND0 + 1, K_TSND0 + 2, K_TSND0 + 3},
    {K_TSND0 + 4, K_TSND0 + 5, K_TSND0 + 6, K_TSND7},
    {K_TLEVEL, K_TPAN, K_TREVERB, K_TECHO},
    {K_TFILT, K_TCRUSH, K_TGLITCH, K_NONE},
    {K_SL0, K_SL0 + 1, K_SVEL, K_SPROB},                 /* Step: machine, pitch, level, chance */
    {K_SL0 + 3, K_SL0 + 6, K_SL0 + 7, K_SL0 + 4},        /* Step 2: decay, colour, shape, sweep */
    {K_SL0 + 5, K_SL0 + 8, K_NONE, K_NONE},              /* Step 3: sweep speed, tone */
};
#include "menu.gen.h"
static const char *const KNOB_LABEL[V_NHAND][4] = {
    {"Tempo", "Density", "Evolve", "Drift"},
    {"Level", "Bright", "Swell", "Type"},
    {"Level", "Damping", "Decay", "Skip"},
    {"Level", "Cutoff", "Walk", "Skip"},
    {"Level", "Hits", "Mutate", "Skip"},
    {"Delay", "Reverb", "Size", "Drive"},
    {"Tune", "Ctl ch", "Speaker", "Lights"},
    {"Track", "Type", "Voice", "Hits"},
    {"Steps", "Turn", "Chokes", "MIDI note"},
    {"", "", "", ""},                            /* (the machine's own words: MACH_LABEL) */
    {"", "", "", ""},
    {"Level", "Pan", "Reverb", "Delay"},
    {"Filter", "Crush", "Stutter", ""},
    {"Machine", "", "Level", "Chance"},          /* (the pitch: MACH_LABEL, in view_label) */
    {"", "", "", ""},
    {"", "", "", ""},
};

/* what a knob does, in a line at the foot of the main screen while it is turned (the Play pages and the drum pages; 0: none) */
static const char *const KNOB_HINT[V_NHAND][4] = {
    {0, 0, 0, 0},
    {0, "OPENS THE FILTER", "HOW LONG EACH CHORD TAKES TO SWELL", "FM KEYS OR FORMANT"},
    {0, "LOW IS GLASSY, HIGH IS SOFT", "HOW LONG A MIDDLE NOTE RINGS", "THE CHANCE A LANE SKIPS A NOTE"},
    {0, "FILTER CUTOFF: LOW IS DARK", "THE CHANCE A NOTE STRAYS", "THE CHANCE IT SKIPS A CHORD"},
    {0, "0 PLAYS YOUR FIXED PATTERNS", "HOW MUCH PATTERNS MOVE", "THE CHANCE THE DRUMS SIT OUT"},
    {"HOW MUCH IS SENT TO THE DELAY", "HOW MUCH IS SENT TO THE REVERB", "ALSO SETS THE TAILS ON AUTO", "GENTLE SATURATION ON THE WAY OUT"},
    {0, "THE CHANNEL THE EDITOR AND YOUR DAW USE", "OFF: SOUND OVER USB ONLY (WHEN CONNECTED)", 0},
    {"WHICH DRUM YOU ARE SETTING UP", "THE KIND OF DRUM TO CHOOSE FROM", "COPIES A DRUM SOUND INTO IT", "MOST HITS IT PLAYS, AT HITS 100"},
    {"THE LENGTH OF ITS LOOP", "HOW FAR THE GENERATED PATTERN TURNS", "A HIT HERE CUTS THIS TRACK SHORT", "THE NOTE IT SENDS ON CHANNEL 10"},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0},
    {"LOW-PASS TO THE LEFT, HIGH-PASS TO THE RIGHT", "FEWER BITS AND A LOWER RATE: GRAINY", "THIS TRACK TAKES THE STUTTER", 0},
    {"TRACK: THIS STEP PLAYS THE TRACK'S OWN MACHINE", "TRACK: THE TRACK'S OWN PITCH", "HOW HARD THIS STEP HITS", "THE CHANCE THIS STEP PLAYS"},
    {"TRACK: THE TRACK'S OWN DECAY", 0, 0, 0},
    {0, 0, 0, 0},
};

/* the screen's colours: dark, for a dim room and a glance that does not glare. Deep purple paper, light ink, a peach accent (the
 * dregan.dev palette); the layers sit on the same cyan-to-gold arc as the backdrop's mandala (no greens): the bells cyan, the space
 * blue, the pad magenta, the bass amber, the pulse sand. Each layer has a dark tint for the shapes at rest, and the layer's own
 * colour for the ones that sound. */
#define BG_R 26                          /* the ground, as 8-bit channels (the backdrop blends toward it) */
#define BG_G 18
#define BG_B 38
#define K_BG RGB(BG_R, BG_G, BG_B)
#define K_PANEL RGB(37, 26, 51)
#define K_LINE RGB(58, 47, 77)
#define K_DIM RGB(166, 150, 189)
#define K_TEXT RGB(243, 238, 250)
#define K_ACC RGB(240, 143, 106)         /* the accent: the page, the knob being turned, a message's word */
#define K_BELL RGB(79, 198, 214)
#define K_BELL_T RGB(37, 54, 73)
#define K_PAD RGB(216, 120, 200)
#define K_PAD_T RGB(64, 38, 70)
#define K_PULSE RGB(232, 208, 128)
#define K_PULSE_T RGB(67, 56, 56)
#define K_BASS RGB(232, 160, 74)
#define K_BASS_T RGB(67, 46, 45)
#define K_FROST RGB(90, 154, 232)
#define K_FROST_T RGB(39, 45, 77)

static struct {
    uint8_t view;
    uint8_t stutter;                   /* SEL + GLO are held: the drums stutter */
    uint8_t vtype;                     /* the kind of drum (machine) the Kit page's voice list is of (0: all) */
    uint8_t scope_src, scope_live;     /* what the scope shows (en_scope), and that it had something to show in its last picture */
    float scope_pk;                    /* its height: the peak it is scaled by, falling slowly */
    uint8_t mem[NLAYERS][3];           /* each layer's last page at each depth (the view + 1, 0: none yet) */
    uint8_t sel_pend;                  /* SEL was clicked once: a second click within SEL_DBL goes up, else the first goes in */
    uint8_t regen_done;                /* FX held: the new patterns came this hold */
    uint32_t sel_t;
    uint8_t track;                     /* the drum track the Kit and Drum pages are setting up (0..5) */
    uint16_t step_held, step_used;     /* the step keys held; those that were held for the Step page or a lock (no tap on release) */
    uint32_t step_t[16];               /* when each step key went down */
    uint8_t step_open, step_ret;       /* the Step page is up, and the page it came from */
    uint8_t vsel[4];                   /* the voice last picked in each kind (shown while the layer's sound is none of the list's) */
    uint32_t btn, keys, btn_used;
    uint32_t enc_t[NE];
    uint32_t clk_n[4], clk_spp;           /* MIDI in: ticks, starts, continues, stops counted (Setup shows them), the last song position */
    uint8_t enc_run[NE];               /* detents in the current quick run, per knob (accel) */
    uint32_t down_t[NB];               /* when each button went down */
    uint32_t turn_t;                   /* the last knob turn */
    uint8_t help;                      /* a button's card is up: the button + 1 */
    uint8_t reset_done;                /* SAVE held: it asked to clear the piece this hold */
    uint8_t confirm;                   /* the clear is asked: EDIT does it, anything else calls it off */
    uint32_t confirm_t;
    uint8_t dirty;                     /* the project changed since the last save */
    uint32_t act_t, saved_t;
    char msg[2][24];
    uint32_t msg_until;
    uint32_t hold_until;               /* power-up: the start-up screen stays until this plat_ms (device only) */
    int8_t touched;                    /* the knob turned last (0..3), shown bright for a moment */
    uint32_t touch_until;
    uint32_t frame;
    uint32_t sig[3];                   /* what each band shows: redrawn when it changes */
} ui;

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
        if (ui.step_held >> s & 1u)
            return s;
    return 0;
}
static int step_lock_get(int f)                   /* the first held step's lock on a field, LOCK_NONE if none */
{
    const int ks = lock_slot(ui.track, step_first());
    return ks < 0 ? LOCK_NONE : project_lock_get(LOCK_KEY(ui.track, ks, f));
}
static int step_machine(void)
{
    const int m = step_lock_get(DP_MACH);
    return m != LOCK_NONE ? m : proj.par[P_TRK(ui.track, DP_MACH)];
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
        *lo = en_param_info(P_TRK(ui.track, f))->lo;
        *hi = en_param_info(P_TRK(ui.track, f))->hi;
    }
}
static int step_view(int v) { return v == V_STEP || v == V_STEP2 || v == V_STEP3; }

/* the menu, read only through these: a page's name, its knobs and their words, and where it is: its layer and its depth. (The sound editor to come
 * can give them other pages.) */
static int view_depth(int v) { return v < V_NHAND ? VIEW_DEPTH[v] : MENU_GEN[v - V_NHAND].depth; }
static int view_layer(int v) { return v < NLAYERS ? v : v < V_NHAND ? V_DRUMS : MENU_GEN[v - V_NHAND].layer; }
static const char *view_name(int v) { return v < V_NHAND ? VIEW_NAME[v] : MENU_GEN[v - V_NHAND].name; }
static int view_knob(int v, int i) { return v < V_NHAND ? VIEW_KNOB[v][i] : MENU_GEN[v - V_NHAND].knob[i]; }
static const char *view_hint(int v, int i)
{
    const int k = view_knob(v, i);
    if (v >= V_NHAND)                                  /* a voice knob of a generated page says what it does */
        return k == K_VPAD ? "COPIES A PATCH'S PAD SOUND IN" : k == K_VBELLS ? "COPIES A PATCH'S LEAD IN" : k == K_VBASS ? "COPIES A PATCH'S BASS IN" : 0;
    return KNOB_HINT[v][i];
}
static const char *view_label(int v, int i)
{
    const int k = view_knob(v, i);
    if (k >= K_TSND0 && k <= K_TSND7) {          /* the drum's sound: what its machine calls each */
        const int m = proj.par[P_TRK(ui.track, DP_MACH)];
        return MACH_LABEL[m < DM_N ? m : 0][k - K_TSND0];
    }
    if (is_step_knob(k)) {                       /* a step's own: what the effective machine calls the field */
        const int f = step_field(k), m = step_machine();
        if (f >= DP_PITCH && f <= DP_TONE)
            return MACH_LABEL[m < DM_N ? m : 0][f - DP_PITCH];
    }
    return v < V_NHAND ? KNOB_LABEL[v][i] : MENU_GEN[v - V_NHAND].label[i];
}
static int view_cont(int v) { return v >= V_NHAND && MENU_GEN[v - V_NHAND].cont; }   /* the page goes on from the one before it */
static int deep_on(void) { return proj.par[P_DEEP] != 0; }
static int menu_top(int v) { return view_layer(v); }           /* the layer's Play page (its number: V_UNIVERSE .. V_SETUP) */
/* the pages at one depth of a layer are the siblings: in the order of the table. A layer's last page at each depth is remembered, so the way
 * back lands where you were. On Play, the siblings are the layers' Play pages (SELECT goes from layer to layer). */
static int menu_same(int w, int v)
{
    const int d = view_depth(v);
    return view_depth(w) == d && (d == 0 || d == 3 || view_layer(w) == view_layer(v));   /* (the step pages are a ring of their own) */
}
static int menu_sibling(int v, int dir)           /* the next page of the same depth, round the ring; -1 if there is no other */
{
    int w = v, n;
    for (n = 0; n < NVIEWS; n++) {
        w = (w + dir + NVIEWS) % NVIEWS;
        if (w == v)
            return -1;
        if (menu_same(w, v))
            return w;
    }
    return -1;
}
static int menu_pos(int v, int *n)                 /* this page's place among the siblings, and how many there are */
{
    int w, at = 0;
    *n = 0;
    for (w = 0; w < NVIEWS; w++)
        if (menu_same(w, v)) {
            at = w == v ? *n : at;
            (*n)++;
        }
    return at;
}
static int menu_page(int layer, int depth)         /* the page a layer's button or SEL opens at a depth: the one it was last on, else the first; -1: none */
{
    int w;
    if (depth == 0)
        return layer;
    if (depth == 2 && !deep_on())
        return -1;
    if (ui.mem[layer][depth] && view_layer(ui.mem[layer][depth] - 1) == layer && view_depth(ui.mem[layer][depth] - 1) == depth)
        return ui.mem[layer][depth] - 1;
    for (w = 0; w < NVIEWS; w++)
        if (view_layer(w) == layer && view_depth(w) == depth)
            return w;
    return -1;
}
static int menu_parent(int v)                      /* the depth above, or -1 on Play (and on a step page) */
{
    const int d = view_depth(v);
    return d == 1 || d == 2 ? menu_page(view_layer(v), d - 1) : -1;
}
static int menu_child(int v)                       /* the depth below, or -1 */
{
    const int d = view_depth(v);
    return d <= 1 ? menu_page(view_layer(v), d + 1) : -1;
}
static int kit_view(int v) { return v >= V_KIT && v < V_NHAND; }   /* the pages of a drum track: its sequencer */

/* the screen reader (announce.c; speak() below): a message went to it this frame, so speak() leaves what it
 * changed be; and the transport as last said (PLAY says its own: the engine takes it a block later) */
static uint8_t sp_said;
static struct {
    uint8_t playing;
    uint32_t play_t;                   /* when PLAY (or the start) set it: the engine catches up within ms */
} sp_tp;
static void sp_piece(void);
static void msg_text(const char *a, const char *b, char *t)   /* the message as a reader gets it: "a b" */
{
    uint32_t i, k = 0;
    for (i = 0; i < 23u && a && a[i]; i++)
        t[k++] = a[i];
    if (b && b[0])
        t[k++] = ' ';
    for (i = 0; i < 23u && b && b[i]; i++)
        t[k++] = b[i];
    while (k && t[k - 1] == '.')               /* "UPDATE MODE IN 3..": the dots are for the eye */
        k--;
    t[k] = 0;
}
/* a message for a moment in the header; flags: how a screen reader gets it (0: the caller tells it) */
static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    if (flags && ann_on()) {
        msg_text(a, b, t);
        ann_say(t, 0, flags);
        sp_said = 1;
    }
}
static void say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
/* something did not happen: a screen reader says it whole (what follows does not cut it off) */
static void warn(const char *a, const char *b) { say_as(a, b, ANN_NOW | ANN_KEEP); }
void ui_say(const char *a, const char *b) { say(a, b); }

static void itoa_u(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void mark_dirty(void) { ui.dirty = 1; }
int ui_dirty(void) { return ui.dirty != 0; }

static int pool_count(uint32_t p)
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return n;
}
static uint32_t pool_abs(void)                 /* the pool as absolute pitch classes */
{
    uint32_t p = proj.pool, r = (uint32_t)proj.par[P_ROOT];
    return ((p << r) | (p >> (12u - r))) & 0xFFFu;
}
static const char *mode_name(void)
{
    return proj.pool == EN_MODE_POOL[proj.par[P_MODE]] ? EN_MODE_NAME[proj.par[P_MODE]] : "Custom";
}

/* ------------------------------------------------------------ values --- */
/* the Drum page's knobs are the chosen track's own settings */
static int kres(int k)
{
    static const uint8_t DP[6] = {DP_GHITS, DP_STEPS, DP_GTURN, DP_CHOKES, DP_LEVEL, DP_PAN};
    if (k >= K_TSND0 && k <= K_TSND7) {          /* the sound's eight: those the track's machine has */
        const int m = proj.par[P_TRK(ui.track, DP_MACH)];
        return MACH_LABEL[m < DM_N ? m : 0][k - K_TSND0][0] ? P_TRK(ui.track, DP_PITCH + k - K_TSND0) : K_NONE;
    }
    if (is_step_knob(k)) {                       /* a held step's: the fields the effective machine has */
        const int f = step_field(k), m = step_machine();
        if (f >= DP_PITCH && f <= DP_TONE && !MACH_LABEL[m < DM_N ? m : 0][f - DP_PITCH][0])
            return K_NONE;
        return k;
    }
    if (k == K_TFILT || k == K_TCRUSH)
        return P_DFX + 2 * ui.track + (k == K_TCRUSH);
    if (k == K_TREVERB || k == K_TECHO || k == K_TNOTE)
        return P_TRK(ui.track, k == K_TREVERB ? DP_REVERB : k == K_TECHO ? DP_ECHO : DP_NOTE);
    return k >= K_THITS && k <= K_TPAN ? P_TRK(ui.track, DP[k - K_THITS]) : k;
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
        n += !ui.vtype || dvoice_machine(i) == ui.vtype;
    return n;
}
static int dfilt_nth(int n)                      /* the library entry of the n-th voice of the kind, or -1 */
{
    int i;
    for (i = 0; i < voices_count(VK_DRUM); i++)
        if ((!ui.vtype || dvoice_machine(i) == ui.vtype) && n-- == 0)
            return i;
    return -1;
}
static int dfilt_pos(int entry)                  /* the place of a library entry in the list of the kind, or -1 */
{
    int i, n = 0;
    for (i = 0; i < voices_count(VK_DRUM); i++)
        if (!ui.vtype || dvoice_machine(i) == ui.vtype) {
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
    int c = voice_current(kind, kind == VK_DRUM ? ui.track : 0);
    if (kind == VK_DRUM && !proj.par[P_TRK(ui.track, DP_MACH)]) {
        *known = 1;
        return 0;
    }
    if (kind == VK_DRUM && c >= 0)
        c = dfilt_pos(c);                        /* (a sound of another kind of drum than the list shows: Custom here) */
    *known = c >= 0;
    return c >= 0 ? c + (kind == VK_DRUM) : ui.vsel[kind];
}

static int knob_get(int k)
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
        return ui.track;
    if (k == K_VTYPE)
        return ui.vtype;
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
        return proj.par[P_STDRUMS] >> ui.track & 1;
    return 0;
}
static void knob_range(int k, int *lo, int *hi)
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
static const char *knob_name(int k)
{
    k = kres(k);
    if (k < P_NPARAMS)
        return en_param_info(k)->name;
    return k == K_LEDS ? "Lights" : k == K_CPU ? "CPU" : k == K_SPK ? "Speaker" : k == K_TGLITCH ? "Stutter" : "";
}
static void knob_text(int k, char *b)
{
    int v = knob_get(k);
    k = kres(k);
    if (k < P_NPARAMS) {
        en_param_text(k, v, b);
    } else if (is_step_knob(k)) {
        int lo, hi;
        const int f = step_field(k);
        step_range(k, &lo, &hi);
        if (v < lo) {
            const char *n = "Track";
            while ((*b++ = *n++))
                ;
        } else if (f == LF_VEL || f == LF_PROB) {
            itoa_u((uint32_t)v, b);
            while (*b)
                b++;
            *b++ = '%';
            *b = 0;
        } else if (f == DP_MACH) {
            const char *n = en_machine_name(v);
            while ((*b++ = *n++))
                ;
        } else {
            en_param_text(P_TRK(ui.track, f), v, b);
        }
    } else if (k == K_TRACK) {
        const char *n = en_machine_name(proj.par[P_TRK(ui.track, DP_MACH)]);
        *b++ = (char)('1' + ui.track);
        *b++ = ' ';
        while ((*b++ = *n++))
            ;
    } else if (k == K_VTYPE) {
        const char *n = v ? en_machine_name(v) : "All";
        while ((*b++ = *n++))
            ;
    } else if (is_voice_knob(k)) {
        int known, c = voice_cur(k, &known);
        if (voice_kind(k) == VK_DRUM && c == 0) {
            const char *n = "Off";
            while ((*b++ = *n++))
                ;
        } else if (!known) {
            const char *n = "Custom";
            while ((*b++ = *n++))
                ;
        } else {
            voice_name(voice_kind(k), vent(voice_kind(k), c - (voice_kind(k) == VK_DRUM)), b);
        }
    } else if (k == K_LEDS) {                    /* On: the keys, and the unlit buttons glow; Keys: no glow */
        const char *n = v == 2 ? "Keys" : v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k == K_SPK || k == K_TGLITCH) {
        const char *n = v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k == K_CPU) {
        itoa_u((uint32_t)v, b);
        while (*b)
            b++;
        *b++ = '%';
        *b = 0;
    } else {
        b[0] = 0;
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
static void knob_set(int k, int v);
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
        knob_set(id, v);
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
static void knob_set(int k, int v)
{
    int lo, hi;
    if (k == K_CPU || k == K_NONE)
        return;
    k = kres(k);
    knob_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == knob_get(k)) {                      /* nothing to do, unless a voice knob shows its last pick while the sound is none of the list's */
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
        knob_set(P_AOUT, !v);
        return;
    }
    if (k == K_TGLITCH) {
        knob_set(P_STDRUMS, v ? proj.par[P_STDRUMS] | 1 << ui.track : proj.par[P_STDRUMS] & ~(1 << ui.track));
        return;
    }
    if (k == K_TRACK) {                          /* the track to set up: it plays once, to be heard */
        ui.track = (uint8_t)v;
        ui.vtype = (uint8_t)proj.par[P_TRK(v, DP_MACH)];     /* the voice list is of the kind of drum it is */
        if (proj.par[P_TRK(v, DP_MACH)])
            en_trigger(v, 100);
        return;
    }
    if (k == K_VTYPE) {
        ui.vtype = (uint8_t)v;
        return;
    }
    if (is_voice_knob(k)) {                      /* a voice from the library, into the layer */
        const int kind = voice_kind(k);
        undo_begin();
        ui.vsel[kind] = (uint8_t)v;
        if (kind != VK_DRUM) {
            voice_apply(kind, v, 0);
        } else if (v == 0) {
            knob_set(P_TRK(ui.track, DP_MACH), 0);
        } else if (dfilt_nth(v - 1) >= 0 && voice_apply(kind, dfilt_nth(v - 1), ui.track)) {
            en_trigger(ui.track, 100);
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

/* knob acceleration by speed (X0X's): a few clicks are one step each however quick, so small
 * corrections stay exact; a longer quick turn speeds up to 8 a detent, so half a turn sweeps 0-100.
 * Small ranges never accelerate. */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (!a)
        return s;
    if (a > 1)
        dt /= a;                                      /* per detent */
    ui.enc_run[role] = (uint8_t)(dt < 60u ? (ui.enc_run[role] + a > 255u ? 255u : ui.enc_run[role] + a) : a);
    if (range <= 24 || accel_off || ui.enc_run[role] < 4u)
        return s;
    m = dt < 12u ? 8u : dt < 25u ? 5u : dt < 45u ? 3u : 1u;
    if (range < 100 && m > 3u)
        m = 3u;
    return s * (int32_t)m;
}

/* a wide knob (a range over 300: a frequency, a time) moves by a step that grows with its value, about 6% of it, so a turn crosses
 * the range in tens of clicks and still has fine control low down; a narrow one moves 1 a click. Auto (-1) is one click down from the
 * lowest value */
static void turn(int role, int k, int32_t e)
{
    int lo, hi, v, st = 1, d;
    if (!e || k == K_NONE || k == K_CPU)
        return;
    k = kres(k);
    if (is_step_knob(k)) {                       /* a step's lock: Track, then the values; the decay (Auto, then 10 ms up) in steps that grow */
        const int f = step_field(k);
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        d = accel(role, e, hi - lo);
        if (v <= lo) {                           /* from Track (the knob's lowest place): the lock starts at what the track has (a click away from it) */
            const int own = f == LF_VEL ? 80 : f == LF_PROB ? 100 : proj.par[P_TRK(ui.track, f)];
            knob_set(k, f == DP_DECAY ? own : own + (d > 0 ? 1 : -1));
            return;
        }
        if (f == DP_DECAY) {
            if (v <= -1) {
                knob_set(k, d > 0 ? (v == lo ? -1 : 10 * d) : lo);
            } else {
                st = 1 + v / 16;
                if (st > 5)
                    st = (st + 2) / 5 * 5;
                v = v + d * st;
                if (st >= 5)
                    v = (v + st / 2) / st * st;
                knob_set(k, v < 10 ? -1 : v);
            }
        } else {
            knob_set(k, v + d);
        }
        return;
    }
    if (k == P_STDRUMS) {                        /* the tracks that stutter: a turn up takes all, down none (the editor picks tracks) */
        knob_set(k, e > 0 ? 63 : 0);
        return;
    }
    knob_range(k, &lo, &hi);
    v = knob_get(k);
    d = accel(role, e, hi - lo);
    if (k < P_NPARAMS && hi - lo > 300) {
        if (v < 0) {                             /* from Auto: up goes to the first step, down stays */
            knob_set(k, d > 0 ? 10 * d : -1);
            return;
        }
        st = 1 + v / 16;
        if (st > 5)
            st = (st + 2) / 5 * 5;
        v = v + d * st;
        if (st >= 5)
            v = (v + st / 2) / st * st;          /* on the grid, even from a value the editor set */
        knob_set(k, v < lo && lo < 0 ? -1 : v);
        return;
    }
    knob_set(k, v + d);
}

/* ------------------------------------------------------------- the pool --- */
static void toggle_note(int pc)                 /* a key: its note in or out of the scale */
{
    int rel = (pc - proj.par[P_ROOT] + 12) % 12;
    uint32_t p = proj.pool ^ (1u << rel);
    if (rel == 0) {
        warn("THE KEY STAYS", "(SONG)");
        return;
    }
    if (pool_count(p) < 3) {
        warn("3 NOTES", "AT LEAST");
        return;
    }
    undo_note((int)UNDO_POOL, proj.pool, (int)p);
    proj.pool = (uint16_t)p;
    en_pool(p);
    say(p >> rel & 1u ? "ADDED" : "REMOVED", EN_NOTE_NAME[pc]);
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

/* ------------------------------------------------------------ buttons --- */
static void set_view(int v)
{
    ui.view = (uint8_t)v;
    ui.touched = -1;
    if (view_depth(v) <= 2)
        ui.mem[view_layer(v)][view_depth(v)] = (uint8_t)(v + 1);   /* (so that the way back lands here) */
}

/* a layer's button: its Play page, from anywhere; pressed again on the layer, one depth down (Play, Shape, Deep, then Play again) */
static void layer_button(int l)
{
    const int cur = view_layer(ui.view), d = view_depth(ui.view);
    int nd;
    if (cur != l || d > 2) {
        set_view(l);
        return;
    }
    for (nd = d + 1;; nd++) {
        const int w = menu_page(l, nd > 2 ? 0 : nd);
        if (nd > 2)
            nd = 0;
        if (w >= 0) {
            set_view(w);
            return;
        }
    }
}

static void layer_page(int dir)                  /* SEL + OCT+ / OCT-: the next page (or back), through all of them (a layer's Play, Shape, Deep), round */
{
    int seq[NVIEWS], n = 0, at = 0, l, d, w;
    for (l = 0; l < NLAYERS; l++)
        for (d = 0; d < 3; d++) {
            if (d == 2 && !deep_on())
                continue;
            for (w = 0; w < NVIEWS; w++)
                if (view_layer(w) == l && view_depth(w) == d) {
                    at = w == ui.view ? n : at;
                    seq[n++] = w;
                }
        }
    set_view(seq[(at + dir + n) % n]);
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
            knob_set(k, t[k]);
    undo_end();
    say("NEW PATTERN", 0);
}

/* THE STEP SEQUENCER: on the Kit and Drum pages the 16 white keys are the 16 steps of the track being set up. A press goes off, hit,
 * accent, off. The first press while the patterns are generated takes the ones playing into the drawn patterns (every track's) and
 * sets Hits to 0, so they are played as drawn; raising Hits brings the generated ones back */
static int step_mode(void) { return kit_view(ui.view); }
static int white_step(int key)                   /* key 0..26 (F3..): its step 0..15, or -1 for a black key */
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
    int s;
    for (s = 0; s < 16; s++)
        if (WHITE[s] == key)
            return s;
    return -1;
}
static void set_masks(int t, uint32_t hits, uint32_t acc)
{
    knob_set(P_TRK(t, DP_HLO), (int)(hits & 255u));
    knob_set(P_TRK(t, DP_HHI), (int)(hits >> 8 & 255u));
    knob_set(P_TRK(t, DP_ALO), (int)(acc & 255u));
    knob_set(P_TRK(t, DP_AHI), (int)(acc >> 8 & 255u));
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
    knob_set(P_LKFOLLOW, 0);
}

static void step_press(int s)
{
    const int t = ui.track, n = proj.par[P_TRK(t, DP_STEPS)];
    uint32_t hits, acc;
    if (s >= n)
        return;
    undo_begin();
    if (proj.par[P_HITS] > 0 && !proj.par[P_DMODE]) {   /* generated: what plays now becomes the drawn patterns */
        int d;
        locks_to_slots();
        for (d = 0; d < EN_NDRUM; d++) {
            const uint32_t all = (1u << proj.par[P_TRK(d, DP_STEPS)]) - 1u;
            set_masks(d, en_drum_pat[d] & all, en_drum_acc[d] & all);
        }
        knob_set(P_HITS, 0);
        say("CUSTOM PATTERNS", 0);
    }
    hits = (uint32_t)(proj.par[P_TRK(t, DP_HHI)] << 8 | proj.par[P_TRK(t, DP_HLO)]);
    acc = (uint32_t)(proj.par[P_TRK(t, DP_AHI)] << 8 | proj.par[P_TRK(t, DP_ALO)]);
    if (!(hits >> s & 1u))
        hits |= 1u << s;
    else if (!(acc >> s & 1u))
        acc |= 1u << s;
    else
        hits &= ~(1u << s), acc &= ~(1u << s), locks_clear_step(t, s);
    set_masks(t, hits, acc);
    undo_end();
}

/* a knob of the Step pages: the lock on that field for every step held. Below its lowest value (Track): no lock. With drawn patterns a lock on a step
 * that is off turns it on, as a lock trig does; with generated ones the lock waits for a hit to land there (or, Lock follow, is on the hit) */
static void step_lock_put(int k, int v)
{
    int lo, hi, s;
    const int f = step_field(k), t = ui.track;
    const uint32_t now = plat_ms(), sig = (uint32_t)f | (uint32_t)ui.step_held << 8 | (uint32_t)t << 24;
    static uint32_t grp_t, grp_sig;               /* a sweep of one knob over the same steps is one undo step (as a setting's is) */
    step_range(k, &lo, &hi);
    undo_begin();
    if (undo_cnt && undo_cur == undo_cnt && now - grp_t < UNDO_GAP && sig == grp_sig)
        undo_fresh = 0;
    grp_t = now;
    grp_sig = sig;
    for (s = 0; s < 16; s++)
        if (ui.step_held >> s & 1u) {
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
    ui.step_used |= ui.step_held;
}

/* CLEAR THE PIECE: every layer silent (the pad's, bells' and bass's level 0) and every drum track on no machine. The scale, the tempo, the
 * FX and the name stay. One undo step. Asked for with SAVE held, and done by a press of SAVE (any other control calls it off) */
#define CONFIRM_MS 6000u
static void clear_piece(void)
{
    int t;
    undo_begin();
    knob_set(P_PAD, 0);
    knob_set(P_BELLS, 0);
    knob_set(P_BASS, 0);
    for (t = 0; t < EN_NDRUM; t++)
        knob_set(P_TRK(t, DP_MACH), 0);
    locks_clear_all();
    undo_end();
    say("CLEARED", piece_name(proj.piece));
}

static const char *const LAYER[4] = {"PAD", "LEAD", "BASS", "DRUMS"};
static void mute_layer(int l)                    /* EDIT + a layer's button: that layer's mute */
{
    knob_set(P_MPAD + l, !proj.par[P_MPAD + l]);
    say(LAYER[l], proj.par[P_MPAD + l] ? "MUTED" : "ON");
}

/* GLO + a layer's button or a drum track's key: solo it (the others of its kind muted); again, everything back on. Not saved, as the mutes */
static void solo_layer(int l)
{
    int i, only = !proj.par[P_MPAD + l];
    for (i = 0; i < 4; i++)
        if (i != l && !proj.par[P_MPAD + i])
            only = 0;
    for (i = 0; i < 4; i++)
        knob_set(P_MPAD + i, only ? 0 : i != l);
    say(LAYER[l], only ? "ALL ON" : "SOLO");
}

static void solo_track(int t)
{
    char n[8] = "TRACK 1";
    int i, only = !proj.par[P_DMUTE + t];
    n[6] = (char)('1' + t);
    for (i = 0; i < 6; i++)
        if (i != t && !proj.par[P_DMUTE + i])
            only = 0;
    for (i = 0; i < 6; i++)
        knob_set(P_DMUTE + i, only ? 0 : i != t);
    say(n, only ? "ALL ON" : "SOLO");
}

static void mute_track(int t)                    /* a drum track's mute (not saved) */
{
    char n[8] = "TRACK 1";
    n[6] = (char)('1' + t);
    knob_set(P_DMUTE + t, !proj.par[P_DMUTE + t]);
    say(n, proj.par[P_DMUTE + t] ? "MUTED" : "ON");
}

#define SEL_DBL 400u                             /* ms between two clicks of SEL that are a double click */
#define REGEN_HOLD 2000u                         /* FX held this long: new drum patterns */
static void button(int b)
{
    int l;
    for (l = 0; l < NLAYERS; l++)                /* a layer's button */
        if (LAYER_BTN[l] == b) {
            layer_button(l);
            return;
        }
    switch (b) {
    case B_SEL:                                  /* a click goes into the page's menu, two go back up (input() makes the first) */
        if (ui.sel_pend && plat_ms() - ui.sel_t <= SEL_DBL) {
            ui.sel_pend = 0;
            if (menu_parent(ui.view) >= 0)
                set_view(menu_parent(ui.view));
        } else {
            ui.sel_pend = 1;
            ui.sel_t = plat_ms();
        }
        break;
    case B_EDIT:
        en_next();
        say("NEXT CHORD", en_playing ? "ON THE BAR" : 0);
        break;
    case B_PLAY:
        sp_tp.playing = !en_playing;
        sp_tp.play_t = plat_ms();
        if (en_playing) {
            en_play(0);
            say("STOPPED", 0);
        } else {
            en_seed(plat_ms());
            en_play(1);
            say("RUNNING", 0);
        }
        break;
    case B_REC:
        say("HOLD", en_frozen ? "OFF" : "ON");
        en_freeze(!en_frozen);                   /* the engine takes it at its next block */
        break;
    case B_OCTDN: case B_OCTUP:
        knob_set(P_BOCT, proj.par[P_BOCT] + (b == B_OCTUP ? 1 : -1));
        {
            char t[8];
            en_param_text(P_BOCT, proj.par[P_BOCT], t);
            say("LEAD OCTAVE", t);
        }
        break;
    case B_SAVE:
        if (project_save() == 0) {
            ui.dirty = 0;
            say("SAVED", 0);
        } else {
            warn("SAVE FAILED", 0);
        }
        break;
    default: break;
    }
}

/* MIDI in (USB and the TRS jack): channel 1 notes add or remove their note from the scale; clock and
 * start / stop drive the grid */
static int remote_midi(uint32_t pkt);             /* remote.c */
static void remote_tick(void);
static void midi_in(void)
{
    uint32_t pkt;
    while (plat_midi_in(&pkt, 0)) {
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        const uint32_t t24 = plat_midi_in_t24();       /* (where plat_midi_in is) */
        if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu) {
            if (proj.par[P_CLKIN]) {                   /* clock in: the tempo, start, stop */
                const int m = st == 0xF8u ? EN_CLK_TICK : st == 0xFAu ? EN_CLK_START : st == 0xFBu ? EN_CLK_CONTINUE : EN_CLK_STOP;
                ui.clk_n[m]++;
                en_clock_t(m, t24);
            }
        } else if (st == 0xF2u) {                      /* song position: 16ths from the top (14 bits) */
            if (proj.par[P_CLKIN]) {
                ui.clk_spp = n | (v & 0x7Fu) << 7;
                en_song_pos((int)ui.clk_spp);
            }
        } else if (remote_midi(pkt))
            ;                                    /* CC, NRPN and program change on the control channel */
        else if ((st & 0xF0u) == 0x90u || (st & 0xF0u) == 0x80u) {   /* notes */
            const int ch = (int)(st & 0xFu), vel = (st & 0xF0u) == 0x90u ? (int)v : 0;
            if (ch == proj.par[P_CTLCH] - 1) {         /* on the control channel: the scale */
                if (vel)
                    toggle_note((int)(n % 12u));
            } else {                                   /* on a layer's channel: it plays the layer (Pad / Bells / Bass / Drums in) */
                en_note_in(ch, (int)n, vel);
            }
        }
    }
}

/* HELP CARDS (X0X's): hold one button alone for HELP_HOLD and a card says what it does. A key, a
 * turn or another button puts it away; letting go after its card does nothing else. PLAY acts on
 * its press, and SEL has no job here: neither has a card. */
#define HELP_HOLD 900u
#define RESET_HOLD 1500u
static void help_tick(uint32_t btn, uint32_t keys)
{
    uint32_t now = plat_ms();
    int i;
    if (ui.help) {
        uint32_t m = 1u << (ui.help - 1);
        if (btn != m || keys || (int32_t)(ui.turn_t - ui.down_t[ui.help - 1]) > 0)
            ui.help = 0;
        return;
    }
    if (!btn || (btn & (btn - 1u)) || keys)
        return;
    for (i = 0; i < NB; i++)
        if (btn == 1u << i && i != B_PLAY && !(ui.btn_used & btn) && now - ui.down_t[i] >= HELP_HOLD &&
            (int32_t)(ui.turn_t - ui.down_t[i]) <= 0) {
            ui.help = (uint8_t)(i + 1);
            ui.btn_used |= btn;                  /* its release now does nothing */
        }
}

/* the step keys: let go quickly, a tap; held, the Step pages (hold_open), which close when the last is let go. rel: the keys let go this pass */
static void step_hold(uint32_t rel)
{
    const uint32_t now = plat_ms();
    int s;
    for (s = 0; s < 16; s++) {                   /* let go */
        static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
        if (!(rel >> WHITE[s] & 1u) || !(ui.step_held >> s & 1u))
            continue;
        ui.step_held &= (uint16_t)~(1u << s);
        if (!(ui.step_used >> s & 1u) && now - ui.step_t[s] < STEP_HOLD && step_mode())
            step_press(s);
        ui.step_used &= (uint16_t)~(1u << s);
    }
    if (ui.step_open && (!ui.step_held || !step_mode())) {      /* the last let go: back to the page it came from */
        ui.step_open = 0;
        if (step_view(ui.view))
            set_view(ui.step_ret);
    }
    if (ui.step_held && !ui.step_open && step_mode()) {           /* held long enough: the Step page, if a lock can sit there */
        int open = 0, any = 0;
        for (s = 0; s < 16; s++)
            if ((ui.step_held >> s & 1u) && !(ui.step_used >> s & 1u) && now - ui.step_t[s] >= STEP_HOLD) {
                open = 1;
                any |= lock_slot(ui.track, s) >= 0;
            }
        if (open && !any) {                      /* (Lock follow, generated) a rest has no hit to lock */
            warn("NO HIT HERE", 0);
            ui.step_used |= ui.step_held;
        } else if (open) {
            ui.step_open = 1;
            ui.step_ret = ui.view;
            ui.step_used |= ui.step_held;
            set_view(V_STEP);
        }
    }
    if (ui.step_open && !step_view(ui.view))                      /* gone to another page while holding */
        ui.step_open = 0;
}

static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i;
    int32_t e;
    if (ui.confirm) {                            /* asked to clear the piece: EDIT says yes; a button, key or knob says no and does nothing else */
        const uint32_t pr = btn & ~ui.btn;
        int any = 0;
        for (i = 0; i < NE; i++)
            if (plat_enc((int)i))
                any = 1;
        for (i = 0; i < NB; i++)
            if (pr >> i & 1u)
                ui.down_t[i] = plat_ms();
        ui.btn_used = btn;                       /* (what is held does nothing when let go) */
        midi_in();
        if (pr >> B_EDIT & 1u) {
            ui.confirm = 0;
            clear_piece();
        } else if (pr || (keys & ~ui.keys) || any || plat_ms() - ui.confirm_t > CONFIRM_MS) {
            ui.confirm = 0;
            warn("NOT CLEARED", 0);
        } else {
            ui.msg_until = plat_ms() + 1300u;    /* the question stays up */
        }
        ui.btn = btn;
        ui.keys = keys;
        ui.act_t = plat_ms();
        return;
    }
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        if (!(ch & m))
            continue;
        if (btn & m) {
            ui.btn_used &= ~m;
            ui.down_t[i] = plat_ms();
            if (i == B_SAVE)
                ui.reset_done = 0;
            if (i == B_PLAY)                   /* transport on the press */
                button((int)i);
            if ((i == B_OCTUP || i == B_OCTDN) && (btn >> B_SEL & 1u)) {   /* with SEL held: the pages, all of them */
                layer_page(i == B_OCTUP ? 1 : -1);
                ui.btn_used |= m | 1u << B_SEL;
            }
            if ((btn >> B_EDIT & 1u) && (i == B_ENV || i == B_ARP || i == B_LFO || i == B_SEQ)) {   /* EDIT + a layer's button: its mute */
                mute_layer(i == B_ENV ? 0 : i == B_ARP ? 1 : i == B_LFO ? 2 : 3);
                ui.btn_used |= m | 1u << B_EDIT;
            }
            if ((btn >> B_GLO & 1u) && !(btn >> B_SEL & 1u) && (i == B_ENV || i == B_ARP || i == B_LFO || i == B_SEQ)) {   /* GLO + a layer's button: solo */
                solo_layer(i == B_ENV ? 0 : i == B_ARP ? 1 : i == B_LFO ? 2 : 3);
                ui.btn_used |= m | 1u << B_GLO;
            }
            if (i == B_FX)
                ui.regen_done = 0;
            if (i == B_GLO && (btn >> B_SEL & 1u)) {                       /* SEL + GLO held: the drums stutter */
                knob_set(P_STUTTER, 1);
                ui.stutter = 1;
                say("STUTTER", 0);
                ui.btn_used |= m | 1u << B_SEL;
            }
        } else if (!(ui.btn_used & m) && i != B_PLAY) {
            button((int)i);
        }
    }
    if (ui.sel_pend && plat_ms() - ui.sel_t > SEL_DBL) {                   /* one click, not two: into the page's menu */
        ui.sel_pend = 0;
        if (menu_child(ui.view) >= 0)
            set_view(menu_child(ui.view));
        else
            say("NO SUB-PAGE", 0);
    }
    if (btn == 1u << B_FX && !keys && !ui.regen_done && plat_ms() - ui.down_t[B_FX] > REGEN_HOLD) {   /* FX held: new drum patterns */
        ui.regen_done = 1;
        ui.btn_used |= 1u << B_FX;
        ui.help = 0;
        regenerate();
    }
    if (ui.stutter && !((btn >> B_GLO & 1u) && (btn >> B_SEL & 1u))) {    /* either let go: the pattern carries on */
        knob_set(P_STUTTER, 0);
        ui.stutter = 0;
    }
    ch = keys ^ ui.keys;
    ui.keys = keys;
    for (i = 0; i < NKEYS; i++)
        if ((ch & keys) >> i & 1u) {
            /* the first six black keys (F#3 G#3 A#3 C#4 D#4 F#4) are the six drum tracks; the first two white keys, with EDIT, undo and redo */
            static const int8_t TOP[NKEYS] = {-1, 0, -1, 1, -1, 2, -1, -1, 3, -1, 4, -1, -1, 5, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
            if (btn >> B_EDIT & 1u) {            /* with EDIT held, a track's key mutes it; nothing else is played */
                if (i == 0 || i == 2)            /* the first two white keys: undo, redo */
                    undo_step(i == 0 ? -1 : 1);
                else if (TOP[i] >= 0)
                    mute_track(TOP[i]);
                ui.btn_used |= 1u << B_EDIT;     /* (EDIT's release then does not ask for the next chord) */
            } else if ((btn >> B_GLO & 1u) && !(btn >> B_SEL & 1u)) {   /* with GLO held, a track's key solos it */
                if (TOP[i] >= 0)
                    solo_track(TOP[i]);
                ui.btn_used |= 1u << B_GLO;      /* (GLO's release then does not open Setup) */
            } else if (btn >> B_SEL & 1u) {      /* with SEL held, a track's key opens its Kit page; nothing else is played */
                if (TOP[i] >= 0) {
                    ui.track = (uint8_t)TOP[i];
                    ui.vtype = (uint8_t)proj.par[P_TRK(ui.track, DP_MACH)];
                    set_view(V_KIT);
                }
                ui.btn_used |= 1u << B_SEL;
            } else if (step_mode() && white_step((int)i) >= 0) {   /* the Kit and Drum pages: the white keys are the steps */
                const int st = white_step((int)i);                /* held: the Step pages; a tap (let go within STEP_HOLD) cycles it (below) */
                if (st < en_drum_len[ui.track])
                    ui.step_held |= (uint16_t)(1u << st), ui.step_t[st] = plat_ms();
                if (ui.step_open)                                /* held on top of the page: its steps join those set together */
                    ui.step_used |= (uint16_t)(1u << st);
            } else {
                toggle_note((int)((5u + i) % 12u));  /* key 0 is F3 */
            }
        }
    step_hold(ch & ~keys);
    if (btn || keys || ch)
        ui.act_t = plat_ms();
    midi_in();
    if ((e = plat_enc(EN_SELECT)) != 0) {        /* SELECT: the pages; with HOME held, the tempo */
        if (btn >> B_HOME & 1u) {
            turn(EN_SELECT, P_TEMPO, e);
            ui.btn_used |= 1u << B_HOME;
            if (ui.view == V_UNIVERSE) {           /* Tempo is the Universe's first knob */
                ui.touched = 0;
                ui.touch_until = plat_ms() + 1200u;
            } else {
                char t[8];
                itoa_u((uint32_t)proj.par[P_TEMPO], t);
                say("TEMPO", t);
            }
        } else {
            const int v = menu_sibling((int)ui.view, e > 0 ? 1 : -1);   /* the pages of this depth, round */
            if (v >= 0)
                set_view(v);
        }
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        set_mode(proj.par[P_MODE] + (e > 0 ? 1 : -1));
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        set_piece(proj.piece + (e > 0 ? 1 : -1));
        ui.turn_t = plat_ms();
    }
    if ((btn >> B_SAVE & 1u) && !ui.reset_done && plat_ms() - ui.down_t[B_SAVE] > RESET_HOLD) {
        ui.reset_done = 1;                     /* held: clear the piece? */
        ui.btn_used |= 1u << B_SAVE;
        ui.help = 0;
        ui.confirm = 1;
        ui.confirm_t = plat_ms();
        warn("CLEAR PATCH?", "EDIT: YES");
    }
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            turn(EN_K1 + (int)i, view_knob(ui.view, i), e);
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 1200u;
            ui.act_t = ui.turn_t = plat_ms();
        }
    help_tick(btn, keys);
}

/* ------------------------------------------------------------- screen --- */
/* three bands: the header (28 px), the universe (144), the knobs (68) */
#define HDR_H 28
#define MAIN_Y 28
#define MAIN_H 144
#define KNB_Y 172
#define KNB_H 68

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }

/* a rectangle with rounded corners (radius r, up to 6) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

/* a filled circle of radius r (0..6) centred on (cx, cy): HW[r][d] is the half width d rows from the middle */
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    static const uint8_t HW[7][7] = {{0}, {1, 0}, {2, 1, 0}, {3, 2, 2, 0}, {4, 4, 3, 2, 0}, {5, 5, 4, 4, 3, 0},
                                     {6, 6, 5, 5, 4, 3, 0}};
    int32_t j;
    if (r <= 0) {
        cv_rect(cx, cy, 1, 1, c);
        return;
    }
    if (r > 6)
        r = 6;
    for (j = -r + 1; j < r; j++) {
        int32_t w = HW[r][j < 0 ? -j : j];
        cv_rect(cx - w, cy + j, 2 * w + 1, 1, c);
    }
}

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

/* anti-aliased drawing (X0X's): a pixel blended over the canvas, a disc, and a knob's ring */
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint16_t *q;
    uint32_t bg;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1 || !a)
        return;
    q = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 16u) {
        *q = swap16(c);
        return;
    }
    bg = swap16(*q);
    *q = swap16((uint32_t)(((((c >> 11) * a + (bg >> 11) * (16u - a)) >> 4) << 11) |
                           (((((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (16u - a)) >> 4) << 5) |
                           (((c & 31u) * a + (bg & 31u) * (16u - a)) >> 4)));
}

static void disc(float cx, float cy, float r, uint16_t c)
{
    int32_t x0 = (int32_t)fm_floorf(cx - r - 1.0f), x1 = (int32_t)(cx + r + 1.0f);
    int32_t y0 = (int32_t)fm_floorf(cy - r - 1.0f), y1 = (int32_t)(cy + r + 1.0f), x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy * dy);
            px_blend(x, y, c, (uint32_t)(fm_clampf(r - d + 0.5f, 0.0f, 1.0f) * 16.0f + 0.5f));
        }
}

/* atan2 in turns, 0..1 from +x going clockwise on screen (y down) */
static float turns(float y, float x)
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), a = ax < ay ? ax / (ay + 1e-9f) : ay / (ax + 1e-9f), s = a * a, r;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;   /* atan on [0, 1] */
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = FM_PI - r;
    if (y < 0.0f)
        r = FM_TWO_PI - r;
    return r * (1.0f / FM_TWO_PI);
}

/* a knob: a 270-degree track from 7:30 to 4:30, anti-aliased, round ends; the value filled from
 * the start (or from the top, for a centred value) and a round handle */
static void arc(int32_t cx, int32_t cy, int32_t r, float v, uint16_t track, uint16_t fill, uint16_t bg, int bipolar)
{
    const float th = 3.4f, a0 = 0.375f, sweep = 0.75f;
    float ro = (float)r, ri = ro - th, rm = ro - th * 0.5f, fx = (float)cx + 0.5f, fy = (float)cy + 0.5f, lo, hi;
    int32_t x, y;
    v = fm_clampf(v, 0.0f, 1.0f);
    lo = bipolar ? (v < 0.5f ? v : 0.5f) : 0.0f;
    hi = bipolar ? (v < 0.5f ? 0.5f : v) : v;
    for (y = -r - 1; y <= r + 1; y++)
        for (x = -r - 1; x <= r + 1; x++) {
            float dx = (float)x, dy = (float)y, d = fm_sqrtf(dx * dx + dy * dy), t, a;
            a = fm_clampf(ro + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ri + 0.5f, 0.0f, 1.0f);
            if (a <= 0.0f)
                continue;
            t = turns(dy, dx) - a0;
            if (t < 0.0f)
                t += 1.0f;
            t /= sweep;
            if (t > 1.0f)
                continue;
            px_blend(cx + x, cy + y, (t >= lo && t <= hi) ? fill : track, (uint32_t)(a * 16.0f + 0.5f));
        }
    {
        float e0 = a0 * FM_TWO_PI, e1 = (a0 + sweep) * FM_TWO_PI, ev = (a0 + sweep * v) * FM_TWO_PI;
        float el = (a0 + sweep * lo) * FM_TWO_PI;
        disc(fx + fm_cosf(e0) * rm - 0.5f, fy + fm_sinf(e0) * rm - 0.5f, th * 0.5f, lo <= 0.0f && hi > 0.0f ? fill : track);
        disc(fx + fm_cosf(e1) * rm - 0.5f, fy + fm_sinf(e1) * rm - 0.5f, th * 0.5f, hi >= 1.0f ? fill : track);
        if (hi > lo)
            disc(fx + fm_cosf(el) * rm - 0.5f, fy + fm_sinf(el) * rm - 0.5f, th * 0.5f, fill);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 1.3f, bg);
        disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 0.6f, fill);
    }
}

static void caps(char *d, const char *s, int n)  /* s in capitals, at most n - 1 characters */
{
    int i;
    for (i = 0; i < n - 1 && s[i]; i++)
        d[i] = (char)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
    d[i] = 0;
}

static uint16_t mix(uint16_t a, uint16_t b, int t)   /* t 0..16: a -> b */
{
    int r, g, bl;
    if (t <= 0)
        return a;
    if (t >= 16)
        return b;
    r = ((a >> 11) * (16 - t) + (b >> 11) * t) / 16;
    g = (((a >> 5) & 63) * (16 - t) + ((b >> 5) & 63) * t) / 16;
    bl = ((a & 31) * (16 - t) + (b & 31) * t) / 16;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static int q16(float x) { return x <= 0.0f ? 0 : x >= 1.0f ? 16 : (int)(x * 16.0f + 0.5f); }

/* a panel over the backdrop: the colour at a/16 over what is there (cv_round's shape) */
#define PANEL_A 13
static void rect_a(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, uint32_t a)
{
    int32_t i, j;
    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++)
            px_blend(i, j, c, a);
}
static void round_a(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c, uint32_t a)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    rect_a(x, y + r, w, h - 2 * r, c, a);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        rect_a(x + d, y + j, w - 2 * d, 1, c, a);
        rect_a(x + d, y + h - 1 - j, w - 2 * d, 1, c, a);
    }
}

/* ---- the backdrop: the dregan.dev mandala behind every screen ----------------------------------------------------------
 * A port of mandala-bar.js (the site's music page): 42 nested rings, each 0.86 of the one outside, turned a little more than
 * the last; the inner ones sharp hexagons, the outer ones petals that breathe; the colour drifts across a green-free arc.
 * It is not drawn as paths but found for each pixel (no frame buffer to spare): from a pixel's angle and distance, which ring
 * band it is in, and how near the band's edges (the rings' lines). A quadratic petal is the hexagon's side with a bulge
 * 2u(1-u) times how far the control point is out. Done a 2 by 2 block at a time, once every 96 ms, with the three bands of
 * the screen in one frame (the main one only ever draws every third frame). Backdrop: 0 moving, 1 still, 2 off. */
#define MDL_RINGS 42
#define MDL_BLK 2                                /* a sample covers this many pixels each way */
#define MDL_GAIN 0.42f                           /* how much of the site's colour: the text is on top of it */
static const float MDL_HEX[17] = {1.000000f, 0.965606f, 0.937379f, 0.914561f, 0.896575f, 0.882992f, 0.873498f, 0.867884f, 0.866025f, 0.867884f, 0.873498f, 0.882992f, 0.896575f, 0.914561f, 0.937379f, 0.965606f, 1.000000f};
static uint8_t mdl_boot;                         /* the start-up screen draws the mandala whatever Visual says */
static float mdl_t = 20.0f;                      /* seconds of drift (kept while still, so it resumes where it was) */
static uint32_t mdl_n, mdl_ms, mdl_prep_n = 0xFFFFFFFFu;
static float mdl_cx, mdl_cy, mdl_r0, mdl_rot[MDL_RINGS], mdl_rad[MDL_RINGS];
static int16_t mdl_k[MDL_RINGS][6];              /* Q12: how far each vertex's petal control point is out past the straight side */
static uint16_t mdl_fill[MDL_RINGS], mdl_line[MDL_RINGS];

/* hue (degrees), saturation and lightness (0..1) over K_BG at alpha a: an RGB565 colour */
static uint16_t mdl_col(float hue, float s, float l, float a)
{
    float c = (1.0f - fm_fabsf(2.0f * l - 1.0f)) * s, h6 = hue * (1.0f / 60.0f), m = l - c * 0.5f, x, rgb[3];
    int hi = (int)h6 % 6, k;
    x = c * (1.0f - fm_fabsf(h6 - 2.0f * fm_floorf(h6 * 0.5f) - 1.0f));
    rgb[0] = hi == 0 || hi == 5 ? c : hi == 1 || hi == 4 ? x : 0.0f;
    rgb[1] = hi == 1 || hi == 2 ? c : hi == 0 || hi == 3 ? x : 0.0f;
    rgb[2] = hi == 3 || hi == 4 ? c : hi == 2 || hi == 5 ? x : 0.0f;
    for (k = 0; k < 3; k++) {
        static const uint8_t BGC[3] = {BG_R, BG_G, BG_B};
        float v = (rgb[k] + m) * 255.0f;
        rgb[k] = (float)BGC[k] + (v - (float)BGC[k]) * a;
    }
    return RGB((int)rgb[0], (int)rgb[1], (int)rgb[2]);
}

/* the rings for time t: each one's size, turn, petals and colours (42 of them a tick) */
static void mdl_prep(float t)
{
    const float sharp = 0.8660254f, petal = 1.45f, twist = 0.15f + 0.1f * fm_sinf(t * 0.2f);
    float r = 480.0f;
    int i, v;
    mdl_cx = 120.0f + 48.0f * fm_sinf(t * 0.13f);
    mdl_cy = 120.0f + 48.0f * fm_cosf(t * 0.09f);
    mdl_r0 = r;
    for (i = 0; i < MDL_RINGS; i++) {
        float frac = 1.0f - (float)i / (float)(MDL_RINGS - 1), fe = frac * frac, cf = sharp + fe * (petal - sharp);
        float rot = (float)i * twist + t * 0.05f, hp = (float)i * 0.20f + t * 0.15f;
        float hue = 185.0f + (1.0f - fm_cosf(hp)) * 0.5f * 240.0f, fade = 1.0f - frac * 0.85f;
        if (hue >= 360.0f)
            hue -= 360.0f;
        mdl_rad[i] = r;
        r *= 0.86f;
        rot *= 1.0f / FM_TWO_PI;
        mdl_rot[i] = rot - fm_floorf(rot);
        for (v = 0; v < 6; v++) {
            float e = cf * (1.0f + fe * 0.35f * fm_sinf(t * 1.2f + (float)i * 0.5f + (float)v * 1.7f)) - sharp;
            mdl_k[i][v] = (int16_t)(e * 4096.0f);
        }
        mdl_fill[i] = mdl_col(hue, 0.85f, 0.55f, 0.22f * fade * MDL_GAIN * 1.6f);
        mdl_line[i] = mdl_col(hue, 0.90f, 0.60f, fade * MDL_GAIN);
    }
}

/* ring i's edge at angle tt (turns): the hexagon's side out to the vertices, and the petal's bulge */
static float mdl_rho(int i, float tt)
{
    float a = (tt - mdl_rot[i] + 1.0f) * 6.0f, fl = fm_floorf(a), u = a - fl, g = u * 16.0f, fr;
    int v = (int)fl, k = (int)g;
    if (v >= 6)
        v -= 6;
    fr = g - (float)k;
    return mdl_rad[i] * (MDL_HEX[k] + (MDL_HEX[k + 1] - MDL_HEX[k]) * fr + 2.0f * u * (1.0f - u) * ((float)mdl_k[i][v] * (1.0f / 4096.0f)));
}

/* the colour at a point (dx, dy from the pattern's centre) */
static uint16_t mdl_at(float dx, float dy)
{
    float r2 = dx * dx + dy * dy, r, tt, f, ro, ri;
    int i, n;
    if (r2 < 4.0f)
        return mdl_fill[MDL_RINGS - 2];
    r = fm_sqrtf(r2);
    tt = turns(dy, dx);
    f = fm_log2f(mdl_r0 / r) * 4.596f;           /* about which ring (log of 0.86 per ring) */
    i = f <= 0.0f ? 0 : (int)f;
    if (i > MDL_RINGS - 2)
        i = MDL_RINGS - 2;
    ro = mdl_rho(i, tt);
    ri = mdl_rho(i + 1, tt);
    for (n = 0; n < 3; n++) {                    /* the estimate is a ring out at most: settle on the band the point is in */
        if (r > ro) {
            if (!i)
                return K_BG;
            i--;
            ri = ro;
            ro = mdl_rho(i, tt);
        } else if (r <= ri) {
            if (i >= MDL_RINGS - 2)
                return mdl_fill[i];
            i++;
            ro = ri;
            ri = mdl_rho(i + 1, tt);
        } else {
            break;
        }
    }
    {   /* its band's tint, and the line of the nearer edge */
        float d0 = ro - r, d1 = r - ri, d = d0 < d1 ? d0 : d1, cov = 1.0f - d * 0.55f;
        if (cov <= 0.0f)
            return mdl_fill[i];
        return mix(mdl_fill[i], mdl_line[d0 < d1 ? i : i + 1], (int)(cov * 16.0f + 0.5f));
    }
}

/* every third frame: the clock (it stands still when Backdrop is Still or Off), and the rings for it */
static void mdl_step(void)
{
    const uint32_t now = plat_ms();
    if (proj.par[P_BACKDROP] == 0) {
        if (now - mdl_ms >= 80u) {
            mdl_t += (float)(now - mdl_ms) * 0.001f;
            mdl_ms = now;
            mdl_n++;
        }
    } else {
        mdl_ms = now;
    }
    if (proj.par[P_BACKDROP] != 2 && mdl_prep_n != mdl_n) {
        mdl_prep_n = mdl_n;
        mdl_prep(mdl_t);
    }
}

/* a band's canvas (rows y0 .. y0+h-1 of the screen) cleared to the backdrop */
static void cv_backdrop(uint32_t w, uint32_t h, int32_t y0)
{
    uint32_t x, y;
    cv_begin(w, h, K_BG);
    if (proj.par[P_BACKDROP] == 2 && !mdl_boot)
        return;
    if (mdl_prep_n == 0xFFFFFFFFu) {             /* (nothing drawn yet: the first frame is a still one) */
        mdl_prep_n = mdl_n;
        mdl_prep(mdl_t);
    }
    for (y = 0; y < h; y += MDL_BLK) {
        const float dy = (float)(y0 + (int32_t)y) + (float)MDL_BLK * 0.5f - mdl_cy;
        for (x = 0; x < w; x += MDL_BLK) {
            const uint16_t c = swap16(mdl_at((float)x + (float)MDL_BLK * 0.5f - mdl_cx, dy));
            uint32_t j, i;
            for (j = 0; j < MDL_BLK && y + j < h; j++)
                for (i = 0; i < MDL_BLK && x + i < w; i++)
                    cv_px[(y + j) * w + x + i] = c;
        }
    }
}

/* the start-up screen (APP_SPLASH: fm1-base calls this at power-on, before anything else is up): the mandala across the whole screen, still,
 * with the name in the middle. Drawn once, in bands that fit the canvas. The Visual setting does not apply: it is the boot screen. */
void app_splash(void)
{
    enum { BAND = 40 };
    int32_t y;
    mdl_boot = 1;
    for (y = 0; y < 240; y += BAND) {
        cv_backdrop(240, BAND, y);
        text_c(120, 86 - y, &FONT_L, APP_NAME, K_TEXT);
        text_c(120, 132 - y, &FONT_S, APP_TAGLINE, K_DIM);
        cv_blit(0, (uint32_t)y);
    }
    mdl_boot = 0;
    lcd_sync();
}

static void tag(int32_t *x, const char *s, uint16_t bg, uint16_t fg)
{
    int32_t w = text_w(&FONT_XS, s) + 10;
    cv_round(*x, 6, w, 16, 6, bg);
    cv_text(*x + 5, 7, &FONT_XS, s, fg);
    *x += w + 4;
}

/* the battery (plat_battery): 0 (low) .. 3 bars, 4 a USB host powers the FM-1, -1 not read yet. The
 * simulator's "battery N" (host.c) stands in for it */
#ifdef PLAT_HOST
static int8_t batt_host = -2;                  /* -2: plat_battery's */
static int batt(void) { return batt_host > -2 ? batt_host : plat_battery(); }
#else
#define batt() plat_battery()
#endif
#define K_LOW RGB(228, 98, 64)                 /* the battery at one bar or none */
#define BATT_W 20                              /* the body 18 wide and its nub */
/* lying down at the header's right, its middle on the beat light's: three bars, rust at one or none; a
 * bolt instead on USB power; nothing until it is read */
static void draw_batt(int32_t x, int b)
{
    static const int8_t BOLT[7][2] = {{10, 2}, {9, 2}, {8, 2}, {7, 5}, {9, 2}, {8, 2}, {7, 2}};
    uint16_t c = b <= 1 ? K_LOW : K_DIM;
    int i;
    cv_round(x, 9, 18, 10, 2, c);
    cv_rect(x + 1, 10, 16, 8, K_BG);
    cv_rect(x + 18, 12, 2, 4, c);
    if (b == 4) {
        for (i = 0; i < 7; i++)
            cv_rect(x + BOLT[i][0], 10 + i, BOLT[i][1], 1, K_TEXT);
        return;
    }
    for (i = 0; i < b && i < 3; i++)
        cv_rect(x + 2 + i * 5, 11, 4, 6, b <= 1 ? K_LOW : K_PAD);
}
static const char *batt_words(int b)
{
    static const char *const W[5] = {"Battery low", "Battery one third", "Battery two thirds", "Battery full",
                                     "On USB power"};
    return b >= 0 && b <= 4 ? W[b] : 0;
}

/* the header: the piece in a tag, its root and mode; on the right, the battery, the tempo with a slow
 * beat light (a play triangle while resting) and a dot while there is something unsaved. Messages take
 * its place for a moment. */
static void draw_header(void)
{
    char t[24];
    int msg = plat_ms() < ui.msg_until;
    uint32_t h = hash(hash(hash(2166136261u, proj.piece | (uint32_t)proj.par[P_ROOT] << 8 | (uint32_t)proj.pool << 12),
                           en_playing | ui.dirty << 4 | (uint32_t)msg << 5 | (uint32_t)en_ext << 6 | (uint32_t)proj.par[P_MODE] << 8),
                      (uint32_t)proj.par[P_TEMPO] | (ui.view == V_SETUP ? plat_cpu_pct() << 8 : 0u) | (uint32_t)(en_ext_bpm & 0x1FFu) << 14 |
                      (uint32_t)(batt() + 1) << 24 | (uint32_t)app_spk_mute << 23 | (uint32_t)(en_own != 0) << 22);
    h = hash(h, mdl_n << 2 | (uint32_t)proj.par[P_BACKDROP]);
    if (msg)
        h = hash(hash(h, (uint32_t)ui.msg[0][0] << 8 | ui.msg[0][1]), ui.msg_until);
    if (en_playing)
        h = hash(h, (en_bars / 4u) & 1u);
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    cv_backdrop(240, HDR_H, 0);
    if (msg) {
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], K_TEXT);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], K_ACC);
    } else {
        int32_t x = 232, w;
        if (batt() >= 0) {
            x -= BATT_W;
            draw_batt(x, batt());
            x -= 6;
        }
        if (en_own) {                              /* a layer is played or guided from MIDI in */
            x -= text_w(&FONT_XS, "MIDI IN");
            cv_text(x, 8, &FONT_XS, "MIDI IN", K_ACC);
            x -= 8;
        }
        if (app_spk_mute) {                        /* the speaker is off: the sound goes over USB */
            x -= text_w(&FONT_XS, "USB");
            cv_text(x, 8, &FONT_XS, "USB", K_ACC);
            x -= 8;
        }
        if (ui.dirty) {                            /* unsaved */
            cv_round(x - 5, 12, 5, 5, 2, K_DIM);
            x -= 11;
        }
        if (en_ext) {                             /* "EXT 128": the tempo the clock gives */
            t[0] = 'E';
            t[1] = 'X';
            t[2] = 'T';
            t[3] = 0;
            if (en_ext_bpm) {
                t[3] = ' ';
                itoa_u(en_ext_bpm, t + 4);
            }
        } else {
            itoa_u((uint32_t)proj.par[P_TEMPO], t);
        }
        if (ui.view == V_SETUP) {                 /* Setup: the audio load too */
            char c[12] = "CPU ";
            itoa_u(plat_cpu_pct(), c + 4);
            x -= text_w(&FONT_XS, c);
            cv_text(x, 8, &FONT_XS, c, K_DIM);
            x -= 10;
        }
        x -= text_w(&FONT_S, t);
        cv_text(x, 6, &FONT_S, t, en_playing ? K_TEXT : K_DIM);
        x -= 16;
        if (en_playing) {                         /* a slow beat light */
            int on = ((en_bars / 4u) & 1u) == 0u;
            cv_round(x, 9, 10, 10, 5, on ? K_PAD : K_PAD_T);
        } else {
            int32_t j;                            /* resting: a play triangle */
            for (j = 0; j < 5; j++)
                cv_rect(x + 2 + j, 9 + j, 1, 11 - 2 * j, K_DIM);
        }
        w = text_w(&FONT_B, piece_name(proj.piece)) + 12;   /* the piece, in a coral tag */
        cv_round(4, 4, w, 20, 6, K_TEXT);
        cv_text(10, 6, &FONT_B, piece_name(proj.piece), K_BG);
        w += 10;                                  /* the root, then the mode, where they clear the right side */
        if (w + text_w(&FONT_XS, EN_NOTE_NAME[proj.par[P_ROOT]]) + 4 <= x) {
            w = cv_text(w, 8, &FONT_XS, EN_NOTE_NAME[proj.par[P_ROOT]], K_TEXT);
            if (w + 3 + text_w(&FONT_XS, mode_name()) + 4 <= x)
                cv_text(w + 3, 8, &FONT_XS, mode_name(), K_DIM);
        }
    }
    cv_blit(0, 0);
}

/* the universe: the scale as a ring of twelve, the chord lit in it; the four bell loops around it, each
 * a ring of its steps with its notes on it and its playhead going round; the three pulses on the
 * right, the four layers' levels on the left */
#define CX 120
#define CY 84
static const int32_t LOOP_R[EN_NLOOP] = {36, 43, 50, 57};

static void polar(int32_t cx, int32_t cy, float r, int i, int n, int32_t *x, int32_t *y)
{
    float a = (float)i * (FM_TWO_PI / (float)n);  /* step i of n, clockwise from the top */
    float sx = fm_sinf(a) * r, sy = fm_cosf(a) * r;
    *x = cx + (int32_t)(sx + (sx < 0.0f ? -0.5f : 0.5f));
    *y = cy - (int32_t)(sy + (sy < 0.0f ? -0.5f : 0.5f));
}

static const char *chord_now(char *nm)          /* the chord's name, as the universe shows it ("Em7") */
{
    int pcs[EN_NPAD + 1], k;
    pcs[0] = en_chord_root;
    for (k = 0; k < EN_NPAD; k++)
        pcs[k + 1] = en_chord[k] % 12;
    return en_chord_name(pcs, EN_NPAD + 1, nm);
}

static void draw_ring(void)
{
    uint32_t abs_pool = pool_abs(), chord = 0;
    int i, l;
    for (i = 0; i < EN_NPAD; i++)
        chord |= 1u << (en_chord[i] % 12u);
    for (l = 0; l < EN_NLOOP; l++) {
        int len = EN_LOOP_LEN[l], s, pos = en_loop_pos[l], g = q16(en_loop_glow[l]);
        for (s = 0; s < len; s++) {
            int32_t x, y;
            polar(CX, CY, (float)LOOP_R[l], s, len, &x, &y);
            if (en_loop_note[l][s] >= 0)
                cv_disc(x, y, 2, (s == pos && en_playing) ? mix(K_BELL, K_FROST, g / 2) : mix(K_BELL_T, K_BELL, 12));
            else
                cv_rect(x, y, 2, 2, K_LINE);
        }
        if (en_playing) {                        /* the playhead */
            int32_t x, y;
            polar(CX, CY, (float)LOOP_R[l], pos, len, &x, &y);
            cv_disc(x, y, 1 + g / 6, mix(K_DIM, K_BELL, g));
        }
    }
    for (i = 0; i < 12; i++) {                  /* the scale: C at the top */
        int32_t x, y;
        int in = (int)(abs_pool >> i & 1u), ch = (int)(chord >> i & 1u);
        polar(CX, CY, 24.0f, i, 12, &x, &y);
        if (i == proj.par[P_ROOT])
            cv_disc(x, y, 5, K_TEXT);           /* the root: ringed in ink */
        if (ch)
            cv_disc(x, y, 4, mix(K_PAD_T, K_PAD, 6 + q16(en_pad_level) * 10 / 16));
        else if (in)
            cv_disc(x, y, 3, mix(K_PAD_T, K_PAD, 7));
        else
            cv_disc(x, y, 1, K_LINE);
    }
    {   /* the chord's name, in the middle */
        char nm[16];
        chord_now(nm);
        if (text_w(&FONT_B, nm) <= 38)
            text_c(CX, CY - 8, &FONT_B, nm, en_frozen ? K_FROST : K_TEXT);
        else
            text_c(CX, CY - 6, &FONT_XS, nm, en_frozen ? K_FROST : K_TEXT);
    }
}

static void draw_meters(void)                    /* left: the four layers */
{
    static const uint16_t C[4] = {K_PAD, K_BELL, K_BASS, K_PULSE}, T[4] = {K_PAD_T, K_BELL_T, K_BASS_T, K_PULSE_T};
    float lv[4], bm = 0.0f, dm = 0.0f;
    int i;
    for (i = 0; i < EN_NLOOP; i++)
        bm = fm_maxf(bm, en_loop_glow[i]);
    for (i = 0; i < EN_NDRUM; i++)
        dm = fm_maxf(dm, en_drum_glow[i]);
    lv[0] = en_pad_level * (float)proj.par[P_PAD] * 0.01f;
    lv[1] = bm * (float)proj.par[P_BELLS] * 0.01f;
    lv[2] = en_bass_level * (float)proj.par[P_BASS] * 0.01f;
    lv[3] = dm * (float)proj.par[P_PULSE] * 0.01f;
    for (i = 0; i < 4; i++) {
        int32_t x = 10 + i * 11, h = (int32_t)(fm_clampf(lv[i], 0.0f, 1.0f) * 80.0f + 0.5f);
        cv_round(x, 46, 7, 86, 3, T[i]);
        if (h > 0)
            cv_round(x, 46 + 86 - h - 2, 7, h + 2, 3, C[i]);
    }
}

static void draw_pulse(void)                     /* right: a ring a track (the first three right, the rest to their left) */
{
    int d;
    for (d = 0; d < EN_NDRUM; d++) {
        int32_t cx = d < 3 ? 218 : 188, cy = 52 + (d % 3) * 34, s, n = en_drum_len[d];
        if (!proj.par[P_TRK(d, DP_MACH)])        /* a track that is off has no ring */
            continue;
        int g = q16(en_drum_glow[d]);
        uint32_t p = en_drum_pat[d];
        for (s = 0; s < n; s++) {
            int32_t x, y;
            int cur = en_playing && s == en_drum_pos[d];
            polar(cx, cy, 13.0f, s, n, &x, &y);
            if ((p >> s & 1u) && en_pulse_rest)   /* sitting a few bars out: faded */
                cv_disc(x, y, 2, K_LINE);
            else if (p >> s & 1u)
                cv_disc(x, y, cur ? 3 : 2, cur ? K_PULSE : mix(K_PULSE_T, K_PULSE, 10));
            else if (cur)
                cv_disc(x, y, 1, K_DIM);
            else
                cv_rect(x, y, 2, 2, K_LINE);
        }
        if (g)
            cv_disc(cx, cy, 1 + g / 4, mix(K_BG, K_PULSE, g));
    }
}

/* a button's card (help_tick): its name, then what it does, in the universe's place. A line starting with a
 * space goes on from the one before (a screen reader joins them: sp_line) */
#define HELP_LINES 4
static const char *const BTN_LABEL[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                          "PLAY", "REC", "OCT-", "OCT+"};
static int help_lines(int b, const char *l[HELP_LINES])
{
    int n = 0;
#define L(t) (l[n++] = (t))
    switch (b) {
    case B_HOME: L("SONG: PLAY"); L("TEMPO, DENSITY, EVOLVE, DRIFT"); L("AGAIN: SHAPE, THEN DEEP"); L("+ SELECT: TEMPO"); break;
    case B_ENV: L("PAD: PLAY"); L("LEVEL, BRIGHT, SWELL, TYPE"); L("AGAIN: SHAPE, THEN DEEP"); break;
    case B_ARP: L("LEAD: PLAY"); L("LEVEL, DAMPING, DECAY, SKIP"); L("AGAIN: SHAPE, THEN DEEP"); break;
    case B_LFO: L("BASS: PLAY"); L("LEVEL, CUTOFF, WALK, SKIP"); L("AGAIN: SHAPE, THEN DEEP"); break;
    case B_SEQ: L("DRUMS: PLAY"); L("LEVEL, HITS (0: FIXED),"); L("MUTATE, SKIP"); L("KIT KEYS: STEPS. HOLD ONE: ITS OWN SOUND"); break;
    case B_FX: L("FX: PLAY"); L("DELAY, REVERB, SIZE, DRIVE"); L("AGAIN: SHAPE, THEN DEEP"); L("KEEP HOLDING: NEW PATTERNS"); break;
    case B_GLO: L("SETUP: PLAY"); L("TUNE, CTL CH, SPEAKER, LIGHTS"); L("SEL + GLO HELD: STUTTER"); L("+ LAYER BUTTON OR BLACK KEY: SOLO"); break;
    case B_EDIT: L("THE NEXT CHORD, ON THE BAR"); L("+ F3: UNDO. + G3: REDO"); L("+ A BLACK KEY: MUTE A TRACK"); L("+ ENV, ARP, LFO, SEQ: MUTE"); break;
    case B_REC: L("HOLD: THE CHORD STAYS"); L(" AND THE REVERB RINGS ON"); L("AGAIN: RELEASE"); break;
    case B_OCTDN: L("THE LEAD AN OCTAVE DOWN"); L("WITH SEL: ALL THE PAGES"); L("BOTH AT POWER-ON: CALIBRATE"); break;
    case B_OCTUP: L("THE LEAD AN OCTAVE UP"); L("WITH SEL: ALL THE PAGES"); L("BOTH AT POWER-ON: CALIBRATE"); break;
    case B_SEL: L("THE MENUS"); L("CLICK: DOWN A DEPTH"); L("TWICE: UP. + A BLACK KEY:"); L(" THAT DRUM TRACK"); break;
    case B_SAVE: L("SAVES ALL EIGHT PATCHES"); L("KEEP HOLDING: CLEAR THE PATCH,"); L(" THEN EDIT TO CONFIRM"); break;
    default: break;
    }
#undef L
    return n;
}

static void draw_help(void)
{
    const char *l[HELP_LINES];
    int n = help_lines(ui.help - 1, l), k;
    round_a(16, 14, 208, 116, 6, K_PANEL, 15);
    cv_round(16, 14, 208, 26, 6, K_TEXT);
    cv_rect(16, 34, 208, 6, K_TEXT);
    text_c(120, 18, &FONT_B, BTN_LABEL[ui.help - 1], K_BG);
    for (k = 0; k < n; k++)
        text_c(120, 56 + k * 20, &FONT_S, l[k] + (l[k][0] == ' '), K_TEXT);
}

/* the kit's page: a row a drum track (its number, machine, steps and level), the one being set up marked */
static void draw_kit(void)
{
    int d;
    for (d = 0; d < EN_NDRUM; d++) {
        const int32_t y = 3 + d * 20;
        const int sel = d == ui.track, on = proj.par[P_TRK(d, DP_MACH)];
        const uint16_t ink = sel ? K_TEXT : on ? K_DIM : K_LINE;
        char n[2] = {(char)('1' + d), 0};
        int32_t x, s, lv;
        const int mut = proj.par[P_DMUTE + d];
        if (sel)
            round_a(2, y - 1, 236, 19, 5, K_PANEL, PANEL_A);
        cv_text(10, y + 1, &FONT_S, n, sel ? K_ACC : ink);
        cv_text(26, y + 1, &FONT_S, on ? en_machine_name(proj.par[P_TRK(d, DP_MACH)]) : "off", ink);
        if (!on)
            continue;
        for (s = 0, x = 84; s < en_drum_len[d]; s++, x += 8) {
            const int cur = en_playing && s == en_drum_pos[d];
            if (en_drum_pat[d] >> s & 1u) {
                const int acc = en_drum_acc[d] >> s & 1u;       /* an accent: a taller bar */
                cv_round(x, y + 3 - acc * 2, 6, 11 + acc * 4, 2, en_pulse_rest || mut ? K_LINE : cur ? K_TEXT : K_PULSE);
            }
            else
                cv_rect(x + 2, y + 8, 3, 3, cur ? K_DIM : K_LINE);
            if (en_drum_lockm[d] >> s & 1u)                      /* a step with a lock of its own: a dot over it */
                cv_rect(x + 1, y - 1, 4, 3, K_ACC);
            if (sel && (ui.step_held >> s & 1u))                  /* a step held: under it */
                cv_rect(x, y + 16, 6, 2, K_TEXT);
        }
        lv = (int32_t)proj.par[P_TRK(d, DP_LEVEL)] * 20 / 200;
        if (mut) {
            cv_text(214, y + 1, &FONT_XS, "mute", K_DIM);
            continue;
        }
        cv_rect(216, y + 8, 20, 3, K_LINE);
        if (lv > 0)
            cv_rect(216, y + 8, lv, 3, sel ? K_ACC : K_DIM);
    }
    if (ui.step_open) {                          /* the Step page: which step (and how many more), and how many locks it has */
        char t[20], u[16];
        int s = step_first(), n = 0, c = 0, l = 0, i;
        const int ks = lock_slot(ui.track, s);
        for (i = 0; i < 16; i++)
            n += ui.step_held >> i & 1u;
        for (i = 0; i < proj.nlock[proj.piece]; i++) {
            const int key = proj.lock[proj.piece][i].key;
            c += (key >> 9) == ui.track && (key >> 5 & 15) == ks;
        }
        t[l++] = 'T', t[l++] = (char)('1' + ui.track), t[l++] = ' ';
        memcpy(t + l, "STEP ", 5), l += 5;
        itoa_u((uint32_t)(s + 1), t + l);
        while (t[l])
            l++;
        if (n > 1) {
            t[l++] = ' ', t[l++] = '+';
            itoa_u((uint32_t)(n - 1), t + l);
        }
        cv_text(10, 125, &FONT_S, t, K_ACC);
        if (c) {
            itoa_u((uint32_t)c, u);
            l = 0;
            while (u[l])
                l++;
            memcpy(u + l, c == 1 ? " lock" : " locks", 7);
        } else {
            memcpy(u, "no locks", 9);
        }
        cv_text(232 - text_w(&FONT_S, u), 125, &FONT_S, u, c ? K_TEXT : K_DIM);
    }
}

/* a voice knob, being turned: its entries as words, the one it is on in the middle */
static void draw_voice_list(int k)
{
    const int drum = voice_kind(k) == VK_DRUM;
    int lo, hi, cur = knob_get(k), r;
    char t[28], u[28];
    knob_range(k, &lo, &hi);
    {
        const char *a = drum ? "DRUM SOUND FOR TRACK " : voice_kind(k) == VK_PAD ? "PAD VOICE" : voice_kind(k) == VK_BELLS ? "LEAD VOICE" : "BASS VOICE";
        int32_t x = cv_text(10, 1, &FONT_XS, a, K_DIM);
        if (drum) {
            u[0] = (char)('1' + ui.track);
            u[1] = 0;
            cv_text(x, 1, &FONT_XS, u, K_ACC);
        }
        itoa_u((uint32_t)(cur - lo + 1), t);
        {
            int n = 0;
            while (t[n])
                n++;
            t[n++] = ' ';
            t[n++] = '/';
            t[n++] = ' ';
            itoa_u((uint32_t)(hi - lo + 1), t + n);
        }
        cv_text(232 - text_w(&FONT_XS, t), 1, &FONT_XS, t, K_DIM);
    }
    for (r = -2; r <= 2; r++) {
        const int i = cur + r;
        const int32_t y = 17 + (r + 2) * 22;
        if (i < lo || i > hi)
            continue;
        if (drum && i == 0) {
            t[0] = 'O', t[1] = 'f', t[2] = 'f', t[3] = 0;
        } else {
            const int e = vent(voice_kind(k), i - drum);
            t[0] = 0;
            if (e >= 0)
                voice_label(voice_kind(k), e, t, (int)sizeof t);
            if (!t[0])
                continue;
        }
        if (r == 0) {
            round_a(4, y - 2, 232, 22, 6, K_PANEL, PANEL_A);
            cv_text(12, y, &FONT_B, t, K_ACC);
        } else {
            cv_text(14, y + 1, &FONT_S, t, K_DIM);
        }
    }
}

static void draw_hint(void)                      /* what the knob being turned does */
{
    const char *h = ui.touched >= 0 && plat_ms() < ui.touch_until ? view_hint(ui.view, ui.touched) : 0;
    if (h)
        cv_text(120 - text_w(&FONT_XS, h) / 2, 128, &FONT_XS, h, K_DIM);
}

/* Setup's foot while USB audio streams: the glitches the audio input has counted since the device started (D blocks dropped,
 * U frames repeated, M packets missed, S stalls). They stay at 0 when a recording is clean */
static void draw_usb_stats(void)
{
    static const char NAME[4] = {'D', 'U', 'M', 'S'};
    uint32_t st[8], i, n = 0;
    char t[48];
    plat_usb_audio_stats(st);
    if (!st[6] && !st[7] && !st[0] && !st[1])    /* never streamed */
        return;
    t[n++] = 'U', t[n++] = 'S', t[n++] = 'B', t[n++] = ' ';
    for (i = 0; i < 4; i++) {
        t[n++] = NAME[i];
        itoa_u(st[i], t + n);
        while (t[n])
            n++;
        t[n++] = ' ';
    }
    t[n++] = 'R';                                 /* the longest render of the last second, in tenths of a ms (58 = the whole half) */
    itoa_u((plat_render_peak_us() + 50u) / 100u, t + n);
    while (t[n])
        n++;
    t[n] = 0;
    cv_text(120 - text_w(&FONT_XS, t) / 2, 128, &FONT_XS, t, st[0] || st[1] || st[2] ? K_ACC : K_DIM);
}

/* ... and the MIDI clock's: what has come in (ticks, then Start, Continue, Stop), and the tempo it measured */
static void draw_clock_stats(void)
{
    static const char NAME[4] = {'T', 'S', 'C', 'P'};
    uint32_t i, n = 0;
    char t[56];
    if (!ui.clk_n[0] && !ui.clk_n[1] && !ui.clk_n[2] && !ui.clk_n[3])
        return;
    t[n++] = 'C', t[n++] = 'L', t[n++] = 'K', t[n++] = ' ';
    for (i = 0; i < 4; i++) {
        t[n++] = NAME[i];
        itoa_u(ui.clk_n[i], t + n);
        while (t[n])
            n++;
        t[n++] = ' ';
    }
    t[n] = 0;
    cv_text(120 - text_w(&FONT_XS, t) / 2, 118, &FONT_XS, t, K_DIM);
}

/* the scope: what is selected, drawn dim behind the page. The pad, bells or bass page shows its layer, a drum page its track, the drums' own page all
 * six; Song, FX and Setup show the mix. It starts at a rising zero crossing, so a steady note stands still. */
static int scope_for(int v)
{
    const int t = menu_top(v);
    if (kit_view(v))
        return 6 + ui.track;
    return t == V_PAD ? 2 : t == V_BELLS ? 3 : t == V_BASS ? 4 : t == V_DRUMS ? 5 : 1;
}
static void draw_scope(void)
{
    static const uint16_t C[4] = {K_PAD, K_BELL, K_BASS, K_PULSE}, T[4] = {K_PAD_T, K_BELL_T, K_BASS_T, K_PULSE_T};
    uint32_t w, i, s0;
    const int8_t *b = en_scope_buf(&w);
    const int src = ui.scope_src;
    int x, y0 = MAIN_H / 2, pk = 0, py = 0;
    float k;
    uint16_t col;
    if (!src || w < 400u)
        return;
    s0 = w - 240u;
    for (i = w - 368u; i < w - 240u; i++)       /* the first rise through zero in the 128 before the window */
        if (b[(i - 1u) & (EN_SCOPE_N - 1u)] < 0 && b[i & (EN_SCOPE_N - 1u)] >= 0) {
            s0 = i;
            break;
        }
    for (x = 0; x < 240; x++) {
        const int v = b[(s0 + (uint32_t)x) & (EN_SCOPE_N - 1u)];
        pk = (v < 0 ? -v : v) > pk ? (v < 0 ? -v : v) : pk;
    }
    ui.scope_live = pk >= 2;
    ui.scope_pk = fm_maxf((float)pk, ui.scope_pk * 0.94f);
    k = 62.0f / fm_maxf(ui.scope_pk, 14.0f);
    col = src == 1 ? K_LINE : mix(T[(src < 6 ? src : 5) - 2], C[(src < 6 ? src : 5) - 2], 4);
    for (x = 0; x < 240; x++) {
        const int y = y0 - (int)((float)b[(s0 + (uint32_t)x) & (EN_SCOPE_N - 1u)] * k);
        const int a = x ? (py < y ? py : y) : y, h = x ? (py < y ? y - py : py - y) + 1 : 1;
        cv_rect(x, a, 1, h, col);
        py = y;
    }
}

static void draw_main(void)
{
    uint32_t h = hash(2166136261u, pool_abs() | (uint32_t)proj.par[P_ROOT] << 12 | (uint32_t)en_frozen << 16 | proj.piece << 24 |
                                        (uint32_t)en_playing << 17 | (uint32_t)proj.par[P_MODE] << 20), i;
    if (ui.frame % 3u)                           /* the universe moves slowly: 20 frames a second is plenty */
        return;
    if (ui.help) {
        h = hash(hash(0x48454C50u, ui.help), mdl_n << 2 | (uint32_t)proj.par[P_BACKDROP]);
        if (h != ui.sig[1]) {
            ui.sig[1] = h;
            cv_backdrop(240, MAIN_H, MAIN_Y);
            draw_help();
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    {   /* the kit's page and a voice list being turned: what they show moves with the track, the knob and its value */
        const int tk = ui.touched >= 0 && plat_ms() < ui.touch_until ? ui.touched : -1;
        h = hash(h, ui.view | (uint32_t)ui.track << 8 | (uint32_t)(tk + 1) << 12 |
                        (uint32_t)(tk >= 0 ? knob_get(view_knob(ui.view, tk)) : 0) << 16);
    }
    for (i = 0; i < EN_NPAD; i++)
        h = hash(h, en_chord[i]);
    for (i = 0; i < EN_NLOOP; i++) {
        uint32_t s;
        h = hash(h, en_loop_pos[i] | (uint32_t)q16(en_loop_glow[i]) << 8);
        for (s = 0; s < EN_LOOP_LEN[i]; s++)
            h = hash(h, (uint32_t)(en_loop_note[i][s] >= 0));
    }
    for (i = 0; i < EN_NDRUM; i++) {
        h = hash(h, en_drum_pos[i] | (uint32_t)q16(en_drum_glow[i]) << 8 | en_drum_pat[i] << 13 | (uint32_t)en_pulse_rest << 31);
        h = hash(h, en_drum_len[i] | (uint32_t)proj.par[P_TRK(i, DP_MACH)] << 8 | (uint32_t)en_drum_lockm[i] << 16);
    }
    h = hash(h, (uint32_t)ui.step_held << 8 | (uint32_t)ui.step_open << 24);
    h = hash(h, mdl_n << 2 | (uint32_t)proj.par[P_BACKDROP]);
    if (ui.scope_live || en_playing)             /* a moving trace: a picture each time (20 a second) */
        h = hash(h, ui.frame);
    h = hash(h, (uint32_t)(en_drift * 40.0f) | (uint32_t)q16(en_pad_level) << 8 | (uint32_t)q16(en_bass_level) << 13);
    for (i = 0; i < 4; i++)
        h = hash(h, (uint32_t)proj.par[i]);
    if (ui.view == V_SETUP) {                    /* Setup's foot: the USB audio counters, the clock's */
        uint32_t st[8];
        plat_usb_audio_stats(st);
        for (i = 0; i < 4; i++)
            h = hash(h, st[i] + ui.clk_n[i] * 7u);
        h = hash(h, (plat_render_peak_us() + 50u) / 100u);
        h = hash(h, en_ext_bpm);
    }
    if (h == ui.sig[1])
        return;
    ui.sig[1] = h;
    cv_backdrop(240, MAIN_H, MAIN_Y);
    draw_scope();
    {
        const int tk = ui.touched >= 0 && plat_ms() < ui.touch_until ? ui.touched : -1;
        if (tk >= 0 && is_voice_knob(view_knob(ui.view, tk))) {
            draw_voice_list(view_knob(ui.view, tk));
            draw_hint();
            cv_blit(0, MAIN_Y);
            return;
        }
        if (kit_view(ui.view)) {
            draw_kit();
            draw_hint();
            cv_blit(0, MAIN_Y);
            return;
        }
        if (tk >= 0 && view_hint(ui.view, tk)) {     /* the universe, and the hint for the knob that is turned */
            draw_ring();
            draw_meters();
            draw_pulse();
            draw_hint();
            cv_blit(0, MAIN_Y);
            return;
        }
    }
    if (en_frozen) {                             /* the way to the next chord, top right (held: frozen) */
        cv_text(232 - text_w(&FONT_XS, "held"), 4, &FONT_XS, "held", K_FROST);
    } else {
        int32_t w = 30, f = (int32_t)(en_drift * (float)w + 0.5f);
        cv_round(232 - w, 8, w, 6, 3, K_LINE);
        if (f > 0)
            cv_round(232 - w, 8, f < 6 ? 6 : f, 6, 3, K_PAD);
    }
    draw_ring();
    draw_meters();
    draw_pulse();
    if (ui.view == V_SETUP) {
        draw_usb_stats();
        draw_clock_stats();
    }
    cv_blit(0, MAIN_Y);
}

/* the knob strip (X0X's): a rule with the page's name and five page dots at its right end; under
 * it a cell a knob: its name, a ring (or pips, for a switch of a few positions), the value. The
 * knob being turned is drawn on a tint. Only redrawn when what it shows changes (the rings cost a
 * square root and an arctangent per pixel). */
static void draw_knobs(void)
{
    uint32_t h = hash(2166136261u, ui.view | (uint32_t)ui.touched << 8), i;
    int now_touch = plat_ms() < ui.touch_until;
    for (i = 0; i < 4; i++)
        h = hash(h, (uint32_t)knob_get(view_knob(ui.view, i)));
    h = hash(h, (uint32_t)now_touch | (uint32_t)ui.step_held << 1 | (uint32_t)ui.track << 20);
    h = hash(h, mdl_n << 2 | (uint32_t)proj.par[P_BACKDROP]);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    cv_backdrop(240, KNB_H, KNB_Y);
    {   /* the rule; at its left end the page's name (below Play), at its right end where you are: the layer, the depth and the page's place in it */
        char t[28], u[20];
        int n, at = menu_pos(ui.view, &n), dp = view_depth(ui.view), k = 0;
        int32_t xt, xl = 4;
        const char *a = LAYER_NAME[view_layer(ui.view)], *d = DEPTH_NAME[dp];
        while (*a && k < 8)
            t[k++] = *a++;
        t[k++] = ' ';
        t[k++] = '-';
        t[k++] = ' ';
        while (*d && k < 20)
            t[k++] = *d++;
        if (dp >= 1 && dp <= 2 && n > 1) {         /* (its place among the pages of the depth) */
            t[k++] = ' ';
            itoa_u((uint32_t)at + 1u, t + k);
            while (t[k])
                k++;
            t[k++] = '/';
            itoa_u((uint32_t)n, t + k);
            while (t[k])
                k++;
        }
        t[k] = 0;
        xt = 237 - text_w(&FONT_XS, t);
        if (dp >= 1) {
            caps(u, view_name(ui.view), sizeof u);
            xl += text_w(&FONT_XS, u) + 5;
            cv_text(4, -1, &FONT_XS, u, K_TEXT);
        }
        cv_rect(xl, 5, xt - 5 - xl, 1, K_LINE);
        cv_text(xt, -1, &FONT_XS, t, K_ACC);
    }
    for (i = 0; i < 4; i++) {
        int k = view_knob(ui.view, i), lo, hi, v, hot = now_touch && ui.touched == (int)i;
        int32_t x = (int32_t)i * 60, cx = x + 30;
        char t[16];
        uint16_t bg = hot ? K_PANEL : K_BG, fill = hot ? K_ACC : K_PAD;
        if (kres(k) == K_NONE)
            continue;
        if (i)
            cv_rect(x, 16, 1, 46, K_LINE);
        if (hot)
            round_a(x + 3, 11, 54, 57, 6, K_PANEL, PANEL_A);
        knob_range(k, &lo, &hi);
        v = knob_get(k);
        caps(t, view_label(ui.view, i), sizeof t);
        text_c(cx, 12, &FONT_XS, t, hot ? K_TEXT : K_DIM);
        if (k != K_CPU && hi - lo < 6) {         /* a switch: its positions as pips */
            int n = hi - lo + 1, j, pw = n > 4 ? 6 : 9, gap = 3, w0 = n * (pw + gap) - gap;
            for (j = 0; j < n; j++)
                cv_round(cx - w0 / 2 + j * (pw + gap), 33, pw, 8, 2, j == v - lo ? fill : K_LINE);
        } else if (k != K_CPU) {
            arc(cx, 37, 12, hi > lo ? (float)(v - lo) / (float)(hi - lo) : 0.0f, K_LINE, fill, bg, lo < -1);   /* (-1: auto, not a centre) */
        }
        knob_text(k, t);
        text_c(cx, 50, &FONT_B, t, hot ? K_ACC : K_TEXT);
    }
    cv_blit(0, KNB_Y);
}

static void leds(void)
{
    uint32_t b = 0, k = 0, i, ap = pool_abs();
    b |= 1u << LAYER_BTN[menu_top(ui.view)];
    if (en_playing)
        b |= 1u << B_PLAY;
    if (en_frozen)
        b |= 1u << B_REC;
    if (proj.leds)
        for (i = 0; i < NKEYS; i++)
            if (ap >> ((5u + i) % 12u) & 1u)
                k |= 1u << i;
    if (step_mode()) {                           /* the white keys are the steps: lit for a hit or an accent, the playhead running along them */
        static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
        const uint32_t pat = en_drum_pat[ui.track], len = en_drum_len[ui.track];
        for (i = 0; i < 16; i++) {
            uint32_t lit = pat >> i & 1u;
            if (en_playing && i == en_drum_pos[ui.track] && i < len)
                lit ^= 1u;
            if (ui.step_held >> i & 1u)           /* a step held: its key stays lit */
                lit = 1;
            k = (k & ~(1u << WHITE[i])) | lit << WHITE[i];
        }
    }
    if ((ui.btn >> B_GLO & 1u) && !(ui.btn >> B_SEL & 1u)) {   /* GLO held: the solos. Lit: sounding */
        static const uint8_t TOPK[6] = {1, 3, 5, 8, 10, 13};
        static const uint8_t LBTN[4] = {B_ENV, B_ARP, B_LFO, B_SEQ};
        for (i = 0; i < 4; i++) {
            b &= ~(1u << LBTN[i]);
            if (!proj.par[P_MPAD + i])
                b |= 1u << LBTN[i];
        }
        for (i = 0; i < 6; i++) {
            k &= ~(1u << TOPK[i]);
            if (!proj.par[P_DMUTE + i] && proj.par[P_TRK(i, DP_MACH)])
                k |= 1u << TOPK[i];
        }
    }
    if (ui.btn >> B_EDIT & 1u) {                 /* EDIT held: the mutes. Lit: muted. Dark: playing, or a track with no machine (two levels: a dim one is too hard to tell).
                                                  * The layers' on their own buttons (ENV, ARP, LFO, SEQ), the six drum tracks on the first six black keys */
        static const uint8_t TOPK[6] = {1, 3, 5, 8, 10, 13};
        static const uint8_t LBTN[4] = {B_ENV, B_ARP, B_LFO, B_SEQ};
        for (i = 0; i < 4; i++) {
            b &= ~(1u << LBTN[i]);
            if (proj.par[P_MPAD + i])
                b |= 1u << LBTN[i];
        }
        for (i = 0; i < 6; i++) {
            k &= ~(1u << TOPK[i]);
            if (proj.par[P_DMUTE + i])
                k |= 1u << TOPK[i];
        }
    }
    plat_glow(proj.leds == 1);
    plat_leds(b, k);
    plat_lights_mid(0, 0);                       /* (after plat_leds: no dim keys) */
}

/* AUTOSAVE: a few seconds after a change, while resting and quiet, nothing touched (a flash erase
 * silences the audio for a moment: never while the universe grows; SAVE saves then) */
#define AUTOSAVE_QUIET 4000u
static void autosave(void)
{
    uint32_t now = plat_ms();
    if (!ui.dirty || en_playing || ui.btn || ui.keys || now - ui.act_t < AUTOSAVE_QUIET || en_pad_level > 0.01f)
        return;
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = now;
    }
}

/* ------------------------------------------------------ screen reader --- */
/* The screen as text for a screen reader on the computer (announce.c; fm1-reader): a page once it settles,
 * with its knobs; a knob's value as it turns; a help card as it comes up; the chord as it moves (queued: the
 * universe moves it by itself, every 20 s at the quickest); growing and resting from MIDI, and a MIDI clock
 * arriving or going; what a button did (say). WHERE (the reader asks, or it has just started listening) is
 * the whole screen in two: the page, its knobs and the header, then the universe (the chord, the scale).
 * Nothing is built while no reader listens. */
static struct {
    uint8_t view, help, ext, started;
    int16_t val[4];
    uint32_t chord;                            /* the chord's name, hashed */
} sp;
static char sp_buf[ANN_MAX + 1];
static uint32_t sp_n;
/* the chord names (en_chord_name's, after the root) in words: "m" and "M7" differ only in capitals, which
 * the words file ignores */
static const char *const CHORD_Q[][2] = {
    {"", "major"}, {"m", "minor"}, {"7", "7"}, {"M7", "major 7"}, {"m7", "minor 7"}, {"6", "6"},
    {"m6", "minor 6"}, {"add9", "add 9"}, {"madd9", "minor add 9"}, {"aug", "augmented"}, {"dim", "diminished"},
    {"dim7", "diminished 7"}, {"m7b5", "half diminished"}, {"mM7", "minor major 7"}, {"sus2", "suspended 2"},
    {"sus4", "suspended 4"}, {"7sus4", "7 suspended 4"}, {"5", "5"},
};
#define NCHORD_Q (sizeof CHORD_Q / sizeof CHORD_Q[0])

static void sp_cat(const char *s)
{
    while (*s && sp_n < ANN_MAX)
        sp_buf[sp_n++] = *s++;
    sp_buf[sp_n] = 0;
}
static void sp_int(uint32_t v)
{
    char t[12];
    itoa_u(v, t);
    sp_cat(t);
}
static int sp_same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

/* a value as it is said: Drift in minutes and seconds (the screen's "1:05", "45s"), the rest as shown */
static void sp_value(int k)
{
    char t[16];
    knob_text(k, t);
    if (k == P_DRIFT) {
        uint32_t m = 0, s = 0, i;
        for (i = 0; t[i] >= '0' && t[i] <= '9'; i++)
            s = s * 10u + (uint32_t)(t[i] - '0');
        if (t[i] == ':') {
            m = s;
            s = 0;
            for (i++; t[i] >= '0' && t[i] <= '9'; i++)
                s = s * 10u + (uint32_t)(t[i] - '0');
        }
        if (m) {
            sp_int(m);
            sp_cat(m == 1u ? " minute" : " minutes");
            if (!s)
                return;
            sp_cat(" ");
        }
        sp_int(s);
        sp_cat(s == 1u ? " second" : " seconds");
        return;
    }
    sp_cat(t);
}
static void sp_knob(int view, int i)           /* "Swell 60": the name the page gives it, then its value */
{
    sp_cat(view_label(view, i));
    sp_cat(" ");
    sp_value(view_knob(view, i));
}

static void sp_chord_q(int root, const char *q)   /* "E minor 7" */
{
    uint32_t i;
    sp_cat(EN_NOTE_NAME[root % 12]);
    sp_cat(" ");
    for (i = 0; i < NCHORD_Q; i++)
        if (sp_same(q, CHORD_Q[i][0])) {
            sp_cat(CHORD_Q[i][1]);
            return;
        }
    sp_cat(q);
}
static void sp_chord(void)                     /* the chord in the middle of the universe */
{
    char nm[16];
    const char *q = chord_now(nm), *r = EN_NOTE_NAME[en_chord_root % 12u];
    while (*r && *q == *r)
        q++, r++;
    sp_chord_q(en_chord_root % 12u, q);
}

/* the page: its name and its knobs; all: the header too (the piece, its key, the tempo, growing or resting) */
static void sp_page(int all)
{
    int i;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(view_name(ui.view));
    sp_cat(" page");
    for (i = 0; i < 4; i++) {
        sp_cat(i ? ", " : ": ");
        sp_knob(ui.view, i);
    }
    if (!all)
        return;
    sp_cat(". Patch ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    if (en_ext) {
        sp_cat(", tempo EXT");
    } else if (ui.view != V_UNIVERSE) {          /* (the Universe's first knob says it) */
        sp_cat(", tempo ");
        sp_int((uint32_t)proj.par[P_TEMPO]);
    }
    sp_cat(sp_tp.playing ? ", running" : ", stopped");
    if (ui.dirty)
        sp_cat(", not saved yet");
    if (ui.view == V_SETUP) {
        sp_cat(". CPU ");
        sp_int(plat_cpu_pct());
        sp_cat("%");
    }
    if (batt_words(batt())) {
        sp_cat(". ");
        sp_cat(batt_words(batt()));
    }
}

/* the universe: the chord and how far to the next, the scale from the root up ("F and F sharp": one letter's
 * two notes joined, so they are heard as two), the pulse sitting out */
static void sp_universe(void)
{
    uint32_t ap = pool_abs();
    int i, last = -1;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("Chord ");
    sp_chord();
    if (en_frozen) {
        sp_cat(", held");
    } else {
        sp_cat(", next chord ");
        sp_int((uint32_t)(fm_clampf(en_drift, 0.0f, 1.0f) * 100.0f + 0.5f));
        sp_cat("% of the way");
    }
    sp_cat(". Scale");
    for (i = 0; i < 12; i++) {
        int pc = (proj.par[P_ROOT] + i) % 12;
        if (ap >> pc & 1u) {
            sp_cat(last < 0 ? " " : EN_NOTE_NAME[last][0] == EN_NOTE_NAME[pc][0] ? " and " : ", ");
            sp_cat(EN_NOTE_NAME[pc]);
            last = pc;
        }
    }
    if (en_pulse_rest && proj.par[P_PULSE])
        sp_cat(". Drums skipping");
}

/* a help card: its button, then its lines ("ENV button. THE PAD. LEVEL, SWELL, BRIGHT, COLOUR") */
static void sp_line(const char *s)
{
    char p = sp_n ? sp_buf[sp_n - 1] : 0;
    if (*s == ' ')                             /* it goes on from the line before */
        s++;
    else if (p != ',' && p != ':')
        sp_cat(".");
    sp_cat(" ");
    sp_cat(s);
}
static void sp_help(void)
{
    const char *l[HELP_LINES];
    int n = help_lines(ui.help - 1, l), k;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(BTN_LABEL[ui.help - 1]);
    sp_cat(" button");
    for (k = 0; k < n; k++)
        sp_line(l[k]);
}

static void sp_piece_text(void)                /* "PATCH PATCH2, C# Ionian, tempo 60" */
{
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("PATCH ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    sp_cat(", tempo ");
    sp_int((uint32_t)proj.par[P_TEMPO]);
}
static void sp_piece(void)
{
    if (!ann_on())
        return;
    sp_piece_text();
    ann_say(sp_buf, 0, ANN_NOW);
    sp_said = 1;
}

static uint32_t sp_chord_sig(void)
{
    char nm[16];
    const char *s = chord_now(nm);
    uint32_t h = 2166136261u;
    while (*s)
        h = hash(h, (uint8_t)*s++);
    return h;
}
static void sp_snap(void)
{
    int i;
    for (i = 0; i < 4; i++)
        sp.val[i] = (int16_t)knob_get(view_knob(ui.view, i));
    sp.view = ui.view;
    sp.help = ui.help;
    sp.ext = en_ext;
    sp.chord = sp_chord_sig();
}

static void speak(void)
{
    uint32_t now = plat_ms(), c;
    int where = ann_where(), i, changed = -1;
    if (!ann_on()) {
        sp.started = 0;
        sp_said = 0;
        return;
    }
    if (!sp.started || where) {                       /* everything on the screen, in two */
        sp.started = 1;
        sp_snap();
        if (ui.help) {
            sp_help();
            ann_say(sp_buf, 0, ANN_NOW);
            sp_page(1);
        } else {
            sp_page(1);
            ann_say(sp_buf, 0, ANN_NOW);
            sp_universe();
        }
        ann_say(sp_buf, 0, 0);
        sp_said = 0;
        return;
    }
    if (sp_said) {                                    /* a button said what it did (and what it changed) */
        sp_said = 0;
        sp_snap();
        return;
    }
    if (en_playing != sp_tp.playing && now - sp_tp.play_t > 150u) {   /* MIDI start / stop */
        sp_tp.playing = en_playing;
        ann_say(en_playing ? "RUNNING" : "STOPPED", 0, 0);
    }
    if (en_ext != sp.ext) {                           /* a MIDI clock arrived, or stopped */
        sp.ext = en_ext;
        sp_n = 0;
        sp_cat("Tempo ");
        if (en_ext) {
            if (en_ext_bpm) {
                sp_int(en_ext_bpm);
                sp_cat(" external");
            } else {
                sp_cat("EXT");
            }
        } else
            sp_int((uint32_t)proj.par[P_TEMPO]);
        ann_say(sp_buf, 0, 0);
    }
    if (ui.help != sp.help) {                         /* a help card: at once */
        sp.help = ui.help;
        if (ui.help) {
            sp_help();
            ann_say(sp_buf, 0, ANN_NOW);
            return;
        }
    }
    if (ui.view != sp.view) {                         /* a new page: said when it settles */
        sp_snap();
        sp_page(0);
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    for (i = 0; i < 4; i++) {                         /* a knob turning */
        int v = knob_get(view_knob(ui.view, i));
        if (v != sp.val[i]) {
            sp.val[i] = (int16_t)v;
            if (changed < 0)
                changed = i;
        }
    }
    if (changed >= 0) {
        sp_n = 0;
        sp_knob(ui.view, changed);
        ann_later(sp_buf, ANN_NOW, 120u, now);
    }
    c = sp_chord_sig();
    if (c != sp.chord) {                              /* the chord moved: queued, after what is being said */
        sp.chord = c;
        sp_n = 0;
        sp_cat("Chord ");
        sp_chord();
        ann_say(sp_buf, 0, 0);
    }
}

#ifdef PLAT_HOST
/* every page, knob value, help card, chord and message as a screen reader gets them (the "speakdump"
 * command): KIND <tab> the text sent (fm1-reader/tools/audit.mjs puts it in words with web/words/ and checks it) */
static void sp_print(const char *kind, const char *t) { printf("%s\t%s\n", kind, t); }
static void speak_dump(void)
{
    static const char *const MSG[][2] = {{"UPDATE MODE IN", "3.."}, {"UPDATE MODE", "CANCELLED"},
                                         {"NEXT CHORD", "ON THE BAR"}, {"NEXT CHORD", 0}, {"STOPPED", 0},
                                         {"RUNNING", 0}, {"HOLD", "ON"}, {"HOLD", "OFF"}, {"SAVED", 0}, {"CLEARED", "PATCH1"},
                                         {"UNDO", "3 CHANGES"}, {"REDO", "1 CHANGE"}};
    static const char *const WARN[][2] = {{"THE KEY STAYS", "(SONG)"}, {"3 NOTES", "AT LEAST"},
                                          {"SAVE FAILED", 0}, {"CLEAR PATCH?", "EDIT: YES"}, {"NOT CLEARED", 0},
                                          {"NOTHING TO", "UNDO"}, {"NOTHING TO", "REDO"}};
    project_t keep = proj;
    uint8_t keep_view = ui.view, keep_help = ui.help, keep_dirty = ui.dirty, keep_play = sp_tp.playing;
    uint8_t keep_ext = en_ext, keep_frozen = en_frozen, keep_rest = en_pulse_rest;
    int v, i, x, lo, hi;
    char t[48];
    for (v = 0; v < NVIEWS; v++) {
        ui.view = (uint8_t)v;
        sp_page(0);
        sp_print("SCREEN", sp_buf);
        for (i = 0; i < 4; i++) {
            int k = view_knob(v, i);
            knob_range(k, &lo, &hi);
            for (x = lo; x <= hi; x++) {
                if (k < P_NPARAMS)
                    proj.par[k] = (int16_t)x;
                else if (k == K_LEDS || k == K_CPU)
                    proj.leds = (uint8_t)x;
                else if (k == K_SPK)
                    proj.par[P_AOUT] = (int16_t)!x;
                else if (kres(k) < P_NPARAMS)
                    proj.par[kres(k)] = (int16_t)x;
                else
                    break;                       /* a track or a voice: said as it is, not stepped through the list */
                sp_n = 0;
                sp_knob(v, i);
                sp_print("KNOB", sp_buf);
            }
            proj = keep;
        }
    }
    for (x = 0; x < 8; x++) {                         /* WHERE: growing, resting, unsaved, a clock, frozen, custom */
        ui.view = (uint8_t)(x * 3 % NVIEWS);
        sp_tp.playing = (uint8_t)(x & 1);
        ui.dirty = (uint8_t)(x >> 1 & 1);
        en_ext = (uint8_t)(x == 3);
        en_frozen = (uint8_t)(x == 5);
        en_pulse_rest = (uint8_t)(x == 2);
        proj.pool = x == 6 ? 0xFFFu : x == 7 ? 0x91u : keep.pool;
        proj.par[P_ROOT] = (int16_t)(x * 5 % 12);
        sp_page(1);
        sp_print("WHERE", sp_buf);
        sp_universe();
        sp_print("WHERE", sp_buf);
    }
    proj = keep;
    ui.dirty = keep_dirty;
    sp_tp.playing = keep_play;
    en_ext = keep_ext;
    en_frozen = keep_frozen;
    en_pulse_rest = keep_rest;
    ui.view = keep_view;
    for (i = 0; i < NB; i++) {
        const char *l[HELP_LINES];
        if (!help_lines(i, l))
            continue;
        ui.help = (uint8_t)(i + 1);
        sp_help();
        sp_print("HELP", sp_buf);
    }
    ui.help = keep_help;
    for (x = 0; x < 12; x++)
        for (i = 0; i < (int)NCHORD_Q; i++) {
            sp_n = 0;
            sp_cat("Chord ");
            sp_chord_q(x, CHORD_Q[i][0]);
            sp_print("CHORD", sp_buf);
        }
    for (i = 0; i < (int)(sizeof MSG / sizeof MSG[0]); i++) {
        msg_text(MSG[i][0], MSG[i][1], t);
        sp_print("MSG", t);
    }
    for (i = 0; i < (int)(sizeof WARN / sizeof WARN[0]); i++) {
        msg_text(WARN[i][0], WARN[i][1], t);
        sp_print("WARN", t);
    }
    for (x = 0; x < 12; x++) {
        msg_text("ADDED", EN_NOTE_NAME[x], t);
        sp_print("MSG", t);
        msg_text("REMOVED", EN_NOTE_NAME[x], t);
        sp_print("MSG", t);
    }
    for (x = 0; x < EN_NMODES; x++) {
        msg_text("MODE", EN_MODE_NAME[x], t);
        sp_print("MSG", t);
    }
    for (x = -2; x <= 2; x++) {
        char o[8];
        en_param_text(P_BOCT, x, o);
        msg_text("LEAD OCTAVE", o, t);
        sp_print("MSG", t);
    }
    for (x = 30; x <= 120; x += 45) {
        char o[8];
        itoa_u((uint32_t)x, o);
        msg_text("TEMPO", o, t);
        sp_print("MSG", t);
    }
    for (x = 0; x < NPIECES; x++) {
        project_piece(x);
        sp_piece_text();
        sp_print("MSG", sp_buf);
        msg_text("RESET", piece_name(x), t);
        sp_print("MSG", t);
    }
    proj = keep;
    sp_print("MSG", "Tempo EXT");
    sp_print("MSG", "Tempo 72");
    for (x = 0; x <= 4; x++)                          /* the battery, at the end of WHERE's first part */
        sp_print("WHERE", batt_words(x));
}
#endif

/* Autoplay (a setting: off by default; on, the FM-1 grows as soon as it is switched on) is for the power-up only: the screen starting again
 * after a restore keeps what it had (app_init says a power-up is coming) */
static uint8_t power_up = 1;
void ui_init(void)
{
    const int go = en_playing || !power_up || proj.par[P_AUTOPLAY];
    const int boot = power_up;
    power_up = 0;
    memset(&ui, 0, sizeof ui);
    ui.touched = -1;
#ifndef PLAT_HOST
    if (boot)                                    /* the start-up screen stays a second longer: ui_frame draws nothing until then */
        ui.hold_until = plat_ms() + 1000u;
    else
#endif
    lcd_fill(0, 0, 240, 240, K_BG);
    (void)boot;
    if (go && !en_playing)
        en_play(1);                              /* it grows from the start */
    sp_tp.playing = (uint8_t)go;
    sp_tp.play_t = plat_ms();
}

/* Audio out: USB only counts while a computer has the FM-1 set up (a charger or no cable: the speaker plays, so a saved
 * USB only can never leave the FM-1 silent). The order matters for the render (it runs between the two stores). */
static void usb_sound(void)
{
    const int on = proj.par[P_AOUT] && plat_usb_session() != 0u;
    if (on == (app_spk_mute != 0))
        return;
    if (on) {
        plat_usb_audio_full(1);
        app_spk_mute = 1;
    } else {
        app_spk_mute = 0;
        plat_usb_audio_full(0);
    }
}

/* USB audio: the stems or the stereo master on the USB audio input (P_USBAUDIO). A change makes the device drop off the
 * USB bus and come back with the other descriptors, so a computer sees a changed device (the MIDI is gone a moment) */
static void usb_stems(void)
{
    static int8_t cur = -1;
    const int want = proj.par[P_USBAUDIO] != 0;
    if (want == cur)
        return;
    if (cur >= 0)
        say(want ? "USB: STEMS" : "USB: STEREO", want ? "11 CHANNELS" : 0);
    cur = (int8_t)want;
    en_stems(want);
    plat_usb_stems(want);
}

void ui_frame(void)
{
    if (ui.hold_until) {                         /* the start-up screen's extra second: USB and the editor carry on, the panel and screen wait */
        if ((int32_t)(plat_ms() - ui.hold_until) < 0) {
            usb_sound();
            usb_stems();
            remote_tick();
            return;
        }
        ui.hold_until = 0;
        lcd_fill(0, 0, 240, 240, K_BG);
    }
    input();
    if (scope_for(ui.view) != ui.scope_src)
        en_scope(ui.scope_src = (uint8_t)scope_for(ui.view));
    usb_sound();
    usb_stems();
    remote_tick();                               /* what the panel changed, to the computer */
    autosave();
    draw_header();
    draw_main();
    draw_knobs();
    leds();
    speak();
    ann_tick(plat_ms());
    ui.frame++;
    if (!(ui.frame % 3u))
        mdl_step();                              /* (the next frame draws the main band: all three move together) */
}

void ui_input_only(void) { input(); }
