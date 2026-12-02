/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* The instrument (amb.h). One compilation unit, -O2. */
#include "amb.h"
#include "fastmath.h"

#if defined EN_HOST || defined PLAT_HOST
#define EN_POOL
#else
#define EN_POOL __attribute__((section(".pool")))
#endif
#define BARRIER() __asm__ volatile("" ::: "memory")

const char *const EN_NOTE_NAME[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char *const EN_MODE_NAME[EN_NMODES] = {"Ionian", "Dorian", "Phrygian", "Lydian", "Mixolyd.", "Aeolian",
                                             "Pent maj", "Pent min"};
#define B(a, b, c, d, e, f, g) (1u << (a) | 1u << (b) | 1u << (c) | 1u << (d) | 1u << (e) | 1u << (f) | 1u << (g))
const uint16_t EN_MODE_POOL[EN_NMODES] = {
    B(0, 2, 4, 5, 7, 9, 11), B(0, 2, 3, 5, 7, 9, 10), B(0, 1, 3, 5, 7, 8, 10), B(0, 2, 4, 6, 7, 9, 11),
    B(0, 2, 4, 5, 7, 9, 10), B(0, 2, 3, 5, 7, 8, 10), B(0, 2, 4, 7, 9, 9, 9),  B(0, 3, 5, 7, 10, 10, 10)};
#undef B
const uint8_t EN_LOOP_LEN[EN_NLOOP] = {13, 17, 23, 29};
volatile uint8_t en_drum_len[EN_NDRUM] = {16, 12, 7, 16, 16, 16};

/* a drum track's settings, in DP_ order */
#define TRK(n, mach, pitch, follow, decay, sweep, sweept, colour, shape, tone, level, pan, rev, echo, chokes, note, hlo, hhi, alo, ahi, steps, ghits, gturn) \
    {"T" #n " machine", 0, 6, mach}, {"T" #n " pitch", 0, 127, pitch}, {"T" #n " follow", 0, 1, follow}, {"T" #n " decay", -1, 4000, decay}, \
    {"T" #n " sweep", 10, 80, sweep}, {"T" #n " sweep t", 1, 200, sweept}, {"T" #n " colour", 0, 100, colour}, {"T" #n " shape", 0, 100, shape}, \
    {"T" #n " tone", -1, 100, tone}, {"T" #n " level", 0, 200, level}, {"T" #n " pan", -100, 100, pan}, {"T" #n " reverb", 0, 100, rev}, \
    {"T" #n " echo", 0, 100, echo}, {"T" #n " chokes", 0, 6, chokes}, {"T" #n " note", 0, 127, note}, {"T" #n " hits lo", 0, 255, hlo}, \
    {"T" #n " hits hi", 0, 255, hhi}, {"T" #n " acc lo", 0, 255, alo}, {"T" #n " acc hi", 0, 255, ahi}, {"T" #n " steps", 1, 16, steps}, \
    {"T" #n " gen hits", 0, 16, ghits}, {"T" #n " gen turn", 0, 15, gturn}
static const en_param_t PARAMS[P_NPARAMS] = {
    {"Pad", 0, 100, 60},      {"Lead", 0, 100, 65},    {"Bass", 0, 100, 45},     {"Drums", 0, 100, 40},
    {"Density", 0, 100, 40},  {"Evolve", 0, 100, 35},   {"Drift", 0, 100, 25},    {"Hits", 0, 100, 35},
    {"Echo", 0, 100, 45},     {"Echo time", 0, 5, 3},   {"Reverb", 0, 100, 65},   {"Size", 0, 100, 80},
    {"Bright", 0, 100, 40},   {"Swell", 0, 100, 60},    {"Lead tone", 0, 100, 50}, {"Motion", 0, 100, 50},
    {"Tune", -50, 50, 0},     {"MIDI out", 0, 1, 1},    {"Tempo", 30, 200, 72},   {"Root", 0, 11, 2},
    {"Mode", 0, EN_NMODES - 1, 1}, {"Lead oct", -2, 2, 0}, {"Pad tone", 0, 1, 0},
    {"Bass oct", -1, 2, 0},   {"Glide", 0, 100, 20},    {"Fifth", 0, 100, 35},
    {"Swing", 0, 100, 0},     {"Hats", 0, 100, 50},
    /* remote-only: the sound's own settings, each default the constant it replaced */
    {"Kick drop", 10, 60, 22}, {"Kick glide", 2, 100, 12}, {"Kick decay", 50, 2000, 450},
    {"Hat decay", 10, 400, 60}, {"Hat choke", 5, 100, 20},
    {"Bass sine", 0, 100, 75}, {"Bass sub", 0, 100, 30}, {"Bass 2nd", 0, 60, 30}, {"Bass atk", 10, 8000, 2500},
    {"Bass rel", 50, 10000, 4000}, {"Bass verb", 0, 50, 8},
    {"Echo fb", -1, 95, -1},  {"Plate dec", -1, 995, -1}, {"Plate damp", 0, 95, 45}, {"Plate bw", 10, 100, 60},
    {"Plate mod", 0, 100, 100},
    {"Plex fb", 0, 90, 55},   {"Plex tone", 5, 100, 35}, {"Tape tone", 10, 100, 55}, {"Tape low", 0, 30, 3},
    {"Wow", 0, 20, 3},
    {"Echo>plate", 0, 100, 35}, {"Echo ret", 0, 150, 75}, {"Plex ret", 0, 150, 30}, {"Plate ret", 0, 200, 130},
    {"Drive", 10, 150, 36},
    {"Lead idx", 0, 100, 15}, {"Lead idx+", 10, 120, 65}, {"Lead fade", 10, 2000, 350}, {"Lead fade+", 0, 6000, 2600},
    {"Lead ring", 10, 100, 42}, {"Lead tilt", -100, 200, 60}, {"Strike", 1, 100, 4}, {"Strike+", 0, 100, 56},
    {"Lead 8ve", 0, 60, 8}, {"Jitter", 0, 1000, 260},
    {"Lane1 pan", -100, 100, -60}, {"Lane2 pan", -100, 100, 35}, {"Lane3 pan", -100, 100, 70}, {"Lane4 pan", -100, 100, -25},
    {"Lane1 reg", 36, 96, 72}, {"Lane2 reg", 36, 96, 67}, {"Lane3 reg", 36, 96, 79}, {"Lane4 reg", 36, 96, 62},
    {"Lane1 idx", 20, 300, 100}, {"Lane2 idx", 20, 300, 55}, {"Lane3 idx", 20, 300, 150}, {"Lane4 idx", 20, 300, 80},
    {"Lane1 dec", 20, 300, 100}, {"Lane2 dec", 20, 300, 135}, {"Lane3 dec", 20, 300, 75}, {"Lane4 dec", 20, 300, 160},
    {"Lane1 rat", -2, 2, 0}, {"Lane2 rat", -2, 2, 0}, {"Lane3 rat", -2, 2, 1}, {"Lane4 rat", -2, 2, -1},
    {"Ratio 1", 50, 800, 100}, {"Ratio 2", 50, 800, 200}, {"Ratio 3", 50, 800, 300}, {"Ratio 4", 50, 800, 350}, {"Ratio 5", 50, 800, 477},
    {"Pad rise", 10, 60, 40}, {"Pad hang", 40, 85, 55}, {"Pad fall", 60, 100, 90}, {"Pad breath", 10, 120, 40},
    {"Formant Q1", 10, 100, 45}, {"Formant Q2", 10, 100, 30}, {"Formant 2", 0, 100, 50}, {"Pad body", 0, 100, 45},
    {"Wave tri", 0, 200, 140}, {"Wave saw", 0, 200, 45}, {"Wave sine", 0, 200, 60},
    {"FM keys idx", 0, 40, 4}, {"FM keys br", 0, 40, 10}, {"FM keys sw", 0, 40, 10}, {"FM keys 2nd", 0, 60, 12},
    {"Pad cut", 200, 4000, 700}, {"Pad spread", 0, 100, 100}, {"Pad low", 36, 60, 48}, {"Pad high", 65, 90, 77},
    {"Kick lvl", 0, 200, 100}, {"Closed lvl", 0, 200, 20}, {"Open lvl", 0, 200, 14}, {"Hat metal", 0, 100, 50},
    {"Hat noise", 0, 100, 60},
    {"Bass skip", 0, 100, 30}, {"Lead skip", 0, 100, 15}, {"Period", 5, 120, 35},
    {"Move I", 0, 100, 40}, {"Move II", 0, 100, 20}, {"Move III", 0, 100, 10}, {"Move IV", 0, 100, 30},
    {"Move V", 0, 100, 30}, {"Move VI", 0, 100, 30}, {"Move VII", 0, 100, 4},
    {"Ctl chan", 1, 16, 16}, {"CC out", 0, 1, 1},
    {"Mute pad", 0, 1, 0}, {"Mute lead", 0, 1, 0}, {"Mute bass", 0, 1, 0}, {"Mute drums", 0, 1, 0},
    {"Drum mode", 0, 1, 0},
    /*  machine pitch follow decay sweep sweept colour shape tone level pan rev echo chokes note  hlo hhi alo ahi steps ghits gturn
     *  T1 the thump, T2 the closed hat (it chokes T3), T3 the open hat: what the Pulse layer always played; T4..T6 are off */
    TRK(1, 1, 36, 1, 450, 22, 12, 0, 0, -1, 100, 0, 10, 0, 0, 36, 0x11, 0x11, 1, 0, 16, 5, 0),
    TRK(2, 3, 60, 0, 60, 10, 12, 50, 60, -1, 20, 40, 20, 8, 3, 42, 0x44, 0x44, 0, 0, 12, 7, 2),
    TRK(3, 3, 60, 0, -1, 10, 12, 50, 60, -1, 14, -30, 20, 8, 0, 46, 0, 0, 0, 0, 7, 3, 3),
    TRK(4, 0, 52, 0, 180, 15, 30, 60, 40, 50, 60, 0, 15, 5, 0, 38, 0x10, 0x10, 0, 0, 16, 0, 0),
    TRK(5, 0, 64, 0, 250, 10, 12, 40, 40, 50, 50, 20, 20, 10, 0, 39, 0, 0, 0, 0, 16, 0, 0),
    TRK(6, 0, 72, 0, 120, 10, 12, 50, 50, 50, 50, -20, 20, 10, 0, 37, 0, 0, 0, 0, 16, 0, 0),
    {"Audio out", 0, 1, 0},
    {"Drum mutate", 0, 100, 35}, {"Drum seed", 0, 9999, 0},
    {"Fade in", 0, 32, 8},
    {"T1 mute", 0, 1, 0}, {"T2 mute", 0, 1, 0}, {"T3 mute", 0, 1, 0}, {"T4 mute", 0, 1, 0}, {"T5 mute", 0, 1, 0}, {"T6 mute", 0, 1, 0},
    {"USB audio", 0, 1, 0},
    {"Clock in", 0, 1, 1}, {"Pad in", 0, 2, 1}, {"Lead in", 0, 2, 1}, {"Bass in", 0, 2, 1}, {"Drums in", 0, 1, 1},
    {"Stutter", 0, 1, 0}, {"Stutter depth", 0, 100, 100}, {"Stutter rate", 0, 3, 0}, {"Stutter build", 0, 16, 6}, {"Stutter step", 0, 40, 12},
    {"Drum wait", -1, 32, -1}, {"Drum stagger", -1, 8, -1},
    {"Stutter pad", 0, 1, 0}, {"Stutter lead", 0, 1, 0}, {"Stutter bass", 0, 1, 0}, {"Stutter drums", 0, 63, 63},
    {"Vowel from", 0, 5, 0}, {"Vowel to", 0, 5, 3}, {"Vibrato", 0, 40, 0}, {"Vib rate", -1, 100, -1},
    {"Bass wave", 0, 3, 0}, {"Bass cut", 0, 100, 100}, {"Bass res", 0, 100, 0}, {"Bass filt env", 0, 100, 0}, {"Bass drive", 0, 100, 0},
    {"Lead op3 rat", 0, 100, 50}, {"Lead op3 lvl", 0, 100, 0}, {"Lead noise", 0, 100, 0},
    {"T1 filter", -100, 100, 0}, {"T1 crush", 0, 100, 0}, {"T2 filter", -100, 100, 0}, {"T2 crush", 0, 100, 0}, {"T3 filter", -100, 100, 0}, {"T3 crush", 0, 100, 0},
    {"T4 filter", -100, 100, 0}, {"T4 crush", 0, 100, 0}, {"T5 filter", -100, 100, 0}, {"T5 crush", 0, 100, 0}, {"T6 filter", -100, 100, 0}, {"T6 crush", 0, 100, 0},
    {"Lock follow", 0, 1, 0}, {"Variety", 0, 100, 0}, {"Autoplay", 0, 1, 0},
    {"Bass mode", 0, 3, 0}, {"Bass rate", 0, 3, 1}, {"Bass shape", 0, 3, 0}, {"Bass range", 1, 3, 1}, {"Bass density", 0, 100, 50},
    {"Bass gate", 5, 100, 60}, {"Bass gate var", 0, 100, 0}, {"Bass timing", 0, 40, 0}, {"Bass vel var", 0, 100, 0}, {"Bass walk", 0, 100, 0}, {"Visual", 0, 2, 0},
    {"Bass steps", 1, 16, 16}, {"Bass rotate", 0, 15, 0}, {"Bass accent", 0, 100, 8}, {"Bass leap", 0, 100, 50},
    {"Osc2 level", 0, 100, 0}, {"Osc2 shape", 0, 300, 200}, {"Osc2 oct", -2, 2, 1}, {"Osc detune", 0, 100, 7},
    {"Osc1 warp", 0, 100, 50}, {"Osc2 warp", 0, 100, 50},
    {"Drum skip", 0, 100, 15},
    {"Dropout", 0, 100, 0}, {"Dropout length", 0, 4, 2}, {"Dropout random", 0, 100, 0}, {"Dropout layers", 0, 7, 7}, {"Dropout drums", 0, 63, 63},
    {"Auto stutter", 0, 1, 0}, {"Auto every", 1, 16, 4}, {"Auto chance", 0, 100, 100}, {"Auto length", 0, 5, 2}, {"Auto random", 0, 100, 0},
    {"Deep pages", 0, 1, 1},
};
static const char *const MACHINE_NAME[DM_N] = {"Off", "Kick", "Snare", "Metal", "FM", "Tone", "Noise"};
const char *en_machine_name(int m) { return MACHINE_NAME[(unsigned)m < DM_N ? m : 0]; }
const en_param_t *en_param_info(int i) { return (i >= 0 && i < P_NPARAMS) ? &PARAMS[i] : &PARAMS[0]; }

/* the pieces: eight recipes for the whole universe (the FM-1's PRESETS, the web app's cards). Tune and
 * MIDI out are taken from here by neither: they belong to the player, not the piece */
/*                     Pad Bel Bas Pul  Den Evo Dri Hit  Ech ET Rev Siz  Bri Swe Ton Mot  Tun MI Tem Rt Md Oc  PT  BO Gli Fif  Swi Hat
 * (PT: the pad's colour, 0 Rhodes, 1 Voices; BO: the bass's octave) */
static const struct {
    const char *name;
    int8_t v[P_NRECIPE];
} PIECES[EN_NPIECES] = {
    {"PATCH1",       {60, 65, 45, 40, 40, 35, 25, 35, 45, 3, 65, 80, 40, 60, 50, 50, 0, 1, 72, 2, 1, 0, 0, 0, 20, 35, 0, 50}},
    {"PATCH2",       {35, 75, 0, 0, 35, 30, 40, 0, 30, 3, 70, 85, 20, 55, 5, 40, 0, 1, 60, 1, 0, -1, 0, 0, 30, 25, 0, 40}},
    {"PATCH3",       {85, 0, 25, 0, 30, 30, 50, 0, 20, 5, 80, 90, 67, 70, 30, 55, 0, 1, 56, 5, 5, 0, 1, -1, 45, 30, 0, 40}},
    {"PATCH4",        {50, 65, 35, 25, 55, 45, 20, 30, 50, 2, 60, 75, 60, 50, 60, 55, 0, 1, 84, 7, 3, 0, 0, 0, 15, 40, 15, 65}},
    {"PATCH5",       {45, 55, 55, 60, 45, 50, 15, 55, 55, 1, 55, 70, 35, 40, 75, 70, 0, 1, 96, 9, 5, 0, 0, 0, 10, 45, 30, 70}},
    {"PATCH6",        {40, 60, 30, 0, 30, 40, 40, 0, 85, 4, 55, 95, 30, 80, 0, 85, 0, 1, 64, 4, 6, 0, 0, 0, 40, 20, 0, 30}},
    {"PATCH7",        {35, 80, 30, 20, 60, 55, 25, 25, 45, 2, 65, 80, 55, 45, 90, 50, 0, 1, 76, 3, 7, 1, 0, 1, 10, 30, 10, 85}},
    {"PATCH8",        {55, 60, 40, 35, 45, 75, 10, 40, 50, 3, 65, 85, 60, 60, 55, 95, 0, 1, 70, 10, 4, 0, 1, 0, 25, 55, 10, 50}},
};

/* each piece's drum kit: the editor's starting kits (kits.h, made from web/editor/kit.js by tools/gen_kits.mjs) */
#include "kits.h"
static const uint8_t PIECE_KIT[EN_NPIECES] = {0, 5, 5, 1, 4, 2, 2, 3};   /* soft pulse, minimal, minimal, deep and dry, dusty clap, glass, glass, mallets */

const char *en_piece_name(int i) { return PIECES[(unsigned)i < EN_NPIECES ? i : 0].name; }
int en_piece_value(int i, int p)
{
    i = (unsigned)i < EN_NPIECES ? i : 0;
    if (p < 0 || p >= P_NPARAMS)
        return 0;
    if (p < P_NRECIPE)
        return PIECES[i].v[p];
    if (p >= P_DTRK && p <= P_DEND)
        return KITS[PIECE_KIT[i]][(p - P_DTRK) / DP_N][(p - P_DTRK) % DP_N];
    return PARAMS[p].def;
}
void en_piece(int i, int16_t *par, uint16_t *pool)
{
    int p;
    i = (unsigned)i < EN_NPIECES ? i : 0;
    for (p = 0; p < P_NPARAMS; p++)
        par[p] = (int16_t)en_piece_value(i, p);
    *pool = EN_MODE_POOL[PIECES[i].v[P_MODE]];
}

static const char *const ETIME_NAME[6] = {"1/4.", "1/2", "1/2.", "1 bar", "2 bars", "4 bars"};
static const float ETIME_BEATS[6] = {1.5f, 2.0f, 3.0f, 4.0f, 8.0f, 16.0f};

static char *itoa_s(int v, char *b)
{
    char t[8];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 6);
    if (neg)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

static float drift_secs(int v) { return 20.0f * fm_exp2f((float)v * 0.039069f); }   /* 20 s .. 5 min */

/* a time or a frequency in a few characters: "450ms", "1.2s"; "700Hz", "1.2kHz" */
static char *fmt_unit(char *b, int v, int hz)
{
    if (v >= 1000) {
        b = itoa_s(v / 1000, b);
        *b++ = '.';
        *b++ = (char)('0' + v % 1000 / 100);
        if (hz)
            *b++ = 'k';
    } else {
        b = itoa_s(v, b);
    }
    *b++ = hz ? 'H' : v >= 1000 ? 's' : 'm';
    *b++ = hz ? 'z' : v >= 1000 ? 0 : 's';
    if (hz || v < 1000)
        *b = 0;
    else
        b--;
    return b;
}

static const char *const VOWEL_NAME[6] = {"oo", "oh", "ah", "eh", "ee", "ih"};
void en_param_text(int i, int v, char *b)
{
    static const char *const ONOFF[2] = {"Off", "On"};
    const char *s = 0;
    if (i == P_ETIME)
        s = ETIME_NAME[(unsigned)v < 6u ? v : 0];
    else if (i == P_MIDI || i == P_CLKIN || i == P_STUTTER || i == P_ASTUT || i == P_DEEP)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_DRLEN)
        s = v == 4 ? "8 bars" : v == 3 ? "4 bars" : v == 2 ? "2 bars" : v == 1 ? "1 bar" : "1/2 bar";
    else if (i == P_ALEN)
        s = v == 5 ? "2 bars" : v == 4 ? "1 bar" : v == 3 ? "1/2" : v == 2 ? "1/4" : v == 1 ? "1/8" : "1/16";
    else if (i == P_STRATE)
        s = v == 3 ? "1/4" : v == 2 ? "1/3" : v == 1 ? "1/2" : "Auto";
    else if (i == P_PADIN || i == P_BELLIN || i == P_BASSIN)
        s = v == 2 ? "Follow" : v ? "Play" : "Off";
    else if (i == P_DRUMIN)
        s = v ? "Play" : "Off";
    else if ((i == P_DWAIT || i == P_DSTAG) && v < 0)
        s = "Auto";
    else if (i == P_PVOWA || i == P_PVOWB)
        s = VOWEL_NAME[(unsigned)v < 6u ? v : 0];
    else if (i == P_PVIBR && v < 0)
        s = "Auto";
    else if (i == P_AUTOPLAY)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_BACKDROP)
        s = v == 2 ? "Off" : v == 1 ? "Still" : "Moving";
    else if (i == P_LKFOLLOW)
        s = v ? "Hits" : "Steps";
    else if (i == P_BMODE)
        s = v == 3 ? "Pulse" : v == 2 ? "Pattern" : v == 1 ? "Arp" : "Drone";
    else if (i == P_BRATE)
        s = v == 3 ? "1/16" : v == 2 ? "1/8T" : v == 1 ? "1/8" : "1/4";
    else if (i == P_BSHAPE)
        s = v == 3 ? "Random" : v == 2 ? "Up-down" : v == 1 ? "Down" : "Up";
    else if (i == P_BWAVE)
        s = v == 3 ? "Square" : v == 2 ? "Saw" : v == 1 ? "Triangle" : "Sine";
    else if (i >= P_DFX && i <= P_DFX_END && !((i - P_DFX) & 1) && v == 0)
        s = "Off";
    else if (i == P_STPAD || i == P_STBELLS || i == P_STBASS)
        s = ONOFF[v ? 1 : 0];
    else if (i == P_STDRUMS && (v & 63) == 63)
        s = "All";
    else if (i == P_STDRUMS && !(v & 63))
        s = "None";
    else if (i == P_PADTONE)
        s = v ? "Formant" : "FM keys";
    else if (i == P_MODE)
        s = EN_MODE_NAME[(unsigned)v < EN_NMODES ? v : 0];
    else if (i == P_ROOT)
        s = EN_NOTE_NAME[(unsigned)v < 12u ? v : 0];
    else if (i == P_DMODE)
        s = v ? "Fixed" : "Generated";
    else if (i == P_ENTER && v == 0)
        s = "Off";
    else if (i == P_HITS && v == 0)
        s = "Fixed";                             /* the drawn patterns */
    else if (i >= P_DTRK && i <= P_DEND && (i - P_DTRK) % DP_N == DP_MACH)
        s = en_machine_name(v);
    if (s) {
        int k = 0;
        while (s[k] && k < 9) {
            b[k] = s[k];
            k++;
        }
        b[k] = 0;
        return;
    }
    if (i == P_PCUT) {
        fmt_unit(b, v, 1);
        return;
    }
    if (i == P_PVIBR) {                          /* tenths of Hz: "4.6Hz" */
        b = itoa_s(v / 10, b);
        b[0] = '.', b[1] = (char)('0' + v % 10), b[2] = 'H', b[3] = 'z', b[4] = 0;
        return;
    }
    if (i >= P_DFX && i <= P_DFX_END && !((i - P_DFX) & 1)) {      /* a track's tone: "LP 40" or "HP 40" */
        b[0] = v < 0 ? 'L' : 'H', b[1] = 'P', b[2] = ' ';
        itoa_s(v < 0 ? -v : v, b + 3);
        return;
    }
    if (i == P_STDRUMS) {                        /* "3 of 6" */
        int k, n = 0;
        for (k = 0; k < 6; k++)
            n += v >> k & 1;
        b[0] = (char)('0' + n), b[1] = ' ', b[2] = 'o', b[3] = 'f', b[4] = ' ', b[5] = '6', b[6] = 0;
        return;
    }
    if (i == P_ENTER || i == P_DWAIT || i == P_DSTAG) {   /* "8 bars" */
        b = itoa_s(v, b);
        b[0] = ' ', b[1] = 'b', b[2] = 'a', b[3] = 'r', b[4] = v == 1 ? 0 : 's', b[5] = 0;
        return;
    }
    if (i == P_BIDEC0 || i == P_BREL) {
        fmt_unit(b, v, 0);
        return;
    }
    if (i >= P_DTRK && i <= P_DEND) {            /* a drum track's own: its decay and tone (-1: Auto), its place */
        const int k = (i - P_DTRK) % DP_N;
        if ((k == DP_DECAY || k == DP_TONE) && v < 0) {
            b[0] = 'A', b[1] = 'u', b[2] = 't', b[3] = 'o', b[4] = 0;
            return;
        }
        if (k == DP_DECAY) {
            fmt_unit(b, v, 0);
            return;
        }
        if (k == DP_CHOKES) {                    /* the track it cuts short */
            if (!v) {
                const char *c = "None";
                while ((*b++ = *c++))
                    ;
            } else {
                b[0] = 'T', b[1] = 'r', b[2] = 'k', b[3] = ' ', b[4] = (char)('0' + v), b[5] = 0;
            }
            return;
        }
        if (k == DP_PAN) {
            if (!v) {
                const char *c = "Centre";
                while ((*b++ = *c++))
                    ;
                return;
            }
            *b++ = v < 0 ? 'L' : 'R';
            *b++ = ' ';
            itoa_s(v < 0 ? -v : v, b);
            return;
        }
    }
    if (i == P_DRIFT) {
        int sec = (int)(drift_secs(v) + 0.5f);
        if (sec < 60) {
            b = itoa_s(sec, b);
            *b++ = 's';
            *b = 0;
        } else {
            b = itoa_s(sec / 60, b);
            *b++ = ':';
            *b++ = (char)('0' + sec % 60 / 10);
            *b++ = (char)('0' + sec % 10);
            *b = 0;
        }
        return;
    }
    if (i == P_SWING) {                          /* as a swing percentage: 50% (straight) .. 75% */
        b = itoa_s(50 + v / 4, b);
        *b++ = '%';
        *b = 0;
        return;
    }
    if (i == P_BHTIME) {                         /* "12ms" */
        b = itoa_s(v, b);
        b[0] = 'm', b[1] = 's', b[2] = 0;
        return;
    }
    if ((i == P_TUNE || i == P_BOCT || i == P_BASSOCT) && v > 0)
        *b++ = '+';
    itoa_s(v, b);
}

/* ------------------------------------------------------- the pure parts --- */
uint32_t en_euclid(int k, int n, int rot)
{
    /* Bjorklund's algorithm (as Toussaint's "The Euclidean Algorithm Generates Traditional Musical
     * Rhythms"): k groups "x" and n - k groups ".", the remainders folded onto the heads until at most
     * one remains. Groups are bit strings, LSB first: (bits, length). */
    uint32_t gb[32], m = 0;
    uint8_t gl[32];
    int ng, heads, tails, i, pos = 0;
    if (n <= 0 || n > 32 || k <= 0)
        return 0;
    if (k > n)
        k = n;
    for (i = 0; i < n; i++) {
        gb[i] = i < k ? 1u : 0u;
        gl[i] = 1;
    }
    ng = n;
    heads = k;
    tails = n - k;
    while (tails > 1 && heads > 0) {
        int pairs = heads < tails ? heads : tails;
        for (i = 0; i < pairs; i++) {           /* a tail onto each head */
            gb[i] |= gb[ng - pairs + i] << gl[i];
            gl[i] = (uint8_t)(gl[i] + gl[ng - pairs + i]);
        }
        if (heads > tails) {                    /* the unpaired heads become the new tails */
            tails = heads - pairs;
            heads = pairs;
        } else {
            tails -= pairs;
            heads = pairs;
        }
        ng = heads + tails;
    }
    for (i = 0; i < ng; i++) {
        uint32_t j;
        for (j = 0; j < gl[i]; j++)
            if (gb[i] >> j & 1u)
                m |= 1u << (((pos + (int)j + rot) % n + n) % n);
        pos += gl[i];
    }
    return m;
}

/* what a machine's generated pattern is drawn from: its steps, its hits (at Hits 100: Hits scales them), its turn (-1 any) */
static const struct { uint8_t s0, s1, h0, h1; int8_t turn; } GEN[DM_N] = {
    {16, 16, 0, 0, 0},                           /* off */
    {16, 16, 5, 8, 0},                           /* kick: the long bar, on the one */
    {16, 16, 3, 5, 4},                           /* snare: turned onto the backbeat */
    {8, 16, 6, 11, -1},                          /* metal: hats and cymbals, busy */
    {5, 13, 3, 6, -1},                           /* FM and tone: odd lengths, to drift against the rest */
    {5, 13, 3, 6, -1},
    {7, 16, 2, 4, -1},                           /* noise: claps and shakes, few */
};
static uint32_t gen_next(uint32_t *st)
{
    *st = *st * 1664525u + 1013904223u;
    return *st >> 8;
}
static int gen_range(uint32_t *st, int lo, int hi) { return hi > lo ? lo + (int)(gen_next(st) % (uint32_t)(hi - lo + 1)) : lo; }

void en_generate(int16_t *p, uint32_t seed)
{
    int t;
    p[P_DMODE] = 0;
    for (t = 0; t < EN_NDRUM; t++) {
        const int m = p[P_TRK(t, DP_MACH)];
        uint32_t st = seed * 2654435761u ^ (uint32_t)(t + 1) * 0x9E3779B9u;
        int n;
        if (m <= DM_OFF || m >= DM_N)
            continue;                            /* an Off track stays as it is */
        gen_next(&st);
        n = gen_range(&st, GEN[m].s0, GEN[m].s1);
        p[P_TRK(t, DP_STEPS)] = (int16_t)n;
        p[P_TRK(t, DP_GHITS)] = (int16_t)gen_range(&st, GEN[m].h0, GEN[m].h1 < n ? GEN[m].h1 : n);
        p[P_TRK(t, DP_GTURN)] = (int16_t)(GEN[m].turn >= 0 ? GEN[m].turn % n : gen_range(&st, 0, n - 1));
    }
}

int en_track_on(int16_t *p, int t)
{
    const int m = p[P_TRK(t, DP_MACH)], n = p[P_TRK(t, DP_STEPS)];
    int k;
    if (t < 0 || t >= EN_NDRUM || m <= DM_OFF || m >= DM_N || p[P_TRK(t, DP_GHITS)] > 0)
        return 0;
    k = (GEN[m].h0 + GEN[m].h1) / 2;
    p[P_TRK(t, DP_GHITS)] = (int16_t)(k < n ? k : n);
    return 1;
}

int en_scale(uint32_t pool, int *steps)
{
    int i, m = 0;
    pool |= 1u;
    for (i = 0; i < 12; i++)
        if (pool >> i & 1u)
            steps[m++] = i;
    return m;
}

int en_chord_tones(uint32_t pool, int root, int deg, int *pcs)
{
    static const uint8_t OFF[7] = {0, 2, 4, 6, 1, 3, 5};   /* stacked thirds, then what's left */
    int st[12], m = en_scale(pool, st), want, n = 0, i, j;
    want = m >= 6 ? 4 : 3;
    deg = ((deg % m) + m) % m;
    for (i = 0; i < 7 && n < want; i++) {
        int pc = (root + st[(deg + OFF[i]) % m]) % 12, dup = 0;
        for (j = 0; j < n; j++)
            dup |= pcs[j] == pc;
        if (!dup)
            pcs[n++] = pc;
    }
    return n;
}

static int nearest(int from, int pc, int lo, int hi)    /* the note of class pc nearest from, in lo..hi */
{
    int n = from + ((pc - from) % 12 + 12) % 12;          /* at or above */
    if (n - from > 6)
        n -= 12;
    while (n < lo)
        n += 12;
    while (n > hi)
        n -= 12;
    return n;
}

void en_voice_lead(const int *from, const int *pcs, int nt, int *to, int lo, int hi)
{
    static const uint8_t PERM[24][4] = {
        {0, 1, 2, 3}, {0, 1, 3, 2}, {0, 2, 1, 3}, {0, 2, 3, 1}, {0, 3, 1, 2}, {0, 3, 2, 1},
        {1, 0, 2, 3}, {1, 0, 3, 2}, {1, 2, 0, 3}, {1, 2, 3, 0}, {1, 3, 0, 2}, {1, 3, 2, 0},
        {2, 0, 1, 3}, {2, 0, 3, 1}, {2, 1, 0, 3}, {2, 1, 3, 0}, {2, 3, 0, 1}, {2, 3, 1, 0},
        {3, 0, 1, 2}, {3, 0, 2, 1}, {3, 1, 0, 2}, {3, 1, 2, 0}, {3, 2, 0, 1}, {3, 2, 1, 0}};
    int t[4], p, v, best = 1 << 30;
    for (v = 0; v < 4; v++)
        t[v] = pcs[v < nt ? v : 0];                        /* three tones: the root doubled */
    for (p = 0; p < 24; p++) {
        int c = 0, n[4], a, b;
        for (v = 0; v < 4; v++) {
            n[v] = nearest(from[v], t[PERM[p][v]], lo, hi);
            c += n[v] > from[v] ? n[v] - from[v] : from[v] - n[v];
        }
        for (a = 0; a < 4; a++)                            /* no two voices on one note */
            for (b = a + 1; b < 4; b++)
                if (n[a] == n[b])
                    c += 40;
        if (c < best) {
            best = c;
            for (v = 0; v < 4; v++)
                to[v] = n[v];
        }
    }
}

const char *en_chord_name(const int *pcs, int n, char *buf)
{
    uint32_t iv = 0;
    int i, k = 0, third, fifth;
    const char *q = "", *r = EN_NOTE_NAME[pcs[0] % 12];
    for (i = 1; i < n; i++)
        iv |= 1u << ((pcs[i] - pcs[0] + 12) % 12);
    third = iv >> 4 & 1u ? 4 : iv >> 3 & 1u ? 3 : 0;
    fifth = iv >> 7 & 1u ? 7 : iv >> 6 & 1u ? 6 : iv >> 8 & 1u ? 8 : 0;
    if (third == 4) {
        q = fifth == 8 ? "aug" : iv >> 11 & 1u ? "M7" : iv >> 10 & 1u ? "7" : iv >> 9 & 1u ? "6"
            : iv >> 2 & 1u ? "add9" : "";
    } else if (third == 3) {
        if (fifth == 6)
            q = iv >> 10 & 1u ? "m7b5" : iv >> 9 & 1u ? "dim7" : "dim";
        else
            q = iv >> 10 & 1u ? "m7" : iv >> 11 & 1u ? "mM7" : iv >> 9 & 1u ? "m6" : iv >> 2 & 1u ? "madd9" : "m";
    } else {
        q = iv >> 5 & 1u ? (iv >> 10 & 1u ? "7sus4" : "sus4") : iv >> 2 & 1u ? "sus2" : "5";
    }
    while (*r)
        buf[k++] = *r++;
    while (*q)
        buf[k++] = *q++;
    buf[k] = 0;
    return buf;
}

/* ------------------------------------------------------------ commands --- */
enum { C_SET, C_POOL, C_PLAY, C_NEXT, C_FREEZE, C_SEED, C_PANIC, C_CLOCK, C_REGROW, C_TRIG, C_STUTTER, C_SPP, C_NOTE, C_LOCK, C_LOCKCLR };   /* at most 16 */
#define QN 512u                                /* a power of two; project_apply posts every param at once */
_Static_assert(QN >= P_NPARAMS + LOCK_MAX + 16u, "the command queue must hold a whole project_apply burst");
static uint32_t q[QN];
static volatile uint32_t q_w, q_r;
static void post(uint32_t c, int a, int b)
{
    uint32_t w = q_w;
    if (w - q_r >= QN)
        return;                                   /* full: dropped (never: QN holds a whole burst) */
    q[w % QN] = c << 28 | ((uint32_t)a & 0xFFFu) << 16 | ((uint32_t)b & 0xFFFFu);   /* command 4 bits, setting 12, value 16 */
    BARRIER();
    q_w = w + 1;
}
void en_set(int p, int v) { post(C_SET, p, v); }
void en_pool(uint32_t pool) { post(C_POOL, 0, (int)(pool & 0xFFFu)); }
void en_play(int on) { post(C_PLAY, on, 0); }
void en_next(void) { post(C_NEXT, 0, 0); }
void en_freeze(int on) { post(C_FREEZE, on, 0); }
void en_seed(uint32_t s) { post(C_SEED, 0, (int)(s & 0xFFFFu)); }
void en_panic(void) { post(C_PANIC, 0, 0); }
/* MIDI clock in. A tick with the time it came in (en_clock_t, plat_ticks24's clock) is measured: the tempo from the spacing of
 * the ticks, and the pulses (the sixteenths' 6th parts) run on the engine's own clock, nudged toward the ticks' phase, so a hit
 * lands on its sample and not on the block the tick was found in. A tick without a time (en_clock) drives the pulse itself */
#define CK_RING 16u
static uint32_t ck_ring[CK_RING];
static volatile uint32_t ck_w, ck_r;
static uint32_t ck_now;                          /* the time the render in hand began (en_now) */
void en_now(uint32_t t24) { ck_now = t24; }
void en_clock(int msg) { post(C_CLOCK, msg, 0); }
void en_clock_t(int msg, uint32_t t24)
{
    if (msg == EN_CLK_TICK && ck_w - ck_r < CK_RING) {
        ck_ring[ck_w % CK_RING] = t24;
        BARRIER();
        ck_w++;
        post(C_CLOCK, msg, 1);
    } else {
        post(C_CLOCK, msg, 0);
    }
}
void en_song_pos(int sixteenths) { post(C_SPP, 0, sixteenths); }
void en_note_in(int ch, int note, int vel) { post(C_NOTE, (ch & 15) << 7 | (note & 127), vel & 127); }   /* vel 0: the note ends */
void en_regrow(void) { post(C_REGROW, 0, 0); }
void en_trigger(int track, int vel) { post(C_TRIG, track, vel); }
void en_stutter(int on) { post(C_SET, P_STUTTER, on); }
void en_lock(int key, int v) { post(C_LOCK, key, v); }
void en_locks_clear(void) { post(C_LOCKCLR, 0, 0); }

/* -------------------------------------------------------------- state --- */
volatile uint8_t en_playing, en_frozen, en_ext;
volatile uint16_t en_ext_bpm;                    /* the tempo MIDI clock gives, measured (0: not known) */
volatile uint8_t en_chord[EN_NPAD], en_chord_root, en_chord_n;
volatile float en_drift, en_pad_level, en_bass_level;
volatile uint8_t en_loop_pos[EN_NLOOP];
volatile int8_t en_loop_note[EN_NLOOP][EN_LOOP_MAX];
volatile float en_loop_glow[EN_NLOOP];
volatile uint8_t en_drum_pos[EN_NDRUM];
volatile uint32_t en_drum_pat[EN_NDRUM], en_drum_acc[EN_NDRUM];
volatile float en_drum_glow[EN_NDRUM];
volatile uint32_t en_bars;
volatile float en_arc;
volatile uint8_t en_pulse_rest;
volatile uint8_t en_pad_note[EN_NPAD];
volatile float en_pad_amp[EN_NPAD];

static int16_t par[P_NPARAMS];
static uint32_t pool = 0xAADu;                  /* Ionian until told */
static int nsteps, steps[12];                   /* the scale */
static int deg;                                 /* the chord's scale degree */
static int chord_pcs[4], chord_nt;
static float tunefac = 1.0f;
static uint32_t rng = 0x9E3779B9u;

static uint32_t rnd(void)                       /* Marsaglia's xorshift (Xorshift RNGs, 2003): shifts 13, 17, 5 */
{
    uint32_t x = rng;
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    rng = x ^ (x << 5);
    return rng;
}
static float frand(void) { return (float)(rnd() >> 8) * (1.0f / 16777216.0f); }
static int irand(int n) { return n > 0 ? (int)((rnd() >> 8) % (uint32_t)n) : 0; }
/* the drums' own dice (xorshift as above): their living patterns do not stir the universe's, so a piece's loops and rests
 * do not depend on how much the drums vary */
static uint32_t drng = 0x2545F491u;
static uint32_t drnd(void)
{
    uint32_t x = drng;
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    drng = x ^ (x << 5);
    return drng;
}
static float dfrand(void) { return (float)(drnd() >> 8) * (1.0f / 16777216.0f); }
static int dirand(int n) { return n > 0 ? (int)((drnd() >> 8) % (uint32_t)n) : 0; }

/* ---- notes in: a layer's MIDI channel (pad 1, bells 2, bass 3, drums 10) takes the layer over while notes come ----
 * own[l]: notes came in on the layer's channel lately (the layer's setting is Play or Guide); it goes back to the universe 4 s after the
 * last note ends. Play: the layer is a sound module (the universe's own notes stop, nothing it plays goes out). Guide: the notes steer
 * the universe (the pad's chord, the bells' notes, the bass's root), which plays on. The drums are by track (drum_own_left). */
static uint8_t own[4];
static int32_t own_left[4], drum_own_left[6];
static uint32_t held[3][4];                      /* the notes held on the pad's, bells' and bass's channels */
static uint8_t from_midi;                        /* a note being played from MIDI in: it does not go out again */
volatile uint8_t en_own;                         /* bit l: layer l is played or guided from MIDI in (the screen shows it) */
#define OWN_MODE(l) (own[l] ? par[P_PADIN + (l)] : 0)    /* 0 the universe's, 1 played, 2 guided */
#define OWN_PLAY(l) (OWN_MODE(l) == 1)
#define OWN_GUIDE(l) (OWN_MODE(l) == 2)
static int held_any(int l) { return (held[l][0] | held[l][1] | held[l][2] | held[l][3]) != 0u; }
static void held_set(int l, int note, int on)
{
    if (note < 0 || note > 127)
        return;
    if (on)
        held[l][note >> 5] |= 1u << (note & 31);
    else
        held[l][note >> 5] &= ~(1u << (note & 31));
}
/* the pitch classes held, the lowest note's first: n of them, at most max */
static int held_pcs(int l, int *pcs, int max)
{
    int note, n = 0, k;
    for (note = 0; note < 128 && n < max; note++) {
        if (!(held[l][note >> 5] >> (note & 31) & 1u))
            continue;
        for (k = 0; k < n && pcs[k] != note % 12; k++)
            ;
        if (k == n)
            pcs[n++] = note % 12;
    }
    return n;
}

static int layer_muted(int j);                   /* muted by the player, or dropped out */
static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    static const int8_t LAYER[16] = {0, 1, 2, -1, -1, -1, -1, -1, -1, 3, -1, -1, -1, -1, -1, -1};
    int l = LAYER[st & 0xFu];
    const int on = (st & 0xF0u) == 0x90u && d2;
    if (from_midi && on)
        return;                                  /* what came in is not sent back */
    if (on && l >= 0 && l < 3 && OWN_PLAY(l))
        return;                                  /* a layer played from MIDI in: the universe's notes are not */
    if (par[P_MIDI] && !(on && l >= 0 && layer_muted(l)))   /* a muted layer plays no new notes */
        en_midi_out(st, d1, d2);
}

static float mtof(float n) { return 440.0f * tunefac * fm_exp2f((n - 69.0f) * (1.0f / 12.0f)); }

/* a sine table: 1024 points a turn, plus one */
#define SN 1024
static float sint[SN + 1];
static inline float sine(float ph)              /* ph in turns, any value >= 0 */
{
    float x = (ph - (float)(int)ph) * (float)SN;
    int i = (int)x;
    float f = x - (float)i;
    return sint[i] + (sint[i + 1] - sint[i]) * f;
}

/* ------------------------------------------------- slow random motion --- */
#define NMOD 9                                  /* 0..5 the pads', 6..8 the echo's */
#define NMOD_PAD 6
static struct {
    float v, tgt, rate;
    uint32_t left;                              /* samples until a new target */
} mod[NMOD];

static void mods_step(uint32_t n)
{
    int i;
    for (i = 0; i < NMOD; i++) {
        if (mod[i].left <= n) {
            float secs = 7.0f + 33.0f * frand();
            mod[i].tgt = frand() * 2.0f - 1.0f;
            mod[i].left = (uint32_t)(secs * EN_SR);
            mod[i].rate = (float)n / (secs * EN_SR * 0.5f);
        } else {
            mod[i].left -= n;
        }
        mod[i].v += (mod[i].tgt - mod[i].v) * fm_minf(mod[i].rate, 1.0f);
    }
}
static float motion;                            /* 0..1: Motion */

/* ---------------------------------------------------------------- pad --- */
/* Breathing voices: each voice swells in, hangs
 * and fades on its own cycle (unequal lengths, set by Swell), taking its note of the chord as it
 * starts, so the chord forms and dissolves rather than sitting there. The timbre: two saws a few
 * cents apart through two formant band-passes, a vowel that Bright moves from "oo" through "ah" to
 * "eh", with a little of the first formant's low-pass for body. */
typedef struct {
    float ph[2], inc[2];
    float note, target;                         /* MIDI: the note of this breath, the next one's */
    float t, rate, peak, amp;                   /* t 0..1 through the breath, per 32 samples */
    float ic[4];                                /* the two filters' states */
    float c1[4], c2[4];                         /* their coefficients: a1, a2, a3, k */
    float vib, vph, pan;
    float hf;                                   /* a handoff's fade: 1 normal */
    uint8_t midi_note, hand;                    /* hand: 1 fading out of the old key, 2 into the new */
    uint8_t voices;                             /* this breath's colour: 0 Rhodes, 1 Voices */
    uint8_t pl, pl_note;                        /* played from MIDI in: 1 held, 2 let go (falling); the note */
    uint32_t pl_seq;                            /* when (the oldest is the one stolen) */
} pad_t;
static pad_t pad[EN_NPAD];
static float pad_gate, pad_gain, pad_vol, bright, swell;
static float mute_g[4] = {1.0f, 1.0f, 1.0f, 1.0f};   /* each layer's mute gain (pad, bells, bass, pulse): slewed to 0 or 1, in render blocks */
static float pad_breath = 4.0f, pad_q1 = 0.45f, pad_q2 = 0.3f, pad_f2 = 0.5f, pad_body = 0.45f, w_tri = 1.4f, w_saw = 0.45f,
             w_sine = 0.6f, rh_i0 = 0.04f, rh_ib = 0.1f, rh_is = 0.1f, rh_h2 = 0.12f, pad_cut = 700.0f, pad_spread = 1.0f;   /* P_PBREATH.. */
static const float PAD_PAN[EN_NPAD] = {-0.55f, -0.18f, 0.18f, 0.55f};
static const float BREATH[EN_NPAD] = {1.0f, 1.21f, 1.43f, 1.67f};    /* unequal cycles, as 2/1's 12..20 s loops */
static const float START_T[EN_NPAD] = {0.0f, 0.9f, 0.82f, 0.95f};    /* the first breaths overlap */
static const float VOWEL[6][2] = {{320.0f, 800.0f}, {480.0f, 900.0f}, {730.0f, 1090.0f}, {530.0f, 1840.0f}, {270.0f, 2290.0f}, {390.0f, 1990.0f}};   /* oo oh ah eh ee ih; Vowel from and to pick the ends of the sweep */
static float arcm;                              /* the slow arc, -1 sparse .. +1 full, times Motion */

static float br_rise = 0.4f, br_hang = 0.55f, br_fall = 0.9f, br_k1 = 2.5f, br_k2 = 1.0f / 0.35f;   /* P_PRISE.. */
static void breath_set(void)                    /* the three ends in order, the slopes from them (whole percents: exact) */
{
    int ri = par[P_PRISE], hi = par[P_PHANG], fi = par[P_PFALL];
    if (hi < ri)
        hi = ri;
    if (fi < hi + 1)
        fi = hi + 1;
    br_rise = (float)ri / 100.0f;
    br_hang = (float)hi / 100.0f;
    br_fall = (float)fi / 100.0f;
    br_k1 = 1.0f / br_rise;
    br_k2 = 1.0f / ((float)(fi - hi) / 100.0f);
}

static float breath(float t)                    /* rise, hang, fall, a short rest */
{
    if (t < br_rise)
        return 0.5f - 0.5f * fm_cosf(FM_PI * t * br_k1);
    if (t < br_hang)
        return 1.0f;
    if (t < br_fall)
        return 0.5f + 0.5f * fm_cosf(FM_PI * (t - br_hang) * br_k2);
    return 0.0f;
}

static void svf_coefs(float *c, float f, float k)
{
    float g = fm_tanf(FM_PI * fm_clampf(f, 40.0f, 16000.0f) * (1.0f / EN_SR));
    c[0] = 1.0f / (1.0f + g * (g + k));
    c[1] = g * c[0];
    c[2] = g * c[1];
    c[3] = k;
}

static void midi(uint32_t st, uint32_t d1, uint32_t d2);
static void pad_breathe(pad_t *v, int i)        /* a new breath: its length, its strength, its note */
{
    float secs = (pad_breath + 0.12f * swell) * BREATH[i] * (0.85f + 0.3f * frand());
    v->rate = 32.0f / (secs * EN_SR);
    v->peak = 0.6f + 0.4f * frand();
    if (en_playing && v->midi_note)
        midi(0x80, v->midi_note, 0);
    v->note = v->target;
    v->voices = (uint8_t)(par[P_PADTONE] != 0);
    v->midi_note = (uint8_t)v->target;
    if (en_playing)
        midi(0x90, v->midi_note, (uint32_t)(50.0f + 40.0f * v->peak));
}

/* a new key (piece, root, scale): the voices still singing the old one fade out in about a second and
 * breathe again on the new chord; a voice at rest just takes its new note. Chord drift doesn't do
 * this: there the old notes are meant to hang over */
#define HAND_STEP (32.0f / (1.0f * EN_SR))
static void pad_handoff(void)
{
    int i;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        if (v->amp > 0.002f && ((float)v->midi_note != v->target || v->voices != (par[P_PADTONE] != 0)))
            v->hand = 1;
        else if (!v->hand)
            v->note = v->target;
    }
}

/* a chord change: a voice singing a note the new chord doesn't have fades out in about a second and
 * breathes in on its new note; a voice on a shared note holds it to the end of its breath */
static void pad_leave(void)
{
    int i, k;
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        int pc = v->midi_note % 12, shared = 0;
        for (k = 0; k < chord_nt; k++)
            shared |= chord_pcs[k] == pc;
        if (v->amp > 0.002f && !shared && !v->hand)
            v->hand = 1;
        else if (v->amp <= 0.002f && !v->hand)
            v->note = v->target;
    }
}

static void pad_coefs(pad_t *v, int i)          /* every 32 samples: the breath, pitch, the vowel */
{
    float f, vw, f1, f2;
    int a;
    if (v->pl) {                                /* played from MIDI in: up to the top of the breath, held there, then let fall */
        const float hold = 0.5f * (br_rise + br_hang);
        if (v->pl == 1) {
            v->t = v->t < hold ? fm_minf(v->t + v->rate, hold) : hold;
        } else {
            v->t += v->rate;
            if (v->t >= 1.0f) {
                v->t = 1.0f;
                v->pl = 0;
            }
        }
        v->note = (float)v->pl_note;
    } else {
        if (v->hand == 1) {                     /* out of the old key */
            v->hf -= HAND_STEP;
            if (v->hf <= 0.0f) {
                v->hf = 0.0f;
                v->hand = 2;
                v->t = 0.15f;                   /* a breath already rising, on the new chord */
                if (!OWN_PLAY(0))
                    pad_breathe(v, i);
            }
        } else if (v->hand == 2) {              /* into the new */
            v->hf += HAND_STEP * 0.6f;
            if (v->hf >= 1.0f) {
                v->hf = 1.0f;
                v->hand = 0;
            }
        }
        v->t += v->rate;
        if (v->t >= 1.0f) {
            if (OWN_PLAY(0)) {                  /* the pad is played from MIDI: no new breath of its own */
                v->t = 1.0f;
            } else {
                v->t -= 1.0f;
                pad_breathe(v, i);
            }
        }
    }
    v->vib += (4.6f + 0.4f * (float)i) * 32.0f / EN_SR;
    if (v->vib >= 1.0f)
        v->vib -= 1.0f;
    f = mtof(v->note + 0.08f * motion * mod[i].v);                          /* a slow drift, as tape */
    if (par[P_PVIB] > 0) {                      /* vibrato: a sine of Vib rate (Auto: each voice its own) in cents */
        const float hz = par[P_PVIBR] < 0 ? 4.6f + 0.4f * (float)i : (float)par[P_PVIBR] * 0.1f;
        v->vph += hz * 32.0f / EN_SR;
        if (v->vph >= 1.0f)
            v->vph -= 1.0f;
        f *= fm_exp2f((float)par[P_PVIB] * sine(v->vph) * (1.0f / 1200.0f));
    }
    v->inc[0] = f * 0.99856f * (1.0f / EN_SR);  /* -2.5 and +2.5 cents */
    v->inc[1] = f * 1.00144f * (1.0f / EN_SR);
    vw = fm_clampf((float)bright * 0.01f + 0.25f * arcm + 0.2f * motion * mod[(i + 2) % NMOD_PAD].v, 0.0f, 1.0f);
    if (par[P_PVOWA] == 0 && par[P_PVOWB] == 3)
        vw *= 2.999f;                           /* (as it always was) */
    else
        vw = fm_clampf((float)par[P_PVOWA] + ((float)par[P_PVOWB] - (float)par[P_PVOWA]) * vw, 0.0f, 4.999f);
    a = (int)vw;
    vw -= (float)a;
    f1 = VOWEL[a][0] + (VOWEL[a + 1][0] - VOWEL[a][0]) * vw;
    f2 = VOWEL[a][1] + (VOWEL[a + 1][1] - VOWEL[a][1]) * vw;
    svf_coefs(v->c1, f1 * (1.0f + 0.03f * (float)i), pad_q1);
    svf_coefs(v->c2, f2 * (1.0f - 0.02f * (float)i), pad_q2);
}

static inline float blep_saw(float t, float dt)
{
    float y = 2.0f * t - 1.0f;
    if (t < dt) {
        float x = t / dt;
        y -= x + x - x * x - 1.0f;
    } else if (t > 1.0f - dt) {
        float x = (t - 1.0f) / dt;
        y -= x * x + x + x + 1.0f;
    }
    return y;
}

/* ------------------------------------------------------------------ bass --- */
static struct {
    float ph, inc, note, target, amp;
    uint8_t midi_note, rest;                    /* rest: sitting this chord out */
    uint8_t gate, midi_on;                      /* a sequenced bass (Bass mode > 0): a note is held, its MIDI note is on */
    float vel;                                  /* its level (0..1) */
    int32_t glen;                               /* samples to the end of its gate (0: none running) */
} bass;
/* the sequenced bass (Arp, Pattern, Pulse): its notes wait here when Timing or Swing puts them late, and play from drums_wait_step */
static struct {
    int32_t wait, glen;
    int16_t note;
    float vel;
} bq[4];
static uint8_t bq_n;
static uint32_t bass_p;                         /* MIDI clock pulses since the top (24 to a quarter) */
static int bass_ai, bass_pc;                    /* the arp's step; the root a guiding MIDI note gave */
static uint8_t bline[16];                       /* Pattern: each step's role (BR_*) */
static uint32_t brhy;                           /* Pattern and Pulse: which of 16 steps play */
static void bass_start(int note, float vel, int32_t glen);
static void bass_end(void);
static void bass_pattern_make(void);
static int bass_role_pick(float u);
static int bass_len(void);
static float bass_f = 0.75f, bass_s = 0.45f, bass_h = 0.12f, bass_atk = 1.0f / (2.5f * EN_SR), bass_rel = 1.0f / (4.0f * EN_SR),
            bass_rv = 0.08f;                    /* P_BFUND.. */
static float bass_vol, glide_k = 1.0f / (0.25f * EN_SR);      /* glide_k: 1 / the glide's time in samples */
static float bass_c[4], bass_s0, bass_s1;      /* the bass's low-pass (a TPT state-variable filter: coefficients, state) */
static float bass_ph2;                          /* the second oscillator's phase (turns) */

/* One of the four waves at phase t (turns, 0..1) with the oscillator's warp (0..100, 50 none): 0 sine, 1 triangle, 2 saw, 3 square. The square's warp is its
 * pulse width (two saws apart, 5..95 %); the others are skewed (phase distortion: the first part of the turn takes warp % of it). The saws are band-limited
 * (blep_saw, dt the phase step). web/editor/wave.js draws the same shapes. */
static inline float bass_comp(int k, float t, float dt, int warp)
{
    if (k == 3) {
        const float d = warp == 50 ? 0.5f : 0.05f + 0.009f * (float)warp;
        const float y = blep_saw(t, dt) - blep_saw(t < d ? t + (1.0f - d) : t - d, dt);
        return y * (0.5f / fm_maxf(d, 1.0f - d)) * 0.7f;
    }
    if (warp != 50) {
        const float w = 0.05f + 0.009f * (float)warp, e = t < w ? 0.5f * t / w : 0.5f + 0.5f * (t - w) / (1.0f - w);
        const float sl = t < w ? 0.5f / w : 0.5f / (1.0f - w);
        return k == 0 ? sine(e) : k == 1 ? (e < 0.5f ? 4.0f * e - 1.0f : 3.0f - 4.0f * e) : blep_saw(e, dt * sl);
    }
    return k == 0 ? sine(t) : k == 1 ? (t < 0.5f ? 4.0f * t - 1.0f : 3.0f - 4.0f * t) : blep_saw(t, dt);
}
static inline float bass_osc(float t, float dt, int shape, int warp)   /* shape 0..300: the waves in a row, a blend between neighbours */
{
    const int i = shape >= 300 ? 3 : shape / 100, r = shape - 100 * i;
    const float a = bass_comp(i, t, dt, warp);
    if (!r)
        return a;
    return a + (bass_comp(i + 1, t, dt, warp) - a) * (float)r * 0.01f;
}

/* ----------------------------------------------------------------- bells --- */
#define NBELL 6
typedef struct {
    float cph, mph, cinc, minc, amp, adec, idx, idec, att, gl, gr, m3ph, nz;
    int32_t wait;
    uint8_t on, note, loop;
} bell_t;
static bell_t bell[NBELL];
static float bell_vol, btone;
static int8_t loop_note[EN_NLOOP][EN_LOOP_MAX];
static uint8_t loop_vel[EN_NLOOP][EN_LOOP_MAX], loop_pos[EN_NLOOP];
static uint8_t loop_base[EN_NLOOP] = {72, 67, 79, 62};           /* each loop's register */
static float loop_pan[EN_NLOOP] = {-0.6f, 0.35f, 0.7f, -0.25f};
static float ratio[5] = {1.0f, 2.0f, 3.0f, 3.5f, 4.77f};
static float bell_idx0 = 0.15f, bell_idxmax = 6.5f, bell_dec0 = 0.35f, bell_decsp = 2.6f, bell_k = 1.0f, bell_tilt = 0.06f,
             bell_strk0 = 0.0004f, bell_strk1 = 0.0056f, bell_octch = 0.08f;   /* P_BIDX0.. (bell_k: the ring, over 4.2 s) */
static int bell_hum = 2600;

/* ----------------------------------------------------------------- pulse --- */
typedef struct {
    float ph, ph2, inc, inc_end, amp, adec, namp, ndec, idx, x1, x2, att, mph[4], pend, pmul;
    float a, b;                                 /* what the machine needs, set when it fires (see drum_fire) */
    int32_t wait;                               /* swing: samples until a hit that waits (pend: its velocity) */
    int32_t bgap;                               /* noise: samples to the next burst of a clap */
    float glide;                                /* the sweep's speed, as the hit was fired (a step may lock it) */
    uint8_t on, note, mach, bleft;
    int16_t pstep;                              /* the step a waiting hit belongs to (LREF: its locks and its place in the ring), 0: none */
} drum_t;
static drum_t drum[EN_NDRUM];
static uint8_t drum_pos[EN_NDRUM];
static uint32_t drum_pat[EN_NDRUM], drum_acc[EN_NDRUM];   /* a track's hits, and which of them are accents */
/* a new piece comes in gradually (Fade in, bars): sixteenths since it began, and how far through the fade a part is. A part starts at
 * `start` and is full `ramp` later (each a fraction of the fade); it eases in, not straight up. Set by regrow(), a piece change */
static uint32_t enter_t = 0x40000000u;           /* (no piece has begun: all in) */
static float enter_g(float start, float ramp)
{
    const float len = (float)par[P_ENTER] * 16.0f;
    float x;
    if (len <= 0.0f)
        return 1.0f;
    x = fm_clampf(((float)enter_t - start * len) / (ramp * len), 0.0f, 1.0f);
    return x * x;
}
/* a drum track's gain on entry. Drum wait and Drum stagger (bars) set when the first track and each next one begin; Auto (-1) takes
 * them from Fade in as before (the first at 0.15 of it, the tracks 1/12 of it apart). A track eases in over 0.35 of Fade in (at least a beat) */
static float enter_drum(int d)
{
    const float len = (float)par[P_ENTER] * 16.0f;
    float w, s, ramp, x;
    if (par[P_DWAIT] < 0 && par[P_DSTAG] < 0)
        return enter_g(0.15f + 0.5f * (float)d / (float)EN_NDRUM, 0.35f);
    w = par[P_DWAIT] >= 0 ? (float)par[P_DWAIT] * 16.0f : 0.15f * len;
    s = par[P_DSTAG] >= 0 ? (float)par[P_DSTAG] * 16.0f : 0.5f * len / (float)EN_NDRUM;
    ramp = fm_maxf(0.35f * len, 4.0f);
    x = fm_clampf(((float)enter_t - w - s * (float)d) / ramp, 0.0f, 1.0f);
    return x * x;
}
/* the stutter (en_stutter): while held, every track that is on repeats its hit within a step, each to its own degree */
static uint8_t stut_on;                          /* the stutter is going: held, or by itself */
static uint8_t stut_held, stut_auto;             /* the player's hold (P_STUTTER), and the auto stutter's turn */
static void stutter_set(int on);
static void stut_update(void)                    /* the stutter goes while either is on (a start resets its build-up and the tracks' degrees) */
{
    const int want = stut_held || stut_auto;
    if (want != stut_on)
        stutter_set(want);
}
static uint32_t stut_t;                          /* sixteenths it has been held */
static float stut_p[EN_NDRUM], stut_vel[EN_NDRUM], stut_dv[EN_NDRUM];   /* a track's degree, the velocity of its next repeat and its change */
static int8_t stut_left[EN_NDRUM];               /* repeats still to come this step */
static int32_t stut_gap[EN_NDRUM];               /* samples between them */
static float pulse_vol, swing, hat_f = 0.9f, hat_open = 0.42f, choke_t = 0.02f;
static float dr_lvl[EN_NDRUM], dr_pl[EN_NDRUM], dr_pr[EN_NDRUM], dr_rs[EN_NDRUM], dr_es[EN_NDRUM], dr_hf[EN_NDRUM];   /* P_TRK's, as the render uses them */
static float step_len, pulse_left;               /* a sixteenth, in samples; to the next MIDI clock pulse */
static float ck_spt;                             /* a clock tick's length measured, in samples (0: not known) */
static uint32_t ck_last_t, ck_n, ck_base, ck_P;  /* the last tick's time; ticks since start; the pulse the start was; pulses emitted */
static uint8_t ck_have, ck_out, ck_stamped;      /* a tick before; ticks off the tempo in a row; the clock in hand has times */
static uint32_t noise = 22222u;
/* the hats' metal: four square waves at the 808's inharmonic ratios (Hz / EN_SR) */
static const float HAT_INC[4] = {304.4f / EN_SR, 369.6f / EN_SR, 522.7f / EN_SR, 800.0f / EN_SR};

/* ------------------------------------------------------------------ space --- */
static float echo_send, rev_send, echo_len, echo_len_t, echo_fb = 0.55f;
static float plex_fb = 0.55f, plex_tone = 0.35f, tape_tone = 0.55f, tape_low = 0.03f, wow = 0.003f;   /* P_XFB.. */
static float plate_damp = 0.45f, plate_bw = 0.6f, plate_mod = 1.0f;
static float e_to_rev = 0.35f, e_ret = 0.75f, x_ret = 0.3f, r_ret = 1.3f, drive = 0.36f;
static float rev_in_gain = 1.0f;                /* falls to 0 while frozen */

/* -------------------------------------------------------------- harmony --- */
static void scale_set(void)
{
    nsteps = en_scale(pool, steps);
}

static int bell_note(int l, int off)            /* a loop slot's note, from the chord's degree */
{
    int d = deg + off, oct = d / nsteps, s = steps[d % nsteps], base, root = par[P_ROOT], n;
    if (OWN_GUIDE(1)) {                          /* the bells guided from MIDI in: the notes held are the ones they take */
        int pcs[12], k = held_pcs(1, pcs, 12);
        if (k) {
            base = loop_base[l] - ((loop_base[l] - pcs[d % k]) % 12 + 12) % 12;
            n = base + 12 * (d / k) + 12 * par[P_BOCT];
            while (n > 103)
                n -= 12;
            while (n < 36)
                n += 12;
            return n;
        }
    }
    base = loop_base[l] - ((loop_base[l] - root) % 12 + 12) % 12;   /* the root at or below the register */
    n = base + s + 12 * oct + 12 * par[P_BOCT];
    while (n > 103)
        n -= 12;
    while (n < 36)
        n += 12;
    return n;
}

static void pad_lead(void)                      /* chord_pcs to the four voices (voice leading) */
{
    int from[4], to[4], i;
    for (i = 0; i < EN_NPAD; i++)
        from[i] = (int)(pad[i].target + 0.5f);
    en_voice_lead(from, chord_pcs, chord_nt, to, par[P_PLO], par[P_PHI] > par[P_PLO] + 11 ? par[P_PHI] : par[P_PLO] + 11);
    for (i = 0; i < EN_NPAD; i++) {             /* each voice takes its note at its next breath */
        pad[i].target = (float)to[i];
        en_chord[i] = (uint8_t)to[i];
    }
    en_chord_root = (uint8_t)chord_pcs[0];
    en_chord_n = (uint8_t)chord_nt;
}

static void pad_retarget(void)                  /* the chord's tones to the four voices */
{
    chord_nt = en_chord_tones(pool, par[P_ROOT], deg, chord_pcs);
    pad_lead();
}

static void bass_to(int pc)
{
    int n = 36 + pc % 12 + 12 * par[P_BASSOCT];     /* C2..B2, an octave down or up */
    bass_pc = pc % 12;
    if (par[P_BMODE])                            /* a sequenced bass picks its own notes (bass_event) */
        return;
    bass.target = (float)n;
    if (en_playing && bass.midi_note != n) {
        midi(0x82, bass.midi_note, 0);
        midi(0x92, (uint32_t)n, 80);
    }
    bass.midi_note = (uint8_t)n;
}

static float drift_left, drift_total, evolve;   /* evolve: Evolve, 0..1 */
static uint8_t change_pending, fifth_done;

static void drift_reset(void)
{
    drift_total = drift_secs(par[P_DRIFT]) * (0.7f + 0.6f * frand()) * EN_SR;
    drift_left = drift_total;
    fifth_done = 0;
}

static float move_w[7] = {4.0f, 2.0f, 1.0f, 3.0f, 3.0f, 3.0f, 0.4f};   /* P_CW0.. */
static float rest_bass = 0.3f, rest_loop = 0.15f, arc_k = 1.0f / (35.0f * EN_SR);   /* P_GBREST.. */

static void chord_change(void)                  /* to another degree: the near, strong moves first */
{
    float w[12], sum = 0.0f, r;
    int i;
    for (i = 0; i < nsteps; i++) {
        w[i] = i == deg ? 0.0f : nsteps == 7 ? move_w[i] : i == 0 ? 3.0f : 1.5f;
        sum += w[i];
    }
    r = frand() * sum;
    for (i = 0; i < nsteps; i++) {
        r -= w[i];
        if (r <= 0.0f && w[i] > 0.0f)
            break;
    }
    if (i >= nsteps)
        i = deg == 0 ? (nsteps > 1 ? 1 : 0) : 0;
    deg = i;
    if (!OWN_GUIDE(0)) {                         /* (a pad guided from MIDI in keeps the chord that is held) */
        pad_retarget();
        pad_leave();
    }
    if (!OWN_MODE(2))                            /* (a bass played or guided from MIDI in keeps its note) */
        bass_to(chord_pcs[0]);
    /* Evolve: the bass sometimes sits a chord out, more often when the arc is sparse */
    bass.rest = frand() < evolve * rest_bass + 0.25f * fm_maxf(-arcm, 0.0f);
    bass_ai = 0;                                 /* the arp starts again from the new root */
    drift_reset();
}

/* ------------------------------------------------------------- the loops --- */
static int rand_offset(void)                    /* scale steps above the chord's degree */
{
    if (frand() < 0.72f) {                      /* a chord tone, sometimes an octave up */
        int o = 2 * irand(chord_nt);
        return o + (frand() < 0.3f ? nsteps : 0);
    }
    return 1 + 2 * irand(3);                    /* a passing note: the 2nd, 4th or 6th */
}

static int loop_count(int l)
{
    int i, c = 0;
    for (i = 0; i < EN_LOOP_LEN[l]; i++)
        c += loop_note[l][i] >= 0;
    return c;
}

static int loop_target(void)                    /* 0..5 notes: Density, swelled and thinned by the arc */
{
    float d = (float)par[P_DENSITY] * 0.05f * (1.0f + 0.8f * arcm);
    return (int)(fm_clampf(d, 0.0f, 5.0f) + frand());
}
static uint8_t loop_rest[EN_NLOOP];             /* this pass: silent (Evolve) */

static void loop_add(int l)
{
    int len = EN_LOOP_LEN[l], i, s;
    for (i = 0; i < 8; i++) {
        s = irand(len);
        if (loop_note[l][s] < 0) {
            loop_note[l][s] = (int8_t)rand_offset();
            loop_vel[l][s] = (uint8_t)(50 + irand(50));
            return;
        }
    }
}

static int loop_pick(int l)                     /* a random sounding slot, -1 none */
{
    int len = EN_LOOP_LEN[l], i, s = irand(len);
    for (i = 0; i < len; i++, s = (s + 1) % len)
        if (loop_note[l][s] >= 0)
            return s;
    return -1;
}

static void loop_publish(int l)
{
    int i;
    for (i = 0; i < EN_LOOP_MAX; i++)
        en_loop_note[l][i] = i < EN_LOOP_LEN[l] ? loop_note[l][i] : -1;
}

static void loop_regrow(int l)
{
    int i, n = loop_target();
    for (i = 0; i < EN_LOOP_MAX; i++)
        loop_note[l][i] = -1;
    for (i = 0; i < n; i++)
        loop_add(l);
    loop_publish(l);
}

static void loop_pass(int l)                    /* the end of a pass: grow, prune, evolve */
{
    int c = loop_count(l), t = loop_target(), s;
    for (; c < t; c++)                          /* Density: to its count by the end of a pass */
        loop_add(l);
    for (; c > t && (s = loop_pick(l)) >= 0; c--)
        loop_note[l][s] = -1;
    loop_rest[l] = frand() < evolve * rest_loop + 0.15f * fm_maxf(-arcm, 0.0f);
    if (frand() < evolve * 0.7f && (s = loop_pick(l)) >= 0) {
        if (frand() < 0.5f) {
            loop_note[l][s] = (int8_t)rand_offset();             /* another note */
        } else {
            int d = irand(EN_LOOP_LEN[l]);                       /* the same note, elsewhere */
            if (loop_note[l][d] < 0) {
                loop_note[l][d] = loop_note[l][s];
                loop_vel[l][d] = loop_vel[l][s];
                loop_note[l][s] = -1;
            }
        }
    }
    loop_publish(l);
}

/* each loop its own bell: index, decay and ratio a little apart, so the four can be told apart */
static float loop_idx[EN_NLOOP] = {1.0f, 0.55f, 1.5f, 0.8f}, loop_dec[EN_NLOOP] = {1.0f, 1.35f, 0.75f, 1.6f};
static int8_t loop_rat[EN_NLOOP] = {0, 0, 1, -1};

static void bell_voice(int l, int n, float vel, int32_t wait)
{
    int i, best = 0, ri;
    float lo = 9.0f, t60, p;
    bell_t *v;
    for (i = 0; i < NBELL; i++) {               /* a free voice, or the quietest */
        float a = bell[i].on ? bell[i].amp : -1.0f;
        if (a < lo) {
            lo = a;
            best = i;
        }
    }
    v = &bell[best];
    if (v->on)
        midi(0x81, v->note, 0);
    v->on = 1;
    v->note = (uint8_t)n;
    v->loop = (uint8_t)l;
    v->cph = v->mph = v->m3ph = 0.0f;
    v->nz = (float)par[P_BNOISE] * 0.01f * (0.3f + 0.7f * vel);       /* the strike's noise burst */
    v->cinc = mtof((float)n) * (1.0f / EN_SR);
    ri = par[P_BTONE] * 5 / 101 + loop_rat[l];
    v->minc = v->cinc * ratio[ri < 0 ? 0 : ri > 4 ? 4 : ri];
    v->amp = vel;
    t60 = 4.2f * bell_k - (float)(n - 60) * bell_tilt;       /* the low bells ring longer */
    t60 = fm_clampf(t60, 1.6f * bell_k, 5.0f * bell_k) * loop_dec[l];
    v->adec = fm_expf(-6.9f / (t60 * EN_SR));
    /* Bell tone: 0 a round, nearly pure tone; 100 a long metallic clang (index in radians, as turns) */
    v->idx = (bell_idx0 + bell_idxmax * btone * btone) * loop_idx[l] * (0.6f + 0.4f * vel) * (1.0f / FM_TWO_PI);
    v->idec = fm_expf(-6.9f / ((bell_dec0 + bell_decsp * btone) * EN_SR));
    v->att = 0.0f;
    p = (loop_pan[l] + 1.0f) * (FM_PI / 4.0f);
    v->gl = fm_cosf(p);
    v->gr = fm_sinf(p);
    v->wait = wait;
    en_loop_glow[l] = 1.0f;
    midi(0x91, (uint32_t)n, (uint32_t)(vel * 110.0f));
}

/* the stutter on the other layers (Stutter pad, bells, bass): the bells re-strike their last note in repeats, the bass and the pad
 * are gated (open and shut at the same divisions: a re-struck drone). 0 bells, 1 bass, 2 pad */
typedef struct {
    int32_t wait, gap;                           /* samples to the next repeat, and between them */
    int8_t left;                                 /* repeats still to come */
    uint8_t shut;                                /* (a gate) the next change closes it */
    float vel, dv;                               /* (bells) the next repeat's velocity and its step */
} lrep_t;
static lrep_t lrep[3];
static float stut_lp[3];                         /* each layer its own degree, as each drum track */
static float gate_g[3] = {1.0f, 1.0f, 1.0f}, gate_t[3] = {1.0f, 1.0f, 1.0f};   /* the gate's gain and where it goes */
static int lb_l = -1, lb_n;                      /* the bells' last strike: its loop and note */
static float lb_vel;
static uint16_t lb_age = 0xFFFFu;                /* sixteenths since */

static void bell_ring(int l, int slot)
{
    int n = bell_note(l, loop_note[l][slot]);
    float vel = (float)loop_vel[l][slot] * 0.01f;
    lb_l = l;
    lb_n = n;
    lb_vel = vel;
    lb_age = 0;
    int32_t wait = irand(bell_hum);              /* a human hand: up to 60 ms late */
    bell_voice(l, n, vel, wait);
    if (n + 12 <= 103 && frand() < bell_octch + 0.12f * fm_maxf(arcm, 0.0f))
        bell_voice(l, n + 12, vel * 0.4f, wait + 300 + irand(2000));   /* now and then, its octave */
}

/* ---------------------------------------------------------------- pulse --- */
static int drum_k[EN_NDRUM], drum_kb[EN_NDRUM], pulse_rest;   /* rest: bars left */
/* living patterns: a track's turn from its own (drum_off), which of its hits is the accent (drum_asel), and the ghosts of this bar */
static int drum_off[EN_NDRUM], drum_asel[EN_NDRUM];
static uint32_t drum_ghost[EN_NDRUM];

static int popcount32(uint32_t x)
{
    int n = 0;
    for (; x; x &= x - 1u)
        n++;
    return n;
}

/* STEP LOCKS: what a step of a track plays differently (amb.h LOCK_KEY). The list is the piece playing's; lock_mask says which steps of a
 * track have any, so a step without one costs a bit test. With generated patterns and Lock follow on, a key's step is the hit's number in the
 * ring (hit_idx), not the slot it plays on. */
static struct {
    uint16_t key;
    int16_t v;
} lk[LOCK_MAX];
static uint8_t lk_n;
static uint16_t lock_mask[EN_NDRUM];
volatile int8_t en_drum_hit[EN_NDRUM][16];       /* a generated pattern: the hit at each step's number in the unturned ring, -1 a rest (and -1 all when drawn) */
#define hit_idx en_drum_hit
static uint8_t vsalt[EN_NDRUM][16];              /* a hit's turn of the generator's variety (re-rolled now and then: drums_vary) */
volatile uint16_t en_drum_lockm[EN_NDRUM];       /* the steps (of the pattern playing) that have a lock of the player's, for the screen */
static int drums_custom(void);
static void lockm_publish(int d)
{
    uint16_t m = 0;
    int s;
    if (par[P_LKFOLLOW] && !drums_custom()) {
        for (s = 0; s < 16; s++)
            if (hit_idx[d][s] >= 0 && (lock_mask[d] >> hit_idx[d][s] & 1u))
                m |= (uint16_t)(1u << s);
    } else {
        m = lock_mask[d];
    }
    en_drum_lockm[d] = m;
}
static int lock_find(int key)
{
    int i;
    for (i = 0; i < lk_n; i++)
        if (lk[i].key == key)
            return i;
    return -1;
}
static int lock_get(int d, int s, int f)
{
    const int i = lock_find(LOCK_KEY(d, s, f));
    return i < 0 ? LOCK_NONE : lk[i].v;
}
static void lock_set(int key, int v)
{
    int i = lock_find(key);
    const int d = key >> 9, s = key >> 5 & 15;
    if (d >= EN_NDRUM)
        return;
    if (v == LOCK_NONE) {
        if (i >= 0)
            lk[i] = lk[--lk_n];
    } else if (i >= 0) {
        lk[i].v = (int16_t)v;
    } else if (lk_n < LOCK_MAX) {
        lk[lk_n].key = (uint16_t)key;
        lk[lk_n++].v = (int16_t)v;
    }
    lock_mask[d] = (uint16_t)(lock_mask[d] & ~(1u << s));
    for (i = 0; i < lk_n; i++)
        if (lk[i].key >> 9 == d && (lk[i].key >> 5 & 15) == s)
            lock_mask[d] |= (uint16_t)(1u << s);
    lockm_publish(d);
}
static void locks_clear(void)
{
    int d;
    lk_n = 0;
    for (d = 0; d < EN_NDRUM; d++) {
        lock_mask[d] = 0;
        lockm_publish(d);
    }
}

/* what a hit is told about its step: its lock (the key's step, +1) and its number in the generated ring (+1); 0: neither */
#define LREF(slot, hit) (((slot) + 1) | (((hit) + 1) << 5))
#define LREF_SLOT(r) (((r) & 31) - 1)
#define LREF_HIT(r) (((r) >> 5 & 31) - 1)

/* THE GENERATOR'S OWN LOCKS (Variety): a generated hit may differ in pitch (scale steps), level, chance and decay. All from the seed, the
 * track, the hit's number and its salt, so the same seed plays the same. What the player locked beats it. */
enum { GF_PITCH, GF_VEL, GF_PROB, GF_DECAY };
static uint32_t gen_hash(int d, int hit, int f)
{
    uint32_t h = (uint32_t)(uint16_t)par[P_DSEED] * 2654435761u ^ (uint32_t)(d * 16 + hit) * 0x9E3779B9u ^ (uint32_t)(f + 1) * 0x85EBCA6Bu ^
                 (uint32_t)vsalt[d][hit] * 0xC2B2AE35u;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return h;
}
static int gen_gate(int d, int hit, int f) { return (int)(gen_hash(d, hit, f) & 127u) * 100 < par[P_DVARIETY] * 128; }   /* is field f of this hit varied */
static float gen_u(int d, int hit, int f) { return (float)(gen_hash(d, hit, f + 8) >> 8 & 1023u) * (1.0f / 1023.0f); }
static int pool_walk(int note, int k)             /* k scale steps up (down: k < 0) from a note */
{
    const int dir = k < 0 ? -1 : 1;
    int c = k < 0 ? -k : k, guard = 48;
    while (c > 0 && guard-- > 0) {
        note += dir;
        if (pool >> ((note - par[P_ROOT]) % 12 + 12) % 12 & 1u)
            c--;
    }
    return note < 0 ? 0 : note > 127 ? 127 : note;
}

static void drum_publish(int d)
{
    const int n = en_drum_len[d];
    uint32_t a = drum_pat[d] = en_euclid(drum_k[d], n, par[P_TRK(d, DP_GTURN)] + drum_off[d] + 16 * n);
    int c = popcount32(a);
    if (c > 1)
        for (c = drum_asel[d] % c; c > 0; c--)
            a &= a - 1u;                         /* the accent: the first hit of the bar, or the one it was moved to */
    drum_acc[d] = a & (0u - a);
    en_drum_acc[d] = drum_acc[d];
    en_drum_pat[d] = drum_pat[d];
    {                                            /* each hit's number in the unturned ring: a lock that follows its hit */
        const uint32_t base = en_euclid(drum_k[d], n, 0);
        const int rot = n > 0 ? ((par[P_TRK(d, DP_GTURN)] + drum_off[d]) % n + n) % n : 0;   /* (n is 0 before a track has a length: the first publish at boot) */
        int s, k = 0;
        for (s = 0; s < 16; s++)
            hit_idx[d][s] = -1;
        for (s = 0; s < n; s++)
            if (base >> s & 1u) {
                if (k < 16)
                    hit_idx[d][(s + rot) % n] = (int8_t)k;
                k++;
            }
    }
    lockm_publish(d);
}

/* a track's settings as the render uses them (its machine, pitch and so on are read when it fires) */
static void drum_cfg(int d)
{
    const int b = P_TRK(d, 0), pan = par[b + DP_PAN], tone = par[b + DP_TONE];
    dr_lvl[d] = (float)par[b + DP_LEVEL] / 100.0f;
    dr_pl[d] = pan > 0 ? (float)(100 - pan) / 100.0f : 1.0f;
    dr_pr[d] = pan < 0 ? (float)(100 + pan) / 100.0f : 1.0f;
    dr_rs[d] = (float)par[b + DP_REVERB] / 100.0f;
    dr_es[d] = (float)par[b + DP_ECHO] / 100.0f;
    dr_hf[d] = tone < 0 ? hat_f : 0.55f + 0.0070f * (float)tone;   /* a metal track's high-pass: Hats', or its own */
}

/* Hits 0 plays the drawn patterns (custom); above it the generated ones, Hits how many hits. Drum mode "Drawn" forces custom at any Hits */
static int drums_custom(void) { return par[P_DMODE] || !par[P_HITS]; }

static void drums_pattern(void)                 /* Hits (or the drawn patterns): the patterns' home */
{
    int d;
    const int custom = drums_custom();
    for (d = 0; d < EN_NDRUM; d++) {
        const int b = P_TRK(d, 0), n = par[b + DP_STEPS];
        const uint32_t all = (1u << n) - 1u;
        en_drum_len[d] = (uint8_t)n;
        drum_ghost[d] = 0;
        if (custom) {                            /* drawn: the masks as they are (past the length, nothing) */
            drum_kb[d] = drum_k[d] = 0;
            drum_pat[d] = (uint32_t)(par[b + DP_HHI] << 8 | par[b + DP_HLO]) & all;
            drum_acc[d] = (uint32_t)(par[b + DP_AHI] << 8 | par[b + DP_ALO]) & all;
            en_drum_acc[d] = drum_acc[d];
            en_drum_pat[d] = drum_pat[d];
            lockm_publish(d);
        } else {
            drum_kb[d] = drum_k[d] = (par[P_HITS] * par[b + DP_GHITS] + 50) / 100;
            drum_off[d] = drum_asel[d] = 0;
            drum_publish(d);
        }
        if (drum_pos[d] >= n)
            drum_pos[d] = 0;
    }
}

/* A bar: the patterns live. Vary (0..100) is how much. Each bar a track may turn one step, gain or lose a hit, or move its
 * accent, never far from where Hits and its own settings put it (and now and then it steps back); a ghost note, soft, may
 * land on an empty step for the bar. A drawn pattern is played as drawn (only the hand's looseness, in tick). Vary 0: nothing moves. */
static void drums_vary(void)
{
    const float v = (float)par[P_DVARY] * 0.01f;
    if (par[P_BMODE] == 2 && v > 0.0f && dfrand() < v * 0.35f)      /* the bass line turns a note over now and then (never the one) */
        bline[1 + dirand(bass_len() > 1 ? bass_len() - 1 : 1)] = (uint8_t)bass_role_pick(dfrand());
    const int lim = v > 0.7f ? 2 : 1;
    int d;
    for (d = 0; d < EN_NDRUM; d++) {
        const int n = en_drum_len[d];
        drum_ghost[d] = 0;                       /* last bar's ghosts are gone */
        if (v > 0.0f && par[P_DVARIETY] > 0 && !drums_custom() && dfrand() < v * (float)par[P_DVARIETY] * 0.005f)
            vsalt[d][dirand(16)]++;               /* one hit's variety turns over */
        if (v <= 0.0f || drums_custom() || !par[P_TRK(d, DP_MACH)] || !drum_pat[d])
            continue;                            /* (a drawn pattern is played as drawn) */
        if (drum_kb[d]) {
            if (dfrand() < v * 0.5f) {
                int r = dirand(6);
                if (r == 0 && (drum_k[d] != drum_kb[d] || drum_off[d])) {            /* back toward where it began */
                    if (drum_off[d])
                        drum_off[d] += drum_off[d] > 0 ? -1 : 1;
                    else
                        drum_k[d] += drum_k[d] < drum_kb[d] ? 1 : -1;
                } else if (r <= 2) {
                    const int o = drum_off[d] + (dfrand() < 0.5f ? 1 : -1);
                    if (o >= -lim - 1 && o <= lim + 1)
                        drum_off[d] = o;
                } else if (r <= 4) {
                    const int k = drum_k[d] + (dfrand() < 0.5f ? 1 : -1);
                    if (k >= drum_kb[d] - lim && k <= drum_kb[d] + lim && k >= 1 && k < n)
                        drum_k[d] = k;
                } else {
                    drum_asel[d] = dirand(popcount32(drum_pat[d]));
                }
                drum_publish(d);
            }
        }
        if (dfrand() < v * 0.6f) {                /* a ghost: one in a quiet corner of the bar (two when Vary is high) */
            int g = lim, tries = 6;
            while (g-- > 0 && tries-- > 0) {
                const int s = dirand(n);
                if (!(drum_pat[d] >> s & 1u) && !(drum_ghost[d] >> s & 1u))
                    drum_ghost[d] |= 1u << s;
                else
                    g++;
            }
        }
    }
}

/* a hit: the track's machine starts. Its settings are read now; a: colour or noise, b: shape or the filter, as each needs */
static void drum_fire_s(int d, float vel, int ref)   /* ref: LREF, whose locks are laid over the track's sound (0: the track's own) */
{
    drum_t *v = &drum[d];
    const int b = P_TRK(d, 0), ck = par[b + DP_CHOKES], slot = LREF_SLOT(ref), hit = LREF_HIT(ref);
    int sp[DP_TONE + 1], k, m, dec, tone, locked = 0;
    float colour, shape, dsec, f, drop;
    for (k = 0; k <= DP_TONE; k++)
        sp[k] = par[b + k];
    if (slot >= 0 && (lock_mask[d] >> slot & 1u)) {
        locked = 1;
        for (k = 0; k <= DP_TONE; k++) {
            const int lv = lock_get(d, slot, k);
            if (lv != LOCK_NONE)
                sp[k] = lv;
        }
    }
    if (hit >= 0 && par[P_DVARIETY] > 0 && !drums_custom() && sp[DP_MACH] != DM_OFF) {   /* the generator's variety, under the player's locks */
        const float dv = (float)par[P_DVARIETY] * 0.01f;
        if (sp[DP_MACH] != DM_NOISE && gen_gate(d, hit, GF_PITCH) && !(locked && lock_get(d, slot, DP_PITCH) != LOCK_NONE)) {
            const int deg = 1 + (int)(gen_u(d, hit, GF_PITCH) * dv * 2.99f);
            sp[DP_PITCH] = pool_walk(sp[DP_PITCH], gen_hash(d, hit, 40) & 1u ? deg : -deg);
        }
        if (gen_gate(d, hit, GF_VEL) && !(locked && lock_get(d, slot, LF_VEL) != LOCK_NONE))
            vel *= 1.0f - 0.5f * dv * gen_u(d, hit, GF_VEL);
        if (sp[DP_DECAY] > 0 && gen_gate(d, hit, GF_DECAY) && !(locked && lock_get(d, slot, DP_DECAY) != LOCK_NONE))
            sp[DP_DECAY] = (int)((float)sp[DP_DECAY] * (1.0f + dv * (gen_u(d, hit, GF_DECAY) - 0.4f)));
    }
    m = sp[DP_MACH], dec = sp[DP_DECAY], tone = sp[DP_TONE];
    colour = (float)sp[DP_COLOUR] / 100.0f, shape = (float)sp[DP_SHAPE] / 100.0f;
    dsec = dec < 0 ? hat_open : (float)dec / 1000.0f;        /* auto: the Hats knob's open hat */
    f = mtof((float)(sp[DP_PITCH] + (sp[DP_FOLLOW] ? chord_pcs[0] : 0)));
    drop = (float)sp[DP_SWEEP] / 10.0f;
    if (m == DM_OFF)
        return;
    v->mach = (uint8_t)m;
    v->glide = (float)sp[DP_SWEEPT] / 10000.0f;
    v->on = 1;
    v->amp = vel;
    v->att = 0.0f;
    v->adec = fm_expf(-6.9f / (dsec * EN_SR));
    switch (m) {
    case DM_KICK:                               /* thump: a sine falling to its note */
        v->inc = f * drop * (1.0f / EN_SR);
        v->inc_end = f * (1.0f / EN_SR);
        v->a = colour * vel;                    /* a click on the hit */
        v->b = shape;                           /* drive */
        v->idx = 1.0f;
        break;
    case DM_SNARE:                              /* a body and noise: a short tone and a hiss that dies sooner */
        v->ph = 0.0f;
        v->inc = f * drop * (1.0f / EN_SR);
        v->inc_end = f * (1.0f / EN_SR);
        v->namp = vel;
        v->ndec = fm_expf(-6.9f / (dsec * (1.0f - 0.75f * shape) * EN_SR));
        v->x1 = v->x2 = 0.0f;
        v->a = colour;
        v->b = 0.15f + 0.0070f * (float)(tone < 0 ? 50 : tone);
        break;
    case DM_METAL:                              /* a hat, a cymbal, a bell cluster: the metal and noise, high-passed */
        v->pmul = sp[DP_PITCH] == 60 ? 1.0f : fm_exp2f((float)(sp[DP_PITCH] - 60) * (1.0f / 12.0f));
        v->a = colour;
        v->b = shape;
        break;
    case DM_FM:                                 /* two sines, the second bending the first: a blip, a clave, a bell */
        v->ph = v->ph2 = 0.0f;
        v->inc = f * drop * (1.0f / EN_SR);
        v->inc_end = f * (1.0f / EN_SR);
        v->a = 0.5f + 4.0f * shape;             /* the modulator's ratio */
        v->b = colour * 8.0f;                   /* the index, falling with the sound */
        v->idx = v->b;
        break;
    case DM_TONE:                               /* a sine with a 2nd and 3rd harmonic: a pluck, a mallet, a tom */
        v->ph = 0.0f;
        v->inc = f * drop * (1.0f / EN_SR);
        v->inc_end = f * (1.0f / EN_SR);
        v->a = colour * 0.5f;
        v->b = shape * 0.35f;
        break;
    default:                                    /* noise through a band: a shaker, a clap (Shape: bursts) */
        v->x1 = v->x2 = 0.0f;
        v->a = 0.02f + 0.0085f * (float)(tone < 0 ? 50 : tone);
        v->b = 1.2f - 0.011f * (float)sp[DP_COLOUR];
        v->idx = vel;
        v->bleft = (uint8_t)(shape > 0.66f ? 2 : shape > 0.33f ? 1 : 0);
        v->bgap = 397;
        break;
    }
    if (ck > 0 && ck - 1 != d) {                /* it cuts another track short (a closed hat shuts the open one) */
        drum[ck - 1].adec = fm_expf(-6.9f / (choke_t * EN_SR));
        drum[ck - 1].ndec = drum[ck - 1].adec;
    }
    v->note = (uint8_t)(k = par[b + DP_NOTE] + sp[DP_PITCH] - par[b + DP_PITCH], k < 0 ? 0 : k > 127 ? 127 : k);   /* a locked pitch moves the MIDI note with it */
    en_drum_glow[d] = 1.0f;
    midi(0x99, v->note, (uint32_t)(vel * 100.0f));
    midi(0x89, v->note, 0);
}

static void drum_fire(int d, float vel) { drum_fire_s(d, vel, 0); }

static void drum_hit(int d, float vel, int off, int ref)  /* off: an off sixteenth, which Swing delays */
{
    int32_t w = off ? (int32_t)(swing * step_len) : 0;
    if (w > 0) {
        drum[d].wait = w;
        drum[d].pend = vel;
        drum[d].pstep = (int16_t)ref;
    } else {
        drum_fire_s(d, vel, ref);
    }
}

static int32_t drums_wait(void)                 /* samples to the next hit that waits; 0: none */
{
    int32_t m = 0;
    int d;
    for (d = 0; d < 3; d++)
        if (lrep[d].wait > 0 && (!m || lrep[d].wait < m))
            m = lrep[d].wait;
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (!m || drum[d].wait < m))
            m = drum[d].wait;
    for (d = 0; d < bq_n; d++)                   /* the bass: a note that waits, and the end of the one sounding */
        if (bq[d].wait > 0 && (!m || bq[d].wait < m))
            m = bq[d].wait;
    if (bass.glen > 0 && (!m || bass.glen < m))
        m = bass.glen;
    return m;
}

static void lrep_fire(int k)                    /* a repeat of a layer */
{
    lrep_t *r = &lrep[k];
    if (k == 0) {
        if (lb_l >= 0)
            bell_voice(lb_l, lb_n, r->vel, 0);
        r->vel = fm_clampf(r->vel + r->dv, 0.1f, 1.0f);
    } else {
        gate_t[k] = r->shut ? 0.04f : 1.0f;
        r->shut ^= 1u;
    }
}

static void drums_wait_step(int32_t k)          /* k samples went by: hits whose wait is over */
{
    int d;
    if (bass.glen > 0 && (bass.glen -= k) <= 0)   /* the bass: a gate that ends, then the notes that were waiting */
        bass_end();
    for (d = 0; d < bq_n;)
        if ((bq[d].wait -= k) <= 0) {
            const int note = bq[d].note;
            const float vel = bq[d].vel;
            const int32_t glen = bq[d].glen;
            int j;
            for (j = d + 1; j < bq_n; j++)
                bq[j - 1] = bq[j];
            bq_n--;
            bass_start(note, vel, glen);
        } else {
            d++;
        }
    for (d = 0; d < 3; d++)
        if (lrep[d].wait > 0 && (lrep[d].wait -= k) <= 0) {
            lrep[d].wait = 0;
            lrep_fire(d);
            if (lrep[d].left > 0) {
                lrep[d].left--;
                lrep[d].wait = lrep[d].gap;
            }
        }
    for (d = 0; d < EN_NDRUM; d++)
        if (drum[d].wait > 0 && (drum[d].wait -= k) <= 0) {
            drum[d].wait = 0;
            drum_fire_s(d, drum[d].pend, drum[d].pstep);
            if (stut_left[d] > 0) {              /* a stutter's next repeat */
                stut_left[d]--;
                stut_vel[d] = fm_clampf(stut_vel[d] + stut_dv[d], 0.1f, 1.0f);
                drum[d].wait = stut_gap[d];
                drum[d].pend = stut_vel[d];
            }
        }
}

static float stut_build(void)                   /* the stutter's build-up: 0.4 to 1 over Stutter build steps */
{
    return par[P_STBUILD] ? fm_minf(1.0f, 0.4f + 0.6f * (float)stut_t / (float)par[P_STBUILD]) : 1.0f;
}

static void stut_layers(void)                   /* a step: the bells, bass and pad that are on take the stutter, or leave it */
{
    int k;
    if (lb_age < 0xFFFFu)
        lb_age++;
    for (k = 0; k < 3; k++) {
        lrep_t *r = &lrep[k];
        const int on = k == 0 ? par[P_STBELLS] : k == 1 ? par[P_STBASS] : par[P_STPAD];
        int div;
        r->wait = 0;
        r->left = 0;
        if (k > 0)
            gate_t[k] = 1.0f;
        if (!stut_on || !on || (k == 0 && (lb_l < 0 || lb_age > 40u)))
            continue;
        if (dfrand() >= stut_lp[k] * 0.01f * (float)par[P_STDEPTH] * stut_build())
            continue;
        div = par[P_STRATE] ? 1 + par[P_STRATE] : 2 + dirand(1 + (int)(stut_t / 4u > 2u ? 2u : stut_t / 4u));
        r->gap = (int32_t)(step_len / (float)div);
        if (r->gap <= 0)
            continue;
        if (k == 0) {                            /* a hit now, then the repeats */
            const float sdv = 0.01f * (float)par[P_STSTEP];
            r->dv = dfrand() < 0.5f ? sdv : -sdv;
            r->vel = fm_clampf(lb_vel * (0.5f + 0.4f * dfrand()), 0.1f, 1.0f);
            lrep_fire(0);
            r->left = (int8_t)(div - 2);         /* (one is fired now) */
            r->wait = r->gap;
            if (div < 2)
                r->wait = 0;
        } else {                                 /* open now, then shut, open, ... */
            r->shut = 1;
            r->left = (int8_t)(div - 2);
            r->wait = r->gap;
        }
    }
}

/* the grid: one call a sixteenth (MIDI clock: 6 ticks) */
static uint32_t sixteenth;
/* The auto stutter: each period (Auto every, bars) it is planned once: it comes (Auto chance), lasts Auto length, and ends on the period's last
 * sixteenth, like a fill into the downbeat; Auto random moves where it starts, by up to that share of a bar, and varies its length by up to half.
 * It has its own random numbers, so the other generators play on as they were. */
static uint32_t auto_rng = 0x9E3779B9u, auto_id = 0xFFFFFFFFu;
static int auto_a = -1, auto_b = -1;             /* its first sixteenth and the one after its last, within the period (-1: not this time) */
static const uint8_t AUTO_LEN[6] = {1, 2, 4, 8, 16, 32};
static float auto_u(void) { return (float)(gen_next(&auto_rng) >> 8 & 0xFFFFu) * (1.0f / 65536.0f); }
static void auto_plan(int period)
{
    const float rnd = (float)par[P_ARAND] * 0.01f;
    int len, a;
    auto_a = auto_b = -1;
    if ((int)(auto_u() * 100.0f) >= par[P_ACHANCE])
        return;
    len = (int)((float)AUTO_LEN[(unsigned)par[P_ALEN] < 6u ? par[P_ALEN] : 2] * (1.0f + (auto_u() - 0.5f) * rnd) + 0.5f);
    len = len < 1 ? 1 : len > period ? period : len;
    a = period - len + (int)((auto_u() - 0.5f) * 2.0f * rnd * 16.0f);
    a = a < 0 ? 0 : a > period - 1 ? period - 1 : a;
    auto_a = a;
    auto_b = a + len > period ? period : a + len;
}
/* Drop-outs: each bar there is a chance that one of the chosen parts (Drop layers, Drop drums) drops out for a while, never more than half of them at once.
 * A layer drops through its mute gain, a drum track plays no hits (its tails ring on, and no notes go out). Its own random numbers, like the auto stutter. */
static uint8_t drop_on[9];                       /* the pad, bells, bass, then the six drum tracks: out now */
static int16_t drop_wait[9], drop_left[9];       /* sixteenths until it drops, and until it is back */
static uint32_t drop_rng = 0x2545F491u;
static const uint8_t DROP_LEN[5] = {8, 16, 32, 64, 128};
static void drop_clear(void)
{
    int i;
    for (i = 0; i < 9; i++)
        drop_on[i] = 0, drop_wait[i] = drop_left[i] = 0;
}
static float drop_u(void) { return (float)(gen_next(&drop_rng) >> 8 & 0xFFFFu) * (1.0f / 65536.0f); }
static void drop_tick(void)                      /* each sixteenth */
{
    const int mask = (par[P_DRLAY] & 7) | (par[P_DRDRM] & 63) << 3;
    int i, n = 0, act = 0;
    if (!par[P_DROP] || !mask) {
        drop_clear();
        return;
    }
    for (i = 0; i < 9; i++) {
        if (!(mask >> i & 1)) {
            drop_on[i] = 0, drop_wait[i] = drop_left[i] = 0;
            continue;
        }
        n++;
        if (drop_wait[i] > 0) {
            if (--drop_wait[i] == 0)
                drop_on[i] = 1;
        } else if (drop_on[i] && --drop_left[i] <= 0) {
            drop_on[i] = 0;
        }
        act += drop_on[i] || drop_wait[i] > 0;
    }
    if (!(sixteenth & 15u) && drop_u() * 100.0f < (float)par[P_DROP] && act < (n == 1 ? 1 : n / 2)) {
        int k = (int)(drop_u() * (float)(n - act)), len, wait;
        const float rnd = (float)par[P_DRRND] * 0.01f;
        for (i = 0; i < 9; i++)
            if ((mask >> i & 1) && !drop_on[i] && !drop_wait[i] && k-- == 0)
                break;
        if (i < 9) {
            len = (int)((float)DROP_LEN[(unsigned)par[P_DRLEN] < 5u ? par[P_DRLEN] : 2] * (1.0f + (drop_u() - 0.5f) * rnd) + 0.5f);
            wait = 4 * (int)(drop_u() * rnd * 3.99f);              /* onto a beat, up to three late */
            drop_left[i] = (int16_t)(len < 2 ? 2 : len);
            if (wait > 0)
                drop_wait[i] = (int16_t)wait;
            else
                drop_on[i] = 1;
        }
    }
}
static int layer_muted(int j) { return par[P_MPAD + j] || (j < 3 && drop_on[j]); }
static void auto_stop(void) { auto_id = 0xFFFFFFFFu; stut_auto = 0; stut_update(); }
static void auto_tick(void)                      /* each sixteenth, before the stutter's own work */
{
    int period, pos;
    uint32_t id;
    if (!par[P_ASTUT]) {
        if (stut_auto || auto_id != 0xFFFFFFFFu)
            auto_stop();
        return;
    }
    period = 16 * par[P_AEVERY];
    id = sixteenth / (uint32_t)period;
    pos = (int)(sixteenth % (uint32_t)period);
    if (id != auto_id) {                         /* a new period: the last one's stutter is over, and the next is planned */
        auto_id = id;
        stut_auto = 0;
        auto_plan(period);
    }
    if (!stut_auto && auto_a >= 0 && pos >= auto_a && pos < auto_b)
        stut_auto = 1;
    else if (stut_auto && pos >= auto_b)
        stut_auto = 0;
    stut_update();
}
static void tick(void)
{
    int d, l;
    const float pa = fm_clampf(1.0f + 1.3f * arcm, 0.3f, 1.15f);   /* the arc: the pulse fades (never out) */
    if ((sixteenth & 15u) == 0u && drums_custom()) {   /* drawn patterns play as drawn: no rests, no turns */
        pulse_rest = 0;
        en_pulse_rest = 0;
    } else if ((sixteenth & 15u) == 0u) {       /* a bar: Evolve's rests and turns */
        if (pulse_rest > 0)
            pulse_rest--;
        else if (frand() < evolve * (par[P_DRREST] == 15 ? 0.015f : 0.001f * (float)par[P_DRREST]))
            pulse_rest = 2 + irand(3);           /* a short breath: 2 to 4 bars */
        en_pulse_rest = (uint8_t)(pulse_rest > 0);
    }
    if ((sixteenth & 15u) == 0u)
        drums_vary();
    auto_tick();
    drop_tick();
    if (stut_on)
        stut_t++;
    stut_layers();
    if (enter_t < 0x40000000u)
        enter_t++;
    for (d = 0; d < EN_NDRUM; d++) {
        const float ge = enter_drum(d), pd = pa * ge;   /* a track comes in in its turn */
        const float jit = 0.1f + 0.003f * (float)par[P_DVARY];       /* the hand's looseness grows with Vary */
        if (stut_on && (par[P_STDRUMS] >> d & 1) && ge >= 0.02f && !par[P_DMUTE + d] && !drop_on[3 + d] && par[P_TRK(d, DP_MACH)] && drum[d].wait <= 0 &&
            drum_own_left[d] <= 0 && dfrand() < stut_p[d] * 0.01f * (float)par[P_STDEPTH] * stut_build()) {
            /* the stutter takes this step: a hit now and 1 to 3 repeats (halves, thirds or quarters of the step), louder or softer */
            const int div = par[P_STRATE] ? 1 + par[P_STRATE] : 2 + dirand(1 + (int)(stut_t / 4u > 2u ? 2u : stut_t / 4u));
            const float sdv = 0.01f * (float)par[P_STSTEP];
            const float v0 = (0.5f + 0.4f * dfrand()) * pd;
            {
                const int sps = drum_pos[d], sh = drums_custom() ? -1 : hit_idx[d][sps];
                const int sref = LREF(!drums_custom() && par[P_LKFOLLOW] ? sh : sps, sh);
                drum_fire_s(d, v0, sref);
                drum[d].pstep = (int16_t)sref;
            }
            stut_left[d] = (int8_t)(div - 1);
            stut_gap[d] = (int32_t)(step_len / (float)div);
            stut_dv[d] = dfrand() < 0.5f ? sdv : -sdv;
            stut_vel[d] = v0;
            if (stut_gap[d] > 0) {
                drum[d].wait = stut_gap[d];
                drum[d].pend = fm_clampf(v0 + stut_dv[d], 0.1f, 1.0f);
                stut_vel[d] = drum[d].pend;
            } else {
                stut_left[d] = 0;
            }
        } else if (!pulse_rest && ge >= 0.02f && !par[P_DMUTE + d] && !drop_on[3 + d] && par[P_TRK(d, DP_MACH)] && drum_own_left[d] <= 0) {
            const int ps = drum_pos[d], gen = !drums_custom(), hit = gen ? hit_idx[d][ps] : -1;
            const int ks = gen && par[P_LKFOLLOW] ? hit : ps;      /* the lock's step: the slot, or (generated, Lock follow) the hit's number */
            const int ref = LREF(ks, hit);
            if (drum_pat[d] >> ps & 1u) {
                float base = drum_acc[d] >> ps & 1u ? 0.95f : 0.6f;
                int prob = 100, plock = 0;
                if (ks >= 0 && (lock_mask[d] >> ks & 1u)) {      /* the step's locks: its own velocity, and the chance it plays */
                    const int lv = lock_get(d, ks, LF_VEL), lp = lock_get(d, ks, LF_PROB);
                    if (lv != LOCK_NONE)
                        base = (float)lv * 0.01f;
                    if (lp != LOCK_NONE)
                        prob = lp, plock = 1;
                }
                if (!plock && hit >= 0 && par[P_DVARIETY] > 0 && gen_gate(d, hit, GF_PROB))   /* the generator's: a hit that sometimes sits out */
                    prob = 100 - (int)(50.0f * (float)par[P_DVARIETY] * 0.01f * gen_u(d, hit, GF_PROB));
                if (prob >= 100 || dfrand() * 100.0f < (float)prob)
                    drum_hit(d, (base + jit * frand()) * pd, (int)(sixteenth & 1u), ref);
            } else if (drum_ghost[d] >> ps & 1u) {
                drum_hit(d, (0.22f + 0.12f * dfrand()) * pd, (int)(sixteenth & 1u), 0);
            }
        }
        en_drum_pos[d] = drum_pos[d];
        if (++drum_pos[d] >= en_drum_len[d])
            drum_pos[d] = 0;
    }
    if ((sixteenth & 3u) == 0u) {               /* the loops step in quarter notes */
        for (l = 0; l < EN_NLOOP; l++) {
            int s = loop_pos[l];
            if (loop_note[l][s] >= 0 && !loop_rest[l] && !OWN_PLAY(1))
                bell_ring(l, s);
            en_loop_pos[l] = (uint8_t)s;
            if (++loop_pos[l] >= EN_LOOP_LEN[l]) {
                loop_pos[l] = 0;
                loop_pass(l);
            }
        }
    }
    if ((sixteenth & 15u) == 0u && change_pending && !en_frozen) {   /* chords move on the bar */
        change_pending = 0;
        chord_change();
    }
    sixteenth++;
    en_bars = sixteenth;
}

/* ------------------------------------------------- reverb: Dattorro's plate --- */
/* J. Dattorro, "Effect Design, Part 1", JAES 1997 (as in FoMni): a predelay, four input diffusers,
 * then a figure-eight tank of two halves, each a modulated allpass, a delay, a damping lowpass, an
 * allpass and a delay, feeding the other half. Stereo out from seven taps a side. The paper's lengths
 * are for 29761 Hz; DS() scales them to 44.1 kHz. */
#define DS(n) (((n) * 14818 + 5000) / 10000)          /* 44100 / 29761 */
#define PRE_N 1323                                   /* 30 ms */
#define EXC DS(16)
enum { L_PRE, L_IN1, L_IN2, L_IN3, L_IN4, L_APL, L_D1L, L_AP2L, L_D2L, L_APR, L_D1R, L_AP2R, L_D2R, L_N };
static const int DL_LEN[L_N] = {PRE_N, DS(142), DS(107), DS(379), DS(277), DS(672) + EXC + 2, DS(4453), DS(1800),
                                DS(3720), DS(908) + EXC + 2, DS(4217), DS(2656), DS(3163)};
#define DL_TOTAL (PRE_N + DS(142) + DS(107) + DS(379) + DS(277) + DS(672) + DS(4453) + DS(1800) + DS(3720) + DS(908) + \
                  DS(4217) + DS(2656) + DS(3163) + 2 * (EXC + 2))
static float pl_buf[DL_TOTAL] EN_POOL;
typedef struct {
    float *b;
    int n, i;
} dl_t;
static dl_t dl[L_N];
static float pl_bw, pl_damp_l, pl_damp_r, pl_decay = 0.5f, pl_decay_t = 0.5f, pl_dd2 = 0.5f, lfo_s, lfo_c = 1.0f;

static inline float tap(const dl_t *d, int k)
{
    int j = d->i - k;
    return d->b[j < 0 ? j + d->n : j];
}
static inline void push(dl_t *d, float x)
{
    d->b[d->i] = x;
    if (++d->i >= d->n)
        d->i = 0;
}
static inline float allpass(dl_t *d, int len, float x, float g)
{
    float z = tap(d, len), v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}
static inline float allpass_mod(dl_t *d, float len, float x, float g)
{
    int k = (int)len;
    float f = len - (float)k, z = tap(d, k) + (tap(d, k + 1) - tap(d, k)) * f, v = x - g * z;
    push(d, fm_flush(v));
    return z + g * v;
}

static inline void reverb(float in, float *ol, float *or_)
{
    float x, a, b, fb_l = tap(&dl[L_D2R], DS(3163)), fb_r = tap(&dl[L_D2L], DS(3720));
    push(&dl[L_PRE], in);
    x = tap(&dl[L_PRE], PRE_N);
    pl_bw += plate_bw * (x - pl_bw);
    x = allpass(&dl[L_IN1], DS(142), pl_bw, 0.75f);
    x = allpass(&dl[L_IN2], DS(107), x, 0.75f);
    x = allpass(&dl[L_IN3], DS(379), x, 0.625f);
    x = allpass(&dl[L_IN4], DS(277), x, 0.625f);
    {
        float s = lfo_s + 0.0001f * lfo_c, c = lfo_c - 0.0001f * s;
        lfo_s = s;
        lfo_c = c;
    }
    a = allpass_mod(&dl[L_APL], (float)DS(672) + (float)EXC * plate_mod * lfo_s, x + pl_decay * fb_l, -0.7f);
    push(&dl[L_D1L], a);
    b = tap(&dl[L_D1L], DS(4453));
    pl_damp_l += plate_damp * (b - pl_damp_l);
    b = allpass(&dl[L_AP2L], DS(1800), pl_damp_l * pl_decay, pl_dd2);
    push(&dl[L_D2L], b);
    a = allpass_mod(&dl[L_APR], (float)DS(908) + (float)EXC * plate_mod * lfo_c, x + pl_decay * fb_r, -0.7f);
    push(&dl[L_D1R], a);
    b = tap(&dl[L_D1R], DS(4217));
    pl_damp_r += plate_damp * (b - pl_damp_r);
    b = allpass(&dl[L_AP2R], DS(2656), pl_damp_r * pl_decay, pl_dd2);
    push(&dl[L_D2R], b);
    *ol = 0.6f * (tap(&dl[L_D1R], DS(266)) + tap(&dl[L_D1R], DS(2974)) - tap(&dl[L_AP2R], DS(1913)) +
                  tap(&dl[L_D2R], DS(1996)) - tap(&dl[L_D1L], DS(1990)) - tap(&dl[L_AP2L], DS(187)) -
                  tap(&dl[L_D2L], DS(1066)));
    *or_ = 0.6f * (tap(&dl[L_D1L], DS(353)) + tap(&dl[L_D1L], DS(3627)) - tap(&dl[L_AP2L], DS(1228)) +
                   tap(&dl[L_D2L], DS(2673)) - tap(&dl[L_D1R], DS(2111)) - tap(&dl[L_AP2R], DS(335)) -
                   tap(&dl[L_D2R], DS(121)));
}

static void plate_init(void)
{
    float *p = pl_buf;
    int k, i;
    for (k = 0; k < L_N; k++) {
        dl[k].b = p;
        dl[k].n = DL_LEN[k];
        dl[k].i = 0;
        p += DL_LEN[k];
    }
    for (i = 0; i < DL_TOTAL; i++)
        pl_buf[i] = 0.0f;
    pl_bw = pl_damp_l = pl_damp_r = 0.0f;
    lfo_s = 0.0f;
    lfo_c = 1.0f;
}

/* ------------------------------------------------- echo: tape and Echoplex --- */
/* After Discreet Music's chain: an Echoplex (a short, smearing echo, ~160 ms, fed back) and a tape loop
 * (long: up to ~5.6 s, synced to the tempo), each repeat a little darker and thinner, with a little
 * wow. The tape runs at a quarter rate (11 kHz, 16-bit, mono): it loses its highs anyway. Two heads:
 * the first plays the loop's length, the second a part of it (3/4 at first). With Motion the echo
 * evolves: each head wanders across the field, the feedback leans now on one head, now on the other
 * (the repeats fall in changing patterns, left and right), and now and then the second head slides to
 * another part of the loop, as a head moved by hand (the repeats bend a little in pitch on the way).
 * The Echoplex has a second tap, for the right. */
#define TAPE_N 62000                             /* 5.6 s at 11.025 kHz */
#define TAPE_SR 11025.0f
static int16_t tape[TAPE_N] EN_POOL;
static int tape_w, tape_ph;
static float tape_acc, tape_lp, tape_hp, tape_p1, tape_p2, tape_c1, tape_c2;
static const float HEAD2[5] = {0.75f, 0.6667f, 0.625f, 0.5f, 0.375f};   /* the second head's parts */
static float head2 = 0.75f, head2_t = 0.75f, head2_v;   /* its place (of the loop), target, speed */
static float fb_lean;                            /* 0..1: how much of the feedback is the second head's */
static float hg[4] = {1.0f, 0.0f, 0.0f, 1.0f};   /* the heads' pan gains: 1 left, 1 right, 2 left, 2 right */
static uint32_t head_left;                       /* samples until the second head may move */
#define PLEX_N 7100                              /* 160 ms at 44.1 kHz */
#define PLEX_TAP 2700                            /* the right's tap: ~100 ms */
static int16_t plex[PLEX_N];
static int plex_w;
static float plex_lp, plex_lp2;

static inline float tape_read(float d)           /* d quarter-rate samples ago */
{
    int k = (int)d, i0, i1;
    float f = d - (float)k, a, c;
    i0 = tape_w - k;
    i1 = i0 - 1;
    if (i0 < 0)
        i0 += TAPE_N;
    if (i1 < 0)
        i1 += TAPE_N;
    a = (float)tape[i0];
    c = (float)tape[i1];
    return (a + (c - a) * f) * (1.0f / 12000.0f);
}
static inline int16_t s16(float x)
{
    x *= 12000.0f;
    return (int16_t)(x > 32767.0f ? 32767.0f : x < -32767.0f ? -32767.0f : x);
}

static void echo_time(void)
{
    int i = par[P_ETIME];
    float beat, t;
    if (par[P_TEMPO] <= 0)
        return;                                  /* not yet (en_init applies in order) */
    beat = 60.0f / (float)par[P_TEMPO];
    t = ETIME_BEATS[i] * beat;
    while (t * TAPE_SR > (float)(TAPE_N - 8) && i > 0)
        t = ETIME_BEATS[--i] * beat;             /* too long for the tape: the next shorter */
    if (t * TAPE_SR > (float)(TAPE_N - 8))
        t = (float)(TAPE_N - 8) / TAPE_SR;
    echo_len_t = t * TAPE_SR;
    if (echo_len <= 0.0f)
        echo_len = echo_len_t;
}

/* once a chunk: where the heads sit in the field, how the feedback leans, the second head's slide */
static void heads_step(uint32_t n)
{
    float p, want, vmax;
    int i;
    for (i = 0; i < 2; i++) {
        p = fm_clampf((i ? 0.7f : -0.7f) + 0.9f * motion * mod[6 + i].v, -1.0f, 1.0f);
        p = (p + 1.0f) * (FM_PI / 4.0f);
        hg[2 * i] = fm_cosf(p);
        hg[2 * i + 1] = fm_sinf(p);
    }
    fb_lean = 0.25f * motion * (1.0f + mod[8].v);
    if (head_left <= n) {
        head_left = (uint32_t)((20.0f + 40.0f * frand()) * EN_SR);
        if (en_playing && !en_frozen && frand() < motion)
            head2_t = HEAD2[(int)(frand() * 4.999f)];
    } else {
        head_left -= n;
    }
    /* its speed (a part of the loop per tape sample): at most a bend of ~14 cents, easing in and out */
    vmax = 0.008f / fm_maxf(echo_len, 100.0f);
    want = fm_clampf((head2_t - head2) * (1.0f / (2.0f * TAPE_SR)), -vmax, vmax);
    head2_v += (want - head2_v) * fm_minf((float)n * (1.0f / EN_SR), 1.0f);
}

/* one sample of both: the input (a mono send) to the tape's heads (el, er) and the Echoplex (xl, xr) */
static inline void echoes(float in, float *el, float *er, float *xl, float *xr)
{
    float y = (float)plex[plex_w] * (1.0f / 12000.0f);         /* the Echoplex: 160 ms, fed back, darker */
    int t = plex_w - PLEX_TAP;
    plex_lp += plex_tone * (y - plex_lp);
    plex_lp2 += plex_tone * ((float)plex[t < 0 ? t + PLEX_N : t] * (1.0f / 12000.0f) - plex_lp2);
    plex[plex_w] = s16(in + plex_fb * plex_lp);
    if (++plex_w >= PLEX_N)
        plex_w = 0;
    *xl = plex_lp;
    *xr = plex_lp2;
    tape_acc += in + 0.3f * plex_lp;
    if (++tape_ph >= 4) {                        /* the tape, a quarter of the time */
        float d, h1, h2, fb;
        tape_ph = 0;
        echo_len += (echo_len_t - echo_len) * 0.001f;
        head2 += head2_v;
        d = echo_len * (1.0f + wow * motion * mod[5].v);   /* wow */
        if (d > (float)(TAPE_N - 4))
            d = (float)(TAPE_N - 4);
        h1 = tape_read(d);
        h2 = tape_read(d * head2);
        tape_lp += tape_tone * (h1 + fb_lean * (h2 - h1) - tape_lp);   /* each time round: darker, thinner */
        tape_hp += tape_low * (tape_lp - tape_hp);
        fb = tape_lp - tape_hp;
        if (++tape_w >= TAPE_N)
            tape_w = 0;
        tape[tape_w] = s16(tape_acc * 0.25f + echo_fb * fb);
        tape_acc = 0.0f;
        tape_p1 = tape_c1;
        tape_p2 = tape_c2;
        tape_c1 = h1;
        tape_c2 = h2;
    }
    {   /* between the tape's samples: a line from the last to the next; then to the field */
        float f = (float)tape_ph * 0.25f;
        float h1 = tape_p1 + (tape_c1 - tape_p1) * f, h2 = tape_p2 + (tape_c2 - tape_p2) * f;
        *el = hg[0] * h1 + hg[2] * h2;
        *er = hg[1] * h1 + hg[3] * h2;
    }
}

/* ------------------------------------------------------------ parameters --- */
static int pulse;
static uint32_t ext_age;

static void tempo_set(void)
{
    if (en_ext && ck_stamped && ck_spt > 0.0f)
        return;                                  /* the clock's tempo, not the panel's */
    step_len = EN_SR * 60.0f / ((float)par[P_TEMPO] * 4.0f);
}

/* Size sets the plate's decay and the tape's feedback unless the player has set either of its own (-1 follows Size) */
static void size_follow(void)
{
    const float v = (float)par[P_SIZE];
    pl_decay_t = par[P_PDECAY] < 0 ? 0.6f + 0.375f * v * 0.01f             /* to 0.975: a long hall */
                                   : (float)(par[P_PDECAY] > 300 ? par[P_PDECAY] : 300) / 1000.0f;
    echo_fb = par[P_EFB] < 0 ? 0.5f + 0.32f * v * 0.01f : (float)par[P_EFB] * 0.01f;
}

static void dfx_set(int d);
static void apply(int p, int v)
{
    const en_param_t *pi = &PARAMS[p];
    if (v < pi->lo)
        v = pi->lo;
    if (v > pi->hi)
        v = pi->hi;
    par[p] = (int16_t)v;
    switch (p) {
    case P_STUTTER: stut_held = (uint8_t)(v != 0); stutter_set(stut_held || stut_auto); break;
    case P_DFX ... P_DFX_END: dfx_set((p - P_DFX) / 2); break;
    case P_PAD: pad_vol = (float)(v * v) * 0.0001f; break;
    case P_BELLS: bell_vol = (float)(v * v) * 0.0001f; break;
    case P_BASS: bass_vol = (float)(v * v) * 0.0001f; break;
    case P_PULSE: pulse_vol = (float)(v * v) * 0.0001f; break;
    case P_HITS:
    case P_DMODE: drums_pattern(); break;
    case P_BMODE:
        bass_end();
        bq_n = 0;
        bass_ai = 0;
        if (nsteps && !v)
            bass_to(bass_pc);                    /* back to the drone: it takes its note again */
        else if (v)
            bass_pattern_make();
        break;
    case P_BDENS:
    case P_BSTEPS:
    case P_BROT:
    case P_BLEAP:
    case P_DSEED: bass_pattern_make(); break;
    case P_LKFOLLOW: {
        int d;
        for (d = 0; d < EN_NDRUM; d++)
            lockm_publish(d);
        break;
    }
    case P_BASSOCT:
        if (nsteps)
            bass_to(bass.midi_note % 12);
        break;
    case P_GLIDE: glide_k = 1.0f / ((0.02f + 0.012f * (float)v) * EN_SR); break;   /* 20 ms .. 1.2 s */
    case P_SWING: swing = (float)v * 0.005f; break;      /* the off sixteenths up to half a step late */
    case P_HATS:
        hat_f = 0.55f + 0.0070f * (float)v;               /* the high-pass: ~4 kHz dark .. ~10 kHz bright */
        hat_open = 0.6f - 0.0035f * (float)v;             /* the open hat: long and soft .. short and crisp */
        {
            int d;
            for (d = 0; d < EN_NDRUM; d++)
                drum_cfg(d);
        }
        break;
    case P_DRIFT:
        if (drift_total > 0.0f) {                /* keep the progress, at the new pace */
            float frac = drift_left / drift_total;
            drift_total = drift_secs(v) * EN_SR;
            drift_left = frac * drift_total;
        }
        break;
    case P_ECHO: echo_send = (float)(v * v) * 0.0001f; break;
    case P_ETIME: echo_time(); break;
    case P_REVERB: rev_send = (float)(v * v) * 0.0001f; break;
    case P_SIZE:
        size_follow();
        break;
    case P_EFB:
    case P_PDECAY: size_follow(); break;
    case P_BRIGHT: bright = (float)v; break;
    case P_SWELL: swell = (float)v; break;
    case P_EVOLVE: evolve = (float)v * 0.01f; break;
    case P_BTONE: btone = (float)v * 0.01f; break;
    case P_PADTONE: pad_handoff(); break;        /* the voices cross over as they did for a new key */
    case P_MOTION: motion = (float)v * 0.01f; break;
    case P_BOCT:                                 /* let it be heard now: a bell from the first loop */
        if (en_playing && nsteps) {
            int l, k;
            for (l = 0; l < EN_NLOOP; l++)
                for (k = 0; k < EN_LOOP_LEN[l]; k++)
                    if (loop_note[l][k] >= 0) {
                        bell_ring(l, k);
                        return;
                    }
        }
        break;
    case P_CHOKE: choke_t = (float)v / 1000.0f; break;
    case P_BFUND: bass_f = (float)v / 100.0f; break;
    case P_BSUB: bass_s = (float)v / 100.0f; break;
    case P_BHARM: bass_h = (float)v / 100.0f; break;
    case P_BATK: bass_atk = 1.0f / ((float)v / 1000.0f * EN_SR); break;
    case P_BREL: bass_rel = 1.0f / ((float)v / 1000.0f * EN_SR); break;
    case P_BVERB: bass_rv = (float)v / 100.0f; break;
    case P_PDAMP: plate_damp = (float)v / 100.0f; break;
    case P_PBW: plate_bw = (float)v / 100.0f; break;
    case P_PMOD: plate_mod = (float)v / 100.0f; break;
    case P_XFB: plex_fb = (float)v / 100.0f; break;
    case P_XTONE: plex_tone = (float)v / 100.0f; break;
    case P_TTONE: tape_tone = (float)v / 100.0f; break;
    case P_TLOW: tape_low = (float)v / 100.0f; break;
    case P_WOW: wow = (float)v / 1000.0f; break;
    case P_ETOREV: e_to_rev = (float)v / 100.0f; break;
    case P_ERET: e_ret = (float)v / 100.0f; break;
    case P_XRET: x_ret = (float)v / 100.0f; break;
    case P_RRET: r_ret = (float)v / 100.0f; break;
    case P_DRIVE: drive = (float)v / 100.0f; break;
    case P_BIDX0: bell_idx0 = (float)v / 100.0f; break;
    case P_BIDXMAX: bell_idxmax = (float)v / 10.0f; break;
    case P_BIDEC0: bell_dec0 = (float)v / 1000.0f; break;
    case P_BIDECSP: bell_decsp = (float)v / 1000.0f; break;
    case P_BRING: bell_k = ((float)v / 10.0f) / 4.2f; break;
    case P_BTILT: bell_tilt = (float)v / 1000.0f; break;
    case P_BSTRK0: bell_strk0 = (float)v / 10000.0f; break;
    case P_BSTRK1: bell_strk1 = (float)v / 10000.0f; break;
    case P_BOCTCH: bell_octch = (float)v / 100.0f; break;
    case P_BHUM: bell_hum = v * 10; break;
    case P_PRISE:
    case P_PHANG:
    case P_PFALL: breath_set(); break;
    case P_PBREATH: pad_breath = (float)v / 10.0f; break;
    case P_PQ1: pad_q1 = (float)v / 100.0f; break;
    case P_PQ2: pad_q2 = (float)v / 100.0f; break;
    case P_PF2MIX: pad_f2 = (float)v / 100.0f; break;
    case P_PBODY: pad_body = (float)v / 100.0f; break;
    case P_PTRI: w_tri = (float)v / 100.0f; break;
    case P_PSAW: w_saw = (float)v / 100.0f; break;
    case P_PSINE: w_sine = (float)v / 100.0f; break;
    case P_RIDX0: rh_i0 = (float)v / 100.0f; break;
    case P_RIDXB: rh_ib = (float)v / 100.0f; break;
    case P_RIDXS: rh_is = (float)v / 100.0f; break;
    case P_RH2: rh_h2 = (float)v / 100.0f; break;
    case P_PCUT: pad_cut = (float)v; break;
    case P_PSPREAD:
        pad_spread = (float)v / 100.0f;
        {
            int i;
            for (i = 0; i < EN_NPAD; i++)
                pad[i].pan = PAD_PAN[i] * pad_spread;
        }
        break;
    case P_PLO:
    case P_PHI:
        if (nsteps) {
            pad_retarget();
            pad_handoff();
        }
        break;
    case P_GBREST: rest_bass = (float)v / 100.0f; break;
    case P_GLREST: rest_loop = (float)v / 100.0f; break;
    case P_ARCT: arc_k = 1.0f / ((float)v * EN_SR); break;
    case P_TUNE: tunefac = fm_exp2f((float)v * (1.0f / 1200.0f)); break;
    case P_TEMPO:
        tempo_set();
        echo_time();
        break;
    case P_ROOT:
        if (nsteps) {
            pad_retarget();
            pad_handoff();
            bass_to(chord_pcs[0]);
        }
        break;
    case P_MIDI:
        if (!v)
            en_midi_out(0xB0, 123, 0);
        break;
    default:
        if (p >= P_CW0 && p < P_CW0 + 7)
            move_w[p - P_CW0] = (float)v / 10.0f;
        else if (p >= P_LPAN0 && p < P_LPAN0 + EN_NLOOP)
            loop_pan[p - P_LPAN0] = (float)v / 100.0f;
        else if (p >= P_LREG0 && p < P_LREG0 + EN_NLOOP)
            loop_base[p - P_LREG0] = (uint8_t)v;
        else if (p >= P_LIDX0 && p < P_LIDX0 + EN_NLOOP)
            loop_idx[p - P_LIDX0] = (float)v / 100.0f;
        else if (p >= P_LDEC0 && p < P_LDEC0 + EN_NLOOP)
            loop_dec[p - P_LDEC0] = (float)v / 100.0f;
        else if (p >= P_LRAT0 && p < P_LRAT0 + EN_NLOOP)
            loop_rat[p - P_LRAT0] = (int8_t)v;
        else if (p >= P_RAT0 && p < P_RAT0 + 5)
            ratio[p - P_RAT0] = (float)v / 100.0f;
        else if (p >= P_DTRK && p <= P_DEND) {
            drum_cfg((p - P_DTRK) / DP_N);
            if ((p - P_DTRK) % DP_N >= DP_HLO)
                drums_pattern();
        }
        break;
    }
}

static void pool_set(uint32_t p)
{
    pool = (p | 1u) & 0xFFFu;
    scale_set();
    if (deg >= nsteps)
        deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(chord_pcs[0]);
}

static void regrow(void)                        /* a new piece: fresh loops, home chord, patterns home */
{
    int l;
    for (l = 0; l < EN_NLOOP; l++) {
        loop_regrow(l);
        loop_rest[l] = 0;
    }
    deg = 0;
    pad_retarget();
    pad_handoff();
    bass_to(chord_pcs[0]);
    bass.rest = 0;
    pulse_rest = 0;
    en_pulse_rest = 0;
    enter_t = 0;                                 /* the new piece comes in gradually */
    drums_pattern();
    drift_reset();
    change_pending = 0;
}

static void notes_off(void)
{
    int i;
    for (i = 0; i < 4; i++)
        en_midi_out(0xB0 | (uint32_t)i, 123, 0);
    en_midi_out(0xB9, 123, 0);
}

static void quiet(void)
{
    int i;
    for (i = 0; i < NBELL; i++)
        bell[i].on = 0;
    for (i = 0; i < EN_NDRUM; i++)
        drum[i].on = 0, drum[i].wait = 0;
    for (i = 0; i < EN_NPAD; i++)
        pad[i].amp = 0.0f;
    bass.amp = 0.0f;
    notes_off();
}

void en_init(void)
{
    int i;
    for (i = 0; i <= SN; i++)
        sint[i] = fm_sinf((float)i * (FM_TWO_PI / (float)SN));
    plate_init();
    for (i = 0; i < TAPE_N; i++)
        tape[i] = 0;
    for (i = 0; i < PLEX_N; i++)
        plex[i] = 0;
    tape_w = plex_w = tape_ph = 0;
    head2 = head2_t = 0.75f;
    head2_v = 0.0f;
    echo_len = 0.0f;
    q_r = q_w = 0;
    en_playing = 0;                              /* (a start from nothing: the simulator's reboot keeps RAM) */
    for (i = 0; i < NMOD; i++) {
        mod[i].v = mod[i].tgt = 0.0f;
        mod[i].left = 0;
    }
    for (i = 0; i < EN_NPAD; i++) {
        pad[i].note = pad[i].target = (float)(50 + 7 * i);
        pad[i].pan = PAD_PAN[i] * pad_spread;
        pad[i].amp = 0.0f;
        pad[i].ph[0] = 0.0f;
        pad[i].ph[1] = 0.37f;
        pad[i].vib = 0.3f * (float)i;
        pad[i].vph = 0.2f * (float)i;
        pad[i].midi_note = 0;
        pad[i].hf = 1.0f;
        pad[i].hand = 0;
    }
    arcm = 0.0f;
    pad_gain = 0.0f;
    for (i = 0; i < P_NPARAMS; i++)
        apply(i, PARAMS[i].def);
    pool_set(EN_MODE_POOL[par[P_MODE]]);
    for (i = 0; i < EN_NPAD; i++)
        pad[i].note = pad[i].target;
    bass.note = bass.target;
    for (i = 0; i < EN_NLOOP; i++) {
        loop_pos[i] = 0;
        loop_regrow(i);
    }
    drums_pattern();
    drift_reset();
    pl_decay = pl_decay_t;
}

/* ------------------------------------------------------------ transport --- */
/* ----------------------------------------------------- the bass, sequenced --- */
/* Bass mode 1 Arp (the chord's tones in turn), 2 Pattern (a line of 16 steps made from the seed, over the chord), 3 Pulse (the root on a rhythm).
 * A step of the Rate (a quarter, an eighth, an eighth triplet, a sixteenth) decides a note (bass_event); Timing, Swing, Gate and Wander
 * humanise it. The note waits in bq if it is late, then starts (bass_start) and ends when its gate does (bass_end). Drone (0) is the old bass. */
enum { BR_ROOT, BR_FIFTH, BR_OCT, BR_THIRD, BR_PASS, BR_LOW, BR_N };
static const uint8_t BASS_PER[4] = {24, 12, 8, 6};    /* the Rate in clock pulses */
static int bass_base(int pc) { return 36 + pc % 12 + 12 * par[P_BASSOCT]; }
static int bass_role_pick(float u)               /* a role by weight: the root most, then the fifth, octave, third, a scale step, the low root.
                                                  * Leap 50 is .30 .22 .15 .13 .10 .10; 0 keeps to the root, 100 leaves it only a tenth */
{
    const float L = (float)par[P_BLEAP], root = L <= 50.0f ? 1.0f - 0.014f * L : 0.30f - 0.004f * (L - 50.0f), rest = (1.0f - root) * (1.0f / 0.70f);
    return u < root ? BR_ROOT : u < root + rest * 0.22f ? BR_FIFTH : u < root + rest * 0.37f ? BR_OCT : u < root + rest * 0.50f ? BR_THIRD : u < root + rest * 0.60f ? BR_PASS : BR_LOW;
}
static int bass_len(void) { return par[P_BMODE] >= 2 ? par[P_BSTEPS] : 16; }   /* the line's steps: Pattern and Pulse (the arp has no line) */
static void bass_pattern_make(void)              /* from the seed: the rhythm (Euclid, Density) and the notes; the root on the one */
{
    uint32_t st = (uint32_t)(uint16_t)par[P_DSEED] * 2246822519u ^ 0xB5297A4Du;
    const int n = par[P_BSTEPS] < 1 ? 1 : par[P_BSTEPS];
    int k = (n * par[P_BDENS] + 50) / 100, i;
    brhy = k > 0 ? en_euclid(k > n ? n : k, n, par[P_BROT] % n) : 0u;
    for (i = 0; i < 16; i++)
        bline[i] = (uint8_t)(i == 0 ? BR_ROOT : bass_role_pick((float)(gen_next(&st) & 1023u) * (1.0f / 1024.0f)));
}
static void bass_end(void)
{
    bass.gate = 0;
    bass.glen = 0;
    if (bass.midi_on) {
        midi(0x82, bass.midi_note, 0);
        bass.midi_on = 0;
    }
}
static void bass_start(int note, float vel, int32_t glen)
{
    if (bass.midi_on)
        midi(0x82, bass.midi_note, 0);           /* (a note held into this one: the one before ends) */
    if (!bass.gate)
        bass.note = (float)note;                 /* separate notes do not slide: only a held one (a full Gate) glides on */
    bass.target = (float)note;
    bass.gate = 1;
    bass.vel = vel;
    bass.glen = glen;
    bass.midi_note = (uint8_t)note;
    bass.midi_on = 1;
    midi(0x92, (uint32_t)note, (uint32_t)(40.0f + 80.0f * vel));
}
static int bass_pick(int i, int *ok)             /* the note of event i (and whether there is one) */
{
    const int root = OWN_GUIDE(2) ? bass_pc : chord_pcs[0] % 12, b0 = bass_base(root), mode = par[P_BMODE], st = i % bass_len();
    *ok = 1;
    if (mode == 1) {                             /* arp: the chord's tones from the root up, over Range octaves */
        int ivl[4], n = chord_nt > 4 ? 4 : chord_nt, j, L, idx, cyc;
        for (j = 0; j < n; j++) {
            int x = (chord_pcs[j] - root + 12) % 12, q = j;
            while (q > 0 && ivl[q - 1] > x)
                ivl[q] = ivl[q - 1], q--;
            ivl[q] = x;
        }
        if (n < 1)
            n = 1, ivl[0] = 0;
        L = n * par[P_BRANGE];
        cyc = L > 1 ? 2 * L - 2 : 1;
        idx = par[P_BSHAPE] == 0 ? bass_ai % L : par[P_BSHAPE] == 1 ? L - 1 - bass_ai % L : par[P_BSHAPE] == 2 ? (bass_ai % cyc < L ? bass_ai % cyc : cyc - bass_ai % cyc) : dirand(L);
        bass_ai++;
        return b0 + ivl[idx % n] + 12 * (idx / n);
    }
    if (!(brhy >> st & 1u)) {
        *ok = 0;
        return b0;
    }
    if (mode == 3)                               /* pulse: the root, now and then up an octave */
        return dfrand() < 0.0024f * (float)par[P_BLEAP] ? b0 + 12 : b0;
    switch (bline[st]) {                         /* pattern: the step's role over the chord of now */
    case BR_FIFTH: return chord_nt >= 3 ? b0 + (chord_pcs[2] - root + 12) % 12 : b0 + 7;
    case BR_OCT: return b0 + 12;
    case BR_THIRD: return chord_nt >= 2 ? b0 + (chord_pcs[1] - root + 12) % 12 : b0 + 7;
    case BR_PASS: return pool_walk(b0, 1 + (st & 1));
    case BR_LOW: return b0 - 12;
    default: return b0;
    }
}
static void bass_event(int i)                    /* a step of the Rate: a note, late and short as the settings say, or none */
{
    const int per = BASS_PER[par[P_BRATE]], off = par[P_BRATE] == 3 && (i & 1);
    const float plen = (float)per * step_len * (1.0f / 6.0f);    /* the step in samples */
    int ok, note;
    float vel, gl;
    int32_t wait, glen;
    if (OWN_PLAY(2))                             /* played from MIDI in: its own notes only */
        return;
    note = bass_pick(i, &ok);
    if (!ok || bass.rest)
        return;
    if (par[P_BWANDER] && dfrand() * 100.0f < (float)par[P_BWANDER]) {   /* a note strays: dropped, an octave off, or a neighbour in the scale */
        const int r = dirand(3);
        if (r == 0)
            return;
        note = r == 1 ? note + (dfrand() < 0.5f ? 12 : -12) : pool_walk(note, dfrand() < 0.5f ? 1 : -1);
    }
    note = note < 24 ? 24 : note > 100 ? 100 : note;
    vel = 1.0f - dfrand() * (float)par[P_BHVEL] * 0.01f;
    if (i % bass_len())
        vel *= 1.0f - 0.01f * (float)par[P_BACCENT];   /* the one of the line a touch stronger */
    wait = (int32_t)(dfrand() * (float)par[P_BHTIME] * 0.001f * EN_SR) + (off ? (int32_t)(swing * step_len) : 0);
    gl = par[P_BGATE] >= 100 ? 1.0f : (float)par[P_BGATE] * 0.01f * (1.0f + (float)par[P_BGSPR] * 0.005f * (dfrand() * 2.0f - 1.0f));
    glen = (int32_t)(plen * (gl > 1.0f ? 1.0f : gl < 0.02f ? 0.02f : gl)) + (par[P_BGATE] >= 100 ? (int32_t)(0.06f * EN_SR) : 0);   /* (a full Gate runs on into the next, late or not) */
    if (glen < 1)
        glen = 1;
    if (wait <= 0)
        bass_start(note, vel, glen);
    else if (bq_n < 4) {
        bq[bq_n].wait = wait;
        bq[bq_n].glen = glen;
        bq[bq_n].note = (int16_t)note;
        bq[bq_n++].vel = vel;
    }
}

static void clock_pulse(void)
{
    ck_P++;
    if (pulse == 0)
        tick();
    if (par[P_BMODE]) {
        const uint32_t per = BASS_PER[par[P_BRATE]];
        if (bass_p % per == 0)
            bass_event((int)(bass_p / per));
    }
    bass_p++;
    if (!en_ext)
        midi(0xF8, 0, 0);
    if (++pulse >= 6)
        pulse = 0;
}

static void play_start(int from_top)
{
    int i;
    if (from_top) {
        pulse = 0;
        sixteenth = 0;
        auto_id = 0xFFFFFFFFu;
        bass_p = 0;
        bass_ai = 0;
        for (i = 0; i < EN_NDRUM; i++)
            drum_pos[i] = 0;
        for (i = 0; i < EN_NLOOP; i++)
            loop_pos[i] = 0;
    }
    pulse_left = 0.0f;
    en_playing = 1;
    pad_gate = 1.0f;
    for (i = 0; i < EN_NPAD; i++)               /* from silence: the breaths start over, overlapping */
        if (pad[i].amp < 1e-4f) {
            pad[i].t = START_T[i];
            pad[i].midi_note = 0;
            pad_breathe(&pad[i], i);
        }
    if (bass.amp < 1e-4f)
        bass.note = bass.target;
    if (!par[P_BMODE])
        midi(0x92, bass.midi_note, 80);
    if (!en_ext)
        midi(from_top ? 0xFA : 0xFB, 0, 0);
}

static void stutter_set(int on)
{
    int d;
    stut_on = (uint8_t)(on != 0);
    stut_t = 0;
    for (d = 0; d < EN_NDRUM; d++) {
        stut_left[d] = 0;                        /* (a repeat already on its way is the last) */
        stut_p[d] = 0.35f + 0.65f * dfrand();    /* each track its own degree */
    }
    for (d = 0; d < 3; d++) {
        stut_lp[d] = 0.35f + 0.65f * stut_p[5 - d];   /* (the draws already made: the sequence of the random numbers is as it was) */
        lrep[d].wait = 0;
        lrep[d].left = 0;
        gate_t[d] = 1.0f;
    }
}

static void play_stop(void)
{
    int d;
    auto_stop();
    drop_clear();
    for (d = 0; d < EN_NDRUM; d++) {
        drum[d].wait = 0;                        /* a swung hit still waiting stays unplayed */
        stut_left[d] = 0;
    }
    for (d = 0; d < 3; d++) {
        lrep[d].wait = 0;
        lrep[d].left = 0;
        gate_t[d] = 1.0f;
    }
    en_playing = 0;
    pad_gate = 0.0f;
    bass.gate = 0, bass.glen = 0, bass.midi_on = 0, bq_n = 0;
    if (!en_ext)
        midi(0xFC, 0, 0);
    notes_off();
}

/* a clock tick that came in at t (a stamped one): the tempo from the spacing, and the pulse clock's phase toward it */
static void ck_tick(uint32_t t)
{
    const float k = (float)EN_SR / 24000000.0f;
    if (ck_have) {
        const float inst = (float)(uint32_t)(t - ck_last_t) * k;
        if (ck_spt <= 0.0f) {
            ck_spt = inst;
        } else if (inst > ck_spt * 0.6f && inst < ck_spt * 1.6f) {
            ck_spt += (inst - ck_spt) * (1.0f / 16.0f);
            ck_out = 0;
        } else if (++ck_out > 6u) {               /* the tempo moved by a lot: take it */
            ck_spt = inst;
            ck_out = 0;
        }
    }
    ck_have = 1;
    ck_last_t = t;
    if (ck_spt <= 0.0f)
        return;
    ck_spt = fm_clampf(ck_spt, (float)EN_SR * 60.0f / (24.0f * 400.0f), (float)EN_SR * 60.0f / (24.0f * 20.0f));   /* 20 to 400 BPM */
    step_len = ck_spt * 6.0f;
    en_ext_bpm = (uint16_t)((float)EN_SR * 60.0f / (24.0f * ck_spt) + 0.5f);
    ck_n++;
    if (en_playing) {                            /* our position, a pulse count at the start of this render, against where the clock is */
        const float lag = fm_clampf((float)(uint32_t)(ck_now - t) * k, 0.0f, 8192.0f);
        const float tgt = (float)(ck_n - 1u + ck_base) + lag / ck_spt, pos = (float)ck_P - pulse_left / ck_spt;
        float d = tgt - pos;
        d -= (float)(int)(d + (d >= 0.0f ? 0.5f : -0.5f));      /* the part of a pulse: a whole one is a tick we missed, left to the start */
        pulse_left -= d * ck_spt * 0.15f;
    }
}

static void ck_end(void)                         /* the clock has stopped coming: the panel's tempo again */
{
    ck_stamped = 0;
    ck_have = 0;
    ck_spt = 0.0f;
    ck_out = 0;
    en_ext_bpm = 0;
    tempo_set();
}

static void song_pos(int n)                      /* Song Position Pointer: n sixteenths from the top */
{
    int i;
    n &= 0x3FFF;
    ck_base = ck_P = (uint32_t)n * 6u;
    ck_n = 0;
    pulse = 0;
    sixteenth = (uint32_t)n;
    bass_p = (uint32_t)n * 6u;
    en_bars = sixteenth;
    for (i = 0; i < EN_NDRUM; i++)
        drum_pos[i] = en_drum_len[i] ? (uint8_t)((uint32_t)n % en_drum_len[i]) : 0;
    for (i = 0; i < EN_NLOOP; i++)
        loop_pos[i] = (uint8_t)((uint32_t)(n / 4) % EN_LOOP_LEN[i]);
    if (en_playing)
        pulse_left = 0.0f;
}

/* ---- notes in (C_NOTE): see own[] */
static void own_refresh(void)
{
    int l, d;
    uint8_t m = 0;
    for (l = 0; l < 3; l++)
        m |= (uint8_t)(OWN_MODE(l) ? 1u << l : 0u);
    for (d = 0; d < EN_NDRUM; d++)
        m |= (uint8_t)(drum_own_left[d] > 0 ? 8u : 0u);
    en_own = m;
}

static void own_release(int l)                   /* the layer goes back to the universe */
{
    int i;
    own[l] = 0;
    held[l][0] = held[l][1] = held[l][2] = held[l][3] = 0u;
    if (l == 0)
        for (i = 0; i < EN_NPAD; i++)
            if (pad[i].pl == 1)
                pad[i].pl = 2;                   /* (its voices fall) */
    own_refresh();
}

static void pad_note(int note, int vel)
{
    static uint32_t seq;
    int i, k = -1;
    pad_t *v;
    if (!vel) {
        for (i = 0; i < EN_NPAD; i++)
            if (pad[i].pl == 1 && pad[i].pl_note == note) {
                pad[i].pl = 2;
                if (pad[i].t < br_hang)
                    pad[i].t = br_hang;         /* from the top of the breath: it falls */
            }
        return;
    }
    for (i = 0; i < EN_NPAD; i++)
        if (pad[i].pl && pad[i].pl_note == note)
            k = i;
    if (k < 0) {                                 /* a voice that is free (the quietest), else the oldest played one */
        float lo = 9.0f;
        for (i = 0; i < EN_NPAD; i++)
            if (!pad[i].pl && pad[i].amp < lo) {
                lo = pad[i].amp;
                k = i;
            }
    }
    if (k < 0) {
        uint32_t old = 0xFFFFFFFFu;
        for (i = 0; i < EN_NPAD; i++)
            if (pad[i].pl_seq < old) {
                old = pad[i].pl_seq;
                k = i;
            }
    }
    v = &pad[k];
    if (v->midi_note && en_playing)
        midi(0x80, v->midi_note, 0);
    v->midi_note = 0;
    v->pl = 1;
    v->pl_note = (uint8_t)note;
    v->pl_seq = ++seq;
    v->note = v->target = (float)note;
    v->voices = (uint8_t)(par[P_PADTONE] != 0);
    v->peak = 0.35f + 0.65f * (float)vel * (1.0f / 127.0f);
    v->rate = 32.0f / (1.5f * EN_SR);
    v->t = 0.0f;
    v->hand = 0;
    v->hf = 1.0f;
}

static void note_in(int ch, int note, int vel)
{
    int l = ch == 0 ? 0 : ch == 1 ? 1 : ch == 2 ? 2 : ch == 9 ? 3 : -1;
    if (l < 0)
        return;
    if (l == 3) {                                /* the drums: a track whose Note it is, played at the velocity */
        int d;
        if (!par[P_DRUMIN] || !vel)
            return;
        for (d = 0; d < EN_NDRUM; d++)
            if (par[P_TRK(d, DP_MACH)] && par[P_TRK(d, DP_NOTE)] == note) {
                drum_own_left[d] = (int32_t)(4.0f * EN_SR);
                from_midi = 1;
                drum_fire(d, (float)vel * (1.0f / 127.0f));
                from_midi = 0;
            }
        own_refresh();
        return;
    }
    if (!par[P_PADIN + l])
        return;
    if (!vel) {                                  /* a note ends */
        held_set(l, note, 0);
        if (l == 0 && OWN_PLAY(0))
            pad_note(note, 0);
        if (l == 2 && OWN_GUIDE(2))
            return;
        if (l == 0 && OWN_GUIDE(0) && held_any(0)) {
            int n = held_pcs(0, chord_pcs, 4);   /* the notes still held are the chord */
            chord_nt = n;
            pad_lead();
        }
        return;
    }
    if (!own[l]) {                               /* taken over */
        own[l] = 1;
        if (l == 0 && par[P_PADIN] == 1) {
            int i;
            for (i = 0; i < EN_NPAD; i++)
                if (!pad[i].pl && pad[i].t < br_hang)
                    pad[i].t = br_hang;          /* the universe's own voices fall away */
        }
        own_refresh();
    }
    own_left[l] = (int32_t)(4.0f * EN_SR);
    held_set(l, note, 1);
    if (par[P_PADIN + l] == 1) {                 /* played */
        if (l == 0) {
            pad_note(note, vel);
        } else if (l == 1) {                     /* a bell, in the loop whose register is nearest; velocity is its strike */
            int i, best = 0, bd = 999;
            for (i = 0; i < EN_NLOOP; i++) {
                const int dd = loop_base[i] > note ? loop_base[i] - note : note - loop_base[i];
                if (dd < bd) {
                    bd = dd;
                    best = i;
                }
            }
            from_midi = 1;
            bell_voice(best, note, (float)vel * (1.0f / 127.0f), 0);
            from_midi = 0;
        } else {
            if (bass.amp < 1e-3f)
                bass.note = (float)note;
            bass.target = (float)note;
        }
    } else if (l == 0) {                         /* guided: the notes held are the chord */
        chord_nt = held_pcs(0, chord_pcs, 4);
        pad_lead();
        pad_leave();
    } else if (l == 2) {                         /* guided: the note is the root */
        bass_to(note % 12);
    }
}

static void own_step(uint32_t n)                 /* a layer goes back to the universe when its notes have stopped for a while */
{
    int l, d;
    for (l = 0; l < 3; l++) {
        if (!own[l])
            continue;
        if (!par[P_PADIN + l]) {
            own_release(l);
        } else if (!held_any(l)) {
            own_left[l] -= (int32_t)n;
            if (own_left[l] <= 0)
                own_release(l);
        }
    }
    for (d = 0; d < EN_NDRUM; d++)
        if (drum_own_left[d] > 0)
            drum_own_left[d] = par[P_DRUMIN] ? drum_own_left[d] - (int32_t)n : 0;
    own_refresh();
}

static void drain(void)
{
    while (q_r != q_w) {
        uint32_t c = q[q_r % QN];
        int a = (int)(c >> 16 & 0xFFFu), b = (int)(int16_t)(c & 0xFFFFu);
        BARRIER();
        q_r++;
        switch (c >> 28) {
        case C_SET:
            if (a < P_NPARAMS)
                apply(a, b);
            break;
        case C_POOL: pool_set((uint32_t)b & 0xFFFu); break;
        case C_LOCK: lock_set(a, b); break;
        case C_LOCKCLR: locks_clear(); break;
        case C_TRIG:                             /* a hit from the editor: to hear a track's sound */
            if (a < EN_NDRUM)
                drum_fire(a, (float)(b < 0 ? 0 : b > 127 ? 127 : b) / 100.0f);
            break;
        case C_PLAY:
            if (a && !en_playing)
                play_start(1);
            else if (!a && en_playing)
                play_stop();
            break;
        case C_NEXT:
            if (en_playing)
                change_pending = 1;
            else
                chord_change();
            break;
        case C_FREEZE: en_frozen = (uint8_t)(a != 0); break;
        case C_SEED:
            rng ^= (uint32_t)(b & 0xFFFF) * 2654435761u;
            if (!rng)
                rng = 1u;
            drng ^= (uint32_t)(b & 0xFFFF) * 40503u;
            if (!drng)
                drng = 1u;
            break;
        case C_CLOCK:
            en_ext = 1;
            ext_age = 0;
            if (a == EN_CLK_TICK) {
                if (b) {
                    const uint32_t t = ck_ring[ck_r % CK_RING];
                    BARRIER();
                    ck_r++;
                    ck_stamped = 1;
                    ck_tick(t);
                } else {
                    ck_stamped = 0;
                    if (en_playing)
                        clock_pulse();
                }
            } else if (a == EN_CLK_START) {
                ck_base = ck_P = ck_n = 0;
                play_start(1);
            } else if (a == EN_CLK_CONTINUE) {
                if (!en_playing) {
                    ck_base = ck_P;
                    ck_n = 0;
                    play_start(0);
                }
            } else {
                int l;
                for (l = 0; l < 3; l++)          /* a stop: the layers go back to the universe */
                    if (own[l])
                        own_release(l);
                if (en_playing)
                    play_stop();
            }
            break;
        case C_SPP: song_pos(b); break;
        case C_NOTE: note_in(a >> 7 & 15, a & 127, b); break;
        case C_PANIC: quiet(); break;
        case C_REGROW: regrow(); break;
        case C_STUTTER: stut_held = (uint8_t)(a != 0); stutter_set(stut_held || stut_auto); break;
        }
    }
}

/* --------------------------------------------------------------- render --- */
#define BLK 128
static float mixl[BLK], mixr[BLK], rsend[BLK], esend[BLK];
/* the stems: each layer's and track's own dry sum (en_stems), filled while stems_on; stem_pos is where the chunk lands in stem_out */
static float stem[EN_NSTEM][BLK];
static int16_t stem_out[EN_STEM_FRAMES * EN_NSTEM];
static uint8_t stems_on, stems_made, stem_acc;     /* stem_acc: the stems are summed (for the USB stems, or the scope) */
static uint32_t stem_pos;
/* the scope: a ring of bytes of what is picked (en_scope: 0 off, 1 the mix, 2 pad, 3 bells, 4 bass, 5 all the drums, 6..11 a drum track), every fourth sample */
static uint8_t scope_src;
static uint8_t scope_ph;
static int8_t scope_buf[EN_SCOPE_N];
static volatile uint32_t scope_w;
void en_scope(int src) { scope_src = (uint8_t)(src < 0 || src > 11 ? 0 : src); }
const int8_t *en_scope_buf(uint32_t *w) { *w = scope_w; return scope_buf; }
void en_stems(int on) { stems_on = (uint8_t)(on != 0); stems_made = 0; }
const int16_t *en_stems_out(void) { return stems_on && stems_made ? stem_out : 0; }

/* the pad's bus: a 12 dB low-pass, darker than it sounds on paper (darkened on purpose: the
 * Synthi's filter below half, then tape). No chorus: a modulated delay against pure tones beats (on
 * the FM-1's speaker above all), and that read as pulsing. The width comes from the voices' places,
 * the echo's two heads and the plate. */
static float padl[BLK], padr[BLK];
static float plp[4];

static void pad_bus(uint32_t n)
{
    const float fc = fm_clampf(pad_cut * fm_exp2f(bright * 0.03f + 0.6f * arcm), 300.0f, 9000.0f);
    const float c = 1.0f - fm_expf(-FM_TWO_PI * fc * (1.0f / EN_SR));
    uint32_t j;
    for (j = 0; j < n; j++) {
        float l, r;
        gate_g[2] += (gate_t[2] - gate_g[2]) * 0.006f;       /* (a few ms: no clicks) */
        plp[0] += c * (padl[j] - plp[0]);
        plp[1] += c * (plp[0] - plp[1]);
        plp[2] += c * (padr[j] - plp[2]);
        plp[3] += c * (plp[2] - plp[3]);
        l = plp[1] * gate_g[2];
        r = plp[3] * gate_g[2];
        mixl[j] += l * 0.8f;
        mixr[j] += r * 0.8f;
        if (stem_acc) {
            stem[0][j] += l * 0.8f;
            stem[1][j] += r * 0.8f;
        }
        rsend[j] += (l + r) * 0.6f;
        esend[j] += (l + r) * 0.2f;
    }
    for (j = 0; j < 4; j++)
        plp[j] = fm_flush(plp[j]);
}

static void render_pad(uint32_t n)
{
    int i;
    float lvl = 0.0f;
    uint32_t j0;
    for (j0 = 0; j0 < n; j0++)
        padl[j0] = padr[j0] = 0.0f;
    const float g = pad_vol * mute_g[0] * 0.5f;
    pad_gain += (pad_gate - pad_gain) * fm_minf((float)n / ((pad_gate > 0.0f ? 2.0f : 5.0f) * EN_SR), 1.0f);
    for (i = 0; i < EN_NPAD; i++) {
        pad_t *v = &pad[i];
        float p0 = v->ph[0], p1 = v->ph[1], amp = v->amp, s0 = v->ic[0], s1 = v->ic[1], s2 = v->ic[2], s3 = v->ic[3],
              gl, gr, pn, tgt = 0.0f, idx = 0.0f;
        uint32_t j;
        if (amp < 1e-5f && pad_gain < 1e-4f && !v->pl) {
            v->amp = 0.0f;
            continue;
        }
        pn = fm_clampf(v->pan + 0.35f * motion * mod[(i + 3) % NMOD_PAD].v, -1.0f, 1.0f);
        gl = fm_cosf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        gr = fm_sinf((pn + 1.0f) * (FM_PI / 4.0f)) * g;
        for (j = 0; j < n; j++) {
            float x, v1, v2, v3, b1, l1, b2;
            if (!(j & 31u)) {
                float br;
                pad_coefs(v, i);
                br = breath(v->t);
                tgt = br * v->peak * (v->pl ? 1.0f : pad_gain) * v->hf;     /* (a played note sounds when the universe rests too) */
                /* the Rhodes blooms: more overtones as the breath swells (index in turns) */
                idx = (rh_i0 + rh_ib * bright * 0.01f + rh_is * br) * (1.0f + 0.4f * arcm);
            }
            if (!v->voices) {                    /* FM, the modulator at the carrier's pitch: a Rhodes */
                float m = sine(p0) * idx;
                x = (sine(p0 + m + 1.0f) + rh_h2 * sine(2.0f * p0)) * 1.2f;   /* one carrier: no beating */
                p0 += v->inc[0];
                if (p0 >= 1.0f)
                    p0 -= 1.0f;
                amp += (tgt - amp) * 0.01f;
                x *= amp;
                padl[j] += x * gl;
                padr[j] += x * gr;
                continue;
            }
            /* as Discreet Music's Synthi: a mellow triangle (a sine's neighbour), a little saw in it */
            x = (p0 < 0.5f ? 4.0f * p0 - 1.0f : 3.0f - 4.0f * p0) * w_tri + w_saw * blep_saw(p0, v->inc[0]) + w_sine * sine(p0);
            p0 += v->inc[0];
            if (p0 >= 1.0f)
                p0 -= 1.0f;
            v3 = x - s1;                         /* the first formant: TPT SVF (Zavalishin), bp and lp */
            v1 = v->c1[0] * s0 + v->c1[1] * v3;
            v2 = s1 + v->c1[1] * s0 + v->c1[2] * v3;
            s0 = 2.0f * v1 - s0;
            s1 = 2.0f * v2 - s1;
            b1 = v1 * v->c1[3];
            l1 = v2;
            v3 = x - s3;                         /* the second */
            v1 = v->c2[0] * s2 + v->c2[1] * v3;
            v2 = s3 + v->c2[1] * s2 + v->c2[2] * v3;
            s2 = 2.0f * v1 - s2;
            s3 = 2.0f * v2 - s3;
            b2 = v1 * v->c2[3];
            amp += (tgt - amp) * 0.01f;
            x = (b1 + pad_f2 * b2 + pad_body * l1) * amp;
            padl[j] += x * gl;                   /* to the pad's bus: smoothed and chorused below */
            padr[j] += x * gr;
        }
        v->ic[0] = fm_flush(s0);
        v->ic[1] = fm_flush(s1);
        v->ic[2] = fm_flush(s2);
        v->ic[3] = fm_flush(s3);
        v->amp = amp;
        v->ph[0] = p0;
        v->ph[1] = p1;
        en_pad_note[i] = (uint8_t)v->note;
        en_pad_amp[i] = amp;
        lvl = fm_maxf(lvl, amp);
    }
    en_pad_level = lvl;
    pad_bus(n);
}

#define BASS_GAIN 0.9f                         /* the bass layer's gain: it sat 3 to 17 dB under the pad at 0.42, thin on a small speaker */
#define BASS_BITE 1.6f                         /* the oscillators' sum goes through a soft clip, always: its harmonics carry the bass where a small speaker can't */
static void render_bass(uint32_t n)
{
    uint32_t j;
    const int bpl = OWN_PLAY(2), seq = par[P_BMODE] != 0 && !bpl;     /* played from MIDI in: sounds while a note is held */
    const float g = bass_vol * mute_g[2] * BASS_GAIN,
                tgt = bpl ? (held_any(2) ? 1.0f : 0.0f) : seq ? (en_playing && bass.gate ? bass.vel : 0.0f) : (en_playing && !bass.rest ? 1.0f : 0.0f),
                rate = seq ? (tgt > 0.0f ? fm_maxf(bass_atk, 1.0f / (0.012f * EN_SR)) : fm_maxf(bass_rel, 1.0f / (0.3f * EN_SR)))   /* notes that speak, and end */
                           : tgt > 0.0f ? bass_atk : bass_rel;
    float ph = bass.ph, amp = bass.amp, inc;
    if (amp < 1e-5f && !en_playing && !(bpl && tgt > 0.0f)) {
        bass.amp = 0.0f;
        en_bass_level = 0.0f;
        return;
    }
    bass.note += (bass.target - bass.note) * fm_minf((float)n * glide_k, 1.0f);   /* Glide */
    inc = mtof(bass.note) * (1.0f / EN_SR);
    const int wave = par[P_BWAVE], filt = par[P_BCUT] < 100 || par[P_BFENV] > 0, drv = par[P_BDRIVE] > 0;
    const int o2 = par[P_B2LVL] > 0, w1 = par[P_BWARP1];
    const float l2 = (float)par[P_B2LVL] * 0.0075f;
    float inc2 = 0.0f, ph2 = bass_ph2;
    if (o2) {                                    /* a second oscillator: its octave, and the detune split between the two */
        const float det = (float)par[P_BDETUNE] * (1.0f / 2400.0f);
        inc2 = inc * fm_exp2f((float)par[P_B2OCT] + det);
        inc *= fm_exp2f(-det);
    }
    for (j = 0; j < n; j++) {
        float x, f0;
        if (!wave && w1 == 50) {
            f0 = sine(ph);
        } else {                                 /* the fundamental as another wave (ph runs two turns: the sub's period) */
            const float t = ph >= 1.0f ? ph - 1.0f : ph;
            f0 = bass_osc(t, inc, wave * 100, w1);
        }
        x = f0 * bass_f + sine(ph * 0.5f + 0.25f) * bass_s + sine(ph * 2.0f) * bass_h;
        if (o2) {
            x += bass_osc(ph2, inc2, par[P_B2SHAPE], par[P_BWARP2]) * l2;
            ph2 += inc2;
            if (ph2 >= 1.0f)
                ph2 -= 1.0f;
        }
        x = fm_tanhf(x * BASS_BITE) * (1.0f / BASS_BITE) * 1.25f;   /* (a little above unity: the soft clip takes the peaks) */
        ph += inc;
        if (ph >= 2.0f)                          /* two turns: the sub-octave's period */
            ph -= 2.0f;
        amp += (tgt - amp) * rate;
        if (filt) {                              /* a low-pass that the note's own envelope opens (every 32 samples) */
            float v1, v2, v3;
            if (!(j & 31u)) {
                const float oct = (float)par[P_BCUT] * 0.075f + (float)par[P_BFENV] * 0.05f * fm_minf(amp, 1.0f);
                svf_coefs(bass_c, 40.0f * fm_exp2f(oct), 2.0f - 1.9f * (float)par[P_BRES] * 0.01f);
            }
            v3 = x - bass_s1;
            v1 = bass_c[0] * bass_s0 + bass_c[1] * v3;
            v2 = bass_s1 + bass_c[1] * bass_s0 + bass_c[2] * v3;
            bass_s0 = 2.0f * v1 - bass_s0;
            bass_s1 = 2.0f * v2 - bass_s1;
            x = v2;
        }
        if (drv)
            x = fm_tanhf(x * (1.0f + (float)par[P_BDRIVE] * 0.04f)) * (1.0f / (1.0f + (float)par[P_BDRIVE] * 0.01f));
        gate_g[1] += (gate_t[1] - gate_g[1]) * 0.01f;
        x *= amp * g * gate_g[1];
        mixl[j] += x;
        mixr[j] += x;
        if (stem_acc)
            stem[4][j] += x;
        rsend[j] += x * bass_rv;
    }
    bass.ph = ph;
    bass_ph2 = ph2;
    bass.amp = amp;
    bass_s0 = fm_flush(bass_s0);
    bass_s1 = fm_flush(bass_s1);
    en_bass_level = amp;
}

static void render_bells(uint32_t n)
{
    int i;
    const float g = bell_vol * mute_g[1] * 0.62f, arate = bell_strk0 + bell_strk1 * fm_minf(btone * 2.0f, 1.0f);
    for (i = 0; i < NBELL; i++) {
        bell_t *v = &bell[i];
        float cph = v->cph, mph = v->mph, amp = v->amp, idx = v->idx, att = v->att, m3ph = v->m3ph, nz = v->nz;
        const float m3inc = v->minc * (0.5f + (float)par[P_B3RAT] * 0.04f), m3l = (float)par[P_B3LVL] * 0.003f;
        uint32_t j = 0;
        if (!v->on)
            continue;
        if (v->wait > 0) {
            if ((uint32_t)v->wait >= n) {
                v->wait -= (int32_t)n;
                continue;
            }
            j = (uint32_t)v->wait;
            v->wait = 0;
        }
        for (; j < n; j++) {
            float mq = mph, m, x;
            if (m3l > 0.0f) {                    /* the third operator bends the modulator's phase (idx is in turns) */
                mq = mph + sine(m3ph + 4.0f) * m3l * idx * 8.0f;
                if (mq < 0.0f)
                    mq += (float)(int)(-mq) + 1.0f;
            }
            m = sine(mq) * idx;
            float p = cph + m + 4.0f;            /* + 4 turns: positive for the table */
            if (p < 0.0f)                        /* (a huge index: a few turns more) */
                p += (float)(int)(-p) + 1.0f;
            x = sine(p) * amp * att * g;
            if (nz > 0.001f) {                   /* a few milliseconds of noise on the strike */
                noise = noise * 1664525u + 1013904223u;
                x += (float)(int32_t)noise * (1.0f / 2147483648.0f) * nz * amp * g;
                nz *= 0.996f;
            }
            m3ph += m3inc;
            if (m3ph >= 1.0f)
                m3ph -= 1.0f;
            mixl[j] += x * v->gl;
            mixr[j] += x * v->gr;
            if (stem_acc) {
                stem[2][j] += x * v->gl;
                stem[3][j] += x * v->gr;
            }
            rsend[j] += x * 0.7f;
            esend[j] += x * 0.85f;
            cph += v->cinc;
            mph += v->minc;
            if (cph >= 1.0f)
                cph -= 1.0f;
            if (mph >= 1.0f)
                mph -= 1.0f;
            amp *= v->adec;
            idx *= v->idec;
            att += (1.0f - att) * arate;         /* the strike: ~4 ms, or soft as a slowed piano (~50 ms) */
        }
        v->cph = cph;
        v->mph = mph;
        v->m3ph = m3ph;
        v->nz = nz;
        v->amp = amp;
        v->idx = idx;
        v->att = att;
        if (amp < 0.0008f) {
            v->on = 0;
            midi(0x81, v->note, 0);
        }
    }
}

/* the drum machines: each adds its voice to the mix, as the track's level, pan and sends say */
/* a track's own tone (a low-pass or a high-pass) and crush (fewer bits, a lower rate), after its machine: dfx_a is the one-pole's
 * coefficient (0: off), dfx_hp whether it is a high-pass; dfx_q the step of the crush (0: off) and dfx_hold how many samples it holds */
static float dfx_a[EN_NDRUM], dfx_lp[EN_NDRUM], dfx_q[EN_NDRUM], dfx_y[EN_NDRUM];
static uint8_t dfx_hp[EN_NDRUM], dfx_hold[EN_NDRUM], dfx_n[EN_NDRUM];
static void dfx_set(int d)
{
    const int t = par[P_DFX + 2 * d], cr = par[P_DFX + 2 * d + 1];
    dfx_hp[d] = (uint8_t)(t > 0);
    dfx_a[d] = t == 0 ? 0.0f
             : t < 0 ? 1.0f - fm_expf(-FM_TWO_PI * 300.0f * fm_exp2f((float)(100 + t) * 0.0605f) * (1.0f / EN_SR))
                     : 1.0f - fm_expf(-FM_TWO_PI * 20.0f * fm_exp2f((float)t * 0.0765f) * (1.0f / EN_SR));
    dfx_q[d] = cr > 0 ? fm_exp2f(-(float)(14 - cr * 11 / 100)) * 2.0f : 0.0f;       /* a step of 2^-13 down to 2^-2 */
    dfx_hold[d] = (uint8_t)(1 + cr * 7 / 100);
}
static inline float drum_fx(int d, float x)
{
    if (dfx_a[d] > 0.0f) {
        dfx_lp[d] += dfx_a[d] * (x - dfx_lp[d]);
        x = dfx_hp[d] ? x - dfx_lp[d] : dfx_lp[d];
    }
    if (dfx_q[d] > 0.0f) {
        if (dfx_n[d] == 0u) {
            const float q = dfx_q[d];
            dfx_y[d] = (float)(int32_t)(x / q + (x < 0.0f ? -0.5f : 0.5f)) * q;
            dfx_n[d] = dfx_hold[d];
        }
        dfx_n[d]--;
        x = dfx_y[d];
    }
    return x;
}
#define DRUM_OUT(j, x_, d)                                                                                             \
    do {                                                                                                               \
        const float xo_ = drum_fx((d), (x_));                                                                            \
        mixl[j] += xo_ * dr_pl[d];                                                                                       \
        mixr[j] += xo_ * dr_pr[d];                                                                                       \
        if (stem_acc)                                                                                                  \
            stem[5 + (d)][j] += xo_;                                                                                     \
        rsend[j] += xo_ * dr_rs[d];                                                                                      \
        esend[j] += xo_ * dr_es[d];                                                                                      \
    } while (0)

static void render_kick(drum_t *v, uint32_t n, float g, int d)   /* a sine falling to its note; a click and drive if asked */
{
    uint32_t j;
    float ph = v->ph, inc = v->inc, amp = v->amp, att = v->att, cl = v->idx;
    const float glide = v->glide, lvl = g * dr_lvl[d], click = v->a, drive = v->b * 3.0f;
    for (j = 0; j < n; j++) {
        float x = sine(ph) * amp * att * lvl;
        if (click > 0.0f) {                     /* a few milliseconds of noise on the front */
            noise = noise * 1664525u + 1013904223u;
            x += (float)(int32_t)noise * (1.0f / 2147483648.0f) * click * cl * lvl;
            cl *= 0.992f;
        }
        if (drive > 0.0f)
            x = x * (1.0f + drive) / (1.0f + drive * (x < 0.0f ? -x : x));
        DRUM_OUT(j, x, d);
        ph += inc;
        if (ph >= 1.0f)
            ph -= 1.0f;
        inc += (v->inc_end - inc) * glide;
        amp *= v->adec;
        att += (1.0f - att) * 0.02f;
    }
    v->ph = ph;
    v->inc = inc;
    v->amp = amp;
    v->att = att;
    v->idx = cl;
    v->on = amp > 0.0005f;
}

/* a hat: the metal and noise, high-passed (Chamberlin SVF, ~4 to 10 kHz by Hats); no pitch, little echo */
static void render_metal(drum_t *v, uint32_t n, float g, int d)
{
    uint32_t j;
    int k;
    float x1, x2, amp, att;
    const float lvl = g * dr_lvl[d], hf = dr_hf[d], metal = v->a, nz = v->b;
    x1 = v->x1, x2 = v->x2, amp = v->amp, att = v->att;
    for (j = 0; j < n; j++) {
        float in = 0.0f, hp, x;
        for (k = 0; k < 4; k++) {
            v->mph[k] += HAT_INC[k] * v->pmul;
            if (v->mph[k] >= 1.0f)
                v->mph[k] -= 1.0f;
            in += v->mph[k] < 0.5f ? 0.25f : -0.25f;
        }
        noise = noise * 1664525u + 1013904223u;
        in = metal * in + nz * (float)(int32_t)noise * (1.0f / 2147483648.0f);
        hp = in - x2 - 0.8f * x1;
        x1 += hf * hp;
        x2 += hf * x1;
        x = hp * amp * att * lvl;
        DRUM_OUT(j, x, d);
        amp *= v->adec;
        att += (1.0f - att) * 0.3f;
    }
    v->x1 = fm_flush(x1);
    v->x2 = fm_flush(x2);
    v->amp = amp;
    v->att = att;
    v->on = amp > 0.0005f;
}

static void render_snare(drum_t *v, uint32_t n, float g, int d)   /* a falling sine, and noise through a high-pass */
{
    uint32_t j;
    float ph = v->ph, inc = v->inc, amp = v->amp, namp = v->namp, att = v->att, x1 = v->x1, x2 = v->x2;
    const float glide = v->glide, lvl = g * dr_lvl[d], f = v->b;
    const float bodyg = 0.7f * (1.0f - 0.5f * v->a), noiseg = 0.7f * v->a;
    for (j = 0; j < n; j++) {
        float in, hp, x;
        noise = noise * 1664525u + 1013904223u;
        in = (float)(int32_t)noise * (1.0f / 2147483648.0f);
        hp = in - x2 - 0.8f * x1;
        x1 += f * hp;
        x2 += f * x1;
        x = (sine(ph) * amp * bodyg + hp * namp * noiseg) * att * lvl;
        DRUM_OUT(j, x, d);
        ph += inc;
        if (ph >= 1.0f)
            ph -= 1.0f;
        inc += (v->inc_end - inc) * glide;
        amp *= v->adec;
        namp *= v->ndec;
        att += (1.0f - att) * 0.3f;
    }
    v->ph = ph;
    v->inc = inc;
    v->amp = amp;
    v->namp = namp;
    v->att = att;
    v->x1 = fm_flush(x1);
    v->x2 = fm_flush(x2);
    v->on = amp > 0.0005f || namp > 0.0005f;
}

static void render_fm(drum_t *v, uint32_t n, float g, int d)   /* two sines, the second bending the first, the bend falling away */
{
    uint32_t j;
    float ph = v->ph, ph2 = v->ph2, inc = v->inc, amp = v->amp, att = v->att, idx = v->idx;
    const float glide = v->glide, lvl = g * dr_lvl[d], ratio = v->a;
    for (j = 0; j < n; j++) {
        float x = sine(ph + 16.0f + idx * sine(ph2)) * amp * att * lvl * 0.8f;
        DRUM_OUT(j, x, d);
        ph += inc;
        ph -= (float)(int)ph;
        ph2 += inc * ratio;
        ph2 -= (float)(int)ph2;
        inc += (v->inc_end - inc) * glide;
        amp *= v->adec;
        idx *= v->adec;
        att += (1.0f - att) * 0.2f;
    }
    v->ph = ph;
    v->ph2 = ph2;
    v->inc = inc;
    v->amp = amp;
    v->idx = idx;
    v->att = att;
    v->on = amp > 0.0005f;
}

static void render_tone(drum_t *v, uint32_t n, float g, int d)   /* a sine and its 2nd and 3rd harmonics */
{
    uint32_t j;
    float ph = v->ph, inc = v->inc, amp = v->amp, att = v->att;
    const float glide = v->glide, lvl = g * dr_lvl[d], h2 = v->a, h3 = v->b,
                norm = 0.8f / (1.0f + h2 + h3);
    for (j = 0; j < n; j++) {
        float x = (sine(ph) + h2 * sine(ph * 2.0f) + h3 * sine(ph * 3.0f)) * norm * amp * att * lvl;
        DRUM_OUT(j, x, d);
        ph += inc;
        ph -= (float)(int)ph;
        inc += (v->inc_end - inc) * glide;
        amp *= v->adec;
        att += (1.0f - att) * 0.2f;
    }
    v->ph = ph;
    v->inc = inc;
    v->amp = amp;
    v->att = att;
    v->on = amp > 0.0005f;
}

static void render_noise(drum_t *v, uint32_t n, float g, int d)   /* noise through a resonant band; a clap is bursts of it */
{
    uint32_t j;
    float x1 = v->x1, x2 = v->x2, amp = v->amp, att = v->att;
    const float lvl = g * dr_lvl[d], f = v->a, q = v->b, fast = fm_expf(-6.9f / (0.006f * EN_SR)), mk = 0.5f + 0.8f * q;
    int32_t bgap = v->bgap;
    uint8_t bleft = v->bleft;
    for (j = 0; j < n; j++) {
        float in, hp, x;
        if (bleft && --bgap <= 0) {             /* the next burst of the clap */
            amp = v->idx;
            bgap = 397;
            bleft--;
        }
        noise = noise * 1664525u + 1013904223u;
        in = (float)(int32_t)noise * (1.0f / 2147483648.0f);
        hp = in - x2 - q * x1;
        x1 += f * hp;
        x2 += f * x1;
        x = x1 * mk * 0.5f * amp * att * lvl;
        DRUM_OUT(j, x, d);
        amp *= bleft ? fast : v->adec;
        att += (1.0f - att) * 0.3f;
    }
    v->x1 = fm_flush(x1);
    v->x2 = fm_flush(x2);
    v->amp = amp;
    v->att = att;
    v->bgap = bgap;
    v->bleft = bleft;
    v->on = amp > 0.0005f || bleft;
}

static void render_drums(uint32_t n)
{
    const float g = pulse_vol * mute_g[3] * 1.1f;
    int d;
    for (d = 0; d < EN_NDRUM; d++) {
        drum_t *v = &drum[d];
        if (!v->on)
            continue;
        switch (v->mach) {
        case DM_KICK: render_kick(v, n, g, d); break;
        case DM_SNARE: render_snare(v, n, g, d); break;
        case DM_METAL: render_metal(v, n, g, d); break;
        case DM_FM: render_fm(v, n, g, d); break;
        case DM_TONE: render_tone(v, n, g, d); break;
        default: render_noise(v, n, g, d); break;
        }
    }
}

static void render_chunk(int32_t *out, uint32_t n, float gain)
{
    uint32_t j;
    const float rg = rev_send * rev_in_gain * (1.0f - 0.25f * arcm), eg = echo_send;
    for (j = 0; j < n; j++)
        mixl[j] = mixr[j] = rsend[j] = esend[j] = 0.0f;
    stem_acc = (uint8_t)(stems_on || scope_src >= 2);
    if (stem_acc) {
        uint32_t c;
        for (c = 0; c < EN_NSTEM; c++)
            for (j = 0; j < n; j++)
                stem[c][j] = 0.0f;
    }
    for (j = 0; j < 4; j++) {                    /* a mute: the layer's gain to 0 (or back) in about 40 ms, a block at a time */
        const float t = layer_muted(j) ? 0.0f : j == 1 ? enter_g(0.1f, 0.6f) : j == 2 ? enter_g(0.05f, 0.4f) : 1.0f, st = (float)n / (0.04f * EN_SR);
        mute_g[j] = mute_g[j] < t - st ? mute_g[j] + st : mute_g[j] > t + st ? mute_g[j] - st : t;
    }
    render_pad(n);
    render_bass(n);
    render_bells(n);
    render_drums(n);
    for (j = 0; j < n; j++) {
        float wl, wr, l, r, el, er, xl, xr;
        echoes(esend[j] * eg, &el, &er, &xl, &xr);
        reverb((rsend[j] * rg + (el + er + xl + xr) * e_to_rev * rev_send) * 0.8f, &wl, &wr);
        l = (mixl[j] + e_ret * el + x_ret * xl + r_ret * wl) * drive * gain;
        r = (mixr[j] + e_ret * er + x_ret * xr + r_ret * wr) * drive * gain;
        out[2 * j] = (int32_t)(fm_tanhf(l) * 8300000.0f);
        out[2 * j + 1] = (int32_t)(fm_tanhf(r) * 8300000.0f);
    }
    if (scope_src) {                             /* the scope: every fourth sample of what it shows, as a byte */
        for (j = 0; j < n; j++) {
            float x;
            if ((scope_ph++ & 3u) != 0u)
                continue;
            if (scope_src == 1) {
                x = (float)((out[2 * j] >> 1) + (out[2 * j + 1] >> 1)) * (127.0f / 8300000.0f);
            } else {
                const float sg = drive * 2.0f * 127.0f;
                x = scope_src == 2 ? stem[0][j] + stem[1][j] : scope_src == 3 ? stem[2][j] + stem[3][j] : scope_src == 4 ? stem[4][j]
                  : scope_src == 5 ? stem[5][j] + stem[6][j] + stem[7][j] + stem[8][j] + stem[9][j] + stem[10][j] : stem[scope_src - 1][j];
                x *= sg;
            }
            scope_buf[scope_w & (EN_SCOPE_N - 1u)] = (int8_t)(x > 127.0f ? 127 : x < -127.0f ? -127 : (int)x);
            scope_w++;
        }
    }
    if (stems_on && stem_pos + n <= EN_STEM_FRAMES) {   /* the stems: the drive at full level (gain 2, as MASTER at its top), clipped, 16-bit */
        const float sg = drive * 2.0f * 32700.0f;
        uint32_t c;
        for (c = 0; c < EN_NSTEM; c++)
            for (j = 0; j < n; j++) {
                const float v = stem[c][j] * sg;
                stem_out[(stem_pos + j) * EN_NSTEM + c] = (int16_t)(v > 32767.0f ? 32767.0f : v < -32768.0f ? -32768.0f : v);
            }
        stem_pos += n;
        stems_made = 1;
    }
}

/* the arc: a slow tide, minutes long, between sparse (-1) and full (+1); Motion sets how far it goes */
static float arc, arc_tgt;
static uint32_t arc_left;

static void control(uint32_t n)                 /* once a chunk: the slow things */
{
    int i;
    own_step(n);
    mods_step(n);
    heads_step(n);
    if (arc_left <= n) {
        float r = frand() * 2.0f - 1.0f;
        arc_tgt = r * (0.6f + 0.4f * frand()) + (r > 0.0f ? 0.25f : -0.25f);   /* away from the middle */
        arc_left = (uint32_t)((50.0f + 100.0f * frand()) * EN_SR);
    } else {
        arc_left -= n;
    }
    if (en_playing)
        arc += (fm_clampf(arc_tgt, -1.0f, 1.0f) - arc) * (float)n * arc_k;
    arcm = arc * motion;
    en_arc = arcm;
    pl_decay += ((en_frozen ? 0.9995f : pl_decay_t) - pl_decay) * 0.002f;
    pl_dd2 = fm_clampf(pl_decay + 0.15f, 0.25f, 0.5f);
    rev_in_gain += ((en_frozen ? 0.0f : 1.0f) - rev_in_gain) * 0.01f;
    if (en_playing && !en_frozen && !change_pending) {
        drift_left -= (float)n;
        if (!fifth_done && drift_left < 0.5f * drift_total) {
            fifth_done = 1;                      /* halfway: the bass may lean on the fifth */
            if (frand() < (float)par[P_FIFTH] * 0.01f && chord_nt >= 3)
                bass_to(chord_pcs[2]);
        }
        if (drift_left <= 0.0f)
            change_pending = 1;
    }
    en_drift = drift_total > 0.0f ? 1.0f - fm_clampf(drift_left / drift_total, 0.0f, 1.0f) : 0.0f;
    for (i = 0; i < EN_NLOOP; i++)
        en_loop_glow[i] *= 0.985f;
    for (i = 0; i < EN_NDRUM; i++)
        en_drum_glow[i] *= 0.95f;
}

void en_render(int32_t *out, uint32_t n, uint32_t gain_q12)
{
    const float gain = (float)gain_q12 * (1.0f / 4096.0f) * 2.0f;
    drain();
    stem_pos = 0;
    ext_age += n;                       /* (frames, not calls: the device renders in halves of 128 or 256) */
    if (en_ext && ext_age > 25600u) {
        en_ext = 0;
        ck_end();
    }
    while (n) {
        uint32_t k = n > BLK ? BLK : n;
        int timed = en_playing && (!en_ext || ck_stamped);
        if (timed) {
            if (pulse_left <= 0.0f) {
                clock_pulse();
                pulse_left += step_len * (1.0f / 6.0f);
            }
            if ((float)k > pulse_left)
                k = (uint32_t)pulse_left + 1u;
        }
        if (k > n)
            k = n;
        {
            int32_t w = drums_wait();            /* a swung hit lands on its sample */
            if (w > 0 && (uint32_t)w < k)
                k = (uint32_t)w;
        }
        if (timed)
            pulse_left -= (float)k;
        control(k);
        render_chunk(out, k, gain);
        drums_wait_step((int32_t)k);
        out += 2 * k;
        n -= k;
    }
}
