/* test_live.c - recording (realtime and step), changing on the bar, MIDI clock (external ticks). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_player.h"
#include "../../firmware/src/n434/n434_presets.h"
#include "../../firmware/src/n434/n434_rhythm_data.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define SR 44100
static int32_t L[16], R[16];
static void frames(N434Player *pl, int n) { while (n > 0) { int k = n < 16 ? n : 16; n434_player_render(pl, L, R, k); n -= k; } }
/* 120 BPM: one tick = 44100*60/120/96 = 229.6875 frames; we render in pieces of 16 and count ticks through the recorder */
static void until_step(N434Player *pl, int step, int frac_pct)   /* up to frac_pct percent into step 'step' (realtime) */
{
    for (int guard = 0; guard < 400000; guard++) {
        const N434Rec *r = &pl->rec;
        if (r->mode == REC_REAL && r->step == step && r->elapsed * 100 >= frac_pct * r->step_len) return;
        frames(pl, 16);
    }
}
static int row_of(const N434ArpStyle *s, int note) { for (int i = 0; i < s->nrows; i++) if (s->orig[i] == note) return i; return -1; }

int main(void)
{
    static N434Player pl; N434Patch p;

    /* 1. realtime rhythm: count-in, four kicks on the beat, kept as a temporary style */
    n434_player_init(&pl, SR);
    n434_preset_load(n434_preset_find("SUB BASS"), &p); p.v[P_TEMPO] = 1200; n434_player_set_patch(&pl, &p);
    n434_player_rhythm(&pl, NULL, 0, 5, 0);                  /* raster 16_ */
    n434_player_rec_start(&pl, REC_RHYTHM, 1, 16);
    CHECK(pl.rec.mode == REC_COUNT, "count in first");
    frames(&pl, SR);                                         /* 1 s: still counting in */
    CHECK(pl.rec.mode == REC_COUNT, "still counting in after 1 s (one bar = 2 s at 120 BPM)");
    n434_player_key(&pl, 36, 1, 100); n434_player_key(&pl, 36, 0, 0);   /* during the count-in: don't record */
    until_step(&pl, 0, 0);
    CHECK(pl.rec.mode == REC_REAL, "after the count-in: record");
    for (int s = 0; s < 16; s += 4) { until_step(&pl, s, 10); n434_player_key(&pl, 36, 1, 100); frames(&pl, 400); n434_player_key(&pl, 36, 0, 0); }
    until_step(&pl, 6, 70);                                  /* 70% into step 6: belongs to step 7 */
    n434_player_key(&pl, 42, 1, 90); n434_player_key(&pl, 42, 0, 0);
    until_step(&pl, 15, 50);
    n434_player_rec_stop(&pl);
    const N434ArpStyle *st = &pl.rec.st;
    int rk = row_of(st, 36), rh = row_of(st, 42);
    CHECK(st->length == 16, "length 16, is %d", st->length);
    CHECK(rk >= 0 && rh >= 0, "rows for kick and hi-hat");
    if (rk >= 0) for (int s = 0; s < 16; s++) CHECK((st->grid[rk][s] != 0) == (s % 4 == 0), "kick on step %d: %d", s, st->grid[rk][s]);
    if (rh >= 0) CHECK(st->grid[rh][7] == 90 && st->grid[rh][6] == 0, "played too late falls on the next step (7)");
    CHECK(pl.rtemp == 1 && pl.rhy.style == &pl.rec.st, "the recording plays as a rhythm style");
    n434_player_rhythm(&pl, NULL, 3, 5, 0);
    CHECK(pl.rtemp == 0, "picking another style: the temporary one is gone");

    /* 2. overdub: a second round on a step that already had notes adds a layer */
    n434_player_rec_start(&pl, REC_RHYTHM, 1, 8);
    until_step(&pl, 2, 10); n434_player_key(&pl, 36, 1, 100); n434_player_key(&pl, 36, 0, 0);
    until_step(&pl, 3, 10); n434_player_key(&pl, 38, 1, 100); n434_player_key(&pl, 38, 0, 0);
    until_step(&pl, 7, 60);
    until_step(&pl, 2, 10); n434_player_key(&pl, 42, 1, 100); n434_player_key(&pl, 42, 0, 0);   /* ronde 2 */
    until_step(&pl, 5, 10);
    n434_player_rec_stop(&pl);
    st = &pl.rec.st;
    CHECK(st->grid[row_of(st, 36)][2] == 100 && st->grid[row_of(st, 42)][2] == 100, "step 2: kick and hi-hat stack");
    CHECK(st->grid[row_of(st, 38)][3] == 100, "step 3 (not played again) stays");

    /* 3. step input arp: notes, chord, TIE, REST, BACK, TO TOP; rows in order of pitch */
    n434_preset_load(n434_preset_find("SUB BASS"), &p); p.v[P_ARP_STYLE] = 5; n434_player_set_patch(&pl, &p);
    n434_player_rec_start(&pl, REC_ARP, 0, 16);
    CHECK(pl.rec.mode == REC_STEP, "step mode");
    n434_player_key(&pl, 67, 1, 0); n434_player_key(&pl, 67, 0, 0);            /* step 1: G */
    n434_player_key(&pl, 60, 1, 0); n434_player_key(&pl, 64, 1, 0);            /* step 2: C+E together */
    n434_player_key(&pl, 60, 0, 0); n434_player_key(&pl, 64, 0, 0);
    n434_player_rec_button(&pl, REC_TIE);                                       /* step 3: C+E held on */
    n434_player_rec_button(&pl, REC_REST);                                      /* step 4: rest */
    n434_player_key(&pl, 72, 1, 0); n434_player_key(&pl, 72, 0, 0);            /* step 5: high C ... */
    n434_player_rec_button(&pl, REC_BACK);                                      /* ... on second thoughts not */
    n434_player_key(&pl, 62, 1, 0); n434_player_key(&pl, 62, 0, 0);            /* step 5: D */
    n434_player_rec_button(&pl, REC_TOP);                                       /* length 5 */
    CHECK(pl.rec.cursor == 0 && pl.rec.top == 5, "TO TOP: length 5, back to step 1 (top %d)", pl.rec.top);
    n434_player_rec_stop(&pl);
    st = &pl.rec.st;
    CHECK(st->length == 5, "length 5, is %d", st->length);
    CHECK(st->nrows == 5 && st->orig[0] == 60 && st->orig[1] == 62 && st->orig[2] == 64 && st->orig[3] == 67 && st->orig[4] == 72,
          "rows in order of pitch, row 1 = lowest (%d rows: %d %d %d %d)", st->nrows, st->orig[0], st->orig[1], st->orig[2], st->orig[3]);
    CHECK(st->grid[3][0] == 100 && st->grid[0][1] == 100 && st->grid[2][1] == 100, "notes on steps 1 and 2");
    CHECK(st->grid[0][2] == N434_ARP_TIE && st->grid[2][2] == N434_ARP_TIE, "TIE on step 3");
    int empty = 1; for (int r = 0; r < 5; r++) if (st->grid[r][3]) empty = 0;
    CHECK(empty, "REST on step 4");
    CHECK(st->grid[1][4] == 100 && st->grid[4][4] == 0, "BACK took the high C away, D is on step 5");
    CHECK(pl.atemp == 1 && n434_cur(&pl)->arp.style == &pl.rec.st, "the recording plays as an arpeggio style");
    p.v[P_ARP_STYLE] = 6; n434_player_set_patch(&pl, &p);
    CHECK(pl.atemp == 0, "another arp style: the temporary one is gone");

    /* 4. changing on the bar */
    n434_player_init(&pl, SR);
    n434_preset_load(n434_preset_find("SUB BASS"), &p); p.v[P_TEMPO] = 1200; n434_player_set_patch(&pl, &p);
    n434_player_rhythm(&pl, NULL, 16, 5, 0);
    n434_player_rhythm_toggle(&pl);
    frames(&pl, SR / 2);                                     /* a quarter */
    const N434ArpStyle *old = pl.rhy.style;
    n434_player_rhythm(&pl, NULL, 20, 5, 0);
    CHECK(pl.rhy.style == old && pl.rhy.next == pl.rstyles[20], "the new style waits for the bar");
    frames(&pl, SR);                                         /* up to 1.5 quarters... still in bar 1 */
    CHECK(pl.rhy.style == old, "halfway the bar: still the old one");
    frames(&pl, SR / 2 + 2000);                              /* past 2 s: bar 2 */
    CHECK(pl.rhy.style == pl.rstyles[20] && pl.rhy.next == NULL, "changed on the bar");
    CHECK(pl.rhy.step >= 1 && pl.rhy.step <= 2, "and from step 1 (now step %d)", pl.rhy.step);

    /* 5. MIDI clock: without ticks all stands still, with ticks it runs along exactly */
    n434_player_init(&pl, SR);
    n434_preset_load(n434_preset_find("SUB BASS"), &p); n434_player_set_patch(&pl, &p);
    n434_player_rhythm(&pl, NULL, 16, 5, 0);
    n434_player_set_ext(&pl, 1);
    n434_player_rhythm_toggle(&pl);
    frames(&pl, 16);
    uint32_t b0 = pl.rhy.beats;
    frames(&pl, SR);
    CHECK(pl.rhy.beats == b0, "no clock: the rhythm waits");
    for (int k = 0; k < 6; k++) { n434_player_ext_ticks(&pl, 4); frames(&pl, 16); }   /* 6 MIDI clocks = a 16th */
    CHECK(pl.rhy.beats == b0 + 1, "6 clocks = one step (%u)", pl.rhy.beats - b0);
    for (int k = 0; k < 24 * 4; k++) { n434_player_ext_ticks(&pl, 4); frames(&pl, 16); }   /* one bar */
    CHECK(pl.rhy.beats == b0 + 17, "16 steps on, one bar later (%u)", pl.rhy.beats - b0);
    /* the arp stands still: ticks aren't saved up */
    p.v[P_ARP_SW] = 1; n434_player_set_patch(&pl, &p);
    for (int k = 0; k < 200; k++) { n434_player_ext_ticks(&pl, 4); frames(&pl, 16); }
    n434_player_key(&pl, 60, 1, 0);
    frames(&pl, 16);
    int st0 = n434_cur(&pl)->arp.step;
    frames(&pl, 16 * 10);
    CHECK(n434_cur(&pl)->arp.step == st0, "arp: no saved-up ticks at the start");
    n434_player_set_ext(&pl, 0);

    /* 6. drum grid: copy of the style, on/off per step, length, and the rhythm plays the edited version */
    n434_player_init(&pl, SR);
    n434_preset_load(n434_preset_find("SUB BASS"), &p); p.v[P_TEMPO] = 1200; n434_player_set_patch(&pl, &p);
    n434_player_rhythm(&pl, NULL, 0, 5, 0);
    n434_player_rhythm_toggle(&pl);
    frames(&pl, 4000);
    const N434ArpStyle *orig = pl.rstyles[0];
    n434_player_grid_begin(&pl);
    CHECK(pl.rtemp && memcmp(&pl.rec.st, orig, sizeof *orig) == 0, "grid: a copy of the chosen style");
    CHECK(pl.rhy.style == &pl.rec.st && pl.rhy.next == NULL, "grid: the rhythm plays the copy at once");
    rk = row_of(&pl.rec.st, 36);
    int had = rk >= 0 ? pl.rec.st.grid[rk][3] : 0;
    CHECK(n434_player_grid_set(&pl, 3, 36, had ? 0 : 110) == 0, "grid: setting works");
    rk = row_of(&pl.rec.st, 36);
    CHECK(rk >= 0 && pl.rec.st.grid[rk][3] == (had ? 0 : 110), "grid: step 4 of the kick switched");
    CHECK(memcmp(orig, &n434_rhythm_styles[0], sizeof *orig) == 0, "grid: the built-in style stays unchanged");
    n434_player_grid_set(&pl, 5, 56, 90);                   /* new instrument: cowbell */
    CHECK(row_of(&pl.rec.st, 56) >= 0 && pl.rec.st.grid[row_of(&pl.rec.st, 56)][5] == 90, "grid: a new instrument gets a row");
    {   /* moving and merging rows */
        int r56 = row_of(&pl.rec.st, 56), n0 = pl.rec.st.nrows;
        n434_player_grid_move(&pl, 56, 75);                  /* cowbell -> claves (no row yet): same place, same hits */
        CHECK(row_of(&pl.rec.st, 56) < 0 && row_of(&pl.rec.st, 75) == r56 && pl.rec.st.grid[r56][5] == 90 && pl.rec.st.nrows == n0, "grid: a row moves with its pattern");
        int r36 = row_of(&pl.rec.st, 36); uint8_t kick[N434_ARP_STEPS]; memcpy(kick, pl.rec.st.grid[r36], sizeof kick);
        n434_player_grid_move(&pl, 75, 36);                  /* claves onto the kick: merge */
        r36 = row_of(&pl.rec.st, 36);
        CHECK(row_of(&pl.rec.st, 75) < 0 && pl.rec.st.nrows == n0 - 1 && r36 >= 0 && pl.rec.st.grid[r36][5] == (kick[5] > 90 ? kick[5] : 90), "grid: merge, one row less");
        int same = 1; for (int s = 0; s < N434_ARP_STEPS; s++) if (s != 5 && pl.rec.st.grid[r36][s] != kick[s]) same = 0;
        CHECK(same && pl.rec.st.orig[pl.rec.st.nrows] == 128, "grid: the kick keeps its own hits, the empty row is cleaned up");
    }
    n434_player_grid_len(&pl, 12);
    CHECK(pl.rec.st.length == 12, "grid: length 12");
    for (int k = 0; k < 400; k++) { frames(&pl, 256); CHECK(pl.rhy.step < 12, "grid: the rhythm stays within 12 steps"); if (fails) break; }
    n434_player_grid_begin(&pl);
    CHECK(pl.rec.st.length == 12, "opening grid again: the edits stay (temporary)");
    n434_player_rhythm(&pl, NULL, 4, 5, 0);
    CHECK(pl.rtemp == 0, "grid: another style picked, the edit is gone (as with a recording)");

    /* 7. live mute: a muted drum doesn't play in the rhythm, it does in the preview */
    {
        static N434Player m; N434Patch pp;
        n434_player_init(&m, SR); n434_preset_load(n434_preset_find("SUB BASS"), &pp); pp.v[P_TEMPO] = 1200; n434_player_set_patch(&m, &pp);
        n434_player_rhythm(&m, NULL, 0, 5, 0);
        n434_player_mute(&m, 36, 1);
        n434_player_rhythm_toggle(&m);
        int kick = 0;
        for (int k = 0; k < 600; k++) { frames(&m, 64); for (int v = 0; v < N434_DRUM_VOICES; v++) if (m.drums.v[v].active && m.drums.v[v].note == 36) kick = 1; }
        CHECK(!kick, "mute: no kick in the rhythm");
        n434_player_drum(&m, 36, 100);
        int heard = 0; for (int v = 0; v < N434_DRUM_VOICES; v++) if (m.drums.v[v].active && m.drums.v[v].note == 36) heard = 1;
        CHECK(heard, "mute: the preview does sound");
        n434_player_mute(&m, 36, 0);
        kick = 0;
        for (int k = 0; k < 600; k++) { frames(&m, 64); for (int v = 0; v < N434_DRUM_VOICES; v++) if (m.drums.v[v].active && m.drums.v[v].note == 36) kick = 1; }
        CHECK(kick, "unmute: the kick is back");
    }

    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
