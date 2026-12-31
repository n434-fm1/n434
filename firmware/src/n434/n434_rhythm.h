/*
 * n434_rhythm.h - plays a rhythm pattern (Rhythm Style) on a drum kit.
 *
 * The same clock as the arpeggiator (96 ticks a quarter, the same tempo arithmetic), so that
 * arpeggio and rhythm run together. A Rhythm Style has the same form as an arpeggio style,
 * but the note of each row is a drum key and always plays that key.
 */
#ifndef N434_RHYTHM_H
#define N434_RHYTHM_H

#include "n434_arp.h"

typedef void (*N434HitFn)(void *ctx, int note, int vel);

typedef struct {
    int32_t  sr;
    uint32_t acc, thresh;
    int      tempo, grid;                       /* tempo = BPM × 10; grid as P_ARP_GRID */
    const N434ArpStyle *style;
    int      running, pending, step, ticks_left;
    uint32_t beats;                             /* counts steps (for the blinking light) */
    const N434ArpStyle *next;                   /* waits for the next bar (NULL = nothing) */
    int      bar;                               /* ticks in the bar (0..383) */
    int      bars;                              /* whole bars since the start (-1: the first step is still to come) */
    void   (*tick)(void *ctx, int bar);         /* every tick (0..383 in the bar), just before the hits: the patterns of the tracks */
    int      ext, ext_ticks;                    /* MIDI clock: ticks from outside */
    /* groovebox: per step chance (0..100, NULL = always) and ratchet (1..4 hits, NULL = 1) */
    const uint8_t *chance, *ratch;
    uint32_t rnd;
    int      shadow;                            /* where the pattern would be without the stutter */
    int      fill, fill_n;                      /* FILL: a snare roll that swells */
    int      stutter, st_start, st_len, st_rep;   /* STUTTER: repeat a piece, shorter and shorter */
    int      rt_step, rt_left, rt_int, rt_cnt, rt_fill;   /* ratchet: repeat the step within its own length (rt_fill: only the roll) */
} N434Rhythm;

void n434_rhythm_init(N434Rhythm *r, int32_t samplerate);
void n434_rhythm_set(N434Rhythm *r, const N434ArpStyle *style, int grid, int tempo);
void n434_rhythm_start(N434Rhythm *r);                                    /* at once, from step 1 */
void n434_rhythm_start_at(N434Rhythm *r, uint32_t acc, int ticks_left);   /* step 1 falls in ticks_left ticks */
void n434_rhythm_stop(N434Rhythm *r);
/* Another style while the rhythm runs: it begins at the next bar (when it stands still: at once). */
void n434_rhythm_set_at_bar(N434Rhythm *r, const N434ArpStyle *style);
void n434_rhythm_process(N434Rhythm *r, int frames, N434HitFn fn, void *ctx);
/* live: FILL on/off, STUTTER on/off (off: go on where the pattern would be now), again from step 1 at once */
void n434_rhythm_fill(N434Rhythm *r, int on);
void n434_rhythm_stutter(N434Rhythm *r, int on);
void n434_rhythm_restart(N434Rhythm *r);

#endif
