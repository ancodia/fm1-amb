/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 dregan.dev */
/* What is on the flash: the formats of the stored objects (OBJ_PROJ, OBJ_KIT, OBJ_LOCK, app.h's store map) and their magics. Only project.c reads and
 * writes them (project_load / project_save, which turn them into and from project_t), and the host simulator's migration checks (host.c) make old ones.
 * The RAM side, project_t, is app.h's. */
#pragma once
#define PROJ_MAGIC 0x3152484Bu           /* "KHR1" */
#define PROJ_FORMAT 5u                   /* 5: room for PROJ_NPAR_MAX settings and the count saved, so a new setting
                                          * needs no new format (3 and 4 are carried over; older give the recipes) */
#define PROJ_NPAR_DISK 160               /* the first of them are stored in OBJ_PROJ (format 5, as ever); the rest in OBJ_KIT */
#define KIT_NPAR (PROJ_NPAR_MAX - PROJ_NPAR_DISK)
#define KIT_NPAR_V1 160                  /* the kit object's settings when PROJ_NPAR_MAX was 320 */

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

