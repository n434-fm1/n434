/* SPDX-License-Identifier: GPL-3.0-only */
/* What n434-sounds.html has to know of the firmware (the settings with their range and names, the texts of the effects, the names of the
 * sounds), as one line of JSON. make.sh puts it in the page; tests/n434/sounds_page_test.js looks if it is still the same. */
#include <stdio.h>
#include <string.h>
#include "n434_params.h"
#include "n434_effects.h"
#include "n434_presets.h"
#include "n434_arp_data.h"
#include "n434_patch.h"
#define NAME(ID, ...) #ID,
static const char *const ID[] = { N434_PARAMS(NAME) };
static void list(const char *key, const char *const *a, int n)
{
    int i;
    printf(",\"%s\":[", key);
    for (i = 0; i < n; i++) printf("%s\"%s\"", i ? "," : "", a[i]);
    printf("]");
}
int main(void)
{
    static char txt[64][4096];
    int i, k, r, n = 0, at[35][4];
    printf("{\"params\":[");
    for (i = 0; i < N434_NPARAMS; i++) {
        const N434ParamDesc *d = &n434_params[i];
        printf("%s[\"%s\",%d,%d,%d,%d", i ? "," : "", ID[i], d->min, d->max, d->ctr, d->scl);
        for (k = 0; d->en && d->en[k]; k++) printf("%s\"%s\"", k ? "," : ",[", d->en[k]);
        printf(d->en ? "]]" : "]");
    }
    printf("]");
    list("ins", n434_insfx_names, 35); list("rev", n434_rev_names, 10); list("chords", n434_chord_names, 64);
    printf(",\"insKnobs\":[");                          /* per type four knobs: name, highest setting, start setting, number of its list of texts */
    for (i = 0; i < 35; i++) for (k = 0; k < 4; k++) {
        char *p = txt[n], v[24];
        int m = n434_insfx_knob_max(i, k), j;
        for (r = 0; r <= m; r++) { n434_insfx_format(i, k, r, v); p += sprintf(p, "%s%s", r ? "," : "", v); }
        for (j = 0; strcmp(txt[j], txt[n]); j++) ;
        at[i][k] = j; if (j == n && ++n == 64) return 1;
        printf("%s[\"%s\",%d,%d,%d]", i || k ? "," : "", n434_insfx_label(i, k), m, n434_insfx_start[i][k], at[i][k]);
    }
    printf("],\"texts\":[");
    for (i = 0; i < n; i++) printf("%s\"%s\"", i ? "," : "", txt[i]);
    printf("],\"sync\":[");                             /* REV/DELAY with a note value: [first setting, text] */
    for (r = 0, k = 0; r <= 1000; r++) if (!r || strcmp(n434_sync_name(r), n434_sync_name(r - 1))) printf("%s[%d,\"%s\"]", k++ ? "," : "", r, n434_sync_name(r));
    printf("],\"presets\":[");
    for (i = 0; i < N434_NPRESETS; i++) printf("%s\"%.12s\"", i ? "," : "", n434_presets[i].name);
    printf("],\"basic\":[");                            /* the plain start sound: one saw, everything open, no effects */
    { N434Patch b; n434_patch_init(&b); for (i = 0; i < N434_NPARAMS; i++) printf("%s%d", i ? "," : "", b.v[i]); }
    printf("]}\n");
    return 0;
}
