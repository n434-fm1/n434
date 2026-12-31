/* render_sounds.c - sounds with a riff and drums, plus a loudness measurement. PRESET=index and PAT=0..11 pick sound and riff. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../../../firmware/src/n434/n434_player.h"
#include "../../../firmware/src/n434/n434_presets.h"
#include "../../../firmware/src/n434/n434_rhythm_data.h"

#define SR 44100
static int16_t *buf; static long nbuf, cap; static int32_t peak; static double acc; static long accn; static double blk[4000]; static int nblk;
static void run(N434Player *pl, int frames)
{
    int32_t L[256], R[256];
    while (frames > 0) {
        int n = frames < 256 ? frames : 256;
        n434_player_render(pl, L, R, n);
        if (nbuf + n > cap) { cap = (nbuf + n) * 2; buf = realloc(buf, cap * 4); }
        for (int i = 0; i < n; i++) {
            int32_t a = abs(L[i]) > abs(R[i]) ? abs(L[i]) : abs(R[i]); if (a > peak) peak = a;
            buf[2 * (nbuf + i)] = n434fx_to_s16(L[i] * 2); buf[2 * (nbuf + i) + 1] = n434fx_to_s16(R[i] * 2);
            double x = (L[i] + R[i]) / 33554432.0; acc += x * x; accn++;
            if (accn == 2205) { if (nblk < 4000) blk[nblk++] = acc / accn; acc = 0; accn = 0; }
        }
        nbuf += n; frames -= n;
    }
}
static void wav(const char *fn)
{
    FILE *f = fopen(fn, "wb"); uint32_t d = (uint32_t)nbuf * 4, x;
    fwrite("RIFF", 1, 4, f); x = 36 + d; fwrite(&x, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    x = 16; fwrite(&x, 4, 1, f); uint16_t s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    x = SR; fwrite(&x, 4, 1, f); x = SR * 4; fwrite(&x, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&d, 4, 1, f); fwrite(buf, 4, nbuf, f); fclose(f);
}
typedef struct { int step, note, len; } Ev;
/* parts: notes over 32 steps (2 bars of 16) */
static const Ev BASS_G[] = { {0,36,3},{4,36,1},{6,39,2},{10,34,2},{12,36,2},{16,36,3},{20,43,1},{22,41,2},{26,39,2},{28,34,3},{0,0,0} };
static const Ev LEAD_G[] = { {0,72,3},{4,75,2},{6,77,2},{10,75,2},{12,70,4},{16,72,3},{20,79,2},{22,77,2},{26,75,6},{0,0,0} };
static const Ev PAD[]    = { {0,48,15},{0,55,15},{0,58,15},{0,62,15},{16,44,15},{16,51,15},{16,55,15},{16,60,15},{0,0,0} };
static const Ev KEYS[]   = { {0,60,4},{4,67,4},{8,63,4},{12,70,4},{16,58,4},{20,65,4},{24,62,4},{28,67,4},{0,0,0} };
static const Ev ARPC[]   = { {0,60,15},{0,63,15},{0,67,15},{16,56,15},{16,60,15},{16,63,15},{0,0,0} };
static const Ev DRONE[]  = { {0,36,30},{0,43,30},{0,0,0} };
static const Ev LEAD_A[] = { {0,67,6},{6,70,2},{8,72,8},{16,75,6},{22,72,2},{24,70,8},{0,0,0} };
static const Ev BASS_D[] = { {0,36,6},{6,36,2},{8,43,4},{12,41,4},{16,39,6},{22,39,2},{24,34,8},{0,0,0} };
static const Ev BASS_N[] = { {0,31,1},{2,31,1},{3,43,1},{6,34,1},{8,31,2},{11,38,1},{12,36,1},{14,41,1},{15,43,1},
                             {16,31,1},{18,46,1},{19,43,1},{22,31,1},{24,34,2},{27,36,1},{28,31,1},{29,38,1},{30,43,1},{31,46,1},{0,0,0} };
static const Ev LEAD_N[] = { {0,84,1},{1,87,1},{2,91,1},{3,89,1},{4,87,2},{6,84,1},{7,82,1},{8,84,3},{11,91,1},{12,94,1},{13,91,1},{14,89,2},
                             {16,84,1},{17,86,1},{18,87,1},{19,89,1},{20,91,2},{22,94,1},{23,96,1},{24,91,4},{28,87,1},{29,89,1},{30,84,2},{0,0,0} };
static const Ev SNARE[]  = { {4,60,1},{12,60,1},{20,60,1},{24,60,1},{25,60,1},{26,60,1},{27,60,1},{28,60,1},{29,60,1},{30,60,1},{31,60,1},{0,0,0} };
static const Ev ACID_N[] = { {0,36,1},{1,48,1},{2,36,1},{3,39,1},{4,36,1},{5,46,1},{6,36,1},{7,43,1},{8,36,1},{9,48,1},{10,51,1},{11,36,1},
                             {12,39,1},{13,36,1},{14,46,1},{15,48,1},{16,36,1},{17,48,1},{18,36,1},{19,41,1},{20,36,1},{21,46,1},{22,36,1},{23,43,1},
                             {24,36,1},{25,51,1},{26,48,1},{27,36,1},{28,39,1},{29,43,1},{30,46,1},{31,48,1},{0,0,0} };
typedef struct { int style, kit; const Ev *ev; } Demo;
static const Demo DEMO[32] = {
    /* rave */   {80,2,ACID_N},{81,2,KEYS},{87,1,BASS_D},{80,2,LEAD_A},{87,1,BASS_G},{81,1,BASS_D},{87,2,PAD},{80,2,DRONE},
    /* ambient house */ {82,0,PAD},{82,0,BASS_G},{82,0,PAD},{82,0,ARPC},{82,0,BASS_D},{82,0,KEYS},
    /* dubstep */ {83,1,BASS_D},{84,1,LEAD_A},{83,1,BASS_D},{84,1,KEYS},{83,1,PAD},{84,1,KEYS},
    /* melodisch */   {87,0,KEYS},{-1,0,KEYS},{-1,0,KEYS},{87,2,ACID_N},{82,0,PAD},{87,0,LEAD_G},{58,3,BASS_N},
    /* gabber */ {85,3,BASS_D},{86,2,KEYS},{86,2,KEYS},{86,2,LEAD_A},{86,2,ARPC},
};
static const char *const NAMES[32] = { "ACID SCREAM", "BIGBEAT STAB", "DIRTY REESE", "ALARM LEAD", "HOLLOW BASS", "PROG BASS", "RAVE STRINGS", "RISE SWEEP", "CLOUDS PAD", "CHIME BASS", "RICHARD", "DUSK ARP", "ECHO BASS", "GLIMMER", "SINE WOBBLE", "GLIDE SQUARE", "MID GROWL", "DUB STAB", "DEEP DARK", "BROKEN PLUCK", "FM PLUCK", "MUSIC BOX", "SOFT KEYS", "SQUELCH BASS", "JAZZ EP", "QUIRK LEAD", "CRUNCH BASS", "GABBER KICK", "HARDCORE SAW", "RAVE PIANO", "HOOVER HOOT", "HAPPY ARP" };
int main(int argc, char **argv)
{
    static N434Player pl; static N434DrumSet set; N434Patch p;
    int only = argc > 2 ? atoi(argv[2]) : -1, nodrums = argc > 3;
    n434_player_init(&pl, SR);
    for (int d = 0; d < 32; d++) {
        if (only >= 0 && d != only) continue;
        int pr = getenv("PRESET") ? atoi(getenv("PRESET")) : n434_preset_find(NAMES[d]);
        n434_preset_load(pr, &p);
        const Ev *evs = DEMO[d].ev;
        if (getenv("PAT")) { static const Ev *const PATS[] = { BASS_G, LEAD_G, PAD, KEYS, ARPC, DRONE, LEAD_A, BASS_D, BASS_N, LEAD_N, SNARE, ACID_N }; evs = PATS[atoi(getenv("PAT"))]; }
        n434_player_set_patch(&pl, &p);
        int drums = DEMO[d].style >= 0 && !nodrums;
        if (drums) { n434_drumset_init(&set, DEMO[d].kit); n434_player_rhythm(&pl, &set, DEMO[d].style, 5, 0); n434_player_rhythm_toggle(&pl); }
        int step = (int)((long)SR * 600 / p.v[P_TEMPO] / 4), reps = p.v[P_TEMPO] > 1500 ? 2 : 1;
        double t0 = nbuf / (double)SR; acc = 0; accn = 0; nblk = 0;
        for (int rep = 0; rep < reps; rep++)
            for (int s = 0; s < 32; s++) {
                for (const Ev *e = evs; e->len; e++) if (e->step == s) n434_player_key(&pl, e->note, 1, 100);
                run(&pl, step);
                for (const Ev *e = evs; e->len; e++) if (e->step + e->len == s + 1) n434_player_key(&pl, e->note, 0, 0);
            }
        if (drums) n434_player_rhythm_stop(&pl);
        run(&pl, SR * 3 / 2);
        double mx = 0, sg = 0; int ng = 0;                    /* loudness: average over pieces of 50 ms that are within 20 dB of the loudest */
        for (int k = 0; k < nblk; k++) if (blk[k] > mx) mx = blk[k];
        for (int k = 0; k < nblk; k++) if (blk[k] > mx / 100) { sg += blk[k]; ng++; }
        printf("%5.1f s  %03d %-12s  %5.1f BPM  %6.1f dB\n", t0, pr + 1, n434_presets[pr].name, p.v[P_TEMPO] / 10.0, 10 * log10(sg / (ng ? ng : 1) + 1e-12));
        n434_player_panic(&pl); n434_effects_clear(&pl.fx);
    }
    wav(argc > 1 ? argv[1] : "sounds.wav");
    printf("highest peak %.2f (1.0 = full), %.1f s\n", peak / 16777216.0, nbuf / (double)SR);
    return 0;
}
