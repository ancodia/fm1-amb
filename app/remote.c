/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* Remote control on the device: a DAW or the editor sets any setting over USB (or the TRS jack, for CC), and sees
 * what the panel changes. The protocol is remote_core.c's. Part of the unity build, after ui.c (it sets settings as
 * the knobs do: knob_set, set_mode, set_piece).
 *
 *   in   on the control channel (P_CTLCH): CC (the CC map), NRPN (every setting), program change (the piece);
 *        SysEx F0 7D 41 .. F7 (any channel: SysEx has none)
 *   out  a setting changed by the panel or a new piece goes out as its CC (or NRPN where it has no CC), when CC out is on,
 *        a few a frame. A setting set from the computer is not sent back to it. */

static int16_t rc_shadow[P_NPARAMS];             /* what the computer was last told or told us */
static uint8_t rc_shadow_ok, rc_piece;           /* rc_piece: the piece the computer was last told or told us */
static int rc_cursor;
static rc_nrpn_t rc_nr;

static void remote_set(int p, int v, int say_it)   /* as a knob: kept, sent to the engine, marked unsaved */
{
    if (p == P_MODE)
        set_mode(v);
    else {
        knob_set(p, v);
        if (say_it && !rc_retired(p)) {          /* one setting from the computer: its name and value on the screen, as a knob's turn shows */
            char t[12];
            en_param_text(p, proj.par[p], t);
            ui_say(en_param_info(p)->name, t);
        }
    }
    rc_shadow[p] = proj.par[p];                  /* it came from the computer: not sent back */
}

/* one incoming message; 1 if it was the remote's */
static int remote_midi(uint32_t pkt)
{
    uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
    int p, v;
    if ((int)(st & 0xFu) != proj.par[P_CTLCH] - 1)
        return 0;
    if ((st & 0xF0u) == 0xB0u) {
        if (rc_nrpn_cc(&rc_nr, (int)d1, (int)d2, &p, &v)) {
            undo_off = 1;                        /* (a DAW's lane is not kept as undo steps) */
            remote_set(p, v, 1);
            undo_off = 0;
            return 1;
        }
        p = rc_param_of_cc((int)d1);
        if (p >= 0) {
            undo_off = 1;
            remote_set(p, rc_value_of_cc(p, (int)d2), 1);
            undo_off = 0;
        }
        return p >= 0 || d1 == 99 || d1 == 98 || d1 == 6 || d1 == 38;
    }
    if ((st & 0xF0u) == 0xC0u) {                 /* program change: the piece */
        if ((int)(d1 % NPIECES) != proj.piece)
            set_piece((int)(d1 % NPIECES));
        rc_piece = proj.piece;                   /* it came from the computer: not sent back */
        return 1;
    }
    return 0;
}

static void rc_out(int cc, int v)
{
    uint32_t st = 0xB0u | (uint32_t)(proj.par[P_CTLCH] - 1);
    plat_midi_out(st >> 4 | st << 8 | (uint32_t)cc << 16 | (uint32_t)v << 24);
}

static uint8_t rc_reply[RC_MAX + 8];
static rc_sets_t rc_sets;

/* LOCKS: the step locks of the piece playing, as the protocol says (remote_core.c) */
static uint32_t remote_locks(uint8_t *o)
{
    const lock_t *l = proj.lock[proj.piece];
    uint32_t n = 0;
    int i;
    o[n++] = 0xF0, o[n++] = 0x7D, o[n++] = 0x41, o[n++] = 0x0F;
    rc_put2(o + n, proj.nlock[proj.piece]), n += 2;
    for (i = 0; i < proj.nlock[proj.piece]; i++) {
        rc_put2(o + n, l[i].key), n += 2;
        rc_put3(o + n, l[i].v), n += 3;
    }
    o[n++] = 0xF7;
    return n;
}
static uint32_t rc_lock_sig(void)                 /* what the computer was last given of the locks: a sum of the list and the piece */
{
    uint32_t h = 2166136261u ^ proj.piece, i;
    for (i = 0; i < proj.nlock[proj.piece]; i++)
        h = (h ^ proj.lock[proj.piece][i].key) * 16777619u, h = (h ^ (uint16_t)proj.lock[proj.piece][i].v) * 16777619u;
    return h;
}
static uint32_t rc_lock_seen;

#define RC_PER_FRAME 8                           /* messages a frame (an NRPN is four) */
static void remote_tick(void)
{
    int budget = RC_PER_FRAME, n;
    if (!rc_shadow_ok) {                         /* the project as loaded: nothing to announce */
        memcpy(rc_shadow, proj.par, sizeof rc_shadow);
        rc_piece = proj.piece;
        rc_lock_seen = rc_lock_sig();
        rc_shadow_ok = 1;
        return;
    }
    if (!proj.par[P_CCOUT] || plat_midi_out_room(TO_USB) < 16u)
        return;
    if (rc_lock_sig() != rc_lock_seen && plat_sysex_room() >= 520u) {   /* the panel changed the step locks (or the piece): the whole list, unasked */
        const uint32_t n = remote_locks(rc_reply);
        rc_lock_seen = rc_lock_sig();
        plat_sysex_send(rc_reply, n);
    }
    if (rc_piece != proj.piece) {                /* the panel chose a piece: a program change, as the computer's own would be */
        const uint32_t st = 0xC0u | (uint32_t)(proj.par[P_CTLCH] - 1);
        plat_midi_out(st >> 4 | st << 8 | (uint32_t)proj.piece << 16);
        rc_piece = proj.piece;
    }
    for (n = 0; n < P_NPARAMS && budget > 0; n++) {
        int p = (rc_cursor + n) % P_NPARAMS, cc;
        if (rc_shadow[p] == proj.par[p])
            continue;
        cc = rc_cc_of(p);
        if (cc >= 0) {
            rc_out(cc, rc_cc_of_value(p, proj.par[p]));
            budget--;
        } else if (budget >= 4) {
            int d = proj.par[p] - en_param_info(p)->lo;
            rc_out(99, p >> 7);
            rc_out(98, p & 0x7F);
            rc_out(6, d >> 7);
            rc_out(38, d & 0x7F);
            budget -= 4;
        } else {
            break;
        }
        rc_shadow[p] = proj.par[p];
        rc_cursor = (p + 1) % P_NPARAMS;
    }
}


/* VOICES and VOICE (remote_core.c): the voice library over SysEx. The answer is built here, where the library is */
static uint32_t remote_name(uint8_t *o)           /* NAME: the piece's name, after setting it if asked (empty: the recipe's) */
{
    const int p = rc_sets.ventry;
    const char *s;
    uint32_t n = 0;
    int i;
    if (rc_sets.vkind) {
        for (i = 0; i < PIECE_NAME; i++)
            proj.name[p][i] = i < rc_sets.vtrack ? rc_sets.name[i] : 0;
        proj.name[p][PIECE_NAME] = 0;
        mark_dirty();
    }
    s = piece_name(p);
    for (i = 0; s[i]; i++)
        ;
    o[n++] = 0xF0, o[n++] = 0x7D, o[n++] = 0x41, o[n++] = 9, o[n++] = (uint8_t)p, o[n++] = (uint8_t)i;
    for (i = 0; s[i]; i++)
        o[n++] = (uint8_t)s[i];
    o[n++] = 0xF7;
    return n;
}

static uint32_t remote_voices(uint8_t *o)
{
    const int kind = rc_sets.vkind;
    uint32_t n = 0;
    o[n++] = 0xF0, o[n++] = 0x7D, o[n++] = 0x41;
    if (rc_sets.vcmd == 8) {                      /* VOICE: the entry into the layer (drum: the track); the entry as the library numbers it */
        if (!voice_apply(kind, rc_sets.ventry, rc_sets.vtrack)) {
            o[n++] = 0x7F, o[n++] = 3;
        } else {
            o[n++] = 8, o[n++] = (uint8_t)kind;
            o[n++] = (uint8_t)(rc_sets.ventry >> 7 & 0x7F), o[n++] = (uint8_t)(rc_sets.ventry & 0x7F);
            o[n++] = (uint8_t)rc_sets.vtrack;
        }
    } else {                                      /* VOICES: the names from START that fit */
        const int total = voices_count(kind);
        int i, cnt = 0, at;
        uint32_t head;
        o[n++] = 7, o[n++] = (uint8_t)kind;
        o[n++] = (uint8_t)(total >> 7 & 0x7F), o[n++] = (uint8_t)(total & 0x7F);
        o[n++] = (uint8_t)(rc_sets.ventry >> 7 & 0x7F), o[n++] = (uint8_t)(rc_sets.ventry & 0x7F);
        head = n++;                               /* N, below */
        for (i = rc_sets.ventry; i < total && cnt < 24; i++) {
            char nm[VOICE_LABEL];
            voice_label(kind, i, nm, VOICE_LABEL);
            for (at = 0; nm[at]; at++)
                ;
            o[n++] = (uint8_t)at;
            for (at = 0; nm[at]; at++)
                o[n++] = (uint8_t)(nm[at] & 0x7F);
            cnt++;
        }
        o[head] = (uint8_t)cnt;
    }
    o[n++] = 0xF7;
    return n;
}

/* USOUNDS, USAVE, UDEL, UNAME: the player's own sounds (usound.c) */
static uint32_t remote_usound(uint8_t *o)
{
    const int kind = rc_sets.vkind;
    uint32_t n = 0;
    int id = -9, i, at;
    o[n++] = 0xF0, o[n++] = 0x7D, o[n++] = 0x41;
    switch (rc_sets.vcmd) {
    case 0x0A:
        o[n++] = 0x0A, o[n++] = (uint8_t)kind, o[n++] = (uint8_t)usounds_count(kind);
        for (i = 0; i < usounds_count(kind); i++) {
            const char *nm = usound_name(kind, i);
            for (at = 0; nm[at]; at++)
                ;
            o[n++] = (uint8_t)usound_id(kind, i), o[n++] = (uint8_t)usound_machine(kind, i), o[n++] = (uint8_t)at;
            for (at = 0; nm[at]; at++)
                o[n++] = (uint8_t)(nm[at] & 0x7F);
        }
        o[n++] = 0xF7;
        return n;
    case 0x0C: id = usound_save(kind, rc_sets.vtrack, rc_sets.ventry == 0x7F ? 0xFF : rc_sets.ventry, rc_sets.name, rc_sets.vlen); break;
    case 0x0D: id = usound_delete(kind, rc_sets.ventry); break;
    default: id = usound_rename(kind, rc_sets.ventry, rc_sets.name, rc_sets.vlen); break;
    }
    if (id < 0) {
        o[n++] = 0x7F, o[n++] = (uint8_t)(id == -1 ? 4 : id == -2 ? 5 : 3);
    } else {
        o[n++] = rc_sets.vcmd, o[n++] = (uint8_t)kind, o[n++] = (uint8_t)id;
    }
    o[n++] = 0xF7;
    return n;
}

/* SysEx from USB: ours if F0 7D 41; the answer goes back at once */
int app_sysex(const uint8_t *p, uint32_t n)
{
    uint32_t out_n;
    int i;
    if (!rc_sysex(p, n, proj.par, rc_reply, &out_n, &rc_sets))
        return 0;
    for (i = 0; i < rc_sets.n; i++)
        remote_set(rc_sets.p[i], rc_sets.v[i], rc_sets.n == 1);   /* (a bulk SET, a piece or the editor's twin, says nothing) */
    if (rc_sets.trig >= 0)
        en_trigger(rc_sets.trig, rc_sets.trig_vel);
    if (rc_sets.regen)
        regenerate();
    if (rc_sets.lcmd) {                           /* step locks: set as the panel would (a step turned on by one of them is the computer's to set), answered with all */
        int k;
        undo_begin();
        for (k = 0; k < rc_sets.nl; k++)
            lock_write(rc_sets.lkey[k], rc_sets.lval[k]);
        undo_end();
        out_n = remote_locks(rc_reply);
        rc_lock_seen = rc_lock_sig();
    }
    if (rc_sets.vcmd == 9)
        out_n = remote_name(rc_reply);
    else if (rc_sets.vcmd >= 0x0A)
        out_n = remote_usound(rc_reply);
    else if (rc_sets.vcmd)
        out_n = remote_voices(rc_reply);
    if (out_n > 4 && rc_reply[3] == 1 && rc_reply[out_n - 1] == 0xF7u) {   /* HELLO: the piece playing, as one byte more, ... */
        const uint32_t th = rc_table_hash();     /* ... and the table's hash, four 7-bit bytes (a computer that has the table need not read it) */
        rc_reply[out_n - 1] = (uint8_t)proj.piece;
        rc_reply[out_n++] = (uint8_t)(th >> 21 & 0x7Fu);
        rc_reply[out_n++] = (uint8_t)(th >> 14 & 0x7Fu);
        rc_reply[out_n++] = (uint8_t)(th >> 7 & 0x7Fu);
        rc_reply[out_n++] = (uint8_t)(th & 0x7Fu);
        rc_reply[out_n++] = 0xF7u;
    }
    if (out_n)
        plat_sysex_send(rc_reply, out_n);
    return 1;
}
