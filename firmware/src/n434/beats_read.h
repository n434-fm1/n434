/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - your own rhythms in flash: where, and reading one (app_data.inc says what the bytes are). Also used by tools/n434/midi/midi.c. */
#ifndef N434_BEATS_READ_H
#define N434_BEATS_READ_H
#include "setup_store.h"
#define BT_MAGIC (STORE_MAGIC ^ 0x54414542u)            /* "BEAT" */
#define BT_MAX (BEATS_SECT * 0x1000u - 16u)
#define BT_AT(i) ((i) ? BEATS_B : BEATS_A)
static int32_t bt_unpack(const uint8_t *p, int32_t n, int32_t *idx, N434ArpStyle *st)   /* how long it was, 0 = not good */
{
    int32_t at = 3, r, s, len, nr;
    if (n < 3 || (*idx = p[0]) >= N434_NRHY || (len = p[1]) < 1 || len > N434_ARP_STEPS || (nr = p[2]) > N434_ARP_ROWS || n < 3 + nr) return 0;
    memset(st, 0, sizeof *st); memset(st->orig, 128, sizeof st->orig);
    st->length = (uint8_t)len; st->nrows = (uint8_t)nr;
    for (r = 0; r < nr; r++) st->orig[r] = p[at++];
    for (r = 0; r < nr; r++) {
        const uint8_t *m = &p[at];
        if ((at += (len + 7) / 8) > n) return 0;
        for (s = 0; s < len; s++) if (m[s >> 3] >> (s & 7) & 1u) { if (at >= n) return 0; st->grid[r][s] = p[at++]; }
    }
    return at;
}
#endif
