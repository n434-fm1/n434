/* SPDX-License-Identifier: GPL-3.0-only */
/* The silence around a flash write (hush.h): nothing changes without it, no step in the sound on the way down and up, and both halves of the audio
 * buffer are empty when the write begins. */
#include <stdio.h>
#include <string.h>
#include "../../firmware/src/n434/hush.h"
static int checks, fails;
#define CHECK(c, t) do { checks++; if (!(c)) { fails++; printf("FAIL %s\n", t); } } while (0)
#define HALF 256
static int32_t buf[2][2 * HALF], last, step;
static void block(Hush *h, int k, int32_t level)        /* as app_audio: 32 frames at a time */
{
    int i;
    for (i = 0; i < 2 * HALF; i += 2) { buf[k][i] = level; buf[k][i + 1] = -level; }
    for (i = 0; i < HALF; i += 32) hush_run(h, &buf[k][2 * i], 32);
    for (i = 0; i < 2 * HALF; i += 2) { int32_t d = buf[k][i] - last; if (d < 0) d = -d; if (d > step) step = d; last = buf[k][i]; CHECK(buf[k][i + 1] == -buf[k][i], "left and right alike"); }
}
int main(void)
{
    Hush h; int k = 0, n, i, sound, late;
    memset(&h, 0, sizeof h);
    last = 32000;
    for (n = 0; n < 4; n++) { block(&h, k ^= 1, 32000); for (i = 0; i < 2 * HALF; i++) CHECK(buf[k][i] == (i & 1 ? -32000 : 32000), "no hush: not a bit changed"); }
    for (late = 0; late < 3; late++) {                  /* a few times, also again before the sound is back */
        h.on = 1;
        for (n = 0; !hush_deep(&h) && n < 20; n++) block(&h, k ^= 1, 32000);
        CHECK(n <= 5, "deep within 5 halves (29 ms)");
        for (sound = 0, i = 0; i < 2 * HALF; i++) sound |= buf[0][i] | buf[1][i];
        CHECK(!sound, "both halves are silent when the write begins");
        h.on = 0; block(&h, k ^= 1, 32000);
        for (sound = 0, i = 0; i < 2 * HALF; i++) sound |= buf[k][i];
        CHECK(!sound, "and a moment after it");
        for (n = 0; n < late * 2; n++) block(&h, k ^= 1, 32000);
    }
    for (n = 0; n < 5; n++) block(&h, k ^= 1, 32000);
    CHECK(last == 32000 && !h.down, "back as it was");
    CHECK(step <= 32000 / HUSH_FULL + 1, "no step in the sound");
    h.on = 1; CHECK(!hush_deep(&h), "the next one waits again");
    printf("hush: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
