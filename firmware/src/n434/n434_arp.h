/*
 * n434_arp.h - arpeggiator and chords (Chord Memory).
 *
 * A style is a grid of 16 rows (notes) x at most 32 steps, with
 * per step a rest (0), a note on with velocity
 * (1-127) or a tie (128). Row 1 = the lowest note when it was played in.
 * Play settings from the patch: grid, motif, duration, octave range.
 *
 * Integers only (the FM-1 has no FPU). Tempo: 96 ticks a quarter.
 */
#ifndef N434_ARP_H
#define N434_ARP_H

#include <stdint.h>

#define N434_ARP_ROWS  16
#define N434_ARP_STEPS 32
#define N434_ARP_TIE   128
#define N434_ARP_PPQ   96

typedef struct {
    uint8_t length;                              /* 1..32 steps */
    uint8_t nrows;                               /* rows in use */
    uint8_t orig[N434_ARP_ROWS];                 /* original note per row, 128 = empty */
    uint8_t grid[N434_ARP_ROWS][N434_ARP_STEPS];
} N434ArpStyle;

typedef struct {
    uint8_t count;
    int8_t  notes[16];                           /* semitones from C4 (key 60) */
} N434ChordForm;

/* Motif numbers as in the patch (P_ARP_MOTIF) */
enum { ARP_UP_L, ARP_UP_H, ARP_UP__, ARP_DN_L, ARP_DN_H, ARP_DN__, ARP_UD_L, ARP_UD_H, ARP_UD__, ARP_RN_L };
/* Duration: 0..8 = 30..120%, 9 = FUL, 10 = Ft1, 11 = Ft2 */
enum { ARP_DUR_FUL = 9, ARP_DUR_FT1 = 10, ARP_DUR_FT2 = 11 };

typedef void (*N434ArpNoteFn)(void *ctx, int note, int vel);      /* vel 0 = note off */
typedef void (*N434ArpCutFn)(void *ctx, int32_t oct_q16);         /* Ft1/Ft2: cutoff shift */

typedef struct {
    int32_t  sr;
    uint32_t acc, thresh;                        /* tempoteller */
    const N434ArpStyle *style;
    int      grid, motif, dur, octrange, tempo;  /* tempo = BPM × 10 */
    int      hold;
    uint8_t  keys[16]; int nkeys;                /* notes the arp plays (sorted) */
    uint8_t  phys[16]; int nphys;                /* physically pressed */
    int      running, pending, step, cycle, ticks_left;
    int      row_note[N434_ARP_ROWS], row_off[N434_ARP_ROWS];
    int      map[N434_ARP_ROWS];
    uint8_t  refc[128];
    int      rnd_pos;
    uint32_t rnd;
    int      ft_off;                             /* ticks until the cutoff falls back */
    int      ext, ext_ticks;                     /* MIDI clock: ticks come from outside (ext = 1), not from the tempo */
    const uint8_t *chance;                       /* chance per step 0..100 (NULL = always) */
    /* GROOVE: how many ticks each sixteenth of the bar comes late (NULL = right on the grid) */
    const uint8_t *feel;
    int      human, late, pos;                   /* HUMAN 0..10; how late the step that sounds is; where the next step is in the bar, in ticks */
    uint32_t hrnd;                               /* the dice for HUMAN: apart, so that all else falls as without it */
} N434Arp;

void n434_arp_init(N434Arp *a, int32_t samplerate);
/* Settings; values as in the patch (octrange = -3..+3, tempo = BPM x 10). */
/* A style may be kept without its empty rows (your own ones, app_data.inc): only the first nrows are there. So never copy or
 * compare the struct itself, but with these: the copy is a whole one, the rest empty. */
void n434_style_copy(N434ArpStyle *d, const N434ArpStyle *s);
int  n434_style_same(const N434ArpStyle *a, const N434ArpStyle *b);
void n434_arp_set(N434Arp *a, const N434ArpStyle *style, int grid, int motif, int dur, int octrange, int tempo);
void n434_arp_key(N434Arp *a, int note, int on, N434ArpNoteFn fn, void *ctx);
void n434_arp_set_hold(N434Arp *a, int on, N434ArpNoteFn fn, void *ctx);
void n434_arp_stop(N434Arp *a, N434ArpNoteFn fn, N434ArpCutFn cut, void *ctx);
/* Let time run; notes go through fn (at the start of the block). */
void n434_arp_process(N434Arp *a, int frames, N434ArpNoteFn fn, N434ArpCutFn cut, void *ctx);

/* Swing in percent (50 = straight .. 75): the odd step moves later on the straight grids 08_ and 16_
 * (arp and rhythm together; next to that there are the fixed shuffle grids 08L/08H/16L/16H). */
extern int n434_swing;

/* HUMAN 0..10: a few ticks later (0..5), and a velocity that differs a little (up to 20 either way) */
int  n434_human_ticks(uint32_t *rnd, int human);
int  n434_human_vel(uint32_t *rnd, int human, int vel);

/* Ticks per step for a grid type (0..8) and step number (for shuffle). */
int  n434_arp_step_ticks(int grid, int step);

/* Chord from Chord Memory: fills out[] with notes, returns how many. */
int  n434_chord_expand(const N434ChordForm *f, int key, uint8_t *out, int max);

#endif
