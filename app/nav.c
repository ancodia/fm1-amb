/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* KHR-1's pages: which page is up (nav.view), the menu round it (a page's layer and depth, its siblings, the depth above and below, what a layer's
 * button and SEL open) and what a page holds (its name, four knobs, their labels and hints). Part of the unity build, included by ui.c after the ui
 * state and settings.c. The panel moves between pages through set_view, layer_button and layer_page; the screen, the reader and the checks
 * only read it (view_*, menu_*). Nothing here draws or reads a button. */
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


static struct {
    uint8_t view;                      /* the page up */
    uint8_t mem[NLAYERS][3];           /* each layer's last page at each depth (the view + 1, 0: none yet) */
} nav;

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
        const int m = proj.par[P_TRK(sctx.track, DP_MACH)];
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
    if (nav.mem[layer][depth] && view_layer(nav.mem[layer][depth] - 1) == layer && view_depth(nav.mem[layer][depth] - 1) == depth)
        return nav.mem[layer][depth] - 1;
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

static void set_view(int v)
{
    nav.view = (uint8_t)v;
    ui.touched = -1;
    if (view_depth(v) <= 2)
        nav.mem[view_layer(v)][view_depth(v)] = (uint8_t)(v + 1);   /* (so that the way back lands here) */
}

/* a layer's button: its Play page, from anywhere; pressed again on the layer, one depth down (Play, Shape, Deep, then Play again) */
static void layer_button(int l)
{
    const int cur = view_layer(nav.view), d = view_depth(nav.view);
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
                    at = w == nav.view ? n : at;
                    seq[n++] = w;
                }
        }
    set_view(seq[(at + dir + n) % n]);
}
