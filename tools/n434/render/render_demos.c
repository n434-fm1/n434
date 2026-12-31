/*
 * render_demos.c - renders demo patches to WAV, with a list of settings
 * per patch (only what differs from the start sound), so that you can set
 * the same sound on the FM-1.
 *
 *   render_demos <output folder>
 */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef USE_FX
#include "../../../firmware/src/n434/n434_fx.h"
#else
#include "../../../firmware/src/n434/n434_engine.h"
#endif

#ifndef SR
#define SR 48000
#endif

typedef struct { float beat, len; int note, vel; } Ev;

typedef struct {
    const char *file, *title, *desc;
    void (*setup)(N434Patch *p);
    const Ev *ev; int nev;
    float bpm, tail;
} Demo;

#define SET(id, val) n434_patch_set(p, id, val)

/* 1. Bass with -OCT sub and 24 dB filter */
static void d_bas(N434Patch *p) {
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 0); SET(OSC1_SUB, 1);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 38); SET(P_RESO, 35);
    SET(P_FENV_DEPTH, 64 + 32); SET(P_FENV_A, 0); SET(P_FENV_D, 52); SET(P_FENV_S, 20); SET(P_FENV_R, 30);
    SET(P_AENV_A, 0); SET(P_AENV_D, 60); SET(P_AENV_S, 95); SET(P_AENV_R, 18);
    SET(P_SOLO, 0); SET(P_AMP_VEL, 64 + 30);
}
static const Ev ev_bas[] = {
    {0,.4f,33,110},{.5f,.4f,33,80},{1,.4f,45,100},{1.5f,.4f,33,80},{2,.4f,36,110},{2.5f,.4f,38,80},{3,.9f,40,100},
    {4,.4f,29,110},{4.5f,.4f,29,80},{5,.4f,41,100},{5.5f,.4f,29,80},{6,.4f,31,110},{6.5f,.4f,36,80},{7,.9f,43,100},
};

/* 2. Stack of detuned saws (variation 12) */
static void d_supersaw(N434Patch *p) {
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 11);
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 96); SET(P_RESO, 12);
    SET(P_FENV_DEPTH, 64 + 12); SET(P_FENV_D, 60); SET(P_FENV_S, 40);
    SET(P_AENV_A, 8); SET(P_AENV_D, 70); SET(P_AENV_S, 100); SET(P_AENV_R, 55);
}
static const Ev ev_supersaw[] = {
    {0,1.8f,57,100},{0,1.8f,60,100},{0,1.8f,64,100},
    {2,1.8f,53,100},{2,1.8f,57,100},{2,1.8f,60,100},
    {4,1.8f,55,100},{4,1.8f,60,100},{4,1.8f,64,100},
    {6,1.8f,55,100},{6,1.8f,59,100},{6,1.8f,62,100},
};

/* 3. PWM strings, two oscillators, Analog Feel */
static void d_pwm(N434Patch *p) {
    SET(OSC1_WAVE, 3); SET(OSC1_PWMDEP, 95);
    SET(OSC2_WAVE, 3); SET(OSC2_PWMDEP, 80); SET(OSC2_FINE, 64 + 9);
    SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64);
    SET(LFO2_SW, 1); SET(LFO2_WAVE, 0); SET(LFO2_RATE, 42);
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 82); SET(P_RESO, 8); SET(P_CUT_KF, 69);
    SET(P_AENV_A, 78); SET(P_AENV_D, 80); SET(P_AENV_S, 110); SET(P_AENV_R, 78);
    SET(P_ANALOGFEEL, 45);
}
static const Ev ev_pwm[] = {
    {0,3.8f,57,90},{0,3.8f,60,90},{0,3.8f,64,90},{0,3.8f,69,90},
    {4,3.8f,53,90},{4,3.8f,57,90},{4,3.8f,60,90},{4,3.8f,65,90},
};

/* 4. Sync lead: OSC1 an octave higher, the pitch envelope sweeps the sync */
static void d_sync(N434Patch *p) {
    SET(P_OSC_MODE, 2); SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64 - 35);
    SET(OSC1_WAVE, 0); SET(OSC1_COARSE, 64 + 12); SET(OSC1_PENVDEP, 64 + 38);
    SET(OSC2_WAVE, 0);
    SET(P_PENV_A, 0); SET(P_PENV_D, 72);
    SET(P_SOLO, 0); SET(P_LEGATO, 1); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 38);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, 1); SET(LFO1_RATE, 72); SET(LFO1_FADE, 70);
    SET(LFO1_D_OSC1, 64 + 12); SET(LFO1_D_OSC2, 64 + 12);
    SET(P_AENV_A, 2); SET(P_AENV_D, 60); SET(P_AENV_S, 105); SET(P_AENV_R, 30);
}
static const Ev ev_sync[] = {
    {0,.9f,64,110},{1,.45f,67,100},{1.5f,.45f,69,100},{2,1.9f,72,110},
    {4,.45f,71,100},{4.5f,.45f,69,100},{4.9f,1.1f,67,100},{6,1.9f,64,110},
};

/* 5. Ring modulation bell */
static void d_ring(N434Patch *p) {
    SET(P_OSC_MODE, 1); SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64 - 25);
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 19);
    SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1);
    SET(P_FLT_TYPE, 3); SET(P_CUTOFF, 35);
    SET(P_AENV_A, 0); SET(P_AENV_D, 92); SET(P_AENV_S, 0); SET(P_AENV_R, 92);
}
static const Ev ev_ring[] = {
    {0,.4f,72,100},{.5f,.4f,76,90},{1,.4f,79,90},{1.5f,.4f,84,90},
    {2,1.5f,74,100},{4,.4f,72,100},{4.5f,.4f,67,90},{5,2.5f,60,100},
};

/* 6. Acid: square wave, resonant 24 dB filter, glides and accents */
static void d_acid(N434Patch *p) {
    SET(OSC1_WAVE, 1); SET(OSC1_SQR, 0);
    SET(P_SOLO, 0); SET(P_LEGATO, 1); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 30);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 30); SET(P_RESO, 108);
    SET(P_FENV_DEPTH, 64 + 48); SET(P_FENV_A, 0); SET(P_FENV_D, 46); SET(P_FENV_S, 0); SET(P_FENV_R, 20);
    SET(P_CUT_VEL, 64 + 35);
    SET(P_AENV_A, 0); SET(P_AENV_D, 70); SET(P_AENV_S, 100); SET(P_AENV_R, 10);
}
static const Ev ev_acid[] = {
    {0,.2f,36,120},{.25f,.2f,36,70},{.5f,.2f,48,90},{.75f,.35f,36,70},{1,.3f,39,120},{1.25f,.2f,36,70},
    {1.5f,.2f,48,100},{1.75f,.2f,46,70},{2,.2f,36,120},{2.25f,.45f,43,80},{2.6f,.2f,44,120},{3,.2f,36,70},
    {3.25f,.2f,48,100},{3.5f,.35f,51,70},{3.75f,.2f,48,110},
    {4,.2f,36,120},{4.25f,.2f,36,70},{4.5f,.2f,48,90},{4.75f,.35f,36,70},{5,.3f,39,120},{5.25f,.2f,36,70},
    {5.5f,.2f,48,100},{5.75f,.2f,46,70},{6,.2f,34,120},{6.25f,.45f,41,80},{6.6f,.2f,46,120},{7,.2f,34,70},
    {7.25f,.2f,46,100},{7.5f,.35f,49,70},{7.75f,.2f,46,110},
};

/* 7. Spectrum (formants), two 'vowels' mixed */
static void d_spect(N434Patch *p) {
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 5);
    SET(OSC2_WAVE, 5); SET(OSC2_SPECT, 7); SET(OSC2_FINE, 64 + 6);
    SET(P_OSC_SW, 2);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, 1); SET(LFO1_RATE, 66); SET(LFO1_FADE, 60);
    SET(LFO1_D_OSC1, 64 + 9); SET(LFO1_D_OSC2, 64 + 9);
    SET(P_AENV_A, 50); SET(P_AENV_D, 80); SET(P_AENV_S, 110); SET(P_AENV_R, 60);
    SET(P_ANALOGFEEL, 30);
}
static const Ev ev_spect[] = {
    {0,1.9f,57,90},{2,1.9f,60,90},{4,1.9f,64,90},{6,1.9f,62,90},
};

/* 8. Reference: one note, 24 dB low-pass, slow filter envelope.
 * Handy to listen to the cutoff and time curves. */
static void d_sweep(N434Patch *p) {
    SET(OSC1_WAVE, 0);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 20); SET(P_RESO, 64);
    SET(P_FENV_DEPTH, 127); SET(P_FENV_A, 100); SET(P_FENV_D, 100); SET(P_FENV_S, 0); SET(P_FENV_R, 60);
    SET(P_AENV_A, 0); SET(P_AENV_S, 127); SET(P_AENV_R, 40);
}
static const Ev ev_sweep[] = { {0,8.0f,45,100} };

#define N(a) (int)(sizeof a / sizeof a[0])
static const Demo demos[] = {
    { "01_bass_sub",       "Bass with -OCT sub",        "Sawtooth + sub oscillator (-OCT), 24 dB low-pass with a short filter envelope.", d_bas, ev_bas, N(ev_bas), 112, 1.5f },
    { "02_supersaw",      "Supersaw chords",      "Saw variation 12 (stack of detuned sawtooths), chords.", d_supersaw, ev_supersaw, N(ev_supersaw), 100, 2.0f },
    { "03_pwm_strings", "PWM strings",           "Two PWM oscillators through LFO2, slightly detuned, slow attack, Analog Feel 45.", d_pwm, ev_pwm, N(ev_pwm), 80, 3.0f },
    { "04_sync_lead",     "Sync lead",               "OSC1 follows OSC2 (sync), the pitch envelope sweeps the tone, legato with portamento, delayed vibrato.", d_sync, ev_sync, N(ev_sync), 100, 1.5f },
    { "05_ring_bell",      "Ring modulation bell",       "Two sines in ring modulation (OSC1 +19 semitones), high-pass filter.", d_ring, ev_ring, N(ev_ring), 100, 2.5f },
    { "06_acid",          "Acid line",               "Square wave, resonant 24 dB filter, glides (legato + portamento) and accents through cutoff velocity.", d_acid, ev_acid, N(ev_acid), 124, 1.0f },
    { "07_spectrum",      "Spectrum vowels",       "Spectrum variations 6 and 8 (formants 'ah' and 'ee', high), delayed vibrato.", d_spect, ev_spect, N(ev_spect), 90, 2.0f },
    { "08_filtersweep",   "Reference: filter sweep", "One note (A2), 24 dB low-pass, cutoff 20, reso 64, filter envelope A100 D100 S0.", d_sweep, ev_sweep, N(ev_sweep), 60, 1.5f },
};

static void write_wav(const char *path, const short *pcm, int frames)
{
    FILE *f = fopen(path, "wb");
    int bytes = frames * 4;
    unsigned char h[44] = { 'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,
                            0,0,0,0, 0,0,0,0, 4,0,16,0, 'd','a','t','a',0,0,0,0 };
    int riff = 36 + bytes, sr = SR, br = SR * 4;
    memcpy(h + 4, &riff, 4); memcpy(h + 24, &sr, 4); memcpy(h + 28, &br, 4); memcpy(h + 40, &bytes, 4);
    fwrite(h, 1, 44, f); fwrite(pcm, 2, (size_t)frames * 2, f); fclose(f);
}

static void write_settings(FILE *f, const Demo *d, const N434Patch *p)
{
    N434Patch init; n434_patch_init(&init);
    fprintf(f, "%s (%s.wav)\n%s\nTempo %.0f BPM\n\n", d->title, d->file, d->desc, d->bpm);
    fprintf(f, "Settings that differ from the start sound:\n");
    for (int i = 0; i < N434_NPARAMS; i++) {
        if (p->v[i] == init.v[i]) continue;
        char a[32], b[32];
        n434_param_format((N434ParamId)i, p->v[i], a, sizeof a);
        n434_param_format((N434ParamId)i, init.v[i], b, sizeof b);
        fprintf(f, "  %-30s %s   (start: %s)\n", n434_params[i].name, a, b);
    }
    fprintf(f, "\n");
}

static int cmp_time(const void *a, const void *b)
{
    float d = *(const float *)a - *(const float *)b;
    return d < 0 ? -1 : d > 0;
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "demo";
    mkdir(dir, 0755);
    char path[512];
    snprintf(path, sizeof path, "%s/settings.txt", dir);
    FILE *txt = fopen(path, "w");
    fprintf(txt, "N434 - demos\n"
                 "Start sound: sawtooth on OSC1, LPF -12 dB open, cutoff 127, amp sustain 127.\n"
                 "Values as on the screen; bipolar values with + or -.\n\n");

    for (int di = 0; di < N(demos); di++) {
        const Demo *d = &demos[di];
        N434Patch p; n434_patch_init(&p); d->setup(&p);
        n434_patch_set(&p, P_TEMPO, (int)(d->bpm * 10));
#ifdef USE_FX
        static N434FxSynth s; static N434FxPool vp; n434fx_pool_init(&vp); n434fx_init(&s, &vp, 0, SR); n434fx_set_patch(&s, &p);
        #define NOTE_ON(n, v) n434fx_note_on(&s, n, v)
        #define NOTE_OFF(n)   n434fx_note_off(&s, n)
#else
        static N434Synth s; n434_synth_init(&s, SR); n434_synth_set_patch(&s, &p);
        #define NOTE_ON(n, v) n434_synth_note_on(&s, n, v)
        #define NOTE_OFF(n)   n434_synth_note_off(&s, n)
#endif

        /* Events: [time, key, on/off, velocity] */
        int nev = d->nev * 2;
        float (*evs)[4] = malloc(sizeof(float[4]) * (size_t)nev);
        float spb = 60.0f / d->bpm;
        float end = 0;
        for (int i = 0; i < d->nev; i++) {
            float t0 = d->ev[i].beat * spb, t1 = (d->ev[i].beat + d->ev[i].len) * spb;
            evs[2*i][0] = t0; evs[2*i][1] = (float)d->ev[i].note; evs[2*i][2] = 1; evs[2*i][3] = (float)d->ev[i].vel;
            evs[2*i+1][0] = t1 - 1e-6f; evs[2*i+1][1] = (float)d->ev[i].note; evs[2*i+1][2] = 0; evs[2*i+1][3] = 0;
            if (t1 > end) end = t1;
        }
        qsort(evs, (size_t)nev, sizeof evs[0], cmp_time);

        int frames = (int)((end + d->tail) * SR);
        float *buf = malloc((size_t)frames * 2 * sizeof(float));
        short *pcm = malloc((size_t)frames * 2 * sizeof(short));
        float L[256], R[256], peak = 0; double rms = 0;
        int e = 0, pos = 0, nan = 0;
        while (pos < frames) {
            int n = frames - pos < 256 ? frames - pos : 256;
            /* let events fall exactly on their sample */
            if (e < nev) {
                int at = (int)(evs[e][0] * SR) - pos;
                if (at <= 0) {
                    if (evs[e][2] > 0) NOTE_ON((int)evs[e][1], (int)evs[e][3]);
                    else NOTE_OFF((int)evs[e][1]);
                    e++; continue;
                }
                if (at < n) n = at;
            }
#ifdef USE_FX
            { int32_t Li[256], Ri[256]; n434fx_render(&s, Li, Ri, n);
              for (int i = 0; i < n; i++) { L[i] = tanhf(Li[i] / 16777216.0f); R[i] = tanhf(Ri[i] / 16777216.0f); } }
#else
            n434_synth_render(&s, L, R, n);
#endif
            for (int i = 0; i < n; i++) {
                if (L[i] != L[i] || R[i] != R[i]) { nan++; L[i] = R[i] = 0; }
                float a = L[i] > 0 ? L[i] : -L[i], b = R[i] > 0 ? R[i] : -R[i];
                if (a > peak) peak = a;
                if (b > peak) peak = b;
                rms += (double)L[i] * L[i] + (double)R[i] * R[i];
                buf[2 * (pos + i)]     = L[i];
                buf[2 * (pos + i) + 1] = R[i];
            }
            pos += n;
        }
        /* Normalise to -1 dBFS, so that all demos are as loud */
        float norm = peak > 1e-6f ? 0.89f / peak : 1.0f;
        for (int i = 0; i < frames * 2; i++) pcm[i] = (short)(buf[i] * norm * 32767.0f);
        free(buf);
        snprintf(path, sizeof path, "%s/%s.wav", dir, d->file);
        write_wav(path, pcm, frames);
        write_settings(txt, d, &p);

        printf("%-18s %5.1f s  piek %.2f  rms %.3f%s\n", d->file, frames / (float)SR, peak,
               (float)sqrt(rms / (2.0 * frames)), nan ? "  NaN!" : "");
        free(pcm); free(evs);
    }
    fclose(txt);
    return 0;
}
