/* n434_drums.c - drum sounds by synthesis (see n434_drums.h). Own code; no samples. */
#ifndef N434_FIRMWARE
#include <string.h>
#endif
#include "n434_drums.h"
#include "n434_tables.h"
#include "n434_mul.h"

/* names of our own (d...): in the firmware all is in one translation unit with n434_fx.c */
#define DONE (1 << 24)
#define DSIL 16384                  /* -60 dB: below this a hit is over */
static inline int32_t dmul24(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 24); }
static inline int32_t dmul31(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 31); }
static inline int32_t dclamp(int32_t x, int32_t lo, int32_t hi) { return x < lo ? lo : x > hi ? hi : x; }

static inline int32_t dsin(uint32_t p)
{
    uint32_t i = p >> 22, w = (p >> 14) & 255;
    int32_t a = n434_sin_tab[i], b = n434_sin_tab[i + 1];
    return a + (((b - a) * (int32_t)w) >> 8);
}

/* 2^(l/65536) in Q30, for l from -30 to +1 octave */
static uint32_t dexp2_q30(int32_t l)
{
    int32_t n = l >> 16;
    uint32_t f = (uint32_t)l & 0xFFFFu, i = f >> 8, w = f & 255u;
    uint32_t m = n434_exp2_tab[i] + (((n434_exp2_tab[i + 1] - n434_exp2_tab[i]) * w) >> 8);   /* Q30, 1..2 */
    if (n >= 1) return m >= 0x80000000u ? 0xFFFFFFFFu : m << 1;
    if (n == 0) return m;
    if (n < -30) return 0;
    return m >> (-n);
}

/* decay per sample for time constant tau (in tenths of ms), Q31: e^(-1/T) ≈ 1 - 1/T + 1/(2T²) */
static int32_t dk_tau(const N434Drums *d, int32_t tau_01ms)
{
    uint32_t T = (uint32_t)(tau_01ms * (d->sr / 100)) / 100u;      /* samples (32-bit arithmetic only) */
    if (T < 4u) T = 4u;
    uint32_t a = 0x80000000u / T, b = (0x40000000u / T) / T;
    uint32_t k = 0x80000000u - a + b;
    return k >= 0x80000000u ? 0x7FFFFFFF : (int32_t)k;
}

static int32_t dk16(int32_t k) { for (int i = 0; i < 4; i++) k = dmul31(k, k); return k; }   /* k^16 */

/* pitch: Hz (Q8) -> phase step */
static uint32_t dinc(const N434Drums *d, int32_t hz_q8)
{
    uint32_t ksr = 0xFFFFFFFFu / (uint32_t)d->sr;                   /* 2^32 / sr */
    if (hz_q8 > (int32_t)((uint32_t)d->sr * 115u)) hz_q8 = (int32_t)((uint32_t)d->sr * 115u);   /* < 0,45 sr */
    return (uint32_t)(((uint64_t)(uint32_t)hz_q8 * ksr) >> 8);
}

/* 2^(semitones/12) in Q16 */
static int32_t dsemi_q16(int32_t semis) { return (int32_t)(dexp2_q30((semis * 65536) / 12) >> 14); }
/* 2^((v-64)/32) in Q16: 64 = ×1, 0 = ×1/4, 127 = ×~4 */
static int32_t dscale_q16(int v) { return (int32_t)(dexp2_q30(((v - 64) * 65536) / 32) >> 14); }

/* ---- TPT filter (a copy of our own, with coefficients once per hit) */
static int32_t drecip_q24(int32_t den)                              /* 1/den, den in Q24 >= 1.0 */
{
    uint32_t d16 = (uint32_t)den >> 8;
    if (d16 < 65536u) d16 = 65536u;
    uint32_t q = 0x7FFFFFFFu / d16, r = 0x7FFFFFFFu % d16;
    return (int32_t)((q << 9) + ((r << 9) / d16));
}
static void dsvf_set(const N434Drums *d, N434DrumSvf *f, int32_t hz, int32_t k_q24)
{
    uint32_t p = dinc(d, hz << 8) >> 1;                             /* phase of pi·fc/sr */
    int32_t s = dsin(p), c = dsin(p + 0x40000000u);
    if (c < 600000) c = 600000;
    int32_t g = (int32_t)((((uint32_t)s << 6) / ((uint32_t)c >> 10)) << 8);   /* tan, Q24 */
    f->a1 = drecip_q24(DONE + dmul24(g, g + k_q24));
    f->a2 = dmul24(g, f->a1);
    f->a3 = dmul24(g, f->a2);
    f->k = k_q24;
    f->ic1 = f->ic2 = 0;
}
/* x * a for an envelope a that moves per sample (0..1, given as a << 6); x is below 32.0 here */
#define ENV6(a) ((a) * 64)
static inline int32_t dmulenv(int32_t x, int32_t a6) { return mulh(x * 4, a6); }
enum { FL_NONE, FL_LP, FL_BP, FL_HP };
static inline int32_t dsvf(MulSvf *f, Mul k, int32_t x, int type)   /* (k: 1.0 at most) */
{
    int32_t v1, v2 = msvf(f, x, &v1);
    if (type == FL_LP) return v2;
    if (type == FL_BP) return mul_by(v1, k);
    return x - mul_by(v1, k) - v2;
}

static inline uint32_t dxr(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
static inline int32_t dnoise(uint32_t *s) { return (int32_t)dxr(s) >> 7; }

/* ---- the models: each sets up a voice; four kinds of arithmetic */
enum { KD_TONAL, KD_METAL, KD_CLAP, KD_COW, KD_SHAKE };
typedef struct {
    uint8_t kind;
    int16_t f0, f1;            /* Hz: start and end tone (tonal) or filter frequencies */
    int16_t ptau, atau, ntau;  /* time constants in tenths of ms: pitch, tone, noise */
    int16_t a2tau;             /* second tone (snare A) */
    int16_t f2;                /* second tone / second filter (Hz) */
    uint8_t nfilt;             /* ruisfilter */
    int16_t nhz;               /* noise filter frequency */
    uint8_t gtone, gnoise;     /* mengverhouding (×1/128) */
    uint8_t drive, group;
    uint8_t gain;              /* uitgangsniveau (×1/64) */
} DrumModel;

static const DrumModel MODELS[DM_COUNT] = {
    /*                     kind      f0    f1  ptau  atau  ntau a2tau   f2  nfilt   nhz  gt  gn  dr gr gain */
    [DM_KICKA]   = { KD_TONAL,   115,   50,  200, 4500,   10,    0,    0, FL_HP, 2000, 128,  10, 0, 0, 74 },
    [DM_KICKB]   = { KD_TONAL,   300,   55,   70, 2200,   15,    0,    0, FL_HP, 1800, 128,  40, 1, 0, 64 },
    [DM_KICKC]    = { KD_TONAL,   210,   48,  120, 3500,   12,    0,    0, FL_HP, 1800, 128,  25, 1, 0, 68 },
    [DM_KICKTIGHT] = { KD_TONAL,   200,   62,   50, 1200,    8,    0,    0, FL_HP, 2500, 128,  30, 1, 0, 64 },
    [DM_SNRA]    = { KD_TONAL,   185,  185,    1,  600, 1100,  400,  330, FL_HP, 1800,  88,  70, 0, 0, 60 },
    [DM_SNRB]    = { KD_TONAL,   240,  190,  150,  700, 1700,    0,    0, FL_LP, 8000,  70, 100, 0, 0, 58 },
    [DM_SNRBREAK]  = { KD_TONAL,   260,  210,  100,  900, 1200,    0,    0, FL_BP, 2600,  70,  95, 1, 0, 58 },
    [DM_CLAP]      = { KD_CLAP,   1100,    0,    0,   25,  900,    0,    0, FL_BP, 1100,   0, 128, 0, 0, 74 },
    [DM_RIMA]    = { KD_TONAL,  1700, 1700,    1,   90,   10,  120,  470, FL_HP, 4000, 110,  30, 0, 0, 46 },
    [DM_RIMB]    = { KD_TONAL,  1900, 1900,    1,   70,   15,   90,  560, FL_HP, 5000, 110,  45, 0, 0, 44 },
    [DM_HHCA]    = { KD_METAL,  8000, 6000,    0,  350,    0,    0,    0, FL_NONE,  0,   0,  20, 0, 1, 70 },
    [DM_HHPA]    = { KD_METAL,  8000, 6000,    0,  800,    0,    0,    0, FL_NONE,  0,   0,  20, 0, 1, 62 },
    [DM_HHOA]    = { KD_METAL,  8000, 6000,    0, 3000,    0,    0,    0, FL_NONE,  0,   0,  20, 0, 1, 60 },
    [DM_HHCB]    = { KD_METAL,  9500, 7000,    0,  450,    0,    0,    0, FL_NONE,  0,   0,  70, 0, 1, 66 },
    [DM_HHPB]    = { KD_METAL,  9500, 7000,    0,  900,    0,    0,    0, FL_NONE,  0,   0,  70, 0, 1, 58 },
    [DM_HHOB]    = { KD_METAL,  9500, 7000,    0, 3500,    0,    0,    0, FL_NONE,  0,   0,  70, 0, 1, 56 },
    [DM_TOM]       = { KD_TONAL,   150,  110,  600, 2500,  150,    0,    0, FL_LP, 3000, 128,  15, 0, 0, 66 },
    [DM_COWBELL]   = { KD_COW,     900,    0,    0,  150, 1500,    0,    0, FL_NONE,  0,   0,   0, 0, 0, 60 },
    [DM_CRASH]     = { KD_METAL,  5500, 3000,    0, 9000,    0,    0,    0, FL_NONE,  0,   0,  64, 0, 0, 56 },
    [DM_CRASHREV]  = { KD_METAL,  5500, 3000,    0, 6000,    0,    0,    0, FL_NONE,  0,   0,  64, 0, 0, 50 },
    [DM_RIDE]      = { KD_METAL,  3800, 2000,    0, 12000,   0,    0,    0, FL_NONE,  0,   0,  24, 0, 0, 46 },
    [DM_TAMB]      = { KD_METAL, 10000, 7000,    0, 1200,    0,    0,    0, FL_NONE,  0,   0,  50, 0, 0, 52 },
    [DM_SHAKER]    = { KD_SHAKE,  5500,    0,    0,  500,   80,    0,    0, FL_HP, 5500,   0, 128, 0, 0, 56 },
    [DM_BONGOHI]   = { KD_TONAL,   520,  420,  100,  900,   20,    0,    0, FL_BP, 3000, 128,  15, 0, 0, 58 },
    [DM_BONGOLO]   = { KD_TONAL,   370,  300,  120, 1200,   20,    0,    0, FL_BP, 2500, 128,  15, 0, 0, 60 },
    [DM_BEAT]      = { KD_TONAL,  2500, 2500,    1,  180,   40,    0,    0, FL_BP, 3000, 110,  40, 0, 0, 44 },
    [DM_BLIP]      = { KD_TONAL,  3000, 1500,   30,  350,    1,    0,    0, FL_NONE,  0, 128,   0, 0, 0, 44 },
    [DM_ZAP]       = { KD_TONAL,  3500,   70,  350, 1800,    1,    0,    0, FL_NONE,  0, 128,   0, 0, 0, 48 },
    [DM_ZING]      = { KD_TONAL,   600, 2400,  600, 2000,    1,    0,    0, FL_NONE,  0, 128,   0, 0, 0, 40 },
    [DM_KICKGAB]   = { KD_TONAL,   420,   52,   90, 3200,   15,    0,    0, FL_HP, 1800, 128,  30, 2, 0, 50 },   /* gabber: hard distortion */
};

const char *const n434_drum_model_names[DM_COUNT] = {
    "-", "KICK 808", "KICK 909", "KICK SYN", "KICK TIGHT", "SNARE 808", "SNARE 909", "SNARE BRK",
    "CLAP", "RIM 808", "RIM 909", "CL HH 808", "PD HH 808", "OP HH 808", "CL HH 909", "PD HH 909", "OP HH 909",
    "TOM", "COWBELL", "CRASH", "CRASH REV", "RIDE", "TAMB", "SHAKER", "BONGO HI", "BONGO LO",
    "BEAT", "BLIP", "ZAP", "ZING", "KICK GABBER",
};

/* the six "metal" oscillators of the cymbals (Hz) */
static const int16_t METAL_HZ[6] = { 205, 304, 370, 523, 540, 800 };

void n434_drums_init(N434Drums *d, int32_t sr)
{
    memset(d, 0, sizeof *d);
    d->sr = sr;
    d->rnd = 0x2545F491u;
}


int n434_drums_active(const N434Drums *d)
{
    int n = 0;
    for (int i = 0; i < N434_DRUM_VOICES; i++) n += d->v[i].active;
    return n;
}

void n434_drumset_init(N434DrumSet *s, int kit)
{
    s->kit = (uint8_t)(kit < 0 || kit >= n434_drum_nkits ? 0 : kit);
    s->level = 100;
    for (int i = 0; i < N434_DRUM_N; i++) { s->tone[i].level = 100; s->tone[i].pan = 64; s->tone[i].tune = 64; s->tone[i].decay = 64; s->tone[i].tone = 64; }
}

/* a hit that has to make room (the same drum again, or too many at once) fades out in a few ms next to the new one.
 * Cutting it off gave a click, loud with a long kick on two steps in a row. */
static void dfade(const N434Drums *d, N434DrumVoice *v)
{
    int kind = MODELS[v->model].kind;
    v->note = 0;                                         /* (making room: a next hit doesn't find or count it) */
    if (v->model == DM_CRASHREV) { v->active = 0; return; }   /* (swells instead of dying away) */
    if (kind == KD_CLAP && v->t <= 3 * v->len) v->t = 3 * v->len + 1;
    if (kind == KD_SHAKE && v->t < v->len) v->t = v->len;
    v->ak = v->nk = dk_tau(d, 25);                       /* 2.5 ms */
    v->ak16 = v->nk16 = v->k216 = dk16(v->ak);
}

static N434DrumVoice *dvoice(N434Drums *d, int note, int group)
{
    N434DrumVoice *old = NULL, *best = NULL;
    int n = 0;
    for (int i = 0; i < N434_DRUM_VOICES; i++) {
        N434DrumVoice *v = &d->v[i];
        if (!v->active || !v->note) continue;
        if (group && v->group == group) { v->ak = 0x60000000; v->ak16 = dk16(0x60000000); }   /* same mute group: gone fast */
        if (v->note == note) { dfade(d, v); continue; }
        n++;
        if (!old || v->age < old->age) old = v;
    }
    if (n >= N434_DRUM_SOUND) dfade(d, old);
    for (int i = 0; i < N434_DRUM_VOICES; i++) {         /* a free one, else the oldest that is fading out */
        N434DrumVoice *v = &d->v[i];
        if (!v->active) return v;
        if (!v->note && (!best || v->age < best->age)) best = v;
    }
    return best;
}

void n434_drums_hit(N434Drums *d, const N434DrumSet *set, int note, int vel)
{
    int idx = note - N434_DRUM_LO;
    if (idx < 0 || idx >= N434_DRUM_N || vel <= 0) return;
    const N434DrumInst *in = &n434_drum_kits[set->kit].inst[idx];
    const N434DrumTone *tn = &set->tone[idx];
    if (in->model == DM_NONE || in->model >= DM_COUNT || !tn->level) return;
    const DrumModel *m = &MODELS[in->model];

    N434DrumVoice *v = dvoice(d, note, m->group);
    memset(v, 0, sizeof *v);
    v->active = 1; v->model = in->model; v->note = (uint8_t)note; v->group = m->group;
    v->age = ++d->clock;
    v->rnd = dxr(&d->rnd) | 1u;

    int32_t tm = dsemi_q16(in->tune + (int)tn->tune - 64);            /* pitch ×, Q16 */
    int32_t dm = (int32_t)(((int64_t)dscale_q16(in->decay) * dscale_q16(tn->decay)) >> 16);   /* verval × */
    int toneval = dclamp((int)in->tone + (int)tn->tone - 64, 0, 127);
    int32_t tsc = dscale_q16(toneval);                                 /* tone ×, Q16 */
    #define TM(hz) ((int32_t)(((int64_t)(hz) * 256 * tm) >> 16))       /* Hz -> Q8, transposed */
    #define DT(t)  dclamp((int32_t)(((int64_t)(t) * dm) >> 16), 1, 17000)   /* time constant of 1.7 s at most */

    /* level: velocity × level × setlevel × model; pan */
    int32_t g = (int32_t)(((int64_t)vel * tn->level * set->level) * 8);   /* up to ~2^24 */
    g = (int32_t)(((int64_t)g * m->gain * 11) >> 10);              /* ≈ gain/93: room for the synth */
    int32_t pan = (tn->pan - 64) * 262144;                             /* -1..1 in Q24 */
    pan = dclamp(pan, -DONE, DONE);
    uint32_t pidx = (uint32_t)(pan + DONE) >> 7;
    v->gr = dmul24(dsin(pidx << 12), g);
    v->gl = dmul24(dsin((pidx << 12) + 0x40000000u), g);

    v->mono = v->gl == v->gr;
    v->amp = DONE; v->ak = dk_tau(d, DT(m->atau));
    switch (m->kind) {
    case KD_TONAL: {
        int32_t gt = m->gtone * 131072;                                /* toonniveau, Q24 */
        v->inc[0] = dinc(d, TM(m->f0));
        v->inc_end = dinc(d, TM(m->f1));
        v->pitch = DONE; v->pk16 = dk16(dk_tau(d, m->ptau));
        v->amp = gt;
        if (m->f2) {                                                   /* second tone: half each */
            v->inc[1] = dinc(d, TM(m->f2)); v->k216 = dk16(dk_tau(d, DT(m->a2tau)));
            v->amp = gt / 2; v->amp2 = gt / 2;
        }
        /* tone: kick = click, snare = more noise, others = brighter */
        int32_t gn = (int32_t)(((int64_t)m->gnoise * 131072) * tsc >> 16);
        v->namp = m->gnoise ? dclamp(gn, 0, DONE) : 0; v->nk16 = dk16(dk_tau(d, DT(m->ntau)));
        v->nfilt = m->nfilt;
        if (m->nfilt != FL_NONE) dsvf_set(d, &v->f1, dclamp((int32_t)(((int64_t)m->nhz * tsc) >> 16), 40, 18000), DONE);
        v->drive = m->drive;
        break; }
    case KD_METAL: {
        int32_t f = (int32_t)(((int64_t)TM(64) * 1) >> 6);              /* pitch factor as Q8/64 */
        for (int i = 0; i < 6; i++) { v->inc[i] = dinc(d, (int32_t)(((int64_t)METAL_HZ[i] * f))); v->ph[i] = dxr(&d->rnd); }
        dsvf_set(d, &v->f1, dclamp((int32_t)(((int64_t)m->f0 * tsc) >> 16), 500, 18000), 16777216);   /* BP, k 1 */
        {   /* high-pass with one pole */
            int32_t fc = dclamp((int32_t)(((int64_t)m->f1 * tsc) >> 16), 300, 15000);
            int32_t l = -(fc * (594066 / (d->sr / 100))) / 100;          /* -2 pi fc / (sr ln2), Q16 */
            v->hp_a = DONE - (int32_t)(dexp2_q30(l) >> 6);              /* 1 - e^(-2 pi fc / sr), Q24 */
        }
        v->gnoise = m->gnoise * 131072;
        v->sq = (DONE - v->gnoise) / 6;
        v->ak16 = dk16(v->ak);
        if (in->model == DM_CRASHREV) {
            v->len = (DT(m->atau) * (d->sr / 100)) / 100;
            if (v->len < 64) v->len = 64;
            v->ak = DONE / v->len;                                     /* step of the swell */
            v->amp = 0;
        }
        break; }
    case KD_CLAP:
        dsvf_set(d, &v->f1, dclamp((int32_t)(((int64_t)TM(m->f0) >> 8) * tsc >> 16), 300, 8000), 10066330);   /* k 0,6 */
        v->ak = dk_tau(d, m->atau);
        v->nk = dk_tau(d, DT(m->ntau));
        v->len = (d->sr * 8) / 1000;                                   /* 8 ms between the claps */
        break;
    case KD_COW:
        v->inc[0] = dinc(d, TM(540)); v->inc[1] = dinc(d, TM(800));
        dsvf_set(d, &v->f1, dclamp((int32_t)(((int64_t)TM(m->f0) >> 8) * tsc >> 16), 300, 8000), 13421773);   /* BP k 0,8 */
        v->amp = DONE * 2 / 3; v->ak16 = dk16(v->ak);
        v->namp = DONE / 3; v->nk16 = dk16(dk_tau(d, DT(m->ntau)));
        break;
    case KD_SHAKE:
        dsvf_set(d, &v->f1, dclamp((int32_t)(((int64_t)m->f0 * tsc) >> 16), 1000, 16000), DONE);
        v->amp = 0;
        v->len = (d->sr * 8) / 1000;                                   /* 8 ms aanzet */
        v->ak = DONE / v->len;
        v->nk = dk_tau(d, DT(m->atau));
        break;
    }
    #undef TM
    #undef DT
}

/* let a voice sound for one block. Envelopes and pitch per 16 samples, linear in between. */
static void dvoice_render(N434DrumVoice *v, int32_t *L, int32_t *R, int n)
{
    const DrumModel *m = &MODELS[v->model];
    int32_t buf[16];
    MulSvf fl;                                                        /* (copies: they stay in registers) */
    const Mul fk = mul_of(v->f1.k);
    MSVF_GET(fl, &v->f1, &v->f1);
    if (n > 16) n = 16;
    switch (m->kind) {
    case KD_TONAL: {
        int32_t a = v->amp;
        if (!v->ak16) v->ak16 = dk16(v->ak);
        int32_t ae = dmul31(v->amp, v->ak16);
        int32_t as = (ae - a) / 16;
        int32_t diff = (int32_t)(v->inc[0] - v->inc_end);
        uint32_t inc = v->inc_end + (uint32_t)dmul24(diff, v->pitch);
        int32_t pe = dmul31(v->pitch, v->pk16);
        int32_t is = ((int32_t)(v->inc_end + (uint32_t)dmul24(diff, pe) - inc)) / 16;
        int32_t a2 = v->amp2, a2e = v->amp2 ? dmul31(v->amp2, v->k216) : 0, a2s = (a2e - a2) / 16;
        int32_t na = v->namp, nae = na ? dmul31(na, v->nk16) : 0, nas = (nae - na) / 16;
        int nf = v->nfilt;
        uint32_t p = v->ph[0];
        a = ENV6(a); as = ENV6(as);
        for (int i = 0; i < n; i++) { p += inc; inc += (uint32_t)is; buf[i] = dmulenv(dsin(p), a); a += as; }
        v->ph[0] = p;
        if (a2) {
            p = v->ph[1]; inc = v->inc[1];
            a2 = ENV6(a2); a2s = ENV6(a2s);
            for (int i = 0; i < n; i++) { p += inc; buf[i] += dmulenv(dsin(p), a2); a2 += a2s; }
            v->ph[1] = p;
        }
        if (v->drive) for (int i = 0; i < n; i++) {                   /* soft distortion: x(1.5 - 0.5x²); drive 2 = first ×5 (gabber) */
            int32_t x = buf[i], y = dclamp(v->drive == 2 ? x * 5 : x + x / 2, -DONE, DONE);
            buf[i] = dmul24(y, DONE + DONE / 2 - (dmul24(y, y) >> 1));
        }
        if (na) {
            uint32_t rnd = v->rnd;
            na = ENV6(na); nas = ENV6(nas);
            if (nf == FL_NONE) for (int i = 0; i < n; i++) { buf[i] += dmulenv(dnoise(&rnd), na); na += nas; }
            else for (int i = 0; i < n; i++) { buf[i] += dmulenv(dsvf(&fl, fk, dnoise(&rnd), nf), na); na += nas; }
            v->rnd = rnd;
        }
        v->amp = ae; v->pitch = pe; v->amp2 = a2e; v->namp = nae < DSIL ? 0 : nae;
        if (v->amp < DSIL && v->amp2 < DSIL && !v->namp) v->active = 0;
        break; }
    case KD_METAL: {
        int32_t gn = v->gnoise, sq = v->sq;
        int rev = v->model == DM_CRASHREV;
        int32_t a, ae;
        if (rev) {                                                    /* reversed: swell, then cut off */
            int32_t l0 = v->t * v->ak, l1 = (v->t + 16) * v->ak;
            if (l1 > DONE) l1 = DONE;
            a = dmul24(l0, l0); ae = dmul24(l1, l1);
        } else { a = v->amp; ae = dmul31(a, v->ak16); }
        int32_t as = (ae - a) / 16;
        uint32_t p0 = v->ph[0], p1 = v->ph[1], p2 = v->ph[2], p3 = v->ph[3], p4 = v->ph[4], p5 = v->ph[5], rnd = v->rnd;
        int32_t hs = v->hp_s;
        const uint32_t *const in = v->inc;
        const Mul mgn = mul_of(gn), mhp = mul_of(v->hp_a);
        a = ENV6(a); as = ENV6(as);
        for (int i = 0; i < n; i++) {                                 /* six squares: count how many are below zero */
            p0 += in[0]; p1 += in[1]; p2 += in[2]; p3 += in[3]; p4 += in[4]; p5 += in[5];
            int32_t neg = (int32_t)((p0 >> 31) + (p1 >> 31) + (p2 >> 31) + (p3 >> 31) + (p4 >> 31) + (p5 >> 31));
            int32_t x = (6 - 2 * neg) * sq + mul_by(dnoise(&rnd), mgn);
            x = dsvf(&fl, fk, x, FL_BP);
            hs += mul_by(x - hs, mhp);                                /* high-pass: x minus the lowest part */
            buf[i] = dmulenv(x - hs, a) * 2; a += as;
        }
        v->ph[0] = p0; v->ph[1] = p1; v->ph[2] = p2; v->ph[3] = p3; v->ph[4] = p4; v->ph[5] = p5; v->rnd = rnd; v->hp_s = hs;
        v->t += n;
        v->amp = ae;
        if (rev ? v->t >= v->len : v->amp < DSIL) v->active = 0;
        break; }
    case KD_CLAP:
        for (int i = 0; i < n; i++) {
            if (v->t < 3 * v->len && v->t % v->len == 0) v->amp = DONE;   /* three fast claps */
            if (v->t == 3 * v->len) v->namp = DONE * 3 / 4;               /* then the tail */
            int32_t x = dsvf(&fl, fk, dnoise(&v->rnd), FL_BP);
            buf[i] = dmul24(x, v->amp + v->namp) * 2;
            v->amp = dmul31(v->amp, v->ak);
            v->namp = dmul31(v->namp, v->nk);
            v->t++;
        }
        if (v->t > 3 * v->len && v->namp < DSIL) v->active = 0;
        break;
    case KD_COW: {
        int32_t a = v->amp + v->namp;
        v->amp = dmul31(v->amp, v->ak16); v->namp = dmul31(v->namp, v->nk16);
        int32_t as = (v->amp + v->namp - a) / 16;
        for (int i = 0; i < n; i++) {
            v->ph[0] += v->inc[0]; v->ph[1] += v->inc[1];
            int32_t s = ((int32_t)(v->ph[0] >> 31) ? -DONE / 2 : DONE / 2) + ((int32_t)(v->ph[1] >> 31) ? -DONE / 2 : DONE / 2);
            buf[i] = dmul24(dsvf(&fl, fk, s, FL_BP), a); a += as;      /* gone fast, then a tail */
        }
        if (v->namp < DSIL) v->active = 0;
        break; }
    case KD_SHAKE:
        for (int i = 0; i < n; i++) {
            int32_t a;
            if (v->t < v->len) { a = v->t * v->ak; v->namp = a; }
            else { v->namp = dmul31(v->namp, v->nk); a = v->namp; }
            int32_t x = dsvf(&fl, fk, dnoise(&v->rnd), FL_HP);
            buf[i] = dmul24(x, a);
            v->t++;
        }
        if (v->t > v->len && v->namp < DSIL) v->active = 0;
        break;
    }
    MSVF_PUT(fl, &v->f1);
    const Mul gl = mul_of(v->gl), gr = mul_of(v->gr);
    if (v->mono) for (int i = 0; i < n; i++) { int32_t y = mul_by(buf[i], gl); L[i] += y; R[i] += y; }
    else for (int i = 0; i < n; i++) { L[i] += mul_by(buf[i], gl); R[i] += mul_by(buf[i], gr); }
}

void n434_drums_render(N434Drums *d, int32_t *L, int32_t *R, int frames)
{
    for (int pos = 0; pos < frames; pos += 16) {             /* always per 16 (the envelopes work per 16) */
        int n = frames - pos < 16 ? frames - pos : 16;
        for (int i = 0; i < N434_DRUM_VOICES; i++)
            if (d->v[i].active) dvoice_render(&d->v[i], L + pos, R + pos, n);
    }
}
