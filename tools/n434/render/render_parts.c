/*
 * render_parts.c - demos of the tracks (BASS, CHORDS, LEAD and DRUMS together), with the fixed-point engine, 44.1 kHz.
 *   render_parts <output folder>
 * BASS and CHORDS run through their own arpeggiators, LEAD is played by hand: as on the FM-1.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../firmware/src/n434/n434_player.h"
#include "../../../firmware/src/n434/n434_presets.h"
#define SR 44100
typedef struct { int step, len, note; } Ev;               /* step and length in sixteenths */
typedef struct {
    const char *file; int bpm10, rhythm, set, drum_level;
    const char *snd[3]; int arp[3], dur[3], level[3], send[3], fxp;
    int bass[4], nchord, chord[4][4];                      /* per bar, four bars round */
    const Ev *lead; int nlead;                             /* over four bars, round */
    int in[4], bars;                                       /* the bar where BASS, CHORDS, LEAD, DRUMS begin */
} Song;
static const Ev LA[] = { {0,3,76},{3,3,72},{6,4,69},{12,2,72},{14,2,74}, {16,6,72},{24,3,69},{28,4,67},
                         {32,3,67},{35,3,72},{38,4,76},{44,2,74},{46,2,72}, {48,8,74},{58,2,71},{60,4,67} };
static const Ev LB[] = { {0,8,69},{8,4,72},{12,4,74}, {16,10,76},{28,4,74}, {32,8,72},{40,4,67},{44,4,69}, {48,12,71},{60,4,67} };
#define N(a) (int)(sizeof a / sizeof a[0])
static const Song SONGS[] = {
    { "licht", 1220, 0, 0, 74, { "RUBBER BASS", "ORGAN STAB", "GLIDE SQUARE" }, { 56, 36, -1 }, { 5, 6, 0 }, { 112, 110, 84 }, { 0, 50, -1 }, PART_LEAD,
      { 33, 29, 36, 31 }, 4, { { 57, 60, 64, 67 }, { 57, 60, 64, 65 }, { 55, 60, 64, 67 }, { 55, 59, 62, 67 } }, LA, N(LA), { 0, 4, 8, 0 }, 16 },
    { "zwaar", 1380, 87, 2, 70, { "DIRTY REESE", "RAVE PAD", "SYNC LEAD" }, { 57, -1, -1 }, { 6, 0, 0 }, { 116, 72, 74 }, { 0, -1, 40 }, PART_CHORDS,
      { 33, 29, 36, 31 }, 4, { { 57, 60, 64, 69 }, { 53, 57, 60, 65 }, { 55, 60, 64, 67 }, { 55, 59, 62, 67 } }, LB, N(LB), { 4, 0, 8, 4 }, 16 },
};
static N434Player pl; static N434DrumSet set;
int main(int argc, char **argv)
{
    for (int q = 0; q < N(SONGS); q++) {
        const Song *s = &SONGS[q];
        char fn[300]; snprintf(fn, sizeof fn, "%s/%s.raw", argc > 1 ? argv[1] : ".", s->file);
        FILE *f = fopen(fn, "wb"); if (!f) return 1;
        n434_player_init(&pl, SR); n434_drumset_init(&set, s->set); set.level = (uint8_t)s->drum_level;
        for (int k = 0; k < 3; k++) {
            N434Patch p; int i = n434_preset_find(s->snd[k]); if (i < 0) { printf("? %s\n", s->snd[k]); return 1; }
            n434_preset_load(i, &p); p.v[P_TEMPO] = (uint16_t)s->bpm10; p.v[P_CHORD_SW] = 0;
            p.v[P_ARP_SW] = s->arp[k] >= 0;
            if (s->arp[k] >= 0) { p.v[P_ARP_STYLE] = (uint16_t)s->arp[k]; p.v[P_ARP_GRID] = 5; p.v[P_ARP_DUR] = (uint16_t)s->dur[k]; p.v[P_ARP_OCT] = 64; }
            n434_player_part_patch(&pl, k, &p);
            pl.part[k].level = s->level[k]; pl.part[k].send = s->send[k];
        }
        n434_player_fx_part(&pl, s->fxp);
        n434_player_rhythm(&pl, &set, s->rhythm, 5, 0);
        long total = 0, hot = 0; int peak = 0, vmax = 0, cmax = 0, off[128]; double step = SR * 600.0 / s->bpm10 / 4, frame = 0;
        memset(off, 0, sizeof off);
        int steps = s->bars * 16 + 16;
        for (int st = 0; st < steps; st++) {
            int bar = st / 16, in = st % 16, m = bar % 4, end = st >= s->bars * 16;
            for (int n = 0; n < 128; n++) if (off[n] && off[n] <= st) { n434_player_part_key(&pl, PART_LEAD, n, 0, 0); off[n] = 0; }
            if (in == 0 && !end && bar == s->in[3]) n434_player_rhythm_toggle(&pl);
            if (st == s->bars * 16) n434_player_rhythm_stop(&pl);
            if (in == 0) for (int k = 0; k < 2; k++) {
                int nn = k ? s->nchord : 1;
                if (bar > s->in[k] && bar <= s->bars) for (int i = 0; i < nn; i++) n434_player_part_key(&pl, k, k ? s->chord[(m + 3) % 4][i] : s->bass[(m + 3) % 4], 0, 0);
                if (bar >= s->in[k] && !end) for (int i = 0; i < nn; i++) n434_player_part_key(&pl, k, k ? s->chord[m][i] : s->bass[m], 1, 0);
            }
            if (bar >= s->in[2] && !end) for (int i = 0; i < s->nlead; i++) if (s->lead[i].step == st % 64) {
                n434_player_part_key(&pl, PART_LEAD, s->lead[i].note, 1, 0); off[s->lead[i].note] = st + s->lead[i].len;
            }
            for (frame += step; total < (long)frame; total += 16) {
                int32_t L[16], R[16]; int16_t o[32]; int c = 0;
                n434_player_render(&pl, L, R, 16);
                for (int i = 0; i < 16; i++) { o[2 * i] = n434fx_to_s16(L[i] * 2); o[2 * i + 1] = n434fx_to_s16(R[i] * 2); }   /* +6 dB, as the app */
                for (int i = 0; i < 32; i++) { int a = abs(o[i]); if (a > peak) peak = a; if (a > 28000) hot++; }
                for (int i = 0; i < N434FX_MAX_VOICES; i++) if (pl.pool.voice[i].active) c += pl.pool.cost[pl.pool.voice[i].part];
                if (c > cmax) cmax = c;
                if (n434fx_pool_voices(&pl.pool) > vmax) vmax = n434fx_pool_voices(&pl.pool);
                fwrite(o, 4, 16, f);
            }
        }
        fclose(f);
        printf("%s: %.1f s, peak %d, above 28000: %ld of %ld, at most %d voices, %d + %d waves (limit 106)\n", s->file, total / (double)SR, peak, hot, total * 2, vmax, cmax, pl.pool.fx_cost);
    }
    return 0;
}
