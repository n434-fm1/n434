/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - where the SETUPs live in flash (SETUPS_AT, store.h): SETUP_SECT sectors each, plus one spare place behind them.
 *
 * A place holds [magic][length][number][crc32] and then the bytes. The crc also covers the length and the number.
 * Saving never risks what was there: the new bytes go to the spare place first and are read back, and only then over
 * the old ones. When the power goes in between, the place itself is broken but the spare one is whole, and su_boot()
 * (app_setup.inc) finishes the job at the next start.
 *
 * The layout stays as it is from v1.5 on. Something new per SETUP goes at the END of the record: ss_load() fills what
 * an older, shorter record doesn't have with zeros (so 0 must mean "as before"), and skips what a newer one has more.
 *
 * Your own rhythms use the same kind of area (ar_check, ar_put), two in turns: app_data.inc.
 *
 * Needs: st_read, fl_erase4k, fl_write, fm1_wdt_feed, flash_ok (platform.c; tests/n434/test_store.c has its own). */
#ifndef N434_SETUP_STORE_H
#define N434_SETUP_STORE_H
#include "store.h"

#define SS_MAGIC (STORE_MAGIC ^ 0x50555445u)            /* "ETUP" */
#define SS_SIZE  (SETUP_SECT * 0x1000u)
#define SS_MAX   (SS_SIZE - 16u)
#define SS_SPARE NSETUP
#define SS_SPARE2 (NSETUP + 1u)                         /* from v1.7.1 on, in slot 4: see rg_on */
#define SS_AT(place) ((uint32_t)(place) == SS_SPARE2 ? SLOTS_AT + 4u * SLOT_SECT * 0x1000u : SETUPS_AT + (uint32_t)(place) * SS_SIZE)
static int32_t rg_on;                                   /* the SETUPs of before v1.5 are all in their new places: slots 2 to 4, where they were, are free */

static uint32_t ss_crc(uint32_t c, const uint8_t *p, uint32_t n)   /* start with ~0, invert at the end */
{
    uint32_t k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++) c = c & 1u ? (c >> 1) ^ 0xEDB88320u : c >> 1;
    }
    return c;
}
/* an area: [magic][length][tag][crc32], then the bytes; max = the room for the bytes */
static int ar_check(uint32_t at, uint32_t max, uint32_t magic, uint32_t h[4])   /* 0 = whole; h = its header */
{
    uint8_t b[128];
    uint32_t c, i, k;
    if (!flash_ok || st_read(at, h, 16u) || h[0] != magic || h[1] < 1u || h[1] > max) return -1;
    c = ss_crc(~0u, (const uint8_t *)&h[1], 8u);
    for (i = 0; i < h[1]; i += k) {
        k = h[1] - i < sizeof b ? h[1] - i : (uint32_t)sizeof b;
        if (st_read(at + 16u + i, b, k)) return -1;
        c = ss_crc(c, b, k);
    }
    return ~c == h[3] ? 0 : -1;
}
#ifndef FLASH_HUSH                                      /* silence while the flash is written: platform.c */
#define FLASH_HUSH(on) ((void)0)
#endif
static int ar_put_(uint32_t at, uint32_t sectors, uint32_t magic, uint32_t tag, const void *p, uint32_t len)   /* write it and read it back; p in RAM */
{
    uint32_t h[4] = { magic, len, tag, 0 }, g[4], k, took, max = sectors * 0x1000u - 16u;
    int rc;
    if (!flash_ok || len < 1u || len > max) return -1;
    h[3] = ~ss_crc(ss_crc(~0u, (const uint8_t *)&h[1], 8u), p, len);
    for (k = 0; k * 0x1000u < len + 16u; k++) {         /* (only what it needs: less silence, less wear) */
        fm1_wdt_feed();                                 /* (~50 ms an erase) */
        if ((rc = fl_erase4k(at + k * 0x1000u, &took)) != 0) return rc;
    }
    if ((rc = fl_write(at + 16u, p, len)) != 0) return rc;
    if ((rc = fl_write(at, (const uint8_t *)h, sizeof h)) != 0) return rc;   /* the header last: a cut save stays invalid */
    return ar_check(at, max, magic, g) || g[2] != tag || g[3] != h[3] ? -1 : 0;
}
static int ar_put(uint32_t at, uint32_t sectors, uint32_t magic, uint32_t tag, const void *p, uint32_t len)
{
    int rc;
    FLASH_HUSH(1); rc = ar_put_(at, sectors, magic, tag, p, len); FLASH_HUSH(0);
    return rc;
}
static int ss_check(uint32_t place, uint32_t h[4]) { return place > SS_SPARE2 ? -1 : ar_check(SS_AT(place), SS_MAX, SS_MAGIC, h); }
static int ss_ok(uint32_t n) { uint32_t h[4]; return ss_check(n, h) == 0 && h[2] == n; }
static int ss_get(uint32_t place, uint32_t n, void *p, uint32_t max)   /* SETUP n out of a place; 0 = done, -1 = not there (p unchanged) */
{
    uint32_t h[4], k;
    if (ss_check(place, h) || h[2] != n) return -1;
    k = h[1] < max ? h[1] : max;
    if (st_read(SS_AT(place) + 16u, p, k)) return -1;
    memset((uint8_t *)p + k, 0, max - k);
    return 0;
}
static int ss_load(uint32_t n, void *p, uint32_t max) { return n < NSETUP ? ss_get(n, n, p, max) : -1; }
static int ss_put(uint32_t place, uint32_t n, const void *p, uint32_t len)
{
    return place > SS_SPARE2 || n >= NSETUP ? -1 : ar_put(SS_AT(place), SETUP_SECT, SS_MAGIC, n, p, len);
}
static int ss_save(uint32_t n, const void *p, uint32_t len)
{
    int rc = ss_put(SS_SPARE, n, p, len);
    if (rc && rg_on) rc = ss_put(SS_SPARE2, n, p, len); /* (every save goes by the spare place, so that one wears out first) */
    return rc ? rc : ss_put(n, n, p, len);
}
/* What lives in a single place elsewhere (the settings while they are in SETTINGS_AT, a sector of USER sounds, your own arpeggios) goes to a spare place
 * first too (the second one, once that is free), under a number behind those of the SETUPs: su_boot() puts it back when the power went while its own place was
 * being written. When that isn't possible the save itself simply goes on, as before v1.7.1. */
#define SP_SETTINGS 0x100u
#define SP_ARPS     0x101u
#define SP_SOUNDS   0x110u                              /* + the number of the sector */
static int sp_put(uint32_t what, const void *p, uint32_t len)
{
    uint32_t h[4], at = rg_on ? SS_SPARE2 : SS_SPARE;
    if (len < 1u || len > SS_MAX) return -1;
    if (ss_check(at, h) == 0 && h[2] < NSETUP && !ss_ok(h[2])) return -1;   /* (the only good copy of that SETUP: it stays) */
    return ar_put(SS_AT(at), len + 16u > 0x1000u ? SETUP_SECT : 1u, SS_MAGIC, what, p, len);
}
#endif
