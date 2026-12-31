/*
 * n434_engine.h - sound engine in floating point: the reference for the tests (not in the firmware).
 *
 * Own code. The structure (2 oscillators with sub, ring/sync, multimode
 * filter, 2 ADSRs, pitch AD, 2 LFOs, Analog Feel) is that of the
 * firmware (n434_fx.c); the curves are in n434_engine.c, section "Curves".
 */
#ifndef N434_ENGINE_H
#define N434_ENGINE_H

#include <stdint.h>
#include "n434_patch.h"

#define N434_MAX_VOICES 8
#define N434_MAX_SUB    7      /* partial oscillators per oscillator (supersaw) */

/* --- bouwstenen --- */
typedef struct { float ic1, ic2; } N434Svf;

typedef struct {
    int   stage;               /* 0 off, 1 attack, 2 decay, 3 sustain, 4 release */
    float level;
    float a_coef, d_coef, r_coef, sustain;
} N434Env;

typedef struct {
    float phase, value, target, hold, fade, fade_inc;
    uint32_t rnd;
} N434Lfo;

typedef struct {
    float phase[N434_MAX_SUB];
    float xphase;              /* extra component */
    float sub_phase;
    float prev;                /* delayed output (polyBLEP) */
    float warm;                /* 1-pole low-pass */
    float pink[3];             /* ruisfilter */
    N434Svf form[2];           /* formants (spectrum) / pitched noise */
    float drift, drift_target, drift_off;
} N434Osc;

typedef struct {
    int      active, note, released;
    uint32_t age;
    float    vel;              /* 0..1 */
    float    pitch, pitch_target, porta_rate;
    N434Osc  osc[2];
    N434Svf  flt[2];
    N434Env  fenv, aenv;
    int      penv_stage; float penv;
    N434Lfo  lfo[2];
    float    dc_x, dc_y;       /* DC filter (sync/ring give DC) */
    uint32_t rnd;
} N434Voice;

typedef struct {
    float     sr;
    N434Patch patch;
    N434Voice voice[N434_MAX_VOICES];
    int       nvoices;
    uint32_t  clock, rnd;
    float     bend;            /* -1..+1 */
    float     modwheel;        /* 0..1 */
    float     tempo;           /* BPM, from the patch */
    float     lfo_global[2];   /* phase for LFOs without key sync */
    int       held[16], nheld; /* pressed keys (for solo) */
    int       sync_filter;     /* 0 = filter off with sync */
} N434Synth;

void n434_synth_init(N434Synth *s, float samplerate);
void n434_synth_set_patch(N434Synth *s, const N434Patch *p);
void n434_synth_note_on(N434Synth *s, int note, int velocity);
void n434_synth_note_off(N434Synth *s, int note);
void n434_synth_all_off(N434Synth *s);
void n434_synth_render(N434Synth *s, float *left, float *right, int frames);
int  n434_synth_active_voices(const N434Synth *s);

#endif
