/* n434_arp.c - arpeggiator and Chord Memory (see n434_arp.h). */
#ifndef N434_FIRMWARE
#include <string.h>
#endif
#include "n434_arp.h"

static const uint8_t dur_pct[9] = { 30, 40, 50, 60, 70, 80, 90, 100, 120 };

int n434_swing = 50;                           /* swing in %: 50 = straight, 75 = heavy; only on 08_ and 16_ (see n434_arp.h) */

int n434_arp_step_ticks(int grid, int step)
{
    int odd = step & 1;
    switch (grid) {
    case 0: return 96;                         /* 04_  kwart */
    case 1: if (n434_swing > 50) { int e = 96 * n434_swing / 100; return odd ? 96 - e : e; }
            return 48;                         /* 08_  achtste */
    case 2: return odd ? 40 : 56;              /* 08L  light shuffle (an estimate: 58:42) */
    case 3: return odd ? 32 : 64;              /* 08H  heavy shuffle (2:1) */
    case 4: return 32;                         /* 08t  eighth triplet */
    case 5: if (n434_swing > 50) { int e = 48 * n434_swing / 100; return odd ? 48 - e : e; }
            return 24;                         /* 16_  zestiende */
    case 6: return odd ? 20 : 28;              /* 16L */
    case 7: return odd ? 16 : 32;              /* 16H */
    case 8: return 16;                         /* 16t  sixteenth triplet */
    }
    return 24;
}

void n434_style_copy(N434ArpStyle *d, const N434ArpStyle *s)
{
    int n = s->nrows > N434_ARP_ROWS ? N434_ARP_ROWS : s->nrows;
    memset(d, 0, sizeof *d);
    memset(d->orig, 128, sizeof d->orig);
    d->length = s->length; d->nrows = (uint8_t)n;
    memcpy(d->orig, s->orig, (unsigned)n);
    memcpy(d->grid, s->grid, (unsigned)n * N434_ARP_STEPS);
}
int n434_style_same(const N434ArpStyle *a, const N434ArpStyle *b)
{
    if (a->length != b->length || a->nrows != b->nrows) return 0;
    return !memcmp(a->orig, b->orig, a->nrows) && !memcmp(a->grid, b->grid, (unsigned)a->nrows * N434_ARP_STEPS);
}
static uint32_t xr(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }

void n434_arp_init(N434Arp *a, int32_t sr)
{
    memset(a, 0, sizeof *a);
    a->sr = sr;
    a->thresh = (uint32_t)sr * 600u;           /* ticks/s = tempo x 96/600 */
    a->tempo = 1200; a->grid = 5; a->dur = 7;
    a->rnd = a->hrnd = 0x2545F491u;
    for (int r = 0; r < N434_ARP_ROWS; r++) { a->row_note[r] = -1; a->row_off[r] = -1; }
}

void n434_arp_set(N434Arp *a, const N434ArpStyle *style, int grid, int motif, int dur, int octrange, int tempo)
{
    a->style = style;
    a->grid = grid < 0 || grid > 8 ? 5 : grid;
    a->motif = motif < 0 || motif > 9 ? 0 : motif;
    a->dur = dur < 0 || dur > 11 ? 7 : dur;
    a->octrange = octrange < -3 ? -3 : octrange > 3 ? 3 : octrange;
    a->tempo = tempo < 200 ? 200 : tempo > 2500 ? 2500 : tempo;
}

/* ---- notes on/off, counted per pitch (two rows, same note) */
static void emit_on(N434Arp *a, int note, int vel, N434ArpNoteFn fn, void *ctx)
{
    if (a->refc[note]) fn(ctx, note, 0);       /* strike again */
    if (a->refc[note] < 255) a->refc[note]++;
    fn(ctx, note, vel);
}
static void row_release(N434Arp *a, int r, N434ArpNoteFn fn, void *ctx)
{
    int n = a->row_note[r];
    if (n < 0) return;
    a->row_note[r] = -1; a->row_off[r] = -1;
    if (a->refc[n] && --a->refc[n] == 0) fn(ctx, n, 0);
}

/* ---- linking rows to pressed keys (motif) */
static int seq_len(const N434Arp *a, int P)
{
    int dir = a->motif == ARP_RN_L ? 3 : a->motif / 3;
    if (dir == 2) return P > 1 ? 2 * P - 2 : 1;
    return P;
}

static int compute_map(N434Arp *a, int *seqlen)
{
    const N434ArpStyle *st = a->style;
    int n = st->nrows, m = a->nkeys;
    const uint8_t *K = a->keys;
    *seqlen = 1;
    if (m == 0) return 0;
    if (m <= n) {                                /* too few keys: the highest fills up */
        for (int i = 0; i < n; i++) a->map[i] = K[i < m ? i : m - 1];
        return 1;
    }
    int kind = a->motif == ARP_RN_L ? 0 : a->motif % 3;      /* 0 L, 1 H, 2 _ */
    int dir  = a->motif == ARP_RN_L ? 3 : a->motif / 3;      /* 0 up, 1 down, 2 up-down, 3 random */
    int first_row = 0, w = n, pool0 = 0, poolN = m;
    if (kind == 0) { a->map[0] = K[0]; first_row = 1; w = n - 1; pool0 = 1; }
    else if (kind == 1) {
        a->map[0] = K[0]; first_row = 1;
        if (n >= 2) { a->map[n - 1] = K[m - 1]; w = n - 2; pool0 = 1; poolN = m - 1; }
        else { w = 0; }
    }
    if (w <= 0) return 1;
    int P = (poolN - pool0) - w + 1;
    if (P < 1) P = 1;
    *seqlen = seq_len(a, P);
    int c = a->cycle % *seqlen, pos;
    switch (dir) {
    case 0:  pos = c; break;
    case 1:  pos = P - 1 - c; break;
    case 2:  pos = c < P ? c : *seqlen - c; break;
    default: pos = a->rnd_pos % P; break;
    }
    for (int j = 0; j < w; j++) a->map[first_row + j] = K[pool0 + pos + j];
    return 1;
}

static int gate_ticks(const N434Arp *a, int r, int s)
{
    const N434ArpStyle *st = a->style;
    int L = st->length, t = 0;
    if (a->dur == ARP_DUR_FUL) {                 /* until the next note in this row */
        int k = s;
        do { t += n434_arp_step_ticks(a->grid, k); k = (k + 1) % L; }
        while (k != s && !(st->grid[r][k] >= 1 && st->grid[r][k] <= 127));
        return t;
    }
    int k = s + 1;
    while (k < L && st->grid[r][k] == N434_ARP_TIE) k++;
    for (int i = s; i < k - 1; i++) t += n434_arp_step_ticks(a->grid, i);
    int pct = a->dur <= 8 ? dur_pct[a->dur] : 100;
    t += n434_arp_step_ticks(a->grid, k - 1) * pct / 100;
    return t < 1 ? 1 : t;
}

int n434_human_ticks(uint32_t *rnd, int human) { return human > 0 ? (int)(xr(rnd) >> 8) % (human / 2 + 1) : 0; }
int n434_human_vel(uint32_t *rnd, int human, int vel)
{
    if (human <= 0) return vel;
    vel += (int)((xr(rnd) >> 8) % (uint32_t)(4 * human + 1)) - 2 * human;
    return vel < 1 ? 1 : vel > 127 ? 127 : vel;
}
static int step_time(N434Arp *a, int s)                  /* ticks until the next step: with GROOVE a bit more or less, never adrift */
{
    int t = n434_arp_step_ticks(a->grid, s), to;
    if (!a->feel && !a->late) return t;
    a->pos = (a->pos + t) % 384;
    to = a->feel ? a->feel[a->pos / 24] + n434_human_ticks(&a->hrnd, a->human) : 0;
    to += t - a->late;
    if (to < 1) to = 1;
    a->late += to - t;
    return to;
}

static void do_step(N434Arp *a, N434ArpNoteFn fn, N434ArpCutFn cut, void *ctx)
{
    const N434ArpStyle *st = a->style;
    int s = a->step, seqlen;
    if (s == 0) a->rnd_pos = (int)(xr(&a->rnd) >> 8);
    if (!compute_map(a, &seqlen)) return;
    int span = a->octrange < 0 ? -a->octrange : a->octrange;
    int oct = span ? (a->cycle / seqlen) % (span + 1) : 0;
    if (a->octrange < 0) oct = -oct;
    int ft = a->dur == ARP_DUR_FT1 || a->dur == ARP_DUR_FT2, ft_done = 0;
    int play = !a->chance || a->chance[s] >= 100 || (int)(xr(&a->rnd) % 100u) < a->chance[s];   /* chance per step */

    for (int r = 0; r < st->nrows && r < N434_ARP_ROWS; r++) {
        int v = st->grid[r][s];
        if (v < 1 || v > 127 || !play) continue;
        if (ft) {                                /* the note becomes a filter step (the scale is an estimate) */
            if (ft_done || !cut) continue;
            int ref, p;
            if (a->dur == ARP_DUR_FT2) { ref = st->orig[0]; p = st->orig[r]; }
            else { ref = a->keys[0]; p = a->map[r]; }
            p += oct * 12;
            cut(ctx, (int32_t)(p - ref) * 65536 / 12 + 65536);
            a->ft_off = gate_ticks(a, r, s);
            ft_done = 1;
            continue;
        }
        row_release(a, r, fn, ctx);
        int note = a->map[r] + oct * 12;
        if (note < 0) note = 0;
        if (note > 127) note = 127;
        emit_on(a, note, a->feel ? n434_human_vel(&a->hrnd, a->human, v) : v, fn, ctx);
        a->row_note[r] = note;
        a->row_off[r] = gate_ticks(a, r, s);
    }
    a->ticks_left = step_time(a, s);
    if (++a->step >= st->length) { a->step = 0; a->cycle++; }
}

void n434_arp_stop(N434Arp *a, N434ArpNoteFn fn, N434ArpCutFn cut, void *ctx)
{
    for (int r = 0; r < N434_ARP_ROWS; r++) row_release(a, r, fn, ctx);
    for (int n = 0; n < 128; n++) if (a->refc[n]) { a->refc[n] = 0; fn(ctx, n, 0); }
    if (a->ft_off > 0 && cut) cut(ctx, 0);
    a->ft_off = 0;
    a->running = 0; a->pending = 0;
}

static void set_add(uint8_t *set, int *n, int note)
{
    int i = 0;
    while (i < *n && set[i] < note) i++;
    if (i < *n && set[i] == note) return;
    if (*n >= 16) return;
    for (int j = *n; j > i; j--) set[j] = set[j - 1];
    set[i] = (uint8_t)note; (*n)++;
}
static void set_del(uint8_t *set, int *n, int note)
{
    for (int i = 0; i < *n; i++)
        if (set[i] == note) { for (int j = i; j < *n - 1; j++) set[j] = set[j + 1]; (*n)--; return; }
}

void n434_arp_key(N434Arp *a, int note, int on, N434ArpNoteFn fn, void *ctx)
{
    if (note < 0 || note > 127) return;
    if (on) {
        if (a->hold && a->nphys == 0) a->nkeys = 0;          /* a new chord replaces the held one */
        set_add(a->phys, &a->nphys, note);
        set_add(a->keys, &a->nkeys, note);
        if (!a->running) {
            a->running = 1; a->pending = 1;
            a->step = 0; a->cycle = 0; a->ticks_left = 0; a->acc = 0; a->late = 0; a->pos = 0;
        }
    } else {
        set_del(a->phys, &a->nphys, note);
        if (!a->hold) set_del(a->keys, &a->nkeys, note);
        if (a->nkeys == 0) n434_arp_stop(a, fn, NULL, ctx);
    }
}

void n434_arp_set_hold(N434Arp *a, int on, N434ArpNoteFn fn, void *ctx)
{
    a->hold = on;
    if (!on) {
        memcpy(a->keys, a->phys, sizeof a->keys); a->nkeys = a->nphys;
        if (a->nkeys == 0) n434_arp_stop(a, fn, NULL, ctx);
    }
}

void n434_arp_process(N434Arp *a, int frames, N434ArpNoteFn fn, N434ArpCutFn cut, void *ctx)
{
    if (!a->running || !a->style || a->style->length == 0) { a->ext_ticks = 0; return; }   /* (standing still: don't save up ticks) */
    if (a->pending) { a->pending = 0; do_step(a, fn, cut, ctx); }
    uint32_t ticks;
    if (a->ext) { ticks = (uint32_t)a->ext_ticks; a->ext_ticks = 0; }
    else {
        uint32_t total = a->acc + (uint32_t)frames * (uint32_t)a->tempo * N434_ARP_PPQ;
        ticks = total / a->thresh;
        a->acc = total % a->thresh;
    }
    while (ticks--) {
        for (int r = 0; r < N434_ARP_ROWS; r++)
            if (a->row_off[r] > 0 && --a->row_off[r] == 0) row_release(a, r, fn, ctx);
        if (a->ft_off > 0 && --a->ft_off == 0 && cut) cut(ctx, 0);
        if (--a->ticks_left <= 0) do_step(a, fn, cut, ctx);
        if (!a->running) return;
    }
}

int n434_chord_expand(const N434ChordForm *f, int key, uint8_t *out, int max)
{
    int n = 0;
    for (int i = 0; i < f->count && n < max; i++) {
        int x = key + f->notes[i];
        if (x >= 0 && x <= 127) out[n++] = (uint8_t)x;
    }
    return n;
}
