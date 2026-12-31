/*
 * render_arp.c - demos of the arpeggiator and Chord Memory, with the
 * fixed-point engine (as on the FM-1), 44.1 kHz.
 *
 *   render_arp <output folder>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "../../../firmware/src/n434/n434_player.h"
#include "../../../firmware/src/n434/n434_arp_data.h"

#define SR 44100
typedef struct { float beat, len; int note; } Key;
typedef struct {
    const char *file, *title, *desc;
    void (*setup)(N434Patch *p);
    const Key *keys; int nkeys;
    float bpm, beats, tail;
    int hold;
} Demo;

#define SET(id, v) n434_patch_set(p, id, v)
static const char *grid_n[9] = { "04_", "08_", "08L", "08H", "08t", "16_", "16L", "16H", "16t" };
static const char *motif_n[10] = { "UP.L", "UP.H", "UP._", "dn.L", "dn.H", "dn._", "Ud.L", "Ud.H", "Ud._", "rn.L" };
static const char *dur_n[12] = { "30%", "40%", "50%", "60%", "70%", "80%", "90%", "100%", "120%", "FUL", "Ft1", "Ft2" };

static void pluck(N434Patch *p) {           /* short, bright sound */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 52); SET(P_RESO, 40);
    SET(P_FENV_DEPTH, 64 + 34); SET(P_FENV_D, 48); SET(P_FENV_S, 10);
    SET(P_AENV_D, 62); SET(P_AENV_S, 70); SET(P_AENV_R, 30); SET(P_CUT_VEL, 64 + 30);
}

/* 1. Holding chords, style 01, UP.L */
static void d1(N434Patch *p) { pluck(p); SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 0); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 0); SET(P_ARP_DUR, 2); }
static const Key k1[] = { {0,3.9f,57},{0,3.9f,60},{0,3.9f,64},{0,3.9f,67}, {4,3.9f,53},{4,3.9f,57},{4,3.9f,60},{4,3.9f,64},
                          {8,3.9f,48},{8,3.9f,52},{8,3.9f,55},{8,3.9f,60}, {12,3.9f,55},{12,3.9f,59},{12,3.9f,62},{12,3.9f,67} };

/* 2. One key + Chord Memory (17 MAJ7), style 49 (32 steps), shuffle */
static void d2(N434Patch *p) { pluck(p); SET(P_CUTOFF, 60); SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 48); SET(P_ARP_GRID, 7);
                               SET(P_ARP_MOTIF, 2); SET(P_ARP_DUR, 5); SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 16); }
static const Key k2[] = { {0,7.9f,60}, {8,3.9f,65}, {12,3.9f,67} };

/* 3. Triplets with octave range +2, staccato */
static void d3(N434Patch *p) { SET(OSC1_WAVE, 1); SET(P_CUTOFF, 75); SET(P_RESO, 20); SET(P_AENV_D, 50); SET(P_AENV_S, 60); SET(P_AENV_R, 20);
                               SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 2); SET(P_ARP_GRID, 4); SET(P_ARP_MOTIF, 0); SET(P_ARP_DUR, 0); SET(P_ARP_OCT, 66); }
static const Key k3[] = { {0,7.9f,57},{0,7.9f,60},{0,7.9f,64},{0,7.9f,69}, {8,7.9f,55},{8,7.9f,59},{8,7.9f,62},{8,7.9f,67} };

/* 4. Ft1: the arp drives the filter, the keys sound as a pad */
static void d4(N434Patch *p) { SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 38); SET(P_RESO, 85);
                               SET(P_AENV_A, 20); SET(P_AENV_S, 120); SET(P_AENV_R, 50);
                               SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 16); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 0); SET(P_ARP_DUR, 10); }
static const Key k4[] = { {0,7.9f,45},{0,7.9f,57},{0,7.9f,60},{0,7.9f,64}, {8,7.9f,41},{8,7.9f,53},{8,7.9f,57},{8,7.9f,60} };

/* 5. Solo bass with FUL (legato) and portamento, style 50 */
static void d5(N434Patch *p) { SET(OSC1_WAVE, 1); SET(OSC1_SUB, 1); SET(P_SOLO, 0); SET(P_LEGATO, 1); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 25);
                               SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 35); SET(P_RESO, 60); SET(P_FENV_DEPTH, 64 + 30); SET(P_FENV_D, 55); SET(P_FENV_S, 30);
                               SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 49); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 6); SET(P_ARP_DUR, 9); SET(P_ARP_OCT, 63); }
static const Key k5[] = { {0,7.9f,45},{0,7.9f,52},{0,7.9f,57},{0,7.9f,60},{0,7.9f,64}, {8,7.9f,43},{8,7.9f,50},{8,7.9f,55},{8,7.9f,59},{8,7.9f,62} };

/* 6. Rhythmic single note (57) with accents -> cutoff velocity */
static void d6(N434Patch *p) { pluck(p); SET(P_CUT_VEL, 64 + 55); SET(P_CUTOFF, 30); SET(P_RESO, 90); SET(P_FENV_DEPTH, 64 + 45);
                               SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 56); SET(P_ARP_GRID, 6); SET(P_ARP_DUR, 3); }
static const Key k6[] = { {0,3.9f,36}, {4,3.9f,39}, {8,3.9f,34}, {12,3.9f,41} };

/* 7. Hold: strike a chord once, the arp plays on; dn._ with octave -1 */
static void d7(N434Patch *p) { SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC2_WAVE, 4); SET(OSC2_COARSE, 64 + 12); SET(P_OSC_SW, 2); SET(P_OSC_BAL, 40);
                               SET(P_AENV_D, 70); SET(P_AENV_S, 30); SET(P_AENV_R, 60);
                               SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 18); SET(P_ARP_GRID, 1); SET(P_ARP_MOTIF, 5); SET(P_ARP_DUR, 6); SET(P_ARP_OCT, 63); }
static const Key k7[] = { {0,0.5f,62},{0,0.5f,65},{0,0.5f,69},{0,0.5f,72},{0,0.5f,76} };

#define N(a) (int)(sizeof a / sizeof a[0])
static const Demo demos[] = {
    { "a1_chords_upL",    "Holding chords", "Style 01, grid 16_, motif UP.L, duration 50%. Am7 - Fmaj7 - C - G.", d1, k1, N(k1), 112, 16, 1.0f, 0 },
    { "a2_one_key_chord","One key + Chord Memory", "Chord Memory 17 (MAJ7) per key, style 49 (32 steps), grid 16H (heavy shuffle), motif UP._.", d2, k2, N(k2), 100, 16, 1.0f, 0 },
    { "a3_triplets_octave",   "Triplets + octave range", "Style 03, grid 08t, duration 30% (staccato), octave range +2.", d3, k3, N(k3), 96, 16, 1.0f, 0 },
    { "a4_ft1_filter_steps","Ft1: filter steps", "Duration Ft1: the keys sound as a pad, the arp drives the filter in steps (style 17).", d4, k4, N(k4), 110, 16, 1.5f, 0 },
    { "a5_solo_bass_ful",     "Solo bass, FUL", "Solo + legato + portamento, duration FUL, motif Ud.L, octave range -1, style 50.", d5, k5, N(k5), 118, 16, 1.0f, 0 },
    { "a6_rhythm_accents",   "Rhythm with accents", "Style 57 (one note), grid 16L; the velocity per step drives the tone through cutoff velocity.", d6, k6, N(k6), 122, 16, 1.0f, 0 },
    { "a7_hold",             "Hold", "Strike a chord once, HOLD on: the arp plays on. Motif dn._, octave range -1, style 19.", d7, k7, N(k7), 104, 12, 2.0f, 1 },
};

static void write_wav(const char *path, const short *pcm, int frames)
{
    FILE *f = fopen(path, "wb");
    int bytes = frames * 4, riff = 36 + bytes, sr = SR, br = SR * 4;
    unsigned char h[44] = { 'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,
                            0,0,0,0, 0,0,0,0, 4,0,16,0, 'd','a','t','a',0,0,0,0 };
    memcpy(h + 4, &riff, 4); memcpy(h + 24, &sr, 4); memcpy(h + 28, &br, 4); memcpy(h + 40, &bytes, 4);
    fwrite(h, 1, 44, f); fwrite(pcm, 2, (size_t)frames * 2, f); fclose(f);
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : "demo_arp";
    mkdir(dir, 0755);
    char path[512];
    snprintf(path, sizeof path, "%s/settings.txt", dir);
    FILE *txt = fopen(path, "w");
    fprintf(txt, "N434 - arpeggiator demos (fixed-point engine, 44.1 kHz)\n"
                 "The arpeggio styles are patterns of our own,\n"
                 "each with its own number of notes and steps.\n\n");
    for (int d = 0; d < N(demos); d++) {
        const Demo *dm = &demos[d];
        N434Patch p; n434_patch_init(&p); dm->setup(&p);
        n434_patch_set(&p, P_TEMPO, (int)(dm->bpm * 10));
        static N434Player pl; n434_player_init(&pl, SR); n434_player_set_patch(&pl, &p);
        if (dm->hold) n434_player_hold(&pl, 1);
        float spb = 60.0f / dm->bpm;
        int frames = (int)((dm->beats * spb + dm->tail) * SR);
        short *pcm = malloc((size_t)frames * 4);
        int pos = 0, peak = 0;
        while (pos < frames) {
            float t = pos / (float)SR, tn = (pos + 16) / (float)SR;
            for (int k = 0; k < dm->nkeys; k++) {
                float on = dm->keys[k].beat * spb, off = (dm->keys[k].beat + dm->keys[k].len) * spb;
                if (on >= t && on < tn) n434_player_key(&pl, dm->keys[k].note, 1, 0);
                if (off >= t && off < tn) n434_player_key(&pl, dm->keys[k].note, 0, 0);
            }
            if (dm->hold && t >= dm->beats * spb && t - 16.0f / SR < dm->beats * spb) n434_player_hold(&pl, 0);
            int n = frames - pos < 16 ? frames - pos : 16;
            n434_player_render_s16(&pl, pcm + 2 * pos, n);
            for (int i = 0; i < 2 * n; i++) { int a = abs(pcm[2 * pos + i]); if (a > peak) peak = a; }
            pos += n;
        }
        /* normalise to -1 dBFS for listening */
        if (peak > 0) for (int i = 0; i < 2 * frames; i++) pcm[i] = (short)(pcm[i] * (29164.0 / peak));
        snprintf(path, sizeof path, "%s/%s.wav", dir, dm->file);
        write_wav(path, pcm, frames);
        const uint16_t *v = p.v;
        fprintf(txt, "%s (%s.wav)\n%s\nTempo %.0f BPM\n", dm->title, dm->file, dm->desc, dm->bpm);
        fprintf(txt, "  Arpeggiator: stijl %02d, grid %s, motif %s, duration %s, octaafbereik %+d%s\n",
                v[P_ARP_STYLE] + 1, grid_n[v[P_ARP_GRID]], motif_n[v[P_ARP_MOTIF]],
                dur_n[v[P_ARP_DUR]], (int)v[P_ARP_OCT] - 64, dm->hold ? ", HOLD" : "");
        if (v[P_CHORD_SW]) fprintf(txt, "  Chord Memory: %s\n", n434_chord_names[v[P_CHORD_FORM]]);
        fprintf(txt, "\n");
        printf("%-24s %5.1f s  piek %d\n", dm->file, frames / (float)SR, peak);
        free(pcm);
    }
    fclose(txt);
    return 0;
}
