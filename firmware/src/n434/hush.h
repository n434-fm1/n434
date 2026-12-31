/* SPDX-License-Identifier: GPL-3.0-only */
/* N434: silence around a flash write. An erase takes ~50 ms with the interrupts off; the audio DMA goes round and round over its two halves
 * then, and whatever is in them is heard as a crackle. So the sound goes down first (3 ms), both halves are filled with nothing, and
 * it comes back a moment after the last write (stores that follow each other are one silence).
 *
 *   hush_run(&h, o, n)   every piece of the sound, in order: n frames of L, R. Costs nothing and changes nothing when there is no hush
 *   hush_deep(&h)        1 = both halves hold silence for sure
 */
#pragma once
#include <stdint.h>
#define HUSH_FULL 128                           /* frames from full to nothing */
#define HUSH_DEEP 768u                          /* three halves of 256 frames: the first may have begun with sound */
#define HUSH_TAIL 512u                          /* frames of silence after the last write */

typedef struct { volatile uint8_t on; int32_t down; volatile uint32_t deep; uint32_t tail; } Hush;   /* down: 0 = as it is, HUSH_FULL = silent */

static inline void hush_run(Hush *h, int32_t *o, uint32_t n)
{
    uint32_t i;
    if (!h->on && !h->down) return;
    for (i = 0; i < n; i++) {
        if (h->on) { h->tail = HUSH_TAIL; if (h->down < HUSH_FULL) h->down++; else if (h->deep < HUSH_DEEP) h->deep++; }
        else if (h->tail) h->tail--;
        else { h->deep = 0; if (h->down) h->down--; }
        o[2u * i] = o[2u * i] * (HUSH_FULL - h->down) / HUSH_FULL;
        o[2u * i + 1u] = o[2u * i + 1u] * (HUSH_FULL - h->down) / HUSH_FULL;
    }
}
static inline int hush_deep(const Hush *h) { return h->deep >= HUSH_DEEP; }
