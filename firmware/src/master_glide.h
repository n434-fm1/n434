/* SPDX-License-Identifier: GPL-3.0-only */
/* N434: the MASTER knob without a hum. One gain per audio block makes a staircase of 172 steps a second while the knob
 * turns, audible as a soft hum in the sound. Here the gain glides: each block goes a quarter of the way to the knob,
 * in a straight line over its frames. Same curve as before (the square of the knob); gains are Q28 (fine enough
 * that the rounding of a block's line leaves no step either).
 *
 *   mg_target(knob16)      0..16368 (the 10 bit pot x 16, smoothed) -> the gain to go to
 *   mg_block(&mg, to, n)   at the start of a block of n frames
 *   mg_next(&mg)           each frame: the gain as Q15 (at most 32704: a sum of two full signals still fits 32 bits)
 */
#pragma once
#include <stdint.h>

typedef struct { int32_t g, end, step; } MasterGlide;

static inline int32_t mg_target(int32_t knob16) { return knob16 * knob16; }
static inline void mg_block(MasterGlide *m, int32_t to, int32_t n)
{
    m->g = m->end;                              /* (exactly where the last block meant to end) */
    m->end += (to - m->end) / 4;
    m->step = (m->end - m->g) / n;
}
static inline int32_t mg_next(MasterGlide *m) { m->g += m->step; return m->g >> 13; }
