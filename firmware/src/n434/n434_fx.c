/*
 * n434_fx.c - fixed-point sound engine. See n434_fx.h.
 *
 * Follows n434_engine.c (the float reference) step by step; differences:
 *   - envelopes run per block of 16 samples; the amplifier interpolates
 *     linearly within the block
 *   - filter coefficients per block (float version: per 4 samples)
 */
#ifndef N434_FIRMWARE
#include <string.h>                 /* (in Dinghy levert libc.c memset/memcpy) */
#endif
#include "n434_fx.h"
#include "n434_tables.h"
#include "n434_mul.h"

#define BLOCK N434FX_BLOCK

/* Always inline: Dinghy compiles with -Os, and small helpers would become
 * ordinary function calls then (dozens per sample). */
#define N434_INL static inline __attribute__((always_inline))

/* Probes for the MONITOR page (the app defines them; otherwise they do nothing).
 * 0 control, 1 oscillators, 2 mixing, 3 filter, 4 amplifier */
#ifndef N434_PROF_BEGIN
#define N434_PROF_BEGIN()
#define N434_PROF_MARK(k)
#endif
#define ONE   (1 << 24)                   /* 1.0 in Q24 */

/* ---------------------------------------------------------------- rekenhulp */
N434_INL int32_t mul24(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 24); }
N434_INL int32_t mul31(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 31); }
N434_INL int32_t iabs(int32_t x) { return x < 0 ? -x : x; }
N434_INL int32_t clampi(int32_t x, int32_t lo, int32_t hi) { return x < lo ? lo : x > hi ? hi : x; }

/* 2^(l/65536) as uint32, saturated. */
static uint32_t exp2_u32(int32_t l)
{
    int32_t n = l >> 16;
    uint32_t f = (uint32_t)l & 0xFFFF, i = f >> 8, w = f & 255;
    if (n >= 32) return 0xFFFFFFFFu;
    if (n < -2) return 0;
    uint32_t m = n434_exp2_tab[i] + (((n434_exp2_tab[i + 1] - n434_exp2_tab[i]) * w) >> 8);  /* Q30 */
    if (n >= 31) return m >= 0x80000000u ? 0xFFFFFFFFu : m << 1;
    if (n == 30) return m;
    return m >> (30 - n);
}

/* Number of leading zeros; our own, as the chip has no libgcc for __builtin_clz. */
N434_INL int clz32(uint32_t x)
{
    int n = 0;
    if (!(x & 0xFFFF0000u)) { n += 16; x <<= 16; }
    if (!(x & 0xFF000000u)) { n += 8;  x <<= 8; }
    if (!(x & 0xF0000000u)) { n += 4;  x <<= 4; }
    if (!(x & 0xC0000000u)) { n += 2;  x <<= 2; }
    if (!(x & 0x80000000u)) { n += 1; }
    return n;
}

/* log2(x) in Q16. (For x = 0 a very small number, but not -(64 << 16): that is 0xFFC00000,
 * and the Dinghy build refuses constants like that because they look like a ROM address.) */
static int32_t ilog2_q16(uint32_t x)
{
    if (!x) return -(48 << 16);
    int n = 31 - clz32(x);
    uint32_t m = x << (31 - n), i = (m >> 23) & 255, w = (m >> 15) & 255;
    return (n << 16) + (int32_t)(n434_log2_tab[i] + (((n434_log2_tab[i + 1] - n434_log2_tab[i]) * w) >> 8));
}

N434_INL int32_t sin_q24(uint32_t p)
{
    uint32_t i = p >> 22, w = (p >> 14) & 255;
    int32_t a = n434_sin_tab[i], b = n434_sin_tab[i + 1];
    return a + (((b - a) * (int32_t)w) >> 8);
}

N434_INL int32_t tanh_q24(int32_t x)
{
    int32_t s = x >> 31, ax = (x ^ s) - s, y;      /* s: -1 below zero */
    uint32_t i = (uint32_t)ax >> 18;               /* step 1/64 */
    if (i >= 256) y = n434_tanh_tab[256];
    else {
        const int32_t *p = &n434_tanh_tab[i];
        y = p[0] + (((p[1] - p[0]) * ((ax >> 10) & 255)) >> 8);
    }
    return (y ^ s) - s;
}

/* 1/den in Q24, for den >= 1.0 (Q24) and < 64. 32-bit divisions only. */
static int32_t recip_q24(int32_t den)
{
    uint32_t d16 = (uint32_t)den >> 8;
    if (d16 < 65536) d16 = 65536;
    uint32_t q = 0x7FFFFFFFu / d16, r = 0x7FFFFFFFu % d16;
    return (int32_t)((q << 9) + ((r << 9) / d16));
}

/* Step size per block for an exponential envelope with a time constant
 * of 2^(L/65536) blocks. */
static int32_t rate_from_log2tau(int32_t L)
{
    int32_t x = L - N434_RATE_LMIN_Q16;
    if (x <= 0) return (int32_t)n434_rate_tab[0];
    int32_t i = x >> 12;
    if (i >= N434_RATE_N - 1) return (int32_t)n434_rate_tab[N434_RATE_N - 1];
    int32_t w = (x >> 4) & 255;
    int64_t a = n434_rate_tab[i], b = n434_rate_tab[i + 1];
    return (int32_t)(a + (((b - a) * w) >> 8));
}

static int32_t g_from_log2(int32_t x)                 /* x = log2(fc/sr), Q16 */
{
    x = clampi(x, N434_G_XMIN_Q16, N434_G_XMAX_Q16) - N434_G_XMIN_Q16;
    int32_t i = x >> 11, w = (x >> 3) & 255;
    if (i >= N434_G_N - 1) return n434_g_tab[N434_G_N - 1];
    int64_t a = n434_g_tab[i], b = n434_g_tab[i + 1];
    return (int32_t)(a + (((b - a) * w) >> 8));
}

static void svf_coef(N434FxSvfCoef *c, int32_t log2_fc_sr, int32_t k)
{
    int32_t g = g_from_log2(log2_fc_sr);
    c->a1 = recip_q24(ONE + mul24(g, g + k));
    c->a2 = mul24(g, c->a1);
    c->a3 = mul24(g, c->a2);
    c->k  = k;
}

N434_INL int32_t svf_tick(N434FxSvf *f, const N434FxSvfCoef *c, int32_t x, int32_t *bp, int32_t *hp)
{
    int32_t v3 = x - f->ic2;
    int32_t v1 = mul24(c->a1, f->ic1) + mul24(c->a2, v3);
    int32_t v2 = f->ic2 + mul24(c->a2, f->ic1) + mul24(c->a3, v3);
    f->ic1 = 2 * v1 - f->ic1;
    f->ic2 = 2 * v2 - f->ic2;
    if (bp) *bp = v1;
    if (hp) *hp = x - mul24(c->k, v1) - v2;
    return v2;
}

/* The low-pass output of svf_tick with less work, for the usual settings (cutoff up to ~10 kHz: a1 above 0.5, a2 and a3 below). */
N434_INL int svf_low(const N434FxSvfCoef *c) { return c->a1 >= ONE / 2 && c->a2 < ONE / 2 && c->a3 < ONE / 2; }
N434_INL int32_t svf_lp(N434FxSvf *f, int32_t a1, int32_t a2, int32_t a3, int32_t x)   /* a1..a3: << 8 */
{
    int32_t v3 = x - f->ic2;
    int32_t v1 = f->ic1 + mulh(f->ic1, a1) + mulh(v3, a2);
    int32_t v2 = f->ic2 + mulh(f->ic1, a2) + mulh(v3, a3);
    f->ic1 = 2 * v1 - f->ic1;
    f->ic2 = 2 * v2 - f->ic2;
    return v2;
}

static uint32_t xrnd(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
static int32_t  rnd_q24(uint32_t *s) { return (int32_t)xrnd(s) >> 7; }        /* -1..1 */

N434_INL int32_t bip_q15(int raw) { return clampi((raw - 64) * 520, -32767, 32767); }
N434_INL int32_t sq_q15(int32_t d) { return (d * iabs(d)) >> 15; }

/* ---------------------------------------------------------------- golfvormen */
enum { B_SAW, B_PULSE, B_TRI, B_SINE, B_NONE };


#define W50 0x80000000u
/* The same variations as n434_engine.c (saw_var, sqr_var, tri_var). */
static const FxWave saw_var[12] = {
    { B_SAW, 1, B_NONE, 0, W50, 0,    0, 0, 0, 0, 0 },
    { B_SAW, 1, B_NONE, 1, W50, 0,    0, 0, 131072, 0, 0 },
    { B_SAW, 1, B_PULSE,0, W50, 0,    0, 5872026, 0, 0, 0 },
    { B_SAW, 1, B_NONE, 0, W50, 0,    0, 0, 0, 33554432, 17403253 },
    { B_SAW, 1, B_SAW,  0, W50, 0,    65536, 5033165, 0, 0, 0 },
    { B_SAW, 1, B_SAW,  0, W50, 0,    38336, 3355443, 0, 0, 0 },
    { B_SAW, 1, B_SAW,  1, W50, 0,    103872, 2516582, 196608, 0, 0 },
    { B_SAW, 1, B_NONE, 1, W50, 0,    0, 0, 169408, 58720256, 16807842 },
    { B_SAW, 2, B_NONE, 0, W50, 328,  0, 0, 0, 0, 0 },
    { B_SAW, 2, B_NONE, 0, W50, 819,  0, 0, 0, 0, 0 },
    { B_SAW, 3, B_NONE, 0, W50, 546,  0, 0, 0, 0, 0 },
    { B_SAW, 7, B_NONE, 0, W50, 1201, 0, 0, 0, 0, 0 },
};
static const FxWave sqr_var[10] = {
    { B_PULSE, 1, B_NONE, 0, W50, 0, 0, 0, 0, 0, 0 },
    { B_PULSE, 1, B_NONE, 1, W50, 0, 0, 0, 131072, 0, 0 },
    { B_PULSE, 1, B_NONE, 0, 2018634629u, 0, 0, 0, 0, 0, 0 },
    { B_PULSE, 1, B_PULSE,0, W50, 0, 65536, 5033165, 0, 0, 0 },
    { B_PULSE, 1, B_NONE, 1, W50, 0, 0, 0, 38336, 0, 0 },
    { B_PULSE, 2, B_NONE, 0, W50, 437, 0, 0, 0, 0, 0 },
    { B_PULSE, 1, B_SAW,  0, W50, 0, 0, 5033165, 0, 0, 0 },
    { B_PULSE, 1, B_NONE, 0, 1803886264u, 0, 0, 0, 0, 0, 0 },
    { B_PULSE, 1, B_SINE, 0, W50, 0, -65536, 6710886, 0, 0, 0 },
    { B_PULSE, 3, B_NONE, 0, W50, 655, 0, 0, 0, 0, 0 },
};
static const FxWave tri_var[5] = {
    { B_TRI,  1, B_NONE, 0, W50, 0, 0, 0, 0, 0, 0 },
    { B_SINE, 1, B_NONE, 0, W50, 0, 0, 0, 0, 0, 0 },
    { B_TRI,  1, B_NONE, 0, W50, 0, 0, 0, 0, 33554432, 17403253 },
    { B_TRI,  1, B_SINE, 0, W50, 0, 65536, 4194304, 0, 0, 0 },
    { B_SINE, 1, B_SINE, 0, W50, 0, 103872, 2516582, 0, 0, 0 },
};
static const int32_t det_gain[8] = { 0, 16777216, 11863283, 9686330, 0, 0, 0, 6341192 };   /* 1/sqrt(n) */
static const int32_t pnoise_gain[6] = { 16608596, 23488102, 33217193, 46976205, 66434386, 93952410 }; /* 0,7×sqrt(q) */

N434_INL int32_t naive(int base, uint32_t p, uint32_t w)
{
    switch (base) {
    case B_SAW:   return (int32_t)(p >> 7) - ONE;
    case B_PULSE: return (p < w ? ONE : -ONE) - ((int32_t)(w >> 7) - ONE);
    case B_TRI:   return ONE - 4 * iabs((int32_t)(p >> 8) - (1 << 23));
    case B_SINE:  return sin_q24(p);
    }
    return 0;
}

/* Jump of height h (Q24), f (Q16) of a sample before the sample moment. */
N434_INL void blep(int32_t h, uint32_t f, int32_t *cur, int32_t *prev)
{
    if (f > 65535) f = 65535;
    uint32_t f2 = (f * f) >> 16, g = 65536 - f;
    uint32_t g2 = (uint32_t)(((uint64_t)g * g) >> 16);
    *prev += (int32_t)(((int64_t)h * (int32_t)f2) >> 17);
    *cur  -= (int32_t)(((int64_t)h * (int32_t)g2) >> 17);
}

N434_INL uint32_t frac_q16(uint32_t after, uint32_t inv) { return (uint32_t)(((uint64_t)after * inv) >> 24); }
N434_INL uint32_t inv_of(uint32_t inc) { uint32_t d = inc >> 8; return 0xFFFFFFFFu / (d ? d : 1); }


static void osc_setup(const N434FxSynth *s, OscBlk *b, int32_t log_inc)
{
    switch (b->group) {
    case 0: b->ws = saw_var[b->var < 12 ? b->var : 0]; break;
    case 1: b->ws = sqr_var[b->var < 10 ? b->var : 0]; break;
    case 2: b->ws = (FxWave){ B_PULSE, 1, B_NONE, 0, (uint32_t)(b->var + 1) * 214748365u, 0, 0, 0, 0, 0, 0 }; break;
    case 3: break;   /* PWM: ws has been set by the caller */
    case 4: b->ws = tri_var[b->var < 5 ? b->var : 0]; break;
    default: b->ws = saw_var[0]; break;
    }
    const uint32_t maxinc = 1932735283u;               /* 0,45 × 2^32 */
    for (int i = 0; i < b->ws.ndet; i++) {
        int32_t off = b->ws.ndet > 1 ? (b->ws.det_q16 * (2 * i - (b->ws.ndet - 1))) / (b->ws.ndet - 1) : 0;
        uint32_t inc = exp2_u32(log_inc + off);
        b->inc[i] = inc > maxinc ? maxinc : inc;
        b->inv[i] = inv_of(b->inc[i]);
    }
    b->gn = det_gain[b->ws.ndet];
    if (b->ws.xbase != B_NONE) {
        uint32_t inc = exp2_u32(log_inc + b->ws.xratio_q16);
        b->xinc = inc > maxinc ? maxinc : inc; b->xinv = inv_of(b->xinc);
    }
    b->sinc = b->inc[0] >> 1; b->sinv = inv_of(b->sinc);
    int32_t log2_f0_sr = log_inc - (32 << 16);
    if (b->ws.warm_on) {
        int32_t g = g_from_log2(log2_f0_sr + b->ws.warm_q16);
        b->warmG = mul24(g, recip_q24(ONE + g));
    }
    if (b->group == 5) {
        int v = b->var < 20 ? b->var : 0;
        for (int k = 0; k < 2; k++) {
            int32_t l = n434_spect_log2_tab[2 * v + k];
            int32_t x = v < 10 ? l - s->log2sr : log2_f0_sr + l;
            svf_coef(&b->form[k], x, 2013266);         /* k = 0,12 */
        }
    }
    if (b->group == 6 && b->var >= 4) {
        int q = b->var - 3;                            /* q = 2^q: 2..64 */
        svf_coef(&b->noise, log2_f0_sr, ONE >> q);
        b->noise_gain = pnoise_gain[q - 1];
    }
}

/* One partial oscillator over a whole block. y[0..n]: y[i+1] gets sample i, y[i] the
 * polyBLEP correction of before the jump (one sample of delay, as it was per sample).
 * base and sync are constants at every call: the compiler makes a tight loop for each combination. */
N434_INL void comp_block(uint32_t *ph, const int base, uint32_t w, uint32_t inc, uint32_t inv, int32_t g,
                         const int sync, const uint8_t *wr, const uint32_t *wf, int32_t *y, int n, const int raw)
{
    if (raw) g = ONE;                                     /* raw: without gain (that follows once for all parts) */
    uint32_t p = *ph;
    for (int i = 0; i < n; i++) {
        if (sync && wr[i]) {
            uint32_t back = (uint32_t)(((uint64_t)inc * wf[i]) >> 16);
            uint32_t pat = p + inc - back;
            blep(raw ? naive(base, 0, w) - naive(base, pat, w) : mul24(naive(base, 0, w) - naive(base, pat, w), g), wf[i], &y[i + 1], &y[i]);
            p = back;
        } else {
            uint32_t p1 = p + inc;
            if (base == B_SAW) {
                if (p1 < p) blep(-2 * g, frac_q16(p1, inv), &y[i + 1], &y[i]);
            } else if (base == B_PULSE) {
                if (p1 < p) blep(2 * g, frac_q16(p1, inv), &y[i + 1], &y[i]);
                if ((uint32_t)(p1 - w) < inc) blep(-2 * g, frac_q16(p1 - w, inv), &y[i + 1], &y[i]);
            }
            p = p1;
        }
        y[i + 1] += raw ? naive(base, p, w) : mul24(naive(base, p, w), g);
    }
    *ph = p;
}

/* The two waveforms that nearly all sounds are made of, without sync and four samples at a time: the same numbers as
 * comp_block, with much less work. Between two jumps a saw only counts on, and a pulse stands still. */
#define X4(S) S(0) S(1) S(2) S(3)
#define JUMP(k, h, after) blep((h), frac_q16((after), inv), &y[i + (k) + 1], &y[i + (k)])
static void saw_raw(uint32_t *ph, uint32_t inc, uint32_t inv, int32_t *y)   /* without its -1.0: osc_block starts from there */
{
    uint32_t p = *ph, q;
    #define SAW1(k) q = p + inc; if (q < p) JUMP(k, -2 * ONE, q); y[i + (k) + 1] += (int32_t)(q >> 7); p = q;
    for (int i = 0; i < BLOCK; i += 4) { X4(SAW1) }
    #undef SAW1
    *ph = p;
}
static void pulse_run(uint32_t *ph, uint32_t w, uint32_t inc, uint32_t inv, int32_t hi, int32_t lo, int32_t h, int32_t *y)   /* h: the jump, up or down */
{
    uint32_t p = *ph, q;
    int32_t lev = p < w ? hi : lo;
    #define PUL1(k) q = p + inc; \
        if (q < p || q - w < inc) { if (q < p) JUMP(k, h, q); if (q - w < inc) JUMP(k, -h, q - w); lev = q < w ? hi : lo; } \
        y[i + (k) + 1] += lev; p = q;
    for (int i = 0; i < BLOCK; i += 4) { X4(PUL1) }
    #undef PUL1
    *ph = p;
}
#undef JUMP
#undef X4

/* Picks the specialised loop for this waveform (raw: without gain, see osc_block). */
#define COMP_SWITCH(SYNC, RAW) \
    switch (base) { \
    case B_SAW:   comp_block(ph, B_SAW,   w, inc, inv, g, SYNC, wr, wf, y, n, RAW); break; \
    case B_PULSE: comp_block(ph, B_PULSE, w, inc, inv, g, SYNC, wr, wf, y, n, RAW); break; \
    case B_TRI:   comp_block(ph, B_TRI,   w, inc, inv, g, SYNC, wr, wf, y, n, RAW); break; \
    default:      comp_block(ph, B_SINE,  w, inc, inv, g, SYNC, wr, wf, y, n, RAW); break; \
    }
static void comp_run(uint32_t *ph, int base, uint32_t w, uint32_t inc, uint32_t inv, int32_t g,
                     int sync, const uint8_t *wr, const uint32_t *wf, int32_t *y, int n)
{
    if (!sync && base == B_PULSE) { pulse_run(ph, w, inc, inv, mul24(naive(B_PULSE, 0, w), g), mul24(naive(B_PULSE, 0xFFFFFFFFu, w), g), 2 * g, y); return; }
    if (sync) { COMP_SWITCH(1, 0) } else { COMP_SWITCH(0, 0) }
}
static void comp_run_raw(uint32_t *ph, int base, uint32_t w, uint32_t inc, uint32_t inv,
                         int sync, const uint8_t *wr, const uint32_t *wf, int32_t *y, int n)
{
    const int32_t g = ONE;
    if (!sync && base == B_SAW) { saw_raw(ph, inc, inv, y); return; }
    if (!sync && base == B_PULSE) { pulse_run(ph, w, inc, inv, naive(B_PULSE, 0, w), naive(B_PULSE, 0xFFFFFFFFu, w), 2 * ONE, y); return; }
    if (sync) { COMP_SWITCH(1, 1) } else { COMP_SWITCH(0, 1) }
}
#undef COMP_SWITCH

/* Where the master (OSC2) completes a period in this block: for sync of OSC1. */
static void master_wraps(const N434FxOsc *o, const OscBlk *b, uint8_t *wr, uint32_t *wf, int n)
{
    uint32_t p = o->phase[0];
    for (int i = 0; i < n; i++) {
        uint32_t p1 = p + b->inc[0];
        wr[i] = p1 < p;
        wf[i] = wr[i] ? frac_q16(p1, b->inv[0]) : 0;
        p = p1;
    }
}

/* Let one oscillator run for a whole block. out has room for n + 1: out[n] is the correction for the next block. */
static void osc_block(N434FxOsc *o, const OscBlk *b, int sync, const uint8_t *wr, const uint32_t *wf,
                      int32_t *out, int n, uint32_t *rnd)
{
    if (b->group == 6) {                                  /* NOISE */
        for (int i = 0; i < n; i++) {
            int32_t w = rnd_q24(rnd), yv, bp;
            switch (b->var) {
            case 0: yv = w; break;
            case 1: o->pink[0] = mul24(16737790, o->pink[0]) + mul24(w, 1661716);
                    o->pink[1] = mul24(16156459, o->pink[1]) + mul24(w, 4974720);
                    o->pink[2] = mul24(9563013,  o->pink[2]) + mul24(w, 17661229);
                    yv = (o->pink[0] + o->pink[1] + o->pink[2] + mul24(w, 3100430)) >> 2; break;
            case 2: o->pink[0] = mul24(16693330, o->pink[0]) + mul24(w, 838861); yv = o->pink[0] * 3; break;
            case 3: yv = mul24(w - o->pink[0], 10066330); o->pink[0] = w; break;
            default: svf_tick(&o->form[0], &b->noise, w, &bp, NULL); yv = mul24(bp, b->noise_gain);
            }
            out[i] = yv;
        }
        return;
    }

    int32_t *y = out;
    const int32_t y0 = !sync && b->ws.base == B_SAW ? -ONE * b->ws.ndet : 0;   /* (saw_raw) */
    y[0] = 0;
    for (int i = 0; i < BLOCK; i += 4) y[i + 1] = y[i + 2] = y[i + 3] = y[i + 4] = y0;
    for (int c = 0; c < b->ws.ndet; c++)                  /* detuned parts: add up first, then x gn once (one part: x 1 is exact) */
        comp_run_raw(&o->phase[c], b->ws.base, b->ws.width, b->inc[c], b->inv[c], sync, wr, wf, y, n);
    if (b->gn != ONE) { const Mul gn = mul_of(b->gn); for (int i = 0; i <= n; i++) y[i] = mul_by(y[i], gn); }
    y[0] += o->prev;
    if (b->ws.xbase != B_NONE)
        comp_run(&o->xphase, b->ws.xbase, W50, b->xinc, b->xinv, b->ws.xlevel, sync, wr, wf, y, n);
    if (b->sub == 1)
        comp_run(&o->sub_phase, B_PULSE, W50, b->sinc, b->sinv, 9227469, 0, wr, wf, y, n);
    o->prev = y[n];

    /* post-processing: a loop for each */
    if (b->sub == 2)
        for (int i = 0; i < n; i++) {
            o->sub_phase += b->sinc;
            out[i] += mul24(tanh_q24(mul24(sin_q24(o->sub_phase), 26843546)), 12582912);
        }
    if (b->ws.warm_on) {
        int32_t s = o->warm;
        const int32_t G = b->warmG;
        for (int i = 0; i < n; i++) {
            int32_t v = mul24(out[i] - s, G), yv = v + s;
            s = yv + v; out[i] = yv;
        }
        o->warm = s;
    }
    if (b->ws.drive)
        for (int i = 0; i < n; i++) out[i] = mul24(tanh_q24(mul24(out[i], b->ws.drive)), b->ws.drive_norm);
    if (b->group == 5) {
        MulSvf f0, f1;                                    /* (copies: they stay in registers) */
        const int32_t w1 = HI(8053064), w2 = HI(5368709), w0 = HI(1677722);   /* 0.48 0.32 0.1 */
        MSVF_GET(f0, &b->form[0], &o->form[0]); MSVF_GET(f1, &b->form[1], &o->form[1]);
        for (int i = 0; i < n; i++) {
            int32_t bp1, bp2, x = out[i];
            msvf(&f0, x, &bp1); msvf(&f1, x, &bp2);
            out[i] = mulh(bp1, w1) + mulh(bp2, w2) + mulh(x, w0);
        }
        MSVF_PUT(f0, &o->form[0]); MSVF_PUT(f1, &o->form[1]);
    }
}

/* ---------------------------------------------------------------- envelopes */
static void env_start(N434FxSynth *s, N434FxEnv *e, int32_t la, int32_t ld, int32_t lr, int32_t sus)
{
    /* la/ld/lr = log2(time in s), Q16 */
    e->stage = 1;
    e->da = rate_from_log2tau(la - N434_LOG2_ATK_K_Q16 + s->log2_blk);
    e->dd = rate_from_log2tau(ld - N434_LOG2_DEC_K_Q16 + s->log2_blk);
    e->dr = rate_from_log2tau(lr - N434_LOG2_DEC_K_Q16 + s->log2_blk);
    e->sustain = sus;
}

N434_INL int32_t env_tick(N434FxEnv *e)
{
    switch (e->stage) {
    case 1: e->level += mul31(21810381 - e->level, e->da);          /* richting 1,3 */
            if (e->level >= ONE) { e->level = ONE; e->stage = 2; }
            break;
    case 2: { int32_t d = mul31(e->sustain - e->level, e->dd);
              if (d == 0) d = e->sustain > e->level ? 1 : -1;
              e->level += d;
              if (iabs(e->level - e->sustain) < 1678) { e->level = e->sustain; e->stage = 3; } }  /* 1e-4 */
            break;
    case 3: e->level = e->sustain; break;
    case 4: { int32_t d = mul31(e->level, e->dr);
              e->level -= d > 16 ? d : 16;                      /* rounding must not get stuck */
              if (e->level < 1678) { e->level = 0; e->stage = 0; } }
            break;
    }
    return e->level;
}

/* ---------------------------------------------------------------- LFO's */
static const int32_t beat_log2[7] = { 196608, 131072, 65536, 0, -65536, -103872, -131072 };

static uint32_t lfo_inc(const N434FxSynth *s, int k)            /* phase step per block */
{
    const uint16_t *v = s->patch.v;
    int base = k ? LFO2_SW : LFO1_SW;
    int32_t l;
    if (v[base + (LFO1_BPMSYNC - LFO1_SW)])
        l = ilog2_q16(v[P_TEMPO]) - N434_LOG2_10_Q16 - N434_LOG2_60_Q16 - beat_log2[v[base + (LFO1_BEAT - LFO1_SW)] % 7];
    else
        l = n434_lfolog2_tab[v[base + (LFO1_RATE - LFO1_SW)] & 127];
    return exp2_u32(l + (32 << 16) - s->log2_blk);
}

static int32_t lfo_shape(const N434FxLfo *l, int wave)
{
    uint32_t p = l->phase;
    int32_t x = (int32_t)(p >> 7);                       /* 0..2^25 = 0..1 */
    int32_t tri = x < (1 << 23) ? 2 * x : x < 3 * (1 << 23) ? (1 << 25) - 2 * x : 2 * x - (1 << 26);
    switch (wave) {
    case 0: return tri;
    case 1: return sin_q24(p);
    case 2: return x - ONE;
    case 3: return p < 0x80000000u ? ONE : -ONE;
    case 4: return clampi(2 * tri, -ONE, ONE);
    case 5: return l->hold;
    case 6: return l->value;
    }
    return 0;
}

/* ---------------------------------------------------------------- synth */
static int is_mono(const N434Patch *p) { return p->v[P_SOLO] == 0 || p->v[P_OSC_MODE] == 2 || p->v[P_UNISON]; }

/* UNISON: four layers per note, slightly detuned and spread over the stereo image */
static const int32_t UNI_DET[4] = { -34, 34, -13, 13 };              /* p8: ±13 and ±5 cents */
static const int32_t UNI_PAN[4] = { -10066330, 10066330, -4194304, 4194304 };   /* ±0.6 and ±0.25 */
static int vlim(const N434FxSynth *s);
#define OWN(s, i) ((s)->voice[i].part == (s)->part)                  /* does this voice belong to this track? */
static int mono_layers(const N434FxSynth *s)
{
    if (!s->patch.v[P_UNISON]) return 1;
    return vlim(s) < 4 ? vlim(s) : 4;
}

static void vrelease(N434FxVoice *vc);
/* CPU time in "points"; one point is 28 instructions per sample on the computer, about 0.9% of the FM-1.
 * Calibrated with measurements on the FM-1 (package 3c): RAVE PAD at rest 31%, 4 voices 64%, 7 voices 88%, so 8% per voice (9
 * points). What always runs (mix, output) is about 10%. The limit goes with about 93%, with a rhythm added (DRUM_COST, the busiest hits). If it is
 * too much in reality after all, n434fx_overload() steps in: that looks at the measured time. */
#define N434FX_BUDGET 96
static int wave_cost(const N434Patch *p, int i)
{
    const uint16_t *v = p->v;
    int b = i ? OSC2_OCTAVE : OSC1_OCTAVE, g = v[b + (OSC1_WAVE - OSC1_OCTAVE)], var, c;
    const FxWave *w = NULL;
    switch (g) {
    case 0: var = v[b + (OSC1_SAW - OSC1_OCTAVE)]; w = &saw_var[var < 12 ? var : 0]; break;
    case 1: var = v[b + (OSC1_SQR - OSC1_OCTAVE)]; w = &sqr_var[var < 10 ? var : 0]; break;
    case 4: var = v[b + (OSC1_TRI - OSC1_OCTAVE)]; w = &tri_var[var < 5 ? var : 0]; break;
    default: break;
    }
    c = w ? w->ndet + (w->xbase != B_NONE) : g == 5 ? 6 : g == 3 ? 3 : 2;     /* spectrum ~6, PWM ~3, noise ~2 (measured) */
    return c + v[b + (OSC1_SUB - OSC1_OCTAVE)];                               /* sub: -OCT 1, SUBSONIC 2 */
}
static int voice_cost(const N434Patch *p)                   /* what one voice of this sound costs: fixed part + waves */
{
    int sw = p->v[P_OSC_SW], w = 0;
    if (sw != 1) w += wave_cost(p, 0);
    if (sw != 0) w += wave_cost(p, 1);
    return w > 6 ? 4 + w : 7 + w / 2;                         /* (stacked waves weigh more than the fixed part on the FM-1) */
}
int n434fx_rev_cost(const N434Patch *p)                      /* reverb 9, delay 4, long delay 11, chorus and mod delay 8 */
{
    int t = p->v[P_REV_TYPE];
    return t <= 2 ? 9 : t == 5 || t == 6 ? 11 : t >= 8 ? 8 : 4;
}
int n434fx_fx_cost(const N434Patch *p)                       /* INS-FX and reverb/delay (counted per kind) */
{
    static const uint8_t INS[35] = { 6, 5, 7, 4, 6, 6, 6, 2, 2, 4, 8, 10, 7, 8, 6, 6, 6, 4, 3, 3, 3, 3, 4, 4, 4, 4, 10, 6, 7, 7, 4, 4, 4, 13, 16 };
    int c = 0, t = p->v[P_INS_TYPE];
    if (p->v[P_INSFX_SW]) c += t < 35 ? INS[t] : 14;
    if (p->v[P_REV_SW]) c += n434fx_rev_cost(p);
    return c;
}
static int budget_now(const N434FxPool *vp) { return N434FX_BUDGET - vp->fx_cost - vp->extra - vp->trim; }   /* what is left for voices */
static int vlim(const N434FxSynth *s)                        /* how many voices this track may have now, 2..8 */
{
    int n = clampi(budget_now(s->pool) / s->pool->cost[s->part], 2, N434FX_MAX_VOICES);
    return n < s->pool->nvoices ? n : s->pool->nvoices;
}
int n434fx_voice_limit(const N434FxSynth *s)                 /* the same, without the temporary lowering: a steady number for the screen */
{
    int n = clampi((budget_now(s->pool) + s->pool->trim) / s->pool->cost[s->part], 2, N434FX_MAX_VOICES);
    return n < s->pool->nvoices ? n : s->pool->nvoices;
}

void n434fx_set_patch(N434FxSynth *s, const N434Patch *p)
{
    int was = is_mono(&s->patch), now = is_mono(p), uni = s->patch.v[P_UNISON] != p->v[P_UNISON];
    s->patch = *p; s->der_valid = 0;
    s->pool->cost[s->part] = (uint8_t)voice_cost(p);
    if (was != now || uni)                                /* SOLO/UNISON switched: let sounding voices go properly */
        for (int i = 0; i < N434FX_MAX_VOICES; i++) if (s->voice[i].active && OWN(s, i)) vrelease(&s->voice[i]);
    if (was != now || uni) s->nl = mono_layers(s);
}

void n434fx_pool_init(N434FxPool *vp)
{
    memset(vp, 0, sizeof *vp);
    vp->nvoices = N434FX_MAX_VOICES;
    vp->min[0] = 1; vp->min[1] = 4; vp->min[2] = 1;              /* BASS, CHORDS, LEAD */
    for (int i = 0; i < N434FX_MAX_VOICES; i++) vp->voice[i].rnd = 0x9E3779B9u * (uint32_t)(i + 1);
}

void n434fx_init(N434FxSynth *s, N434FxPool *vp, int part, int32_t samplerate)
{
    memset(s, 0, sizeof *s);
    s->pool = vp; s->voice = vp->voice; s->part = part;
    for (int k = 0; k < 4; k++) s->mv[k] = k;
    s->nl = 1;
    s->sr = samplerate;
    s->log2sr = ilog2_q16((uint32_t)samplerate);
    s->log2_blk = s->log2sr - (4 << 16);                 /* blocks per second */
    s->log2_inc0 = N434_LOG2_C0_HZ_Q16 + (32 << 16) - s->log2sr;
    s->blk_per_s = samplerate / BLOCK;
    s->minl = ilog2_q16(15) - s->log2sr;
    s->drift_rate = (int32_t)((24u << 24) / (uint32_t)samplerate);   /* 1,5 × 16 / sr */
    s->bufpos = N434FX_BLOCK;
    s->rnd = 0x12345678u;
    n434_patch_init(&s->patch);
    vp->cost[part] = (uint8_t)voice_cost(&s->patch);
}



/* all that depends on the sound only (the same formulas as before in voice_render) */
static void compute_der(N434FxSynth *s)
{
    const uint16_t *v = s->patch.v;
    N434FxDer *d = &s->der;
    #define LD(k, f) bip_q15(v[(k ? LFO2_SW : LFO1_SW) + (f - LFO1_SW)])
    for (int i = 0; i < 2; i++) {
        int b = i ? OSC2_OCTAVE : OSC1_OCTAVE;
        #define OV(f) v[b + (f - OSC1_OCTAVE)]
        d->p8_base[i] = (OV(OSC1_OCTAVE) - 64) * (12 << 8) + (OV(OSC1_COARSE) - 64) * 256 + ((OV(OSC1_FINE) - 64) * 256) / 100;
        d->penv_dep[i] = (sq_q15(bip_q15(OV(OSC1_PENVDEP))) * (48 << 8)) >> 15;
        d->lfo_dep[i][0] = (sq_q15(i ? LD(0, LFO1_D_OSC2) : LD(0, LFO1_D_OSC1)) * (12 << 8)) >> 15;
        d->lfo_dep[i][1] = (sq_q15(i ? LD(1, LFO1_D_OSC2) : LD(1, LFO1_D_OSC1)) * (12 << 8)) >> 15;
        #undef OV
    }
    d->sq_lfopit = sq_q15(bip_q15(v[P_MOD_LFOPIT]));
    s->cut_tgt = (v[P_CUTOFF] * 655360) / 127;
    d->cut_vel = bip_q15(v[P_CUT_VEL]);
    d->lfo_filt[0] = sq_q15(LD(0, LFO1_D_FILT)) * 8;
    d->lfo_filt[1] = sq_q15(LD(1, LFO1_D_FILT)) * 8;
    d->mod_cut8 = sq_q15(bip_q15(v[P_MOD_CUT])) * 8;
    d->mod_lfocut8 = sq_q15(bip_q15(v[P_MOD_LFOCUT])) * 8;
    d->fenv_dep = bip_q15(v[P_FENV_DEPTH]) * 14;
    d->k1 = n434_k_tab[v[P_RESO] & 127];
    d->boost = v[P_RESO] * 792624;                        /* res × 6 */
    s->lvl_tgt = v[P_LEVEL] * 132104;
    if (!s->sm_ok) { d->cut_base = s->cut_tgt; d->lvl = s->lvl_tgt; s->sm_ok = 1; }   /* (the first time: at once) */
    d->amp_vel = bip_q15(v[P_AMP_VEL]);
    d->lfo_amp[0] = LD(0, LFO1_D_AMP) * 512;
    d->lfo_amp[1] = LD(1, LFO1_D_AMP) * 512;
    d->mod_lfoamp = bip_q15(v[P_MOD_LFOAMP]);
    d->pan0 = bip_q15(v[P_PAN]) * 512;
    d->lfo_pan[0] = LD(0, LFO1_D_PAN) * 512;
    d->lfo_pan[1] = LD(1, LFO1_D_PAN) * 512;
    {
        int osw = v[P_OSC_SW];
        int32_t bb = bip_q15(v[P_OSC_BAL]) * 512;
        uint32_t bidx = (uint32_t)(bb + ONE) >> 7;
        d->g2 = sin_q24(bidx << 12); d->g1 = sin_q24((bidx << 12) + 0x40000000u);
        if (osw == 0) { d->g1 = ONE; d->g2 = 0; } else if (osw == 1) { d->g1 = 0; d->g2 = ONE; }
    }
    #undef LD
    for (int i = 0; i < 2; i++) {                         /* which waveform: group, variation, sub */
        static const uint8_t VAR[7] = { OSC1_SAW, OSC1_SQR, OSC1_PLS, 0, OSC1_TRI, OSC1_SPECT, OSC1_NOISE };
        int b = (i ? OSC2_OCTAVE : OSC1_OCTAVE) - OSC1_OCTAVE, mode = v[P_OSC_MODE];
        d->group[i] = (uint8_t)v[b + OSC1_WAVE];
        d->var[i] = d->group[i] == 3 || d->group[i] > 6 || (mode == 2 && i == 0) ? 0 : (uint8_t)v[b + VAR[d->group[i]]];
        d->sub[i] = mode ? 0 : (uint8_t)v[b + OSC1_SUB];
    }
    for (int k = 0; k < 2; k++) s->lfo_blk[k] = lfo_inc(s, k);
    s->lfo_tempo = v[P_TEMPO];
    s->der_valid = 1;
}

static int32_t ms_to_blocks(const N434FxSynth *s, int32_t ms) { return (ms * s->blk_per_s) / 1000; }

static void voice_trigger(N434FxSynth *s, N434FxVoice *vc, int note, int32_t vel, int retrig_env, int32_t from_pitch)
{
    const uint16_t *v = s->patch.v;
    int was_active = vc->active;
    vc->active = 1; vc->released = 0; vc->note = note; vc->vel = vel; vc->age = s->pool->clock;

    int psw = v[P_PORTA_SW];
    int glide = psw == 2 || (psw == 1 && from_pitch >= 0 && was_active);
    int32_t tb = ms_to_blocks(s, n434_porta_ms_tab[v[P_PORTA_TIME] & 127]);
    vc->pitch_target = (note << 8) + (s->tune ? s->tune[note & 127] : 0);
    if (glide && from_pitch >= 0 && tb > 0) {
        vc->pitch = from_pitch;
        int32_t dist = iabs(vc->pitch_target - vc->pitch);
        vc->porta_step = v[P_PORTA_TYPE] ? dist / tb : (12 << 8) / tb;
        if (vc->porta_step < 1) vc->porta_step = 1;
    } else {
        vc->pitch = vc->pitch_target; vc->porta_step = 0;
    }
    if (!retrig_env && was_active) return;

    /* times in log2 seconds, with key follow and velocity */
    int32_t tkf = -((note - 60) * (v[P_AENV_KF] - 64) * 65536) / 120;
    int32_t av = sq_q15(bip_q15(v[P_AENV_AVEL])), fv = sq_q15(bip_q15(v[P_FENV_AVEL]));
    int32_t vd = (vel - 16384) * 4;                       /* (vel-0,5)×4, Q15 */
    int32_t avel = -(int32_t)(((int64_t)av * vd) >> 14), fvel = -(int32_t)(((int64_t)fv * vd) >> 14);
    if (!was_active) { vc->aenv.level = 0; vc->fenv.level = 0; vc->amp_prev = 0; }
    env_start(s, &vc->aenv, n434_envlog2_tab[v[P_AENV_A]] + tkf + avel, n434_envlog2_tab[v[P_AENV_D]] + tkf,
              n434_envlog2_tab[v[P_AENV_R]] + tkf, v[P_AENV_S] * 132104);
    env_start(s, &vc->fenv, n434_envlog2_tab[v[P_FENV_A]] + fvel, n434_envlog2_tab[v[P_FENV_D]],
              n434_envlog2_tab[v[P_FENV_R]], v[P_FENV_S] * 132104);

    /* pitch envelope: linear up, exponential back */
    uint32_t ab = exp2_u32(n434_envlog2_tab[v[P_PENV_A]] + s->log2_blk);
    vc->penv_inc = ab > 0 ? (int32_t)((uint32_t)ONE / ab) : ONE;
    if (vc->penv_inc < 1) vc->penv_inc = 1;
    vc->penv_rate = rate_from_log2tau(n434_envlog2_tab[v[P_PENV_D]] - N434_LOG2_DEC_K_Q16 + s->log2_blk);
    vc->penv_stage = 1; vc->penv = 0;

    for (int k = 0; k < 2; k++) {
        int base = k ? LFO2_SW : LFO1_SW;
        N434FxLfo *l = &vc->lfo[k];
        if (!l->rnd) l->rnd = xrnd(&vc->rnd) | 1u;
        if (v[base + (LFO1_KEYSYNC - LFO1_SW)]) { l->phase = 0; l->value = 0; l->target = rnd_q24(&l->rnd); }
        int32_t fb = ms_to_blocks(s, n434_fade_ms_tab[v[base + (LFO1_FADE - LFO1_SW)] & 127]);
        l->fade = fb > 0 ? 0 : ONE;
        l->fade_inc = fb > 0 ? ONE / fb : 0;
        if (fb > 0 && l->fade_inc < 1) l->fade_inc = 1;
    }

    for (int i = 0; i < 2; i++) {
        vc->osc[i].drift_off = (int32_t)(((int64_t)rnd_q24(&vc->rnd) * (v[P_ANALOGFEEL] * 413)) >> 24);
        if (!was_active) {
            memset(vc->osc[i].phase, 0, sizeof vc->osc[i].phase);
            for (int k = 1; k < 7; k++) vc->osc[i].phase[k] = xrnd(&vc->rnd);
        }
    }
}

static N434FxVoice *find_voice(N434FxSynth *s, int note)          /* only this track sounds */
{
    int n = vlim(s);
    for (int i = 0; i < s->pool->nvoices; i++)
        if (s->voice[i].active && s->voice[i].note == note) return &s->voice[i];
    for (int i = 0; i < n; i++)
        if (!s->voice[i].active) return &s->voice[i];
    N434FxVoice *best = NULL;
    for (int pass = 0; pass < 2 && !best; pass++)
        for (int i = 0; i < n; i++) {
            N434FxVoice *v = &s->voice[i];
            if (pass == 0 && !v->released) continue;
            if (!best || v->age < best->age) best = v;
        }
    return best;
}

/* ---- dividing the voices over the tracks */
static int others_sound(const N434FxSynth *s)
{
    for (int i = 0; i < N434FX_MAX_VOICES; i++) if (s->voice[i].active && !OWN(s, i)) return 1;
    return 0;
}
/* the oldest voice of track q (-1: of all tracks); rel: released ones only; not the voices of this strike */
static N434FxVoice *oldest(const N434FxPool *vp, int q, int rel)
{
    const N434FxVoice *b = NULL;
    for (int i = 0; i < vp->nvoices; i++) {
        const N434FxVoice *v = &vp->voice[i];
        if (!v->active || (q >= 0 && v->part != q) || (rel && !v->released) || v->age == vp->clock) continue;
        if (!b || v->age < b->age) b = v;
    }
    return (N434FxVoice *)b;
}
static int part_count(const N434FxPool *vp, int q)
{
    int c = 0;
    for (int i = 0; i < N434FX_MAX_VOICES; i++) c += vp->voice[i].active && !vp->voice[i].dying && vp->voice[i].part == q;
    return c;
}
static int pool_cost(const N434FxPool *vp)
{
    int c = 0;
    for (int i = 0; i < N434FX_MAX_VOICES; i++) if (vp->voice[i].active && !vp->voice[i].dying) c += vp->cost[vp->voice[i].part];
    return c;
}
/* off in ~10 ms, without a click */
static void voice_fade(N434FxVoice *w) { w->released = 1; w->dying = 1; w->aenv.stage = 4; w->aenv.dr = 0x20000000; w->fenv.stage = 4; }
/* One voice less: released voices first, then chord voices (track 1), then what is above the minimum. 0 = nothing can go */
static int drop_one(N434FxPool *vp)
{
    N434FxVoice *k = NULL;
    for (int i = 0; i < N434FX_MAX_VOICES; i++) {
        N434FxVoice *w = &vp->voice[i];
        if (w->active && w->released && !w->dying && (!k || w->age < k->age)) k = w;
    }
    for (int step = 0; step < 1 + N434FX_PARTS && !k; step++) {
        int q = step ? step - 1 : 1;
        if (part_count(vp, q) <= (step ? vp->min[q] : 1)) continue;
        for (int i = 0; i < N434FX_MAX_VOICES; i++) {
            N434FxVoice *w = &vp->voice[i];
            if (w->active && !w->dying && w->part == q && w->age != vp->clock && (!k || w->age < k->age)) k = w;
        }
    }
    if (!k) return 0;
    voice_fade(k);
    return 1;
}
/* VOICES: voices above the new limit die out; they are still computed until they are silent */
void n434fx_set_voices(N434FxPool *vp, int n)
{
    vp->nvoices = clampi(n, 1, N434FX_MAX_VOICES);
    for (int i = vp->nvoices; i < N434FX_MAX_VOICES; i++) if (vp->voice[i].active && !vp->voice[i].dying) voice_fade(&vp->voice[i]);
}
/* Safety net, after each audio block: pct = the measured CPU time in percent. A single peak (a strike, another sound) is no
 * problem: each block has its own buffer. Only two blocks in a row above 96% cost a voice; the limit is lower then
 * for a while (trim), so that the next strike isn't too heavy again at once, and comes back slowly. */
void n434fx_overload(N434FxPool *vp, int pct)
{
    if (vp->wait) vp->wait--;
    vp->hot = pct > 96 ? vp->hot + 1 : 0;
    if (vp->hot >= 2 && !vp->wait) {
        vp->clock++;                                               /* (the voices of the last strike may go too) */
        drop_one(vp);
        vp->trim = clampi(vp->trim + 5, 0, 40);
        vp->wait = 6; vp->hot = 0; vp->calm = 0;                   /* (the voice is gone after ~10 ms: measure again first) */
    } else if (vp->trim && pct < 85 && ++vp->calm >= 170) { vp->trim--; vp->calm = 0; }   /* ~1 s per point */
}
/* A voice for this track while other tracks sound too. must = 0 (extra unison layer): NULL when none is left. */
static N434FxVoice *share_voice(N434FxSynth *s, int must)
{
    N434FxPool *vp = s->pool;
    N434FxVoice *v = NULL;
    int own = part_count(vp, s->part), budget = budget_now(vp) - vp->cost[s->part];
    if (own >= vlim(s) && must && ((v = oldest(vp, s->part, 1)) || (v = oldest(vp, s->part, 0)))) return v;
    if (!must && (own >= vlim(s) || pool_cost(vp) > budget)) return NULL;
    while (pool_cost(vp) > budget && drop_one(vp)) {}              /* too heavy together */
    for (int i = 0; i < vp->nvoices; i++) if (!vp->voice[i].active) return &vp->voice[i];
    if ((v = oldest(vp, -1, 1))) return v;                         /* full: the oldest released voice, of any track */
    if (own < vp->min[s->part] || must) {                          /* then a track that has more than its minimum */
        int bq = -1, bs = 0;
        for (int q = 0; q < N434FX_PARTS; q++) {
            int extra = part_count(vp, q) - vp->min[q];
            if (q != s->part && extra > bs) { bs = extra; bq = q; }
        }
        if (bq >= 0 && (v = oldest(vp, bq, 0))) return v;
    }
    if (!must) return NULL;
    if ((v = oldest(vp, s->part, 0))) return v;
    return oldest(vp, -1, 0);
}
static N434FxVoice *mono_voice(N434FxSynth *s, int k)               /* SOLO/UNISON: the voice of layer k */
{
    int i = s->mv[k];
    N434FxVoice *v;
    if (OWN(s, i) && s->voice[i].active && i < s->pool->nvoices) return &s->voice[i];
    v = others_sound(s) ? share_voice(s, k == 0) : &s->voice[k];
    if (v) s->mv[k] = (int)(v - s->voice);
    return v;
}
static void fade_rest(N434FxPool *vp, const N434FxVoice *vc)       /* a sounding voice is stolen: no hard jump */
{
    vp->resL[vc->part] += vc->lastL; vp->resR[vc->part] += vc->lastR;
}
static void take_voice(N434FxSynth *s, N434FxVoice *vc)             /* this voice belongs to this track now */
{
    if (vc->part != s->part && vc->active) fade_rest(s->pool, vc);
    if (vc->part != s->part) { vc->part = (uint8_t)s->part; vc->active = 0; vc->ocache[0].valid = vc->ocache[1].valid = vc->fcache.valid = 0; }
    vc->dying = 0;
}

static int32_t last_pitch(const N434FxSynth *s)
{
    const N434FxVoice *best = NULL;
    for (int i = 0; i < s->pool->nvoices; i++)
        if (s->voice[i].active && OWN(s, i) && (!best || s->voice[i].age > best->age)) best = &s->voice[i];
    return best ? best->pitch : -1;
}

void n434fx_note_on(N434FxSynth *s, int note, int velocity)
{
    if (velocity <= 0) { n434fx_note_off(s, note); return; }
    note = clampi(note, 0, 127);
    int32_t vel = clampi(velocity, 1, 127) * 258;
    s->pool->clock++;
    for (int i = 0; i < s->nheld; i++)                    /* the same note again (panel and MIDI): remember it once, otherwise it hangs */
        if (s->held[i] == note) { for (int j = i; j < s->nheld - 1; j++) s->held[j] = s->held[j + 1]; s->nheld--; break; }
    if (s->nheld < 16) s->held[s->nheld++] = note;
    if (is_mono(&s->patch)) {
        int legato = s->patch.v[P_LEGATO], nl = mono_layers(s);
        const N434FxVoice *v0 = OWN(s, s->mv[0]) ? &s->voice[s->mv[0]] : NULL;
        int held_before = s->nheld > 1 && v0 && v0->active && !v0->released;
        int retrig = !(held_before && legato == 1);
        s->nl = 0;
        for (int k = 0; k < nl; k++) {
            N434FxVoice *vc = mono_voice(s, k);
            if (!vc) break;                               /* (no voice left for another layer) */
            take_voice(s, vc);
            s->nl = k + 1;
            vc->uni_det = nl > 1 ? UNI_DET[k] : 0; vc->uni_pan = nl > 1 ? UNI_PAN[k] : 0;
            voice_trigger(s, vc, note, vel, retrig, vc->active ? vc->pitch : -1);
            if (!retrig) vc->age = s->pool->clock;
        }
        for (int i = 0; i < N434FX_MAX_VOICES; i++) {     /* fewer layers than for the note before: the rest lets go, nobody else would tell them */
            int k = 0;
            while (k < s->nl && s->mv[k] != i) k++;
            if (k == s->nl && s->voice[i].active && OWN(s, i) && !s->voice[i].released) vrelease(&s->voice[i]);
        }
        return;
    }
    int32_t from = last_pitch(s);
    N434FxVoice *vc = NULL;
    if (others_sound(s)) {
        for (int i = 0; i < s->pool->nvoices && !vc; i++)      /* the same note of this track again */
            if (s->voice[i].active && OWN(s, i) && s->voice[i].note == note) vc = &s->voice[i];
        if (!vc) vc = share_voice(s, 1);
        if (vc->active && OWN(s, (int)(vc - s->voice)) && vc->note != note) fade_rest(s->pool, vc);
    } else vc = find_voice(s, note);
    take_voice(s, vc);
    if (vc->active && vc->note != note) vc->active = 0;
    vc->uni_det = 0; vc->uni_pan = 0;
    voice_trigger(s, vc, note, vel, 1, from);
}

static void vrelease(N434FxVoice *vc) { if (vc->dying) return; vc->released = 1; vc->aenv.stage = 4; vc->fenv.stage = 4; }

void n434fx_note_off(N434FxSynth *s, int note)
{
    for (int i = 0; i < s->nheld; i++)
        if (s->held[i] == note) { for (int j = i; j < s->nheld - 1; j++) s->held[j] = s->held[j + 1]; s->nheld--; break; }
    if (is_mono(&s->patch)) {
        int m = 0;                                        /* the first layer that still plays it: another track can have taken one (also the first) */
        while (m < s->nl && !(OWN(s, s->mv[m]) && s->voice[s->mv[m]].active && s->voice[s->mv[m]].note == note)) m++;
        if (m >= s->nl) return;
        for (int k = 0; k < s->nl; k++) {
            N434FxVoice *vc = &s->voice[s->mv[k]];
            if (!OWN(s, s->mv[k]) || !vc->active || vc->dying) continue;   /* (another track has that layer by now, or it was one voice too many) */
            if (s->nheld > 0) voice_trigger(s, vc, s->held[s->nheld - 1], vc->vel, s->patch.v[P_LEGATO] != 1, vc->pitch);
            else vrelease(vc);
        }
        return;
    }
    for (int i = 0; i < N434FX_MAX_VOICES; i++)
        if (s->voice[i].active && OWN(s, i) && !s->voice[i].released && s->voice[i].note == note) vrelease(&s->voice[i]);
}

void n434fx_all_off(N434FxSynth *s)
{
    s->nheld = 0;
    for (int i = 0; i < N434FX_MAX_VOICES; i++) if (s->voice[i].active && OWN(s, i) && !s->voice[i].dying) vrelease(&s->voice[i]);
}

int n434fx_active_voices(const N434FxSynth *s)
{
    int n = 0;
    for (int i = 0; i < N434FX_MAX_VOICES; i++) n += s->voice[i].active && OWN(s, i);
    return n;
}
int n434fx_pool_voices(const N434FxPool *vp)
{
    int n = 0;
    for (int i = 0; i < N434FX_MAX_VOICES; i++) n += vp->voice[i].active;
    return n;
}

/* oct in Q16 -> phase step; p8 = 1/256 semitone */
N434_INL int32_t p8_to_oct_q16(int32_t p8) { return (int32_t)(((int64_t)p8 * 1398101) >> 16); }

/* o1 x g1 + o2 x g2 (o2 = NULL: one oscillator, that is o1 x 1), x 0.6, without DC; drive: soft distortion before the filter */
N434_INL void mix_loop(N434FxVoice *vc, const int32_t *o1, const int32_t *o2, int32_t g1, int32_t g2, const int two, const int drive, int32_t *xb, int n)
{
    int32_t dx = vc->dc_x, dy = vc->dc_y;
    const Mul m1 = mul_of(g1), m2 = mul_of(g2);
    const int32_t c06 = HI(10066330), cdc = HI(16760439), c09 = HI(15099494), c11 = HI(18641351 - ONE);
    for (int i = 0; i < n; i++) {
        int32_t x = mul_hi(two ? mul_by(o1[i], m1) + mul_by(o2[i], m2) : o1[i], c06);      /* x 0.6 */
        dy = x - dx + mul_hi(dy, cdc); dx = x;
        if (drive) { xb[i] = mul_hi(tanh_q24(mul_hi(dy, c09)), c11); } else xb[i] = dy;
    }
    vc->dc_x = dx; vc->dc_y = dy;
}
static void mix_block(N434FxVoice *vc, const int32_t *o1, const int32_t *o2, int32_t g1, int32_t g2, int drive, int32_t *xb, int n)
{
    if (o2) { if (drive) mix_loop(vc, o1, o2, g1, g2, 1, 1, xb, n); else mix_loop(vc, o1, o2, g1, g2, 1, 0, xb, n); }
    else    { if (drive) mix_loop(vc, o1, o2, g1, g2, 0, 1, xb, n); else mix_loop(vc, o1, o2, g1, g2, 0, 0, xb, n); }
}

static void voice_render(N434FxSynth *s, N434FxVoice *vc, int32_t *L, int32_t *R, int n)
{
    const uint16_t *v = s->patch.v;
    N434_PROF_BEGIN();

    /* --- LFO's --- */
    int32_t lfo[2];
    for (int k = 0; k < 2; k++) {
        int base = k ? LFO2_SW : LFO1_SW;
        N434FxLfo *l = &vc->lfo[k];
        if (!v[base]) { lfo[k] = 0; continue; }
        uint32_t inc = s->lfo_blk[k];
        uint32_t np = v[base + (LFO1_KEYSYNC - LFO1_SW)] ? l->phase + inc : s->lfo_global[k];
        if (np < l->phase) { l->hold = rnd_q24(&l->rnd); l->target = rnd_q24(&l->rnd); }
        l->phase = np;
        int32_t sm = inc >> 6 > (uint32_t)ONE ? ONE : (int32_t)(inc >> 6);
        l->value += mul24(l->target - l->value, sm);
        lfo[k] = mul24(lfo_shape(l, v[base + (LFO1_WAVE - LFO1_SW)]), l->fade);
        if (l->fade < ONE) { l->fade += l->fade_inc; if (l->fade > ONE) l->fade = ONE; }
    }
    #define LD(k, f) bip_q15(v[(k ? LFO2_SW : LFO1_SW) + (f - LFO1_SW)])

    /* --- pitch envelope --- */
    if (vc->penv_stage == 1) { vc->penv += vc->penv_inc; if (vc->penv >= ONE) { vc->penv = ONE; vc->penv_stage = 2; } }
    else if (vc->penv_stage == 2) {
        int32_t d = mul31(vc->penv, vc->penv_rate);
        vc->penv -= d > 16 ? d : 16;
        if (vc->penv < 1678) { vc->penv = 0; vc->penv_stage = 0; }
    }

    /* --- portamento --- */
    if (vc->porta_step) {
        int32_t d = vc->pitch_target - vc->pitch;
        if (iabs(d) <= vc->porta_step) { vc->pitch = vc->pitch_target; vc->porta_step = 0; }
        else vc->pitch += d > 0 ? vc->porta_step : -vc->porta_step;
    }

    int32_t mw = s->modwheel;
    const N434FxDer *d = &s->der;
    /* depths in p8: 12 semitones × sq(depth) */
    const int mod = (lfo[0] | lfo[1]) != 0;               /* (no LFO: nothing to multiply with it) */
    int32_t lfo1_extra = !mod || !mw ? 0 : mul24(lfo[0], (int32_t)(((int64_t)mw * d->sq_lfopit * (12 << 8)) >> 30));
    int mode = v[P_OSC_MODE];
    int osw = v[P_OSC_SW];
    int need1 = osw != 1 || mode != 0, need2 = osw != 0 || mode != 0;   /* an oscillator that is off doesn't have to run */
    const OscBlk *obp[2] = { NULL, NULL };
    int32_t bendp8 = (s->bend * v[P_BEND_RANGE]) >> 7;
    for (int i = 0; i < 2; i++) {
        int b = i ? OSC2_OCTAVE : OSC1_OCTAVE;
        #define OV(f) v[b + (f - OSC1_OCTAVE)]
        N434FxOsc *o = &vc->osc[i];
        if (v[P_ANALOGFEEL]) {
            o->drift += mul24(o->drift_target - o->drift, s->drift_rate);
            if ((xrnd(&vc->rnd) & 255) < 6)
                o->drift_target = (int32_t)(((int64_t)rnd_q24(&vc->rnd) * (v[P_ANALOGFEEL] * 1239)) >> 24);
        } else o->drift = 0;
        if (!(i ? need2 : need1)) continue;
        int32_t p8 = vc->pitch + d->p8_base[i] + bendp8
                   + mul24(vc->penv, d->penv_dep[i])
                   + (mod ? mul24(lfo[0], d->lfo_dep[i][0]) + mul24(lfo[1], d->lfo_dep[i][1]) : 0)
                   + lfo1_extra + ((o->drift + o->drift_off) >> 12) + vc->uni_det;
        int32_t log_inc = p8_to_oct_q16(p8) + s->log2_inc0;

        int group = d->group[i], key = group | d->var[i] << 8 | d->sub[i] << 16;
        uint32_t w = 0;
        if (group == 3) {                                 /* PWM via LFO2 */
            int32_t pwm = (int32_t)OV(OSC1_PWMDEP) * 59447;   /* /127 × 0,45, Q24 */
            int32_t m = (v[LFO2_SW] && mode == 0) ? mul24(pwm, lfo_shape(&vc->lfo[1], v[LFO2_WAVE])) : 0;
            w = (uint32_t)((int64_t)0x80000000u + ((int64_t)m * 256));
        }
        N434FxOscCache *oc = &vc->ocache[i];
        if (group == 3 && oc->valid && (oc->key & 255) == 3 && (vc->osc[i].phase[0] < w) != (vc->osc[i].phase[0] < oc->width))
            w = oc->width;                                /* the new width jumps over the phase: that gave a small click (an edge without polyBLEP); wait one block */
        if (!(oc->valid && oc->log_inc == log_inc && oc->key == key && oc->width == w)) {           /* other input: compute again */
            OscBlk *ob_ = &oc->ob;
            ob_->group = group; ob_->var = d->var[i]; ob_->sub = d->sub[i];
            if (group == 3) ob_->ws = (FxWave){ B_PULSE, 1, B_NONE, 0, w, 0, 0, 0, 0, 0, 0 };
            osc_setup(s, ob_, log_inc);
            oc->valid = 1; oc->log_inc = log_inc; oc->key = key; oc->width = w;
        }
        obp[i] = &oc->ob;
        #undef OV
    }

    /* --- filter --- */
    int ftype = v[P_FLT_TYPE];
    if (mode == 2 && !s->sync_filter) ftype = 0;
    int32_t kfk = vc->note | (int32_t)v[P_CUT_KF] << 8;
    if (vc->kf_key != kfk + 1) { vc->kf_key = kfk + 1; vc->kf_val = ((vc->note - 60) * (v[P_CUT_KF] - 64) * 65536) / 120; }
    int32_t oct = d->cut_base
                + vc->kf_val
                + (int32_t)(((int64_t)((vc->vel - 16384) * 2) * d->cut_vel) >> 13);
    if (mod) oct += mul24(lfo[0], d->lfo_filt[0]) + mul24(lfo[1], d->lfo_filt[1]);
    if (mw) oct += (int32_t)(((int64_t)mw * d->mod_cut8) >> 15) + (mod ? mul24(lfo[0], (int32_t)(((int64_t)mw * d->mod_lfocut8) >> 15)) : 0);
    int32_t fe = env_tick(&vc->fenv);
    oct += mul24(fe, d->fenv_dep) + s->cutoff_mod;
    int32_t lfc = N434_LOG2_20HZ_Q16 + oct - s->log2sr;
    if (lfc < s->minl) lfc = s->minl;
    int slope24 = v[P_FLT_SLOPE];
    int32_t k1 = d->k1;
    const N434FxSvfCoef *c1 = NULL, *c2 = NULL;
    int32_t boost = d->boost;
    if (ftype) {
        N434FxFltCache *fc = &vc->fcache;
        if (!(fc->valid && fc->ftype == ftype && fc->slope24 == slope24 && fc->lfc == lfc && fc->k1 == k1)) {
            if (ftype == 4) { svf_coef(&fc->c1, lfc, 11744051); fc->c2 = fc->c1; }
            else { svf_coef(&fc->c1, lfc, slope24 ? 23722960 : k1); if (slope24) svf_coef(&fc->c2, lfc, k1); }
            fc->valid = 1; fc->ftype = ftype; fc->slope24 = slope24; fc->lfc = lfc; fc->k1 = k1;
        }
        c1 = &fc->c1; c2 = &fc->c2;
    }

    /* --- amplifier --- */
    int32_t velg = ONE + (int32_t)(((int64_t)d->amp_vel * (vc->vel - 32768)) >> 6);
    if (velg < 0) velg = 0;
    int32_t ampmod = ONE, pan = d->pan0 + vc->uni_pan;
    if (mod) {
        ampmod += (mul24(lfo[0], d->lfo_amp[0]) >> 1) + (mul24(lfo[1], d->lfo_amp[1]) >> 1)
                + (mul24(lfo[0], (int32_t)(((int64_t)mw * d->mod_lfoamp) >> 6)) >> 1);
        if (ampmod < 0) ampmod = 0;
        pan += mul24(lfo[0], d->lfo_pan[0]) + mul24(lfo[1], d->lfo_pan[1]);
    }
    pan = clampi(pan, -ONE, ONE);
    if (vc->pan_key != pan + 1 || !vc->gl) {
        uint32_t pidx = (uint32_t)(pan + ONE) >> 7;       /* 0..2^18 -> quarter sine */
        vc->gr = sin_q24(pidx << 12); vc->gl = sin_q24((pidx << 12) + 0x40000000u);
        vc->pan_key = pan + 1;
    }
    int32_t gr = vc->gr, gl = vc->gl;
    int32_t gain = mul24(mul24(mul24(5033165, d->lvl), velg), ampmod);   /* 0,3 × ... */
    if (vc->uni_pan) gain >>= 1;                          /* UNISON: four layers together as loud as one voice ×2 */
    int32_t g1 = d->g1, g2 = d->g2;

    int32_t a_end = mul24(env_tick(&vc->aenv), gain);
    int32_t a = vc->amp_prev, astep = (a_end - a) / BLOCK;   /* (n is always BLOCK) */
    N434_PROF_MARK(0);                                    /* control per block */

    /* --- 1. oscillators: the whole block in one loop --- */
    int32_t o1b[BLOCK + 1], o2b[BLOCK + 1], xb[BLOCK];
    uint8_t wr[BLOCK]; uint32_t wf[BLOCK];
    int sync = mode == 2 && obp[1]->group != 6;           /* (noise as master never wraps; sync: OSC2 always runs) */
    if (sync) master_wraps(&vc->osc[1], obp[1], wr, wf, n);
    if (need2) osc_block(&vc->osc[1], obp[1], 0, NULL, NULL, o2b, n, &vc->rnd);
    if (need1) osc_block(&vc->osc[0], obp[0], sync, sync ? wr : NULL, sync ? wf : NULL, o1b, n, &vc->rnd);
    N434_PROF_MARK(1);

    /* --- 2. mixing, ring, DC filter, and what drives the filter: tanh(0.9x)/0.9 --- */
    if (mode == 1) for (int i = 0; i < n; i++) o1b[i] = mul24(o1b[i], o2b[i]);
    mix_block(vc, osw == 1 ? o2b : o1b, osw > 1 ? o2b : NULL, g1, g2, ftype != 0, xb, n);
    N434_PROF_MARK(2);

    /* --- 3. filter: a loop for each type, no choices per sample --- */
    if (ftype) {
        N434FxSvf f0 = vc->flt[0], f1 = vc->flt[1];       /* (copies: they stay in registers) */
        const N434FxSvfCoef k0 = *c1, k2 = *c2;
        int32_t bp, hp;
        if (ftype == 4) {
            int32_t b1 = mul24(boost, 11744051), b2 = mul24(boost, 4110418), nrm = n434_pkg_norm_tab[v[P_RESO] & 127];
            for (int i = 0; i < n; i++) {
                int32_t x = xb[i];
                svf_tick(&f0, &k0, x, &bp, &hp);
                x += mul24(b1, bp);
                if (slope24) { svf_tick(&f1, &k2, x, &bp, &hp); x += mul24(b2, bp); }
                xb[i] = mul24(x, nrm);
            }
        } else if (ftype == 1) {
            const int fast = svf_low(&k0) && (!slope24 || svf_low(&k2));
            const int32_t a1 = (int32_t)((uint32_t)k0.a1 << 8), a2 = (int32_t)((uint32_t)k0.a2 << 8), a3 = (int32_t)((uint32_t)k0.a3 << 8);
            if (fast) {
                for (int i = 0; i < n; i++) xb[i] = svf_lp(&f0, a1, a2, a3, xb[i]);
                if (slope24) {                            /* (two loops: more of it stays in registers) */
                    const int32_t b1 = (int32_t)((uint32_t)k2.a1 << 8), b2 = (int32_t)((uint32_t)k2.a2 << 8), b3 = (int32_t)((uint32_t)k2.a3 << 8);
                    for (int i = 0; i < n; i++) xb[i] = svf_lp(&f1, b1, b2, b3, xb[i]);
                }
            } else if (slope24) for (int i = 0; i < n; i++) xb[i] = svf_tick(&f1, &k2, svf_tick(&f0, &k0, xb[i], NULL, NULL), NULL, NULL);
            else         for (int i = 0; i < n; i++) xb[i] = svf_tick(&f0, &k0, xb[i], NULL, NULL);
        } else if (ftype == 2) {
            for (int i = 0; i < n; i++) {
                svf_tick(&f0, &k0, xb[i], &bp, NULL);
                int32_t y = mul24(bp, k0.k);
                if (slope24) { svf_tick(&f1, &k2, y, &bp, NULL); y = mul24(bp, k2.k); }
                xb[i] = y;
            }
        } else {
            for (int i = 0; i < n; i++) {
                svf_tick(&f0, &k0, xb[i], &bp, &hp);
                if (slope24) svf_tick(&f1, &k2, hp, &bp, &hp);
                xb[i] = hp;
            }
        }
        vc->flt[0] = f0; vc->flt[1] = f1;
    }
    N434_PROF_MARK(3);

    /* --- 4. amplifier and pan --- */
    int32_t ol = 0, or = 0;
    const Mul ml = mul_of(gl), mr = mul_of(gr);
    if (a >= 0 && a < ONE / 2 && a_end >= 0 && a_end < ONE / 2) {   /* (nearly always: a full voice is 0.3) */
        int32_t ah = a * 256, as = astep * 256;
        if (gl == gr) for (int i = 0; i < n; i++) { ah += as; ol = mul_by(mulh(xb[i], ah), ml); L[i] += ol; R[i] += ol; }   /* in the middle: once for both sides */
        else for (int i = 0; i < n; i++) {
            ah += as;
            int32_t out = mulh(xb[i], ah);
            L[i] += ol = mul_by(out, ml);
            R[i] += or = mul_by(out, mr);
        }
        if (gl == gr) or = ol;
    } else for (int i = 0; i < n; i++) {
        a += astep;
        int32_t out = mul24(xb[i], a);
        L[i] += ol = mul_by(out, ml);
        R[i] += or = mul_by(out, mr);
    }
    vc->lastL = ol; vc->lastR = or;
    N434_PROF_MARK(4);
    vc->amp_prev = a_end;
    if (vc->aenv.stage == 0) vc->active = 0;
}

static void block_control(N434FxSynth *s)                      /* what every block goes through, also when this track is silent */
{
    if (!s->der_valid) compute_der(s);
    {   /* cutoff and level: to the new setting in ~6 ms (a knob or CC jumps in steps; this way you don't hear them) */
        N434FxDer *d = &s->der;
        int32_t dc = s->cut_tgt - d->cut_base, dl = s->lvl_tgt - d->lvl;
        if (dc) d->cut_base += (dc > 64 || dc < -64) ? dc / 16 : dc;
        if (dl) d->lvl += (dl > 4096 || dl < -4096) ? dl / 16 : dl;
    }
    if (s->lfo_tempo != s->patch.v[P_TEMPO]) {            /* (the tempo of all tracks: that comes in without a new sound) */
        s->lfo_tempo = s->patch.v[P_TEMPO];
        for (int k = 0; k < 2; k++) s->lfo_blk[k] = lfo_inc(s, k);
    }
    for (int k = 0; k < 2; k++) s->lfo_global[k] += s->lfo_blk[k];
}
static void render_block(N434FxSynth *s, int32_t *L, int32_t *R)
{
    block_control(s);
    for (int i = 0; i < BLOCK; i++) L[i] = R[i] = 0;
    for (int i = 0; i < N434FX_MAX_VOICES; i++)
        if (s->voice[i].active && OWN(s, i)) voice_render(s, &s->voice[i], L, R, BLOCK);
    int32_t rl = s->pool->resL[s->part], rr = s->pool->resR[s->part];
    if (rl | rr) {
        for (int i = 0; i < BLOCK; i++) { rl -= rl >> 5; rr -= rr >> 5; L[i] += rl; R[i] += rr; }
        s->pool->resL[s->part] = iabs(rl) < 256 ? 0 : rl; s->pool->resR[s->part] = iabs(rr) < 256 ? 0 : rr;
    }
}

/* Is this track silent? Then only move the LFOs and the control on by one block, and 1: there is nothing to mix. */
int n434fx_quiet(N434FxSynth *s, int frames)
{
    if (frames != BLOCK || s->bufpos < BLOCK || (s->pool->resL[s->part] | s->pool->resR[s->part])) return 0;
    for (int i = 0; i < N434FX_MAX_VOICES; i++) if (s->voice[i].active && OWN(s, i)) return 0;
    block_control(s);
    return 1;
}

void n434fx_render(N434FxSynth *s, int32_t *left, int32_t *right, int frames)
{
    int pos = 0;
    while (pos < frames) {
        if (s->bufpos >= BLOCK && frames - pos >= BLOCK) { render_block(s, left + pos, right + pos); pos += BLOCK; continue; }   /* (always so in the firmware) */
        if (s->bufpos >= BLOCK) { render_block(s, s->bufL, s->bufR); s->bufpos = 0; }
        int n = BLOCK - s->bufpos;
        if (n > frames - pos) n = frames - pos;
        memcpy(left + pos,  s->bufL + s->bufpos, (size_t)n * sizeof(int32_t));
        memcpy(right + pos, s->bufR + s->bufpos, (size_t)n * sizeof(int32_t));
        s->bufpos += n; pos += n;
    }
}

N434_INL int32_t out_s16(int32_t q24) { return clampi(tanh_q24(q24) >> 9, -32767, 32767); }   /* (in app_audio too: saves two calls per sample) */
int16_t n434fx_to_s16(int32_t q24) { return (int16_t)out_s16(q24); }
