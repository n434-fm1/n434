/* SPDX-License-Identifier: GPL-3.0-only */
/* LIVE in the player: the next number comes in exactly when it should and then plays note for note as if it had been started by
 * itself; LOOP; the side steps of PADS; stopping a recording while the music goes on. The player itself runs here, with the
 * sound left out: every note that would sound goes into a list, with its place in ticks. */
#include "player_log.h"
static int from(const Ev *l, int n, int t, int k) { int i = 0; while (i < n && (l[i].t < t || (k >= 0 && l[i].k != k))) i++; return i; }
/* the notes of a (from tick ta) and b (from tb) are the same for so many ticks; drums only, or the synths only: k 3 / 0, all: -1 */
static int alike(const Ev *a, int na, int ta, const Ev *b, int nb, int tb, int len, int k)
{
    int i = 0, j = 0;
    for (;;) {
        while (i < na && (a[i].t < ta || (k == 3 && a[i].k != 3) || (k == 0 && a[i].k == 3))) i++;
        while (j < nb && (b[j].t < tb || (k == 3 && b[j].k != 3) || (k == 0 && b[j].k == 3))) j++;
        int ea = i >= na || a[i].t >= ta + len, eb = j >= nb || b[j].t >= tb + len;
        if (ea || eb) return ea && eb;
        if (a[i].t - ta != b[j].t - tb || a[i].k != b[j].k || a[i].n != b[j].n || a[i].v != b[j].v) { if (getenv("V")) printf("  a %d %d %d %d  b %d %d %d %d\n", a[i].t - ta, a[i].k, a[i].n, a[i].v, b[j].t - tb, b[j].k, b[j].n, b[j].v); return 0; }
        i++; j++;
    }
}

int main(void)
{
    int nb, n, i;
    /* the next number, at the next bar, the end of a line, of the song or of the longest pattern: note for note as on its own */
    for (n = 0; n < 300; n++) {
        int how = n % 4, ask, at, m;
        make(&A, how == 3 ? 0 : 1 + rnd(4)); make(&B, rnd(3) ? 1 + rnd(5) : 0);
        if (how == 2) A.stop = 2;
        begin(&B, lb); go(); run_to(12 * 384); nb = ln;
        begin(&A, la); go();
        ask = 20 + rnd(5 * 384); run_to(ask); CHECK(pl.rhy.running || A.stop == 1, "stopped");
        if (!pl.rhy.running) continue;
        ask = now(); m = song_drum_bars(&pl, A.style + 1); if (m < 1) m = 1;
        if (how == 0 || how == 1) at = -1; else at = -2;
        { int endb = pl.song_from + pl.song_len * (pl.line.times - pl.song_pass);
          pl.nx = how == 0 ? NX_BAR : how == 2 ? NX_SONG : NX_END;
          if (how == 0) at = (ask / 384 + 1) * 384;
          if (how == 1) at = endb * 384; }
        run_to(ask + 60 * 384); if (!takes) run_to(ask + 200 * 384); run_to(take_t + 12 * 384);
        CHECK(takes == 1, "%d: taken %d times (how %d)", n, takes, how);
        if (at > 0) CHECK(take_t == at, "%d: at tick %d, not %d", n, take_t, at);
        CHECK(take_t % 384 == 0 && take_t >= ask, "%d: tick %d", n, take_t);
        if (how == 3) { for (int k = 0; k < 3; k++) { const N434Roll *r = &A.pat[k * N434_NPAT]; if (r->n && r->bars > m) m = r->bars; } CHECK(take_t / 384 % m == 0, "%d: bar %d of %d", n, take_t / 384, m); }
        /* (what stops the old notes comes first, in the same tick) */
        for (i = from(la, ln, take_t, -1); i < ln && la[i].t == take_t && la[i].v == 0; i++) la[i].t--;
        CHECK(alike(la, ln, take_t, lb, nb, 0, 11 * 384, -1), "%d: not as on its own (how %d)", n, how);
    }
    /* standing still: at once, and PLAY starts it */
    for (n = 0; n < 40; n++) {
        make(&A, rnd(3)); make(&B, rnd(3));
        begin(&B, lb); go(); run_to(8 * 384); nb = ln;
        begin(&A, la); if (rnd(2)) { go(); run_to(rnd(900)); n434_player_rhythm_stop(&pl); }
        ln = 0; pl.nx = NX_END; { int32_t l[16], r[16]; n434_player_render(&pl, l, r, 16); }
        CHECK(takes == 1 && !pl.rhy.running, "still: %d", takes); ln = 0;
        go(); run_to(8 * 384); CHECK(alike(la, ln, 0, lb, nb, 0, 7 * 384, -1), "%d: started after standing still", n);
    }
    /* LOOP: a line, or one bar, again and again; let go: on from there as if nothing happened */
    for (n = 0; n < 200; n++) {
        int bar, len, k = 1 + rnd(3), t0, t1;
        make(&A, 2 + rnd(3)); A.stop = 0;
        for (i = 0; i < 3; i++) A.p[i].v[P_ARP_SW] = 0;
        begin(&A, lb); go(); run_to(40 * 384); nb = ln;
        begin(&A, la); go(); run_to(20 + rnd(6 * 384));
        if (n & 1) {                                    /* one bar */
            bar = pl.rhy.bars; n434_player_loop(&pl, LP_BAR); t0 = (bar + 1) * 384; t1 = t0 + k * 384;
            run_to(t1 - 100); CHECK(pl.loop == LP_BAR && pl.song_pos == pl.song_pos, "off"); n434_player_loop(&pl, LP_OFF);
            run_to(t1 + 12 * 384);
            for (i = 0; i < k; i++) CHECK(alike(la, ln, t0 + i * 384, lb, nb, bar * 384, 384, 3), "%d: drums in round %d of a bar", n, i);
            CHECK(alike(la, ln, t1, lb, nb, t0, 11 * 384, 3), "%d: drums after LOOP BAR", n);
            CHECK(alike(la, ln, t1 + 4 * 384, lb, nb, t0 + 4 * 384, 7 * 384, 0), "%d: tracks after LOOP BAR", n);
        } else {                                        /* a line, TIMES and all */
            int pos = pl.song_pos, st = pl.song_line;
            len = pl.song_len * pl.line.times; t0 = (st + len) * 384;
            n434_player_loop(&pl, LP_LINE); CHECK(pl.loop == LP_LINE, "no loop");
            run_to(t0 + k * len * 384 - 100); CHECK(pl.song_pos == pos, "%d: line %d, not %d", n, pl.song_pos, pos);
            n434_player_loop(&pl, LP_OFF); run_to(t0 + (k * len + 10) * 384);
            CHECK(alike(la, ln, t0 + k * len * 384, lb, nb, t0, 9 * 384, 3), "%d: drums after LOOP LINE", n);
            for (i = 0; i < k; i++) CHECK(alike(la, ln, t0 + i * len * 384, lb, nb, st * 384, len * 384 - 24, 3), "%d: drums in round %d of a line", n, i);
        }
    }
    /* LOOP and a next number: that one goes first, and LOOP is off */
    for (n = 0; n < 20; n++) {
        make(&A, 3); make(&B, 2); begin(&A, la); go(); run_to(100); n434_player_loop(&pl, n & 1 ? LP_BAR : LP_LINE); pl.nx = NX_END;
        run_to(20 * 384); CHECK(takes == 1 && pl.loop == LP_OFF, "LOOP keeps it out");
        A.stop = 2; begin(&A, la); go(); run_to(100); n434_player_loop(&pl, LP_LINE); pl.nx = NX_SONG; run_to(40 * 384); CHECK(!takes, "LOOP: by itself it doesn't come");
    }
    /* side steps: the synth tracks play on untouched, and the drums are back on the bar where they would have been */
    for (n = 0; n < 200; n++) {
        int t, up, back, q = n % 3;
        make(&A, rnd(2) * (1 + rnd(4))); A.stop = 0; for (i = 0; i < 4; i++) A.song[i].once = 0;
        begin(&A, lb); go(); run_to(40 * 384); nb = ln;
        begin(&A, la); go(); t = 20 + rnd(6 * 384); run_to(t); t = now();
        n434_player_trip(&pl, q ? rnd(88) : -1, (uint32_t)n + 1u);
        up = t + (rnd(2) ? 1 : rnd(3 * 384)); run_to(up); up = now(); n434_player_trip_end(&pl);
        back = (up / 384 + 1) * 384; if (q && back < (t / 384 + 2) * 384) back = (t / 384 + 2) * 384;   /* (another rhythm waits for the bar and then lasts at least one) */
        run_to(back + 14 * 384);
        CHECK(!pl.trip, "%d: never back", n);
        CHECK(alike(la, ln, 0, lb, nb, 0, back + 13 * 384, 0), "%d: the tracks changed", n);
        CHECK(alike(la, ln, 0, lb, nb, 0, q ? (t / 384 + 1) * 384 : t - 1, 3), "%d: the drums changed too soon", n);
        CHECK(alike(la, ln, back, lb, nb, back, 13 * 384, 3), "%d: the drums aren't back (q %d, song %d)", n, q, A.song[0].times);
    }
    /* a rhythm is recorded, REC again: it goes on without a gap, in time */
    for (n = 0; n < 60; n++) {
        int32_t l[16], r[16]; int len = 16 << rnd(2), t, prev = -1, gaps = 0, hits = 0, step;
        begin(&A, la); pl.rgrid = 4; n434_swing = 50;
        n434_player_ext_ticks(&pl, 0);
        n434_player_rec_start(&pl, REC_RHYTHM, 1, len);
        for (i = 0; i < 30000 && pl.rec.mode == REC_COUNT; i++) { n434_player_ext_ticks(&pl, 1); n434_player_render(&pl, l, r, 16); }
        step = n434_arp_step_ticks(4, 0);
        ln = 0;
        for (i = 0; i < step * len * 2; i++) {
            if (i % (step * 4) == 0 && i < step * len) { n434_player_key(&pl, 36, 1, 100); }
            if (i % (step * 4) == step) n434_player_key(&pl, 36, 0, 0);
            n434_player_ext_ticks(&pl, 1); n434_player_render(&pl, l, r, 16);
        }
        t = rnd(step * 8); for (i = 0; i < t; i++) { n434_player_ext_ticks(&pl, 1); n434_player_render(&pl, l, r, 16); }
        n434_player_rec_stop_go(&pl);
        CHECK(pl.rhy.running, "%d: the rhythm stops with the recording", n);
        ln = 0;
        for (i = 0; i < step * 40; i++) {
            int was = ln; n434_player_ext_ticks(&pl, 1); n434_player_render(&pl, l, r, 16);
            for (; was < ln; was++) if (la[was].k == 3 && la[was].n == 36 && la[was].v) { hits++; if (prev >= 0 && i - prev != step * 4) gaps++; prev = i; }
        }
        CHECK(hits >= 9 && !gaps, "%d: %d hits, %d out of time", n, hits, gaps);
        (void)prev;
    }
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
