/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* The instrument: a generative ambient universe. Four layers draw on one pool of notes (a scale:
 * the root plus up to eleven more pitch classes) and one chord that drifts slowly through it:
 *
 *   PAD     four breathing voices: each swells in, hangs and fades on its own cycle (unequal lengths), taking its note of the chord as it starts, so the
 *           chord forms and dissolves. Two colours, by piece: a filtered FM keys sound (FM, blooming brighter
 *           as it swells) or Formant (saws through two formants); then a soft low-pass and an
 *           ensemble chorus. The chord moves every DRIFT (20 s .. 5 min): voices on shared
 *           notes hold, the others breathe in anew.
 *   BELLS   soft two-operator FM bells played by four tape loops of unequal length (13, 17, 23, 29
 *           quarter notes), each holding a short phrase that shifts against the others, each its own
 *           shade of bell. EVOLVE changes a note now and then; DENSITY sets how many notes a loop holds.
 *   BASS    a sine and its sub-octave on the chord's root (now and then its fifth), gliding.
 *   PULSE   a soft thump, a closed hat and an open hat, each on its own Euclidean pattern (16, 12 and 7
 *           sixteenths): polyrhythms. HITS sets how many; the patterns turn and change around it.
 *
 * Over it all, the ARC: a slow tide, minutes long, between sparse (fewer bells, a darker vowel, a quieter
 * pulse, more reverb) and full; MOTION sets how far it goes. And rests: with EVOLVE, the pulse
 * sits out a few bars, the bass a chord, a bell loop a pass.
 * Then, after Discreet Music's chain, an Echoplex (160 ms, fed back) and a tape loop (to ~5.6 s, two
 * heads, each repeat darker), and Dattorro's plate (from FoMni), fed generously: the space is most of
 * what is heard.
 * FREEZE holds the chord and lets the plate ring on forever.
 *
 * Threads: en_render() runs in the audio interrupt. Everything else posts commands, which the render
 * drains at the start of a block; the state below marked (UI) is written by the render and only read
 * elsewhere. Float only, no libm: fastmath.h. */
#pragma once
#include <stdint.h>

#define EN_SR 44100.0f
#define EN_NLOOP 4                     /* bell tape loops */
#define EN_LOOP_MAX 29
#define EN_NDRUM 6                     /* pulse: six tracks, each a voice of a chosen machine (T1 the thump, T2 the closed hat, T3 the open hat) */
#define EN_NPAD 4                      /* pad voices */

/* modes: pools relative to the root (bit i: root + i semitones) */
enum { MODE_IONIAN, MODE_DORIAN, MODE_PHRYGIAN, MODE_LYDIAN, MODE_MIXOLYDIAN, MODE_AEOLIAN, MODE_PENT_MAJ,
       MODE_PENT_MIN, EN_NMODES };
extern const char *const EN_MODE_NAME[EN_NMODES];
extern const uint16_t EN_MODE_POOL[EN_NMODES];
extern const char *const EN_NOTE_NAME[12];
extern const uint8_t EN_LOOP_LEN[EN_NLOOP];
extern volatile uint8_t en_drum_len[EN_NDRUM];   /* a track's steps (1..16) */

/* parameters: value ranges in en_param_info() */
enum {
    P_PAD, P_BELLS, P_BASS, P_PULSE,                  /* layer levels */
    P_DENSITY, P_EVOLVE, P_DRIFT, P_HITS,             /* motion */
    P_ECHO, P_ETIME, P_REVERB, P_SIZE,                /* space */
    P_BRIGHT, P_SWELL, P_BTONE, P_MOTION,             /* tone */
    P_TUNE, P_MIDI, P_TEMPO, P_ROOT, P_MODE, P_BOCT,  /* setup, panel encoders, bell octave */
    P_PADTONE,                                        /* the pad's colour, set by the piece: Rhodes, Voices */
    P_BASSOCT, P_GLIDE, P_FIFTH,                      /* bass: its octave, its glide, how often it leans on the fifth */
    P_SWING, P_HATS,                                  /* pulse: swing, the hats' colour */
    P_NRECIPE,                                        /* the pieces' recipes stop here: what follows is remote-only, and
                                                       * every piece starts with its default (en_param_info) */
    P_KDROP = P_NRECIPE, P_KGLIDE, P_KDECAY,          /* pulse: the thump's fall (x0.1), its speed, its decay (ms) */
    P_HDECAY, P_CHOKE,                                /* the closed hat's decay (ms), how fast it chokes the open one (ms) */
    P_BFUND, P_BSUB, P_BHARM, P_BATK, P_BREL, P_BVERB, /* bass: its sine, sub-octave and 2nd harmonic (%), attack and release (ms), reverb send (%) */
    P_EFB, P_PDECAY, P_PDAMP, P_PBW, P_PMOD,          /* space: the tape's feedback (-1 follows Size), the plate's decay (-1: Size), its damping,
                                                       * bandwidth and modulation depth (%) */
    P_XFB, P_XTONE, P_TTONE, P_TLOW, P_WOW,           /* the Echoplex's feedback and tone, the tape's tone and low cut, its wow (per mille) (%) */
    P_ETOREV, P_ERET, P_XRET, P_RRET, P_DRIVE,        /* echoes to the plate, the tape's, the Echoplex's and the plate's return, the output drive (%) */
    P_BIDX0, P_BIDXMAX, P_BIDEC0, P_BIDECSP,          /* bells: the FM index at Bell tone 0 (%) and its extra at 100 (x0.1), the index's decay (ms) at 0 and its extra at 100 */
    P_BRING, P_BTILT, P_BSTRK0, P_BSTRK1, P_BOCTCH, P_BHUM, /* the ring (x0.1 s at middle C), how much longer low bells ring (ms a semitone), the strike's speed
                                                       * (x0.0001) at Bell tone 0 and its extra, the octave's chance (%), the hand's lateness (x10 samples) */
    P_LPAN0, P_LPAN1, P_LPAN2, P_LPAN3,               /* each loop: its place (%), */
    P_LREG0, P_LREG1, P_LREG2, P_LREG3,               /* its register (MIDI), */
    P_LIDX0, P_LIDX1, P_LIDX2, P_LIDX3,               /* its bell's index (%), */
    P_LDEC0, P_LDEC1, P_LDEC2, P_LDEC3,               /* its decay (%), */
    P_LRAT0, P_LRAT1, P_LRAT2, P_LRAT3,               /* its ratio's step from Bell tone's */
    P_RAT0, P_RAT1, P_RAT2, P_RAT3, P_RAT4,           /* the five modulator ratios (x0.01) */
    P_PRISE, P_PHANG, P_PFALL, P_PBREATH,             /* pad: the breath's rise, hang and fall ends (% of it), its length (x0.1 s) */
    P_PQ1, P_PQ2, P_PF2MIX, P_PBODY,                  /* the formants' resonance (%), the second one's level, the low-pass body (%) */
    P_PTRI, P_PSAW, P_PSINE,                          /* Voices' waveform: triangle, saw and sine levels (%) */
    P_RIDX0, P_RIDXB, P_RIDXS, P_RH2,                 /* Rhodes: index base, with Bright, with the breath (%), its second harmonic (%) */
    P_PCUT, P_PSPREAD, P_PLO, P_PHI,                  /* the pad's low-pass base (Hz), its voices' spread (%), the register (MIDI) */
    P_KLVL, P_CLVL, P_OLVL, P_HMETAL, P_HNOISE,       /* pulse: the thump's, the closed and open hats' level (%), the hats' metal and noise (%) */
    P_GBREST, P_GLREST, P_ARCT,                       /* generative: the bass's and the loops' chance to rest with Evolve (%), the arc's time to turn (s) */
    P_CW0, P_CW1, P_CW2, P_CW3, P_CW4, P_CW5, P_CW6,  /* how often the chord moves to each degree of a seven-note scale (x0.1) */
    P_CTLCH, P_CCOUT,                                 /* the control channel (1..16: CC, NRPN, program change in) and CC out, the player's */
    P_MPAD, P_MBELLS, P_MBASS, P_MPULSE,              /* a layer muted (0/1): the player's, never saved and never changed by a piece */
    P_DMODE,                                          /* the drums: 0 generated (the Euclidean rings, Hits), 1 the patterns drawn in each track */
    P_DTRK,                                           /* then six tracks of DP_N settings each: P_TRK(track, DP_*) */
    P_DEND = P_DTRK + 6 * 22 - 1,
    P_AOUT,                                           /* the sound out: 0 speaker and USB, 1 USB only (the speaker and headphones silent while a computer has the FM-1); global */
    P_DVARY, P_DSEED,                                 /* the drums: how much the patterns change bar by bar (%), the seed of the last new pattern (en_generate) */
    P_ENTER,                                          /* a new piece comes in gradually: bars (0 off); the drums enter one track at a time, the bells and bass ease in; global */
    P_DMUTE,                                          /* then six: a drum track muted (0/1): the player's, never saved and never changed by a piece */
    P_DMUTE_END = P_DMUTE + 5,
    P_USBAUDIO,                                       /* the USB audio input: 0 the stereo master, 1 the stems, one channel each (en_stems); global */
    P_CLKIN,                                          /* MIDI clock, start, stop and song position in: 0 ignored, 1 followed; global */
    P_PADIN, P_BELLIN, P_BASSIN,                      /* a layer's notes in, on its MIDI out channel (1, 2, 3): 0 off, 1 played (the layer is a sound module), 2 guide (the notes steer the universe); global */
    P_DRUMIN,                                         /* the drum tracks' notes in (channel 10, a track's Note): 0 off, 1 played; global */
    P_STUTTER,                                        /* the stutter held (0/1): the player's, never saved; the panel's SEL + GLO sets it too */
    P_STDEPTH, P_STRATE, P_STBUILD, P_STSTEP,         /* the stutter's: how many tracks (%), the division (0 auto, 1 halves, 2 thirds, 3 quarters), steps to full, a repeat's velocity step (%); global */
    P_DWAIT, P_DSTAG,                                 /* a new piece's drums: bars before the first track, bars between tracks (-1 auto: from Fade in); global */
    P_STPAD, P_STBELLS, P_STBASS, P_STDRUMS,          /* the stutter on the pad (a gate), the bells and the bass (repeats), and the drum tracks (a mask of 6 bits); global */
    P_GLOBAL_END = P_STDRUMS,
    P_PVOWA, P_PVOWB, P_PVIB, P_PVIBR,                /* the pad's voices: the vowel the colour sweep starts and ends on (0..5), vibrato depth (cents), its rate (tenths of Hz, -1 auto) */
    P_BWAVE, P_BCUT, P_BRES, P_BFENV, P_BDRIVE,       /* the bass: wave (sine, triangle, saw, square), low-pass cutoff (100 open), resonance, how far the envelope opens it, drive */
    P_B3RAT, P_B3LVL, P_BNOISE,                       /* the bells: a third operator's ratio and level, a noise burst on the strike */
    P_DFX,                                            /* then six tracks of two: the track's tone (-100 low-pass .. 100 high-pass), crush */
    P_DFX_END = P_DFX + 11,
    P_LKFOLLOW, P_DVARIETY,                           /* step locks in generated patterns: 0 they stay on the step, 1 they follow their hit; how much the generator varies the hits' own pitch, level, chance and decay (%) */
    P_AUTOPLAY,                                       /* the FM-1 starts playing when it is switched on (0/1, off by default); global */
    P_BMODE, P_BRATE, P_BSHAPE, P_BRANGE, P_BDENS,    /* the bass: 0 drone, 1 arp, 2 pattern, 3 pulse; its rate (1/4, 1/8, 1/8T, 1/16), the arp's order (up, down, up-down, random), its octaves, the density of pattern and pulse (%) */
    P_BGATE, P_BGSPR,                                 /* the bass notes' length (% of the step, 100 legato) and how much it varies (%) */
    P_BHTIME, P_BHVEL, P_BWANDER,                     /* humanise: notes up to N ms late, levels varied (%), the chance a note strays (skipped, an octave off, a neighbour) (%) */
    P_BACKDROP,                                       /* the screen's mandala behind everything: 0 moving, 1 still, 2 off; global */
    P_BSTEPS, P_BROT, P_BACCENT, P_BLEAP,             /* the bass pattern: its length in steps (1..16), the rhythm turned, how much the downbeat stands out (%), how far it leaps from the root (%) */
    P_B2LVL, P_B2SHAPE, P_B2OCT, P_BDETUNE,           /* the bass's second oscillator: its level (0 off), its wave (0 sine, 100 triangle, 200 saw, 300 square, between them a blend), its octave from the note, the detune between the two (cents) */
    P_BWARP1, P_BWARP2,                               /* each oscillator's warp (50: none): a square's pulse width, the other waves' skew (phase distortion) */
    P_DRREST,                                         /* the drums' chance (per mille per Evolve %, 15 as it was) to rest a few bars */
    P_DROP, P_DRLEN, P_DRRND, P_DRLAY, P_DRDRM,       /* drop-outs: the chance each bar one of the chosen parts drops out (%), for how long (1/2, 1, 2, 4, 8 bars), how loosely (%), which layers (bits: pad, bells, bass) and drum tracks (a mask of 6) */
    P_ASTUT, P_AEVERY, P_ACHANCE, P_ALEN, P_ARAND,    /* the stutter by itself: on/off, every how many bars it is due, the chance it comes (%: 100 regular), how long it lasts (1/16, 1/8, 1/4, 1/2, 1 bar, 2 bars), how loosely (%) */
    P_DEEP,                                           /* the layer buttons also step into the Deep pages (1), or only Play and Shape (0); global */
    P_NPARAMS
};
/* a drum track's settings (offsets from its first), and what each means by machine (editor: web/editor/kit.js) */
enum { DM_OFF, DM_KICK, DM_SNARE, DM_METAL, DM_FM, DM_TONE, DM_NOISE, DM_N };
enum { DP_MACH, DP_PITCH, DP_FOLLOW, DP_DECAY, DP_SWEEP, DP_SWEEPT, DP_COLOUR, DP_SHAPE, DP_TONE, DP_LEVEL, DP_PAN, DP_REVERB,
       DP_ECHO, DP_CHOKES, DP_NOTE, DP_HLO, DP_HHI, DP_ALO, DP_AHI, DP_STEPS, DP_GHITS, DP_GTURN, DP_N };
#define P_TRK(t, k) (P_DTRK + (t) * DP_N + (k))
_Static_assert(P_DEND == P_DTRK + 6 * DP_N - 1, "a track has DP_N settings");
typedef struct {
    const char *name;
    int16_t lo, hi, def;
} en_param_t;
const en_param_t *en_param_info(int i);
/* the drum machines' names ("Kick"), for the screen and the voice list */
const char *en_machine_name(int m);
void en_param_text(int i, int v, char *buf);   /* the value as the screen shows it (10 bytes) */

/* commands (main loop -> render) */
void en_init(void);
void en_set(int param, int value);
void en_pool(uint32_t pool);                   /* the scale, relative to the root (bit 0 always set) */
void en_play(int on);                          /* the universe grows / rests (the tails ring on) */
void en_next(void);                            /* the next chord: on the next bar (now while resting) */
void en_freeze(int on);
void en_seed(uint32_t s);                      /* stir some entropy into the generators */
void en_panic(void);                           /* everything quiet, now */
void en_trigger(int track, int vel);           /* a drum track plays once (the editor's audition); vel 0..127 (100: a plain hit) */
/* STEP LOCKS (a drum track's step plays differently): a key is track << 9 | step << 5 | field. A field 0..8 is a track setting by its DP_
 * offset (DP_MACH..DP_TONE), the value being what the setting is on that step; LF_VEL the hit's velocity (1..100), LF_PROB the chance
 * it plays (0..100). LOCK_NONE (as a value) takes a lock away. The list is the piece playing's: a piece change clears and sends it again */
#define LOCK_KEY(t, s, f) ((t) << 9 | (s) << 5 | (f))
#define LOCK_NONE (-32768)
#define LOCK_MAX 96
enum { LF_VEL = 24, LF_PROB = 25 };
void en_lock(int key, int value);
void en_locks_clear(void);
void en_stutter(int on);                       /* held: every drum track that is on repeats its hits, each to its own degree */
void en_regrow(void);                          /* a new piece: fresh loops, the home chord */
/* MIDI clock in (as FoMni): ticks drive the 1/16 grid (6 a step) while they keep coming */
enum { EN_CLK_TICK, EN_CLK_START, EN_CLK_CONTINUE, EN_CLK_STOP };
void en_clock(int msg);                               /* MIDI clock in, a tick drives the pulse itself (no times: the tests) */
void en_clock_t(int msg, uint32_t t24);               /* the same with when it came in (plat_ticks24): the tempo is measured, the pulse clock follows it */
void en_now(uint32_t t24);                            /* the time the render about to run begins (before en_render) */
void en_note_in(int ch, int note, int vel);           /* a note in on MIDI channel ch (0..15), vel 0 ends it (Pad / Bells / Bass / Drums in) */
extern volatile uint8_t en_own;                       /* bit 0 pad, 1 bells, 2 bass: played or guided from MIDI in; bit 3: a drum track is */
void en_song_pos(int sixteenths);                     /* Song Position Pointer */
extern volatile uint16_t en_ext_bpm;                  /* the clock's tempo, measured (0: not known) */

/* the render (audio ISR): n stereo frames, 24-bit in int32; gain Q12 (the MASTER pot) */
void en_render(int32_t *out_lr, uint32_t n, uint32_t gain_q12);

/* the stems (USB audio input, P_USBAUDIO): the layers and tracks each on its own channel, dry (no echo or reverb: those are
 * shared), after the layers' mutes and the drive but not MASTER, 16-bit. Channels: pad L R, bells L R, bass, drum tracks 1..6 */
#define EN_NSTEM 11
#define EN_STEM_FRAMES 256
#define EN_SCOPE_N 512
void en_scope(int src);                        /* the scope's source: 0 off, 1 the mix, 2 pad, 3 bells, 4 bass, 5 all the drums, 6..11 one drum track */
const int8_t *en_scope_buf(uint32_t *w);       /* its ring (EN_SCOPE_N bytes, every fourth sample) and how many were written: the newest is at (w - 1) % EN_SCOPE_N */
void en_stems(int on);                         /* on: the next renders also make the stems */
const int16_t *en_stems_out(void);             /* the stems of the last en_render (n frames of EN_NSTEM, interleaved), 0 when off or not made */

/* MIDI out, from the render: the app sends it (USB); status, data 1, data 2 */
void en_midi_out(uint32_t st, uint32_t d1, uint32_t d2);

/* state for the screen (UI) */
extern volatile uint8_t en_playing, en_frozen, en_ext;
extern volatile uint8_t en_chord[EN_NPAD];     /* the chord's notes (MIDI), pad voices' targets */
extern volatile uint8_t en_chord_root;         /* the chord's root, MIDI pitch class 0..11 */
extern volatile uint8_t en_chord_n;            /* its distinct tones: 3 or 4 */
extern volatile float en_drift;                /* 0..1: how far to the next chord */
extern volatile float en_pad_level, en_bass_level;
extern volatile uint8_t en_loop_pos[EN_NLOOP];
extern volatile int8_t en_loop_note[EN_NLOOP][EN_LOOP_MAX];   /* -1 rest, else the slot's offset */
extern volatile float en_loop_glow[EN_NLOOP];  /* 0..1: a bell just rang from this loop */
extern volatile uint8_t en_drum_pos[EN_NDRUM];
extern volatile uint32_t en_drum_pat[EN_NDRUM];/* bit i: a hit on step i */
extern volatile uint32_t en_drum_acc[EN_NDRUM];/* bit i: step i is an accent */
extern volatile float en_drum_glow[EN_NDRUM];
extern volatile int8_t en_drum_hit[EN_NDRUM][16];     /* generated: each step's hit number in the unturned ring (what a lock follows), -1 a rest */
extern volatile uint16_t en_drum_lockm[EN_NDRUM];     /* the steps of each track that have a lock of the player's (for the screen) */
extern volatile uint32_t en_bars;              /* sixteenths played since start (for tests) */
extern volatile float en_arc;                  /* the arc, -1 sparse .. +1 full (times Motion) */
extern volatile uint8_t en_pulse_rest;         /* the pulse is sitting a few bars out */
extern volatile uint8_t en_pad_note[EN_NPAD];  /* the note each voice sings now (MIDI) */
extern volatile float en_pad_amp[EN_NPAD];     /* and how loud */

/* the pure parts, for the tests and the screen */
/* A new set of patterns: for every track whose machine is not Off, its steps, generated hits and turn, each drawn from its
 * machine's ranges by the seed (the same seed, the same patterns). p is a project's settings (P_NPARAMS); only those change */
void en_generate(int16_t *p, uint32_t seed);
/* A track's machine was just set: if it has no generated hits, it gets its machine's (a track turned on plays); 1 if it changed p */
int en_track_on(int16_t *p, int track);
uint32_t en_euclid(int k, int n, int rot);     /* Bjorklund's pattern, as a bitmask (bit 0 = step 0) */
int en_scale(uint32_t pool, int *steps);       /* the pool's pitch classes (relative), ascending; count */
/* the chord on scale degree deg: its tones (MIDI pitch classes, absolute), 3 or 4 of them; count */
int en_chord_tones(uint32_t pool, int root, int deg, int *pcs);
/* voice leading: new pad notes for the tones, each voice moving as little as possible, all in lo..hi */
void en_voice_lead(const int *from, const int *pcs, int ntones, int *to, int lo, int hi);
const char *en_chord_name(const int *pcs, int n, char *buf);   /* "Em7", "Dsus4", "C" ... */

/* the pieces: recipes for every parameter (Tune and MIDI out included, but they are the player's) */
#define EN_NPIECES 8
const char *en_piece_name(int i);
void en_piece(int i, int16_t *par, uint16_t *pool);
int en_piece_value(int i, int p);     /* one setting of piece i's recipe (the kit's drums included), without building them all */
