/* n434_player.c - see n434_player.h. */
#ifndef N434_FIRMWARE
#include <string.h>
#endif
#include "n434_player.h"
#include "n434_mul.h"
#include "n434_arp_data.h"
#include "n434_rhythm_data.h"
#ifdef N434_PLAYER_HOOK
#include N434_PLAYER_HOOK                                /* (tests: what plays goes into a list) */
#endif

static N434DrumSet default_set;                 /* until the app gives a drum kit */

static void hit_cb(void *ctx, int note, int vel)
{
    N434Player *pl = ctx;
    if (pl->dset) n434_drums_hit(&pl->drums, pl->dset, note, vel);
}

static int drum_class(int n)                            /* for GROOVE: 0 kick, 1 snare, 2 hats, 3 the rest */
{
    return n == 35 || n == 36 ? 0 : n >= 37 && n <= 40 ? 1 : n == 42 || n == 44 || n == 46 ? 2 : 3;
}
static void rhy_hit_cb(void *ctx, int note, int vel)    /* the rhythm: except what is muted live */
{
    N434Player *pl = ctx;
    if (pl->song_hush) return;                          /* (SONG: no drums here) */
    if (note >= 0 && note < 128 && (pl->rmute[note >> 5] >> (note & 31) & 1u)) return;
    if (pl->gon) {                                      /* GROOVE: a bit later */
        int late = pl->gtab[N434FX_PARTS + drum_class(note)][pl->rhy.bar / 24 & 15] + n434_human_ticks(&pl->grnd, pl->groove.human);
        vel = n434_human_vel(&pl->grnd, pl->groove.human, vel);
        if (late > 0 && pl->gqn < N434_GQ) {
            pl->gq[pl->gqn].note = (uint8_t)note; pl->gq[pl->gqn].vel = (uint8_t)vel; pl->gq[pl->gqn++].left = (uint8_t)late;
            return;
        }
    }
    hit_cb(ctx, note, vel);
}

/* ---------------------------------------------------------------- GROOVE */
static void groove_hits(N434Player *pl)                 /* one tick on: the hits whose time has come */
{
    int n = 0;
    for (int i = 0; i < pl->gqn; i++) {
        if (--pl->gq[i].left == 0) hit_cb(pl, pl->gq[i].note, pl->gq[i].vel);
        else pl->gq[n++] = pl->gq[i];
    }
    pl->gqn = n;
}
void n434_player_groove(N434Player *pl, const N434Groove *g)
{
    static const uint8_t LAID[5] = { 0, 3, 2, 3, 3 };    /* kick, snare, hats, other drums, melodic tracks */
    static const uint8_t STUMBLE[16] = { 0, 6, 5, 7, 0, 6, 6, 8, 3, 6, 7, 7, 0, 6, 5, 8 };
    int any = 0;
    pl->groove = *g;
    for (int t = 0; t < N434FX_PARTS + 4; t++) {
        int c = t < N434FX_PARTS ? 4 : t - N434FX_PARTS, late = g->late[t < N434FX_PARTS ? t : N434FX_PARTS];
        for (int s = 0; s < 16; s++) {
            int odd = s & 1, x = 0;
            switch (g->feel) {
            case N434_FEEL_LAID: x = LAID[c]; break;     /* everything hangs back a little, only the kick doesn't */
            case N434_FEEL_LAZY: x = c == 0 ? 0 : c == 1 ? (s & 3 ? 3 : 5) : odd ? 3 : 0; break;   /* the snare is late */
            case N434_FEEL_STUMBLE:                      /* uneven: kick and snare don't agree */
                x = c == 0 ? STUMBLE[s] * 3 / 4 : c == 1 ? (s & 3 ? 6 : 0) : c == 2 ? (odd ? 6 : 2) : c == 3 ? (odd ? 6 : 3) : s ? STUMBLE[s] * 3 / 4 + 1 : 2;
                break;
            }
            x = (x * g->amount + 50) / 100 + late;
            pl->gtab[t][s] = (uint8_t)x;
            any |= x;
        }
    }
    pl->gon = any || g->human;
    if (!pl->grnd) pl->grnd = 0x2545F491u;
    for (int k = 0; k < N434FX_PARTS; k++) {
        pl->part[k].arp.feel = pl->gon ? pl->gtab[k] : NULL; pl->part[k].arp.human = g->human;
    }
}

static void note_cb(void *ctx, int note, int vel)
{
    N434Part *q = ctx;
    if (vel > 0) n434fx_note_on(&q->synth, note, vel);
    else n434fx_note_off(&q->synth, note);
}

static void roll_tick(void *ctx, int bar);
static void cut_cb(void *ctx, int32_t oct_q16) { ((N434Part *)ctx)->synth.cutoff_mod = oct_q16; }

#ifndef N434_LOW
#define N434_LOW                                /* (the firmware: a section of its own, app.ld) */
#endif
static N434Roll roll_ram[N434FX_PARTS][N434_NPAT] N434_LOW;
void n434_player_init(N434Player *pl, int32_t sr)
{
    memset(pl, 0, sizeof *pl);
    n434fx_pool_init(&pl->pool);
    for (int k = 0; k < N434FX_PARTS; k++) {
        n434fx_init(&pl->part[k].synth, &pl->pool, k, sr);
        n434_arp_init(&pl->part[k].arp, sr);
        pl->part[k].level = N434_LEVEL_1; pl->part[k].send = -1; pl->part[k].gain = pl->part[k].ins = 1 << 24;
    }
    for (int i = 0; i < 64; i++) { pl->styles[i] = &n434_arp_styles[i]; pl->chords[i] = &n434_chord_forms[i]; }
    pl->velocity = 100; pl->dlevel = N434_LEVEL_1; pl->dgain = 1 << 24;
    n434_drums_init(&pl->drums, sr);
    n434_effects_init(&pl->fx, sr);
    n434_rhythm_init(&pl->rhy, sr);
    pl->rhy.tick = roll_tick; pl->rstep = pl->rabs = pl->trip_want = -1;
    for (int k = 0; k < N434FX_PARTS; k++) { pl->part[k].pat = roll_ram[k]; for (int i = 0; i < N434_NPAT; i++) n434_roll_init(&pl->part[k].pat[i]); pl->part[k].pstep = -1; }
    for (int i = 0; i < N434_NRHY; i++) pl->rstyles[i] = i < N434_NRSTY ? &n434_rhythm_styles[i] : &n434_rhythm_empty;
    n434_drumset_init(&default_set, 2);
    pl->dset = &default_set;
    pl->rgrid = 5;
    for (int k = N434FX_PARTS - 1; k >= 0; k--) n434_player_part_patch(pl, k, &pl->part[k].synth.patch);
}

const N434ArpStyle n434_rhythm_empty = { .length = 16, .nrows = 0,
    .orig = { 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128, 128 } };
static int rsty(int s) { return s >= 0 && s < N434_NRHY ? s : 0; }   /* valid rhythm number */
static const N434ArpStyle *rhy_style(const N434Player *pl) { return pl->rtemp ? &pl->rec.st : pl->rstyles[rsty(pl->rstyle)]; }
static void rhy_choose(N434Player *pl, int style)        /* another rhythm: an edited one steps aside, and is back when its number is */
{
    if (pl->rtemp && style != pl->rstyle) { pl->rtemp = 0; pl->rkeep = 1; pl->ridx = pl->rstyle; }
    if (pl->rkeep && style == pl->ridx) { pl->rkeep = 0; pl->rtemp = 1; }
    pl->rstyle = style;
}
static int arp_on(const N434Part *q)   { return q->synth.patch.v[P_ARP_SW]; }
static int arp_ft(const N434Part *q)   { return arp_on(q) && q->synth.patch.v[P_ARP_DUR] >= ARP_DUR_FT1; }
/* reverb or delay: on when the sound of FX TRACK has it on, or when a track goes there from the page SEND */
static int rev_on(const N434Player *pl)
{
    if (pl->part[pl->fxp].synth.patch.v[P_REV_SW]) return 1;
    if (pl->thr_tail > 0) return 1;
    for (int k = 0; k < N434FX_PARTS; k++) if (pl->part[k].send > 0) return 1;
    return 0;
}
static void fx_cost(N434Player *pl)
{
    const N434Patch *p = &pl->part[pl->fxp].synth.patch;
    pl->pool.fx_cost = n434fx_fx_cost(p) + (rev_on(pl) && !p->v[P_REV_SW] ? n434fx_rev_cost(p) : 0);
}
void n434_player_throw(N434Player *pl, int k)
{
    if (k < 0 || k >= N434FX_PARTS) return;
    pl->thr[k] = 4 * 600 * pl->part[k].synth.sr / pl->part[k].synth.patch.v[P_TEMPO];
    pl->thr_tail = pl->thr[k] + 8 * pl->part[k].synth.sr;
    fx_cost(pl);
}
static void throw_run(N434Player *pl, int n)
{
    for (int k = 0; k < N434FX_PARTS; k++) if (pl->thr[k] > 0) pl->thr[k] -= n;
    if (pl->thr_tail > 0 && (pl->thr_tail -= n) <= 0) { pl->thr_tail = 0; fx_cost(pl); }
}
static N434Arp *running_arp(N434Player *pl, const N434Arp *not)   /* a running arpeggiator (except this one) */
{
    for (int k = 0; k < N434FX_PARTS; k++) if (pl->part[k].arp.running && &pl->part[k].arp != not) return &pl->part[k].arp;
    return NULL;
}
static int arp_next(const N434Arp *a) { int t = a->ticks_left - a->late; return a->pending || t < 1 ? 1 : t; }   /* ticks until its next step, on the grid */
static void arp_join(N434Arp *a, uint32_t acc, int ticks, int pos)   /* its first step comes in so many ticks, there in the bar */
{
    a->pending = 0; a->acc = acc; a->pos = pos % 384;
    a->late = a->feel ? a->feel[a->pos / 24] : 0;
    a->ticks_left = ticks + a->late;
}
/* does an arpeggiator run by your keys (or by HOLD)? A pattern alone doesn't keep RHYTHM KEY going. */
static int keyed_arp(const N434Player *pl, const N434Part *not)
{
    for (int k = 0; k < N434FX_PARTS; k++) {
        const N434Part *q = &pl->part[k];
        if (q != not && q->arp.running && (q->arp.hold || (q->ukey[0] | q->ukey[1] | q->ukey[2] | q->ukey[3]))) return 1;
    }
    return 0;
}
static void rhy_update(N434Player *pl)
{
    const N434ArpStyle *s = rhy_style(pl);
    const N434ArpStyle *old = pl->rhy.style;
    n434_rhythm_set(&pl->rhy, old ? old : s, pl->rgrid, n434_cur(pl)->synth.patch.v[P_TEMPO]);
    if (!pl->trip) n434_rhythm_set_at_bar(&pl->rhy, s); /* (the rhythm runs: change at the next bar) */
}

void n434_player_rhythm(N434Player *pl, const N434DrumSet *set, int style, int grid, int keys)
{
    if (set) pl->dset = set;
    rhy_choose(pl, rsty(style));
    pl->rgrid = grid;
    pl->rhy_keys = keys;
    rhy_update(pl);
}

static void roll_stop(N434Player *pl);
void n434_player_rhythm_stop(N434Player *pl) { n434_rhythm_stop(&pl->rhy); pl->rhy_mode = RHY_STOPPED; roll_stop(pl); }

void n434_player_rhythm_toggle(N434Player *pl)
{
    if (pl->rhy.running) { n434_player_rhythm_stop(pl); return; }
    rhy_update(pl);
    N434Arp *a = running_arp(pl, NULL);
    if (a) {                                    /* an arp runs already: join in on its next step */
        n434_rhythm_start_at(&pl->rhy, a->acc, arp_next(a));
        a->pos = 0;                             /* (that one is the first of the bar now) */
    }
    else n434_rhythm_start(&pl->rhy);
    pl->rhy_mode = RHY_MANUAL;
}

void n434_player_drum(N434Player *pl, int note, int vel) { hit_cb(pl, note, vel > 0 ? vel : pl->velocity); }

/* silence the arpeggiator and forget its keys: letting go doesn't reach it later on (otherwise a ghost note plays along) */
static void arp_quit(N434Part *q)
{
    n434_arp_stop(&q->arp, note_cb, cut_cb, q);
    q->arp.nkeys = q->arp.nphys = 0;
}
/* a key for the arpeggiator of this track */
static void arp_route(N434Player *pl, N434Part *q, int note, int on)
{
    int was = q->arp.running;
    const N434Arp *o = running_arp(pl, &q->arp);
    n434_arp_key(&q->arp, note, on, note_cb, q);
    if (!was && q->arp.running) {
        if (pl->rhy.running) {               /* the rhythm runs: the arp joins in on the next rhythm step */
            arp_join(&q->arp, pl->rhy.acc, pl->rhy.pending ? 1 : pl->rhy.ticks_left, pl->rhy.pending ? 0 : pl->rhy.bar + pl->rhy.ticks_left);
        } else if (o) {                      /* another track runs already: together with that one */
            arp_join(&q->arp, o->acc, arp_next(o), o->pos);
        } else if (pl->rhy_keys) {           /* arp and rhythm start together */
            rhy_update(pl);
            n434_rhythm_start(&pl->rhy);
            pl->rhy_mode = RHY_KEYS;
        }
    }
}
static int direct(const N434Part *q) { return !arp_on(q) || arp_ft(q); }   /* keys sound themselves (Ft1/Ft2: the arp drives the filter then) */
static void route(N434Player *pl, N434Part *q, int note, int on, int vel)
{
    if (arp_on(q)) arp_route(pl, q, note, on);
    if (direct(q)) note_cb(q, note, on ? vel : 0);
}

void n434_player_part_patch(N434Player *pl, int k, const N434Patch *p)
{
    N434Part *q = &pl->part[k];
    int was_on = arp_on(q), was_direct = direct(q);
    n434fx_set_patch(&q->synth, p);
    q->ins = n434_effects_ins_gain(p);
    const uint16_t *v = p->v;
    if ((pl->atemp || pl->akeep) && pl->atemp_part == k) {   /* an edited arpeggio steps aside for another number, and is back when its own is */
        pl->atemp = (v[P_ARP_STYLE] & 63) == pl->atemp_idx; pl->akeep = !pl->atemp;
    }
    int own = pl->atemp && pl->atemp_part == k;
    n434_arp_set(&q->arp, own ? &pl->rec.st : pl->styles[v[P_ARP_STYLE] & 63], v[P_ARP_GRID], v[P_ARP_MOTIF],
                 v[P_ARP_DUR], (int)v[P_ARP_OCT] - 64, v[P_TEMPO]);
    if (was_on && !arp_on(q)) arp_quit(q);
    if ((was_direct && !direct(q)) || (!was_on && arp_on(q)))   /* ARP on while you hold keys: the arp takes them over (otherwise they hang) */
        for (int n = 0; n < 128; n++) for (int i = 0; i < q->nexp[n]; i++) {
            if (was_direct && !direct(q)) note_cb(q, q->exp[n][i], 0);
            if (!was_on) arp_route(pl, q, q->exp[n][i], 1);
        }
    if (!arp_ft(q)) q->synth.cutoff_mod = 0;
    for (int i = 0; i < N434FX_PARTS; i++) {    /* one tempo for all tracks */
        N434Part *o = &pl->part[i];
        if (i == k || o->synth.patch.v[P_TEMPO] == v[P_TEMPO]) continue;
        o->synth.patch.v[P_TEMPO] = v[P_TEMPO]; o->arp.tempo = q->arp.tempo;
    }
    if (k == pl->fxp) fx_cost(pl);
    rhy_update(pl);                             /* (the tempo) */
}
void n434_player_set_patch(N434Player *pl, const N434Patch *p) { n434_player_part_patch(pl, pl->sel, p); }

static void rec_key(N434Player *pl, int note, int on, int vel);
static void part_key(N434Player *pl, int k, int note, int on, int vel)
{
    N434Part *q = &pl->part[k];
    if (vel <= 0) vel = pl->velocity;
    if (on) {
        const uint16_t *v = q->synth.patch.v;
        uint8_t old[16];
        int nold = q->nexp[note];
        memcpy(old, q->exp[note], sizeof old);
        if (v[P_CHORD_SW]) q->nexp[note] = (uint8_t)n434_chord_expand(pl->chords[v[P_CHORD_FORM] & 63], note, q->exp[note], 16);
        else { q->exp[note][0] = (uint8_t)note; q->nexp[note] = 1; }
        for (int i = 0; i < nold; i++) {        /* struck again without letting go, and the chord is different by now: the old notes off */
            int j = 0;
            while (j < q->nexp[note] && q->exp[note][j] != old[i]) j++;
            if (j == q->nexp[note]) route(pl, q, old[i], 0, 0);
        }
        for (int i = 0; i < q->nexp[note]; i++) route(pl, q, q->exp[note][i], 1, vel);
    } else {
        for (int i = 0; i < q->nexp[note]; i++) route(pl, q, q->exp[note][i], 0, 0);
        q->nexp[note] = 0;
    }
}
void n434_player_part_key(N434Player *pl, int k, int note, int on, int vel)
{
    N434Part *q = &pl->part[k];
    uint32_t bit = 1u << (note & 31);
    if (note < 0 || note > 127) return;
    if (on) { q->ukey[note >> 5] |= bit; q->rfed = 0; }
    else { q->ukey[note >> 5] &= ~bit; if (q->rkey[note >> 5] & bit) return; }   /* (the pattern still holds it) */
    part_key(pl, k, note, on, vel);
}

/* ---------------------------------------------------------------- patterns (ROLL) */
static void roll_off(N434Player *pl, int k, int i)       /* let go of a sounding note from the pattern */
{
    N434Part *q = &pl->part[k];
    int key = q->act[i].key;
    uint32_t bit = 1u << (key & 31);
    q->act[i].used = 0;
    q->rkey[key >> 5] &= ~bit;
    if (!(q->ukey[key >> 5] & bit)) part_key(pl, k, key, 0, 0);   /* (you still hold it) */
}
static void roll_on(N434Player *pl, int k, const N434RollNote *t, int key, int step)
{
    N434Part *q = &pl->part[k];
    int i, was = q->arp.running;
    for (i = 0; i < N434_ROLL_ACT && q->act[i].used; i++) ;
    if (i == N434_ROLL_ACT) return;
    q->act[i].start = t->start; q->act[i].note = t->note; q->act[i].key = (uint8_t)key; q->act[i].age = 0; q->act[i].used = 1;
    q->rkey[key >> 5] |= 1u << (key & 31);
    q->rfed = 1;
    part_key(pl, k, key, 1, pl->gon ? n434_human_vel(&pl->grnd, pl->groove.human, t->vel) : t->vel);
    if (!was && q->arp.running) {                /* the note falls on the grid: the arp starts with it at once, not only on the next rhythm step */
        q->arp.pending = 1; q->arp.ticks_left = 0; q->fresh = pl->rhy.bar + 1;
        q->arp.pos = (step & 15) * 24; q->arp.late = pl->gs[k].late;
    }
}
static int roll_sounds(const N434Part *q, int key)       /* which act has this key; -1 = none */
{
    for (int i = 0; i < N434_ROLL_ACT; i++) if (q->act[i].used && q->act[i].key == key) return i;
    return -1;
}
static void roll_again(N434Part *q, int i, const N434RollNote *t) { q->act[i].start = t->start; q->act[i].note = t->note; q->act[i].age = 0; }   /* what sounds is this note from now on */
static void roll_ends(N434Player *pl, int k)             /* notes that are over, or taken out of the pattern meanwhile */
{
    N434Part *q = &pl->part[k];
    for (int i = 0; i < N434_ROLL_ACT; i++) if (q->act[i].used) {
        const N434Roll *r = &q->pat[q->play < 0 ? 0 : q->play];
        int f = q->play < 0 ? -1 : n434_roll_find(r, q->act[i].start, q->act[i].note);
        if (f < 0 || q->act[i].age >= n434_roll_len(r, f)) roll_off(pl, k, i);
    }
}
static void roll_rest(N434Player *pl, int k)             /* this track falls silent: its pattern lets go of everything */
{
    N434Part *q = &pl->part[k];
    for (int i = 0; i < N434_ROLL_ACT; i++) if (q->act[i].used) roll_off(pl, k, i);
    if (q->rfed && q->arp.hold && q->arp.running) arp_quit(q);   /* (HOLD held the notes of the pattern) */
    q->rfed = 0; q->pstep = -1;
}
static void roll_play(N434Player *pl, int k, int p, int from, int once)   /* from this bar on the track plays pattern p (-1: nothing) */
{
    N434Part *q = &pl->part[k];
    if (p != q->play || pl->song_on)                     /* what still sounds ends now (start 255 is in no pattern) */
        for (int i = 0; i < N434_ROLL_ACT; i++) q->act[i].start = 255;
    q->play = p; q->from = from; q->once = once;
    if (p < 0) roll_rest(pl, k);
}
static void roll_step(N434Player *pl, int k, int step)   /* step: sixteenths since the start */
{
    N434Part *q = &pl->part[k];
    const N434Roll *r;
    if (q->play < 0) return;
    r = &q->pat[q->play];
    step -= q->from * 16;
    if (step < 0) step = 0;
    if (q->once && step >= r->bars * 16) { if (q->pstep >= 0) roll_rest(pl, k); return; }
    int legato = arp_on(q) && !q->arp.hold;              /* ARP: the new notes first, then let go of the old ones; so it runs on over a chord change */
    q->pstep = step %= r->bars * 16;
    for (int i = 0; i < N434_ROLL_ACT; i++) q->act[i].age++;
    int on = r->on || (pl->song_on && !pl->song_wait);
    if (on && !step) for (int j = 0; j < r->n; j++) {    /* TIE: goes on with what the pattern before left sounding */
        const N434RollNote *t = &r->note[j];
        int i = t->start || t->miss != N434_ROLL_TIE ? -1 : roll_sounds(q, t->note + pl->rtransp);
        if (i >= 0) roll_again(q, i, t);
    }
    if (!legato) roll_ends(pl, k);
    if (on) for (int j = 0; j < r->n; j++) {
        const N434RollNote *t = &r->note[j];
        int key = t->note + pl->rtransp, i, tie = t->miss == N434_ROLL_TIE;
        if ((int)t->start != step || key < 0 || key > 127) continue;
        if (t->miss && !tie) {                                 /* CHANCE: not this time (what sounds on this key goes on) */
            uint32_t x = pl->roll_rnd ? pl->roll_rnd : 0x2545F491u;
            x ^= x << 13; x ^= x >> 17; x ^= x << 5; pl->roll_rnd = x;
            if ((int)((x >> 8) % 100u) >= n434_roll_odds((int)t->miss)) continue;
        }
        i = roll_sounds(q, key);
        if (i >= 0) {                                    /* the same key still sounds */
            if (legato || tie) { roll_again(q, i, t); continue; }
            roll_off(pl, k, i);
        }
        roll_on(pl, k, t, key, step);
    }
    if (legato) roll_ends(pl, k);
}
/* ---- playing in: a note only gets into the pattern when it is up and its step has passed; otherwise you hear it twice this round */
static int roll_near(const N434Player *pl)               /* the nearest sixteenth */
{
    int bar = pl->rhy.bar - pl->groove.late[pl->sel] < 0 ? 0 : pl->rhy.bar - pl->groove.late[pl->sel];   /* (you play along with LATE) */
    int r = bar % 48, e = n434_arp_step_ticks(5, 0), s = pl->rhy.bars * 16 + bar / 48 * 2;
    return r < e ? s + (r * 2 >= e) : s + 1 + ((r - e) * 2 >= 48 - e);
}
static int roll_past(const N434Player *pl) { return pl->rabs - (pl->gs[pl->sel].left > 0); }   /* the last step of the patterns that did sound */
static void roll_commit(N434Player *pl, int i)
{
    N434Part *q = n434_cur(pl);
    N434Roll *r = &q->pat[q->ed];
    int start = pl->rn[i].start < 0 ? 0 : pl->rn[i].start, len = pl->rn[i].end - start, n = r->bars * 16;
    pl->rn[i].used = 0;
    n434_roll_put(r, ((start - q->from * 16) % n + n) % n, pl->rn[i].note, len, pl->rn[i].vel);
}
static void roll_rec_off(N434Player *pl, int note)
{
    for (int i = 0; i < N434_ROLL_ACT; i++) if (pl->rn[i].used && pl->rn[i].held && pl->rn[i].note == note) {
        pl->rn[i].held = 0; pl->rn[i].end = pl->rabs < 0 ? 1 : roll_near(pl);
        if (pl->rn[i].start <= roll_past(pl)) roll_commit(pl, i);
    }
}
static void roll_rec_key(N434Player *pl, int key, int on, int vel)
{
    int note = key - pl->rtransp, i;                     /* (the pattern adds TRANSP to it again) */
    n434_player_part_key(pl, pl->sel, key, on, vel);
    if (note < 0 || note > 127) return;
    roll_rec_off(pl, note);
    if (!on) return;
    if (pl->rec.mode == REC_COUNT ? pl->rec.count > 12 : pl->rabs < 0) return;   /* (a beat too early still counts as step 1) */
    for (i = 0; i < N434_ROLL_ACT && pl->rn[i].used; i++) ;
    if (i == N434_ROLL_ACT) return;
    pl->rn[i].note = (uint8_t)note; pl->rn[i].vel = (uint8_t)vel; pl->rn[i].held = pl->rn[i].used = 1;
    pl->rn[i].start = pl->rec.mode == REC_COUNT ? 0 : roll_near(pl);
}
static void roll_rec_drop(N434Player *pl) { for (int i = 0; i < N434_ROLL_ACT; i++) if (pl->rn[i].used) { if (pl->rn[i].held) pl->rn[i].end = pl->rabs < 0 ? 1 : roll_near(pl); roll_commit(pl, i); } }
void n434_player_roll_rec(N434Player *pl)
{
    N434Rec *r = &pl->rec;
    if (r->mode != REC_OFF) return;
    r->roll = 1;
    for (int i = 0; i < N434_ROLL_ACT; i++) pl->rn[i].used = 0;
    n434_player_song_off(pl);
    if (pl->rhy.running) {
        N434Part *q = n434_cur(pl);
        if (q->play != q->ed || q->once) roll_play(pl, pl->sel, q->ed, pl->rhy.bars < 0 ? 0 : pl->rhy.bars, 0);   /* (recording starts right away) */
        r->mode = REC_REAL; return;
    }
    r->count = 384; r->acc = 0; r->mpos = 0; r->ext_ticks = 0;
    r->mode = REC_COUNT;
}
static void roll_rec_go(N434Player *pl)                  /* the count-in is over: all begins on this beat */
{
    pl->rec.mode = REC_REAL;
    rhy_update(pl);
    n434_rhythm_start(&pl->rhy);
    pl->rhy_mode = RHY_MANUAL;
    for (int k = 0; k < N434FX_PARTS; k++) {             /* an arp you were already holding starts again on the one */
        N434Arp *a = &pl->part[k].arp;
        if (a->running) { a->pending = 1; a->step = 0; a->ticks_left = 0; a->acc = 0; }
    }
}
void n434_player_roll_rec_stop(N434Player *pl, int go)
{
    N434Rec *r = &pl->rec;
    if (!r->roll || r->mode == REC_OFF) return;
    if (r->mode == REC_REAL) roll_rec_drop(pl);
    r->mode = REC_OFF; r->roll = 0;
    if (!go) n434_player_rhythm_stop(pl);
}
/* ---------------------------------------------------------------- SONG */
static int song_drum_bars(const N434Player *pl, int d)   /* how many bars a rhythm lasts (0 = none) */
{
    const N434ArpStyle *s;
    int t = 0, n;
    if (d < 1 || d > N434_NRHY) return 0;
    s = (pl->rtemp && pl->rstyle == d - 1) || (pl->rkeep && pl->ridx == d - 1) ? &pl->rec.st : pl->rstyles[d - 1];
    n = s->length ? s->length : 16;
    for (int i = 0; i < n; i++) t += n434_arp_step_ticks(pl->rgrid, i);
    t = (t + 383) / 384;
    return t > 8 ? 8 : t;
}
static void song_drums(N434Player *pl)                   /* the rhythm of this line, from its first step */
{
    int d = pl->line.pat[N434_SONG_DRUMS];
    if (d < 1 || d > N434_NRHY) return;
    rhy_choose(pl, d - 1);                               /* (an edited rhythm that isn't stored plays on every line with its number) */
    pl->rhy.next = rhy_style(pl);
}
static void song_begin(N434Player *pl, int b)            /* a line starts on bar b */
{
    int end = pl->song_pos >= N434_SONG_LINES || !pl->song[pl->song_pos].times;
    if (end && pl->song_stop == 1) {                     /* not from here: the rhythm is in the middle of its tick */
        pl->song_ends++; pl->song_over = 1; pl->song_on = 0;
        for (int k = 0; k < N434FX_PARTS; k++) roll_play(pl, k, -1, b, 0);
        return;
    }
    if (end) pl->song_pos = 0;
    if (!pl->song[pl->song_pos].times) { pl->song_on = 0; return; }   /* (emptied while it played) */
    pl->line = pl->song[pl->song_pos];
    pl->song_pass = 0; pl->song_line = pl->song_from = b;
    pl->song_len = n434_player_song_bars(pl, pl->song_pos);
    for (int k = 0; k < N434FX_PARTS; k++) {
        int p = pl->line.pat[k] > N434_NPAT ? -1 : pl->line.pat[k] - 1;
        roll_play(pl, k, p, b, pl->line.once >> k & 1);
    }
    song_drums(pl);
}
/* ---- LIVE: the next number, LOOP, and the side steps of PADS */
static int line_ends(const N434Player *pl, int b) { return pl->song_on && !pl->song_wait && b - pl->song_from >= pl->song_len && pl->song_pass + 1 >= pl->line.times; }
static int next_due(const N434Player *pl, int b)         /* does the next number come in on this bar */
{
    int i;
    if (pl->nx == NX_NONE || !pl->nx_take || pl->rec.mode != REC_OFF) return 0;
    if (pl->nx == NX_BAR) return 1;
    if (pl->nx == NX_SONG) {                             /* (a line that loops goes on: only what you put ready yourself goes before LOOP) */
        i = pl->song_pos + !pl->song_gone;
        return pl->song_stop == 2 && !pl->loop && line_ends(pl, b) && (i >= N434_SONG_LINES || !pl->song[i].times);
    }
    if (b == 0) return 0;
    if (pl->loop == LP_BAR) return 1;
    if (pl->song_on) return pl->song_wait || line_ends(pl, b);
    i = song_drum_bars(pl, pl->rstyle + 1);              /* no song: when the longest pattern is round */
    for (int k = 0; k < N434FX_PARTS; k++) {
        const N434Roll *r = &pl->part[k].pat[pl->part[k].ed];
        if (r->n && r->on && r->bars > i) i = r->bars;
    }
    return (b - pl->nx_from) % (i < 1 ? 1 : i) == 0;
}
static int next_take(N434Player *pl, int b)              /* put it in place; b: it starts on this bar (-1: nothing runs) */
{
    if (!pl->nx_take(pl)) return 0;
    pl->nx = NX_NONE; pl->loop = LP_OFF; pl->trip = pl->trip_hold = pl->trip_pat = 0; pl->trip_want = -1;
    n434_player_song_off(pl);
    pl->song_over = 0;
    for (int k = 0; k < N434FX_PARTS; k++) pl->part[k].ed = 0;
    if (b < 0) { for (int k = 0; k < N434FX_PARTS; k++) { pl->part[k].play = 0; pl->part[k].from = pl->part[k].once = 0; } return 1; }
    pl->nx_from = b;
    if (pl->song[0].times) { pl->song_on = 1; pl->song_pos = 0; song_begin(pl, b); }
    else for (int k = 0; k < N434FX_PARTS; k++) roll_play(pl, k, 0, b, 0);
    if (!pl->song_on || !pl->rhy.next) pl->rhy.next = rhy_style(pl);   /* (from its first step) */
    return 1;
}
static int bar_steps(const N434Player *pl, const N434ArpStyle *s, int st)   /* the step one bar further */
{
    int n = s->length ? s->length : 1, t = 0;
    while (t < 384) { t += n434_arp_step_ticks(pl->rgrid, st); st = (st + 1) % n; }
    return st;
}
static void rhy_at(N434Player *pl, const N434ArpStyle *s, int st)   /* this rhythm plays on, on this bar from step st */
{
    N434Rhythm *r = &pl->rhy;
    r->style = s; r->next = 0; r->rt_cnt = 0; r->ticks_left = 1;
    r->shadow = s->length ? st % s->length : 0;
    if (!r->stutter) r->step = r->shadow;
}
static void rhy_bar(N434Player *pl)                      /* a bar starts: where is the rhythm, and which one is it */
{
    N434Rhythm *r = &pl->rhy;
    const N434ArpStyle *home = rhy_style(pl);
    int fresh = r->next != 0;                            /* (a line of the song starts it again) */
    pl->home_step = fresh ? 0 : pl->loop == LP_BAR ? pl->home_step : pl->trip_pat ? bar_steps(pl, home, pl->home_step) : r->shadow;
    if (!pl->trip) { if (pl->loop == LP_BAR && !fresh) rhy_at(pl, r->style, pl->home_step); return; }
    if (pl->trip_want >= 0) {                            /* the other rhythm: from its first step */
        r->next = pl->rstyles[rsty(pl->trip_want)];
        pl->trip_want = -1; pl->trip_pat = 1;
    } else if (pl->trip_hold) {                          /* held: it goes on */
        if (pl->trip_pat) r->next = 0; else rhy_at(pl, &pl->trip_st, pl->home_step);
    } else {
        pl->trip = pl->trip_pat = 0;
        if (fresh) r->next = home; else rhy_at(pl, home, pl->home_step);
    }
}
static void style_mutate(N434ArpStyle *s, uint32_t seed);
void n434_player_trip(N434Player *pl, int style, uint32_t seed)
{
    N434Rhythm *r = &pl->rhy;
    if (!r->running || !r->style) return;
    pl->trip = pl->trip_hold = 1;
    if (style >= 0) { pl->trip_want = rsty(style); return; }
    if (r->style != &pl->trip_st) { pl->trip_st = *r->style; r->style = &pl->trip_st; }
    style_mutate(&pl->trip_st, seed);
}
void n434_player_trip_end(N434Player *pl) { pl->trip_hold = 0; }
void n434_player_loop(N434Player *pl, int mode) { pl->loop = pl->rhy.running && (mode == LP_BAR || (mode == LP_LINE && pl->song_on)) ? mode : LP_OFF; }

static void song_step(N434Player *pl, int b)
{
    if (pl->song_on && (pl->song_wait || b == 0)) { pl->song_wait = 0; song_begin(pl, b); }
    else if (pl->song_on && b - pl->song_from >= pl->song_len) {
        if (++pl->song_pass < pl->line.times) {          /* once more: what loops starts from the top */
            pl->song_from = b;
            for (int k = 0; k < N434FX_PARTS; k++) if (!pl->part[k].once && pl->part[k].play >= 0) roll_play(pl, k, pl->part[k].play, b, 0);
            if (!(pl->line.once >> N434_SONG_DRUMS & 1)) song_drums(pl);
        } else if (pl->loop == LP_LINE && !pl->song_gone) song_begin(pl, b);   /* the same line again */
        else { pl->song_pos += !pl->song_gone; pl->song_gone = 0; song_begin(pl, b); }
    }
}
static void song_bar(N434Player *pl, int b)              /* bar b starts (0: the rhythm starts, or starts over) */
{
    int d, take = next_due(pl, b);
    if (b == 0) { pl->nx_from = 0; pl->loop = LP_OFF; }
    if (!take || !next_take(pl, b)) {
        if (pl->loop == LP_BAR) {                        /* the same bar again: everything started a bar later */
            pl->nx_from++; pl->song_from++; pl->song_line++;
            for (int k = 0; k < N434FX_PARTS; k++) pl->part[k].from++;
        } else song_step(pl, b);
    }
    rhy_bar(pl);
    if (pl->song_over) { pl->song_hush = 1; return; }
    if (!pl->song_on) {
        for (int k = 0; k < N434FX_PARTS; k++) {
            N434Part *q = &pl->part[k];
            if (q->play != q->ed || q->once) roll_play(pl, k, q->ed, b, 0); else if (b == 0) q->from = 0;
        }
        pl->song_hush = 0;
        return;
    }
    d = song_drum_bars(pl, pl->line.pat[N434_SONG_DRUMS]);
    pl->song_hush = !d || (pl->line.once >> N434_SONG_DRUMS & 1 && b - pl->song_line >= d);
}
int n434_player_song_start(N434Player *pl, int line)
{
    if (pl->rec.mode != REC_OFF) return -1;
    if (line < 0 || line >= N434_SONG_LINES || !pl->song[line].times) line = 0;
    if (!pl->song[line].times) return -1;
    if (!pl->rhy.running) n434_player_rhythm_toggle(pl);
    pl->rhy_mode = RHY_MANUAL;
    pl->song_pos = line; pl->song_pass = pl->song_gone = 0; pl->song_on = pl->song_wait = 1;
    return 0;
}
void n434_player_song_off(N434Player *pl) { pl->song_on = pl->song_wait = pl->song_hush = pl->song_gone = 0; }
int n434_player_song_copy(N434Player *pl, int line)
{
    if (line < 0 || line >= N434_SONG_LINES - 1 || !pl->song[line].times || pl->song[N434_SONG_LINES - 1].times) return -1;
    for (int i = N434_SONG_LINES - 1; i > line; i--) pl->song[i] = pl->song[i - 1];
    if (pl->song_pos > line) pl->song_pos++;
    return 0;
}
void n434_player_song_del(N434Player *pl, int line)
{
    if (line < 0 || line >= N434_SONG_LINES || !pl->song[line].times) return;
    for (int i = line; i < N434_SONG_LINES - 1; i++) pl->song[i] = pl->song[i + 1];
    memset(&pl->song[N434_SONG_LINES - 1], 0, sizeof pl->song[0]);
    if (pl->song_pos > line) pl->song_pos--;
    else if (pl->song_pos == line && pl->song_on && !pl->song_wait) { pl->song_gone = 1; pl->line.times = 1; }   /* (it plays to its end, once) */
}
static int song_moved(const N434SongLine *old, const N434SongLine *s, int m, int i)   /* m lines that changed: if one of them went to the other end, where line i is now */
{
    const size_t z = sizeof *s;
    if (m < 2) return i;
    if (!memcmp(&s[m - 1], &old[0], z) && !memcmp(&s[0], &old[1], (size_t)(m - 1) * z)) return i ? i - 1 : m - 1;       /* down */
    if (!memcmp(&s[0], &old[m - 1], z) && !memcmp(&s[1], &old[0], (size_t)(m - 1) * z)) return i < m - 1 ? i + 1 : 0;   /* up */
    return i;
}
void n434_player_song_load(N434Player *pl, const N434SongLine *s, int n, int stop)
{
    int a = 0, b = 0, o = 0, pos = pl->song_pos;
    while (o < N434_SONG_LINES && pl->song[o].times) o++;
    while (a < n && a < o && !memcmp(&s[a], &pl->song[a], sizeof *s)) a++;                               /* the same at the top, and at the end */
    while (b < n - a && b < o - a && !memcmp(&s[n - 1 - b], &pl->song[o - 1 - b], sizeof *s)) b++;
    if (pos >= a && pos >= o - b) pl->song_pos = pos + n - o;
    else if (n == o && pos >= a && !pl->song_gone) pl->song_pos = a + song_moved(&pl->song[a], &s[a], n - a - b, pos - a);   /* (a line that moves takes the music along) */
    else if (pos >= n - b) {                              /* its line is gone */
        pl->song_pos = n - b;
        if (pl->song_on && !pl->song_wait && !pl->song_gone) { pl->song_gone = 1; pl->line.times = 1; }   /* (it plays to its end, once) */
    }
    for (int i = 0; i < N434_SONG_LINES; i++) { if (i < n) pl->song[i] = s[i]; else memset(&pl->song[i], 0, sizeof *s); }
    pl->song_stop = stop;
}
int n434_player_song_bars(const N434Player *pl, int line)
{
    const N434SongLine *l = &pl->song[line];
    int n = song_drum_bars(pl, l->pat[N434_SONG_DRUMS]);
    for (int k = 0; k < N434FX_PARTS; k++) if (l->pat[k] && l->pat[k] <= N434_NPAT && pl->part[k].pat[l->pat[k] - 1].bars > n) n = pl->part[k].pat[l->pat[k] - 1].bars;
    return n < 1 ? 1 : n;
}
void n434_player_pattern(N434Player *pl, int k, int p)
{
    if (k < 0 || k >= N434FX_PARTS || p < 0 || p >= N434_NPAT || (pl->rec.roll && pl->rec.mode != REC_OFF)) return;
    pl->part[k].ed = p;
    if (!pl->rhy.running) pl->part[k].play = p;
}
static void roll_commits(N434Player *pl)
{
    if (pl->rec.roll) for (int i = 0; i < N434_ROLL_ACT; i++) if (pl->rn[i].used && !pl->rn[i].held && pl->rn[i].start <= roll_past(pl)) roll_commit(pl, i);
}
static void roll_late(N434Player *pl, int k) { pl->gs[k].left = 0; roll_step(pl, k, pl->gs[k].step); }   /* GROOVE: the step that waited */
static void roll_tick(void *ctx, int bar)                /* every tick of the rhythm: does a sixteenth begin? */
{
    N434Player *pl = ctx;
    int s = bar / 48 * 2 + (bar % 48 >= n434_arp_step_ticks(5, 0));   /* (with swing) */
    if (pl->gqn) groove_hits(pl);
    if (pl->gon) {
        int done = 0;
        for (int k = 0; k < N434FX_PARTS; k++) if (pl->gs[k].left > 0 && --pl->gs[k].left == 0) { roll_late(pl, k); done = 1; }
        if (done) roll_commits(pl);
    }
    if (pl->rhy.bars < 0) return;
    s += (pl->rhy.bars & 3) * 16;
    if (bar && s <= pl->rstep) return;                   /* (also when SWING just changes: never a step back) */
    pl->rstep = s; pl->rabs = (pl->rhy.bars & ~3) * 16 + s;
    for (int k = 0; k < N434FX_PARTS; k++) if (pl->gs[k].left > 0) roll_late(pl, k);   /* (its time is up; before a song line changes the pattern) */
    if (bar == 0) song_bar(pl, pl->rhy.bars);
    for (int k = 0; k < N434FX_PARTS; k++) {
        int late = pl->gon ? pl->gtab[k][s & 15] + n434_human_ticks(&pl->grnd, pl->groove.human) : 0;
        pl->gs[k].step = pl->rabs; pl->gs[k].left = pl->gs[k].late = late;
        if (!late) roll_step(pl, k, pl->rabs);
    }
    roll_commits(pl);
}
static void roll_stop(N434Player *pl)
{
    pl->song_over = 0; pl->loop = LP_OFF;
    pl->trip = pl->trip_hold = pl->trip_pat = 0; pl->trip_want = -1;
    if (pl->rhy.style == &pl->trip_st) pl->rhy.style = rhy_style(pl);
    if (pl->rec.roll && pl->rec.mode == REC_REAL) roll_rec_drop(pl);   /* (what you were playing stays) */
    pl->rstep = pl->rabs = -1; pl->gqn = 0;
    for (int k = 0; k < N434FX_PARTS; k++) pl->gs[k].left = 0;
    n434_player_song_off(pl);
    for (int k = 0; k < N434FX_PARTS; k++) {
        N434Part *q = &pl->part[k];
        roll_rest(pl, k);
        q->play = q->ed; q->from = q->once = 0;
    }
}
void n434_player_roll_dup(N434Player *pl, int k, int from, int to)
{
    N434Part *q = &pl->part[k];
    if (from != to && from >= 0 && from < N434_NPAT && to >= 0 && to < N434_NPAT) q->pat[to] = q->pat[from];
}
void n434_player_roll_clear(N434Player *pl, int k)
{
    N434Part *q = &pl->part[k];
    if (q->play == q->ed) for (int i = 0; i < N434_ROLL_ACT; i++) if (q->act[i].used) roll_off(pl, k, i);
    q->pat[q->ed].n = 0;
}

void n434_player_key(N434Player *pl, int note, int on, int vel)
{
    if (note < 0 || note > 127) return;
    if (pl->rec.mode != REC_OFF) { if (vel <= 0) vel = pl->velocity; if (pl->rec.roll) roll_rec_key(pl, note, on, vel); else rec_key(pl, note, on, vel); return; }
    n434_player_part_key(pl, pl->sel, note, on, vel);
}

void n434_player_part_hold(N434Player *pl, int k, int on) { n434_arp_set_hold(&pl->part[k].arp, on, note_cb, &pl->part[k]); }
void n434_player_hold(N434Player *pl, int on) { n434_player_part_hold(pl, pl->sel, on); }
void n434_player_select(N434Player *pl, int k) { if (k >= 0 && k < N434FX_PARTS && pl->rec.mode == REC_OFF) pl->sel = k; }
void n434_player_fx_part(N434Player *pl, int k)
{
    if (k < 0 || k >= N434FX_PARTS) return;
    pl->fxp = k;
    fx_cost(pl);
}
void n434_player_send(N434Player *pl, int k, int send)
{
    if (k < 0 || k >= N434FX_PARTS) return;
    pl->part[k].send = send < 0 ? -1 : send > 127 ? 127 : send;
    fx_cost(pl);
}

void n434_player_part_panic(N434Player *pl, int k)       /* this track silent; the others go on */
{
    N434Part *q = &pl->part[k];
    if (pl->rhy_mode == RHY_KEYS && !keyed_arp(pl, q)) n434_player_rhythm_stop(pl);   /* (a rhythm started by hand goes on) */
    arp_quit(q);
    n434fx_all_off(&q->synth);
    for (int i = 0; i < 128; i++) q->nexp[i] = 0;
    for (int i = 0; i < 4; i++) q->ukey[i] = q->rkey[i] = 0;
    for (int i = 0; i < N434_ROLL_ACT; i++) q->act[i].used = 0;   /* (the pattern goes on with its next note) */
}
void n434_player_panic(N434Player *pl) { n434_player_part_panic(pl, pl->sel); }

/* ---------------------------------------------------------------- recording */
static int rec_row(N434Rec *r, int note)                 /* the row of this note (new when there is none yet) */
{
    for (int i = 0; i < r->st.nrows; i++) if (r->st.orig[i] == note) return i;
    if (r->st.nrows >= N434_ARP_ROWS) return -1;          /* (at most 16 pitches per style) */
    r->st.orig[r->st.nrows] = (uint8_t)note;
    memset(r->st.grid[r->st.nrows], 0, N434_ARP_STEPS);
    return r->st.nrows++;
}
static void rec_clear_col(N434Rec *r, int s) { for (int i = 0; i < N434_ARP_ROWS; i++) r->st.grid[i][s] = 0; }
static void rec_finish(N434Rec *r)                       /* rows in order of pitch (row 1 = lowest), fix the length */
{
    for (int i = 1; i < r->st.nrows; i++)
        for (int j = i; j > 0 && r->st.orig[j] < r->st.orig[j - 1]; j--) {
            uint8_t t = r->st.orig[j]; r->st.orig[j] = r->st.orig[j - 1]; r->st.orig[j - 1] = t;
            uint8_t g[N434_ARP_STEPS];
            memcpy(g, r->st.grid[j], sizeof g); memcpy(r->st.grid[j], r->st.grid[j - 1], sizeof g); memcpy(r->st.grid[j - 1], g, sizeof g);
        }
    for (int i = r->st.nrows; i < N434_ARP_ROWS; i++) { r->st.orig[i] = 128; memset(r->st.grid[i], 0, N434_ARP_STEPS); }
    if (r->mode == REC_STEP) r->st.length = (uint8_t)(r->top ? r->top : (r->maxstep ? r->maxstep : 1));
    else r->st.length = (uint8_t)r->length;
}
static void rec_click(N434Player *pl, int accent) { hit_cb(pl, accent ? 56 : 37, accent ? 110 : 80); }   /* cowbell / rim */
static void rec_do_step(N434Player *pl)                  /* realtime: a step of the loop begins */
{
    N434Rec *r = &pl->rec;
    if (r->target == REC_RHYTHM)                          /* you hear the rhythm while you play along */
        for (int i = 0; i < r->st.nrows; i++) { int v = r->st.grid[i][r->step]; if (v >= 1 && v <= 127) hit_cb(pl, r->st.orig[i], v); }
    r->step_len = n434_arp_step_ticks(r->grid, r->step);
    r->ticks_left = r->step_len; r->elapsed = 0;
}
static void rec_process(N434Player *pl, int frames)
{
    N434Rec *r = &pl->rec;
    uint32_t ticks;
    if (r->roll && pl->rhy.running) r->mode = REC_REAL;   /* (the MIDI clock started the rhythm during the count-in) */
    if (r->roll && r->mode == REC_REAL) { r->ext_ticks = 0; return; }   /* (the rhythm sets the bar) */
    if (pl->ext) { ticks = (uint32_t)r->ext_ticks; r->ext_ticks = 0; }
    else {
        uint32_t total = r->acc + (uint32_t)frames * (uint32_t)n434_cur(pl)->synth.patch.v[P_TEMPO] * N434_ARP_PPQ;
        ticks = total / n434_cur(pl)->arp.thresh;
        r->acc = total % n434_cur(pl)->arp.thresh;
    }
    while (ticks--) {
        if (r->mpos == 0) rec_click(pl, r->mode == REC_COUNT ? r->count == 384 : r->step == 0 && r->elapsed == 0);
        if (++r->mpos >= N434_ARP_PPQ) r->mpos = 0;
        if (r->mode == REC_COUNT) {
            if (--r->count <= 0 && r->roll) { roll_rec_go(pl); return; }
            if (r->count <= 0) { r->mode = REC_REAL; r->step = 0; r->touched = 0; r->mpos = 0; rec_do_step(pl); }
            continue;
        }
        r->elapsed++;
        if (--r->ticks_left <= 0) {
            r->step = (r->step + 1) % r->length;
            if (r->step == 0) r->touched = 0;              /* a new round */
            rec_do_step(pl);
            if (r->step == 0) r->mpos = 0;
        }
    }
}
static void rec_put(N434Rec *r, int note, int s, int vel)
{
    int row = rec_row(r, note);
    if (row < 0) return;
    r->st.grid[row][s] = (uint8_t)vel;                   /* stacking layers: a kick and a clap on the same step both stay */
    if (r->target == REC_ARP) { r->hrow[note] = (int8_t)row; r->hstep[note] = (int8_t)s; }
}
static void rec_advance(N434Rec *r)
{
    r->cursor++;
    if (r->cursor > r->maxstep) r->maxstep = r->cursor;
    if (r->top && r->cursor >= r->top) r->cursor = 0;
    if (r->cursor >= N434_ARP_STEPS) { r->cursor = 0; if (!r->top) r->top = N434_ARP_STEPS; }
}
static void rec_key(N434Player *pl, int note, int on, int vel)
{
    N434Rec *r = &pl->rec;
    if (r->target == REC_RHYTHM) { if (on) hit_cb(pl, note, vel); }   /* voorbeluisteren */
    else note_cb(n434_cur(pl), note, on ? vel : 0);
    if (r->mode == REC_COUNT) return;                     /* (still counting in: only listen) */
    if (r->mode == REC_REAL) {
        if (on) {
            int s = r->elapsed * 2 < r->step_len ? r->step : (r->step + 1) % r->length;   /* the nearest step */
            rec_put(r, note, s, vel);
        } else if (r->target == REC_ARP && r->hrow[note] >= 0) {   /* length: TIE until where you let go */
            int row = r->hrow[note], s = r->hstep[note];
            int end = r->elapsed * 2 < r->step_len ? r->step : (r->step + 1) % r->length;
            for (int k = (s + 1) % r->length, n = 0; k != end && n < r->length - 1; k = (k + 1) % r->length, n++)
                if (r->st.grid[row][k] == 0) r->st.grid[row][k] = N434_ARP_TIE;
            r->hrow[note] = -1;
        }
        return;
    }
    /* STEP */
    if (on) {
        if (!r->chord) { r->chord = 1; rec_clear_col(r, r->cursor); }
        int row = rec_row(r, note);
        if (row >= 0) r->st.grid[row][r->cursor] = (uint8_t)vel;
        r->held++;
    } else if (r->held > 0 && --r->held == 0) { r->chord = 0; rec_advance(r); }
}
void n434_player_rec_start(N434Player *pl, int target, int realtime, int length)
{
    N434Rec *r = &pl->rec;
    r->roll = 0;
    n434_player_rhythm_stop(pl);
    arp_quit(n434_cur(pl));
    for (int i = 0; i < 128; i++) n434_cur(pl)->nexp[i] = 0;
    for (int i = 0; i < 4; i++) n434_cur(pl)->ukey[i] = 0;
    n434fx_all_off(&n434_cur(pl)->synth);
    if (pl->atemp && (pl->atemp_part != pl->sel || target == REC_RHYTHM)) {   /* the temporary arp style belonged to another track: that gets its own style back */
        pl->atemp = 0; n434_player_part_patch(pl, pl->atemp_part, &pl->part[pl->atemp_part].synth.patch);
    }
    pl->rtemp = pl->atemp = 0;                           /* (one edited style at a time) */
    pl->rkeep = pl->akeep = 0;                                     /* (the recording takes its place) */
    memset(&r->st, 0, sizeof r->st);
    for (int i = 0; i < N434_ARP_ROWS; i++) r->st.orig[i] = 128;
    for (int i = 0; i < 128; i++) r->hrow[i] = -1;
    r->target = target;
    r->length = length < 1 ? 1 : length > N434_ARP_STEPS ? N434_ARP_STEPS : length;
    r->grid = target == REC_RHYTHM ? pl->rgrid : n434_cur(pl)->synth.patch.v[P_ARP_GRID];
    r->cursor = r->top = r->held = r->chord = r->maxstep = 0;
    r->acc = 0; r->mpos = 0; r->touched = 0;
    r->st.length = (uint8_t)r->length;
    if (realtime) { r->count = 384; r->mode = REC_COUNT; }   /* count in one bar */
    else r->mode = REC_STEP;
}
void n434_player_rec_stop(N434Player *pl)
{
    N434Rec *r = &pl->rec;
    if (r->roll) { n434_player_roll_rec_stop(pl, 0); return; }
    if (r->mode == REC_OFF) return;
    if (r->mode == REC_COUNT) { r->mode = REC_OFF; n434fx_all_off(&n434_cur(pl)->synth); return; }   /* nothing recorded; keys you still hold go off here, letting go comes too late */
    rec_finish(r);
    int target = r->target;
    r->mode = REC_OFF;
    n434fx_all_off(&n434_cur(pl)->synth);
    if (target == REC_RHYTHM) { pl->rtemp = 1; rhy_update(pl); }
    else { pl->atemp = 1; pl->atemp_part = pl->sel; pl->atemp_idx = n434_cur(pl)->synth.patch.v[P_ARP_STYLE] & 63; n434_player_set_patch(pl, &n434_cur(pl)->synth.patch); }
}
int n434_player_rec_stop_go(N434Player *pl)
{
    N434Rec *r = &pl->rec;
    int on = r->mode == REC_REAL && !r->roll && r->target == REC_RHYTHM, st, left = r->ticks_left, at = 0;
    uint32_t acc = r->acc;
    if (r->roll) { n434_player_roll_rec_stop(pl, 1); return 1; }
    st = (r->step + 1) % (r->length ? r->length : 1);
    n434_player_rec_stop(pl);
    if (!on || pl->rhy.running) return 0;
    n434_rhythm_start_at(&pl->rhy, acc, left);           /* on with the step that comes, in the same place of the bar */
    pl->rhy.step = pl->rhy.shadow = st;
    for (int i = 0; i < st; i++) at += n434_arp_step_ticks(r->grid, i);
    pl->rhy.bar = (at + 384 * 2 - pl->rhy.ticks_left) % 384;
    pl->rhy_mode = RHY_MANUAL;
    return 1;
}
void n434_player_rec_button(N434Player *pl, int which)
{
    N434Rec *r = &pl->rec;
    if (r->mode != REC_STEP) return;
    switch (which) {
    case REC_TIE:                                          /* arp: hold the notes of the previous step; rhythm: rest */
        rec_clear_col(r, r->cursor);
        if (r->target == REC_ARP && r->cursor > 0)
            for (int i = 0; i < r->st.nrows; i++) if (r->st.grid[i][r->cursor - 1]) r->st.grid[i][r->cursor] = N434_ARP_TIE;
        rec_advance(r); break;
    case REC_REST: rec_clear_col(r, r->cursor); rec_advance(r); break;
    case REC_TOP:  if (r->cursor > 0) { r->top = r->cursor; r->cursor = 0; } break;
    case REC_BACK: if (r->cursor > 0) { r->cursor--; rec_clear_col(r, r->cursor); } break;
    }
}
void n434_player_temp_clear(N434Player *pl)
{
    pl->rkeep = pl->akeep = 0;
    if (pl->rtemp) { pl->rtemp = 0; rhy_update(pl); }
    if (pl->atemp) { pl->atemp = 0; n434_player_part_patch(pl, pl->atemp_part, &pl->part[pl->atemp_part].synth.patch); }
}
void n434_player_grid_begin(N434Player *pl)
{
    if (pl->rtemp) return;                                /* there is a temporary style already: go on with that */
    if (pl->atemp) { pl->atemp = 0; n434_player_part_patch(pl, pl->atemp_part, &pl->part[pl->atemp_part].synth.patch); }   /* (one temporary style at a time) */
    n434_style_copy(&pl->rec.st, pl->rstyles[rsty(pl->rstyle)]);
    pl->rec.mode = REC_OFF; pl->rec.target = REC_RHYTHM;
    pl->rtemp = 1; pl->rkeep = pl->akeep = 0;
    if (pl->rhy.style == pl->rstyles[rsty(pl->rstyle)]) pl->rhy.style = &pl->rec.st;   /* same contents: at once, not on the bar */
    pl->rhy.next = 0;
    rhy_update(pl);
}
void n434_player_grid_begin_arp(N434Player *pl)
{
    int idx = n434_cur(pl)->synth.patch.v[P_ARP_STYLE] & 63;
    if (pl->atemp && pl->atemp_part == pl->sel) return;   /* there is a temporary arp style already: go on with that */
    if (pl->atemp) { pl->atemp = 0; n434_player_part_patch(pl, pl->atemp_part, &pl->part[pl->atemp_part].synth.patch); }
    if (pl->rtemp) { pl->rtemp = 0; rhy_update(pl); }     /* (one temporary style at a time) */
    n434_style_copy(&pl->rec.st, pl->styles[idx]);
    pl->rec.mode = REC_OFF; pl->rec.target = REC_ARP; pl->rkeep = pl->akeep = 0;
    pl->atemp = 1; pl->atemp_part = pl->sel; pl->atemp_idx = idx;
    n434_cur(pl)->arp.style = &pl->rec.st;                          /* same contents: the arp just goes on */
}
/* an edited rhythm (part -1) or arpeggio of number idx, out of a SETUP */
void n434_player_temp_load(N434Player *pl, const N434ArpStyle *st, int part, int idx)
{
    n434_player_temp_clear(pl);
    if (pl->rec.mode != REC_OFF) return;
    pl->rec.st = *st;
    if (part < 0) { pl->rkeep = 1; pl->ridx = rsty(idx); rhy_choose(pl, pl->rstyle); rhy_update(pl); return; }
    if (part >= N434FX_PARTS) return;
    pl->atemp = 1; pl->atemp_part = part; pl->atemp_idx = idx & 63;
    n434_player_part_patch(pl, part, &pl->part[part].synth.patch);   /* (another number there: it waits) */
}
void n434_player_grid_load(N434Player *pl, const N434ArpStyle *st, int idx)
{
    N434Rhythm *r = &pl->rhy;
    const int was = pl->rtemp ? rsty(pl->rstyle) : pl->rkeep ? pl->ridx : -1;
    idx = rsty(idx);
    if (pl->rec.mode != REC_OFF) return;
    if (pl->atemp) { pl->atemp = 0; n434_player_part_patch(pl, pl->atemp_part, &pl->part[pl->atemp_part].synth.patch); }   /* (one temporary style at a time) */
    pl->akeep = 0;
    if (was != idx) {                                     /* what plays the edited one of before: back to the stored one, at once */
        const N434ArpStyle *s = pl->rstyles[was < 0 ? rsty(pl->rstyle) : was];
        if (r->style == &pl->rec.st) r->style = s;
        if (r->next == &pl->rec.st) r->next = s;
    }
    n434_style_copy(&pl->rec.st, st);
    pl->rec.target = REC_RHYTHM;
    if (r->style == pl->rstyles[idx]) r->style = &pl->rec.st;   /* the same rhythm: it goes on where it is */
    pl->rtemp = idx == rsty(pl->rstyle); pl->rkeep = !pl->rtemp; pl->ridx = idx;
    rhy_update(pl);
}
int n434_player_grid_set(N434Player *pl, int step, int note, int vel)
{
    N434Rec *r = &pl->rec;
    if (!(pl->rtemp || pl->atemp) || step < 0 || step >= N434_ARP_STEPS || note < 0 || note > 127) return -1;
    int row = -1;
    for (int i = 0; i < r->st.nrows; i++) if (r->st.orig[i] == note) row = i;
    if (row < 0) {
        if (vel == 0) return 0;                           /* (switching off what isn't there: nothing to do) */
        row = rec_row(r, note);
        if (row < 0) return -1;
    }
    r->st.grid[row][step] = (uint8_t)(vel > 127 ? 127 : vel);
    return 0;
}
void n434_player_grid_len(N434Player *pl, int len)
{
    if (!(pl->rtemp || pl->atemp)) return;
    len = len < 1 ? 1 : len > N434_ARP_STEPS ? N434_ARP_STEPS : len;
    pl->rec.st.length = (uint8_t)len;
    if (pl->rhy.style == &pl->rec.st && pl->rhy.step >= len) pl->rhy.step = 0;
    if (pl->rhy.style == &pl->rec.st && pl->rhy.shadow >= len) pl->rhy.shadow = 0;
    for (int k = 0; k < N434FX_PARTS; k++) {
        N434Arp *a = &pl->part[k].arp;
        if (a->style == &pl->rec.st && a->step >= len) a->step = 0;
    }
}
void n434_player_grid_move(N434Player *pl, int from, int to)
{
    N434Rec *r = &pl->rec;
    int src = -1, dst = -1;
    if (!(pl->rtemp || pl->atemp) || from == to || from < 0 || from > 127 || to < 0 || to > 127) return;
    for (int i = 0; i < r->st.nrows; i++) { if (r->st.orig[i] == from) src = i; if (r->st.orig[i] == to) dst = i; }
    if (src < 0) return;
    if (dst < 0) { r->st.orig[src] = (uint8_t)to; return; }  /* the row stays in its place, only the instrument changes */
    for (int s = 0; s < N434_ARP_STEPS; s++)                  /* merge: the strongest hit per step stays */
        if (r->st.grid[src][s] > r->st.grid[dst][s]) r->st.grid[dst][s] = r->st.grid[src][s];
    for (int i = src; i + 1 < r->st.nrows; i++) { r->st.orig[i] = r->st.orig[i + 1]; memcpy(r->st.grid[i], r->st.grid[i + 1], N434_ARP_STEPS); }
    r->st.nrows--;
    r->st.orig[r->st.nrows] = 128; memset(r->st.grid[r->st.nrows], 0, N434_ARP_STEPS);
}
static void style_mutate(N434ArpStyle *s, uint32_t seed)
{
    uint32_t x = seed | 1u;
    int len, n, c;
    if (s->nrows == 0) return;
    len = s->length ? s->length : 16;
#define MX() (x ^= x << 13, x ^= x >> 17, x ^= x << 5, x)
    n = 2 + (int)(MX() % 3u);
    for (c = 0; c < n * 4 && n > 0; c++) {
        int row = (int)(MX() % (uint32_t)s->nrows), st = (int)(MX() % (uint32_t)len), v = s->grid[row][st];
        if (st % 4 == 0) continue;                        /* the beats stay */
        if (v >= 1 && v <= 127) {
            int to = (st + ((MX() & 1u) ? 1 : len - 1)) % len;
            if ((MX() % 3u) == 0 || s->grid[row][to]) s->grid[row][st] = 0;   /* weg */
            else { s->grid[row][to] = (uint8_t)v; s->grid[row][st] = 0; }      /* move one step on */
        } else if (v == 0) s->grid[row][st] = (uint8_t)(45 + MX() % 40u);    /* add a ghost hit */
        else continue;
        n--;
    }
#undef MX
}
void n434_player_mutate(N434Player *pl, uint32_t seed)
{
    n434_player_grid_begin(pl);                           /* (the temporary copy, if there was none yet) */
    if (pl->rtemp) style_mutate(&pl->rec.st, seed);
}
void n434_player_rhythm_orig(N434Player *pl)
{
    if (!pl->rtemp) return;
    pl->rtemp = 0;
    rhy_update(pl);                                       /* (the rhythm runs: at the next bar) */
}
void n434_player_mute(N434Player *pl, int note, int on)
{
    if (note < 0 || note > 127) return;
    if (on) pl->rmute[note >> 5] |= 1u << (note & 31); else pl->rmute[note >> 5] &= ~(1u << (note & 31));
}
void n434_player_set_ext(N434Player *pl, int on)
{
    pl->ext = on ? 1 : 0;
    pl->rhy.ext = pl->ext; pl->rhy.ext_ticks = 0;
    for (int k = 0; k < N434FX_PARTS; k++) { pl->part[k].arp.ext = pl->ext; pl->part[k].arp.ext_ticks = 0; }
}
void n434_player_ext_ticks(N434Player *pl, int ticks)
{
    if (!pl->ext) return;
    for (int k = 0; k < N434FX_PARTS; k++) if (pl->part[k].arp.running) pl->part[k].arp.ext_ticks += ticks;
    if (pl->rhy.running) pl->rhy.ext_ticks += ticks; else pl->rhy.ext_ticks = 0;   /* (standing still: don't save up, otherwise it races ahead at the start) */
    if (pl->rec.mode == REC_COUNT || pl->rec.mode == REC_REAL) pl->rec.ext_ticks += ticks;
}

/* volume of a track: (level/100)^2, or silent; a change glides over a few blocks */
static int32_t mix_gain(int level, int mute) { return mute ? 0 : level == N434_LEVEL_1 ? 1 << 24 : level * level * 1678; }
static int32_t gain_step(int32_t *gain, int32_t to)            /* one block on towards the new setting; returns the previous one */
{
    int32_t g = *gain, next = g + (to - g) / 8;
    if (next - to < 1 << 15 && to - next < 1 << 15) next = to;
    *gain = next;
    return g;
}
static void mix_apply(int32_t *gain, int32_t to, int32_t *l, int32_t *r, int n)
{
    int32_t g = gain_step(gain, to), next = *gain, d;
    if (g == to) {
        const Mul m = mul_of(g);
        if (g > 1 << 24) for (int i = 0; i < n; i++) { l[i] = n434_mul24(l[i], g); r[i] = n434_mul24(r[i], g); }
        else if (g < 1 << 24) for (int i = 0; i < n; i++) { l[i] = mul_by(l[i], m); r[i] = mul_by(r[i], m); }
        return;
    }
    d = (next - g) / n;
    for (int i = 0; i < n; i++) { g += d; l[i] = n434_mul24(l[i], g); r[i] = n434_mul24(r[i], g); }
}

static void meter_take(int32_t *peak, const int32_t *l, const int32_t *r, int n)   /* (every other sample is enough for the eye) */
{
    int32_t p = *peak;
    for (int i = 0; i < n; i += 2) {
        const int32_t a = l[i] < 0 ? -l[i] : l[i], b = r[i] < 0 ? -r[i] : r[i];
        if (a > p) p = a;
        if (b > p) p = b;
    }
    *peak = p;
}

/* LIVE FX: FILTER over the whole mix. To the left a low-pass (18 kHz .. 90 Hz), to the right a high-pass (20 Hz .. 8.5 kHz). It glides
 * there in ~20 ms and comes in over the first step, so going through the middle doesn't click. */
static void lf_factors(N434Player *pl)
{
    static const int32_t G[65] = {                       /* tan(pi f / 44100) in Q24, f = 20 Hz .. 18 kHz, 64 equal steps */
        23903, 26584, 29565, 32881, 36568, 40669, 45230, 50302, 55943, 62216, 69193,
        76953, 85583, 95180, 105854, 117725, 130927, 145611, 161940, 180102, 200301, 222765,
        247750, 275538, 306443, 340817, 379050, 421574, 468873, 521485, 580010, 645114, 717541,
        798123, 887784, 987560, 1098607, 1222219, 1359850, 1513130, 1683894, 1874216, 2086445, 2323250,
        2587687, 2883266, 3214054, 3584801, 4001109, 4469665, 4998554, 5597711, 6279555, 7059934, 7959534,
        9006079, 10237848, 11709572, 13502783, 15745129, 18649264, 22599157, 28368707, 37790807, 56528008 };
    int32_t p = pl->lf_pos < 0 ? -pl->lf_pos : pl->lf_pos, i, g, k, d;
    p = pl->lf_pos < 0 ? 64 * 256 - p * 50 / 64 : p * 57 / 64;
    i = p >> 8;
    g = i >= 64 ? G[64] : G[i] + ((G[i + 1] - G[i]) >> 8) * (p & 255);
    k = 23726566 - pl->lf_reso * 153791;                 /* 1/Q: 1.41 .. 0.25 */
    d = (1 << 24) + n434_mul24(g, g + k);
    pl->lf_k = k;
    pl->lf_a1 = (int32_t)(0xFFFFFFFFu / ((uint32_t)d >> 8)) << 8;
    if (pl->lf_a1 > 1 << 24) pl->lf_a1 = 1 << 24;
    pl->lf_a2 = n434_mul24(g, pl->lf_a1); pl->lf_a3 = n434_mul24(g, pl->lf_a2);
}
static void live_filter(N434Player *pl, int32_t *l, int32_t *r, int n)
{
    int32_t d = pl->lf_to * 256 - pl->lf_pos, was = pl->lf_pos < 0 ? -pl->lf_pos : pl->lf_pos, at, wet, *x[2] = { l, r };
    if (!pl->lf_pos) {                                    /* begin as if this sample had always been there */
        pl->lf_ic[0] = pl->lf_ic[2] = 0;
        pl->lf_ic[1] = d < 0 ? l[0] : 0; pl->lf_ic[3] = d < 0 ? r[0] : 0;
    }
    if (d) {
        const int32_t at0 = pl->lf_pos, far = at0 < 0 ? -at0 : at0;
        int32_t s = d / 32;
        if (s > -8 && s < 8) s = d < -8 ? -8 : d > 8 ? 8 : d;
        if (far < 256) s = s < -32 ? -32 : s > 32 ? 32 : s;                             /* the first step: a fade of 3 ms */
        pl->lf_pos = at0 + s;
        if (far >= 256 && (at0 < 0 ? pl->lf_pos > -256 : pl->lf_pos < 256)) pl->lf_pos = at0 < 0 ? -255 : 255;
        if (far < 256 && at0 && (at0 ^ pl->lf_pos) < 0) pl->lf_pos = 0;                 /* always by way of the middle */
    }
    at = pl->lf_pos * 128 + pl->lf_reso;
    if (at != pl->lf_at && pl->lf_pos) { pl->lf_at = at; lf_factors(pl); }
    wet = pl->lf_pos < 0 ? -pl->lf_pos : pl->lf_pos;
    was = was > 256 ? 256 : was; wet = wet > 256 ? 256 : wet;
    for (int c = 0; c < 2; c++) {
        MulSvf f;
        const Mul kh = mul_of(pl->lf_k >> 1);
        const int high = pl->lf_pos > 0 || (!pl->lf_pos && pl->lf_at > 0), all = was == 256 && wet == 256;
        int32_t w = was << 16; const int32_t dw = (wet - was) * 65536 / n;
        int32_t *y = x[c];
        f.a1 = mul_of(pl->lf_a1); f.a2 = mul_of(pl->lf_a2); f.a3 = mul_of(pl->lf_a3); f.ic1 = pl->lf_ic[c * 2]; f.ic2 = pl->lf_ic[c * 2 + 1];
        for (int i = 0; i < n; i++) {
            int32_t bp, v = msvf(&f, y[i], &bp);
            if (high) v = y[i] - 2 * mul_by(bp, kh) - v;
            if (all) y[i] = v; else { w += dw; y[i] += n434_mul24(v - y[i], w); }
        }
        pl->lf_ic[c * 2] = f.ic1; pl->lf_ic[c * 2 + 1] = f.ic2;
    }
}

#define DRUM_COST 14                            /* points for a busy rhythm (the busiest hits, not the average) */
void n434_player_render(N434Player *pl, int32_t *L, int32_t *R, int frames)
{
    pl->pool.extra = pl->rhy.running ? DRUM_COST : 0;
    for (int pos = 0; pos < frames; pos += N434FX_BLOCK) {
        int n = frames - pos < N434FX_BLOCK ? frames - pos : N434FX_BLOCK;
        if (pl->thr_tail > 0) throw_run(pl, n);
        if (pl->rec.mode == REC_COUNT || pl->rec.mode == REC_REAL) rec_process(pl, n);
        if (pl->song_over) n434_player_rhythm_stop(pl);  /* (SONG: the end) */
        if (pl->nx > NX_SONG && !pl->rhy.running && pl->nx_take && pl->rec.mode == REC_OFF) next_take(pl, -1);   /* all stands still: at once */
        if (pl->rhy_mode == RHY_KEYS && !keyed_arp(pl, NULL)) n434_player_rhythm_stop(pl);   /* keys up: the rhythm stops along */
        if (pl->rhy.running) n434_rhythm_process(&pl->rhy, n, rhy_hit_cb, pl);   /* (first: this is where the notes from the patterns come from too) */
        for (int k = 0; k < N434FX_PARTS; k++) {
            N434Part *q = &pl->part[k];
            if (q->fresh) {                 /* the first step sounds now; after that it runs exactly along with the rhythm */
                q->arp.ext_ticks = 0;
                n434_arp_process(&q->arp, 0, note_cb, cut_cb, q);
                q->arp.acc = pl->rhy.acc; q->arp.ticks_left -= pl->rhy.bar + 1 - q->fresh;
                q->fresh = 0;
            } else if (arp_on(q)) n434_arp_process(&q->arp, n, note_cb, cut_cb, q);
        }
        {   /* each track apart: only FX TRACK through the insert effect, then the mix, and together the reverb or delay */
            const N434Patch *fp = &pl->part[pl->fxp].synth.patch;
            int32_t dl[N434FX_BLOCK], dr[N434FX_BLOCK], sl[N434FX_BLOCK], sr[N434FX_BLOCK];
            int32_t *l = L + pos, *r = R + pos;
            for (int i = 0; i < n; i++) sl[i] = sr[i] = 0;
            for (int j = 0; j < N434FX_PARTS; j++) {   /* FX TRACK first: that one goes straight into l and r (the buffer of the app isn't empty), the others are added */
                int k = !j ? pl->fxp : j <= pl->fxp ? j - 1 : j;
                N434Part *q = &pl->part[k];
                const uint16_t *v = q->synth.patch.v;
                int32_t send, ds, g = mix_gain(q->level, q->mute), *tl = j ? dl : l, *tr = j ? dr : r;
                if (j) g = n434_mul24(g, q->ins);
                send = (pl->thr[k] > 0 ? 127 : q->send >= 0 ? q->send : v[P_REV_SW] ? v[P_REV_SEND] : 0) * 132104;
                if (j && n434fx_quiet(&q->synth, n)) { gain_step(&q->gain, g); q->sendg = send; continue; }
                n434fx_render(&q->synth, tl, tr, n);
                if (q->sendg != send && !tl[n - 1] && !tr[n - 1]) q->sendg = send;   /* (silent: no need to glide) */
                ds = send; send = gain_step(&q->sendg, send); ds = send == ds ? 0 : (q->sendg - send) / n;
                if (!j) {                       /* the volume comes after the insert effect: a compressor or distortion would undo it */
                    int32_t g0 = q->gain, g1 = g0, s1 = q->sendg, a;
                    gain_step(&g1, g);
                    a = n434_mul24(send, g0);
                    n434_effects_insert(&pl->fx, fp, l, r, sl, sr, a, g0 == g1 && !ds ? 0 : (n434_mul24(s1, g1) - a) / n, n);
                }
                mix_apply(&q->gain, g, tl, tr, n);
                if (pl->meter) meter_take(&pl->peak[k], tl, tr, n);
                if (!j) continue;
                n434_effects_send(dl, dr, sl, sr, send, ds, n);
                for (int i = 0; i < n; i++) { l[i] += dl[i]; r[i] += dr[i]; }
            }
            n434_effects_reverb(&pl->fx, fp, rev_on(pl), sl, sr, l, r, n);
        }
        if (!pl->meter && mix_gain(pl->dlevel, pl->dmute) == 1 << 24 && pl->dgain == 1 << 24) n434_drums_render(&pl->drums, L + pos, R + pos, n);
        else if (!n434_drums_active(&pl->drums)) gain_step(&pl->dgain, mix_gain(pl->dlevel, pl->dmute));
        else {
            int32_t dl[N434FX_BLOCK], dr[N434FX_BLOCK];
            for (int i = 0; i < n; i++) dl[i] = dr[i] = 0;
            n434_drums_render(&pl->drums, dl, dr, n);
            mix_apply(&pl->dgain, mix_gain(pl->dlevel, pl->dmute), dl, dr, n);
            if (pl->meter) meter_take(&pl->peak[N434FX_PARTS], dl, dr, n);
            for (int i = 0; i < n; i++) { L[pos + i] += dl[i]; R[pos + i] += dr[i]; }
        }
        if (pl->lf_to || pl->lf_pos) live_filter(pl, L + pos, R + pos, n);
    }
}

#define OUT_TOP (1 << 24)
void n434_out_block(N434Out *o, int32_t *L, int32_t *R)
{
    int32_t pk = 0, need = OUT_TOP, g = o->g ? o->g : OUT_TOP, to, d;
    for (int i = 0; i < N434FX_BLOCK; i++) {
        int32_t a = L[i] < 0 ? -L[i] : L[i], b = R[i] < 0 ? -R[i] : R[i];
        if (a > pk) pk = a;
        if (b > pk) pk = b;
    }
    if (pk > OUT_TOP / 4) need = ((OUT_TOP / 4) / ((pk >> 12) + 1)) << 12;   /* (x4 hierna) */
    to = g + ((OUT_TOP - g) >> 8) + 1;                       /* back to full in ~0.1 s */
    if (o->need && to > o->need) to = o->need;               /* the block that sounds now, and the next one */
    if (to > need) to = need;
    if (to > OUT_TOP) to = OUT_TOP;
    d = (to - g) / N434FX_BLOCK;
    if (!d && g == OUT_TOP) {                                /* nothing to turn down, as it nearly always is: x 1 */
        for (int i = 0; i < N434FX_BLOCK; i++) {
            int32_t a = o->l[i] >> 7, b = o->r[i] >> 7;
            o->l[i] = L[i]; o->r[i] = R[i];
            L[i] = a > 32767 ? 32767 : a < -32767 ? -32767 : a; R[i] = b > 32767 ? 32767 : b < -32767 ? -32767 : b;
        }
        o->g = to; o->need = need;
        return;
    }
    for (int i = 0; i < N434FX_BLOCK; i++) {
        int32_t a = o->l[i], b = o->r[i];
        o->l[i] = L[i]; o->r[i] = R[i];
        g += d;
        a = n434_mul24(a, g) >> 7; b = n434_mul24(b, g) >> 7;   /* Q24 x4 -> 16 bits */
        L[i] = a > 32767 ? 32767 : a < -32767 ? -32767 : a; R[i] = b > 32767 ? 32767 : b < -32767 ? -32767 : b;
    }
    o->g = to; o->need = need;
}

void n434_player_render_s16(N434Player *pl, int16_t *out, int frames)
{
    int32_t L[N434FX_BLOCK], R[N434FX_BLOCK];
    for (int pos = 0; pos < frames; pos += N434FX_BLOCK) {
        int n = frames - pos < N434FX_BLOCK ? frames - pos : N434FX_BLOCK;
        n434_player_render(pl, L, R, n);
        for (int i = 0; i < n; i++) {
            out[2 * (pos + i)]     = n434fx_to_s16(L[i]);
            out[2 * (pos + i) + 1] = n434fx_to_s16(R[i]);
        }
    }
}
