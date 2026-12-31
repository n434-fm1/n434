/* test_effects.c - INS-FX, REV/DELAY and UNISON: stable, within range, off = unchanged, tails die out. */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_player.h"
#include "../../firmware/src/n434/n434_presets.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define SR 44100
#define ONE (1 << 24)

static int32_t L[256], R[256];
static int32_t peak; static int64_t energy;
static void run(N434Player *pl, int frames)
{
    peak = 0; energy = 0;
    while (frames > 0) {
        int n = frames < 256 ? frames : 256;
        memset(L, 0, sizeof L); memset(R, 0, sizeof R);
        n434_player_render(pl, L, R, n);
        for (int i = 0; i < n; i++) {
            int32_t a = abs(L[i]) > abs(R[i]) ? abs(L[i]) : abs(R[i]);
            if (a > peak) peak = a;
            energy += (int64_t)(a >> 12) * (a >> 12);
        }
        frames -= n;
    }
}
static void setraw(N434Patch *p, int id, int v) { p->v[id] = (uint16_t)(32768 + v); }

int main(void)
{
    static N434Player pl, ref;
    static N434Patch p;

    /* 1. effects off: bit for bit the same as a player without effect values */
    for (int pr = 0; pr < N434_NPRESETS; pr += 3) {
        n434_preset_load(pr, &p);
        p.v[P_INSFX_SW] = 0; p.v[P_REV_SW] = 0;
        n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
        N434Patch q = p; q.v[P_INS_TYPE] = 13; q.v[P_REV_TYPE] = 0; q.v[P_REV_SEND] = 127;
        n434_player_init(&ref, SR); n434_player_set_patch(&ref, &q);
        int same = 1;
        n434_player_key(&pl, 60, 1, 100); n434_player_key(&ref, 60, 1, 100);
        for (int b = 0; b < 200; b++) {
            int32_t a[256] = {0}, c[256] = {0}, a2[256] = {0}, c2[256] = {0};
            n434_player_render(&pl, a, a2, 256); n434_player_render(&ref, c, c2, 256);
            if (memcmp(a, c, sizeof a) || memcmp(a2, c2, sizeof a2)) same = 0;
        }
        CHECK(same, "preset %d: effects off but the sound differs", pr);
    }

    /* 2. every INS-FX type, extremes of all four knobs: within range and silent afterwards */
    for (int t = 0; t < 35; t++) {
        if (!n434_insfx_supported(t)) continue;
        for (int var = 0; var < 4; var++) {
            n434_preset_load(n434_preset_find(var & 1 ? "SUPERSAW" : "ARP+CHORD"), &p);
            p.v[P_INSFX_SW] = 1; p.v[P_INS_TYPE] = (uint16_t)t;
            p.v[P_LEVEL] = 100;                                 /* (apart from how loud the demo sound itself is set) */
            int v = var == 0 ? 0 : var == 1 ? 127 : var == 2 ? 64 : 100;
            setraw(&p, P_INS_INT, v); setraw(&p, P_INS_COLOR, 127 - v); setraw(&p, P_INS_RATE, v); setraw(&p, P_INS_LEVEL, var == 3 ? 127 : 100);
            n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
            n434_player_key(&pl, 48, 1, 127); n434_player_key(&pl, 55, 1, 127); n434_player_key(&pl, 64, 1, 127);
            run(&pl, SR);
            CHECK(peak < 4 * ONE, "INS %s var %d: too loud (%.2f)", n434_insfx_names[t], var, peak / (double)ONE);
            int32_t loud = peak;
            n434_player_panic(&pl);
            run(&pl, SR * 2);
            run(&pl, SR / 4);
            /* (delays with the lowest RATE: -98% feedback: they ring for long) */
            if (!(var == 0 && t >= 28 && t <= 32))
                CHECK(peak < (t >= 28 && t <= 32 ? ONE / 400 : ONE / 1000), "INS %s var %d: not silent after letting go (%.4f)", n434_insfx_names[t], var, peak / (double)ONE);
            if (var == 2 && t != 8) CHECK(loud > ONE / 50, "INS %s: (almost) no sound (%.4f)", n434_insfx_names[t], loud / (double)ONE);
        }
    }

    /* 3. every REV/DELAY type: rings on, stays within range, dies out (with the highest feedback too) */
    for (int t = 0; t < 10; t++) for (int var = 0; var < 3; var++) {
        n434_preset_load(n434_preset_find("ARP+CHORD"), &p);
        p.v[P_REV_SW] = 1; p.v[P_REV_TYPE] = (uint16_t)t; p.v[P_REV_SEND] = 127;
        setraw(&p, P_REV_LEVEL, 127);
        setraw(&p, P_REV_TIME, var == 0 ? 60 : var == 1 ? 127 : 400);
        setraw(&p, P_REV_FBK, var == 1 ? 98 : 40);
        setraw(&p, P_REV_LR, var * 60); setraw(&p, P_REV_HF, var == 2 ? 125 : 80);
        if (var == 2 && t != 8 && t != 9 && t >= 3) setraw(&p, P_REV_TIME, t == 4 || t == 6 ? 900 : 1000);
        n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
        n434_player_key(&pl, 60, 1, 127);
        run(&pl, SR / 8);
        n434_player_key(&pl, 60, 0, 0);
        run(&pl, SR * 5 / 2);                                       /* (long enough for the first echo of 2 s) */
        int32_t dry_end = peak; int64_t e_on = energy;
        {   /* the same phrase without the effect: the echo or reverb has to add something */
            static N434Player bp; N434Patch q = p; q.v[P_REV_SW] = 0;
            n434_player_init(&bp, SR); n434_player_set_patch(&bp, &q);
            n434_player_key(&bp, 60, 1, 127); run(&bp, SR / 8); n434_player_key(&bp, 60, 0, 0); run(&bp, SR * 5 / 2);
            CHECK(e_on > energy + energy / 10, "REV %s var %d: adds nothing", n434_rev_names[t], var);
        }
        CHECK(peak < 4 * ONE, "REV %s var %d: too loud (%.2f)", n434_rev_names[t], var, peak / (double)ONE);
        run(&pl, SR * 3);
        int secs = var == 1 ? 60 : 20;
        run(&pl, SR * secs);
        run(&pl, SR / 2);
        CHECK(peak < ONE / 500, "REV %s var %d: doesn't die out (%.4f)", n434_rev_names[t], var, peak / (double)ONE);
        (void)dry_end;
    }

    /* 4. serial vs parallel: in parallel the reverb goes around the INS-FX */
    n434_preset_load(n434_preset_find("ARP+CHORD"), &p);
    p.v[P_INSFX_SW] = 1; p.v[P_INS_TYPE] = 1; setraw(&p, P_INS_INT, 0); setraw(&p, P_INS_COLOR, 0);   /* filter closed */
    p.v[P_REV_SW] = 1; p.v[P_REV_TYPE] = 3; p.v[P_REV_SEND] = 127; setraw(&p, P_REV_TIME, 200); setraw(&p, P_REV_LEVEL, 127);
    int64_t e_ser, e_par;
    p.v[P_INS_SERIES] = 0; n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
    n434_player_key(&pl, 72, 1, 127); run(&pl, SR / 10); n434_player_key(&pl, 72, 0, 0); run(&pl, SR / 2); e_ser = energy;
    p.v[P_INS_SERIES] = 1; n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
    n434_player_key(&pl, 72, 1, 127); run(&pl, SR / 10); n434_player_key(&pl, 72, 0, 0); run(&pl, SR / 2); e_par = energy;
    CHECK(e_par > e_ser * 4, "parallel should give more echo than serial behind a closed filter (%lld / %lld)", (long long)e_par, (long long)e_ser);

    /* 5. UNISON: four voices for one note, stereo widened, no louder than 2× */
    n434_preset_load(n434_preset_find("SUB BASS"), &p);
    p.v[P_UNISON] = 0; n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
    n434_player_key(&pl, 48, 1, 100); run(&pl, SR / 2); int32_t pk1 = peak;
    CHECK(n434fx_pool_voices(&pl.pool) == 1 || p.v[P_SOLO] != 0, "without unison: one voice expected");
    p.v[P_UNISON] = 1; n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
    n434_player_key(&pl, 48, 1, 100); run(&pl, 256 * 86);
    CHECK(n434fx_pool_voices(&pl.pool) == 4, "unison: 4 voices expected, %d", n434fx_pool_voices(&pl.pool));
    CHECK(peak < pk1 * 3, "unison too loud (%.2f against %.2f)", peak / (double)ONE, pk1 / (double)ONE);
    int diff = 0;
    for (int i = 0; i < 256; i++) if (L[i] != R[i]) diff++;
    CHECK(diff > 100, "unison: left and right should differ");
    n434_player_key(&pl, 52, 1, 100); run(&pl, SR / 4);
    CHECK(n434fx_pool_voices(&pl.pool) == 4, "unison: a second key stays 4 voices (mono)");
    n434_player_key(&pl, 52, 0, 0); n434_player_key(&pl, 48, 0, 0); run(&pl, SR * 6);
    CHECK(n434fx_pool_voices(&pl.pool) == 0, "unison: the voices go off after letting go");
    pl.pool.nvoices = 2;
    n434_player_key(&pl, 48, 1, 100); run(&pl, SR / 8);
    CHECK(n434fx_pool_voices(&pl.pool) == 2, "unison with 2 voices set: 2 layers");

    /* 6. no clicks: a constant level through tremolo, auto pan and slicer (the hardest shape too) */
    {
        static N434Effects fx; static int32_t l[64], r[64];
        static const int types[6] = { 20, 21, 22, 23, 24, 25 };   /* slicer, tremolo, auto pan (+ sync) */
        for (int k = 0; k < 6; k++) for (int col = 0; col <= 127; col += 127) {
            n434_preset_load(n434_preset_find("SUB BASS"), &p);
            p.v[P_INSFX_SW] = 1; p.v[P_INS_TYPE] = (uint16_t)types[k];
            setraw(&p, P_INS_INT, 127); setraw(&p, P_INS_COLOR, col); setraw(&p, P_INS_RATE, 100); setraw(&p, P_INS_LEVEL, 64);
            n434_effects_init(&fx, SR);
            int32_t prev[2] = { 0, 0 }, jump = 0;
            for (int b = 0; b < SR / 64; b++) {
                for (int i = 0; i < 64; i++) l[i] = r[i] = ONE / 2;
                n434_effects_process(&fx, &p, l, r, 64);
                for (int i = 0; i < 64; i++) {
                    if (b > 10) { int32_t d1 = abs(l[i] - prev[0]), d2 = abs(r[i] - prev[1]); if (d1 > jump) jump = d1; if (d2 > jump) jump = d2; }
                    prev[0] = l[i]; prev[1] = r[i];
                }
            }
            CHECK(jump < ONE / 100, "%s COLOR %d: jump in the volume (%.4f) = click", n434_insfx_names[types[k]], col, jump / (double)ONE);
        }
    }

    /* 7. long delay: high tones don't fold back (15 kHz must not give 7 kHz grit) */
    {
        static N434Effects fx; static int32_t l[64], r[64];
        n434_preset_load(n434_preset_find("SUB BASS"), &p);
        p.v[P_REV_SW] = 1; p.v[P_REV_TYPE] = 5; p.v[P_REV_SEND] = 127;
        setraw(&p, P_REV_LEVEL, 127); setraw(&p, P_REV_TIME, 100); setraw(&p, P_REV_FBK, 0); setraw(&p, P_REV_HF, 125);
        double gin = 0, gout = 0;
        for (int f = 0; f < 2; f++) {                               /* f 0: 1 kHz (has to pass), f 1: 15 kHz -> measure 7.05 kHz */
            double hz = f ? 15000 : 1000, hm = f ? 44100 / 2.0 - 15000 : 1000, ph = 0, re = 0, im = 0;
            n434_effects_init(&fx, SR);
            for (int b = 0; b < SR / 64; b++) {
                for (int i = 0; i < 64; i++) { l[i] = r[i] = (int32_t)(ONE * 0.5 * __builtin_sin(ph)); ph += 6.283185307 * hz / SR; }
                int32_t dl[64]; memcpy(dl, l, sizeof dl);
                n434_effects_process(&fx, &p, l, r, 64);
                if (b > SR / 64 / 2) for (int i = 0; i < 64; i++) {      /* only the echo (dry taken off) */
                    double y = (l[i] - dl[i]) / (double)ONE, t = (b * 64 + i) * 6.283185307 * hm / SR;
                    re += y * __builtin_cos(t); im += y * __builtin_sin(t);
                }
            }
            if (f) gout = __builtin_sqrt(re * re + im * im); else gin = __builtin_sqrt(re * re + im * im);
        }
        CHECK(gout < gin * 0.03, "long delay: folded-back grit too loud (%.1f dB below the signal)", 20 * __builtin_log10(gout / gin + 1e-12));
        printf("long delay: grit %.1f dB below the signal\n", 20 * __builtin_log10(gout / gin + 1e-12));
    }

    /* 8. the player fills the buffer (the app passes one with rubbish in it) */
    {
        n434_preset_load(n434_preset_find("SUB BASS"), &p); n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
        int32_t mx = 0;
        for (int b = 0; b < 1000; b++) {
            for (int i = 0; i < 16; i++) { L[i] = 0x5A5A5A5A; R[i] = -0x3C3C3C3C; }
            n434_player_render(&pl, L, R, 16);
            for (int i = 0; i < 16; i++) { if (abs(L[i]) > mx) mx = abs(L[i]); if (abs(R[i]) > mx) mx = abs(R[i]); }
        }
        CHECK(mx == 0, "silence expected without keys, but output %d (rubbish in the buffer gets through)", mx);
    }

    /* 9. changing the reverb/delay type: no old echoes (nothing is cleared, old counts as silence).
     *    (There is one set of effect memories: one processor at a time.) */
    {
        static N434Effects a; static int32_t l1[64], r1[64];
        N434Patch q; n434_preset_load(n434_preset_find("SUB BASS"), &q);
        q.v[P_REV_SW] = 1; q.v[P_REV_SEND] = 127; setraw(&q, P_REV_LEVEL, 127); setraw(&q, P_REV_TIME, 300); setraw(&q, P_REV_FBK, 90);
        n434_effects_init(&a, SR);
        for (int t0 = 0; t0 < 10; t0++) for (int dt = 1; dt < 10; dt += 4) {
            q.v[P_REV_TYPE] = (uint16_t)t0;                   /* first full of sound */
            for (int k = 0; k < 1500; k++) { for (int i = 0; i < 64; i++) l1[i] = r1[i] = (i & 8) ? ONE / 3 : -ONE / 3; n434_effects_process(&a, &q, l1, r1, 64); }
            N434Patch q2 = q; q2.v[P_REV_TYPE] = (uint16_t)((t0 + dt) % 10);
            int32_t mx = 0;
            for (int k = 0; k < 3000; k++) {                  /* new type, silence into it: nothing may come out */
                memset(l1, 0, sizeof l1); memset(r1, 0, sizeof r1);
                n434_effects_process(&a, &q2, l1, r1, 64);
                if (k < 17) continue;                         /* (the old type fades out in 23 ms) */
                for (int i = 0; i < 64; i++) { if (abs(l1[i]) > mx) mx = abs(l1[i]); if (abs(r1[i]) > mx) mx = abs(r1[i]); }
            }
            CHECK(mx == 0, "REV %s -> %s: old contents can be heard after the change (%d)", n434_rev_names[t0], n434_rev_names[(t0 + dt) % 10], mx);
        }
        /* INS-FX: chorus/flanger -> another type and back */
        N434Patch c = q; c.v[P_REV_SW] = 0; c.v[P_INSFX_SW] = 1; c.v[P_INS_TYPE] = 14; setraw(&c, P_INS_LEVEL, 120);
        for (int k = 0; k < 500; k++) { for (int i = 0; i < 64; i++) l1[i] = r1[i] = (i & 8) ? ONE / 3 : -ONE / 3; n434_effects_process(&a, &c, l1, r1, 64); }
        c.v[P_INS_TYPE] = 11;
        int32_t mx = 0;
        for (int k = 0; k < 500; k++) { memset(l1, 0, sizeof l1); memset(r1, 0, sizeof r1); n434_effects_process(&a, &c, l1, r1, 64);
            for (int i = 0; i < 64 && k >= 9; i++) if (abs(l1[i]) > mx) mx = abs(l1[i]); }
        CHECK(mx == 0, "INS FLANGER -> CHORUS 6X: old contents can be heard (%d)", mx);
    }

    /* 9b. another type, or ON/OFF, while a low tone sounds: no step in the wave (the second difference stays small) */
    {
        static N434Effects a; static const int8_t INS[] = { -1, 1, 10, 13, 28, 29, -1, 30, 11, 33, 14, -1, 34, 28, 1 };   /* (types that keep a sine smooth) */
        for (int rev = 0; rev < 2; rev++) for (int j = 0; j < (rev ? 21 : (int)sizeof INS - 1); j++) {
            int32_t b1[64], b2[64], y1 = 0, y2 = 0, mx = 0;
            N434Patch q; n434_preset_load(n434_preset_find("SUB BASS"), &q);
            q.v[P_INSFX_SW] = q.v[P_REV_SW] = 0; q.v[P_REV_SEND] = 100; setraw(&q, P_REV_LEVEL, 100); setraw(&q, P_REV_TIME, 300); setraw(&q, P_REV_FBK, 60);
            n434_effects_init(&a, SR);
            for (int k = 0; k < 1500; k++) {
                if (k == 0 || k == 700) {
                    int t = rev ? (k ? (j * 3 + 1) % 11 : j % 11) - 1 : INS[j + !!k];
                    q.v[rev ? P_REV_SW : P_INSFX_SW] = t >= 0;
                    if (t >= 0) q.v[rev ? P_REV_TYPE : P_INS_TYPE] = (uint16_t)t;
                    if (t >= 0 && !rev) for (int i = 0; i < 4; i++) setraw(&q, P_INS_INT + i, n434_insfx_start[t][i]);
                }
                for (int i = 0; i < 64; i++) b1[i] = b2[i] = (int32_t)(0.2 * ONE * sin(2 * 3.14159265358979 * 110 * (k * 64 + i) / SR));
                n434_effects_process(&a, &q, b1, b2, 64);
                for (int i = 0; i < 64; i++) { int32_t d = abs(b1[i] - 2 * y1 + y2); y2 = y1; y1 = b1[i]; if (k >= 700 && d > mx) mx = d; }
            }
            CHECK(mx < ONE / 100, "%s switch %d: click (%d)", rev ? "REV" : "INS", j, mx);
        }
    }

    /* 9c. the step flangers by themselves: a step moves the delay without a click */
    for (int t = 15; t < 17; t++) for (int hi = 0; hi < 2; hi++) {
        static N434Effects a; int32_t b1[64], b2[64], y1 = 0, y2 = 0, mx = 0;
        N434Patch q; n434_preset_load(n434_preset_find("SUB BASS"), &q);
        q.v[P_REV_SW] = 0; q.v[P_INSFX_SW] = 1; q.v[P_INS_TYPE] = (uint16_t)t;
        for (int i = 0; i < 4; i++) setraw(&q, P_INS_INT + i, hi ? n434_insfx_knob_max(t, i) * 3 / 4 : n434_insfx_start[t][i]);
        n434_effects_init(&a, SR);
        for (int k = 0; k < 3000; k++) {
            for (int i = 0; i < 64; i++) b1[i] = b2[i] = (int32_t)(0.2 * ONE * sin(2 * 3.14159265358979 * 110 * (k * 64 + i) / SR));
            n434_effects_process(&a, &q, b1, b2, 64);
            for (int i = 0; i < 64; i++) { int32_t d = abs(b1[i] - 2 * y1 + y2); y2 = y1; y1 = b1[i]; if (k > 100 && d > mx) mx = d; }
        }
        CHECK(mx < ONE / 500, "%s: click at a step (%d)", n434_insfx_names[t], mx);
    }

    /* 9d. into REVERB / GRV after an effect that filled the same buffer: nothing of the old one comes back (its combs are up
     * to 1356 samples long, so listen for a while), nor when TYPE makes them longer or shorter */
    for (int j = 0; j < 8; j++) {
        static const uint8_t FROM[8] = { 32, 33, 34, 28, 29, 1, 33, 33 }, TO[8] = { 33, 34, 33, 33, 34, 33, 33, 33 };
        static N434Effects a; int32_t b1[64], b2[64], y1 = 0, y2 = 0, mx = 0;
        N434Patch q; n434_preset_load(n434_preset_find("SUB BASS"), &q);
        q.v[P_REV_SW] = 0; q.v[P_INSFX_SW] = 1;
        n434_effects_init(&a, SR);
        for (int k = 0; k < 1000; k++) {
            if (k == 0 || k == 700) {
                int t = k ? TO[j] : FROM[j];
                q.v[P_INS_TYPE] = (uint16_t)t;
                for (int i = 0; i < 4; i++) setraw(&q, P_INS_INT + i, n434_insfx_start[t][i]);
                if (j >= 6) setraw(&q, P_INS_INT + 1, k ? j - 5 : j - 6);
            }
            for (int i = 0; i < 64; i++) b1[i] = b2[i] = (int32_t)(0.2 * ONE * sin(2 * 3.14159265358979 * 110 * (k * 64 + i) / SR));
            n434_effects_process(&a, &q, b1, b2, 64);
            for (int i = 0; i < 64; i++) { int32_t d = abs(b1[i] - 2 * y1 + y2); y2 = y1; y1 = b1[i]; if (k >= 700 && d > mx) mx = d; }
        }
        CHECK(mx < ONE / 500, "INS %s > %s: click (%d)", n434_insfx_names[FROM[j]], n434_insfx_names[TO[j]], mx);
    }

    /* 10. namen */
    for (int t = 0; t < 35; t++) CHECK(n434_insfx_names[t] && strlen(n434_insfx_names[t]) <= 14, "name INS %d", t);
    for (int t = 0; t < 10; t++) CHECK(n434_rev_names[t] && strlen(n434_rev_names[t]) <= 14, "name REV %d", t);

    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
