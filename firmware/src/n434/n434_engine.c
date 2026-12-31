/*
 * n434_engine.c - sound engine in floating point.
 *
 * Per voice:
 *   OSC1 ─┬─ (ring: OSC1×OSC2) ─┐
 *   OSC2 ─┴─ (sync: OSC1 follows OSC2) ─ balance ─ filter ─ amplifier ─ pan
 *   modulation: filter ADSR, amp ADSR, pitch AD, LFO1, LFO2, Analog Feel
 *
 * Oscillators are band-limited with polyBLEP (one sample of delay,
 * so that sync resets are smoothed properly too). The filter is a
 * "TPT" state-variable filter; 24 dB = two stages in a row.
 *
 * All is float; the firmware uses n434_fx.c.
 */
#include <math.h>
#include <string.h>
#include "n434_engine.h"

#define BLOCK 16                     /* modulation is updated per 16 samples */
#define TWO_PI 6.28318530718f

/* ======================================================================
 * Curves - from knob value to time, frequency and depth.
 * ====================================================================== */

/* Envelope time 0..127 -> seconds (1.5 ms .. ~12 s), exponential. */
static float env_time(float v) { return 0.0015f * powf(10.0f, v / 127.0f * 3.9f); }
/* LFO rate 0..127 -> Hz (0.05 .. ~29 Hz). */
static float lfo_rate(float v) { return 0.05f * powf(2.0f, v / 127.0f * 9.2f); }
/* LFO fade-in 0..127 -> seconds (0 .. 5 s). */
static float lfo_fade(float v) { float x = v / 127.0f; return 5.0f * x * x; }
/* Portamento 0..127 -> seconds. */
static float porta_time(float v) { return v <= 0 ? 0.0f : 0.002f * powf(10.0f, v / 127.0f * 3.3f); }
/* Cutoff 0..127 -> octaves above 20 Hz (127 = ~20 kHz). */
static float cutoff_oct(float v) { return v / 127.0f * 10.0f; }
/* Bipolar knob (raw 1..127, middle 64) -> -1..+1. */
static float bip(int raw) { float d = (float)(raw - 64) / 63.0f; return d < -1 ? -1 : d > 1 ? 1 : d; }
/* Square curve: fine around the middle, large at the ends. */
static float sq(float d) { return d * fabsf(d); }
/* LFO size in beats for BPM SYNC: 8, 4, 2, 1, 1/2, 1/3, 1/4 (an estimate: in quarter notes). */
static const float beat_len[7] = { 8, 4, 2, 1, 0.5f, 1.0f / 3, 0.25f };

/* ======================================================================
 * Waveforms. The variations are our own designs.
 * ====================================================================== */
enum { B_SAW, B_PULSE, B_TRI, B_SINE, B_NONE };

typedef struct {
    uint8_t base;  float width;          /* pulsbreedte 0..1 */
    uint8_t ndet;  float det;            /* number of partial oscillators and detune (cents) */
    uint8_t xbase; float xratio, xlevel; /* extra component */
    float   warm;                        /* 1-pole low-pass at warm×f0 (0 = off) */
    float   drive;                       /* tanh saturation (0 = off) */
} WaveSpec;

static const WaveSpec saw_var[12] = {
    { B_SAW, .5f, 1, 0,  B_NONE, 0, 0,     0, 0 },    /* 1 zuiver */
    { B_SAW, .5f, 1, 0,  B_NONE, 0, 0,     4, 0 },    /* 2 warm, rounded */
    { B_SAW, .5f, 1, 0,  B_PULSE, 1, .35f, 0, 0 },    /* 3 saw + square */
    { B_SAW, .5f, 1, 0,  B_NONE, 0, 0,     0, 2 },    /* 4 slightly saturated */
    { B_SAW, .5f, 1, 0,  B_SAW, 2, .30f,   0, 0 },    /* 5 with octave */
    { B_SAW, .5f, 1, 0,  B_SAW, 1.5f, .20f,0, 0 },    /* 6 with fifth */
    { B_SAW, .5f, 1, 0,  B_SAW, 3, .15f,   8, 0 },    /* 7 sharp, buzzing */
    { B_SAW, .5f, 1, 0,  B_NONE, 0, 0,     6, 3.5f }, /* 8 fat, overdriven */
    { B_SAW, .5f, 2, 6,  B_NONE, 0, 0,     0, 0 },    /* 9 two, slightly detuned */
    { B_SAW, .5f, 2, 15, B_NONE, 0, 0,     0, 0 },    /* 10 two, widely detuned */
    { B_SAW, .5f, 3, 10, B_NONE, 0, 0,     0, 0 },    /* 11 three */
    { B_SAW, .5f, 7, 22, B_NONE, 0, 0,     0, 0 },    /* 12 stack of detuned saws */
};
static const WaveSpec sqr_var[10] = {
    { B_PULSE, .50f, 1, 0,  B_NONE, 0, 0,     0, 0 },
    { B_PULSE, .50f, 1, 0,  B_NONE, 0, 0,     4, 0 },
    { B_PULSE, .47f, 1, 0,  B_NONE, 0, 0,     0, 0 },
    { B_PULSE, .50f, 1, 0,  B_PULSE, 2, .30f, 0, 0 },
    { B_PULSE, .50f, 1, 0,  B_NONE, 0, 0,   1.5f, 0 },
    { B_PULSE, .50f, 2, 8,  B_NONE, 0, 0,     0, 0 },
    { B_PULSE, .50f, 1, 0,  B_SAW, 1, .30f,   0, 0 },
    { B_PULSE, .42f, 1, 0,  B_NONE, 0, 0,     0, 0 },
    { B_PULSE, .50f, 1, 0,  B_SINE, .5f, .40f,0, 0 },
    { B_PULSE, .50f, 3, 12, B_NONE, 0, 0,     0, 0 },
};
static const WaveSpec tri_var[5] = {
    { B_TRI,  .5f, 1, 0, B_NONE, 0, 0,    0, 0 },
    { B_SINE, .5f, 1, 0, B_NONE, 0, 0,    0, 0 },
    { B_TRI,  .5f, 1, 0, B_NONE, 0, 0,    0, 2 },
    { B_TRI,  .5f, 1, 0, B_SINE, 2, .25f, 0, 0 },
    { B_SINE, .5f, 1, 0, B_SINE, 3, .15f, 0, 0 },
};
/* Spectrum: sawtooth through two formant filters. 1-10 fixed formants
 * (vowels a e i o u, low and high), 11-20 formants that move along
 * with the pitch (multiples of the fundamental). */
static const float spect_form[20][2] = {
    {730,1090},{530,1840},{270,2290},{570,840},{300,870},
    {850,1220},{610,2330},{310,2790},{590,920},{370,950},
    {3,7},{4,9},{5,11},{2,5},{6,13},{3,5},{7,15},{8,17},{4,7},{9,19},
};

static uint32_t xrnd(uint32_t *s) { uint32_t x = *s; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return *s = x; }
static float frnd(uint32_t *s) { return (float)(xrnd(s) >> 8) / 8388608.0f - 1.0f; }   /* -1..1 */

static float naive(int base, float p, float w)
{
    switch (base) {
    case B_SAW:   return 2.0f * p - 1.0f;
    case B_PULSE: return (p < w ? 1.0f : -1.0f) - (2.0f * w - 1.0f);
    case B_TRI:   return 1.0f - 4.0f * fabsf(p - 0.5f);
    case B_SINE:  return sinf(TWO_PI * p);
    }
    return 0;
}

/* Step of height h, f samples before the current sample moment (0 <= f < 1). */
static void blep_step(float h, float f, float *cur, float *prev)
{
    if (f < 0) f = 0;
    if (f >= 1) f = 0.9999f;
    *prev += h * f * f * 0.5f;
    *cur  -= h * (1.0f - f) * (1.0f - f) * 0.5f;
}

/* Events (jumps in the wave) between phase pa and pb. tail = distance in
 * samples from pb to the sample moment. */
static void blep_events(int base, float w, float pa, float pb, float dt, float tail,
                        float g, float *cur, float *prev)
{
    if (base == B_SAW) {
        if (pa < 1.0f && pb >= 1.0f) blep_step(-2.0f * g, (pb - 1.0f) / dt + tail, cur, prev);
    } else if (base == B_PULSE) {
        if (pa < 1.0f && pb >= 1.0f)         blep_step( 2.0f * g, (pb - 1.0f) / dt + tail, cur, prev);
        if (pa < w && pb >= w)               blep_step(-2.0f * g, (pb - w) / dt + tail, cur, prev);
        if (pa < 1.0f + w && pb >= 1.0f + w) blep_step(-2.0f * g, (pb - 1.0f - w) / dt + tail, cur, prev);
    }
}

typedef struct {
    int   group, var;      /* wave group 0..6 and variation */
    int   sub;             /* 0 off, 1 -OCT, 2 SUBSONIC */
    float pw;              /* pulse width for PWM */
} OscCtl;

/* Let one component run, with a sync reset if any. */
static float run_comp(float *ph, int base, float w, float dt, float g,
                      int sync, float sfrac, float *cur, float *prev)
{
    float p0 = *ph;
    if (sync) {
        float pe = p0 + dt * (1.0f - sfrac);
        blep_events(base, w, p0, pe, dt, sfrac, g, cur, prev);
        while (pe >= 1.0f) pe -= 1.0f;
        float before = naive(base, pe, w), after = naive(base, 0.0f, w);
        blep_step((after - before) * g, sfrac, cur, prev);
        float p = dt * sfrac;
        blep_events(base, w, 0.0f, p, dt, 0.0f, g, cur, prev);
        *ph = p;
    } else {
        float p1 = p0 + dt;
        blep_events(base, w, p0, p1, dt, 0.0f, g, cur, prev);
        while (p1 >= 1.0f) p1 -= 1.0f;
        *ph = p1;
    }
    return naive(base, *ph, w) * g;
}

static float svf_tick(N434Svf *f, float x, float g, float k, float *bp, float *hp)
{
    float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    float v3 = x - f->ic2;
    float v1 = a1 * f->ic1 + a2 * v3;
    float v2 = f->ic2 + a2 * f->ic1 + a3 * v3;
    f->ic1 = 2.0f * v1 - f->ic1;
    f->ic2 = 2.0f * v2 - f->ic2;
    if (bp) *bp = v1;
    if (hp) *hp = x - k * v1 - v2;
    return v2;
}

/* One sample of an oscillator. sync_in: reset at sfrac; wrap_out: for the master. */
static float osc_tick(N434Osc *o, const OscCtl *c, float f0, float sr,
                      int sync_in, float sfrac, int *wrap_out, float *wrap_frac, uint32_t *rnd)
{
    float cur = 0, prev = 0, out;
    float dt = f0 / sr;
    if (dt > 0.45f) dt = 0.45f;

    if (c->group == 6) {                                  /* NOISE */
        float w = frnd(rnd), y;
        switch (c->var) {
        case 0: y = w; break;
        case 1: o->pink[0] = 0.99765f * o->pink[0] + w * 0.0990460f;   /* pink (P. Kellet) */
                o->pink[1] = 0.96300f * o->pink[1] + w * 0.2965164f;
                o->pink[2] = 0.57000f * o->pink[2] + w * 1.0526913f;
                y = (o->pink[0] + o->pink[1] + o->pink[2] + w * 0.1848f) * 0.25f; break;
        case 2: o->pink[0] = 0.995f * o->pink[0] + w * 0.05f; y = o->pink[0] * 3.0f; break;  /* bruin */
        case 3: y = w - o->pink[0]; o->pink[0] = w; y *= 0.6f; break;                         /* blue */
        default: {                                                                            /* pitched noise */
            float q = (float)(1 << (c->var - 3));       /* 2 .. 64 */
            float g = tanf(3.14159265f * fminf(f0, 0.45f * sr) / sr), bp;
            svf_tick(&o->form[0], w, g, 1.0f / q, &bp, NULL);
            y = bp * sqrtf(q) * 0.7f;
        } }
        if (wrap_out) { *wrap_out = 0; }
        return y;
    }

    WaveSpec ws;
    switch (c->group) {
    case 0: ws = saw_var[c->var < 12 ? c->var : 0]; break;
    case 1: ws = sqr_var[c->var < 10 ? c->var : 0]; break;
    case 2: ws = (WaveSpec){ B_PULSE, 0.05f * (float)(c->var + 1), 1, 0, B_NONE, 0, 0, 0, 0 }; break;
    case 3: ws = (WaveSpec){ B_PULSE, c->pw, 1, 0, B_NONE, 0, 0, 0, 0 }; break;
    case 4: ws = tri_var[c->var < 5 ? c->var : 0]; break;
    default: ws = (WaveSpec){ B_SAW, .5f, 1, 0, B_NONE, 0, 0, 0, 0 }; break;   /* spectrum: base */
    }

    /* Report the master wrap (main component) before running. */
    if (wrap_out) {
        float p1 = o->phase[0] + dt;
        *wrap_out = (p1 >= 1.0f);
        *wrap_frac = *wrap_out ? (p1 - 1.0f) / dt : 0.0f;
    }

    float sum = 0;
    float gn = 1.0f / sqrtf((float)ws.ndet);
    for (int i = 0; i < ws.ndet; i++) {
        float cents = ws.ndet > 1 ? ws.det * (2.0f * i / (ws.ndet - 1) - 1.0f) : 0.0f;
        float d = dt * powf(2.0f, cents / 1200.0f);
        sum += run_comp(&o->phase[i], ws.base, ws.width, d, gn, sync_in, sfrac, &cur, &prev);
    }
    if (ws.xbase != B_NONE)
        sum += run_comp(&o->xphase, ws.xbase, 0.5f, fminf(dt * ws.xratio, 0.45f), ws.xlevel,
                        sync_in, sfrac, &cur, &prev);
    if (c->sub == 1)        /* -OCT: square wave an octave lower  */
        sum += run_comp(&o->sub_phase, B_PULSE, 0.5f, dt * 0.5f, 0.55f, 0, 0, &cur, &prev);

    out = o->prev + prev;
    o->prev = sum + cur;

    if (c->sub == 2) {      /* SUBSONIC: saturated sine an octave lower */
        o->sub_phase += dt * 0.5f; if (o->sub_phase >= 1.0f) o->sub_phase -= 1.0f;
        out += tanhf(1.6f * sinf(TWO_PI * o->sub_phase)) * 0.75f;
    }
    if (ws.warm > 0) {
        float fc = fminf(ws.warm * f0, 0.45f * sr);
        float a = 1.0f - expf(-TWO_PI * fc / sr);
        o->warm += a * (out - o->warm); out = o->warm;
    }
    if (ws.drive > 0) out = tanhf(ws.drive * out) / tanhf(ws.drive);

    if (c->group == 5) {    /* formanten */
        const float *fm = spect_form[c->var < 20 ? c->var : 0];
        float f1 = c->var < 10 ? fm[0] : fm[0] * f0, f2 = c->var < 10 ? fm[1] : fm[1] * f0;
        float bp1, bp2;
        svf_tick(&o->form[0], out, tanf(3.14159265f * fminf(f1, 0.45f * sr) / sr), 0.12f, &bp1, NULL);
        svf_tick(&o->form[1], out, tanf(3.14159265f * fminf(f2, 0.45f * sr) / sr), 0.12f, &bp2, NULL);
        out = (bp1 * 0.12f + bp2 * 0.08f) * 4.0f + out * 0.1f;
    }
    return out;
}

/* ======================================================================
 * Envelopes and LFOs
 * ====================================================================== */
static float coef(float t, float sr) { return expf(-1.0f / (fmaxf(t, 1e-4f) * sr)); }

static void env_start(N434Env *e, float a, float d, float s, float r, float sr)
{
    e->stage = 1;
    e->a_coef = coef(a / 1.466f, sr);   /* towards 1.3: reaches 1 after time a */
    e->d_coef = coef(d / 4.6f, sr);     /* 99% after time d */
    e->r_coef = coef(r / 4.6f, sr);
    e->sustain = s;
}

static float env_tick(N434Env *e)
{
    switch (e->stage) {
    case 1: e->level = 1.3f + (e->level - 1.3f) * e->a_coef;
            if (e->level >= 1.0f) { e->level = 1.0f; e->stage = 2; } break;
    case 2: e->level = e->sustain + (e->level - e->sustain) * e->d_coef;
            if (fabsf(e->level - e->sustain) < 1e-4f) e->stage = 3;
            break;
    case 3: e->level = e->sustain; break;
    case 4: e->level *= e->r_coef; if (e->level < 1e-4f) { e->level = 0; e->stage = 0; } break;
    }
    return e->level;
}

static float lfo_shape(N434Lfo *l, int wave)
{
    float p = l->phase;
    switch (wave) {
    case 0: return p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4;      /* TRI */
    case 1: return sinf(TWO_PI * p);                                          /* SIN */
    case 2: return 2 * p - 1;                                                 /* SAW-UP */
    case 3: return p < .5f ? 1.0f : -1.0f;                                    /* SQR */
    case 4: { float t = p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4;   /* TRP */
              t *= 2; return t > 1 ? 1 : t < -1 ? -1 : t; }
    case 5: return l->hold;                                                   /* S&H */
    case 6: return l->value;                                                  /* RND */
    }
    return 0;
}

/* Move the LFO on by one block. */
static void lfo_advance(N434Lfo *l, float hz, float dt)
{
    l->phase += hz * dt;
    if (l->phase >= 1.0f) {
        l->phase -= floorf(l->phase);
        l->hold = frnd(&l->rnd);
        l->target = frnd(&l->rnd);
    }
    l->value += (l->target - l->value) * fminf(1.0f, hz * dt * 4.0f);
}

/* ======================================================================
 * Voices
 * ====================================================================== */
static float note_hz(float semis) { return 440.0f * powf(2.0f, (semis - 69.0f) / 12.0f); }

static int is_mono(const N434Patch *p) { return p->v[P_SOLO] == 0 || p->v[P_OSC_MODE] == 2; }

void n434_synth_init(N434Synth *s, float samplerate)
{
    memset(s, 0, sizeof *s);
    s->sr = samplerate;
    s->nvoices = N434_MAX_VOICES;
    s->rnd = 0x12345678u;
    n434_patch_init(&s->patch);
    s->tempo = 120.0f;
    for (int i = 0; i < N434_MAX_VOICES; i++) s->voice[i].rnd = 0x9E3779B9u * (uint32_t)(i + 1);
}

void n434_synth_set_patch(N434Synth *s, const N434Patch *p)
{
    s->patch = *p;
    s->tempo = p->v[P_TEMPO] / 10.0f;
}

static float lfo_hz(const N434Synth *s, int k)
{
    const uint16_t *v = s->patch.v;
    int base = k ? LFO2_SW : LFO1_SW;
    if (v[base + (LFO1_BPMSYNC - LFO1_SW)]) {
        float beats = beat_len[v[base + (LFO1_BEAT - LFO1_SW)] % 7];
        return s->tempo / 60.0f / beats;
    }
    return lfo_rate(v[base + (LFO1_RATE - LFO1_SW)]);
}

static void voice_trigger(N434Synth *s, N434Voice *vc, int note, float vel, int retrig_env, float from_pitch)
{
    const uint16_t *v = s->patch.v;
    float sr = s->sr;
    int was_active = vc->active;
    vc->active = 1; vc->released = 0; vc->note = note; vc->vel = vel; vc->age = s->clock;

    /* Portamento */
    int psw = v[P_PORTA_SW];
    int glide = psw == 2 || (psw == 1 && from_pitch >= 0 && was_active);
    float t = porta_time(v[P_PORTA_TIME]);
    vc->pitch_target = (float)note;
    if (glide && from_pitch >= 0 && t > 0) {
        vc->pitch = from_pitch;
        float dist = fabsf(vc->pitch_target - vc->pitch);
        vc->porta_rate = v[P_PORTA_TYPE] ? dist / t : 12.0f / t;   /* TIME: fixed duration; RATE: per octave */
    } else {
        vc->pitch = (float)note; vc->porta_rate = 0;
    }

    if (!retrig_env && was_active) return;

    /* Envelopes with velocity and key follow */
    float key = (note - 60) / 12.0f;
    float tkf = powf(2.0f, -key * (float)n434_param_display(P_AENV_KF, v[P_AENV_KF]) / 100.0f);
    float av = sq(bip(v[P_AENV_AVEL])), fv = sq(bip(v[P_FENV_AVEL]));
    float avel = powf(2.0f, -av * (vel - 0.5f) * 4.0f), fvel = powf(2.0f, -fv * (vel - 0.5f) * 4.0f);
    if (!was_active) { vc->aenv.level = 0; vc->fenv.level = 0; }
    env_start(&vc->aenv, env_time(v[P_AENV_A]) * tkf * avel, env_time(v[P_AENV_D]) * tkf,
              v[P_AENV_S] / 127.0f, env_time(v[P_AENV_R]) * tkf, sr);
    env_start(&vc->fenv, env_time(v[P_FENV_A]) * fvel, env_time(v[P_FENV_D]),
              v[P_FENV_S] / 127.0f, env_time(v[P_FENV_R]), sr);
    vc->penv_stage = 1; vc->penv = 0;

    /* LFOs: key sync and fade-in */
    for (int k = 0; k < 2; k++) {
        int base = k ? LFO2_SW : LFO1_SW;
        N434Lfo *l = &vc->lfo[k];
        if (v[base + (LFO1_KEYSYNC - LFO1_SW)]) { l->phase = 0; l->value = 0; l->target = frnd(&vc->rnd); }
        float ft = lfo_fade(v[base + (LFO1_FADE - LFO1_SW)]);
        l->fade = ft > 0 ? 0.0f : 1.0f;
        l->fade_inc = ft > 0 ? (float)BLOCK / (ft * sr) : 0.0f;
        if (!l->rnd) l->rnd = xrnd(&vc->rnd) | 1u;
    }

    /* Analog Feel: a small random offset per oscillator */
    float af = v[P_ANALOGFEEL] / 127.0f;
    for (int i = 0; i < 2; i++) {
        vc->osc[i].drift_off = frnd(&vc->rnd) * af * 0.05f;   /* up to ±5 cents */
        if (!was_active) {
            memset(vc->osc[i].phase, 0, sizeof vc->osc[i].phase);
            for (int k = 1; k < N434_MAX_SUB; k++) vc->osc[i].phase[k] = (frnd(&vc->rnd) + 1.0f) * 0.5f;
        }
    }
}

static N434Voice *find_voice(N434Synth *s, int note)
{
    for (int i = 0; i < s->nvoices; i++)          /* reuse the same key */
        if (s->voice[i].active && s->voice[i].note == note) return &s->voice[i];
    for (int i = 0; i < s->nvoices; i++)
        if (!s->voice[i].active) return &s->voice[i];
    N434Voice *best = NULL;                        /* steal: the oldest one released, otherwise the oldest */
    for (int pass = 0; pass < 2 && !best; pass++)
        for (int i = 0; i < s->nvoices; i++) {
            N434Voice *v = &s->voice[i];
            if (pass == 0 && !v->released) continue;
            if (!best || v->age < best->age) best = v;
        }
    return best;
}

static float last_pitch(const N434Synth *s)
{
    const N434Voice *best = NULL;
    for (int i = 0; i < s->nvoices; i++)
        if (s->voice[i].active && (!best || s->voice[i].age > best->age)) best = &s->voice[i];
    return best ? best->pitch : -1.0f;
}

void n434_synth_note_on(N434Synth *s, int note, int velocity)
{
    if (velocity <= 0) { n434_synth_note_off(s, note); return; }
    float vel = velocity / 127.0f;
    s->clock++;
    if (s->nheld < 16) s->held[s->nheld++] = note;

    if (is_mono(&s->patch)) {
        N434Voice *vc = &s->voice[0];
        int legato = s->patch.v[P_LEGATO];         /* 0 off, 1 on, 2 retrigger */
        int held_before = s->nheld > 1 && vc->active && !vc->released;
        int retrig = !(held_before && legato == 1);
        voice_trigger(s, vc, note, vel, retrig, vc->active ? vc->pitch : -1.0f);
        if (!retrig) vc->age = s->clock;
        return;
    }
    float from = last_pitch(s);
    N434Voice *vc = find_voice(s, note);
    if (vc->active && vc->note != note) vc->active = 0;   /* stolen voice */
    voice_trigger(s, vc, note, vel, 1, from);
}

void n434_synth_note_off(N434Synth *s, int note)
{
    for (int i = 0; i < s->nheld; i++)
        if (s->held[i] == note) { memmove(&s->held[i], &s->held[i + 1], (size_t)(s->nheld - i - 1) * sizeof(int)); s->nheld--; break; }

    if (is_mono(&s->patch)) {
        N434Voice *vc = &s->voice[0];
        if (!vc->active || vc->note != note) return;
        if (s->nheld > 0) {                        /* back to the key pressed before */
            int prev = s->held[s->nheld - 1];
            int legato = s->patch.v[P_LEGATO];
            voice_trigger(s, vc, prev, vc->vel, legato != 1, vc->pitch);
            return;
        }
        vc->released = 1; vc->aenv.stage = 4; vc->fenv.stage = 4;
        return;
    }
    for (int i = 0; i < s->nvoices; i++) {
        N434Voice *vc = &s->voice[i];
        if (vc->active && !vc->released && vc->note == note) {
            vc->released = 1; vc->aenv.stage = 4; vc->fenv.stage = 4;
        }
    }
}

void n434_synth_all_off(N434Synth *s)
{
    s->nheld = 0;
    for (int i = 0; i < s->nvoices; i++)
        if (s->voice[i].active) { s->voice[i].released = 1; s->voice[i].aenv.stage = 4; s->voice[i].fenv.stage = 4; }
}

int n434_synth_active_voices(const N434Synth *s)
{
    int n = 0;
    for (int i = 0; i < s->nvoices; i++) n += s->voice[i].active;
    return n;
}

/* Let one voice sound for one block and add it to L/R. */
static void voice_render(N434Synth *s, N434Voice *vc, float *L, float *R, int n)
{
    const uint16_t *v = s->patch.v;
    float sr = s->sr, bdt = (float)n / sr;

    /* --- modulation per block --- */
    float lfo[2];
    for (int k = 0; k < 2; k++) {
        int base = k ? LFO2_SW : LFO1_SW;
        N434Lfo *l = &vc->lfo[k];
        if (!v[base]) { lfo[k] = 0; continue; }
        int wave = v[base + (LFO1_WAVE - LFO1_SW)];
        float hz = lfo_hz(s, k);
        if (v[base + (LFO1_KEYSYNC - LFO1_SW)]) {
            lfo_advance(l, hz, bdt);
        } else {                               /* shared phase, random values of its own */
            float np = s->lfo_global[k];
            if (np < l->phase) { l->hold = frnd(&l->rnd); l->target = frnd(&l->rnd); }
            l->phase = np;
            l->value += (l->target - l->value) * fminf(1.0f, hz * bdt * 4.0f);
        }
        lfo[k] = lfo_shape(l, wave) * l->fade;
        if (l->fade < 1.0f) { l->fade += l->fade_inc; if (l->fade > 1.0f) l->fade = 1.0f; }
    }
    #define LD(k, field) bip(v[(k ? LFO2_SW : LFO1_SW) + (field - LFO1_SW)])

    /* Pitch envelope (AD) */
    {
        float a = env_time(v[P_PENV_A]), d = env_time(v[P_PENV_D]);
        if (vc->penv_stage == 1) { vc->penv += bdt / a; if (vc->penv >= 1) { vc->penv = 1; vc->penv_stage = 2; } }
        else if (vc->penv_stage == 2) { vc->penv *= expf(-bdt * 4.6f / d); if (vc->penv < 1e-4f) { vc->penv = 0; vc->penv_stage = 0; } }
    }

    /* Portamento */
    if (vc->porta_rate > 0) {
        float step = vc->porta_rate * bdt;
        if (fabsf(vc->pitch_target - vc->pitch) <= step) { vc->pitch = vc->pitch_target; vc->porta_rate = 0; }
        else vc->pitch += vc->pitch_target > vc->pitch ? step : -step;
    }

    float mw = s->modwheel;
    float lfo1_pitch_extra = mw * sq(bip(v[P_MOD_LFOPIT])) * 12.0f * lfo[0];
    float af = v[P_ANALOGFEEL] / 127.0f;
    float hz[2];
    OscCtl oc[2];
    int mode = v[P_OSC_MODE];                         /* 0 normal, 1 ring, 2 sync */
    for (int i = 0; i < 2; i++) {
        int b = i ? OSC2_OCTAVE : OSC1_OCTAVE;
        #define OV(field) v[b + (field - OSC1_OCTAVE)]
        N434Osc *o = &vc->osc[i];
        /* Analog Feel: slowly drifting pitch */
        if (af > 0) {
            o->drift += (o->drift_target - o->drift) * fminf(1.0f, bdt * 1.5f);
            if ((xrnd(&vc->rnd) & 255) < 6) o->drift_target = frnd(&vc->rnd) * af * 0.15f; /* up to ±15 cents */
        } else { o->drift = 0; }
        float semis = vc->pitch + (OV(OSC1_OCTAVE) - 64) * 12.0f + (OV(OSC1_COARSE) - 64)
                    + (OV(OSC1_FINE) - 64) / 100.0f
                    + s->bend * v[P_BEND_RANGE]
                    + vc->penv * sq(bip(OV(OSC1_PENVDEP))) * 48.0f
                    + lfo[0] * sq(i ? LD(0, LFO1_D_OSC2) : LD(0, LFO1_D_OSC1)) * 12.0f
                    + lfo[1] * sq(i ? LD(1, LFO1_D_OSC2) : LD(1, LFO1_D_OSC1)) * 12.0f
                    + lfo1_pitch_extra + o->drift + o->drift_off;
        hz[i] = note_hz(semis);
        oc[i].group = OV(OSC1_WAVE);
        switch (oc[i].group) {
        case 0: oc[i].var = OV(OSC1_SAW); break;
        case 1: oc[i].var = OV(OSC1_SQR); break;
        case 2: oc[i].var = OV(OSC1_PLS); break;
        case 4: oc[i].var = OV(OSC1_TRI); break;
        case 5: oc[i].var = OV(OSC1_SPECT); break;
        case 6: oc[i].var = OV(OSC1_NOISE); break;
        default: oc[i].var = 0;
        }
        oc[i].sub = OV(OSC1_SUB);
        /* PWM by LFO2 (only when LFO2 is on) */
        float pwm = OV(OSC1_PWMDEP) / 127.0f * 0.45f;
        oc[i].pw = 0.5f + pwm * (v[LFO2_SW] ? lfo_shape(&vc->lfo[1], v[LFO2_WAVE]) : 0.0f);
        /* With ring and sync no sub and no PWM */
        if (mode != 0) { oc[i].sub = 0; if (oc[i].group == 3) oc[i].pw = 0.5f; }
        /* With sync OSC1 has a fixed variation */
        if (mode == 2 && i == 0) oc[i].var = 0;
        #undef OV
    }

    /* Filter per block */
    int ftype = v[P_FLT_TYPE];
    if (mode == 2 && !s->sync_filter) ftype = 0;
    float key = (vc->note - 60) / 12.0f;
    float oct = cutoff_oct(v[P_CUTOFF])
              + key * (float)n434_param_display(P_CUT_KF, v[P_CUT_KF]) / 100.0f
              + (vc->vel - 0.5f) * 2.0f * bip(v[P_CUT_VEL]) * 2.0f
              + lfo[0] * sq(LD(0, LFO1_D_FILT)) * 4.0f
              + lfo[1] * sq(LD(1, LFO1_D_FILT)) * 4.0f
              + mw * (sq(bip(v[P_MOD_CUT])) * 4.0f + lfo[0] * sq(bip(v[P_MOD_LFOCUT])) * 4.0f);
    float fenv_oct = bip(v[P_FENV_DEPTH]) * 7.0f;
    float res = v[P_RESO] / 127.0f;
    int   slope24 = v[P_FLT_SLOPE];

    /* Amplifier per block */
    float lvl = v[P_LEVEL] / 127.0f;
    float vs = bip(v[P_AMP_VEL]);
    float velg = 1.0f + vs * (vc->vel - 1.0f);
    if (velg < 0) velg = 0;
    float ampmod = 1.0f + 0.5f * (lfo[0] * LD(0, LFO1_D_AMP) + lfo[1] * LD(1, LFO1_D_AMP))
                 + mw * 0.5f * lfo[0] * bip(v[P_MOD_LFOAMP]);
    if (ampmod < 0) ampmod = 0;
    float pan = bip(v[P_PAN]) + lfo[0] * LD(0, LFO1_D_PAN) + lfo[1] * LD(1, LFO1_D_PAN);
    pan = pan < -1 ? -1 : pan > 1 ? 1 : pan;
    float gl = cosf((pan + 1.0f) * 0.25f * 3.14159265f), gr = sinf((pan + 1.0f) * 0.25f * 3.14159265f);
    float gain = 0.30f * lvl * velg * ampmod;
    #undef LD

    /* Mengbalans */
    float b = bip(v[P_OSC_BAL]);
    float g1 = sqrtf((1.0f - b) * 0.5f), g2 = sqrtf((1.0f + b) * 0.5f);
    int osw = v[P_OSC_SW];
    if (osw == 0) { g1 = 1; g2 = 0; } else if (osw == 1) { g1 = 0; g2 = 1; }

    float k1 = 2.0f - 1.96f * powf(res, 0.8f);      /* damping, low = more resonance */
    float g = 0;                                     /* filter coefficient, every 4 samples */
    for (int i = 0; i < n; i++) {
        int wrap = 0; float wfrac = 0;
        float o2 = osc_tick(&vc->osc[1], &oc[1], hz[1], sr, 0, 0, &wrap, &wfrac, &vc->rnd);
        float o1 = osc_tick(&vc->osc[0], &oc[0], hz[0], sr, mode == 2 && wrap, wfrac, NULL, NULL, &vc->rnd);
        if (mode == 1) o1 *= o2;
        float x = (o1 * g1 + o2 * g2) * 0.6f;
        { float y = x - vc->dc_x + 0.9990f * vc->dc_y; vc->dc_x = x; vc->dc_y = y; x = y; }  /* ~8 Hz hoogdoorlaat */

        float fe = env_tick(&vc->fenv);
        if (ftype) {
            /* interpolating the cutoff per sample would be costly; we use
             * the envelope value per sample, but tan() only every 4 samples */
            if ((i & 3) == 0) {
                float o_ = oct + fe * fenv_oct;
                float fc = 20.0f * powf(2.0f, o_);
                if (fc > 0.45f * sr) fc = 0.45f * sr;
                if (fc < 15.0f) fc = 15.0f;
                g = tanf(3.14159265f * fc / sr);
            }
            x = tanhf(x * 0.9f) / 0.9f;
            float bp, hp, lp;
            if (ftype == 4) {                       /* PKG: peak above the cutoff frequency */
                float boost = res * 6.0f;
                lp = svf_tick(&vc->flt[0], x, g, 0.7f, &bp, &hp); (void)lp;
                x = x + boost * 0.7f * bp;
                if (slope24) { svf_tick(&vc->flt[1], x, g, 0.7f, &bp, &hp); x = x + boost * 0.35f * 0.7f * bp; }
                x *= 1.0f / (1.0f + res * 1.5f);
            } else {
                float ka = slope24 ? 1.414f : k1;
                lp = svf_tick(&vc->flt[0], x, g, ka, &bp, &hp);
                float y = ftype == 1 ? lp : ftype == 2 ? bp * ka : hp;
                if (slope24) {
                    float bp2, hp2, lp2 = svf_tick(&vc->flt[1], y, g, k1, &bp2, &hp2);
                    y = ftype == 1 ? lp2 : ftype == 2 ? bp2 * k1 : hp2;
                }
                x = y;
            }
        }
        float a = env_tick(&vc->aenv) * gain;
        L[i] += x * a * gl;
        R[i] += x * a * gr;
    }
    if (vc->aenv.stage == 0) vc->active = 0;
}

void n434_synth_render(N434Synth *s, float *left, float *right, int frames)
{
    memset(left, 0, (size_t)frames * sizeof(float));
    memset(right, 0, (size_t)frames * sizeof(float));
    for (int pos = 0; pos < frames; pos += BLOCK) {
        int n = frames - pos < BLOCK ? frames - pos : BLOCK;
        float bdt = (float)n / s->sr;
        for (int k = 0; k < 2; k++) {
            s->lfo_global[k] += lfo_hz(s, k) * bdt;
            s->lfo_global[k] -= floorf(s->lfo_global[k]);
        }
        for (int i = 0; i < s->nvoices; i++)
            if (s->voice[i].active) voice_render(s, &s->voice[i], left + pos, right + pos, n);
    }
    /* Soft limiting at the output */
    for (int i = 0; i < frames; i++) {
        left[i]  = tanhf(left[i]);
        right[i] = tanhf(right[i]);
    }
}
