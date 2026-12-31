/* test_master.c - the MASTER knob: the volume glides (master_glide.h), next to the old way with one gain per block */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../../firmware/src/master_glide.h"

#define N 256
static int fails;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

int main(void)
{
    MasterGlide m = {1 << 27, 1 << 27, 0};
    int32_t avg = 300 * 16, last = -1, jump_new = 0, jump_old = 0, old_last = -1, g = 0;
    for (int b = 0; b < 700; b++) {                     /* turn up and down, one swing a second */
        int32_t raw = (int32_t)(575 - 275 * cos(b * N / 44100.0 * 3.14159265)), to, old;
        avg += (raw * 16 - avg) / 8;
        to = mg_target(avg); old = to >> 13;
        mg_block(&m, to, N);
        for (int i = 0; i < N; i++) {
            g = mg_next(&m);
            if (b > 20) { if (abs(g - last) > jump_new) jump_new = abs(g - last); if (abs(old - old_last) > jump_old) jump_old = abs(old - old_last); }
            last = g; old_last = old;
        }
    }
    printf("largest step while turning: %d, was %d (of 32768)\n", (int)jump_new, (int)jump_old);
    CHECK(jump_new * 50 < jump_old, "the volume still moves in steps");

    for (int b = 0; b < 200; b++) { mg_block(&m, mg_target(0), N); for (int i = 0; i < N; i++) g = mg_next(&m); }
    CHECK(g == 0, "knob closed: gain %d, not silent", (int)g);
    for (int b = 0; b < 200; b++) { mg_block(&m, mg_target(1023 * 16), N); for (int i = 0; i < N; i++) { g = mg_next(&m); CHECK(g >= 0 && g <= 32704, "gain %d out of range", (int)g); } }
    CHECK(g >= 32700, "knob open: gain %d", (int)g);
    CHECK((int64_t)65534 * g <= INT32_MAX, "two full signals do not fit");
    for (int b = 0; b < 100; b++) { mg_block(&m, mg_target(512 * 16), N); for (int i = 0; i < N; i++) g = mg_next(&m); }
    CHECK(abs(g - 8192) <= 1, "half way: gain %d, was 8192", (int)g);      /* the same curve as before */
    printf("%d failed\n", fails);
    return fails != 0;
}
