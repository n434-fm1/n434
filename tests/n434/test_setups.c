/* SPDX-License-Identifier: GPL-3.0-only */
/* SETUPs (app_setup.inc) in the whole firmware on the host: what is stored comes back, note for note, with all sixteen patterns
 * per track; a SETUP of v1.5 still loads; one that doesn't fit changes nothing; damaged bytes never do harm. */
#define main host_main
#include "../../firmware/src/n434.c"
#undef main
static int fails, checks;
static uint32_t rs = 1;
static uint32_t rnd(uint32_t n) { rs = rs * 1103515245u + 12345u; return (rs >> 8) % n; }
#define CHECK(c) do { checks++; if (!(c)) { if (fails++ < 20) fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); } } while (0)
static N434Roll want[N434FX_PARTS][N434_NPAT];
static int dicey = 1;                                    /* CHANCE on the notes: 0 none, 1 in half of the patterns, 2 on all */
static N434SongLine wsong[N434_SONG_LINES];
static int same(const N434Roll *a, const N434Roll *b)
{
    int i, j;
    if (a->bars != b->bars || !a->on != !b->on || a->n != b->n) return 0;
    for (i = 0; i < a->n; i++) { j = n434_roll_find(b, a->note[i].start, a->note[i].note); if (j < 0 || memcmp(&a->note[i], &b->note[j], sizeof a->note[i])) return 0; }
    return 1;
}
static void fill(N434Roll *r, int n)                    /* n notes, anywhere */
{
    n434_roll_init(r);
    r->bars = (uint8_t)(1u << rnd(3)); r->on = rnd(5) != 0;
    while (r->n < n) n434_roll_put(r, (int)rnd(64), (int)rnd(128), 1 + (int)rnd(64), 1 + (int)rnd(127));
    if (dicey == 2 || (dicey && rnd(2))) for (n = 0; n < r->n; n++) n434_roll_miss(r, r->note[n].start, r->note[n].note, dicey == 2 ? 1 + (int)rnd(9) : (int)rnd(15));
}
static void put_all(int max)                            /* up to max notes per pattern (above 64: many are full); 0: all as new */
{
    int k, p, i;
    for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) {
        if (max && rnd(4)) { i = (int)rnd((uint32_t)max + 1u); fill(&want[k][p], i < 64 ? i : 64); } else n434_roll_init(&want[k][p]);
        pl.part[k].pat[p] = want[k][p];
    }
    memset(wsong, 0, sizeof wsong);
    for (i = 0; i < (max ? (int)rnd(33) : 0); i++) {
        for (k = 0; k < N434FX_PARTS; k++) wsong[i].pat[k] = (uint8_t)rnd(N434_NPAT + 1u);
        wsong[i].pat[k] = (uint8_t)rnd(N434_NRHY + 1u); wsong[i].once = (uint8_t)rnd(16); wsong[i].times = (uint8_t)(1 + rnd(16));
    }
    memcpy(pl.song, wsong, sizeof wsong); pl.song_stop = (int)rnd(2);
}
static int all_there(void)
{
    int k, p;
    for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) if (!same(&pl.part[k].pat[p], &want[k][p])) return 0;
    return !memcmp(pl.song, wsong, sizeof wsong);
}
static void settle(int n) { while (n--) platform_poll(); }
static int save(int n) { su_to = n; title_msg[0] = 0; do_save_setup(); return su_used >> n & 1u && su_cur == n && title_msg[0] == 'S'; }
static int load(int n) { int r = su_apply(n, 1, 7u); settle(20); return r; }

int main(void)
{
    static uint8_t before[SS_SIZE];
    int i, k, p, stop, full = 0;
    if (!freopen("/dev/null", "w", stdout)) return 2;
    script_n = 0; end_ms = ~0u; host_out = "build/n434/test_setups";                        /* (tests/host.c ends the program there, as if all went well) */
    n434_player_init(&pl, FS); n434_player_select(&pl, syn); n434_player_fx_part(&pl, fx_trk);
    for (k = 0; k < N434FX_PARTS; k++) { n434_preset_load(0, &isr_patch[k]); n434_player_part_patch(&pl, k, &isr_patch[k]); }
    pl_ready = 1; su_boot(); settings_boot(); settle(20);
    CHECK(!(su_used & ((1u << NSETUP) - 1u)));
    /* anything that fits, in all twenty */
    for (i = 0; i < 60; i++) {
        static const int MAX[6] = { 0, 1, 8, 32, 200, 48 };
        int n = i % (int)NSETUP;
        put_all(MAX[i % 6]); stop = pl.song_stop;
        memcpy(before, host_at(SS_AT(n), SS_SIZE), SS_SIZE);
        if (!save(n)) {
            full++; CHECK(title_msg[0] >= '1' && title_msg[0] <= '9' && !memcmp(before, host_at(SS_AT(n), SS_SIZE), SS_SIZE) && all_there());
            continue;
        }
        CHECK(load(n) && all_there() && pl.song_stop == stop);
    }
    fprintf(stderr, "%d of 60 didn't fit\n", full);
    CHECK(full > 0 && full < 30);
    /* note for note, also over other patterns that were there */
    for (i = 0; i < 40; i++) {
        static N434Roll keep[N434FX_PARTS][N434_NPAT]; static N434SongLine ks[N434_SONG_LINES];
        do { put_all(1 + (int)rnd(50)); stop = pl.song_stop; } while (!save(3));
        memcpy(keep, want, sizeof keep); memcpy(ks, wsong, sizeof ks);
        put_all(40);
        memcpy(want, keep, sizeof keep); memcpy(wsong, ks, sizeof ks);
        CHECK(!all_there()); CHECK(load(3) && all_there() && pl.song_stop == stop); CHECK(!r_edited);
        for (k = 0; k < N434FX_PARTS; k++) CHECK(r_sum[k] == roll_sum(k));
    }
    /* eight full patterns per track always fit; how many notes in all */
    put_all(0); for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < 8; p++) { fill(&want[k][p + 8 * (k == 1)], 64); pl.part[k].pat[p + 8 * (k == 1)] = want[k][p + 8 * (k == 1)]; }
    CHECK(save(5)); su_new(6); settle(20); CHECK(!all_there()); CHECK(load(5) && all_there());
    dicey = 0;
    for (i = 1; i <= 64; i++) { for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) fill(&pl.part[k].pat[p], i); memset(ov_buf, 0, SS_MAX); if (pk_fill() + (dicey ? ch_fill(PK_ROOM) : 0u) > PK_ROOM) break; }
    fprintf(stderr, "all 48 patterns: up to %d notes each; room %u bytes\n", i - 1, PK_ROOM); CHECK(i - 1 >= 36);
    dicey = 2;
    for (i = 1; i <= 64; i++) { for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) fill(&pl.part[k].pat[p], i); memset(ov_buf, 0, SS_MAX); if (pk_fill() + ch_fill(PK_ROOM) > PK_ROOM) break; }
    fprintf(stderr, "with a CHANCE on every note: up to %d\n", i - 1); CHECK(i - 1 >= 32);
    /* the bytes of a SETUP without any CHANCE are those of v1.7; one with it is read by v1.7 as all notes always (it knows only plen) */
    dicey = 0; put_all(20); memset(ov_buf, 0, SS_MAX); CHECK(!sr_fill() && !srec2->spare[0] && !srec2->spare[1]);
    dicey = 2; put_all(20); memset(ov_buf, 0, SS_MAX); CHECK(!sr_fill() && srec2->spare[0] | srec2->spare[1]); dicey = 0;
    /* a SETUP of v1.5 */
    put_all(0); memset(ov_buf, 0, sizeof *srec); srec->tag = SREC_TAG; srec->ver = SREC_VER; srec->s.used = 1; sq->tag = 'Q'; sq->ver = SQ_VER;
    for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < (int)SQ_NPAT; p++) { fill(&want[k][p], 20); sq->pat[k][p].bars = want[k][p].bars; sq->pat[k][p].on = want[k][p].on; sq->pat[k][p].n = want[k][p].n;
        for (i = 0; i < want[k][p].n; i++) { sq->pat[k][p].note[i].start = want[k][p].note[i].start; sq->pat[k][p].note[i].note = want[k][p].note[i].note; sq->pat[k][p].note[i].len = want[k][p].note[i].len; sq->pat[k][p].note[i].vel = want[k][p].note[i].vel; } }
    wsong[0].pat[0] = 4; wsong[0].pat[3] = 88; wsong[0].times = 3; sq->song[0] = wsong[0];
    CHECK(ss_save(7, srec, sizeof *srec) == 0 && su_look(7));
    for (p = 0; p < N434_NPAT; p++) fill(&pl.part[1].pat[p], 30);   /* (E..P of before must go) */
    CHECK(load(7) && all_there());
    CHECK(save(8)); su_new(9); settle(20); CHECK(load(8) && all_there());
    /* the power went after the spare place: finished at the next start */
    { uint32_t h[4]; static uint8_t rec[SS_MAX]; CHECK(ss_check(8, h) == 0); st_read(SS_AT(8) + 16u, rec, h[1]); CHECK(ss_put(SS_SPARE, 8, rec, h[1]) == 0); }
    host_at(SS_AT(8), 64)[20] ^= 1; CHECK(!ss_ok(8)); su_boot(); su_new(9); settle(20); CHECK(load(8) && all_there());
    /* anything at all in the bytes (a valid crc, but not from us) */
    for (i = 0; i < 3000; i++) {
        N434Roll r;
        uint32_t j;
        memset(ov_buf, 0, SS_MAX);
        for (j = 0; j < PK_ROOM; j++) srec2->notes[j] = (uint8_t)(rnd(3) ? rnd(256) : 0);
        srec2->plen = (uint16_t)rnd(PK_ROOM + 1u); sr.v2 = 1; sr.ch = srec2->notes + rnd(PK_ROOM); sr.ch_end = sr.ch + rnd((uint32_t)(srec2->notes + PK_ROOM - sr.ch) + 1u);
        k = (int)rnd(3); p = (int)rnd(16); sq_get(1, k, p, &r);
        CHECK(r.n <= N434_ROLL_NOTES && (r.bars == 1 || r.bars == 2 || r.bars == 4));
        for (j = 0; j < r.n; j++) CHECK(r.note[j].start < 64 && r.note[j].note < 128 && r.note[j].len >= 1 && r.note[j].len <= 64 && r.note[j].vel >= 1 && r.note[j].vel < 128 && r.note[j].miss <= N434_ROLL_MISS && (r.note[j].miss != N434_ROLL_TIE || !r.note[j].start));
    }
    /* the demo songs: each can be loaded with its whole song, never written over, and stored as a SETUP that is the same */
    for (k = 0; k < (int)NDEMO; k++) {
        const int d = (int)NSETUP + k, own = 3;
        uint32_t h[4];
        CHECK(su_used >> d & 1u && demo_len[k] <= SS_MAX);
        su_new(9); settle(20); su_ask = d; sec = S_HOME; title_msg[0] = 0; su_yes(); settle(20);
        CHECK(sec == S_SONG && sg_line == 0 && su_cur == d && title_msg[0] == 'D' && pl.song[0].times);
        for (i = 0; i < N434_SONG_LINES && pl.song[i].times; i++) for (p = 0; p < N434FX_PARTS; p++) CHECK(!pl.song[i].pat[p] || pl.part[p].pat[pl.song[i].pat[p] - 1].n);
        CHECK(i >= 8 && i < N434_SONG_LINES);
        memcpy(before, host_at(SS_AT(own), SS_SIZE), SS_SIZE);
        su_to = d; do_save_setup(); CHECK(title_msg[0] == 'D' && su_cur == d && !memcmp(before, host_at(SS_AT(own), SS_SIZE), SS_SIZE));   /* DEMO: READ ONLY */
        su_open(); CHECK(su_to >= 0 && su_to < (int32_t)NSETUP); saving = 0;
        CHECK(save(own) && ss_check(own, h) == 0 && h[1] == demo_len[k] && !memcmp(host_at(SS_AT(own) + 16u, h[1]), demo_at[k], h[1]));
        CHECK(load(own));
        settings_store(); su_cur = d; settings_store(); settings_boot(); settle(20); CHECK(su_cur == d);                                     /* (switched off with a demo loaded) */
    }
    fprintf(stderr, "%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
