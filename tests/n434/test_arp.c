/* test_arp.c - arpeggiator and chords. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static double fabs_(double x) { return x < 0 ? -x : x; }
#include "../../firmware/src/n434/n434_arp.h"
#include "../../firmware/src/n434/n434_arp_data.h"
#include "../../firmware/src/n434/n434_player.h"

#define SR 44100
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* Record of events with the time in samples */
typedef struct { long t; int note, vel; } Ev;
static Ev ev[4096]; static int nev; static long now;
static int32_t lastcut; static int ncut;
static void rec(void *ctx, int note, int vel) { (void)ctx; if (nev < 4096) ev[nev++] = (Ev){ now, note, vel }; }
static void cutrec(void *ctx, int32_t c) { (void)ctx; lastcut = c; ncut++; }
static void run(N434Arp *a, long samples) { for (long i = 0; i < samples; i += 16) { n434_arp_process(a, 16, rec, cutrec, NULL); now += 16; } }
static int ons(int *out, int max) { int n = 0; for (int i = 0; i < nev && n < max; i++) if (ev[i].vel > 0) out[n++] = ev[i].note; return n; }

/* Stijl "1-2-3-2" */
static N434ArpStyle st1232;
static void make_1232(void)
{
    memset(&st1232, 0, sizeof st1232);
    st1232.length = 4; st1232.nrows = 3;
    st1232.orig[0] = 60; st1232.orig[1] = 62; st1232.orig[2] = 64;
    for (int r = 3; r < 16; r++) st1232.orig[r] = 128;
    st1232.grid[0][0] = 100; st1232.grid[1][1] = 100; st1232.grid[2][2] = 100; st1232.grid[1][3] = 100;
}

static void play_motif(int motif, int *out, int n)
{
    static N434Arp a; n434_arp_init(&a, SR); nev = 0; now = 0;
    n434_arp_set(&a, &st1232, 5, motif, 7, 0, 1200);
    int keys[5] = { 60, 62, 64, 65, 67 };                 /* C D E F G */
    for (int i = 0; i < 5; i++) n434_arp_key(&a, keys[i], 1, rec, NULL);
    run(&a, SR * 4);
    int got = ons(out, n);
    CHECK(got == n, "motif %d: %d notes", motif, got);
}

static const char *nm(int n) { static const char *s[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}; return s[n % 12]; }
static void expect(const char *name, const int *got, const char *want)
{
    char buf[128] = ""; for (int i = 0; i < 12; i++) { strcat(buf, nm(got[i])); if (i < 11) strcat(buf, (i % 4 == 3) ? " | " : "-"); }
    CHECK(!strcmp(buf, want), "%s: %s (expected %s)", name, buf, want);
    printf("  %-5s %s\n", name, buf);
}

static void test_manual_motifs(void)
{
    int o[12];
    printf("Examples (style 1-2-3-2, keys C-D-E-F-G):\n");
    play_motif(ARP_UP_L, o, 12); expect("UP.L", o, "C-D-E-D | C-E-F-E | C-F-G-F");
    play_motif(ARP_UP__, o, 12); expect("UP._", o, "C-D-E-D | D-E-F-E | E-F-G-F");
    play_motif(ARP_UD_H, o, 12); expect("Ud.H", o, "C-D-G-D | C-E-G-E | C-F-G-F");
    int o16[16]; play_motif(ARP_UD_H, o16, 16);
    CHECK(o16[12] == 60 && o16[13] == 64 && o16[14] == 67 && o16[15] == 64, "Ud.H round 4 has to be C-E-G-E");
    play_motif(ARP_DN_L, o, 12); expect("dn.L", o, "C-F-G-F | C-E-F-E | C-D-E-D");
}

static void test_few_keys(void)
{
    static N434Arp a; n434_arp_init(&a, SR); nev = 0; now = 0;
    n434_arp_set(&a, &st1232, 5, 0, 7, 0, 1200);
    n434_arp_key(&a, 60, 1, rec, NULL); n434_arp_key(&a, 64, 1, rec, NULL);
    run(&a, SR);
    int o[4]; ons(o, 4);
    CHECK(o[0] == 60 && o[1] == 64 && o[2] == 64 && o[3] == 64, "fewer keys: %d %d %d %d", o[0], o[1], o[2], o[3]);
}

/* Time between notes per grid type, at 120 BPM (quarter = 0.5 s) */
static void test_grid_timing(void)
{
    const double want[9][2] = { {0.5,0.5}, {0.25,0.25}, {0.2917,0.2083}, {0.3333,0.1667}, {0.1667,0.1667},
                                {0.125,0.125}, {0.1458,0.1042}, {0.1667,0.0833}, {0.0833,0.0833} };
    static N434ArpStyle st; memset(&st, 0, sizeof st);
    st.length = 4; st.nrows = 1; st.orig[0] = 60;
    for (int s = 0; s < 4; s++) st.grid[0][s] = 100;
    for (int g = 0; g < 9; g++) {
        static N434Arp a; n434_arp_init(&a, SR); nev = 0; now = 0;
        n434_arp_set(&a, &st, g, 0, 7, 0, 1200);
        n434_arp_key(&a, 60, 1, rec, NULL);
        run(&a, SR * 3);
        long t[8]; int k = 0;
        for (int i = 0; i < nev && k < 8; i++) if (ev[i].vel > 0) t[k++] = ev[i].t;
        double d1 = (t[2] - t[1]) / (double)SR, d2 = (t[3] - t[2]) / (double)SR;
        /* t[1]-t[2] is step 1 (odd) -> check the long/short order */
        double e_even = want[g][0], e_odd = want[g][1];
        CHECK(fabs_(d1 - e_odd) < 0.003 && fabs_(d2 - e_even) < 0.003, "grid %d: %.4f/%.4f s, expected %.4f/%.4f", g, d1, d2, e_odd, e_even);
    }
}

static void test_duration_and_ties(void)
{
    static N434ArpStyle st; memset(&st, 0, sizeof st);
    st.length = 8; st.nrows = 1; st.orig[0] = 60;
    st.grid[0][0] = 100; st.grid[0][1] = N434_ARP_TIE; st.grid[0][2] = N434_ARP_TIE; /* 3 steps long */
    st.grid[0][4] = 90;                                                              /* 1 step */
    int durs[3] = { 2, 7, ARP_DUR_FUL };   /* 50%, 100%, FUL */
    double want0[3] = { 0.125 * 2 + 0.0625, 0.375, 0.5 }, want4[3] = { 0.0625, 0.125, 0.5 };
    for (int k = 0; k < 3; k++) {
        static N434Arp a; n434_arp_init(&a, SR); nev = 0; now = 0;
        n434_arp_set(&a, &st, 5, 0, durs[k], 0, 1200);     /* 16_: step = 0.125 s */
        n434_arp_key(&a, 60, 1, rec, NULL);
        run(&a, SR);
        long on0 = -1, off0 = -1, on4 = -1, off4 = -1;
        for (int i = 0; i < nev; i++) {
            if (ev[i].vel > 0 && on0 < 0) on0 = ev[i].t;
            else if (ev[i].vel == 0 && off0 < 0 && on0 >= 0) off0 = ev[i].t;
            else if (ev[i].vel > 0 && on4 < 0 && off0 >= 0) on4 = ev[i].t;
            else if (ev[i].vel == 0 && off4 < 0 && on4 >= 0) off4 = ev[i].t;
        }
        double g0 = (off0 - on0) / (double)SR, g4 = (off4 - on4) / (double)SR;
        if (durs[k] == ARP_DUR_FUL) { g0 = (on4 - on0) / (double)SR; want0[k] = 0.5; }
        CHECK(fabs_(g0 - want0[k]) < 0.004, "duration %d: first note %.4f s, expected %.4f", durs[k], g0, want0[k]);
        if (durs[k] != ARP_DUR_FUL) CHECK(fabs_(g4 - want4[k]) < 0.004, "duration %d: second note %.4f s, expected %.4f", durs[k], g4, want4[k]);
    }
}

static void test_octave_range(void)
{
    static N434Arp a; n434_arp_init(&a, SR); nev = 0; now = 0;
    n434_arp_set(&a, &st1232, 5, ARP_UP_L, 7, 2, 1200);
    n434_arp_key(&a, 60, 1, rec, NULL); n434_arp_key(&a, 64, 1, rec, NULL); n434_arp_key(&a, 67, 1, rec, NULL);
    run(&a, SR * 3);
    int o[16]; ons(o, 16);
    CHECK(o[0] == 60 && o[4] == 72 && o[8] == 84 && o[12] == 60, "octave range +2: %d %d %d %d", o[0], o[4], o[8], o[12]);
    n434_arp_init(&a, SR); nev = 0; now = 0;
    n434_arp_set(&a, &st1232, 5, ARP_UP_L, 7, -1, 1200);
    n434_arp_key(&a, 60, 1, rec, NULL); n434_arp_key(&a, 64, 1, rec, NULL); n434_arp_key(&a, 67, 1, rec, NULL);
    run(&a, SR * 2); ons(o, 12);
    CHECK(o[0] == 60 && o[4] == 48 && o[8] == 60, "octave range -1: %d %d %d", o[0], o[4], o[8]);
}

static void test_hold_and_stop(void)
{
    static N434Arp a; n434_arp_init(&a, SR); nev = 0; now = 0;
    n434_arp_set(&a, &st1232, 5, 0, 7, 0, 1200);
    n434_arp_set_hold(&a, 1, rec, NULL);
    n434_arp_key(&a, 60, 1, rec, NULL); n434_arp_key(&a, 64, 1, rec, NULL);
    n434_arp_key(&a, 60, 0, rec, NULL); n434_arp_key(&a, 64, 0, rec, NULL);
    run(&a, SR);
    CHECK(a.running && nev > 4, "hold: the arp has to play on after letting go");
    n434_arp_key(&a, 62, 1, rec, NULL);                       /* a new chord replaces it */
    CHECK(a.nkeys == 1 && a.keys[0] == 62, "hold: a new chord has to replace the old one");
    n434_arp_set_hold(&a, 0, rec, NULL);
    n434_arp_key(&a, 62, 0, rec, NULL);
    CHECK(!a.running, "without hold the arp has to stop after letting go");
    int sounding = 0; for (int n = 0; n < 128; n++) sounding += a.refc[n];
    CHECK(sounding == 0, "after stopping %d notes still sound", sounding);
    /* every note-on has a note-off */
    int bal[128] = {0}; for (int i = 0; i < nev; i++) bal[ev[i].note] += ev[i].vel > 0 ? 1 : -1;
    int bad = 0; for (int n = 0; n < 128; n++) if (bal[n] != 0) bad++;
    CHECK(bad == 0, "%d notes without a matching note-off", bad);
}

static void test_chords(void)
{
    uint8_t out[16];
    int n = n434_chord_expand(&n434_chord_forms[0], 60, out, 16);       /* 01 MAJOR at C4: C4 E4 G4 */
    CHECK(n == 3 && out[0] == 60 && out[1] == 64 && out[2] == 67, "chord 01 at C4 is wrong");
    n = n434_chord_expand(&n434_chord_forms[0], 62, out, 16);
    CHECK(n == 3 && out[0] == 62 && out[2] == 69, "chord 01 at D4 has to be 2 semitones higher");
    n = n434_chord_expand(&n434_chord_forms[56], 60, out, 16);          /* 57 MAJ7 LOW: E2 E3 C4 E4 G4 B4 */
    CHECK(n == 6 && out[0] == 40 && out[5] == 71, "chord 57 is wrong");
    n = n434_chord_expand(&n434_chord_forms[63], 60, out, 16);          /* 64 BIG OCT: C2 C3 C4 C5 */
    CHECK(n == 4 && out[0] == 36 && out[3] == 72, "chord 64 is wrong");
    int total = 0; for (int i = 0; i < 64; i++) total += n434_chord_forms[i].count;
    CHECK(total > 200, "chord forms seem to be empty");
}

static void test_ft(void)
{
    static N434Arp a; n434_arp_init(&a, SR); nev = 0; now = 0; ncut = 0;
    n434_arp_set(&a, &st1232, 5, 0, ARP_DUR_FT1, 0, 1200);
    n434_arp_key(&a, 60, 1, rec, NULL); n434_arp_key(&a, 64, 1, rec, NULL); n434_arp_key(&a, 67, 1, rec, NULL);
    run(&a, SR);
    int on = 0; for (int i = 0; i < nev; i++) on += ev[i].vel > 0;
    CHECK(on == 0 && ncut > 4, "Ft1: the arp has to drive the filter, not notes (%d notes, %d filter steps)", on, ncut);
}

/* All 64 built-in styles: valid and playable */
static void test_builtin_styles(void)
{
    for (int i = 0; i < 64; i++) {
        const N434ArpStyle *st = &n434_arp_styles[i];
        CHECK(st->length >= 1 && st->length <= 32 && st->nrows >= 1 && st->nrows <= 16, "style %d invalid", i);
        static N434Arp a; n434_arp_init(&a, SR); nev = 0; now = 0;
        n434_arp_set(&a, st, 5, i % 10, i % 9, (i % 7) - 3, 1300);
        for (int k = 0; k < 6; k++) n434_arp_key(&a, 48 + k * 3, 1, rec, NULL);
        run(&a, SR * 2);
        for (int k = 0; k < 6; k++) n434_arp_key(&a, 48 + k * 3, 0, rec, NULL);
        int on = 0, bal[128] = {0}, bad = 0;
        for (int j = 0; j < nev; j++) { on += ev[j].vel > 0; bal[ev[j].note] += ev[j].vel > 0 ? 1 : -1; }
        for (int n = 0; n < 128; n++) bad += bal[n] != 0;
        CHECK(on > 0 && bad == 0, "style %d: %d notes, %d not ended", i, on, bad);
    }
}

/* The full chain: key -> chord -> arp -> sound */
static void test_player(void)
{
    static N434Player pl; n434_player_init(&pl, SR);
    N434Patch p; n434_patch_init(&p);
    n434_patch_set(&p, P_ARP_SW, 1); n434_patch_set(&p, P_ARP_STYLE, 0);
    n434_patch_set(&p, P_CHORD_SW, 1); n434_patch_set(&p, P_CHORD_FORM, 16);  /* 17 MAJ7 */
    n434_patch_set(&p, P_AENV_R, 20);
    n434_player_set_patch(&pl, &p);
    n434_player_key(&pl, 60, 1, 0);
    static int16_t buf[SR * 2 * 2];
    n434_player_render_s16(&pl, buf, SR);
    long e = 0; for (int i = 0; i < SR * 2; i++) e += buf[i] < 0 ? -buf[i] : buf[i];
    CHECK(e > 1000000, "player: no sound with arp + chord");
    n434_player_key(&pl, 60, 0, 0);
    n434_player_render_s16(&pl, buf, SR);
    CHECK(n434fx_pool_voices(&pl.pool) == 0, "player: %d voices sound on after letting go", n434fx_pool_voices(&pl.pool));
}

int main(void)
{
    make_1232();
    test_manual_motifs();
    test_few_keys();
    test_grid_timing();
    test_duration_and_ties();
    test_octave_range();
    test_hold_and_stop();
    test_chords();
    test_ft();
    test_builtin_styles();
    test_player();
    /* swing: only 08_ and 16_, a pair always adds up to the same */
    n434_swing = 66;
    CHECK(n434_arp_step_ticks(5, 0) == 31 && n434_arp_step_ticks(5, 1) == 17, "swing 16_");
    CHECK(n434_arp_step_ticks(1, 0) + n434_arp_step_ticks(1, 1) == 96, "swing 08_");
    CHECK(n434_arp_step_ticks(7, 0) == 32 && n434_arp_step_ticks(4, 1) == 32, "swing doesn't touch other grids");
    n434_swing = 50;
    CHECK(n434_arp_step_ticks(5, 0) == 24 && n434_arp_step_ticks(1, 1) == 48, "swing 50 = straight");
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
