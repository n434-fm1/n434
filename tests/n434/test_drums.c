/* test_drums.c - drums, rhythm patterns and playing together with the arpeggiator. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_player.h"
#include "../../firmware/src/n434/n434_presets.h"
#include "../../firmware/src/n434/n434_rhythm_data.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define SR 44100

/* counts hits through a hit function of its own */
static int hits[128], nhits;
static long hit_time[4096]; static int hit_note[4096];
static long now;
static void count_hit(void *ctx, int note, int vel) { (void)ctx; (void)vel; hits[note]++; if (nhits < 4096) { hit_time[nhits] = now; hit_note[nhits] = note; } nhits++; }

static int g_hits, g_snare;
static void g_count_hit(void *ctx, int note, int vel) { (void)ctx; (void)vel; g_hits++; if (note == 38) g_snare++; }
static int run_steps(N434Rhythm *r, int steps)          /* tick until so many steps have passed; returns the number of hits */
{
    g_hits = g_snare = 0;
    uint32_t b0 = r->beats;
    while ((int)(r->beats - b0) < steps) n434_rhythm_process(r, 16, g_count_hit, 0);
    return g_hits;
}
static void groove_tests(void)
{
    static N434ArpStyle st; static uint8_t ch[32], ra[32];
    N434Rhythm r;
    memset(&st, 0, sizeof st); st.length = 16; st.nrows = 1; st.orig[0] = 36;
    for (int i = 0; i < 16; i++) st.grid[0][i] = 100;               /* a kick on every step */
    for (int i = 0; i < 32; i++) { ch[i] = 100; ra[i] = 1; }
    n434_rhythm_init(&r, 44100); n434_rhythm_set(&r, &st, 5, 1200); r.chance = ch; r.ratch = ra;
    n434_rhythm_start(&r);
    run_steps(&r, 1);
    CHECK(run_steps(&r, 16) == 16, "groove: 16 steps = 16 hits (%d)", g_hits);
    for (int i = 0; i < 16; i++) ra[i] = 3;
    int n = run_steps(&r, 16);
    CHECK(n >= 46 && n <= 48, "groove: ratchet 3 = 3 hits per step (%d)", n);
    for (int i = 0; i < 16; i++) { ra[i] = 1; ch[i] = 0; }
    run_steps(&r, 1);                                   /* (the last ratchet still runs out) */
    CHECK(run_steps(&r, 16) == 0, "groove: chance 0 = nothing (%d)", g_hits);
    for (int i = 0; i < 16; i++) ch[i] = 50;
    n = run_steps(&r, 160);
    CHECK(n > 50 && n < 110, "groove: chance 50 = about half (%d of 160)", n);
    for (int i = 0; i < 16; i++) ch[i] = 100;
    n434_rhythm_fill(&r, 1); n = run_steps(&r, 8); n434_rhythm_fill(&r, 0);
    CHECK(g_snare >= 15 && n >= 23, "groove: fill = the beat plus a snare roll, 2 per step (%d, snare %d)", n, g_snare);
    int sh = r.shadow;
    n434_rhythm_stutter(&r, 1); run_steps(&r, 12); n434_rhythm_stutter(&r, 0);
    CHECK(r.shadow == (sh + 12) % 16 && r.step == r.shadow, "groove: after stutter go on where the pattern would be now");
    n434_rhythm_restart(&r); run_steps(&r, 1);
    CHECK(r.shadow == 1, "groove: restart begins at step 1");
}

/* the same drum again while it still sounds: no jump at the new hit, and the old one is gone soon after */
static void again_tests(void)
{
    static N434Drums d, one; static N434DrumSet set; static int32_t L[1], R[1], l[1], r[1];
    for (int k = 0; k < n434_drum_nkits; k++) {
        n434_drumset_init(&set, k);
        for (int n = N434_DRUM_LO; n < N434_DRUM_LO + N434_DRUM_N; n++) {
            int model = n434_drum_kits[k].inst[n - N434_DRUM_LO].model;
            if (model == DM_NONE) continue;
            int left = 0; int32_t worst = -(1 << 30), peak = 0;        /* worst: the jump, less the steps this sound makes anyway */
            for (int gap = SR / 20; gap < SR / 7; gap += 397) {
                int32_t before = 0, step = 0;
                n434_drums_init(&d, SR); n434_drums_hit(&d, &set, n, 127);
                for (int i = 0; i < gap; i++) { L[0] = R[0] = 0; n434_drums_render(&d, L, R, 1); if (i > gap - 400 && abs(L[0] - before) > step) step = abs(L[0] - before); before = L[0]; if (abs(L[0]) > peak) peak = abs(L[0]); }
                n434_drums_init(&one, SR); one.rnd = d.rnd;            /* the new hit by itself, with the same noise */
                n434_drums_hit(&d, &set, n, 127); n434_drums_hit(&one, &set, n, 127);
                L[0] = R[0] = l[0] = r[0] = 0; n434_drums_render(&d, L, R, 1); n434_drums_render(&one, l, r, 1);
                if (abs(L[0] - l[0] - before) - step > worst) worst = abs(L[0] - l[0] - before) - step;
                for (int i = 0; i < SR / 20; i++) { L[0] = R[0] = 0; n434_drums_render(&d, L, R, 1); }
                if (n434_drums_active(&d) > left) left = n434_drums_active(&d);
            }
            CHECK(left <= 1, "kit %d note %d again: %d voices left after 50 ms", k, n, left);
            CHECK(worst < peak / 8, "kit %d note %d again: jump %.3f, peak %.3f", k, n, worst / 16777216.0, peak / 16777216.0);
        }
    }
}

int main(void)
{
    static N434Drums d; static N434DrumSet set; static int32_t L[16], R[16];

    /* 1. every instrument of every drum kit: sounds, stays within range, stops */
    for (int k = 0; k < n434_drum_nkits; k++) {
        n434_drumset_init(&set, k);
        for (int n = N434_DRUM_LO; n < N434_DRUM_LO + N434_DRUM_N; n++) {
            int model = n434_drum_kits[k].inst[n - N434_DRUM_LO].model;
            if (model == DM_NONE) continue;
            for (int variant = 0; variant < 3; variant++) {            /* default, extremes of tune/decay/tone */
                N434DrumTone *t = &set.tone[n - N434_DRUM_LO];
                t->tune = variant == 1 ? 88 : variant == 2 ? 40 : 64;
                t->decay = variant == 1 ? 127 : variant == 2 ? 0 : 64;
                t->tone = variant == 1 ? 127 : variant == 2 ? 0 : 64;
                n434_drums_init(&d, SR);
                n434_drums_hit(&d, &set, n, 127);
                int32_t peak = 0; long len = 0;
                for (int b = 0; b < SR * 13 / 16 && n434_drums_active(&d); b++) {
                    memset(L, 0, sizeof L); memset(R, 0, sizeof R);
                    n434_drums_render(&d, L, R, 16);
                    for (int i = 0; i < 16; i++) { int32_t a = abs(L[i]); if (a > peak) peak = a; }
                    len += 16;
                }
                CHECK(peak > (1 << 24) / 200, "kit %d note %d (%s) variant %d: too soft (%d)", k, n, n434_drum_model_names[model], variant, peak);
                CHECK(peak < (1 << 24), "kit %d note %d (%s) variant %d: too loud (%.2f)", k, n, n434_drum_model_names[model], variant, peak / 16777216.0);
                CHECK(!n434_drums_active(&d), "kit %d note %d (%s) variant %d: doesn't stop", k, n, n434_drum_model_names[model], variant);
                CHECK(len < SR * 12, "kit %d note %d variant %d: sounds too long (%ld)", k, n, variant, len);
            }
            n434_drumset_init(&set, k);
        }
    }

    /* 2. mute group: the closed hi-hat chokes the open one */
    n434_drumset_init(&set, 2); n434_drums_init(&d, SR);
    n434_drums_hit(&d, &set, 46, 120);
    for (int b = 0; b < 100; b++) n434_drums_render(&d, L, R, 16);
    n434_drums_hit(&d, &set, 42, 120);
    for (int b = 0; b < 300; b++) n434_drums_render(&d, L, R, 16);   /* ~110 ms */
    { int open = 0; for (int i = 0; i < N434_DRUM_VOICES; i++) open += d.v[i].active && d.v[i].model == DM_HHOB;
      CHECK(open == 0, "open hi-hat not choked"); }

    /* 3. voice stealing: 20 hits at a time, never more than 6 voices */
    n434_drums_init(&d, SR);
    for (int n = 35; n < 55; n++) n434_drums_hit(&d, &set, n, 100);
    CHECK(n434_drums_active(&d) <= N434_DRUM_VOICES, "too many voices");

    /* 4. rhythm patterns: every style, the number of hits per round matches the data */
    for (int st = 0; st < 64; st++) {
        const N434ArpStyle *s = &n434_rhythm_styles[st];
        N434Rhythm r; n434_rhythm_init(&r, SR);
        n434_rhythm_set(&r, s, 5, 1200);
        int expect = 0;
        for (int row = 0; row < s->nrows; row++) for (int k = 0; k < s->length; k++) expect += s->grid[row][k] >= 1 && s->grid[row][k] <= 127;
        memset(hits, 0, sizeof hits); nhits = 0;
        n434_rhythm_start(&r);
        /* exactly one round: length steps of 24 ticks; 120 BPM: 1 tick = 44100*60/(120*96) samples */
        long frames = (long)s->length * 24 * SR * 60 / (120 * 96);
        for (long f = 0; f + 32 <= frames; f += 16) n434_rhythm_process(&r, 16, count_hit, NULL);   /* (just before the next round) */
        CHECK(nhits == expect, "style %d%d.r: %d hits, expected %d", st / 8 + 1, st % 8 + 1, nhits, expect);
        CHECK(s->length == 16 || s->length == 32, "style %d: length %d", st, s->length);
    }

    /* 5. tempo: 4 quarters at 120 BPM last 2 seconds (within 1 block) */
    {
        N434Rhythm r; n434_rhythm_init(&r, SR);
        n434_rhythm_set(&r, &n434_rhythm_styles[0], 5, 1200);         /* kick on every quarter */
        memset(hits, 0, sizeof hits); nhits = 0; now = 0;
        n434_rhythm_start(&r);
        for (long f = 0; f < SR * 4; f += 16) { now = f; n434_rhythm_process(&r, 16, count_hit, NULL); }
        int k = 0; long t[16];
        for (int i = 0; i < nhits && i < 4096 && k < 16; i++) if (hit_note[i] == 36) t[k++] = hit_time[i];
        CHECK(k >= 8, "too few kicks (%d)", k);
        if (k >= 5) CHECK(labs((t[4] - t[0]) - SR * 2) <= 16, "4 quarters last %ld samples, expected %d", t[4] - t[0], SR * 2);
    }

    /* 6. playing together in the player */
    {
        static N434Player pl; N434Patch p;
        n434_player_init(&pl, SR);
        n434_drumset_init(&set, 2);
        n434_preset_load(n434_preset_find("CHORD ARP"), &p);                                       /* CHORD ARP: arp on */
        CHECK(p.v[P_ARP_SW], "CHORD ARP has the arp on");
        n434_player_set_patch(&pl, &p);
        n434_player_rhythm(&pl, &set, 0, 5, 1);                        /* KEY on */
        n434_player_key(&pl, 60, 1, 100);
        CHECK(pl.rhy.running && n434_cur(&pl)->arp.running, "a key starts arp and rhythm together");
        CHECK(pl.rhy.acc == n434_cur(&pl)->arp.acc && pl.rhy.pending == n434_cur(&pl)->arp.pending, "arp and rhythm in step");
        for (int b = 0; b < 1000; b++) n434_player_render(&pl, L, R, 16);
        CHECK(pl.rhy.acc == n434_cur(&pl)->arp.acc, "still in step after 0.36 s");
        n434_player_key(&pl, 60, 0, 0);
        n434_player_render(&pl, L, R, 16);
        CHECK(!pl.rhy.running, "key up: the rhythm stops (KEY mode)");

        /* REC: by hand, goes on after letting go and with another sound */
        n434_player_rhythm_toggle(&pl);
        CHECK(pl.rhy.running && pl.rhy_mode == RHY_MANUAL, "REC starts the rhythm");
        for (int b = 0; b < 37; b++) n434_player_render(&pl, L, R, 16);
        n434_player_key(&pl, 64, 1, 100);                              /* the arp joins in on the next rhythm step */
        CHECK(n434_cur(&pl)->arp.running && !n434_cur(&pl)->arp.pending && n434_cur(&pl)->arp.acc == pl.rhy.acc && n434_cur(&pl)->arp.ticks_left == pl.rhy.ticks_left, "the arp aligns with the rhythm");
        n434_player_key(&pl, 64, 0, 0);
        n434_player_render(&pl, L, R, 16);
        CHECK(pl.rhy.running, "the REC rhythm goes on after letting go");
        n434_preset_load(n434_preset_find("SUPERSAW"), &p); n434_player_set_patch(&pl, &p); n434_player_panic(&pl);
        CHECK(pl.rhy.running, "the REC rhythm goes on with another sound");
        n434_player_rhythm_toggle(&pl);
        CHECK(!pl.rhy.running, "REC stops the rhythm");

        /* REC with a running arp: the rhythm joins in on the next arp step */
        n434_preset_load(n434_preset_find("CHORD ARP"), &p); n434_player_set_patch(&pl, &p);
        n434_player_rhythm(&pl, &set, 0, 5, 0);
        n434_player_key(&pl, 60, 1, 100);
        for (int b = 0; b < 21; b++) n434_player_render(&pl, L, R, 16);
        n434_player_rhythm_toggle(&pl);
        CHECK(pl.rhy.running && pl.rhy.acc == n434_cur(&pl)->arp.acc && pl.rhy.ticks_left == n434_cur(&pl)->arp.ticks_left, "the rhythm aligns with the arp");
        n434_player_key(&pl, 60, 0, 0);
        n434_player_rhythm_stop(&pl);

        /* run for long with everything: no spikes, drum voices stop at the end */
        n434_player_rhythm(&pl, &set, 2, 5, 0); n434_player_rhythm_toggle(&pl);
        int32_t peak = 0;
        for (int b = 0; b < SR * 8 / 16; b++) {
            memset(L, 0, sizeof L); memset(R, 0, sizeof R);
            n434_player_render(&pl, L, R, 16);
            for (int i = 0; i < 16; i++) if (abs(L[i]) > peak) peak = abs(L[i]);
        }
        CHECK(peak < (1 << 24) * 2, "rhythm + sound: peak %.2f", peak / 16777216.0);
        n434_player_rhythm_stop(&pl);
        for (int b = 0; b < SR * 12 / 16; b++) n434_player_render(&pl, L, R, 16);
        CHECK(n434_drums_active(&pl.drums) == 0, "drums silent after stopping");
    }

    groove_tests();
    again_tests();
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
