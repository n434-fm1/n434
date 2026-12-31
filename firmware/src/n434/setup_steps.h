/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef N434_SETUP_STEPS_H
#define N434_SETUP_STEPS_H
#include <stdint.h>
#define NLANE 4                                         /* the knobs of HOME that locks work on */
/* everything per step of GRID that isn't in a rhythm: locks, chance, ratchet, sound locks. As it is stored in a SETUP (v1.7): FIXED */
typedef struct { uint8_t plock[NLANE][32], rchance[32], achance[32], rratch[32], slock[32]; uint16_t sl_slot[4]; } Steps;   /* sl_slot: number + 1, 0 = none */
#endif
