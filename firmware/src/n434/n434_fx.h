/*
 * n434_fx.h - fixed-point sound engine for the FM-1 (no FPU).
 *
 * The same structure and curves as the float reference (n434_engine.c), but
 * integers only:
 *   - audio in Q24 (1.0 = 1<<24) in int32, with room up to ±128
 *   - oscillator phase as a 32-bit integer
 *   - pitch in 1/256 semitone ("p8")
 *   - no float, no double, no 64-bit division; only 32×32→64
 *     multiplications
 * Modulation (envelopes, LFOs, filter coefficients) is updated per block of
 * 16 samples, as Dinghy recommends.
 */
#ifndef N434_FX_H
#define N434_FX_H

#include <stdint.h>
#include "n434_patch.h"

#define N434FX_MAX_VOICES 8
#define N434FX_BLOCK      16
#define N434FX_PARTS      3            /* synth tracks that share the voices */

typedef struct { int32_t ic1, ic2; } N434FxSvf;
typedef struct { int32_t a1, a2, a3, k; } N434FxSvfCoef;

typedef struct {
    int     stage;                 /* 0 off, 1 attack, 2 decay, 3 sustain, 4 release */
    int32_t level, sustain;        /* Q24 */
    int32_t da, dd, dr;            /* step size per block, Q31 */
} N434FxEnv;

typedef struct {
    uint32_t phase, rnd;
    int32_t  value, target, hold, fade, fade_inc;   /* Q24 */
} N434FxLfo;

typedef struct {
    uint32_t  phase[7], xphase, sub_phase;
    int32_t   prev, warm;          /* polyBLEP delay, 1-pole state */
    int32_t   pink[3];
    N434FxSvf form[2];
    int32_t   drift, drift_target, drift_off;   /* p8 × 4096 */
} N434FxOsc;

/* internal (n434_fx.c): waveform and block settings of an oscillator, here for the cache per voice */
typedef struct {
    uint8_t  base, ndet, xbase, warm_on;
    uint32_t width;
    int32_t  det_q16;
    int32_t  xratio_q16, xlevel;
    int32_t  warm_q16;
    int32_t  drive, drive_norm;
} FxWave;

typedef struct {
    int       group, var, sub;
    FxWave    ws;
    uint32_t  inc[7], inv[7], xinc, xinv, sinc, sinv;
    int32_t   gn, warmG;
    N434FxSvfCoef form[2], noise;
    int32_t   noise_gain;
} OscBlk;

/* The oscillator and filter settings depend on a few input values only: when those are
 * the same as in the block before, the result is the same too and nothing has to be computed again
 * (that saves most of the "control", and doesn't change the sound). */
typedef struct {
    int      valid;
    int32_t  log_inc, key;         /* key: group, variation and sub of the sound */
    uint32_t width;
    OscBlk   ob;
} N434FxOscCache;
typedef struct {
    int      valid;
    int32_t  ftype, slope24, lfc, k1;
    N434FxSvfCoef c1, c2;
} N434FxFltCache;

/* Numbers that depend on the sound only: computed once at every change of the sound. */
typedef struct {
    int32_t p8_base[2], penv_dep[2], lfo_dep[2][2];          /* oscillatoren (p8) */
    int32_t sq_lfopit;                                        /* mod wheel > LFO1 > pitch */
    int32_t cut_base, cut_vel, lfo_filt[2], mod_cut8, mod_lfocut8, fenv_dep, k1, boost;
    int32_t lvl, amp_vel, lfo_amp[2], mod_lfoamp, pan0, lfo_pan[2], g1, g2;
    uint8_t group[2], var[2], sub[2];                         /* waveform */
} N434FxDer;

typedef struct {
    int       active, note, released;
    uint8_t   part, dying;         /* of which track; dying: has to be gone in ~10 ms (CPU time) */
    uint32_t  age;
    int32_t   vel;                 /* Q15 */
    int32_t   pitch, pitch_target, porta_step;  /* p8; step per block */
    N434FxOsc osc[2];
    N434FxSvf flt[2];
    N434FxEnv fenv, aenv;
    int       penv_stage;
    int32_t   penv, penv_inc, penv_rate;
    N434FxLfo lfo[2];
    int32_t   dc_x, dc_y, amp_prev;
    uint32_t  rnd;
    N434FxOscCache ocache[2];
    N434FxFltCache fcache;
    int32_t   kf_key, kf_val;      /* cache: key follow of the filter for this note */
    int32_t   uni_det, uni_pan;    /* UNISON: detune (p8) and pan (Q24) of this layer; 0 = no unison */
    int32_t   pan_key, gl, gr;     /* cache: pan gains */
    int32_t   lastL, lastR;        /* last output, to let a stolen voice go without a click */
} N434FxVoice;

/* The voices, shared by all synth tracks. Each track has a guaranteed minimum (min); the rest goes to whoever
 * needs it. When only one track sounds, it may use all voices and everything works as with one sound. */
typedef struct {
    N434FxVoice voice[N434FX_MAX_VOICES];
    int         nvoices;
    uint32_t    clock;                          /* counts strikes (age of a voice) */
    uint8_t     min[N434FX_PARTS];
    uint8_t     cost[N434FX_PARTS];             /* CPU time per voice, in points (n434fx_set_patch) */
    int32_t     resL[N434FX_PARTS], resR[N434FX_PARTS];   /* rest of stolen voices, runs to 0 in ~3 ms */
    int         fx_cost;                        /* what the effects cost, in points */
    int         extra;                          /* what the rhythm costs (n434_player.c) */
    int         trim, wait, calm, hot;              /* n434fx_overload(): a lower limit for a while */
} N434FxPool;

typedef struct {                                /* one synth track: a sound and its playing state */
    int32_t     sr;
    int32_t     log2sr, log2_blk, log2_inc0;    /* Q16 */
    int32_t     blk_per_s;
    int32_t     drift_rate;                     /* Q24 */
    N434Patch   patch;
    N434FxPool  *pool;
    N434FxVoice *voice;                   /* = pool->voice; only voices with voice[i].part == part belong to this track */
    int         part;
    int         mv[4], nl;                /* SOLO/UNISON: which voices, and how many layers */
    uint32_t    rnd;
    int32_t     bend, modwheel;                 /* Q15: bend -1..+1, modwheel 0..1 */
    uint32_t    lfo_global[2];
    int         held[16], nheld;
    int         sync_filter;
    int32_t     cutoff_mod;                     /* extra cutoff in octaves Q16 (arp Ft1/Ft2) */
    int32_t     bufL[N434FX_BLOCK], bufR[N434FX_BLOCK];  /* always whole blocks inside */
    int         bufpos;
    uint32_t    lfo_blk[2];                     /* LFO phase step per block, for lfo_tempo */
    int         lfo_tempo;
    int32_t     minl;                           /* log2(15 Hz / sr): the lowest cutoff */
    N434FxDer   der;
    int         der_valid;
    int32_t     cut_tgt, lvl_tgt;               /* cutoff and level glide here (no steps when you turn) */
    int         sm_ok;
    const int16_t *tune;          /* per note a pitch shift in 1/256 semitone (NULL = equal temperament), e.g. COLUNDI */
} N434FxSynth;

void n434fx_pool_init(N434FxPool *vp);
void n434fx_init(N434FxSynth *s, N434FxPool *vp, int part, int32_t samplerate);
int  n434fx_fx_cost(const N434Patch *p);     /* CPU time of the effects of this sound, in points */
int  n434fx_rev_cost(const N434Patch *p);    /* the same, only reverb or delay */
int  n434fx_voice_limit(const N434FxSynth *s);   /* how many voices this track may have now (CPU time), 2..8 */
void n434fx_set_voices(N434FxPool *vp, int n);    /* instelling VOICES, 1..8 */
void n434fx_overload(N434FxPool *vp, int pct);   /* safety net on the measured CPU time, after each audio block */
void n434fx_set_patch(N434FxSynth *s, const N434Patch *p);
void n434fx_note_on(N434FxSynth *s, int note, int velocity);
void n434fx_note_off(N434FxSynth *s, int note);
void n434fx_all_off(N434FxSynth *s);
int  n434fx_active_voices(const N434FxSynth *s);          /* of this track */
int  n434fx_pool_voices(const N434FxPool *vp);            /* of all tracks together */

/* Q24 output without limiting; any number of frames (per 16 inside). */
int  n434fx_quiet(N434FxSynth *s, int frames);   /* 1: this track is silent, render() and mixing can be skipped */
void n434fx_render(N434FxSynth *s, int32_t *left, int32_t *right, int frames);
/* 16-bit stereo, interleaved (L R L R ...), with soft limiting. */
/* Q24 -> 16 bits with soft limiting (tanh). */
int16_t n434fx_to_s16(int32_t q24);

#endif
