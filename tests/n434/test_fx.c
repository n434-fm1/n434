/* test_fx.c - the same tests as test_engine.c, for the fixed-point engine. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_fx.h"

#define SR 48000
static int fails = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float L[SR * 4], R[SR * 4];
static int32_t Li[SR * 4], Ri[SR * 4];
static void fx_render(N434FxSynth *s, float *l, float *r, int n)
{
    n434fx_render(s, Li, Ri, n);
    for (int i = 0; i < n; i++) { l[i] = tanhf(Li[i] / 16777216.0f); r[i] = tanhf(Ri[i] / 16777216.0f); }
}

/* Renders n samples and returns the peak; counts NaN/inf. */
static float run(N434FxSynth *s, int n, int *bad)
{
    float peak = 0;
    for (int pos = 0; pos < n; pos += 1024) {
        int k = n - pos < 1024 ? n - pos : 1024;
        fx_render(s, L, R, k);
        for (int i = 0; i < k; i++) {
            if (!isfinite(L[i]) || !isfinite(R[i])) (*bad)++;
            float a = fabsf(L[i]) > fabsf(R[i]) ? fabsf(L[i]) : fabsf(R[i]);
            if (a > peak) peak = a;
        }
    }
    return peak;
}

static void test_all_waves(void)
{
    static const int nvar[7] = { 12, 10, 9, 1, 5, 20, 10 };
    static const int field[7] = { OSC1_SAW, OSC1_SQR, OSC1_PLS, -1, OSC1_TRI, OSC1_SPECT, OSC1_NOISE };
    for (int g = 0; g < 7; g++)
        for (int v = 0; v < nvar[g]; v++)
            for (int sub = 0; sub < 3; sub++) {
                N434Patch p; n434_patch_init(&p);
                n434_patch_set(&p, OSC1_WAVE, g);
                if (field[g] >= 0) n434_patch_set(&p, (N434ParamId)field[g], v);
                n434_patch_set(&p, OSC1_SUB, sub);
                if (g == 3) { n434_patch_set(&p, LFO2_SW, 1); n434_patch_set(&p, OSC1_PWMDEP, 127); }
                static N434FxSynth s; static N434FxPool vp; n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
                int bad = 0;
                n434fx_note_on(&s, 24, 100); n434fx_note_on(&s, 60, 100); n434fx_note_on(&s, 108, 100);
                float pk = run(&s, SR / 4, &bad);
                CHECK(bad == 0, "wave %d var %d sub %d: NaN/inf", g, v + 1, sub);
                CHECK(pk > 0.01f && pk <= 1.0f, "wave %d var %d sub %d: peak %.3f", g, v + 1, sub, pk);
            }
}

static void test_filters(void)
{
    for (int type = 1; type <= 4; type++)
        for (int slope = 0; slope < 2; slope++)
            for (int res = 0; res <= 127; res += 127) {
                N434Patch p; n434_patch_init(&p);
                n434_patch_set(&p, P_FLT_TYPE, type); n434_patch_set(&p, P_FLT_SLOPE, slope);
                n434_patch_set(&p, P_RESO, res); n434_patch_set(&p, P_CUTOFF, 0);
                n434_patch_set(&p, P_FENV_DEPTH, 127); n434_patch_set(&p, P_FENV_A, 60);
                n434_patch_set(&p, P_FENV_D, 60); n434_patch_set(&p, P_FENV_S, 0);
                n434_patch_set(&p, LFO1_SW, 1); n434_patch_set(&p, LFO1_RATE, 127); n434_patch_set(&p, LFO1_D_FILT, 127);
                static N434FxSynth s; static N434FxPool vp; n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
                int bad = 0;
                n434fx_note_on(&s, 36, 127); n434fx_note_on(&s, 96, 127);
                float pk = run(&s, SR, &bad);
                CHECK(bad == 0 && pk <= 1.0f, "filter %d slope %d res %d: bad %d peak %.2f", type, slope, res, bad, pk);
            }
}

/* Random patches: never NaN, always within ±1, voices go off. */
static void test_fuzz(void)
{
    srand(42);
    for (int round = 0; round < 300; round++) {
        N434Patch p;
        for (int i = 0; i < N434_NPARAMS; i++) {
            const N434ParamDesc *d = &n434_params[i];
            p.v[i] = (uint16_t)(d->min + rand() % (d->max - d->min + 1));
        }
        p.v[P_AENV_R] = (uint16_t)(rand() % 80);          /* release short enough for the test */
        p.v[P_LEVEL] = 127;
        static N434FxSynth s; static N434FxPool vp; n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
        s.modwheel = rand() % 32768; s.bend = rand() % 65535 - 32767;
        int bad = 0; float pk = 0;
        for (int k = 0; k < 12; k++) {
            n434fx_note_on(&s, 20 + rand() % 90, 1 + rand() % 127);
            float a = run(&s, 1000 + rand() % 4000, &bad); if (a > pk) pk = a;
            if (rand() & 1) n434fx_note_off(&s, 20 + rand() % 90);
        }
        n434fx_all_off(&s);
        run(&s, SR * 12, &bad);                       /* long release + key follow can take ~5 s */
        CHECK(bad == 0, "fuzz %d: NaN/inf", round);
        CHECK(pk <= 1.0f, "fuzz %d: peak %.2f", round, pk);
        CHECK(n434fx_active_voices(&s) == 0, "fuzz %d: %d voices hang", round, n434fx_active_voices(&s));
    }
}

/* The attack time has to match the curve (0.0015 × 10^(v/127×3.9) s). */
static void test_attack_time(void)
{
    int vals[3] = { 32, 64, 96 };
    for (int k = 0; k < 3; k++) {
        N434Patch p; n434_patch_init(&p);
        n434_patch_set(&p, OSC1_WAVE, 1);                 /* square wave: peak = envelope */
        n434_patch_set(&p, P_AENV_A, vals[k]); n434_patch_set(&p, P_AENV_S, 127);
        n434_patch_set(&p, P_AMP_VEL, 64);
        static N434FxSynth s; static N434FxPool vp; n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
        n434fx_note_on(&s, 60, 64);
        float want = 0.0015f * powf(10.0f, vals[k] / 127.0f * 3.9f);
        int n = (int)(want * SR * 3) + SR / 10, hit = -1; float peak = 0;
        float *buf = malloc(sizeof(float) * (size_t)n), *rb = malloc(sizeof(float) * (size_t)n);
        if (n > SR * 4) n = SR * 4;
        fx_render(&s, buf, rb, n);
        for (int i = 0; i < n; i++) if (fabsf(buf[i]) > peak) peak = fabsf(buf[i]);
        for (int i = 0; i < n; i++) if (fabsf(buf[i]) >= 0.97f * peak) { hit = i; break; }
        float got = hit / (float)SR;
        CHECK(fabsf(got - want) < want * 0.15f + 0.003f, "attack %d: %.3f s, expected %.3f s", vals[k], got, want);
        free(buf); free(rb);
    }
}

/* Solo + legato: a second note while the first one is held
 * must not restart the envelope. */
static void test_legato(void)
{
    N434Patch p; n434_patch_init(&p);
    n434_patch_set(&p, P_SOLO, 0); n434_patch_set(&p, P_LEGATO, 1);
    n434_patch_set(&p, P_AENV_A, 90); n434_patch_set(&p, P_AENV_S, 127);
    static N434FxSynth s; static N434FxPool vp; n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
    n434fx_note_on(&s, 60, 100);
    int bad = 0; run(&s, SR / 10, &bad);
    float before = s.voice[0].aenv.level;
    n434fx_note_on(&s, 64, 100);
    CHECK(s.voice[0].aenv.level == before && s.voice[0].aenv.stage == 1, "legato restarts the envelope");
    CHECK(n434fx_active_voices(&s) == 1 && s.voice[0].note == 64, "solo uses more than one voice");
    n434fx_note_off(&s, 64);
    CHECK(s.voice[0].note == 60 && !s.voice[0].released, "going back to the held note doesn't work");

    n434_patch_set(&p, P_LEGATO, 0); n434fx_set_patch(&s, &p);
    n434fx_note_on(&s, 67, 100);
    CHECK(s.voice[0].aenv.stage == 1, "without legato the envelope has to restart");
}

/* Band limiting: a sawtooth at a high pitch may have few mirror frequencies. */
static void test_alias(void)
{
    N434Patch p; n434_patch_init(&p);
    n434_patch_set(&p, P_FLT_TYPE, 0);
    static N434FxSynth s; static N434FxPool vp; n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
    n434fx_note_on(&s, 100, 127);                      /* ~2637 Hz */
    int n = 8192; float *buf = malloc(sizeof(float) * 16384), *rb = buf + 8192;
    fx_render(&s, buf, rb, 4096);
    fx_render(&s, buf, rb, n);
    double f0 = 440.0 * pow(2.0, (100 - 69) / 12.0), harm = 0, alias = 0;
    for (int k = 1; k < n / 2; k++) {
        double re = 0, im = 0, f = k * (double)SR / n;
        if (f < 200 || f > 20000) continue;
        if (k % 4) continue;                               /* every 4th bin is enough */
        for (int i = 0; i < n; i++) {
            double w = 0.5 - 0.5 * cos(6.283185307 * i / n);
            re += buf[i] * w * cos(6.283185307 * k * i / n);
            im -= buf[i] * w * sin(6.283185307 * k * i / n);
        }
        double m = re * re + im * im, h = f / f0, dist = fabs(h - floor(h + 0.5)) * f0;
        if (dist < 30) harm += m; else alias += m;
    }
    double db = 10 * log10(alias / harm);
    CHECK(db < -30, "mirror frequencies %.1f dB against the harmonics", db);
    printf("Sawtooth 2637 Hz: mirror frequencies %.1f dB below the harmonics\n", db);
    free(buf);
}

/* notes that could go on for ever: whatever happens in between, letting go ends them */
static void test_let_go(void)
{
    static N434FxSynth s; static N434FxPool vp;
    N434Patch p; int bad = 0;
    n434_patch_init(&p);
    n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
    n434fx_note_on(&s, 60, 100); n434fx_note_on(&s, 64, 100); run(&s, 2000, &bad);
    n434_patch_set(&p, P_SOLO, 1); n434fx_set_patch(&s, &p);
    n434fx_note_off(&s, 60); n434fx_note_off(&s, 64);
    for (int i = 0; i < N434FX_MAX_VOICES; i++) CHECK(!s.voice[i].active || s.voice[i].released, "SOLO on while you hold keys: voice %d hangs", i);
    n434_patch_init(&p); n434_patch_set(&p, P_SOLO, 1); n434_patch_set(&p, P_UNISON, 1);
    n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
    n434fx_note_on(&s, 48, 100); n434fx_note_on(&s, 60, 100); run(&s, 2000, &bad);
    n434fx_set_voices(&vp, 1);                            /* the other layers have to go */
    n434fx_note_off(&s, 60); n434fx_note_off(&s, 48);
    for (int i = 0; i < N434FX_MAX_VOICES; i++) CHECK(!s.voice[i].active || s.voice[i].released, "fewer VOICES with UNISON: voice %d hangs", i);
}

int main(void)
{
    test_let_go();
    test_all_waves();
    test_filters();
    test_fuzz();
    test_attack_time();
    test_legato();
    test_alias();
    printf("%d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
