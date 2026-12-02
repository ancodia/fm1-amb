/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* KHARAYO app: the project (everything that is saved), the app's entry points and its half of the contract with
 * fm1-base (device/unity.c, host/plat_host.c). */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "amb.h"

#define APP_NAME "KHARAYO"
#define APP_TAGLINE "[tagline]"      /* under the name on the start-up screen (ui.c app_splash) */
#define APP_SPLASH                       /* the start-up screen is the app's: the mandala and the name (fm1-base calls app_splash) */
void app_splash(void);
#define APP_BLOCK 256u                   /* frames per audio block: 5.8 ms at 44.1 kHz */
#ifdef APP_VERSION                       /* a release build passes its own (tools/build.py --release) */
#define EN_VERSION APP_VERSION
#else
#define EN_VERSION "DEV"
#endif

/* the store: the project at 0xFC000 and the panel calibration at 0xDC000, where KHARAYO 0.9 kept them (an update keeps
 * the pieces) */
enum { OBJ_PROJ, OBJ_PANEL, OBJ_KIT, OBJ_LOCK, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDA000u, 0xD8000u}   /* (OBJ_LOCK: the step locks, below the kit) */
#define PROJ_MAGIC 0x3152484Bu           /* "KHR1" */
#define PROJ_FORMAT 5u                   /* 5: room for PROJ_NPAR_MAX settings and the count saved, so a new setting
                                          * needs no new format (3 and 4 are carried over; older give the recipes) */
#define PROJ_NPAR_MAX 352                /* settings a piece can hold (P_NPARAMS must not pass it; the rest of the room is for new ones). 320 until the
                                          * step locks and the bass patterns: an OBJ_KIT of that time (kit_disk_v1_t) still loads */
#define PROJ_NPAR_DISK 160               /* the first of them are stored in OBJ_PROJ (format 5, as ever); the rest in OBJ_KIT */
#define KIT_NPAR (PROJ_NPAR_MAX - PROJ_NPAR_DISK)
#define KIT_NPAR_V1 160                  /* the kit object's settings when PROJ_NPAR_MAX was 320 */
#define NPIECES EN_NPIECES
#define PIECE_NAME 11                    /* characters of a piece's name */
#define APP_SYSEX                        /* app_sysex (remote.c): the editor's frames, F0 7D 41 */
int app_sysex(const uint8_t *p, uint32_t n);

_Static_assert(P_NPARAMS <= PROJ_NPAR_MAX, "more settings than the project has room for");
typedef struct {
    int16_t par[PROJ_NPAR_MAX];
    uint16_t pool;
} slot_t;

typedef struct {
    uint16_t key;                        /* amb.h LOCK_KEY */
    int16_t v;
} lock_t;

typedef struct {                         /* in RAM: every setting of the piece playing and of each piece */
    uint32_t magic, format;
    int16_t par[PROJ_NPAR_MAX];          /* the piece playing, as it is now (amb.h P_*) */
    uint16_t pool;                       /* its scale, relative to the root (bit 0 = the root) */
    uint8_t leds;                        /* lights: 0 off, 1 keys and the buttons' glow, 2 keys only */
    uint8_t piece;                       /* which piece */
    uint16_t npar;                       /* how many settings were saved: those after it take their defaults */
    uint32_t seq;                        /* the save the two stored objects belong to */
    slot_t slot[NPIECES];                /* every piece as it was left (Tune and MIDI out are global) */
    char name[NPIECES][PIECE_NAME + 1];  /* the pieces' own names (the player's; empty: the recipe's) */
    lock_t lock[NPIECES][LOCK_MAX];      /* each piece's step locks, by key (the piece playing's are the ones in play) */
    uint8_t nlock[NPIECES];
} project_t;

/* on flash: OBJ_PROJ is format 5 as it always was (the first PROJ_NPAR_DISK settings; seq in rsv), OBJ_KIT has the rest of
 * them, and is used only if its seq is the project's (a save torn between the two gives the rest their defaults) */
typedef struct {
    int16_t par[PROJ_NPAR_DISK];
    uint16_t pool;
} slot_disk_t;
typedef struct {
    uint32_t magic, format;
    int16_t par[PROJ_NPAR_DISK];
    uint16_t pool;
    uint8_t leds, piece;
    uint16_t npar;                       /* settings saved, at most PROJ_NPAR_DISK */
    slot_disk_t slot[NPIECES];
    uint32_t seq;
    uint8_t rsv[12];
} project_disk_t;
_Static_assert(sizeof(project_disk_t) <= 3840, "the project must fit one stored object (plat.h PLAT_STORE_MAX)");
#define KIT_MAGIC 0x314B484Bu            /* "KHK1" */
typedef struct {
    uint32_t magic, seq;
    uint16_t npar;                       /* the settings in all, when saved */
    int16_t par[KIT_NPAR];
    int16_t slot[NPIECES][KIT_NPAR];
    char name[NPIECES][PIECE_NAME + 1];  /* added later: an older object ends before it */
} kit_disk_t;
_Static_assert(sizeof(kit_disk_t) <= 3840, "the kit must fit one stored object (plat.h PLAT_STORE_MAX)");
typedef struct {                         /* the kit object as it was with 160 settings in it: told from the new by its size */
    uint32_t magic, seq;
    uint16_t npar;
    int16_t par[KIT_NPAR_V1];
    int16_t slot[NPIECES][KIT_NPAR_V1];
    char name[NPIECES][PIECE_NAME + 1];
} kit_disk_v1_t;
_Static_assert(sizeof(kit_disk_v1_t) < sizeof(kit_disk_t) - sizeof(((kit_disk_t *)0)->name), "an old kit object is told from a new one by its size");

#define LOCK_MAGIC 0x314C484Bu           /* "KHL1" */
typedef struct {                         /* OBJ_LOCK: the step locks, of the save its seq says (a torn save gives none) */
    uint32_t magic, seq;
    uint8_t nlock[NPIECES];
    lock_t lock[NPIECES][LOCK_MAX];
} lock_disk_t;
_Static_assert(sizeof(lock_disk_t) <= 3840, "the locks must fit one stored object (plat.h PLAT_STORE_MAX)");

extern project_t proj;

void project_defaults(void);
int project_load(void);                  /* 0 = loaded; else defaults are in place */
int project_save(void);                  /* 0 = saved and verified */
void project_apply(void);                /* every value to the engine (boot, load) */
const char *piece_name(int i);
int project_lock_get(int key);           /* a step lock of the piece playing (amb.h LOCK_KEY), LOCK_NONE if none */
int project_lock_set(int key, int v);    /* sets it (LOCK_NONE: takes it away) here and in the engine: 0, or -1 when the piece has LOCK_MAX of them */
void project_locks_apply(void);          /* the piece playing's locks to the engine (a piece taken up, a load) */
int project_locks_in(int d, int s);      /* how many locks the piece playing has on track d's step s (any field) */
void project_locks_drop(int d, int s);   /* takes away every lock of that step (s < 0: of the whole track; d < 0: all of the piece) */
void project_piece(int i);               /* the playing piece kept, piece i taken up as it was left */

void ui_init(void);
void ui_frame(void);
void ui_input_only(void);
int ui_dirty(void);
void ui_say(const char *a, const char *b);

/* the contract: the platform calls these */
void app_init(void);                     /* boot: the engine, then the saved project (or the defaults) */
void app_render(int32_t *lr, uint32_t n, uint32_t gain_q12);   /* audio interrupt: n stereo frames, 24-bit */
void app_panic(void);                    /* silence now (before an update rewrites the flash) */
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);

/* Audio out "USB only" (P_AOUT, ui.c usb_sound): the speaker and headphones get no sound while a computer has the FM-1, and
 * the USB audio input the whole of it (fm1-base's "USB audio full": the render at full level, MASTER after the tap). The
 * gain for the speaker is APP_GAIN: 0 while muted; app_render then takes MASTER's gain itself, so MASTER is the USB level. */
extern volatile uint8_t app_spk_mute;
#define APP_GAIN(m) (app_spk_mute ? 0u : ((m) * (m) >> 12))

/* the host simulator's part (app/host.c): KHARAYO's checks, its commands, the screen reader's dump */
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
#define APP_HOST_CMD
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d);
#define APP_HOST_SPEAKDUMP
void app_speak_dump(void);
#define APP_HOST_REBOOT
void app_host_reboot(void);              /* the project forgotten, as RAM is at a restart */
