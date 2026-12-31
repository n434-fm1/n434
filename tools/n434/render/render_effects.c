/* render_effects.c - demo: every effect briefly one after another, with a sound that suits it, and UNISON on/off. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../firmware/src/n434/n434_player.h"
#include "../../../firmware/src/n434/n434_presets.h"

#define SR 44100
static int16_t *buf; static long nbuf, cap;
static void run(N434Player *pl, int frames)
{
    int32_t L[256], R[256];
    while (frames > 0) {
        int n = frames < 256 ? frames : 256;
        memset(L, 0, sizeof L); memset(R, 0, sizeof R);
        n434_player_render(pl, L, R, n);
        if (nbuf + n > cap) { cap = (nbuf + n) * 2; buf = realloc(buf, cap * 4); }
        for (int i = 0; i < n; i++) { buf[2 * (nbuf + i)] = n434fx_to_s16(L[i] * 2); buf[2 * (nbuf + i) + 1] = n434fx_to_s16(R[i] * 2); }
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
static void raw(N434Patch *p, int id, int v) { p->v[id] = (uint16_t)(32768 + v); }
/* short phrase: three chord notes, or the arp of the preset */
static void phrase(N434Player *pl, const N434Patch *p, int root, int arp)
{
    n434_player_set_patch(pl, p);
    if (arp) {
        n434_player_key(pl, root, 1, 110); n434_player_key(pl, root + 7, 1, 110); n434_player_key(pl, root + 12, 1, 110);
        run(pl, SR * 2);
        n434_player_key(pl, root, 0, 0); n434_player_key(pl, root + 7, 0, 0); n434_player_key(pl, root + 12, 0, 0);
    } else {
        static const int ch[2][3] = { { 0, 4, 7 }, { -2, 5, 9 } };
        for (int c = 0; c < 2; c++) {
            for (int k = 0; k < 3; k++) n434_player_key(pl, root + ch[c][k], 1, 110);
            run(pl, SR * 7 / 10);
            for (int k = 0; k < 3; k++) n434_player_key(pl, root + ch[c][k], 0, 0);
            run(pl, SR / 10);
        }
    }
    run(pl, SR * 6 / 10);
}
int main(int argc, char **argv)
{
    static N434Player pl; N434Patch p;
    n434_player_init(&pl, SR);
    /* INS-FX: per type a sound that shows the effect well (preset, root note, arp). Types and knobs as in
     * n434_effects.c: INTENSITY 0..127, COLOR/RATE/LEVEL the setting itself. */
    static const struct { int type; const char *preset; int root, arp, i, c, r, l; } ins[] = {
        { 0, "PWM STRINGS", 60, 0, 100, 7, 1, 20 }, { 1, "ACID JUMP", 48, 1, 70, 0, 3, 15 }, { 2, "SUPERSAW", 48, 0, 20, 0, 0, 0 },
        { 3, "SYNC LEAD", 60, 0, 70, 1, 90, 60 }, { 4, "SUB BASS", 48, 1, 90, 1, 15, 90 }, { 5, "SYNC LEAD", 48, 0, 110, 2, 15, 70 },
        { 6, "ARP FILTER", 48, 1, 100, 1, 64, 90 }, { 7, "SUPERSAW", 48, 0, 110, 64, 15, 1 }, { 8, "PWM STRINGS", 60, 0, 100, 64, 2, 1 },
        { 9, "PWM STRINGS", 60, 0, 60, 80, 50, 80 }, { 10, "ORGAN STAB", 60, 0, 110, 0, 90, 80 }, { 11, "PWM STRINGS", 60, 0, 90, 24, 30, 80 },
        { 12, "SUPERSAW", 60, 0, 60, 45, 20, 70 }, { 13, "SUPERSAW", 60, 0, 30, 90, 90, 60 }, { 14, "SUPERSAW", 60, 0, 40, 90, 80, 140 },
        { 15, "SUPERSAW", 60, 0, 70, 80, 30, 130 }, { 16, "RING BELL", 60, 0, 40, 80, 30, 130 }, { 17, "ARP FILTER", 48, 1, 70, 0, 40, 60 },
        { 18, "CHORD ARP", 48, 1, 90, 5, 1, 1 }, { 19, "PWM STRINGS", 60, 0, 60, 4, 0, 0 }, { 20, "SUPERSAW", 60, 0, 60, 12, 0, 90 },
        { 21, "PWM STRINGS", 60, 0, 40, 20, 40, 90 }, { 22, "PWM STRINGS", 60, 0, 80, 2, 110, 15 }, { 23, "SUPERSAW", 60, 0, 50, 1, 100, 15 },
        { 24, "SUPERSAW", 60, 0, 80, 2, 120, 15 }, { 25, "PWM STRINGS", 60, 0, 50, 0, 120, 15 }, { 26, "SUPERSAW", 60, 0, 100, 1, 10, 60 },
        { 27, "SUPERSAW", 60, 0, 90, 1, 30, 140 }, { 28, "ARP FILTER", 48, 1, 80, 12, 130, 40 }, { 29, "RAVE STAB", 60, 0, 60, 13, 140, 40 },
        { 30, "SUPERSAW", 60, 0, 100, 12, 140, 40 }, { 31, "RAVE STAB", 60, 0, 50, 13, 140, 40 }, { 32, "SUPERSAW", 60, 0, 90, 12, 150, 40 },
        { 33, "SUPERSAW", 60, 0, 70, 0, 20, 100 }, { 34, "ARP FILTER", 48, 1, 80, 0, 10, 40 },
    };
    for (unsigned k = 0; k < sizeof ins / sizeof ins[0]; k++) {
        n434_preset_load(n434_preset_find(ins[k].preset), &p);
        p.v[P_TEMPO] = 1280;
        phrase(&pl, &p, ins[k].root, ins[k].arp);                  /* first without */
        p.v[P_INSFX_SW] = 1; p.v[P_INS_TYPE] = (uint16_t)ins[k].type;
        raw(&p, P_INS_INT, ins[k].i); raw(&p, P_INS_COLOR, ins[k].c); raw(&p, P_INS_RATE, ins[k].r); raw(&p, P_INS_LEVEL, ins[k].l);
        phrase(&pl, &p, ins[k].root, ins[k].arp);                  /* then with */
        printf("%5.1f s  INS %-14s (without, with)\n", nbuf / (double)SR, n434_insfx_names[ins[k].type]);
        n434_player_panic(&pl); run(&pl, SR / 3);
    }
    /* REV/DELAY: a single short note and a chord, with the tail */
    static const struct { int type, time, fbk, lr, hf; } rv[] = {
        { 0, 70, 0, 64, 90 }, { 1, 90, 0, 64, 100 }, { 2, 115, 0, 64, 110 }, { 3, 375, 45, 64, 100 }, { 4, 700, 45, 64, 90 },
        { 5, 900, 55, 64, 80 }, { 6, 850, 50, 64, 80 }, { 7, 280, 60, 64, 100 }, { 8, 300, 40, 60, 40 }, { 9, 30, 0, 50, 30 },
    };
    for (unsigned k = 0; k < sizeof rv / sizeof rv[0]; k++) {
        n434_preset_load(n434_preset_find(k < 5 ? "ARP FILTER" : "TRIPLET ARP"), &p);
        p.v[P_TEMPO] = 1280;
        p.v[P_REV_SW] = 1; p.v[P_REV_TYPE] = (uint16_t)rv[k].type; p.v[P_REV_SEND] = 110;
        raw(&p, P_REV_LEVEL, 90); raw(&p, P_REV_TIME, rv[k].time); raw(&p, P_REV_FBK, rv[k].fbk); raw(&p, P_REV_LR, rv[k].lr); raw(&p, P_REV_HF, rv[k].hf);
        n434_player_set_patch(&pl, &p);
        n434_player_key(&pl, 72, 1, 120); run(&pl, SR / 8); n434_player_key(&pl, 72, 0, 0); run(&pl, SR * 6 / 5);
        phrase(&pl, &p, 60, 0);
        run(&pl, SR * 3 / 2);
        printf("%5.1f s  REV %-14s\n", nbuf / (double)SR, n434_rev_names[rv[k].type]);
        n434_player_panic(&pl); n434_effects_clear(&pl.fx); run(&pl, SR / 3);
    }
    /* UNISON: sawtooth lead, first without, then with (plus hall) */
    n434_preset_load(n434_preset_find("ARP FILTER"), &p);
    for (int u = 0; u < 2; u++) {
        p.v[P_UNISON] = (uint16_t)u;
        if (u) { p.v[P_REV_SW] = 1; p.v[P_REV_TYPE] = 2; p.v[P_REV_SEND] = 70; raw(&p, P_REV_LEVEL, 80); raw(&p, P_REV_TIME, 100); raw(&p, P_REV_HF, 100); }
        n434_player_set_patch(&pl, &p);
        static const int mel[] = { 60, 63, 67, 70, 72, 70, 67, 63 };
        for (int i = 0; i < 8; i++) { n434_player_key(&pl, mel[i], 1, 110); run(&pl, SR / 4); n434_player_key(&pl, mel[i], 0, 0); }
        run(&pl, SR);
        printf("UNISON %s\n", u ? "ON" : "OFF");
    }
    wav(argc > 1 ? argv[1] : "effecten.wav");
    printf("%.1f s\n", nbuf / (double)SR);
    return 0;
}
