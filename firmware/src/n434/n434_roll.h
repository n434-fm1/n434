/*
 * n434_roll.h - the pattern of a synth track (piano roll): up to 64 notes on a grid of sixteenths,
 * 1, 2 or 4 bars long. Only the data and the editing; n434_player.c plays it, on the bar of the rhythm.
 *
 * On the same pitch notes never overlap: a new note shortens the one before it, and stops at the next one itself.
 */
#ifndef N434_ROLL_H
#define N434_ROLL_H

#include <stdint.h>

#define N434_ROLL_NOTES 64
#define N434_ROLL_STEPS 64                      /* 4 bars of 16 */
#define N434_ROLL_MISS 14                       /* the largest miss there is; 15 is for later */
#define N434_ROLL_TIE 10                        /* in miss, only for a note on the first step: it goes on with that key when it still sounds from what played before, and is struck otherwise */
typedef struct { uint32_t start : 6, note : 7, len : 7, vel : 7, miss : 4; } N434RollNote;
        /* start 0..63, len 1..64 (sixteenths), vel 1..127; miss: CHANCE, see n434_roll_odds, 0 = always; or N434_ROLL_TIE */
typedef struct {
    uint8_t bars, on, n;                        /* 1, 2 or 4 bars; plays along; number of notes */
    N434RollNote note[N434_ROLL_NOTES];
} N434Roll;

void n434_roll_init(N434Roll *r);
/* Set a note (or replace it, when one begins there already; then it keeps its CHANCE). 0 = done, -1 = full or invalid. */
int  n434_roll_put(N434Roll *r, int start, int note, int len, int vel);
int  n434_roll_del(N434Roll *r, int start, int note);              /* 0 = gone, -1 = that note isn't there */
int  n434_roll_move(N434Roll *r, int start, int note, int to);     /* to another pitch */
int  n434_roll_copy(N434Roll *r, int from);                         /* bar from (0..2) over the next one; the pattern grows along; -1 = doesn't fit */
int  n434_roll_odds(int miss);                             /* how often it plays, in %: 0..9 = 100..10 by tens, TIE = 100, 11..14 = 75, 67, 33, 25 */
int  n434_odds_turn(int pct, int up);                      /* the next chance up or down, 0..100 %: what the knobs go through */
int  n434_roll_odds_miss(int pct);                         /* the miss for one of those (0% = 10%) */
int  n434_roll_miss(N434Roll *r, int start, int note, int miss);   /* CHANCE of the note that begins here; -1 = there is none */
int  n434_roll_find(const N434Roll *r, int start, int note);       /* the note that begins here, or -1 */
int  n434_roll_at(const N434Roll *r, int step, int note);          /* the note that sounds on this step, or -1 */
int  n434_roll_len(const N434Roll *r, int i);                      /* how long note i sounds: up to the end of the pattern; 0 = falls outside it */

#endif
