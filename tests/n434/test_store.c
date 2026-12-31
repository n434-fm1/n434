/* SPDX-License-Identifier: GPL-3.0-only */
/* setup_store.h against a fake flash that behaves like the real one (an erase gives FF, a write only clears bits) and that can
 * lose its power halfway any erase or page write: after a restart every SETUP is there, the old one or the new one. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#define BOARD_SMK37 0
#define STORE_MAGIC 0x3433344Eu
#include "store.h"
static uint8_t FL[0x100000];
static uint8_t flash_ok = 1;
static jmp_buf off_now;
static int cut, outside, ops;
static int fails, checks;
static uint32_t worn;                                   /* this sector no longer erases */
#define OURS(a, n) (FL_IN(a, n, SETUPS_AT, SETUPS_AT + SETUPS_SECT * 0x1000u) || FL_IN(a, n, 0xA7000u, 0xA9000u))   /* (the second spare place too) */
#define CHECK(c) do { checks++; if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)
static void fm1_wdt_feed(void) {}
static int st_read(uint32_t off, void *d, uint32_t n) { memcpy(d, FL + off, n); return 0; }
static int power(void) { ops++; return cut > 0 && --cut == 0; }
static int fl_erase4k(uint32_t off, uint32_t *took)
{
    int c = power();
    *took = 0;
    if (!OURS(off, 0x1000u) || (off & 0xFFFu)) { outside++; return -1; }
    if (off == worn) { if (c) longjmp(off_now, 1); return 0; }
    memset(FL + off, 0xFF, c ? 0x700u : 0x1000u);
    if (c) longjmp(off_now, 1);
    return 0;
}
static int fl_write(uint32_t off, const uint8_t *s, uint32_t n)
{
    while (n) {
        uint32_t k = 256u - (off & 255u), i;
        int c = power();
        if (k > n) k = n;
        if (!OURS(off, k)) { outside++; return -1; }
        for (i = 0; i < (c ? k / 3u : k); i++) FL[off + i] &= s[i];
        if (c) longjmp(off_now, 1);
        off += k; s += k; n -= k;
    }
    return 0;
}
#include "n434/setup_store.h"
#include "n434/sector_load.h"

static void fill(uint8_t *p, uint32_t n, uint32_t seed) { uint32_t i; for (i = 0; i < n; i++) { seed = seed * 1103515245u + 12345u; p[i] = (uint8_t)(seed >> 16); } }
static int is(uint32_t n, uint32_t len, uint32_t seed)
{
    static uint8_t a[SS_MAX], b[SS_MAX];
    fill(b, len, seed);
    return ss_load(n, a, len) == 0 && !memcmp(a, b, len);
}
int main(void)
{
    static uint8_t p[SS_MAX], q[SS_MAX];
    volatile uint32_t n, i, k;
    const uint32_t len = 4874;
    memset(FL, 0xFF, sizeof FL);
    CHECK(SETUPS_AT == 0xB3000u && SS_AT(SS_SPARE) + SS_SIZE == 0xDD000u);
    for (n = 0; n < NSETUP; n++) CHECK(ss_load(n, p, len) == -1);
    for (n = 0; n < NSETUP; n++) { fill(p, len, n + 1); CHECK(ss_save(n, p, len) == 0); }
    for (n = 0; n < NSETUP; n++) CHECK(is(n, len, n + 1));
    CHECK(ss_save(NSETUP, p, len) == -1 && ss_save(0, p, SS_MAX + 1) == -1 && ss_save(0, p, 0) == -1);
    /* an older, shorter record: the rest is zero; a newer, longer one: its first part */
    fill(p, 1000, 7); CHECK(ss_save(4, p, 1000) == 0);
    memset(q, 0xAA, sizeof q); CHECK(ss_load(4, q, 2000) == 0 && !memcmp(p, q, 1000));
    for (i = 1000; i < 2000; i++) CHECK(q[i] == 0);
    CHECK(q[2000] == 0xAA);
    fill(p, SS_MAX, 8); CHECK(ss_save(4, p, SS_MAX) == 0 && ss_load(4, q, 1000) == 0 && !memcmp(p, q, 1000));
    fill(p, len, 5); CHECK(ss_save(4, p, len) == 0);
    /* one flipped bit, anywhere: refused */
    for (i = 0; i < 16 + len; i += 37) { FL[SS_AT(3) + i] ^= 0x10; CHECK(!ss_ok(3)); FL[SS_AT(3) + i] ^= 0x10; }
    CHECK(ss_ok(3));
    /* the power goes at every step of saving over SETUP 10 */
    ops = 0; fill(p, len, 100); CHECK(ss_save(9, p, len) == 0); k = (uint32_t)ops;
    for (i = 1; i <= k; i++) {
        uint32_t old = 200 + i, neu = 300 + i;
        cut = 0; fill(p, len, old); CHECK(ss_save(9, p, len) == 0);
        fill(p, len, neu); cut = (int)i;
        if (!setjmp(off_now)) { ss_save(9, p, len); CHECK(0); }
        cut = 0;
        if (!ss_ok(9)) { CHECK(ss_get(SS_SPARE, 9, q, len) == 0 && ss_put(9, 9, q, len) == 0); CHECK(is(9, len, neu)); }   /* (what su_boot does) */
        else CHECK(is(9, len, old) || is(9, len, neu));
        for (n = 0; n < NSETUP; n++) if (n != 9) CHECK(is(n, len, n + 1));
    }
    /* sp_put: the settings and such on the spare place. A cut there leaves every SETUP, a whole copy or none; the only good copy of a SETUP stays */
    ops = 0; fill(p, 1056, 60); CHECK(sp_put(SP_SETTINGS, p, 1056) == 0); k = (uint32_t)ops;
    CHECK(ss_get(SS_SPARE, SP_SETTINGS, q, 2000) == 0 && !memcmp(p, q, 1056) && q[1056] == 0);
    for (i = 1; i <= k; i++) {
        uint32_t h[4];
        fill(p, 1056, 400 + i); cut = (int)i;
        if (!setjmp(off_now)) { sp_put(SP_SETTINGS, p, 1056); CHECK(0); }
        cut = 0;
        CHECK(ss_check(SS_SPARE, h) == -1);
        for (n = 0; n < NSETUP; n++) CHECK(ss_ok(n));
    }
    fill(p, SS_MAX, 61); CHECK(sp_put(SP_ARPS, p, SS_MAX) == 0 && ss_get(SS_SPARE, SP_ARPS, q, SS_MAX) == 0 && !memcmp(p, q, SS_MAX));
    CHECK(sp_put(SP_ARPS, p, SS_MAX + 1) == -1 && ss_get(SS_SPARE, SP_ARPS, q, SS_MAX) == 0);
    for (n = 0; n < NSETUP; n++) CHECK(ss_ok(n) && ss_get(SS_SPARE, n, q, len) == -1);
    fill(p, len, 10); CHECK(ss_save(9, p, len) == 0);
    FL[SS_AT(9) + 100] ^= 4; CHECK(sp_put(SP_SETTINGS, p, 1056) == -1 && ss_get(SS_SPARE, 9, q, len) == 0 && ss_put(9, 9, q, len) == 0 && is(9, len, 10));
    CHECK(sp_put(SP_SETTINGS, p, 1056) == 0);
    /* the spare place is worn out: an error and the old SETUP stays, and by way of the second one it is stored, cut or not */
    worn = SS_AT(SS_SPARE); fill(p, len, 71); CHECK(ss_save(9, p, len) != 0 && is(9, len, 10));
    rg_on = 1; CHECK(ss_save(9, p, len) == 0 && is(9, len, 71)); ops = 0; CHECK(ss_save(9, p, len) == 0); k = (uint32_t)ops;
    for (i = 1; i <= k; i++) {
        cut = 0; fill(p, len, 600 + i); CHECK(ss_save(9, p, len) == 0);
        fill(p, len, 700 + i); cut = (int)i;
        if (!setjmp(off_now)) { ss_save(9, p, len); CHECK(0); }
        cut = 0;
        if (!ss_ok(9)) { CHECK(ss_get(SS_SPARE, 9, q, len) && ss_get(SS_SPARE2, 9, q, len) == 0 && ss_put(9, 9, q, len) == 0); CHECK(is(9, len, 700 + i)); }
        else CHECK(is(9, len, 600 + i) || is(9, len, 700 + i));
        for (n = 0; n < NSETUP; n++) if (n != 9) CHECK(ss_ok(n));
    }
    worn = 0; rg_on = 0; fill(p, len, 10); CHECK(ss_save(9, p, len) == 0);
    {   /* sector_load: settings, USER sounds, the sectors of old SETUPs. A load that fails leaves everything as it was */
        const uint32_t at = 0xFC000u;
        uint32_t h[3] = { STORE_MAGIC, 0, 0 }, m;
        const uint32_t len2[4] = { 1, 128, 1024, SECTOR_MAX };
        for (m = 0; m < 4; m++) {
            fill(p, len2[m], m + 50); h[1] = len2[m]; h[2] = ~ss_crc(~0u, p, len2[m]);
            memset(FL + at, 0xFF, 0x1000); memcpy(FL + at, h, 12); memcpy(FL + at + 12, p, len2[m]);
            memset(q, 0xAA, sizeof q); CHECK(sector_load(at, q, len2[m]) == 0 && !memcmp(p, q, len2[m]) && q[len2[m]] == 0xAA);
            memset(p, 0xAA, sizeof p); memset(q, 0xAA, sizeof q);
            CHECK(sector_load(at, q, len2[m] - 1u) == -1 && !memcmp(p, q, sizeof q));
            for (i = 0; i < 12 + len2[m]; i += 1 + len2[m] / 40) { FL[at + i] ^= 1; CHECK(sector_load(at, q, len2[m]) == -1); FL[at + i] ^= 1; }
            CHECK(!memcmp(p, q, sizeof q));
        }
        CHECK(sector_load(at, q, SECTOR_MAX + 1u) == -1);
        flash_ok = 0; CHECK(sector_load(at, q, SECTOR_MAX) == -1); flash_ok = 1;
    }
    CHECK(outside == 0);
    flash_ok = 0; CHECK(ss_load(0, p, len) == -1 && ss_save(0, p, len) == -1);
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
