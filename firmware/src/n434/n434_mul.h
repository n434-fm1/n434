/*
 * n434_mul.h - multiplying by a Q24 factor, fast.
 *
 * (x * c) >> 24 is the upper half of x * (c << 8): one multiplication, no shifting. That works for a factor from
 * -0.5 to 1.0 which stays the same for a whole block. From 0.5 on c << 8 doesn't fit in 32 bits any more: it is 1.0 too
 * low then, so x is added once more. All of it is exact to the last bit, 1.0 included.
 */
#ifndef N434_MUL_H
#define N434_MUL_H

#include <stdint.h>

#define N434_AI static inline __attribute__((always_inline))   /* (with -Os a small helper would become a call) */

typedef struct { int32_t c, m; } Mul;
N434_AI int32_t mulh(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 32); }
N434_AI int32_t keep(int32_t x) { __asm__("" : "+r"(x)); return x; }   /* in a register, before the loop (the compiler makes long arithmetic of a constant) */
N434_AI Mul mul_of(int32_t c) { Mul u; u.c = keep((int32_t)((uint32_t)c << 8)); u.m = keep(c >= 1 << 23 ? -1 : 0); return u; }
N434_AI int32_t mul_by(int32_t x, Mul u) { return mulh(x, u.c) + (x & u.m); }
#define HI(c) keep((int32_t)((uint32_t)(c) << 8))        /* a factor for mulh() (below 0.5) or mul_hi() (0.5 to 1.0) */
N434_AI int32_t mul_hi(int32_t x, int32_t hi) { return x + mulh(x, hi); }

/* a state-variable filter (N434FxSvf, N434ESvf, N434DrumSvf) with its factors ready for a block; k apart, that can be up to 2 */
typedef struct { Mul a1, a2, a3; int32_t ic1, ic2; } MulSvf;
#define MSVF_GET(s, co, st) do { (s).a1 = mul_of((co)->a1); (s).a2 = mul_of((co)->a2); (s).a3 = mul_of((co)->a3); (s).ic1 = (st)->ic1; (s).ic2 = (st)->ic2; } while (0)
#define MSVF_PUT(s, st) do { (st)->ic1 = (s).ic1; (st)->ic2 = (s).ic2; } while (0)
N434_AI int32_t msvf(MulSvf *f, int32_t x, int32_t *bp)  /* low; *bp: band */
{
    int32_t v3 = x - f->ic2;
    int32_t v1 = mul_by(f->ic1, f->a1) + mul_by(v3, f->a2);
    int32_t v2 = f->ic2 + mul_by(f->ic1, f->a2) + mul_by(v3, f->a3);
    f->ic1 = 2 * v1 - f->ic1;
    f->ic2 = 2 * v2 - f->ic2;
    *bp = v1;
    return v2;
}

#endif
