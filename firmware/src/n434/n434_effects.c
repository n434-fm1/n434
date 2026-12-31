/* n434_effects.c - INS-FX and REV/DELAY (see n434_effects.h). Own code, integers only. */
#ifndef N434_FIRMWARE
#include <string.h>
#endif
#include "n434_effects.h"
#include "n434_tables.h"
#include "n434_mul.h"

/* The big buffers: in the firmware in the memory pool (which is large and doesn't count as RAM). */
/* (n434.c sets N434_POOL to __attribute__((section(".pool"))) before the include) */
#ifndef N434_POOL
#define N434_POOL
#endif

#define EONE  (1 << 24)
#define EDL   46080                          /* long delay line: 1.04 s at 44.1 kHz (long delay: 2.09 s) */
#define ECL   2048                           /* short delay line (chorus, flanger): 46 ms */
#define RCMAX 720                            /* reverb (half rate): comb length */
#define RAMAX 320

static int16_t e_dl[2][EDL] N434_POOL;
static int32_t e_cl[2][ECL] N434_POOL;
static int32_t e_rc[2][4][RCMAX] N434_POOL;
static int32_t e_ra[2][2][RAMAX] N434_POOL;
#define IDL   21504                          /* INS-FX delay line (delay, pitch shift, reverb): 487 ms mono, 2×244 ms stereo */
static int16_t e_idl[IDL] N434_POOL;

/* names of our own (e...): in the firmware all is in one translation unit */
static inline int32_t emul24(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 24); }
static inline int32_t eclamp(int32_t x, int32_t lo, int32_t hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline int32_t eabs(int32_t x) { return x < 0 ? -x : x; }
static inline int32_t esin(uint32_t p)
{
    uint32_t i = p >> 22, w = (p >> 14) & 255;
    int32_t a = n434_sin_tab[i], b = n434_sin_tab[i + 1];
    return a + (((b - a) * (int32_t)w) >> 8);
}
static inline int32_t etanh(int32_t x)
{
    int32_t s = x >> 31, ax = (x ^ s) - s, y;                       /* s: -1 below zero */
    uint32_t i = (uint32_t)ax >> 18;
    if (i >= 256) y = n434_tanh_tab[256];
    else { const int32_t *p = &n434_tanh_tab[i]; y = p[0] + (((p[1] - p[0]) * ((ax >> 10) & 255)) >> 8); }
    return (y ^ s) - s;
}
static uint32_t eexp2_q30(int32_t l)                 /* 2^(l/65536) in Q30, l from -30 to +1 octave */
{
    int32_t n = l >> 16;
    uint32_t f = (uint32_t)l & 0xFFFFu, i = f >> 8, w = f & 255u;
    uint32_t m = n434_exp2_tab[i] + (((n434_exp2_tab[i + 1] - n434_exp2_tab[i]) * w) >> 8);
    if (n >= 1) return m >= 0x80000000u ? 0xFFFFFFFFu : m << 1;
    if (n == 0) return m;
    if (n < -30) return 0;
    return m >> (-n);
}
static int32_t edb(int32_t db10)                      /* dB×10 -> lineair Q24 (-60..+24 dB) */
{
    int32_t l = (db10 * 1089) - (6 << 16);            /* (dB/6,02 - 6) octaven: Q30 -> Q24 */
    return (int32_t)(eexp2_q30(l) >> 0);
}
static uint32_t einc_hz(const N434Effects *e, int32_t hz_q8)   /* Hz (Q8) -> fasestap */
{
    uint32_t ksr = 0xFFFFFFFFu / (uint32_t)e->sr;
    if (hz_q8 > (int32_t)((uint32_t)e->sr * 115u)) hz_q8 = (int32_t)((uint32_t)e->sr * 115u);
    return (uint32_t)(((uint64_t)(uint32_t)hz_q8 * ksr) >> 8);
}
/* exponential range: v 0..127 -> lo..hi Hz (Q8), lo×2^(v/127·oct) */
static int32_t ehz_exp(int v, int32_t lo_hz, int32_t oct_x100)
{
    int32_t l = (((v * oct_x100) / 127) * 65536) / 100;  /* octaven, Q16 */
    int32_t n = l >> 16;
    uint32_t m = eexp2_q30(l & 0xFFFF);              /* 1..2, Q30 */
    return (int32_t)(((uint64_t)(uint32_t)(lo_hz * 256) * m) >> (30 - n));
}
static uint32_t erate_inc(const N434Effects *e, int v)   /* LFO 0,05..10 Hz */
{
    return einc_hz(e, ehz_exp(v, 1, 764) / 20);      /* (1 Hz/20 = 0,05 Hz) */
}
/* sync: note value from v (0..127) -> phase step per sample at tempo (BPM×10) */
static const int16_t SYNC_TICKS[13] = { 12, 16, 24, 32, 36, 48, 64, 72, 96, 128, 144, 192, 384 };
static const char *const SYNC_NAMES[13] = { "1/32", "1/16t", "1/16", "1/8t", "1/16.", "1/8", "1/4t", "1/8.", "1/4", "1/2t", "1/4.", "1/2", "1" };
static int32_t esync_samples(const N434Effects *e, int idx, int tempo)
{
    int32_t k = (e->sr * 25) / 4;                    /* sr × 600 / 96: samples per tick × tempo */
    if (tempo < 200) tempo = 200;
    return (SYNC_TICKS[idx] * k) / tempo;
}

/* TPT filter with coefficients once per change */
static int32_t erecip_q24(int32_t den)
{
    uint32_t d16 = (uint32_t)den >> 8;
    if (d16 < 65536u) d16 = 65536u;
    uint32_t q = 0x7FFFFFFFu / d16, r = 0x7FFFFFFFu % d16;
    return (int32_t)((q << 9) + ((r << 9) / d16));
}
static void esvf_set(const N434Effects *e, N434ESvf *f, int32_t hz, int32_t k_q24)
{
    uint32_t p = einc_hz(e, hz << 8) >> 1;
    int32_t s = esin(p), c = esin(p + 0x40000000u);
    if (c < 600000) c = 600000;
    int32_t g = (int32_t)((((uint32_t)s << 6) / ((uint32_t)c >> 10)) << 8);
    f->a1 = erecip_q24(EONE + emul24(g, g + k_q24));
    f->a2 = emul24(g, f->a1);
    f->a3 = emul24(g, f->a2);
    f->k = k_q24;
}
enum { EF_LP, EF_BP, EF_HP, EF_BPN };                /* EF_BPN: band-pass with peak 1 (k·bp) */
static inline int32_t esvf(N434ESvf *f, int32_t x, int type)
{
    int32_t v3 = x - f->ic2;
    int32_t v1 = emul24(f->a1, f->ic1) + emul24(f->a2, v3);
    int32_t v2 = f->ic2 + emul24(f->a2, f->ic1) + emul24(f->a3, v3);
    f->ic1 = 2 * v1 - f->ic1;
    f->ic2 = 2 * v2 - f->ic2;
    if (type == EF_LP) return v2;
    if (type == EF_BP) return v1;
    if (type == EF_BPN) return emul24(v1, f->k);
    return x - emul24(f->k, v1) - v2;
}
static void elow(N434ESvf *f, int32_t *x, int n)      /* a block through its low-pass */
{
    MulSvf s;
    int32_t bp;
    MSVF_GET(s, f, f);
    if (s.a1.m | s.a2.m | s.a3.m) for (int i = 0; i < n; i++) x[i] = msvf(&s, x[i], &bp);
    else {                                             /* all below 0.5: from ~6.5 to 10 kHz */
        int32_t s1 = s.ic1, s2 = s.ic2;
        for (int i = 0; i < n; i++) {
            int32_t v3 = x[i] - s2, v1 = mulh(s1, s.a1.c) + mulh(v3, s.a2.c), v2 = s2 + mulh(s1, s.a2.c) + mulh(v3, s.a3.c);
            s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; x[i] = v2;
        }
        s.ic1 = s1; s.ic2 = s2;
    }
    MSVF_PUT(s, f);
}
/* one-pole low-pass: a = 1 - e^(-2 pi fc / sr), Q24 */
static int32_t eonepole(const N434Effects *e, int32_t hz)
{
    int32_t l = -(hz * (594066 / (e->sr / 100))) / 100;
    return EONE - (int32_t)(eexp2_q30(l) >> 6);
}
static inline uint32_t exr(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }

/* ---------------------------------------------------------------- namen */
const char *const n434_insfx_names[35] = {
    "STEREO EQ", "FILTER", "ISOLATOR", "AUTO WAH", "OVERDRIVE", "DISTORTION 1", "DISTORTION 2", "COMPRESSOR",
    "LIMITER", "PHASER", "ROTARY", "CHORUS 6X", "CHORUS TREM", "WIDE CHORUS", "FLANGER", "STEP FLANGER",
    "STEP FLG SYNC", "RING MOD", "LO-FI", "LO-FI NOISE", "SLICER", "SLICER SYNC", "TREMOLO", "TREMOLO SYNC",
    "AUTO PAN", "AUTO PAN SYNC", "PITCH SHIFT", "FBK PITCH", "DELAY", "DELAY SYNC", "LONG DELAY", "LONG DLY SYNC",
    "RESO DELAY", "REVERB", "GATED REVERB",
};
/* start settings per type: so you hear the effect at once when you browse with TYPE (order: the four knobs) */
const uint8_t n434_insfx_start[35][4] = {
    { 100, 12, 1, 12 }, { 60, 0, 3, 15 }, { 0, 0, 0, 0 }, { 45, 0, 100, 75 }, { 60, 1, 14, 60 }, { 60, 2, 15, 45 }, { 55, 1, 70, 30 },   /* EQ FLT ISO WAH OD DT1 DT2 */
    { 70, 20, 15, 1 }, { 80, 40, 3, 1 }, { 35, 70, 50, 90 }, { 100, 0, 110, 80 }, { 90, 20, 25, 70 }, { 40, 50, 30, 95 },                /* CMP LMT PHR ROT HCH TCH */
    { 20, 90, 110, 60 }, { 30, 60, 100, 160 }, { 50, 110, 40, 160 }, { 49, 110, 40, 160 }, { 60, 0, 40, 50 },                            /* SPD FLG SFL SFS RNG */
    { 95, 7, 1, 0 }, { 60, 4, 1, 0 }, { 50, 11, 0, 40 }, { 31, 11, 0, 40 }, { 65, 0, 110, 15 }, { 49, 0, 110, 15 },                      /* LOF LON SLI SLS TRM TRS */
    { 50, 2, 120, 15 }, { 68, 2, 120, 15 }, { 127, 1, 0, 45 }, { 127, 1, 40, 128 }, { 106, 12, 140, 45 }, { 49, 12, 140, 45 },           /* APN APS PS FPS DLY DLS */
    { 90, 12, 145, 45 }, { 61, 12, 145, 45 }, { 2, 16, 183, 50 }, { 60, 1, 20, 90 }, { 70, 0, 10, 40 },                                  /* LDL LDS RDL REV GRV */
};
const char *const n434_rev_names[10] = {
    "ROOM", "STAGE", "HALL", "DELAY", "DELAY SYNC", "LONG DELAY", "LONG DLY SYNC", "PAN DELAY", "MOD DELAY", "CHORUS",
};
enum { IT_EQ, IT_FLT, IT_ISO, IT_WAH, IT_OD, IT_DT1, IT_DT2, IT_CMP, IT_LMT, IT_PHR, IT_ROT, IT_HCH, IT_TCH, IT_SPD,
       IT_FLG, IT_SFL, IT_SFS, IT_RNG, IT_LOF, IT_LON, IT_SLI, IT_SLS, IT_TRM, IT_TRS, IT_APN, IT_APS, IT_PS, IT_FPS,
       IT_DLY, IT_DLS, IT_LDL, IT_LDS, IT_RDL, IT_REV, IT_GRV, IT_N };
int n434_insfx_supported(int t) { return t >= 0 && t < IT_N; }
int n434_insfx_sync(int t) { return t == IT_SFS || t == IT_SLS || t == IT_TRS || t == IT_APS || t == IT_DLS || t == IT_LDS; }

/* Knobs. INTENSITY always runs 0..127 (scaled to the range of the type);
 * for COLOR, RATE and LEVEL the stored value is the setting itself
 * (0 = the lowest: -15 dB is 0, 0 dB is 15; -98% is 0, 0% is 98; phase in steps of 2 degrees). */
enum { KF_RAW, KF_HZ, KF_DB15, KF_FREQ, KF_FREQB, KF_Q5, KF_Q6, KF_PCT, KF_FB98, KF_DEG, KF_GAIN, KF_RATIO,
       KF_MS, KF_DEV, KF_NOTE, KF_ENUM, KF_ISO, KF_DB60, KF_PITCH, KF_MS240, KF_MS480 };
typedef struct { const char *lab; uint8_t fmt, max; const char *const *en; } InsKnob;
static const char *const EN_LBH[] = { "LPF", "BPF", "HPF" }, *const EN_LB[] = { "LPF", "BPF" },
    *const EN_AMP[] = { "SML", "bLt", "2St", "3St" }, *const EN_ONOFF[] = { "OFF", "ON" },
    *const EN_ROT[] = { "nor", "rEV" }, *const EN_UPDN[] = { "UP", "dWn" },
    *const EN_PF[] = { "OFF", "LPF", "HPF" }, *const EN_NOISE[] = { "LP", "EP", "SP", "rnd" },
    *const EN_WAVE[] = { "tri", "SqU", "Sin", "SW1", "SW2" }, *const EN_PM[] = { "Fin", "Coa" },
    *const EN_REV[] = { "rM1", "rM2", "SG1", "SG2" }, *const EN_GATE[] = { "nor", "rEV", "SW1", "SW2" },
    *const EN_BAND[] = { "L", "M", "H", "L-M", "L-H", "M-H" };
#define K(l, f, m) { l, f, m, NULL }
#define KE(l, e, m) { l, KF_ENUM, m, e }
static const InsKnob INSK[IT_N][4] = {
    /* EQ  */ { K("GAIN", KF_DB15, 127), K("FREQ", KF_FREQ, 16), K("Q", KF_Q5, 4), K("700Hz", KF_DB15, 30) },
    /* FLT */ { K("CUTOFF", KF_RAW, 127), KE("TYPE", EN_LBH, 2), K("Q", KF_Q6, 5), K("EQ", KF_DB15, 30) },
    /* ISO */ { K("GAIN", KF_DB60, 127), KE("BAND", EN_BAND, 5), KE("LOW BST", EN_ONOFF, 1), K("", KF_RAW, 0) },
    /* WAH */ { K("RATE", KF_HZ, 127), KE("TYPE", EN_LB, 1), K("DEPTH", KF_RAW, 127), K("MANUAL", KF_RAW, 127) },
    /* OD  */ { K("DRIVE", KF_RAW, 127), KE("AMP", EN_AMP, 3), K("EQ", KF_DB15, 30), K("LEVEL", KF_RAW, 127) },
    /* DT1 */ { K("DRIVE", KF_RAW, 127), KE("AMP", EN_AMP, 3), K("EQ", KF_DB15, 30), K("LEVEL", KF_RAW, 127) },
    /* DT2 */ { K("DRIVE", KF_RAW, 127), KE("AMP", EN_AMP, 3), K("TONE", KF_RAW, 127), K("LEVEL", KF_RAW, 127) },
    /* CMP */ { K("SUSTN", KF_RAW, 127), K("ATTACK", KF_RAW, 127), K("EQ", KF_DB15, 30), K("GAIN", KF_GAIN, 3) },
    /* LMT */ { K("THRESH", KF_RAW, 127), K("RELEAS", KF_RAW, 127), K("RATIO", KF_RATIO, 3), K("GAIN", KF_GAIN, 3) },
    /* PHR */ { K("RATE", KF_HZ, 127), K("RESO", KF_RAW, 110), K("DEPTH", KF_RAW, 65), K("MIX", KF_RAW, 100) },
    /* ROT */ { K("SPEED", KF_RAW, 127), KE("TYPE", EN_ROT, 1), K("SEPAR", KF_RAW, 127), K("LOW", KF_PCT, 100) },
    /* HCH */ { K("BALANC", KF_PCT, 127), K("DEVIAT", KF_DEV, 40), K("RATE", KF_HZ, 127), K("DEPTH", KF_RAW, 127) },
    /* TCH */ { K("T.RATE", KF_HZ, 127), K("PHASE", KF_DEG, 90), K("C.RATE", KF_HZ, 127), K("DEPTH", KF_RAW, 127) },
    /* SPD */ { K("RATE", KF_HZ, 127), K("PHASE", KF_DEG, 90), K("DEPTH", KF_RAW, 127), K("BALANC", KF_RAW, 100) },
    /* FLG */ { K("RATE", KF_HZ, 127), K("PHASE", KF_DEG, 90), K("DEPTH", KF_RAW, 127), K("FBK", KF_FB98, 196) },
    /* SFL */ { K("STEP", KF_HZ, 127), K("DEPTH", KF_RAW, 127), K("RATE", KF_HZ, 127), K("FBK", KF_FB98, 196) },
    /* SFS */ { K("STEP", KF_NOTE, 127), K("DEPTH", KF_RAW, 127), K("RATE", KF_HZ, 127), K("FBK", KF_FB98, 196) },
    /* RNG */ { K("FREQ", KF_RAW, 127), KE("POLAR", EN_UPDN, 1), K("SENS", KF_RAW, 127), K("BALANC", KF_RAW, 100) },
    /* LOF */ { K("CUTOFF", KF_RAW, 127), K("TYPE", KF_RAW, 9), KE("FILTER", EN_PF, 2), K("GAIN", KF_GAIN, 3) },
    /* LON */ { K("NOISE", KF_RAW, 127), K("TYPE", KF_RAW, 9), KE("NOISE", EN_NOISE, 3), K("GAIN", KF_GAIN, 3) },
    /* SLI */ { K("RATE", KF_HZ, 127), K("PATTRN", KF_RAW, 38), K("SHUFFL", KF_RAW, 127), K("ATTACK", KF_RAW, 127) },
    /* SLS */ { K("RATE", KF_NOTE, 127), K("PATTRN", KF_RAW, 38), K("SHUFFL", KF_RAW, 127), K("ATTACK", KF_RAW, 127) },
    /* TRM */ { K("RATE", KF_HZ, 127), KE("WAVE", EN_WAVE, 4), K("DEPTH", KF_RAW, 127), K("EQ", KF_DB15, 30) },
    /* TRS */ { K("RATE", KF_NOTE, 127), KE("WAVE", EN_WAVE, 4), K("DEPTH", KF_RAW, 127), K("EQ", KF_DB15, 30) },
    /* APN */ { K("RATE", KF_HZ, 127), KE("WAVE", EN_WAVE, 4), K("DEPTH", KF_RAW, 127), K("EQ", KF_DB15, 30) },
    /* APS */ { K("RATE", KF_NOTE, 127), KE("WAVE", EN_WAVE, 4), K("DEPTH", KF_RAW, 127), K("EQ", KF_DB15, 30) },
    /* PS  */ { K("PITCH", KF_PITCH, 127), KE("MODE", EN_PM, 1), K("PRE DL", KF_MS, 127), K("BALANC", KF_RAW, 100) },
    /* FPS */ { K("PITCH", KF_PITCH, 127), KE("MODE", EN_PM, 1), K("PRE DL", KF_MS, 127), K("FBK", KF_FB98, 196) },
    /* DLY */ { K("TIME", KF_MS240, 127), K("HF", KF_FREQB, 17), K("FBK", KF_FB98, 196), K("BALANC", KF_RAW, 100) },
    /* DLS */ { K("TIME", KF_NOTE, 127), K("HF", KF_FREQB, 17), K("FBK", KF_FB98, 196), K("BALANC", KF_RAW, 100) },
    /* LDL */ { K("TIME", KF_MS480, 127), K("HF", KF_FREQB, 17), K("FBK", KF_FB98, 196), K("BALANC", KF_RAW, 100) },
    /* LDS */ { K("TIME", KF_NOTE, 127), K("HF", KF_FREQB, 17), K("FBK", KF_FB98, 196), K("BALANC", KF_RAW, 100) },
    /* RDL */ { K("TIME", KF_RAW, 127), K("HF", KF_FREQB, 17), K("FBK", KF_FB98, 196), K("BALANC", KF_RAW, 100) },
    /* REV */ { K("BALANC", KF_PCT, 127), KE("TYPE", EN_REV, 3), K("PRE DL", KF_MS, 70), K("TIME", KF_RAW, 127) },
    /* GRV */ { K("BALANC", KF_PCT, 127), KE("TYPE", EN_GATE, 3), K("PRE DL", KF_MS, 100), K("GATE", KF_RAW, 99) },
};
static const int16_t FREQ17[17] = { 200, 250, 315, 400, 500, 630, 800, 1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000 };
/* note values for the sync types, in ticks of 1/96 quarter */
static const int16_t NOTE_TICKS[21] = { 4, 6, 8, 12, 16, 24, 32, 36, 48, 64, 72, 96, 128, 144, 192, 256, 288, 384, 768, 1536, 3072 };
static const char *const NOTE_NAMES[21] = { "1/64t", "1/64", "1/32t", "1/32", "1/16t", "1/16", "1/8t", "1/16.", "1/8",
    "1/4t", "1/8.", "1/4", "1/2t", "1/4.", "1/2", "1/1t", "1/2.", "1/1", "2/1", "4/1", "8/1" };
static int note_idx(int knob) { return eclamp(knob * 21 / 128, 0, 20); }
static int32_t note_samples(const N434Effects *e, int knob, int tempo)
{
    int32_t k = (e->sr * 25) / 4;
    if (tempo < 200) tempo = 200;
    return (NOTE_TICKS[note_idx(knob)] * k) / tempo;               /* (fits in 32 bits: 3072 × 275625) */
}

int n434_insfx_knob_max(int t, int k) { return (t >= 0 && t < IT_N && k >= 0 && k < 4) ? INSK[t][k].max : 127; }
const char *n434_insfx_label(int t, int k) { return (t >= 0 && t < IT_N && k >= 0 && k < 4) ? INSK[t][k].lab : ""; }
static char *eput(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *eput_i(char *p, int v)
{
    char b[8]; int n = 0;
    if (v < 0) { *p++ = '-'; v = -v; }
    do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v && n < 7);
    while (n) *p++ = b[--n];
    *p = 0; return p;
}
static char *eput_s(char *p, int v) { if (v > 0) *p++ = '+'; return eput_i(p, v); }
static char *eput_hz(char *p, int knob)          /* 0..127 -> 0.05..10 Hz, as erate_inc */
{
    int32_t h100 = (ehz_exp(knob, 1, 764) * 5) >> 8;               /* Hz × 100 (×100/20) */
    if (h100 < 5) h100 = 5;
    p = eput_i(p, h100 / 100); *p++ = '.';
    if (h100 < 1000) { *p++ = (char)('0' + h100 / 10 % 10); *p++ = (char)('0' + h100 % 10); }
    else *p++ = (char)('0' + h100 / 10 % 10);
    *p = 0; return p;
}
void n434_insfx_format(int t, int k, int raw, char *out)
{
    const InsKnob *kn;
    char *p = out;
    *p = 0;
    if (t < 0 || t >= IT_N || k < 0 || k > 3) { eput_i(p, raw); return; }
    kn = &INSK[t][k];
    if (raw > kn->max) raw = kn->max;
    switch (kn->fmt) {
    case KF_HZ:    eput_hz(p, raw); break;
    case KF_DB15:  eput(eput_s(p, k == 0 ? raw * 30 / 127 - 15 : raw - 15), "dB"); break;
    case KF_DB60:  eput(eput_s(p, raw * 64 / 127 - 60), "dB"); break;
    case KF_FREQ:  case KF_FREQB:
        if (raw >= 17) eput(p, "byP");
        else if (FREQ17[raw] >= 1000) { p = eput_i(p, FREQ17[raw] / 1000); if (FREQ17[raw] % 1000) { *p++ = '.'; p = eput_i(p, FREQ17[raw] % 1000 / 100); } eput(p, "k"); }
        else eput_i(p, FREQ17[raw]);
        break;
    case KF_Q5:    { static const char *const Q[5] = { "0.5", "1.0", "2.0", "4.0", "8.0" }; eput(p, Q[raw]); break; }
    case KF_Q6:    { static const char *const Q[6] = { "0.5", "1.0", "1.5", "2.0", "2.5", "3.0" }; eput(p, Q[raw]); break; }
    case KF_PCT:   eput(eput_i(p, k == 0 ? raw * 100 / 127 : raw), "%"); break;
    case KF_FB98:  eput(eput_s(p, raw - 98), "%"); break;
    case KF_DEG:   eput_i(p, raw * 2); break;
    case KF_GAIN:  { static const char *const G[4] = { "0dB", "+6dB", "+12dB", "+18dB" }; eput(p, G[raw]); break; }
    case KF_RATIO: { static const char *const R[4] = { "1.5:1", "2:1", "4:1", "100:1" }; eput(p, R[raw]); break; }
    case KF_MS:    eput(eput_i(p, t == IT_PS || t == IT_FPS ? raw * 350 / 127 : raw), "ms"); break;
    case KF_MS240: eput(eput_i(p, raw * 240 / 127), "ms"); break;
    case KF_MS480: eput(eput_i(p, raw * 480 / 127), "ms"); break;
    case KF_DEV:   eput_s(p, raw - 20); break;
    case KF_NOTE:  eput(p, NOTE_NAMES[note_idx(raw)]); break;
    case KF_PITCH: eput_s(p, (raw - 64) * 12 / 64); break;
    case KF_ENUM:  eput(p, kn->en[raw]); break;
    default:       eput_i(p, raw); break;
    }
}

void n434_effects_clear(N434Effects *e)
{
    memset(e_dl, 0, sizeof e_dl); memset(e_cl, 0, sizeof e_cl);
    memset(e_rc, 0, sizeof e_rc); memset(e_ra, 0, sizeof e_ra); memset(e_idl, 0, sizeof e_idl);
    memset(e->rlp, 0, sizeof e->rlp); memset(e->dfb, 0, sizeof e->dfb);
    memset(e->st, 0, sizeof e->st); memset(e->hin, 0, sizeof e->hin); memset(e->hout, 0, sizeof e->hout); memset(e->hprev, 0, sizeof e->hprev);
    e->rfill = e->cfill = e->ifill = 0;
}

void n434_effects_init(N434Effects *e, int32_t sr)
{
    memset(e, 0, sizeof *e);
    e->sr = sr;
    e->ins_type = -1; e->rev_type = -1;
    e->rnd = 0x6A09E667u;
    n434_effects_clear(e);
}

static inline int rawv(const N434Patch *p, int id, int max) { return eclamp((int)p->v[id] - 32768, 0, max); }

/* ---------------------------------------------------------------- INS-FX */
/* 38 slicer patterns, 16 steps (bit 0 = step 1) */
static const uint16_t SLICE_PAT[38] = {
    0xFFFF, 0x5555, 0xAAAA, 0x3333, 0xCCCC, 0x7777, 0xEEEE, 0x0F0F, 0xF0F0, 0x6666, 0x9999, 0xDDDD, 0xBBBB,
    0x5B5B, 0x6DB6, 0x9249, 0xB6DB, 0x7F7F, 0xFEFE, 0x00FF, 0xFF00, 0x5A5A, 0xA5A5, 0x3C3C, 0xC3C3, 0x7E7E,
    0x8181, 0xE7E7, 0x1111, 0x8888, 0x4924, 0x2492, 0x6B6B, 0xD6D6, 0x7575, 0xAEAE, 0x1F1F, 0xF8F8,
};
static inline int32_t ins_db15(int raw) { return edb((eclamp(raw, 0, 30) - 15) * 10); }
static inline int32_t ins_fb98(int raw) { return ((eclamp(raw, 0, 196) - 98) * EONE) / 100; }
static inline int16_t i16(int32_t x) { x = (x + 512) >> 10; return (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }
static inline uint32_t iwrap(uint32_t i) { return i >= IDL ? i - IDL : i; }   /* (no division: i < 2·IDL) */
static inline int32_t iread(const N434Effects *e, uint32_t base, uint32_t len, uint32_t w, int32_t d_q8)   /* fractional delay */
{
    uint32_t di = (uint32_t)d_q8 >> 8, fr = (uint32_t)d_q8 & 255u;
    if (di + 1 >= len || di + 1 >= e->ifill) return 0;               /* (not written yet: silent) */
    int32_t ia = (int32_t)w - (int32_t)di, ib = ia - 1;               /* (w < len, di + 1 < len: adding once is enough) */
    if (ia < 0) ia += (int32_t)len;
    if (ib < 0) ib += (int32_t)len;
    int32_t a = e_idl[base + (uint32_t)ia], b = e_idl[base + (uint32_t)ib];
    return (a * 1024) + ((b - a) * (int32_t)fr) * 4;
}
static int32_t etilt(N434Effects *e, int c, int32_t x, int32_t tilt)   /* tilt -1..1: more or less high (800 Hz) */
{
    e->st[c][3] += emul24(e->st[c][5], x - e->st[c][3]);
    return x + emul24(x - e->st[c][3], tilt);
}

static void ins_setup(N434Effects *e, int t, int I, int C, int R, int Lv)
{
    for (int c = 0; c < 2; c++) e->st[c][5] = eonepole(e, 800);
    switch (t) {
    case IT_EQ: {
        static const int32_t Q[5] = { 33554432, 16777216, 8388608, 4194304, 2097152 };   /* k = 1/Q: Q 0,5..8 */
        for (int c = 0; c < 2; c++) { esvf_set(e, &e->f[c][0], FREQ17[eclamp(C, 0, 16)], Q[eclamp(R, 0, 4)]); esvf_set(e, &e->f[c][1], 700, EONE); }
        break; }
    case IT_FLT: {
        static const int32_t Q[6] = { 33554432, 16777216, 11184811, 8388608, 6710886, 5592405 };   /* Q 0,5..3,0 */
        for (int c = 0; c < 2; c++) esvf_set(e, &e->f[c][0], ehz_exp(I, 40, 860) >> 8, Q[eclamp(R, 0, 5)]);
        break; }
    case IT_ISO: case IT_WAH: case IT_ROT:
        for (int c = 0; c < 2; c++) { esvf_set(e, &e->f[c][0], t == IT_ROT ? 800 : 250, EONE); esvf_set(e, &e->f[c][1], 4000, EONE); }
        break;
    case IT_OD: case IT_DT1: case IT_DT2: {
        static const int16_t CAB[4] = { 2500, 4000, 5500, 7000 };
        for (int c = 0; c < 2; c++) e->st[c][4] = eonepole(e, CAB[eclamp(C, 0, 3)]);
        break; }
    case IT_DLY: case IT_DLS: case IT_LDL: case IT_LDS: case IT_RDL:
        e->st[0][4] = C >= 17 ? EONE : eonepole(e, FREQ17[eclamp(C, 0, 16)]);
        break;
    default: break;
    }
    (void)Lv;
}

/* modulated short delay (chorus, flanger) on e_cl: up to 3 taps per channel */
typedef struct { uint32_t inc, chph; int32_t base, depth, dev, fb, wet, dry, hp; int taps, step; } ModDly;   /* hp: low cut on the wet part */
static void moddly(N434Effects *e, int32_t *L, int32_t *R, int n, const ModDly *m, const int32_t *trem)
{
    int32_t *ch[2] = { L, R };
    int32_t d0[2][3], dd[2][3];
    uint32_t ph0 = e->lph, ph1 = e->lph + m->inc * (uint32_t)n;
    if (m->step) ph0 = ph1 = (uint32_t)e->st[1][7];                  /* step flanger: held position */
    for (int c = 0; c < 2; c++) for (int k = 0; k < m->taps; k++) {
        uint32_t off = (uint32_t)k * (0xFFFFFFFFu / (uint32_t)m->taps) + (c ? m->chph : 0);
        int32_t dep = m->depth + (m->depth * m->dev * (k - 1)) / 40;
        int32_t m0 = esin(ph0 + off) / 2 + EONE / 2, m1 = esin(ph1 + off) / 2 + EONE / 2;
        d0[c][k] = (m->base << 8) + (int32_t)(((int64_t)dep * m0) >> 16);
        dd[c][k] = ((m->base << 8) + (int32_t)(((int64_t)dep * m1) >> 16) - d0[c][k]) / n;
    }
    e->lph += m->inc * (uint32_t)n;
    {   /* the usual case: all taps read sound older than this block, and the line is filled far enough. Then per
         * tap through the block in one go: same result, much less memory reading and writing */
        int32_t lo = 0x7FFFFFFF, hi = -1;
        for (int c = 0; c < 2; c++) for (int k = 0; k < m->taps; k++) {
            int32_t a = d0[c][k], b = a + dd[c][k] * (n - 1);
            if (b < a) { int32_t t = a; a = b; b = t; }
            if (a < lo) lo = a;
            if (b > hi) hi = b;
        }
        if (n <= 16 && !(m->step && e->st[0][6] < EONE) && lo >> 8 >= n && (uint32_t)(hi >> 8) + 1u < e->cfill) {
            for (int c = 0; c < 2; c++) {
                int32_t wb[16], *line = e_cl[c], *io = ch[c], st = e->st[c][2];
                const int32_t fb = m->fb, hp = m->hp, third = HI(5592405);
                const Mul dry = mul_of(m->dry), wg = mul_of(m->wet), mhp = mul_of(hp);
                uint32_t w = e->cw;
                for (int i = 0; i < n; i++) wb[i] = 0;
                for (int k = 0; k < m->taps; k++) {
                    int32_t dq = d0[c][k], st1 = dd[c][k], end = dq + st1 * (n - 1);
                    uint32_t first = (w - (uint32_t)((dq > end ? dq : end) >> 8) - 1u) & (ECL - 1), last = first + (uint32_t)(((dq > end ? dq - end : end - dq) >> 8) + n + 1);
                    if (last < ECL) {                     /* all it reads lies in one piece: no wrapping around per sample */
                        const int32_t *q = &line[first] + ((dq > end ? dq : end) >> 8) + 1;
                        for (int i = 0; i < n; i++, dq += st1, q++) {
                            const int32_t *r = q - (dq >> 8);
                            int32_t a = r[0];
                            wb[i] += a + (((r[-1] - a) >> 8) * (dq & 255));
                        }
                    } else for (int i = 0; i < n; i++, dq += st1) {
                        uint32_t p = w + (uint32_t)i - (uint32_t)(dq >> 8);
                        int32_t a = line[p & (ECL - 1)], b = line[(p - 1) & (ECL - 1)];
                        wb[i] += a + (((b - a) >> 8) * (int32_t)((uint32_t)dq & 255u));
                    }
                }
                for (int i = 0; i < n; i++) {
                    int32_t x = io[i], wet = wb[i];
                    if (m->taps == 3) wet = mulh(wet, third); else if (m->taps == 2) wet >>= 1;
                    line[(w + (uint32_t)i) & (ECL - 1)] = fb ? x + emul24(wet, fb) : x;
                    if (hp) { st += mul_by(wet - st, mhp); wet -= st; }
                    x = mul_by(x, dry) + mul_by(wet, wg);
                    io[i] = trem ? emul24(x, trem[c]) : x;
                }
                e->st[c][2] = st;
            }
            e->cw += (uint32_t)n;
            e->cfill = e->cfill + (uint32_t)n > ECL ? ECL : e->cfill + (uint32_t)n;
            return;
        }
    }
    for (int i = 0; i < n; i++) {
        uint32_t w = e->cw;
        if (m->step) e->st[0][6] = e->st[0][6] + EONE / 256 > EONE ? EONE : e->st[0][6] + EONE / 256;
        for (int c = 0; c < 2; c++) {
            int32_t x = ch[c][i], wet = 0;
            for (int k = 0; k < m->taps; k++) {
                int32_t dq = d0[c][k] + dd[c][k] * i;
                uint32_t di = (uint32_t)(dq >> 8), fr = (uint32_t)dq & 255u;
                int32_t a = di < e->cfill ? e_cl[c][(w - di) & (ECL - 1)] : 0, b = di + 1 < e->cfill ? e_cl[c][(w - di - 1) & (ECL - 1)] : 0;
                wet += a + (((b - a) >> 8) * (int32_t)fr);
            }
            if (m->step && e->st[0][6] < EONE) {                    /* step flanger: 6 ms from the last step's delay to this one's (a jump is a click) */
                int32_t dq = (m->base << 8) + (int32_t)(((int64_t)m->depth * (esin((uint32_t)e->st[1][6] + (c ? m->chph : 0)) / 2 + EONE / 2)) >> 16);
                uint32_t di = (uint32_t)(dq >> 8);
                int32_t a = di < e->cfill ? e_cl[c][(w - di) & (ECL - 1)] : 0, b = di + 1 < e->cfill ? e_cl[c][(w - di - 1) & (ECL - 1)] : 0;
                a += ((b - a) >> 8) * (dq & 255);
                wet = a + emul24(wet - a, e->st[0][6]);
            }
            if (m->taps == 3) wet = emul24(wet, 5592405); else if (m->taps == 2) wet >>= 1;
            e_cl[c][w & (ECL - 1)] = x + emul24(wet, m->fb);
            if (m->hp) { e->st[c][2] += emul24(m->hp, wet - e->st[c][2]); wet -= e->st[c][2]; }   /* chorus: no bass in the wet part (otherwise dry and wet cancel the bass) */
            x = emul24(x, m->dry) + emul24(wet, m->wet);
            if (trem) x = emul24(x, trem[c]);
            ch[c][i] = x;
        }
        e->cw = w + 1;
        if (e->cfill < ECL) e->cfill++;
    }
}

/* pitch shift: two read heads over a window of 2048 samples, with a crossfade. Mono in e_idl. */
#define PS_W 2048
static int32_t pshift(N434Effects *e, int v, uint32_t w, int32_t pre, int32_t ratio_q16)
{
    uint32_t *ph = &e->ipos[v];                                      /* window phase, Q16 samples */
    *ph = (*ph + (uint32_t)(65536 - ratio_q16)) % ((uint32_t)PS_W << 16);
    uint32_t p1 = *ph, p2 = (p1 + ((uint32_t)PS_W << 15)) % ((uint32_t)PS_W << 16);
    int32_t g1 = (int32_t)(p1 >> 16) < PS_W / 2 ? (int32_t)(p1 >> 16) : PS_W - (int32_t)(p1 >> 16);   /* driehoek 0..W/2 */
    int32_t a = iread(e, 0, IDL, w, (pre << 8) + (int32_t)(p1 >> 8)), b = iread(e, 0, IDL, w, (pre << 8) + (int32_t)(p2 >> 8));
    return (int32_t)(((int64_t)a * g1 + (int64_t)b * (PS_W / 2 - g1)) >> 10);   /* (W/2 = 1024) */
}
static int32_t semis_q16(int knob, int coarse, int sign)          /* 2^(semitones/12), Q16; INTENSITY 0..127 = -12..+12 */
{
    int32_t s = ((knob - 64) * 12 * 256) / 64;                       /* semitones × 256 */
    if (coarse) s = ((s + (s >= 0 ? 128 : -128)) / 256) * 256;
    s *= sign;
    return (int32_t)(eexp2_q30((s * 65536 / 256) / 12) >> 14);
}

int32_t n434_effects_ins_gain(const N434Patch *p)
{
    int t = p->v[P_INS_TYPE], lev = p->v[P_LEVEL];
    if (!p->v[P_INSFX_SW] || !n434_insfx_supported(t)) return EONE;
    int I = rawv(p, P_INS_INT, 127), Lv = rawv(p, P_INS_LEVEL, INSK[t][3].max);
    if (t == IT_CMP || t == IT_LMT || t == IT_LOF || t == IT_LON) return EONE << Lv;
    if ((t == IT_OD || t == IT_DT1 || t == IT_DT2) && lev) {        /* estimated for a normal note: 0.1 at LEVEL 127 */
        int32_t x = lev * lev * 104, y;
        int64_t xv = ((int64_t)x * (EONE + I * (t == IT_OD ? 2500000 : t == IT_DT1 ? 7000000 : 14000000))) >> 24;
        y = etanh(xv > 4 * EONE ? 4 * EONE : (int32_t)xv);
        if (t == IT_DT2) y = eclamp(y + y / 2, 0, EONE * 7 / 8);
        y = emul24(emul24(y, Lv * 132104), t == IT_OD ? 7549747 : 4194304);
        return eclamp((y << 6) / (x >> 6), 1024, 12 * 4096) << 12;  /* -12..+21 dB */
    }
    return EONE;
}

/* REVERB, GATED: the length of the combs in 1/1000 (rM2: longer, so thinner) */
static int verb_size(int t, int C) { return t == IT_REV ? (C == 1 ? 1300 : C >= 2 ? 1150 : 1000) : 900; }

/* t and e->ins_k: what sounds now. While an effect fades out, these are still the old type and its knobs. */
static void ins_process(N434Effects *e, int t, int tempo, int32_t *L, int32_t *R, int n)
{
    int I = e->ins_k[0], C = e->ins_k[1], Rt = e->ins_k[2], Lv = e->ins_k[3];
    if (e->ins_new) {                                                /* another type: clean state */
        memset(e->st, 0, sizeof e->st); memset(e->f, 0, sizeof e->f);
        e->cfill = 0; e->ifill = 0;                                 /* (don't clear buffers in the audio: old = silent) */
        e->env = 0; e->holdn = 0; e->ins_new = 0; e->ins_key[0] = 255;
        memset(e->ipos, 0, sizeof e->ipos); memset(e->ism, 0, sizeof e->ism); e->iw = 0;
    }
    if (e->ins_key[0] != t || e->ins_key[1] != I || e->ins_key[2] != C || e->ins_key[3] != Rt || e->ins_key[4] != Lv) {
        ins_setup(e, t, I, C, Rt, Lv);
        e->ins_key[0] = (uint8_t)t; e->ins_key[1] = (uint8_t)I; e->ins_key[2] = (uint8_t)C; e->ins_key[3] = (uint8_t)Rt; e->ins_key[4] = (uint8_t)Lv;
    }
    int32_t *ch[2] = { L, R };
    int32_t lvl = Lv * 132104;                                      /* LEVEL 0..127 -> 0..1 */
    int32_t pc100 = Lv * 167772;                                    /* LEVEL 0..100 -> 0..1 */

    switch (t) {
    case IT_EQ: {                                                   /* klok: x + (A-1)·k·bp */
        int32_t a1 = edb((I * 30 / 127 - 15) * 10) - EONE, a2 = ins_db15(Lv) - EONE;
        for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) {
            int32_t x = ch[c][i];
            x += emul24(esvf(&e->f[c][0], x, EF_BPN), a1);
            x += emul24(esvf(&e->f[c][1], x, EF_BPN), a2);
            ch[c][i] = x;
        }
        break; }
    case IT_FLT: {
        int type = C == 0 ? EF_LP : C == 1 ? EF_BPN : EF_HP;
        int32_t tilt = ((Lv - 15) * EONE) / 15;
        for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) ch[c][i] = etilt(e, c, esvf(&e->f[c][0], ch[c][i], type), tilt);
        break; }
    case IT_ISO: {                                                  /* three bands; INTENSITY = gain of the chosen band(s) */
        static const uint8_t B[6] = { 1, 2, 4, 3, 5, 6 };          /* L, M, H, L-M, L-H, M-H */
        int band = B[eclamp(C, 0, 5)];
        int32_t g = edb(-600 + (I * 640) / 127);                    /* -60..+4 dB */
        for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) {
            int32_t x = ch[c][i], lo = esvf(&e->f[c][0], x, EF_LP), hi = esvf(&e->f[c][1], x, EF_HP), mid = x - lo - hi;
            if (band & 1) lo = emul24(lo, g);
            if (band & 2) mid = emul24(mid, g);
            if (band & 4) hi = emul24(hi, g);
            if (Rt) lo += lo;                                       /* LOW BOOST: +6 dB laag */
            ch[c][i] = lo + mid + hi;
        }
        break; }
    case IT_WAH: {                                                  /* INTENSITY = speed, COLOR = LPF/BPF, RATE = depth, LEVEL = centre frequency */
        uint32_t inc = erate_inc(e, I) * (uint32_t)n;
        e->lph += inc;
        int32_t m = esin(e->lph);
        int32_t centre = ehz_exp(Lv, 200, 450) >> 8;
        int32_t hz = eclamp(centre + emul24(emul24(m, Rt * 132104), centre * 3 / 4), 60, 9000);
        int type = C == 0 ? EF_LP : EF_BPN;
        for (int c = 0; c < 2; c++) {
            esvf_set(e, &e->f[c][2], hz, 5000000);
            for (int i = 0; i < n; i++) ch[c][i] = esvf(&e->f[c][2], ch[c][i], type);
        }
        break; }
    case IT_OD: case IT_DT1: case IT_DT2: {
        int32_t drive = EONE + I * (t == IT_OD ? 2500000 : t == IT_DT1 ? 7000000 : 14000000);   /* ×1 .. ×20 / ×54 / ×107 */
        int32_t tilt = t == IT_DT2 ? ((Rt - 64) * EONE) / 64 : ((Rt - 15) * EONE) / 15;
        int32_t olv = emul24(lvl, t == IT_OD ? 7549747 : 4194304);  /* distortion is much louder than dry: OD ×0.45, DIST ×0.25 */
        const Mul cab = mul_of(e->st[0][4]), low = mul_of(e->st[0][5]), mlv = mul_of(olv);   /* (the same for left and right) */
        for (int c = 0; c < 2; c++) {
            int32_t s0 = e->st[c][0], s1 = e->st[c][1], s3 = e->st[c][3], *io = ch[c];
            for (int i = 0; i < n; i++) {
                int64_t xv = (int64_t)io[i] * drive;
                int32_t hi = (int32_t)(xv >> 32), x = (uint32_t)(hi + (1 << 18)) < 1u << 19 ? (int32_t)(xv >> 24) : hi < 0 ? -4 * EONE : 4 * EONE;   /* (from 4.0 on it is flat) */
                x = etanh(x);
                if (t == IT_DT2) x = eclamp(x + x / 2, -EONE * 7 / 8, EONE * 7 / 8);
                s0 += mul_by(x - s0, cab);                          /* amplifier cabinet */
                s1 += mul_by(s0 - s1, cab);
                s3 += mul_by(s1 - s3, low);
                io[i] = mul_by(s1 + emul24(s1 - s3, tilt), mlv);
            }
            e->st[c][0] = s0; e->st[c][1] = s1; e->st[c][3] = s3;
        }
        break; }
    case IT_CMP: case IT_LMT: {      /* LEVEL = Post Gain 0/+6/+12/+18 dB. LIMITER: threshold, release, ratio. COMPRESSOR: sustain, attack, EQ */
        int32_t thr = EONE - I * 120000;                            /* the higher INTENSITY, the lower the threshold */
        int32_t att = t == IT_LMT ? 0x40000000 : (int32_t)(0x7FFFFFFF - (0x7FFFFFFF / (8 + C * 4)));
        int32_t rel = t == IT_LMT ? (int32_t)(0x7FFFFFFF - (0x7FFFFFFF / (64 + C * 48))) : 0x7FFC0000;
        int32_t num = t == IT_LMT ? (Rt == 0 ? 2 : 1) : 1, den = t == IT_LMT ? (Rt == 0 ? 3 : Rt == 1 ? 2 : Rt == 2 ? 4 : 100) : 4;
        int32_t tilt = t == IT_CMP ? ((Rt - 15) * EONE) / 15 : 0, env = e->env;
        for (int i = 0; i < n; i++) {
            int32_t a = eabs(L[i]), b = eabs(R[i]);
            if (b > a) a = b;
            env = a > env ? a - (int32_t)(((int64_t)(a - env) * att) >> 31) : (int32_t)(((int64_t)env * rel) >> 31);
            if (env > thr) {
                int32_t over = env - thr, target = thr + (over * num) / den;
                int32_t g = (int32_t)((uint32_t)((target / ((env >> 12) | 1)) << 12) << Lv);
                L[i] = emul24(L[i], g); R[i] = emul24(R[i], g);
            } else { L[i] = (int32_t)((uint32_t)L[i] << Lv); R[i] = (int32_t)((uint32_t)R[i] << Lv); }
            if (tilt) { L[i] = etilt(e, 0, L[i], tilt); R[i] = etilt(e, 1, R[i], tilt); }
        }
        e->env = env;
        break; }
    case IT_PHR: {                                                  /* RATE, RESONANCE 0..110, DEPTH 0..65, MIX 0..100 */
        uint32_t inc = erate_inc(e, I) * (uint32_t)n;
        e->lph += inc;
        int32_t m = esin(e->lph), centre = 700;
        int32_t hz = eclamp(centre + emul24(emul24(m, Rt * 258111), centre * 3 / 4), 40, 8000);
        int32_t w = (hz * (105414357 / e->sr)) >> 1;
        int32_t a = emul24(EONE - w, erecip_q24(EONE + w));
        int32_t fbk = C * 122000;
        for (int i = 0; i < n; i++) {
            int32_t x = (L[i] + R[i]) / 2 + emul24(e->st[0][6], fbk), y = x;
            for (int k = 0; k < 4; k++) { int32_t o = emul24(a, y) + e->st[0][k]; e->st[0][k] = y - emul24(a, o); y = o; }
            e->st[0][6] = y;
            y = emul24(y, pc100);
            L[i] = L[i] - y / 2 + y; R[i] = R[i] - y / 2 + y;
        }
        break; }
    case IT_ROT: {                                                  /* rotary speaker: horn (high) and drum (low) */
        /* nor: INTENSITY clockwise = both faster; rEV: horn faster, drum slower. They speed up slowly (~1 s). */
        int32_t up_t = 6000 + I * 4700, lo_t = C ? 54000 - I * 4300 : 5000 + I * 4000;   /* Hz × 10000 / 10: 0,6..6,6 Hz / 0,5..5,6 Hz */
        e->ism[0] += (up_t - e->ism[0]) >> 9; e->ism[1] += (lo_t - e->ism[1]) >> 10;
        uint32_t iu = einc_hz(e, (e->ism[0] * 256) / 10000), il = einc_hz(e, (e->ism[1] * 256) / 10000);
        int32_t sep = Rt * 132104, lowg = pc100;
        for (int i = 0; i < n; i++) {
            e->lph += iu; e->lph2 += il;
            int32_t x = (L[i] + R[i]) / 2;
            int32_t lo = esvf(&e->f[0][0], x, EF_LP), hi = x - lo;
            int32_t su = esin(e->lph), cu = esin(e->lph + 0x40000000u), sl = esin(e->lph2);
            uint32_t w = e->cw;                                       /* horn: Doppler shift (0.5..1.5 ms) */
            e_cl[0][w & (ECL - 1)] = hi;
            int32_t dq = (int32_t)((e->sr * 256) / 1000) + emul24(cu, (e->sr * 128) / 1000);
            uint32_t di = (uint32_t)dq >> 8, fr = (uint32_t)dq & 255u;
            int32_t a = di < e->cfill ? e_cl[0][(w - di) & (ECL - 1)] : 0, b = di + 1 < e->cfill ? e_cl[0][(w - di - 1) & (ECL - 1)] : 0;
            int32_t h = a + (((b - a) >> 8) * (int32_t)fr);
            e->cw = w + 1; if (e->cfill < ECL) e->cfill++;
            h = emul24(h, EONE - (EONE / 4) + emul24(su, EONE / 4));   /* louder when the horn points at you */
            int32_t l2 = emul24(lo, emul24(lowg, EONE - EONE / 6 + emul24(sl, EONE / 6)));
            int32_t ph = emul24(su, sep) / 2, pl = emul24(sl, sep) / 4;
            L[i] = emul24(h, EONE / 2 - ph) * 2 + emul24(l2, EONE / 2 - pl) * 2;
            R[i] = emul24(h, EONE / 2 + ph) * 2 + emul24(l2, EONE / 2 + pl) * 2;
        }
        break; }
    case IT_HCH: case IT_TCH: case IT_SPD: case IT_FLG: case IT_SFL: case IT_SFS: {
        ModDly m = { 0, 0, 0, 0, 0, 0, EONE / 2, EONE / 2, eonepole(e, 180), 1, 0 };
        int32_t trem[2], *tp = NULL;
        switch (t) {
        case IT_HCH:                                                /* six phases: 3 taps per side, 60 degrees apart */
            m.inc = erate_inc(e, Rt); m.chph = 0x2AAAAAAAu; m.base = (e->sr * 8) / 1000; m.depth = (Lv * e->sr) / 25400;
            m.dev = C - 20; m.taps = 3; m.wet = (I * 132104); m.dry = EONE - m.wet / 2;
            break;
        case IT_TCH:
            m.inc = erate_inc(e, Rt); m.chph = 0x40000000u; m.base = (e->sr * 7) / 1000; m.depth = (Lv * e->sr) / 25400;
            { uint32_t off = (uint32_t)C * 23860929u;               /* left and right COLOR × 2 degrees apart */
              trem[0] = EONE - (esin(e->lph2) / 2 + EONE / 2) / 3; trem[1] = EONE - (esin(e->lph2 + off) / 2 + EONE / 2) / 3; tp = trem;
              e->lph2 += erate_inc(e, I) * (uint32_t)n; }
            break;
        case IT_SPD:                                                /* two phases against each other: no audible beating */
            m.inc = erate_inc(e, I); m.chph = (uint32_t)C * 23860929u; m.base = (e->sr * 3) / 1000; m.depth = (Rt * e->sr) / 50800;
            m.taps = 2; m.wet = pc100; m.dry = EONE - pc100 / 2;
            break;
        default: {                                                  /* flangers */
            m.chph = (uint32_t)C * 23860929u; m.base = 4 + e->sr / 2000; m.fb = ins_fb98(Lv) * 9 / 10; m.wet = m.dry = EONE / 2; m.hp = 0;
            if (t == IT_FLG) { m.inc = erate_inc(e, I); m.depth = (Rt * e->sr) / 50800; }
            else {
                uint32_t sinc;
                m.inc = erate_inc(e, Rt); m.depth = (C * e->sr) / 50800; m.chph = 0x2AAAAAAAu; m.step = 1;
                sinc = t == IT_SFS ? 0xFFFFFFFFu / (uint32_t)note_samples(e, I, tempo) : erate_inc(e, I) * 4u;
                if (e->lph2 + sinc * (uint32_t)n < e->lph2) { e->st[1][6] = e->st[1][7]; e->st[1][7] = (int32_t)e->lph; e->st[0][6] = 0; }   /* new step: hold the LFO position */
                e->lph2 += sinc * (uint32_t)n;
            }
            break; }
        }
        moddly(e, L, R, n, &m, tp);
        break; }
    case IT_RNG: {                                                  /* FREQUENCY, POLARITY (UP/dWn), SENS (louder = higher/lower), BALANCE */
        int32_t f0 = ehz_exp(I, 20, 700);
        for (int i = 0; i < n; i++) {
            int32_t a = eabs(L[i]) + eabs(R[i]);
            e->env += (a - e->env) >> 7;
            int32_t mod = emul24(e->env, Rt * 132104 * 2);             /* up to ×2 */
            int32_t f = C ? emul24(f0, EONE - (mod > EONE * 3 / 4 ? EONE * 3 / 4 : mod)) : f0 + emul24(f0, mod);
            e->lph += einc_hz(e, f);
            int32_t s = esin(e->lph);
            for (int c = 0; c < 2; c++) { int32_t x = ch[c][i]; ch[c][i] = x + emul24(emul24(x, s) - x, pc100); }
        }
        break; }
    case IT_LOF: case IT_LON: {      /* COLOR = lofi type 1..9; LEVEL = Post Gain. LOFI: cutoff + filter after it. LOFI NOISE: noise + noise type */
        int deg = eclamp(C, 1, 9), hold = deg, bits = 17 - deg;
        uint32_t mask = ~((1u << (25 - bits)) - 1u);
        int ft = t == IT_LOF ? Rt : 0;                              /* 0 off, 1 low-pass, 2 high-pass */
        int32_t a = eonepole(e, 200 + I * 61);
        int32_t noise = t == IT_LON ? I * 6000 : 0;
        int32_t nlp = eonepole(e, Rt == 0 ? 1500 : Rt == 1 ? 3500 : Rt == 2 ? 7000 : 12000);   /* LP, EP, SP, rnd: record noise */
        for (int i = 0; i < n; i++) {
            if (e->holdn <= 0) { e->hold[0] = L[i]; e->hold[1] = R[i]; e->holdn = hold; }
            if (noise) {
                int32_t a2 = eabs(L[i]) + eabs(R[i]); a2 = a2 > EONE ? EONE : a2;
                e->env += (a2 - e->env) >> (a2 > e->env ? 6 : 12);
                if (e->env < 64) e->env = 0;
            }
            e->holdn--;
            int32_t nz = 0;
            if (noise) {                                            /* noise with a tick now and then (scratch) */
                int32_t r = (int32_t)exr(&e->rnd) >> 7;
                if (Rt < 3 && (exr(&e->rnd) & 4095u) == 0) r *= 3;   /* (rnd: without scratches) */
                e->st[0][2] += emul24(nlp, r - e->st[0][2]);
                nz = emul24(emul24(e->st[0][2], noise), e->env);
            }
            for (int c = 0; c < 2; c++) {
                int32_t x = (int32_t)((uint32_t)e->hold[c] & mask) + nz;
                e->st[c][0] += emul24(a, x - e->st[c][0]);
                if (ft == 1) x = e->st[c][0]; else if (ft == 2) x = x - e->st[c][0];
                ch[c][i] = x * (1 << Lv);
            }
        }
        break; }
    case IT_SLI: case IT_SLS: case IT_TRM: case IT_TRS: case IT_APN: case IT_APS: {
        int sync = n434_insfx_sync(t), slicer = t == IT_SLI || t == IT_SLS, pan = t == IT_APN || t == IT_APS;
        uint32_t inc = sync ? 0xFFFFFFFFu / (uint32_t)note_samples(e, I, tempo) : erate_inc(e, I) * (slicer ? 8u : 1u);   /* slicer: 8 steps a round; sync: one step per note value */
        int32_t depth = slicer ? EONE : Rt * 132104, tilt = slicer ? 0 : ((Lv - 15) * EONE) / 15;
        int32_t sm = slicer ? 20000 + Lv * 2500 : 190000;           /* SLICER: LEVEL = how fast the volume changes (~10..0.4 ms); otherwise ~2 ms */
        uint32_t pat = SLICE_PAT[eclamp(C, 1, 38) - 1] | 1u;          /* (the first step always sounds: on the beat) */
        for (int i = 0; i < n; i++) {
            e->lph += inc;
            int32_t tl, tr;
            if (slicer) {                                           /* 16 steps; SHUFFLE: even steps later */
                if (e->lph < inc) e->st[0][7] = (e->st[0][7] + 1) & 15;
                int st = e->st[0][7];
                int late = (st & 1) && (e->lph >> 24) < (uint32_t)Rt;   /* (up to halfway the step) */
                int on = !late && ((pat >> st) & 1);
                tl = tr = on ? EONE : 0;
            } else {
                uint32_t ph = e->lph;
                int32_t s;
                switch (C) {                                        /* tri, SqU, Sin, SW1, SW2 */
                case 0:  s = (int32_t)(ph >> 7); s = (s < EONE * 2 ? s : EONE * 4 - s) - EONE; break;   /* driehoek */
                case 1:  s = ph < 0x80000000u ? EONE : -EONE; break;
                case 3:  s = (int32_t)(ph >> 7) - EONE; break;
                case 4:  s = EONE - (int32_t)(ph >> 7); break;
                default: s = esin(ph); break;
                }
                if (pan) { int32_t q = emul24(s, depth); tl = EONE - (q > 0 ? q : 0); tr = EONE + (q < 0 ? q : 0); }
                else tl = tr = EONE - emul24(s / 2 + EONE / 2, depth);
            }
            e->st[0][0] += emul24(tl - e->st[0][0], sm);            /* smooth: no click */
            e->st[1][0] += emul24(tr - e->st[1][0], sm);
            L[i] = emul24(L[i], e->st[0][0]); R[i] = emul24(R[i], e->st[1][0]);
            if (tilt) { L[i] = etilt(e, 0, L[i], tilt); R[i] = etilt(e, 1, R[i], tilt); }
        }
        break; }
    case IT_PS: case IT_FPS: {      /* PITCH (-12..+12), MODE Fin/Coa, PRE DELAY 0..350 ms; PS: BALANCE, FBK PITCH: FEEDBACK */
        int32_t pre = (Rt * 350 / 127) * (e->sr / 1000) + 4;
        int32_t ra = semis_q16(I, C, 1), rb = semis_q16(I, C, -1);
        int32_t fb = t == IT_FPS ? ins_fb98(Lv) * 9 / 10 : 0;
        for (int i = 0; i < n; i++) {
            uint32_t w = e->iw;
            int32_t a = pshift(e, 0, w, pre, ra), b = t == IT_PS ? pshift(e, 1, w, pre, rb) : a;
            int32_t x = (L[i] + R[i]) / 2;
            e_idl[w] = i16(x + emul24(a, fb));
            e->iw = iwrap(w + 1); if (e->ifill < IDL) e->ifill++;
            if (t == IT_PS) {                                       /* voice A more left, B more right */
                int32_t wa = emul24(a, pc100), wb = emul24(b, pc100), dry = EONE - pc100 / 2;
                L[i] = emul24(L[i], dry) + wa - wb / 3; R[i] = emul24(R[i], dry) + wb - wa / 3;
            } else { L[i] = L[i] - L[i] / 4 + a / 2; R[i] = R[i] - R[i] / 4 + a / 2; }
        }
        break; }
    case IT_DLY: case IT_DLS: case IT_LDL: case IT_LDS: case IT_RDL: {
        int stereo = t == IT_DLY || t == IT_DLS;
        uint32_t len = stereo ? IDL / 2 : IDL;
        int32_t target = n434_insfx_sync(t) ? note_samples(e, I, tempo)
                       : t == IT_DLY ? (I * 240 / 127) * (e->sr / 1000) : (I * 480 / 127) * (e->sr / 1000);
        target = eclamp(target, 1, (int32_t)len - 4);
        if (!e->ism[0]) e->ism[0] = target << 8;
        int32_t fb = ins_fb98(Rt), hf = e->st[0][4], wet = pc100, dry = EONE - pc100 / 2;
        for (int i = 0; i < n; i++) {
            /* RESO DELAY: the time glides (the pitch changes along); the others: a soft transition when you turn */
            e->ism[0] += ((target << 8) - e->ism[0]) >> (t == IT_RDL ? 12 : 9);
            uint32_t w = e->iw;
            if (stereo) {
                for (int c = 0; c < 2; c++) {
                    int32_t y = iread(e, (uint32_t)c * len, len, w, e->ism[0]);
                    e->st[c][1] += emul24(hf, y - e->st[c][1]);
                    e_idl[c * len + w] = i16(ch[c][i] + emul24(e->st[c][1], fb));
                    ch[c][i] = emul24(ch[c][i], dry) + emul24(y, wet);
                }
            } else {                                                /* mono echo, in both channels */
                int32_t y = iread(e, 0, len, w, e->ism[0]);
                e->st[0][1] += emul24(hf, y - e->st[0][1]);
                e_idl[w] = i16((L[i] + R[i]) / 2 + emul24(e->st[0][1], fb));
                L[i] = emul24(L[i], dry) + emul24(y, wet); R[i] = emul24(R[i], dry) + emul24(y, wet);
            }
            e->iw = w + 1 >= len ? 0 : w + 1; if (e->ifill < len) e->ifill++;
        }
        break; }
    case IT_REV: case IT_GRV: {     /* BALANCE, TYPE, PRE DELAY, TIME (reverb) / GATE (gated) - 4 combs + 2 allpasses in e_idl */
        static const int16_t CL[4] = { 1116, 1188, 1277, 1356 }, AL[2] = { 225, 341 };
        int size = verb_size(t, C);
        int32_t pre = eclamp(Rt * (e->sr / 1000) + 1, 1, 4790);
        int32_t g = t == IT_REV ? 11744051 + Lv * 30000 : 13421773;  /* 0,70..0,93 */
        int32_t damp = t == IT_REV && C >= 2 ? 3355443 : 6710886;    /* SG: helderder */
        int32_t wet = (I * 132104), dry = EONE - wet / 2;
        int32_t glen = (10 + Lv * 5) * (e->sr / 1000), ginv = EONE / (glen + 1);   /* poorttijd 10..500 ms */
        uint32_t base = 4800, off[7];                                 /* pre-delay up to 100 ms (4410 at 44.1 kHz) */
        off[0] = base;
        for (int k = 0; k < 4; k++) off[k + 1] = off[k] + (uint32_t)(CL[k] * size / 1000);
        off[5] = off[4] + AL[0]; off[6] = off[5] + AL[1];
        for (int i = 0; i < n; i++) {
            uint32_t w = e->iw;
            int32_t x = (L[i] + R[i]) / 2;
            e_idl[w] = i16(x);                                       /* pre-delay: the first 4800 samples */
            int32_t rp = (int32_t)w - pre; if (rp < 0) rp += (int32_t)base;
            int32_t in = e->ifill > (uint32_t)pre ? e_idl[rp] * 1024 : 0;
            if (t == IT_GRV) {                                      /* gate: open at a strike, closed after GATE (10..500 ms) */
                int32_t a = eabs(x);
                if (a > e->env + e->env / 2 && a > EONE / 64) e->ism[1] = glen;
                e->env += (a - e->env) >> 8;
                if (e->ism[1] > 0) e->ism[1]--;
            }
            int32_t acc = 0;
            for (int k = 0; k < 4; k++) {
                uint32_t L0 = off[k], len = off[k + 1] - off[k];
                if (e->ipos[k] >= len) e->ipos[k] = 0;                    /* (after a change of TYPE the comb can be shorter) */
                uint32_t pos = L0 + e->ipos[k];
                int32_t y = e->ifill >= len ? e_idl[pos] * 1024 : 0;  /* (not written yet: what the last effect left there) */
                e->ism[2 + k] += emul24(damp, y - e->ism[2 + k]);
                e_idl[pos] = i16(in + emul24(e->ism[2 + k], g));
                if (++e->ipos[k] >= len) e->ipos[k] = 0;
                acc += y;
            }
            acc /= 4;
            for (int k = 0; k < 2; k++) {
                uint32_t L0 = off[5 + k - 1], len = off[5 + k] - off[5 + k - 1];
                if (e->ipos[4 + k] >= len) e->ipos[4 + k] = 0;
                uint32_t pos = L0 + e->ipos[4 + k];
                int32_t b = e->ifill >= len ? e_idl[pos] * 1024 : 0, v = acc + emul24(b, EONE / 2);
                e_idl[pos] = i16(v);
                acc = b - emul24(v, EONE / 2);
                if (++e->ipos[4 + k] >= len) e->ipos[4 + k] = 0;
            }
            int32_t yl = acc, yr = emul24(acc, EONE - EONE / 8) + emul24(e->ism[3], EONE / 8);
            if (t == IT_GRV) {
                int32_t gate = e->ism[1] > 0 ? EONE : 0;
                e->ism[6] += emul24(gate - e->ism[6], 30000);
                if (C == 1) e->ism[6] = e->ism[1] > 0 ? EONE - e->ism[1] * ginv : e->ism[6];   /* rEV: swells, then closes */
                yl = emul24(yl, e->ism[6]); yr = emul24(yr, e->ism[6]);
                if (C >= 2) {                                       /* SW1/SW2: the reverb moves from right to left (or the other way) */
                    int32_t pp = e->ism[1] > 0 ? EONE - e->ism[1] * ginv : EONE;
                    if (C == 3) pp = EONE - pp;
                    int32_t m = (yl + yr) / 2; yl = emul24(m, pp) * 3 / 2; yr = emul24(m, EONE - pp) * 3 / 2;
                }
            }
            L[i] = emul24(L[i], dry) + emul24(yl, wet);
            R[i] = emul24(R[i], dry) + emul24(yr, wet);
            e->iw = w + 1 >= base ? 0 : w + 1; if (e->ifill < IDL) e->ifill++;
        }
        break; }
    default: break;
    }
}

/* ---------------------------------------------------------------- REV/DELAY */
static const int16_t RC_LEN[4] = { 558, 594, 638, 678 }, RA_LEN[2] = { 278, 220 };

N434_AI uint32_t ew(uint32_t i) { return i >= EDL ? i - EDL : i; }   /* (i < 2·EDL) */
N434_AI int16_t e16(int32_t x) { x = (x + 512) >> 10;   /* round, don't truncate: otherwise DC creeps in at high FBK */ return (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }

#define REV_FADE (EONE / 1024)                                      /* per sample: 23 ms */
N434_AI int32_t ramp_up(int32_t *g, int32_t step) { *g = *g + step > EONE ? EONE : *g + step; return *g; }

/* TIME (or L-R, or the tempo of a synced delay) moved: the new place in the delay line fades in over the old one, 23 ms.
 * Jumping there is a click, sliding there bends the pitch. A next move waits until this one is done. */
static void taps_to(N434Effects *e, int32_t a, int32_t b)
{
    if (e->tap_g < EONE) return;
    e->tap[0] = e->tap_to[0]; e->tap[1] = e->tap_to[1];
    if (a == e->tap[0] && b == e->tap[1]) return;
    e->tap_to[0] = a; e->tap_to[1] = b; e->tap_g = 0;
}
N434_AI int32_t tap_at(const N434Effects *e, int c, int32_t d)
{
    return (uint32_t)d <= e->rfill ? e_dl[c][ew(e->dw + EDL - (uint32_t)d)] * 1024 : 0;
}
N434_AI int32_t tap_read(const N434Effects *e, int c)
{
    int32_t y = tap_at(e, c, e->tap_to[c]);
    if (e->tap_g < EONE) { int32_t o = tap_at(e, c, e->tap[c]); y = o + emul24(y - o, e->tap_g); }
    return y;
}
N434_AI int32_t tap_mod(const N434Effects *e, int c, int32_t base, int32_t m)   /* the same, moved by the LFO (depth x m) */
{
    int32_t dq = (base << 8) + (int32_t)(((int64_t)e->tap_dep * m) >> 24), a = tap_at(e, c, dq >> 8), b = tap_at(e, c, (dq >> 8) + 1);
    return a + (((b - a) >> 8) * (dq & 255));
}
static void rev_process(N434Effects *e, int t, int tempo, const int32_t *inL, const int32_t *inR, int32_t *L, int32_t *R, int n)
{
    int elev = e->rev_k[0], time = e->rev_k[1], fbk = e->rev_k[2], lr = e->rev_k[3], hf = e->rev_k[4];
    int fresh = e->rev_new;
    if (fresh) {                                                     /* another type: clear the tails */
        e->rfill = 0;                                               /* (clearing 212 KB in the audio crackles: old counts as silence) */
        memset(e->rlp, 0, sizeof e->rlp); memset(e->dfb, 0, sizeof e->dfb);
        memset(e->hin, 0, sizeof e->hin); memset(e->hout, 0, sizeof e->hout); memset(e->hprev, 0, sizeof e->hprev);
        e->rev_new = 0; e->tap_g = EONE; e->half = 0; e->dw = 0; e->rdcx = e->rdcy = 0;
        memset(e->rf, 0, sizeof e->rf);
        for (int c = 0; c < 2; c++) for (int k = 0; k < 4; k++) esvf_set(e, &e->rf[c][k], 7000, 23726566);   /* 7 kHz, Butterworth (k = 1,41) */
        memset(e->rpos, 0, sizeof e->rpos); memset(e->apos, 0, sizeof e->apos);
        static const int16_t SIZE[3] = { 560, 800, 1024 };
        e->rsize = t < 3 ? SIZE[t] : 1024;
    }
    int32_t wetg = elev * 132104;                                   /* E.LEVEL */
    int32_t damp = hf >= 125 ? EONE : EONE / 20 + (hf * 126000);    /* HF DAMP: 125 = off */

    if (t <= 2) {                                                   /* ---- reverb, at half rate */
        int32_t fb = 11744051 + ((time > 127 ? 127 : time) * 36981);   /* 0,70 .. 0,98 */
        int32_t m[8], y2[2][8], half = e->half;                      /* n <= 16: at most 8 half samples */
        int nm = 0;
        const Mul mdamp = mul_of(damp), mwet = mul_of(wetg);
        const int32_t mfb = HI(fb);
        int32_t sum = e->hin[0], dx = e->rdcx, dy = e->rdcy;
        const int32_t mdc = HI(16681000);
        for (int i = 0; i < n; i++) {
            sum += inL[i] + inR[i];
            if (half) {
                int32_t x = sum >> 3;                                /* (average of 2 samples, 2 channels) × 0.5 */
                dy = x - dx + mul_hi(dy, mdc);                       /* ~20 Hz high-pass: without it the comb filters (up to ×50) blow up */
                dx = x; m[nm++] = dy;                                /* the DC of pulse waves and asymmetric sounds */
                sum = 0;
            }
            half ^= 1;
        }
        e->hin[0] = sum; e->rdcx = dx; e->rdcy = dy;
        for (int c = 0; c < 2; c++) {                                /* per filter through the block in one go (the filters are independent) */
            int32_t *acc = y2[c];
            for (int i = 0; i < nm; i++) acc[i] = 0;
            for (int k = 0; k < 4; k++) {
                uint32_t len = (uint32_t)((RC_LEN[k] + c * 12) * e->rsize) >> 10, pos = e->rpos[c * 4 + k], fill = e->rfill;
                int32_t *line = e_rc[c][k], lp = e->rlp[c * 4 + k];
                if (fill >= len && pos + (uint32_t)nm < len) {   /* nearly always: filled, and not at the end of the line */
                    int32_t *l = line + pos;
                    for (int i = 0; i < nm; i++) {
                        int32_t y = l[i];
                        lp += mul_by(y - lp, mdamp);
                        l[i] = m[i] + mul_hi(lp, mfb);
                        acc[i] += y >> 2;
                    }
                    pos += (uint32_t)nm;
                } else for (int i = 0; i < nm; i++) {
                    int32_t y = fill + (uint32_t)i >= len ? line[pos] : 0;
                    lp += emul24(damp, y - lp);
                    line[pos] = m[i] + emul24(lp, fb);
                    if (++pos >= len) pos = 0;
                    acc[i] += y >> 2;
                }
                e->rpos[c * 4 + k] = pos; e->rlp[c * 4 + k] = lp;
            }
            for (int k = 0; k < 2; k++) {
                uint32_t len = (uint32_t)(RA_LEN[k] + c * 12), pos = e->apos[c * 2 + k], fill = e->rfill;
                int32_t *line = e_ra[c][k];
                if (fill >= len && pos + (uint32_t)nm < len) {
                    int32_t *l = line + pos;
                    for (int i = 0; i < nm; i++) { int32_t b = l[i], a = acc[i]; l[i] = a + b / 2; acc[i] = b - a; }
                    pos += (uint32_t)nm;
                } else for (int i = 0; i < nm; i++) {
                    int32_t b = fill + (uint32_t)i >= len ? line[pos] : 0;
                    line[pos] = acc[i] + b / 2;
                    acc[i] = b - acc[i];
                    if (++pos >= len) pos = 0;
                }
                e->apos[c * 2 + k] = pos;
            }
        }
        e->rfill = e->rfill + (uint32_t)nm > EDL ? EDL : e->rfill + (uint32_t)nm;
        for (int c = 0; c < 2; c++) {                                /* between the last two values */
            int32_t *o = c ? R : L, now = e->hout[c], was = e->hprev[c];
            for (int i = 0, h = e->half, k = 0; i < n; i++, h ^= 1) {
                if (h) { was = now; now = y2[c][k++]; }
                o[i] += mul_by(h ? (was + now) / 2 : now, mwet) * 2;
            }
            e->hout[c] = now; e->hprev[c] = was;
        }
        e->half ^= n & 1;
        return;
    }
    if (t == 9 || t == 8) {                                         /* ---- chorus and mod delay: modulated delay */
        int32_t base = t == 9 ? (eclamp(time, 0, 1000) * e->sr) / 25000 + e->sr / 200 : (eclamp(time, 1, 1000) * (e->sr / 100)) / 10;
        if (base > EDL - 2000) base = EDL - 2000;
        int32_t depth = ((lr * e->sr) / 21000) << 8;                /* up to 6 ms (Q8) */
        if (fresh) { e->tap_to[0] = e->tap_to[1] = base; e->tap_dep = depth; }
        taps_to(e, base, base);
        uint32_t inc = erate_inc(e, hf);
        int32_t fb = t == 8 ? fbk * 167772 : 0;
        const Mul mfb = mul_of(fb), mwet = mul_of(wetg);
        uint32_t w = e->dw, mph = e->mph;
        for (int i = 0; i < n; i++) {
            mph += inc;
            if (e->tap_dep != depth) e->tap_dep += e->tap_dep < depth ? 1 : -1;
            if (e->tap_g < EONE) ramp_up(&e->tap_g, REV_FADE);
            e->dw = w;
            for (int c = 0; c < 2; c++) {
                int32_t m = esin(mph + (c ? 0x80000000u : 0)) / 2 + EONE / 2, y = tap_mod(e, c, e->tap_to[0], m);
                if (e->tap_g < EONE) { int32_t o = tap_mod(e, c, e->tap[0], m); y = o + emul24(y - o, e->tap_g); }
                e_dl[c][w] = e16((c ? inR : inL)[i] + mul_by(y, mfb));
                (c ? R : L)[i] += mul_by(y, mwet);
            }
            w = w + 1 >= EDL ? 0 : w + 1;
            if (e->rfill < EDL) e->rfill++;
        }
        e->dw = w; e->mph = mph;
        return;
    }
    {                                                               /* ---- delays: 3 dLy, 4 dL.S, 5 LdL, 6 Ld.S, 7 PdL */
        int lng = t == 5 || t == 6;
        int32_t d;
        if (t == 4 || t == 6) d = esync_samples(e, eclamp(time * 13 / 1001, 0, 12), tempo);
        else d = (eclamp(time, 1, 1000) * (e->sr / 100)) / (lng ? 5 : 10);   /* ms; long delay: up to 2 s */
        int32_t sh = ((lr - 64) * 50 * (e->sr / 100)) / (64 * 10);  /* L-R SHIFT: -50..+50 ms */
        int32_t dl = d + (sh < 0 ? sh : 0), dr = d + (sh > 0 ? sh : 0);
        if (lng) { dl /= 2; dr /= 2; }                              /* (long: every 2nd sample stored) */
        dl = eclamp(dl, 1, EDL - 2); dr = eclamp(dr, 1, EDL - 2);
        if (fresh) { e->tap_to[0] = dl; e->tap_to[1] = dr; }
        taps_to(e, dl, dr);
        int32_t fb = fbk * 167772;                                  /* FBK 0..98 % */
        const Mul mfb = mul_of(fb), mdamp = mul_of(damp), mwet = mul_of(wetg);
        int32_t xl[16], xr[16];                                     /* (n <= 16) */
        if (lng) {
            for (int i = 0; i < n; i++) { xl[i] = inL[i]; xr[i] = inR[i]; }
            elow(&e->rf[0][0], xl, n); elow(&e->rf[0][1], xl, n);   /* take the high tones out first: otherwise they fold back as grit */
            elow(&e->rf[1][0], xr, n); elow(&e->rf[1][1], xr, n);
        }
        uint32_t w0 = e->dw;
        if (!lng && t != 7 && e->tap_g >= EONE && w0 + (uint32_t)n <= EDL) {   /* nearly always: no TIME on its way; per side through the block */
            int done = 1;
            for (int c = 0; c < 2 && done; c++) {
                int32_t r0 = (int32_t)w0 - e->tap_to[c];
                if (r0 < 0) r0 += EDL;
                if (r0 + n > EDL || e->tap_to[c] < n || (uint32_t)e->tap_to[c] > e->rfill) done = 0;
            }
            if (done) {
                for (int c = 0; c < 2; c++) {
                    int32_t r0 = (int32_t)w0 - e->tap_to[c], lp = e->dfb[c], *o = c ? R : L;
                    const int32_t *in = c ? inR : inL;
                    const int16_t *rd = &e_dl[c][r0 < 0 ? r0 + EDL : r0];
                    int16_t *wr = &e_dl[c][w0];
                    for (int i = 0; i < n; i++) {
                        int32_t y = rd[i] * 1024;
                        lp += mul_by(y - lp, mdamp);
                        wr[i] = e16(in[i] + mul_by(lp, mfb));
                        o[i] += mul_by(y, mwet);
                    }
                    e->dfb[c] = lp;
                }
                w0 += (uint32_t)n; e->dw = w0 >= EDL ? 0 : w0;
                e->rfill = e->rfill + (uint32_t)n > EDL ? EDL : e->rfill + (uint32_t)n;
                return;
            }
        }
        for (int i = 0; i < n; i++) {
            int32_t yl, yr;
            if (e->tap_g < EONE) ramp_up(&e->tap_g, REV_FADE);
            if (lng) {
                e->hin[0] += xl[i]; e->hin[1] += xr[i];
                if (e->half) {
                    uint32_t w = e->dw;
                    int32_t al = tap_read(e, 0);
                    int32_t ar = tap_read(e, 1);
                    e->dfb[0] += mul_by(al - e->dfb[0], mdamp); e->dfb[1] += mul_by(ar - e->dfb[1], mdamp);
                    e_dl[0][w] = e16(e->hin[0] / 2 + mul_by(e->dfb[0], mfb));
                    e_dl[1][w] = e16(e->hin[1] / 2 + mul_by(e->dfb[1], mfb));
                    e->hin[0] = e->hin[1] = 0;
                    e->hprev[0] = e->hout[0]; e->hprev[1] = e->hout[1]; e->hout[0] = al; e->hout[1] = ar;
                    e->dw = w + 1 >= EDL ? 0 : w + 1;
                    if (e->rfill < EDL) e->rfill++;
                }
                e->half ^= 1;
                yl = e->half ? e->hout[0] : (e->hprev[0] + e->hout[0]) / 2;
                yr = e->half ? e->hout[1] : (e->hprev[1] + e->hout[1]) / 2;
            } else {
                uint32_t w = e->dw;
                yl = tap_read(e, 0);
                yr = tap_read(e, 1);
                e->dfb[0] += mul_by(yl - e->dfb[0], mdamp); e->dfb[1] += mul_by(yr - e->dfb[1], mdamp);
                if (t == 7) {                                       /* pan delay: back and forth between left and right */
                    e_dl[0][w] = e16((inL[i] + inR[i]) / 2 + mul_by(e->dfb[1], mfb));
                    e_dl[1][w] = e16(emul24(e->dfb[0], fb > 0 ? EONE : 0));
                } else {
                    e_dl[0][w] = e16(inL[i] + mul_by(e->dfb[0], mfb));
                    e_dl[1][w] = e16(inR[i] + mul_by(e->dfb[1], mfb));
                }
                e->dw = w + 1 >= EDL ? 0 : w + 1;
                if (e->rfill < EDL) e->rfill++;
            }
            xl[i] = yl; xr[i] = yr;
        }
        if (lng) {                                                  /* and the mirror images of the doubling */
            elow(&e->rf[0][2], xl, n); elow(&e->rf[0][3], xl, n);
            elow(&e->rf[1][2], xr, n); elow(&e->rf[1][3], xr, n);
        }
        for (int i = 0; i < n; i++) { L[i] += mul_by(xl[i], mwet); R[i] += mul_by(xr[i], mwet); }
    }
}

/* ---------------------------------------------------------------- samen */
/* Another type, or ON/OFF, while something sounds: the old effect fades out first (with its own knobs), then the new one
 * fades in. Otherwise the output, and what is still in the delay lines, stops halfway a wave: a click. */
#define INS_FADE (EONE / 512)                                       /* per sample: 12 ms */
static int quiet(const int32_t *L, const int32_t *R, int n)
{
    for (int i = 0; i < n; i++) if ((uint32_t)(L[i] + 2048) > 4096u || (uint32_t)(R[i] + 2048) > 4096u) return 0;   /* -78 dB */
    return 1;
}

static void ins_fade(N434Effects *e, int out, int tempo, int32_t *L, int32_t *R, int n)
{
    int32_t dl[16], dr[16], g = e->ins_g;
    for (int i = 0; i < n; i++) {
        int32_t in = out ? e->ins_in : ramp_up(&e->ins_in, INS_FADE);
        dl[i] = L[i]; dr[i] = R[i];
        L[i] = emul24(L[i], in); R[i] = emul24(R[i], in);
    }
    ins_process(e, e->ins_type, tempo, L, R, n);
    if (out && quiet(L, R, n) && quiet(dl, dr, n)) { e->ins_g = 0; return; }   /* nothing to hear: no need to wait */
    for (int i = 0; i < n; i++) {
        if (out) g = g > INS_FADE ? g - INS_FADE : 0;
        else ramp_up(&g, INS_FADE);
        L[i] = dl[i] + emul24(L[i] - dl[i], g); R[i] = dr[i] + emul24(R[i] - dr[i], g);
    }
    e->ins_g = g;
}

/* a track to REV/DELAY: L and R x send (which moves by dsend per sample) added to sl and sr */
void n434_effects_send(const int32_t *L, const int32_t *R, int32_t *sl, int32_t *sr, int32_t send, int32_t dsend, int n)
{
    const Mul m = mul_of(send);                                     /* (above 1.0 it isn't used: LEVEL above 100) */
    if (dsend || send > EONE) for (int i = 0; i < n; i++) { send += dsend; sl[i] += emul24(L[i], send); sr[i] += emul24(R[i], send); }
    else if (send) for (int i = 0; i < n; i++) { sl[i] += mul_by(L[i], m); sr[i] += mul_by(R[i], m); }
}

/* INS-FX in place (at most 16 frames); what goes to REV/DELAY is added to sl/sr (send in Q24; serial: after the effect).
 * The send moves by dsend per sample. */
void n434_effects_insert(N434Effects *e, const N434Patch *p, int32_t *L, int32_t *R, int32_t *sl, int32_t *sr, int32_t send, int32_t dsend, int n)
{
    int t = p->v[P_INS_TYPE], series = p->v[P_INS_SERIES] == 0, out, len;
    if (!p->v[P_INSFX_SW] || !n434_insfx_supported(t)) t = -1;
    len = t == IT_REV && t == e->ins_type && verb_size(t, rawv(p, P_INS_INT + 1, INSK[t][1].max)) != verb_size(t, e->ins_k[1]);   /* other combs: start again too */
    if (!series) n434_effects_send(L, R, sl, sr, send, dsend, n);
    if ((t != e->ins_type || len) && (e->ins_type < 0 || !e->ins_g)) {   /* the old one is gone: start the new one */
        len = 0;
        if (e->ins_type >= 0) e->ins_type = -1;
        if (t >= 0) { e->ins_g = e->ins_in = quiet(L, R, n) ? EONE : 0; e->ins_new = 1; e->ins_type = t; }
    }
    out = t != e->ins_type || len;
    if (e->ins_type >= 0) {
        if (!out) for (int k = 0; k < 4; k++) e->ins_k[k] = rawv(p, P_INS_INT + k, k ? INSK[t][k].max : 127);
        if (out || e->ins_g < EONE || e->ins_in < EONE) ins_fade(e, out, p->v[P_TEMPO], L, R, n);
        else ins_process(e, t, p->v[P_TEMPO], L, R, n);
    }
    if (series) n434_effects_send(L, R, sl, sr, send, dsend, n);
}

static void rev_fade(N434Effects *e, int out, int tempo, const int32_t *sl, const int32_t *sr, int32_t *L, int32_t *R, int n)
{
    int32_t wl[16], wr[16], il[16] = { 0 }, ir[16] = { 0 }, g = e->rev_g;
    for (int i = 0; i < n; i++) {
        int32_t in = out ? e->rev_in : ramp_up(&e->rev_in, REV_FADE);
        wl[i] = wr[i] = 0;
        il[i] = emul24(sl[i], in); ir[i] = emul24(sr[i], in);
    }
    rev_process(e, e->rev_type, tempo, il, ir, wl, wr, n);
    if (out && quiet(wl, wr, n) && quiet(il, ir, n)) g = 0;
    for (int i = 0; i < n; i++) {
        if (out) g = g > REV_FADE ? g - REV_FADE : 0;
        else ramp_up(&g, REV_FADE);
        L[i] += emul24(wl[i], g); R[i] += emul24(wr[i], g);
    }
    e->rev_g = g;
}
/* REV/DELAY on the collected send, added to L and R (at most 16 frames) */
void n434_effects_reverb(N434Effects *e, const N434Patch *p, int on, const int32_t *sl, const int32_t *sr, int32_t *L, int32_t *R, int n)
{
    int t = p->v[P_REV_TYPE], out;
    if (!on || t > 9) t = -1;
    if (t != e->rev_type && (e->rev_type < 0 || !e->rev_g)) {
        if (e->rev_type >= 0) e->rev_type = -1;
        if (t >= 0) { e->rev_in = quiet(sl, sr, n) ? EONE : 0; e->rev_g = EONE; e->rev_new = 1; e->rev_type = t; }
    }
    out = t != e->rev_type;
    if (e->rev_type < 0) return;
    if (!out) {
        static const int16_t MAX[5] = { 127, 1000, 98, 127, 125 };
        static const uint8_t ID[5] = { P_REV_LEVEL, P_REV_TIME, P_REV_FBK, P_REV_LR, P_REV_HF };
        for (int k = 0; k < 5; k++) e->rev_k[k] = (int16_t)rawv(p, ID[k], MAX[k]);
    }
    if (out || e->rev_g < EONE || e->rev_in < EONE) rev_fade(e, out, p->v[P_TEMPO], sl, sr, L, R, n);
    else rev_process(e, t, p->v[P_TEMPO], sl, sr, L, R, n);
}
void n434_effects_process(N434Effects *e, const N434Patch *p, int32_t *L, int32_t *R, int frames)
{
    for (int pos = 0; pos < frames; pos += 16) {
        int n = frames - pos < 16 ? frames - pos : 16;
        int32_t sl[16] = { 0 }, sr[16] = { 0 };
        n434_effects_insert(e, p, L + pos, R + pos, sl, sr, p->v[P_REV_SEND] * 132104, 0, n);
        n434_effects_reverb(e, p, p->v[P_REV_SW], sl, sr, L + pos, R + pos, n);
    }
}

/* note value for the screen (sync types) */
const char *n434_sync_name(int time_raw) { return SYNC_NAMES[eclamp(time_raw * 13 / 1001, 0, 12)]; }
