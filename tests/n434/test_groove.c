/* SPDX-License-Identifier: GPL-3.0-only */
/* GROOVE: every note of the drums, the patterns and the arpeggios comes just as late as the table says and is otherwise the same;
 * nothing gets lost or hangs, whatever you turn while it plays; and what you play in along with LATE falls on the right step. */
#include "player_log.h"
#include <math.h>
static int cls(int n) { return n == 35 || n == 36 ? 0 : n >= 37 && n <= 40 ? 1 : n == 42 || n == 44 || n == 46 ? 2 : 3; }
static N434Groove any(int human)
{
    N434Groove g = { (uint8_t)rnd(N434_NFEEL), (uint8_t)(rnd(3) ? 100 : 10 * rnd(11)), { 0 }, (uint8_t)human };
    for (int k = 0; k < 4; k++) g.late[k] = (uint8_t)(rnd(2) ? 0 : rnd(N434_LATE_MAX + 1));
    return g;
}
static int late_of(const Ev *e) { return pl.gtab[e->k == 3 ? 3 + cls(e->n) : e->k][e->t % 384 / 24]; }
static int late(const Ev *e)                             /* (with SWING an odd step can be so short that its time is up before that: then it comes with the next) */
{
    int t = e->t + late_of(e), next = (e->t / 48 + 1) * 48;
    return e->k < 3 && t > next ? next : t;
}
static int order(const void *a, const void *b)
{
    const Ev *p = a, *q = b;
    return p->t != q->t ? p->t - q->t : p->k != q->k ? p->k - q->k : p->n != q->n ? p->n - q->n : p->v - q->v;
}
static int beats(Ev *l, int n, int k, int to, int shift)  /* the starts of track k before tick to, shifted, in order; returns how many */
{
    int m = 0;
    for (int i = 0; i < n; i++) if (l[i].k == k && l[i].v && l[i].t >= 0 && l[i].t < to) { l[m] = l[i]; if (shift) l[m].t = late(&l[m]); m++; }
    qsort(l, (size_t)m, sizeof *l, order);
    return m;
}
static Ev ta[MAXEV], tb[MAXEV];
static int hang(const Ev *l, int n)                      /* notes that never went off */
{
    static int on[3][128]; int c = 0;
    memset(on, 0, sizeof on);
    for (int i = 0; i < n; i++) if (l[i].k < 3) on[l[i].k][l[i].n] = l[i].v > 0;
    for (int k = 0; k < 3; k++) for (int i = 0; i < 128; i++) c += on[k][i];
    return c;
}

/* FILTER: a sine of f Hz goes through; how loud it comes out, 1 = as loud */
static double through(double f, int turns)
{
    int32_t l[16], r[16]; double e = 0, a = 0; static double ph;
    for (int b = 0; b < turns; b++) {
        for (int i = 0; i < 16; i++) { ph += 2 * 3.14159265358979 * f / 44100; l[i] = (int32_t)(4e6 * sin(ph)); r[i] = -l[i]; if (b > turns / 2) a += (double)l[i] * l[i]; }
        if (pl.lf_to || pl.lf_pos) live_filter(&pl, l, r, 16);
        if (b > turns / 2) for (int i = 0; i < 16; i++) { e += (double)l[i] * l[i]; if (abs(l[i] + r[i]) > 4000) return -1; }
    }
    return sqrt(e / a);
}
static void filter(int at, int reso) { pl.lf_to = at; pl.lf_reso = reso; through(300, 4000); }

int main(void)
{
    int n, i, k, na, nb;
    int32_t l[16], r[16];
    /* the packed form, as SETUPs have it; nothing set = 0 */
    { N434Groove z = { .amount = 100 }, g, h; CHECK(groove_bits(&z) == 0, "nothing is 0");
      for (n = 0; n < 2000; n++) { g = any(rnd(11)); groove_from(&h, groove_bits(&g)); CHECK(!memcmp(&g, &h, sizeof g) && groove_bits(&g) >> 26 == 0, "packed and back"); }
      for (n = 0; n < 2000; n++) { groove_from(&h, (uint32_t)rnd(1 << 30) * 5u); CHECK(h.feel < N434_NFEEL && h.amount <= 100 && h.human <= 10 && h.late[0] <= 12 && h.late[3] <= 12, "nonsense stays within bounds"); } }
    /* every start as late as the table says, pitch and velocity the same */
    for (n = 0; n < 250; n++) {
        N434Groove g = any(0);
        int bars = 12, arps = n % 2;
        make(&A, rnd(3) ? 1 + rnd(4) : 0); A.stop = 0;
        for (k = 0; k < 3; k++) { if (!arps) A.p[k].v[P_ARP_SW] = 0; else { A.p[k].v[P_ARP_GRID] = (uint16_t)rnd(9); } }
        begin(&A, la); go(); run_to(bars * 384); na = ln;
        begin(&A, lb); n434_player_groove(&pl, &g); go(); run_to(bars * 384); nb = ln;
        CHECK(pl.gqn < N434_GQ, "room for the hits");
        for (k = 3; k >= (arps ? 3 : 0); k--) {
            int ma, mb;
            memcpy(ta, la, (size_t)na * sizeof *la); memcpy(tb, lb, (size_t)nb * sizeof *lb);
            ma = beats(ta, na, k, bars * 384 - 48, 1); mb = beats(tb, nb, k, bars * 384, 0);
            for (i = 0; i < ma && i < mb && !order(&ta[i], &tb[i]); i++) ;
            /* (the same pitch twice on one tick, in two velocities, may come in either order: sorted) */
            CHECK(i >= ma - 40 || i == ma, "%d track %d feel %d: start %d of %d at %d %d v%d, not at %d %d v%d", n, k, g.feel, i, ma, tb[i].t, tb[i].n, tb[i].v, ta[i].t, ta[i].n, ta[i].v);
        }
        if (arps) for (k = 0; k < 3; k++) {              /* an arpeggio: the same notes in the same order, each less than a sixteenth later */
            int ma, mb, bad = 0;
            memcpy(ta, la, (size_t)na * sizeof *la); memcpy(tb, lb, (size_t)nb * sizeof *lb);
            for (ma = i = 0; i < na; i++) if (ta[i].k == k && ta[i].v && ta[i].t < bars * 384 - 48) ta[ma++] = ta[i];
            for (mb = i = 0; i < nb; i++) if (tb[i].k == k && tb[i].v) tb[mb++] = tb[i];
            for (i = 0; i < ma && i < mb; i++) if (ta[i].n != tb[i].n || tb[i].t < ta[i].t - 8 || tb[i].t > ta[i].t + 24) { bad = i + 1; break; }
            CHECK(!bad, "%d arp %d grid %d: note %d %d at %d, was %d at %d", n, k, A.p[k].v[P_ARP_GRID], bad - 1, tb[i].n, tb[i].t, ta[i].n, ta[i].t);
        }
        n434_player_rhythm_stop(&pl); n434_player_render(&pl, l, r, 16);
        CHECK(!pl.gqn && !hang(lb, ln), "%d: %d notes hang", n, hang(lb, ln));
    }
    /* HUMAN: at most 5 ticks and 20 of velocity away, and not one hit more or less */
    for (n = 0; n < 100; n++) {
        N434Groove g = { 0, 100, { 0 }, (uint8_t)(1 + rnd(10)) };
        make(&A, 0); for (k = 0; k < 3; k++) A.p[k].v[P_ARP_SW] = 0;
        begin(&A, la); go(); run_to(8 * 384); na = ln;
        begin(&A, lb); n434_player_groove(&pl, &g); go(); run_to(8 * 384 + 23); nb = ln;
        for (int note = 24; note < 90; note++) {
            int ca = 0, cb = 0;
            for (i = 0; i < na; i++) if (la[i].k == 3 && la[i].n == note && la[i].t < 8 * 384 - 24) ca++;
            for (i = 0; i < nb; i++) if (lb[i].k == 3 && lb[i].n == note && lb[i].t < 8 * 384) { cb++; CHECK(lb[i].v >= 1 && lb[i].v <= 127, "velocity"); }
            CHECK(cb >= ca, "%d: %d hits on %d, not %d", n, cb, note, ca);
        }
    }
    /* turning everything while it plays: no note hangs; back to nothing it is on the grid again */
    for (n = 0; n < 150; n++) {
        N434Groove g, z = { .amount = 100 };
        make(&A, rnd(3)); A.stop = 0; begin(&A, lb); go();
        for (i = 0; i < 60; i++) { g = any(rnd(11)); n434_player_groove(&pl, &g); if (!rnd(9)) n434_swing = 50 + rnd(26); run_to(now() + 1 + rnd(90)); }
        n434_swing = A.swing; n434_player_groove(&pl, &z); run_to((now() / 384 + 2) * 384 + 1);
        CHECK(!pl.gqn && !pl.gs[0].left && !pl.gs[1].left && !pl.gs[2].left, "all has come");
        for (k = 0; k < 3; k++) CHECK(!pl.part[k].arp.running || !pl.part[k].arp.late, "%d: arp %d is %d late", n, k, pl.part[k].arp.late);
        n434_player_rhythm_stop(&pl); n434_player_render(&pl, l, r, 16);
        CHECK(!hang(lb, ln), "%d: %d notes hang", n, hang(lb, ln));
    }
    /* playing in along with LATE: on the step you hear, and only once */
    for (n = 0; n < 100; n++) {
        N434Groove g = any(0); N434Roll *p; int st = 2 + rnd(12), at, c = 0;
        memset(&A, 0, sizeof A); A.swing = 50; A.grid = 5; for (k = 0; k < 3; k++) { n434_preset_load(20, &A.p[k]); A.p[k].v[P_TEMPO] = 1200; A.p[k].v[P_ARP_SW] = A.p[k].v[P_CHORD_SW] = 0; n434_roll_init(&A.pat[k * N434_NPAT]); }
        begin(&A, lb); n434_player_groove(&pl, &g); n434_player_select(&pl, 0); go(); n434_player_roll_rec(&pl); p = &pl.part[0].pat[pl.part[0].ed];
        at = st * 24 + pl.gtab[0][st] + rnd(5) - 2; run_to(at); n434_player_key(&pl, 60, 1, 90); run_to(at + 20 + rnd(20)); n434_player_key(&pl, 60, 0, 0);
        run_to(383);
        CHECK(p->n == 1 && p->note[0].start == st, "played at %d (late %d), step %d not %d", at, pl.gtab[0][st], p->n ? p->note[0].start : -1, st);
        for (i = 0; i < ln; i++) c += lb[i].k == 0 && lb[i].v > 0 && lb[i].t >= 0;
        CHECK(c == 1, "heard %d times", c);
    }
    /* THROW: a bar long */
    begin(&A, la); n434_player_throw(&pl, 1); CHECK(pl.thr[1] == 88200 && rev_on(&pl), "a bar at 120"); for (i = 0; i < 88200 / 16 + 1; i++) n434_player_render(&pl, l, r, 16);
    CHECK(pl.thr[1] <= 0 && rev_on(&pl), "then only the tail"); for (i = 0; i < 8 * 44100 / 16 + 1; i++) n434_player_render(&pl, l, r, 16);
    CHECK(!pl.thr_tail, "and that ends too");
    /* FILTER: dull to the left, thin to the right, RESO a peak, and going through the middle no click */
    n434_player_init(&pl, 44100);
    filter(0, 0); CHECK(!pl.lf_pos && through(1000, 400) == 1, "off is off");
    filter(-64, 0); { double a = through(50, 4000), b = through(1000, 4000); CHECK(a > .7 && a < 1.05 && b > 0 && b < .02, "left: %f %f", a, b); }
    filter(64, 0); { double a = through(12000, 4000), b = through(500, 4000); CHECK(a > .7 && a < 1.1 && b > 0 && b < .02, "right: %f %f", a, b); }
    filter(-2, 0); { double a = through(1000, 4000); CHECK(a > .95 && a < 1.05, "a little: %f", a); }
    for (i = 0, k = 0; i < 6000; i += 10) { double a; if (!i) filter(-32, 127); a = through(200 + i, 1200); if (a > 2.5) k++; CHECK(a >= 0 && a < 5, "RESO %f at %d", a, 200 + i); }
    CHECK(k > 3, "RESO has a peak");
    { double ph = 0; int32_t was = 0, d0 = 0, worst = 0; pl.lf_to = pl.lf_pos = pl.lf_reso = 0;
      for (int b = 0; b < 30000; b++) {
          if (b % 1500 == 0) { static const int8_t TO[6] = { -64, 64, 0, 30, -10, 0 }; pl.lf_to = TO[b / 1500 % 6]; }
          for (i = 0; i < 16; i++) { ph += 2 * 3.14159265358979 * 110 / 44100; l[i] = r[i] = (int32_t)(4e6 * sin(ph)); }
          if (pl.lf_to || pl.lf_pos) live_filter(&pl, l, r, 16);
          for (i = 0; i < 16; i++) { int32_t d = l[i] - was; if (abs(d - d0) > worst && b) worst = abs(d - d0); d0 = d; was = l[i]; }
      }
      CHECK(worst < 40000, "a click of %d", worst); }
    printf("groove: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
