/* render_drums.c - demo of the drums: every instrument of every drum kit, and a few patterns with synth. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../firmware/src/n434/n434_player.h"
#include "../../../firmware/src/n434/n434_presets.h"
#include "../../../firmware/src/n434/n434_rhythm_data.h"

#define SR 44100
static int16_t *buf; static long nbuf, cap;
static void put(const int32_t *L, const int32_t *R, int n)
{
    if (nbuf + n > cap) { cap = (nbuf + n) * 2; buf = realloc(buf, cap * 4); }
    for (int i = 0; i < n; i++) { buf[2 * (nbuf + i)] = n434fx_to_s16(L[i] * 2); buf[2 * (nbuf + i) + 1] = n434fx_to_s16(R[i] * 2); }
    nbuf += n;
}
static void wav(const char *fn)
{
    FILE *f = fopen(fn, "wb"); uint32_t d = (uint32_t)nbuf * 4, x;
    fwrite("RIFF", 1, 4, f); x = 36 + d; fwrite(&x, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    x = 16; fwrite(&x, 4, 1, f); uint16_t s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    x = SR; fwrite(&x, 4, 1, f); x = SR * 4; fwrite(&x, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&d, 4, 1, f); fwrite(buf, 4, nbuf, f); fclose(f);
}
static void run(N434Player *pl, int frames, int32_t *peak)
{
    int32_t L[256], R[256];
    while (frames > 0) {
        int n = frames < 256 ? frames : 256;
        memset(L, 0, sizeof L); memset(R, 0, sizeof R);
        n434_player_render(pl, L, R, n);
        for (int i = 0; i < n; i++) { int32_t a = abs(L[i]) > abs(R[i]) ? abs(L[i]) : abs(R[i]); if (a > *peak) *peak = a; }
        put(L, R, n); frames -= n;
    }
}
int main(int argc, char **argv)
{
    static N434Player pl; static N434DrumSet set;
    int32_t peak = 0;
    const char *which = argc > 1 ? argv[1] : "kits";
    n434_player_init(&pl, SR);
    if (!strcmp(which, "kits")) {
        /* per drum kit: the main keys one after another */
        static const int notes[] = { 35, 36, 38, 40, 39, 37, 42, 44, 46, 41, 45, 48, 49, 51, 56, 54, 58, 55, 57, 53, 78, 89, 93, 96 };
        for (int k = 0; k < n434_drum_nkits; k++) {
            n434_drumset_init(&set, k);
            n434_player_rhythm(&pl, &set, 0, 5, 0);
            for (unsigned i = 0; i < sizeof notes / sizeof notes[0]; i++) {
                int32_t pk = 0;
                n434_player_drum(&pl, notes[i], 110);
                run(&pl, notes[i] == 53 ? SR * 7 / 10 : SR * 35 / 100, &pk);
                printf("kit %d note %2d %-10s peak %.2f\n", k, notes[i], n434_drum_model_names[n434_drum_kits[k].inst[notes[i] - 35].model], pk / 16777216.0);
                if (pk > peak) peak = pk;
            }
            run(&pl, SR / 2, &peak);
        }
        wav(argc > 2 ? argv[2] : "drums_kits.wav");
    } else {
        /* patterns with synth: (style, drum kit, preset, keys) */
        static const struct { int style, set; const char *snd; int key; } demo[] = { { 0, 2, "ARP+CHORD", 60 }, { 20, 0, "SUB BASS", 36 }, { 32, 1, "ARP FILTER", 48 }, { 4, 0, "TRIPLET ARP", 36 }, { 64 + 5, 3, "SUPERSAW", 57 }, { 56, 1, "ARP FILTER", 48 } };
        N434Patch p;
        for (unsigned d = 0; d < sizeof demo / sizeof demo[0]; d++) {
            int st = demo[d].style & 63;
            n434_drumset_init(&set, demo[d].set);
            n434_preset_load(n434_preset_find(demo[d].snd), &p);
            p.v[P_TEMPO] = st >= 56 ? 1700 : st >= 40 ? 900 : 1240;
            n434_player_set_patch(&pl, &p);
            n434_player_rhythm(&pl, &set, st, st >= 56 ? 5 : 5, 1);
            printf("demo %u: style %02d %s, drum kit %s, sound %s\n", d, st + 1, n434_rhythm_names[st],
                   n434_drum_kits[set.kit].name, demo[d].snd);
            if (!p.v[P_ARP_SW]) n434_player_rhythm_toggle(&pl);      /* no arp: start with REC */
            n434_player_key(&pl, demo[d].key, 1, 100);
            if (!p.v[P_ARP_SW]) n434_player_key(&pl, demo[d].key + 7, 1, 100);
            run(&pl, SR * 4, &peak);
            n434_player_key(&pl, demo[d].key, 0, 0);
            if (!p.v[P_ARP_SW]) n434_player_key(&pl, demo[d].key + 7, 0, 0);
            n434_player_rhythm_stop(&pl);
            run(&pl, SR / 2, &peak);
        }
        wav(argc > 2 ? argv[2] : "drums_patronen.wav");
    }
    printf("highest peak %.2f (1.0 = full)\n", peak / 16777216.0);
    return 0;
}
