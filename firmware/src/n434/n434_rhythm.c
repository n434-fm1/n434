/* n434_rhythm.c - see n434_rhythm.h. */
#ifndef N434_FIRMWARE
#include <string.h>
#endif
#include "n434_rhythm.h"

void n434_rhythm_init(N434Rhythm *r, int32_t sr)
{
    memset(r, 0, sizeof *r);
    r->sr = sr;
    r->thresh = (uint32_t)sr * 600u;            /* as the arp: tempo×10 × 96 per tick ... */
    r->tempo = 1200; r->grid = 5;
}

void n434_rhythm_set(N434Rhythm *r, const N434ArpStyle *style, int grid, int tempo)
{
    r->style = style;
    r->grid = grid < 0 || grid > 8 ? 5 : grid;
    if (tempo >= 200 && tempo <= 2500) r->tempo = tempo;
    if (r->style && r->step >= r->style->length) r->step = 0;
    if (r->style && r->shadow >= r->style->length) r->shadow = 0;
}

void n434_rhythm_start(N434Rhythm *r)
{
    r->running = 1; r->pending = 1; r->step = 0; r->shadow = 0; r->ticks_left = 0; r->acc = 0; r->bar = 0; r->bars = 0; r->rt_cnt = 0;
    if (r->next) { r->style = r->next; r->next = 0; }
}

void n434_rhythm_set_at_bar(N434Rhythm *r, const N434ArpStyle *style)
{
    if (!r->running || !r->style) { r->style = style; r->next = 0; if (style && r->step >= style->length) r->step = 0; if (style && r->shadow >= style->length) r->shadow = 0; return; }
    r->next = style == r->style ? 0 : style;
}

void n434_rhythm_start_at(N434Rhythm *r, uint32_t acc, int ticks_left)
{
    r->running = 1; r->pending = 0; r->step = 0; r->shadow = 0; r->rt_cnt = 0; r->acc = acc;
    r->ticks_left = ticks_left > 0 ? ticks_left : 1;
    r->bars = -1;
    r->bar = 384 - r->ticks_left;                /* (the bar begins with the first step) */
    if (r->next) { r->style = r->next; r->next = 0; }
}

void n434_rhythm_stop(N434Rhythm *r) { r->running = 0; r->pending = 0; }

static uint32_t rx(uint32_t *s) { uint32_t x = *s ? *s : 0x9E3779B9u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }

static void rhy_hits(N434Rhythm *r, int st, int retrig, N434HitFn fn, void *ctx)   /* the hits of step st */
{
    const N434ArpStyle *s = r->style;
    for (int row = 0; row < s->nrows && row < N434_ARP_ROWS; row++) {
        int v = s->grid[row][st];
        if (v >= 1 && v <= 127 && s->orig[row] < 128) fn(ctx, s->orig[row], retrig ? (v * 3) / 4 + 8 : v);
    }
}

static void rhy_do_step(N434Rhythm *r, N434HitFn fn, void *ctx)
{
    const N434ArpStyle *s = r->style;
    int len = s->length ? s->length : 1, st, n = 1;
    if (r->stutter) {                           /* STUTTER: repeat 4 steps, then 2, then that one all the time (not faster than the grid) */
        st = (r->st_start + r->st_rep) % len;
        if (++r->st_rep >= r->st_len) { r->st_rep = 0; if (r->st_len > 1) r->st_len >>= 1; }
        rhy_hits(r, st, 0, fn, ctx);
    } else {
        st = r->shadow % len;
        if (!r->chance || r->chance[st] >= 100 || (int)(rx(&r->rnd) % 100u) < r->chance[st]) {   /* chance per step */
            rhy_hits(r, st, 0, fn, ctx);
            if (r->ratch && r->ratch[st] > 1) n = r->ratch[st] > 4 ? 4 : r->ratch[st];
        } else n = 0;
    }
    r->rt_fill = 0;
    if (r->fill) {                              /* FILL: a snare roll (38) that swells, two hits per step; the beat just goes on */
        int v = 36 + r->fill_n * 4; if (v > 96) v = 96;
        fn(ctx, 38, v); r->fill_n++;
        r->rt_fill = v;
        if (n < 2) n = 2;
    }
    r->ticks_left = n434_arp_step_ticks(r->grid, st);
    r->rt_cnt = n > 1 ? n - 1 : 0; r->rt_step = st;
    r->rt_int = r->ticks_left / (n > 1 ? n : 1); if (r->rt_int < 1) r->rt_int = 1;
    r->rt_left = r->rt_int;
    r->shadow = (r->shadow + 1) % len;
    r->step = r->stutter ? (st + 1) % len : r->shadow;
    r->beats++;
}

void n434_rhythm_fill(N434Rhythm *r, int on) { r->fill = on; r->fill_n = 0; }
void n434_rhythm_stutter(N434Rhythm *r, int on)
{
    const N434ArpStyle *s = r->style;
    int len = s && s->length ? s->length : 16;
    if (on && !r->stutter) { r->st_start = (r->shadow + len - 1) % len; r->st_start -= r->st_start % 4; r->st_len = 4; r->st_rep = 0; }
    r->stutter = on;
    if (!on) r->step = r->shadow;
}
void n434_rhythm_restart(N434Rhythm *r)
{
    if (!r->running) return;
    r->shadow = 0; r->step = 0; r->pending = 1; r->ticks_left = 0; r->bar = 0; r->bars = 0; r->rt_cnt = 0;
}

void n434_rhythm_process(N434Rhythm *r, int frames, N434HitFn fn, void *ctx)
{
    if (!r->running || !r->style || r->style->length == 0) { r->ext_ticks = 0; return; }
    if (r->pending) { r->pending = 0; if (r->tick) r->tick(ctx, 0); if (r->next) { r->style = r->next; r->next = 0; } rhy_do_step(r, fn, ctx); }
    uint32_t ticks;
    if (r->ext) { ticks = (uint32_t)r->ext_ticks; r->ext_ticks = 0; }
    else {
        uint32_t total = r->acc + (uint32_t)frames * (uint32_t)r->tempo * N434_ARP_PPQ;
        ticks = total / r->thresh;
        r->acc = total % r->thresh;
    }
    while (ticks--) {
        int nb = ++r->bar >= 384;
        if (nb) { r->bar = 0; r->bars++; }
        if (r->tick) r->tick(ctx, r->bar);
        if (nb) {                               /* a new bar: a waiting style begins now, from step 1 */
            if (r->next) { r->style = r->next; r->next = 0; r->step = 0; r->shadow = 0; rhy_do_step(r, fn, ctx); continue; }
        }
        if (r->rt_cnt && --r->rt_left <= 0) {     /* ratchet: the same step again (with FILL: only the roll) */
            if (r->rt_fill) fn(ctx, 38, r->rt_fill - 6); else rhy_hits(r, r->rt_step, 1, fn, ctx);
            r->rt_cnt--; r->rt_left = r->rt_int;
        }
        if (--r->ticks_left <= 0) rhy_do_step(r, fn, ctx);
    }
}
