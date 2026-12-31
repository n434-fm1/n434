/* test_patch.c - tests for the list of settings, the start sound and the display as text. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_patch.h"

static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void test_table(void)
{
    N434Patch p;
    n434_patch_init(&p);
    for (int i = 0; i < N434_NPARAMS; i++) {
        const N434ParamDesc *d = &n434_params[i];
        CHECK(d->min <= d->max && d->name, "%d: range or name", i);
        CHECK(p.v[i] >= d->min && p.v[i] <= d->max, "%s: start value %d out of range", d->name, p.v[i]);
        if (d->en) {
            int cnt = 0; while (d->en[cnt]) cnt++;
            CHECK(cnt == d->max - d->min + 1, "%s: %d names for %d values", d->name, cnt, d->max - d->min + 1);
        }
    }
}

/* Setting: within the range the value stays the same, outside it is limited. */
static void test_set(void)
{
    N434Patch p;
    n434_patch_init(&p);
    for (int i = 0; i < N434_NPARAMS; i++) {
        const N434ParamDesc *d = &n434_params[i];
        CHECK(n434_patch_set(&p, (N434ParamId)i, d->max) == 0 && p.v[i] == d->max, "%s max", d->name);
        CHECK(n434_patch_set(&p, (N434ParamId)i, d->min) == 0 && p.v[i] == d->min, "%s min", d->name);
        CHECK(n434_patch_set(&p, (N434ParamId)i, d->max + 1) == 1 && p.v[i] == d->max, "%s above", d->name);
        CHECK(n434_patch_set(&p, (N434ParamId)i, d->min - 1) == 1 && p.v[i] == d->min, "%s below", d->name);
    }
}

static void test_format(void)
{
    char b[32];
    n434_param_format(P_FLT_TYPE, 2, b, sizeof b);  CHECK(!strcmp(b, "BPF"), "filter = %s", b);
    n434_param_format(P_TEMPO, 1205, b, sizeof b);  CHECK(!strcmp(b, "120.5"), "tempo = %s", b);
    n434_param_format(P_CUT_KF, 84, b, sizeof b);   CHECK(!strcmp(b, "+200"), "keyfollow = %s", b);
    n434_param_format(P_OSC_BAL, 1, b, sizeof b);   CHECK(!strcmp(b, "-63"), "balance = %s", b);
    n434_param_format(P_REV_TIME, 33768, b, sizeof b); CHECK(!strcmp(b, "1000"), "rev time = %s", b);
    n434_param_format(OSC1_SUB, 2, b, sizeof b);    CHECK(!strcmp(b, "SUBSONIC"), "sub = %s", b);
    n434_param_format(P_ARP_STYLE, 0, b, sizeof b);   CHECK(!strcmp(b, "01"), "style = %s", b);
    n434_param_format(P_CHORD_FORM, 63, b, sizeof b); CHECK(!strcmp(b, "64"), "chord = %s", b);
}

int main(void)
{
    test_table();
    test_set();
    test_format();
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
