/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - what a SETUP looks like in flash, and reading one. The firmware uses this (app_setup.inc), and so does the page that makes
 * MIDI files (tools/n434/midi/midi.c), so that both always read the same.
 *
 * Needs: ov_buf (the work buffer), NTRK, NSLOTS, SC_N, tmp_patch, and what setup_store.h needs. */
#ifndef N434_SETUP_READ_H
#define N434_SETUP_READ_H
#include "setup_steps.h"

typedef struct {
    uint8_t  used, rset, rstyle, rgrid, rkeys, fx, mute, swing, scale;
    int8_t   transp, oct[NTRK], send[N434FX_PARTS];
    uint8_t  level[NTRK];
    N434DrumSet set;
    uint16_t slot[N434FX_PARTS], v[N434FX_PARTS][N434_NPARAMS];
} Setup;
/* The patterns of ROLL and the song as v1.3 .. v1.5 stored them, four patterns per track: only read. */
#define SQ_NPAT 4u
typedef struct { uint8_t bars, on, n; struct { uint8_t start, note, len, vel; } note[N434_ROLL_NOTES]; } OldRoll;
#define SQ_VER  2u                                      /* 1 (v1.3.0): up to and including song */
typedef struct {
    uint8_t tag, ver, stop, ed;                         /* ed: 0 = no edited rhythm or arpeggio, 1 = a rhythm, 2.. = an arpeggio of track ed - 2 */
    OldRoll pat[N434FX_PARTS][SQ_NPAT]; N434SongLine song[N434_SONG_LINES];
    uint8_t ed_no; N434ArpStyle ed_st;                  /* of which number it is */
} SetupSeq;
#define SQ_V1 ((uint32_t)offsetof(SetupSeq, ed_no))
/* All of a SETUP of v1.5: only read, and never changed. */
typedef struct { uint8_t tag, ver, spare[2]; Setup s; SetupSeq q; } SetupRec;
#define SREC_TAG 'S'
#define SREC_VER 1u
/* All of a SETUP from v1.6 on (v1.5 can't read it and calls the number EMPTY). FIXED: never change or move what is here; a small new
 * thing goes in spare, a larger one behind the packed patterns (after plen bytes), and 0 means "as before" in both.
 * notes: only the patterns that aren't as new, each: track * 16 + pattern | bars (0, 1, 2 = 1, 2, 4) << 6; notes | PLAY << 7;
 * then per note 26 bits: start 6, pitch 7, length - 1 6, velocity 7; filled up to a whole byte. */
typedef struct {
    uint8_t tag, ver, ed, ed_no; Setup s; uint16_t plen; uint8_t stop, steps, spare[16];   /* ed, ed_no, stop: as in SetupSeq */
    N434SongLine song[N434_SONG_LINES]; N434ArpStyle ed_st;
    uint8_t notes[];
} SetupRec2;
#define SREC_VER2 2u
/* steps (v1.7): bit 0: a Steps comes right behind the packed patterns, bit 1: MOTION plays. 0 = none of it. */
#define ST_HAS 1u
#define ST_PLAY 2u
/* CHANCE per note (v1.8): spare[0] | spare[1] << 8 bytes, behind the patterns and the Steps. For each pattern that has any: track * 16 + pattern,
 * then per note, in the order of the packed pattern, 4 bits miss (n434_roll.h), the first note in the low half. Older versions play them always. */
/* need: spare[6]. 0 = every version from v1.8.0 on can play this SETUP. A later version that stores something here that v1.8.0 would play wrong or
 * lose in a new save (more in spare or in steps, a new effect or sound setting) writes 1 or more, and older versions leave the SETUP alone: "NEEDS NEWER N434". */
#define SREC_NEED 0u
/* GROOVE (v1.8): spare[2] to spare[5], the lowest byte first, as groove_bits() makes them (n434_player.h). The settings have the same bits in rkeys, above bit 0. */
_Static_assert(sizeof(Steps) == 264u && offsetof(SetupRec2, steps) == offsetof(SetupRec2, stop) + 1u, "fixed too");
#define PK_ROOM ((uint32_t)(SS_MAX - sizeof(SetupRec2)))
_Static_assert(offsetof(SetupRec2, s) == offsetof(SetupRec, s), "Setup is in the same place in both");
_Static_assert(N434FX_PARTS * N434_NPAT <= 64 && N434_NPAT == 16, "track and pattern in 6 bits");
_Static_assert(PK_ROOM >= N434FX_PARTS * 8u * (2u + (N434_ROLL_NOTES * 26u + 7u) / 8u), "eight full patterns per track always fit");
_Static_assert(SS_MAX <= sizeof ov_buf, "a SETUP fits the work buffer");
_Static_assert(sizeof(Setup) == 1034u && sizeof(SetupSeq) == 3835u && sizeof(SetupRec) == 4874u, "the layout of a SETUP is fixed: old ones must stay readable");
_Static_assert(sizeof(SetupRec) <= SS_MAX && sizeof(SetupRec) <= sizeof ov_buf && _Alignof(SetupRec) <= 4, "a SETUP fits its place and the work buffer");
_Static_assert(NSETUP <= 32u, "a bit each in su_used");
static SetupRec *const srec = (SetupRec *)ov_buf;       /* the SETUP being read or written */
static SetupRec2 *const srec2 = (SetupRec2 *)ov_buf;
static SetupSeq *const sq = &((SetupRec *)ov_buf)->q;
static struct { const uint8_t *ch, *ch_end; const N434SongLine *song; const N434ArpStyle *ed_st; uint8_t stop, ed, ed_no, v2, play; const uint8_t *st; uint32_t groove; } sr;   /* where su_get found it */

#ifndef NDEMO
#define NDEMO 0
#endif
#ifndef NLOAD
#define NLOAD (NSETUP + NDEMO)
#endif
static int su_read(int32_t n)
{
#if defined(N434_DEMOS)
    if (n >= (int32_t)NSETUP && n < (int32_t)NLOAD) { uint32_t k = demo_len[n - (int32_t)NSETUP]; memcpy(ov_buf, demo_at[n - (int32_t)NSETUP], k); memset(ov_buf + k, 0, SS_MAX - k); return 0; }
#endif
    return n < 0 || n >= (int32_t)NSETUP ? -1 : ss_load((uint32_t)n, ov_buf, SS_MAX);
}
static int su_get(int32_t n)                            /* SETUP n into srec: 1 = there is one */
{
    if (su_read(n) || srec->tag != SREC_TAG || srec->s.used != 1u) return 0;
    if (srec->ver == SREC_VER2) {
        if (srec2->spare[6] > SREC_NEED) return 0;
        sr.song = srec2->song; sr.ed_st = &srec2->ed_st; sr.stop = srec2->stop; sr.ed = srec2->ed; sr.ed_no = srec2->ed_no; sr.v2 = 1;
        sr.play = (srec2->steps & ST_PLAY) != 0;
        sr.st = srec2->steps & ST_HAS && srec2->plen + sizeof(Steps) <= PK_ROOM ? srec2->notes + srec2->plen : 0;
        sr.ch = srec2->notes + srec2->plen + (srec2->steps & ST_HAS ? sizeof(Steps) : 0u); sr.ch_end = sr.ch + (srec2->spare[0] | (uint32_t)srec2->spare[1] << 8);
        sr.groove = srec2->spare[2] | (uint32_t)srec2->spare[3] << 8 | (uint32_t)srec2->spare[4] << 16 | (uint32_t)srec2->spare[5] << 24;
        if (sr.ch_end > srec2->notes + PK_ROOM) sr.ch = sr.ch_end = 0;
        return srec2->plen <= PK_ROOM;
    }
    sr.ch = sr.ch_end = 0; sr.groove = 0;
    sr.song = sq->song; sr.ed_st = &sq->ed_st; sr.stop = sq->stop; sr.ed = sq->ed; sr.ed_no = sq->ed_no; sr.v2 = sr.play = 0; sr.st = 0;
    return srec->ver == SREC_VER;
}

/* ---- the packed patterns of SetupRec2 */
static uint32_t pk_get(uint32_t bit, uint32_t n)
{
    uint32_t v = 0, i;
    for (i = 0; i < n; i++, bit++) v |= (uint32_t)(srec2->notes[bit >> 3] >> (bit & 7u) & 1u) << i;
    return v;
}
#define PK_SIZE(n) (2u + ((n) * 26u + 7u) / 8u)
static uint32_t sq_count(uint32_t id)                   /* how many notes pattern id (track * 16 + pattern) has in srec2 */
{
    uint32_t at, n;
    for (at = 0; at + 2u <= srec2->plen; at += PK_SIZE(n)) { n = srec2->notes[at + 1u] & 127u; if ((srec2->notes[at] & 63u) == id) return n; }
    return 0;
}
static void sq_get(int32_t from, int32_t k, int32_t p, N434Roll *r)   /* pattern p of track k (from what su_get read), checked */
{
    int32_t i;
    n434_roll_init(r);
    if (!from) return;
    if (sr.v2) {
        uint32_t at = 0, n, x, bit, j;
        const uint8_t *c;
        for (;; at += PK_SIZE(n)) {
            if (at + 2u > srec2->plen) return;
            n = srec2->notes[at + 1u] & 127u;
            if (n > N434_ROLL_NOTES || at + PK_SIZE(n) > srec2->plen) return;
            if ((srec2->notes[at] & 63u) == (uint32_t)(k * N434_NPAT + p)) break;
        }
        if (srec2->notes[at] >> 6 > 2u) return;
        r->bars = (uint8_t)(1u << (srec2->notes[at] >> 6)); r->on = srec2->notes[at + 1u] >> 7;
        for (c = sr.ch; c < sr.ch_end && *c != (srec2->notes[at] & 63u); c += 1u + (sq_count(*c) + 1u) / 2u) ;   /* its CHANCE */
        if (c < sr.ch_end) c++; else c = 0;
        if (c && c + (n + 1u) / 2u > sr.ch_end) c = 0;
        for (j = 0, bit = (at + 2u) * 8u; j < n; j++, bit += 26u) {
            x = pk_get(bit, 26u);
            if (!(x >> 19)) continue;
            n434_roll_put(r, (int)(x & 63u), (int)(x >> 6 & 127u), (int)(x >> 13 & 63u) + 1, (int)(x >> 19));
            if (c) n434_roll_miss(r, (int)(x & 63u), (int)(x >> 6 & 127u), (int)(c[j / 2u] >> (j & 1u) * 4u & 15u));
        }
        return;
    }
    if (p < (int32_t)SQ_NPAT) {
        const OldRoll *q = &sq->pat[k][p];
        if (q->bars != 1u && q->bars != 2u && q->bars != 4u) return;
        r->bars = q->bars; r->on = q->on != 0;
        for (i = 0; i < q->n && i < N434_ROLL_NOTES; i++) if (q->note[i].vel && q->note[i].len) n434_roll_put(r, q->note[i].start, q->note[i].note, q->note[i].len, q->note[i].vel);
    }
}
static void song_get(int32_t from, N434SongLine *to)    /* the song (from srec), checked line by line */
{
    int32_t i, k, end = !from;
    for (i = 0; i < N434_SONG_LINES; i++) {
        N434SongLine l = { { 0 }, 0, 0 };
        if (!end) l = sr.song[i];
        if (l.times < 1u || l.times > 16u) { end = 1; memset(&l, 0, sizeof l); }
        for (k = 0; k <= N434FX_PARTS; k++) if (l.pat[k] > (k == N434_SONG_DRUMS ? N434_NRHY : N434_NPAT)) l.pat[k] = 0;
        l.once &= 15u;
        to[i] = l;
    }
}
/* ---- locks, chance, ratchets and sound locks per step (Steps) */
static void st_empty(Steps *t) { memset(t, 0, sizeof *t); memset(t->plock, 255, sizeof t->plock); memset(t->rchance, 100, sizeof t->rchance); memset(t->achance, 100, sizeof t->achance); memset(t->rratch, 1, sizeof t->rratch); }
static void st_get(Steps *t)                            /* those of the SETUP that su_get read, checked */
{
    int32_t i, k;
    st_empty(t);
    if (!sr.st) return;
    memcpy(t, sr.st, sizeof *t);
    for (k = 0; k < 4; k++) if (t->sl_slot[k] > NSLOTS) t->sl_slot[k] = 0;
    for (i = 0; i < 32; i++) {
        for (k = 0; k < NLANE; k++) if (t->plock[k][i] != 255 && t->plock[k][i] > 127) t->plock[k][i] = 255;
        if (t->rchance[i] > 100) t->rchance[i] = 100;
        if (t->achance[i] > 100) t->achance[i] = 100;
        if (t->rratch[i] < 1 || t->rratch[i] > 4) t->rratch[i] = 1;
        if (t->slock[i] > 4 || (t->slock[i] && !t->sl_slot[t->slock[i] - 1])) t->slock[i] = 0;
    }
}
static void su_clean(Setup *s)                          /* everything within its limits */
{
    int32_t k;
    uint32_t i;
    for (k = 0; k < N434FX_PARTS; k++) {
        N434Patch *q = &tmp_patch;
        if (s->slot[k] >= NSLOTS) s->slot[k] = 0;
        n434_patch_init(q);
        for (i = 0; i < N434_NPARAMS; i++) n434_patch_set(q, (N434ParamId)i, s->v[k][i]);
        memcpy(s->v[k], q->v, sizeof s->v[k]);
        if (s->send[k] < -1) s->send[k] = -1;
    }
    for (k = 0; k < NTRK; k++) {
        if (s->level[k] > 127u) s->level[k] = N434_LEVEL_1;
        if (s->oct[k] < -3 || s->oct[k] > 3) s->oct[k] = 0;
    }
    if (s->fx >= N434FX_PARTS) s->fx = PART_LEAD;
    if (s->rstyle >= N434_NRHY) s->rstyle = 0;
    if (s->rgrid > 8u) s->rgrid = 5;
    s->rkeys &= 1u;
    if (s->swing < 50u || s->swing > 75u) s->swing = 50;
    if (s->scale >= SC_N) s->scale = 0;
    if (s->transp < -12 || s->transp > 12) s->transp = 0;
}
#endif
