/* SPDX-License-Identifier: GPL-3.0-only */
/* Your own rhythms and arpeggios (app_data.inc), in the whole firmware on the host: what is on every number against a plain
 * copy of it, while they come, go, grow, swap and move; a full memory changes nothing; and all of it back out of the flash. */
#define main host_main
#include "../../firmware/src/n434.c"
#undef main
static N434ArpStyle want[2][N434_NRHY];
static uint8_t has[2][N434_NRHY];
static int fails, checks;
static uint32_t rs = 1;
static uint32_t rnd(uint32_t n) { rs = rs * 1103515245u + 12345u; return (rs >> 8) % n; }
#define CHECK(c) do { checks++; if (!(c)) { if (fails++ < 20) fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static void make(N434ArpStyle *st, int nr, int len, int dense)
{
    int r, s;
    memset(st, 0, sizeof *st); memset(st->orig, 128, sizeof st->orig);
    st->length = (uint8_t)len; st->nrows = (uint8_t)nr;
    for (r = 0; r < nr; r++) { st->orig[r] = (uint8_t)(36 + r); for (s = 0; s < len; s++) if ((int)rnd(100) < dense) st->grid[r][s] = (uint8_t)(1 + rnd(255)); }
}
static int all_there(void)
{
    int k, i, n = 0;
    for (k = 0; k < 2; k++) for (i = 0; i < OV_N(k); i++) {
        if (has[k][i] != ov_own(k, i)) return 0;
        if (!n434_style_same(ov_get(k, i), has[k][i] ? &want[k][i] : ov_builtin(k, i))) return 0;
        if (has[k][i]) n += OV_ROW(want[k][i].nrows);
    }
    return n == ov_used;
}
static int refs_good(void)                              /* what plays is still a whole style */
{
    int i, ok = 1;
    for (i = 0; i < N434FX_PARTS; i++) { const N434ArpStyle *s = pl.part[i].arp.style; ok &= !OV_IN(s) || ((const uint8_t *)s < ov_mem + ov_used && s->nrows <= 16 && s->length >= 1 && s->length <= 32); }
    return ok && (!OV_IN(pl.rhy.style) || (const uint8_t *)pl.rhy.style < ov_mem + ov_used);
}
static void forget(void)                                /* a restart */
{
    int i;
    for (i = 0; i < 64; i++) pl.styles[i] = ov_builtin(1, i);
    for (i = 0; i < N434_NRHY; i++) pl.rstyles[i] = ov_builtin(0, i);
    for (i = 0; i < N434FX_PARTS; i++) pl.part[i].arp.style = pl.styles[0];
    pl.rhy.style = pl.rstyles[0]; pl.rhy.next = 0;
    memset(ov_mem, 0xEE, sizeof ov_mem); ov_used = 0; bt_cur = -1; bt_seq = 0;
    ov_load();
}
static int put1(int k, int i, const N434ArpStyle *st)
{
    int r = ov_change(k, i, st, -1, 0);
    if (r == 0) { has[k][i] = st && !n434_style_same(st, ov_builtin(k, i)); if (st) want[k][i] = *st; }
    return r;
}
static void clear_all(void) { int k, i; for (k = 0; k < 2; k++) for (i = 0; i < OV_N(k); i++) if (has[k][i]) put1(k, i, 0); }
int main(void)
{
    static N434ArpStyle a, b;
    int i, k, r, n, full = 0;
    if (!freopen("/dev/null", "w", stdout)) return 2;
    n434_player_init(&pl, FS); forget();
    CHECK(all_there() && ov_free(0) == 88 && ov_free(1) == 24);
    /* 88 rhythms of 6 rows (the built-in ones have 4 or 5 on average), and 24 arpeggios of 9 rows on top, in both orders */
    for (r = 0; r < 2; r++) {
        for (i = 0; i < 88; i++) { make(&a, 6, 32, 30); if (!r) CHECK(ov_free(0) >= 88 - i); CHECK(put1(0, 88 + i, &a) == 0); if (r == 0 && i == 40) CHECK(all_there()); if (r && i == 0) { int j; for (j = 0; j < 24; j++) { make(&b, 9, 16, 60); CHECK(put1(1, j, &b) == 0); } } }
        if (!r) for (i = 0; i < 24; i++) { make(&b, 9, 16, 60); CHECK(put1(1, i, &b) == 0); }
        CHECK(all_there() && ov_free(0) == 0 && ov_free(1) == 0);
        make(&a, 1, 16, 50); CHECK(put1(0, 3, &a) == 1 && put1(1, 40, &a) == 1 && all_there());
        forget(); CHECK(all_there());
        clear_all(); CHECK(ov_used == 0 && all_there());
    }
    /* full rhythms: as many as fit, then "no room", and there is still room for the arpeggios */
    for (k = 10; k <= 16; k += 3) {
        for (n = 0; n < 88; n++) { make(&a, k, 32, 40); if (put1(0, 88 + n, &a)) break; }
        CHECK(n < 88 && all_there());
        fprintf(stderr, "%d rows: %d rhythms\n", k, n);
        for (i = 0; i < 24; i++) { make(&b, 9, 16, 60); CHECK(put1(1, i, &b) == 0); }
        for (i = 88 + n; i < N434_NRHY; i++) { make(&a, 1, 32, 40); if (put1(0, i, &a)) break; }   /* (what is left, with small ones) */
        CHECK(i < N434_NRHY && all_there());
        make(&a, 16, 32, 100); CHECK(put1(0, 88, &a) == 1 || k == 16); CHECK(all_there());   /* (one that grows and doesn't fit: the old one stays) */
        forget(); CHECK(all_there()); clear_all();
    }
    /* everything v1.4 could hold: 24 + 24 of the largest */
    for (i = 0; i < 24; i++) { make(&a, 16, 32, 20); CHECK(put1(0, i, &a) == 0); make(&a, 16, 32, 100); CHECK(put1(1, i, &a) == 0); }
    forget(); CHECK(all_there()); clear_all();
    /* anything at all */
    for (i = 0; i < 4000; i++) {
        int i1, i2;
        k = rnd(3) == 0; i1 = (int)rnd((uint32_t)OV_N(k)); i2 = (int)rnd((uint32_t)OV_N(k));
        if (rnd(40) == 0) { forget(); CHECK(all_there()); }
        pl.rhy.style = pl.rstyles[rnd(N434_NRHY)]; pl.rhy.next = rnd(2) ? pl.rstyles[rnd(N434_NRHY)] : 0; pl.part[rnd(3)].arp.style = pl.styles[rnd(64)];
        if (rnd(3) || i1 == i2) { make(&a, (int)rnd(17), 1 + (int)rnd(32), (int)rnd(100)); r = put1(k, i1, rnd(5) ? &a : 0); full += r == 1; }
        else {                                          /* SWAP or MOVE */
            int swap = (int)rnd(2);
            n434_style_copy(&a, ov_get(k, i1)); n434_style_copy(&b, ov_get(k, i2));
            r = ov_change(k, i2, &a, i1, swap ? &b : 0);
            if (r == 0) { want[k][i2] = a; has[k][i2] = !n434_style_same(&a, ov_builtin(k, i2)); want[k][i1] = b; has[k][i1] = swap && !n434_style_same(&b, ov_builtin(k, i1)); }
            full += r == 1;
        }
        CHECK(r == 0 || r == 1);
        CHECK(all_there() && refs_good());
        if (fails > 20) break;
    }
    CHECK(full > 100);
    forget(); CHECK(all_there());
    /* the newest copy damaged: the one before it is used */
    clear_all(); make(&a, 5, 32, 30); put1(0, 90, &a); make(&b, 6, 32, 30); ov_change(0, 90, &b, -1, 0);
    host_at(BT_AT(bt_cur), 64)[40] ^= 1; forget(); CHECK(all_there());
    /* the power goes while the only place of something is being written: at the next start it comes back from the spare one */
    clear_all(); make(&a, 9, 32, 60); CHECK(put1(1, 7, &a) == 0);
    host_slot[1][0] = 0; sp_boot(SS_SPARE); forget(); CHECK(host_slot[1][0] == 1 && all_there());
    swing = 61; set_list[0] = 5; CHECK(settings_store() == 0);
    CHECK(rg_cur == -1 && !rg_on); host_set[0] = 0; swing = 50; set_list[0] = 0; sp_boot(SS_SPARE); CHECK(settings_read(&set_buf) && set_buf.swing == 61 && set_buf.set_list[0] == 5);
    for (i = 0; i < (int)NBLOB; i++) {
        bank_read(i); bank[3].used = 1; bank[3].v[2] = (uint16_t)(40 + i); ui.v[2] = (uint16_t)(70 + i); save_to = NPRE + i * 16 + 5; do_save();
        CHECK(IS_USER(slot) && host_blob[i][0] == 1);
        sp_put(SP_SOUNDS + (uint32_t)i, bank, sizeof bank);              /* (do_save stored the settings after it) */
        host_blob[i][0] = 0; bank_blob = -1; memset(bank, 0, sizeof bank); sp_boot(SS_SPARE);
        CHECK(user_at(i * 16 + 3)->v[2] == 40 + i && user_at(i * 16 + 5)->used && user_at(i * 16 + 5)->v[2] == 70 + i);
    }
    /* once the old SETUPs are over: by way of the second spare place, and the one of the SETUPs isn't touched */
    {
        uint32_t h[4], g[4];
        ss_check(SS_SPARE, h); rg_on = 1; bank_read(2); bank[3].v[2] = 99; CHECK(sp_put(SP_SOUNDS + 2u, bank, sizeof bank) == 0); st_read(SS_AT(SS_SPARE), g, 16); CHECK(!memcmp(h, g, 16));
        host_blob[2][0] = 0; bank_blob = -1; sp_boot(SS_SPARE); sp_boot(SS_SPARE2); CHECK(user_at(35)->v[2] == 99); rg_on = 0;
    }
    /* what is whole stays, however old the spare copy is; settings of an earlier version too */
    swing = 55; settings_store(); swing = 66; st_read(SS_AT(SS_SPARE), &a, 16); set_buf.swing = 66; settings_save(&set_buf, sizeof set_buf);
    sp_boot(SS_SPARE); CHECK(settings_read(&set_buf) && set_buf.swing == 66);
    set_buf.ver = 4; settings_save(&set_buf, SETTINGS_V4); sp_boot(SS_SPARE); CHECK(settings_read(&set_buf) && set_buf.ver == 4u && set_buf.swing == 66);
    /* the settings go round eight sectors; the same once more writes nothing; a broken newest one leaves the one before it */
    rg_on = 1; rg_crc = 0;
    {
        int hits[RG_N] = { 0 }, was;
        for (i = 0; i < 800; i++) {
            swing = 50 + i % 25; velocity = 1 + i % 127; was = rg_cur; CHECK(settings_store() == 0 && rg_cur != was && rg_seq == (uint32_t)i + 1u); hits[rg_cur]++;
            was = rg_cur; CHECK(settings_store() == 0 && rg_cur == was);
        }
        for (i = 0; i < (int)RG_N; i++) CHECK(hits[i] == 100);
    }
    CHECK(settings_read(&set_buf) && set_buf.swing == 74 && set_buf.velocity == 1 + 799 % 127);
    for (i = 0; i < (int)RG_N; i++) { rg_seq = 0xFFFFFFF0u + (uint32_t)i; swing = 50 + i; settings_store(); }
    for (i = 0; i < 15; i++) { swing = 50 + i; settings_store(); CHECK(settings_read(&set_buf) && set_buf.swing == 50 + i); }   /* (the number goes round) */
    host_at(RG_AT(rg_cur), 64)[50] ^= 1; CHECK(settings_read(&set_buf) && set_buf.swing == 63); /* (64 was the newest) */
    swing = 70; settings_store(); CHECK(settings_read(&set_buf) && set_buf.swing == 70);
    /* v1.7.0 was here in between: what it stored counts; and when it was cut off, ours does */
    set_buf.swing = 57; settings_save(&set_buf, sizeof set_buf); CHECK(settings_read(&set_buf) && set_buf.swing == 57);
    host_set[0] = 0; CHECK(settings_read(&set_buf) && set_buf.swing == 70);
    set_buf.swing = 58; settings_save(&set_buf, sizeof set_buf); swing = 71; settings_store(); CHECK(settings_read(&set_buf) && set_buf.swing == 71);
    fprintf(stderr, "%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
