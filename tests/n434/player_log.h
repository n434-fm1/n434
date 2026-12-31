/* SPDX-License-Identifier: GPL-3.0-only */
/* For test_next.c and test_groove.c: the player with the sound left out. Every note that would sound goes into a list, with its place in ticks;
 * make() thinks of a number, begin(), go() and run_to() play it. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_player.h"
#include "../../firmware/src/n434/n434_presets.h"
#include "../../firmware/src/n434/n434_arp_data.h"
static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; if (fails < 30) { printf("FAIL l%d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static N434Player pl;
typedef struct { int t, k, n, v; } Ev;                 /* tick, track (3 = drums), note, velocity (0 = off) */
#define MAXEV 200000
static Ev *lg; static int ln;
static Ev la[MAXEV], lb[MAXEV];
static int now(void) { return pl.rhy.running ? pl.rhy.bars * 384 + pl.rhy.bar : -1; }
static void ev(int k, int n, int v) { if (ln < MAXEV) { Ev e = { now(), k, n, v }; lg[ln++] = e; } }
static int trk(const N434FxSynth *s) { int k = 0; while (k < 2 && &pl.part[k].synth != s) k++; return k; }
static void on_(N434FxSynth *s, int n, int v) { ev(trk(s), n, v); }
static void off_(N434FxSynth *s, int n) { ev(trk(s), n, 0); }
static void hit_(N434Drums *d, const N434DrumSet *s, int n, int v) { (void)d; (void)s; ev(3, n, v); }
#define n434fx_note_on on_
#define n434fx_note_off off_
#define n434_drums_hit hit_
#define n434fx_quiet(a, b) 1
#define n434fx_render(...) ((void)0)
#define n434_effects_insert(...) ((void)0)
#define n434_effects_reverb(...) ((void)0)
#define n434_drums_render(...) ((void)0)
#include "../../firmware/src/n434/n434_player.c"

static uint32_t x = 7; static int rnd(int n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (int)(x % (uint32_t)n); }
typedef struct { N434Patch p[3]; N434Roll pat[3 * N434_NPAT]; N434SongLine song[N434_SONG_LINES]; int stop, swing, transp, style, grid; } Num;
static Num A, B; static N434Roll *spare;
static void make(Num *u, int lines)                     /* any number at all */
{
    memset(u, 0, sizeof *u);
    u->swing = rnd(2) ? 50 : 50 + rnd(26); u->transp = rnd(25) - 12; u->style = rnd(88); u->grid = rnd(9); u->stop = rnd(3);
    int bpm = 700 + rnd(1200);
    for (int k = 0; k < 3; k++) {
        N434Patch *p = &u->p[k];
        n434_preset_load(rnd(160), p); p->v[P_TEMPO] = (uint16_t)bpm;
        p->v[P_ARP_SW] = (uint16_t)rnd(2); p->v[P_ARP_STYLE] = (uint16_t)rnd(64); p->v[P_ARP_GRID] = (uint16_t)rnd(9); p->v[P_ARP_MOTIF] = (uint16_t)rnd(9);   /* (not the random one) */
       
        p->v[P_ARP_DUR] = (uint16_t)rnd(12); p->v[P_ARP_OCT] = (uint16_t)(61 + rnd(7)); p->v[P_CHORD_SW] = (uint16_t)rnd(2); p->v[P_CHORD_FORM] = (uint16_t)rnd(64);
        for (int q = 0; q < N434_NPAT; q++) {
            N434Roll *r = &u->pat[k * N434_NPAT + q];
            n434_roll_init(r); r->bars = (uint8_t)(1 << rnd(3));
            for (int i = rnd(20); i > 0; i--) n434_roll_put(r, rnd(64), 40 + rnd(30), 1 + rnd(16), 1 + rnd(127));
        }
    }
    for (int i = 0; i < lines; i++) { N434SongLine l = { { (uint8_t)rnd(17), (uint8_t)rnd(17), (uint8_t)rnd(17), (uint8_t)rnd(89) }, (uint8_t)rnd(16), (uint8_t)(1 + rnd(3)) }; u->song[i] = l; }
}
static void put_in(N434Player *p, const Num *u, N434Roll *to)
{
    memcpy(to, u->pat, sizeof u->pat); memcpy(p->song, u->song, sizeof p->song);
    p->song_stop = u->stop; n434_swing = u->swing; p->rtransp = u->transp; p->rstyle = u->style; p->rgrid = u->grid;
    for (int k = 0; k < 3; k++) p->part[k].pat = to + k * N434_NPAT;
    for (int k = 0; k < 3; k++) n434_player_part_patch(p, k, &u->p[k]);
}
static int takes, take_t;
static int take(N434Player *p)                          /* as nx_take in app_live.inc */
{
    N434Roll *was = p->part[0].pat;
    if (p->rhy.running) p->rhy_mode = RHY_MANUAL;
    for (int k = 0; k < 3; k++) { n434_player_part_hold(p, k, 0); n434_player_part_panic(p, k); }
    put_in(p, &B, spare); spare = was;
    takes++; take_t = now(); return 1;
}
static void begin(const Num *u, Ev *l) { static N434Roll other[3 * N434_NPAT]; n434_player_init(&pl, 44100); spare = other; pl.nx_take = take; put_in(&pl, u, pl.part[0].pat); n434_player_set_ext(&pl, 1); takes = 0; take_t = -9; lg = l; ln = 0; }
static void go(void) { if (pl.song[0].times) n434_player_song_start(&pl, 0); else n434_player_rhythm_toggle(&pl); int32_t l[16], r[16]; n434_player_render(&pl, l, r, 16); }
static void run_to(int t) { int32_t l[16], r[16]; int g = 0; while (pl.rhy.running && now() < t && g++ < 400000) { n434_player_ext_ticks(&pl, 1); n434_player_render(&pl, l, r, 16); } }
