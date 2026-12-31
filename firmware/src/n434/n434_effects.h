/*
 * n434_effects.h - the effects: INS-FX (insert) and REV/DELAY, set per sound.
 *
 *   sound -> [INS-FX] ---------------------------+--> out
 *                 \ (serial) or sound (parallel) |
 *                  -> send -> [REV/DELAY] -> E.LEVEL
 *
 * Integers only, audio in Q24 (as n434_fx). The delay lines are large and are
 * in the memory pool (.pool) in the firmware; there is one set, so one effects processor at a time.
 * With both effects off, the sound passes unchanged (bit for bit).
 */
#ifndef N434_EFFECTS_H
#define N434_EFFECTS_H

#include <stdint.h>
#include "n434_patch.h"

typedef struct { int32_t ic1, ic2, a1, a2, a3, k; } N434ESvf;

typedef struct {
    int32_t  sr;
    /* INS-FX */
    int      ins_type;                          /* what the state is for (-1 = nothing) */
    uint8_t  ins_k[4];                          /* the four knobs of the type that sounds */
    uint8_t  ins_new, rev_new;                  /* 1: start with a clean state */
    int32_t  ins_g, ins_in;                     /* fade (Q24): share of the effect in the output, and what goes in */
    uint8_t  ins_key[5];                        /* type + 4 values: new coefficients when they change */
    N434ESvf f[2][4];                           /* filters per channel */
    uint32_t rfill, cfill;                      /* samples written since the last change: older = silence (clear nothing) */
    N434ESvf rf[2][4];                          /* REV: filters around the half rate (long delay) */
    int32_t  st[2][8];                          /* other state per channel */
    uint32_t lph, lph2;                         /* LFO-fasen */
    uint32_t cw;                                /* write position of the short delay line */
    int32_t  env;                               /* compressor / slicer */
    uint32_t rnd;
    int32_t  hold[2], holdn;                    /* lo-fi */
    uint32_t iw, ifill, ipos[8];                /* INS-FX delay line: write position, filled, read heads/combs */
    int32_t  ism[8];                            /* INS-FX: smoothed values (delay time, rotor speed, reverb) */
    /* REV/DELAY */
    int      rev_type;
    int16_t  rev_k[5];                          /* LEVEL, TIME, FBK, L-R, HF of the type that sounds */
    int32_t  tap[2], tap_to[2], tap_g;          /* delay times that sound, the ones to come, and how far the change is (Q24) */
    int32_t  tap_dep;                           /* chorus, mod delay: the depth, glides */
    int32_t  rev_g, rev_in;                     /* fade, like ins_g and ins_in */
    uint32_t dw;                                /* write position of the long delay line */
    int32_t  dfb[2];                            /* damping in the feedback */
    int      half;                              /* reverb / long delay: every 2nd sample */
    int32_t  hin[2], hout[2], hprev[2];         /* half rate: add up the input, interpolate the output */
    int32_t  rdcx, rdcy;                        /* DC filter for the reverb input */
    uint32_t rpos[8];                           /* reverb: positions in the combs */
    uint32_t apos[4];                           /* reverb: positions in the allpasses */
    int      rsize;                             /* reverb: comb lengths ×/1024 (room, stage, hall) */
    int32_t  rlp[8];                            /* reverb: damping per comb */
    uint32_t mph;                               /* modulation (chorus, mod delay) */
} N434Effects;

extern const uint8_t n434_insfx_start[35][4];              /* start settings of the four knobs per INS-FX type */
extern const char *const n434_insfx_names[35];   /* full names, for the title */
extern const char *const n434_rev_names[10];
int n434_insfx_supported(int type);              /* 0: not built (yet), the sound passes unprocessed */
int n434_insfx_sync(int type);                   /* sync type: INTENSITY is a note value */
int n434_insfx_knob_max(int type, int knob);     /* knob 0..3 = INTENSITY, COLOR, RATE, LEVEL: highest setting */
const char *n434_insfx_label(int type, int knob);/* short name under the knob */
void n434_insfx_format(int type, int knob, int raw, char *out);   /* value as on the screen (e.g. "+6dB", "1/8.") */

void n434_effects_init(N434Effects *e, int32_t samplerate);
/* Processes L and R (Q24) in place; up to 64 frames. tempo = BPM × 10 (for the sync types). */
void n434_effects_process(N434Effects *e, const N434Patch *p, int32_t *L, int32_t *R, int frames);
/* the two halves apart (at most 16 frames): the insert effect of one track, and REV/DELAY for all tracks together */
void n434_effects_send(const int32_t *L, const int32_t *R, int32_t *sl, int32_t *sr, int32_t send, int32_t dsend, int n);
void n434_effects_insert(N434Effects *e, const N434Patch *p, int32_t *L, int32_t *R, int32_t *sl, int32_t *sr, int32_t send, int32_t dsend, int n);
void n434_effects_reverb(N434Effects *e, const N434Patch *p, int on, const int32_t *sl, const int32_t *sr, int32_t *L, int32_t *R, int n);
const char *n434_sync_name(int time_raw);        /* note value at TIME (sync delays) */
/* A track that isn't FX TRACK sounds without the insert effect. In many sounds part of the volume is in that effect
 * (post gain, or the gain of a distortion). This is that gain (Q24), so that the sound is as loud on every track. */
int32_t n434_effects_ins_gain(const N434Patch *p);
/* Clear all tails (echo, reverb). */
void n434_effects_clear(N434Effects *e);

#endif
