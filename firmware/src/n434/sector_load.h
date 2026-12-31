/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - load one sector of the store (platform.c): [magic][length][crc32], then the bytes.
 *
 * Everything is checked while it is still in flash, and only then read to its place: a load that fails leaves p as it was,
 * and no copy of a whole sector in RAM is needed for that.
 *
 * Needs: st_read, flash_ok (platform.c; tests/n434/test_store.c has its own). */
#ifndef N434_SECTOR_LOAD_H
#define N434_SECTOR_LOAD_H
#include "store.h"

static uint32_t sector_whole(uint32_t at)               /* how long what is there is; 0: nothing, or broken */
{
    uint8_t b[128];
    uint32_t h[3], c = 0xFFFFFFFFu, i, k, j, n;
    if (!flash_ok || st_read(at, h, sizeof h) || h[0] != STORE_MAGIC || !(n = h[1]) || n > SECTOR_MAX)
        return 0;
    for (i = 0; i < n; i += k) {
        k = n - i < sizeof b ? n - i : (uint32_t)sizeof b;
        if (st_read(at + (uint32_t)sizeof h + i, b, k))
            return 0;
        for (j = 0; j < k; j++) {
            uint32_t t;
            c ^= b[j];
            for (t = 0; t < 8u; t++)
                c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1;
        }
    }
    return ~c == h[2] ? n : 0;
}
static int sector_load(uint32_t at, void *p, uint32_t n)   /* 0: done, -1: not there, another length or broken */
{
    return n && sector_whole(at) == n && !st_read(at + 12u, p, n) ? 0 : -1;
}
#endif
