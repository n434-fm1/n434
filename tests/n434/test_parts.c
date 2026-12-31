/* test_parts.c - the tracks: dividing voices, minimum per track, CPU time, separate arpeggiators, shared reverb. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_player.h"
#include "../../firmware/src/n434/n434_presets.h"
#define SR 44100
static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL l%d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static N434Player pl;
static int hot, peak;
static void run(int blocks) { int16_t o[32]; while (blocks-- > 0) { n434_player_render_s16(&pl, o, 16); for (int i = 0; i < 32; i++) { int a = abs(o[i]); if (a > peak) peak = a; if (a > 28000) hot++; } } }
static int cnt(int k, int held) { int c = 0; for (int i = 0; i < N434FX_MAX_VOICES; i++) { N434FxVoice *v = &pl.pool.voice[i]; c += v->active && v->part == k && !v->dying && !(held && v->released); } return c; }
static int cost(void) { int c = 0; for (int i = 0; i < N434FX_MAX_VOICES; i++) { N434FxVoice *v = &pl.pool.voice[i]; if (v->active && !v->dying) c += pl.pool.cost[v->part]; } return c; }
static int sounds(int k, int note) { for (int i = 0; i < N434FX_MAX_VOICES; i++) { N434FxVoice *v = &pl.pool.voice[i]; if (v->active && !v->released && v->part == k && v->note == note) return 1; } return 0; }
static void sound(int k, const char *name)
{
    N434Patch p; int i = n434_preset_find(name);
    CHECK(i >= 0, "sound %s doesn't exist", name);
    n434_preset_load(i, &p); p.v[P_TEMPO] = 1200; p.v[P_ARP_SW] = 0; p.v[P_CHORD_SW] = 0;
    n434_player_part_patch(&pl, k, &p);
}
static uint32_t x = 1; static int rnd(int n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (int)(x % (uint32_t)n); }

int main(void)
{
    static const int CH[4] = { 57, 60, 64, 67 };
    /* the bass and the solo stay, whatever the chords do */
    n434_player_init(&pl, SR);
    sound(PART_BASS, "RUBBER BASS"); sound(PART_CHORDS, "GARAGE CHORD"); sound(PART_LEAD, "GLIDE SQUARE");
    n434_player_part_key(&pl, PART_BASS, 33, 1, 0); n434_player_part_key(&pl, PART_LEAD, 76, 1, 0); run(20);
    for (int r = 0; r < 60; r++) {
        for (int i = 0; i < 4; i++) n434_player_part_key(&pl, PART_CHORDS, CH[i] + r % 5, 1, 0);
        run(10 + rnd(60));
        CHECK(sounds(PART_BASS, 33), "bass gone in round %d", r); CHECK(sounds(PART_LEAD, 76), "solo gone in round %d", r);
        CHECK(cnt(PART_CHORDS, 1) == 4, "chord has %d voices", cnt(PART_CHORDS, 1));
        for (int i = 0; i < 4; i++) n434_player_part_key(&pl, PART_CHORDS, CH[i] + r % 5, 0, 0);
        run(rnd(30));
    }
    n434_player_part_key(&pl, PART_BASS, 33, 0, 0); n434_player_part_key(&pl, PART_LEAD, 76, 0, 0); run(4000);
    CHECK(n434fx_pool_voices(&pl.pool) == 0, "a voice hangs");

    /* the chords may borrow, and give back as soon as the bass and the solo play */
    for (int i = 0; i < 8; i++) n434_player_part_key(&pl, PART_CHORDS, 50 + 2 * i, 1, 0);
    run(4); CHECK(cnt(PART_CHORDS, 1) == 8, "playing alone: %d of 8 voices", cnt(PART_CHORDS, 1));
    n434_player_part_key(&pl, PART_BASS, 33, 1, 0); n434_player_part_key(&pl, PART_LEAD, 76, 1, 0); run(4);
    CHECK(sounds(PART_BASS, 33) && sounds(PART_LEAD, 76) && cnt(PART_CHORDS, 1) == 6, "borrowed voices not back (%d)", cnt(PART_CHORDS, 1));

    /* too heavy together: stay below the limit, bass and solo go on sounding */
    n434_player_init(&pl, SR);
    sound(PART_BASS, "NEURO WOB"); sound(PART_CHORDS, "SPECTRUM"); sound(PART_LEAD, "HOOVER"); n434_player_fx_part(&pl, PART_LEAD);
    for (int i = 0; i < 4; i++) n434_player_part_key(&pl, PART_CHORDS, CH[i], 1, 0);
    n434_player_part_key(&pl, PART_BASS, 33, 1, 0); run(8); n434_player_part_key(&pl, PART_LEAD, 76, 1, 0); run(80);
    CHECK(cost() + pl.pool.fx_cost <= 111, "CPU time %d + %d", cost(), pl.pool.fx_cost);
    CHECK(sounds(PART_BASS, 33) && sounds(PART_LEAD, 76) && cnt(PART_CHORDS, 1) >= 1, "heavy: a track is silent");
    printf("heavy: bass %d, chords %d, solo %d voices, %d waves\n", cnt(0, 1), cnt(1, 1), cnt(2, 1), cost());

    /* the safety net: computing for too long takes voices away until it fits; bass and solo stay, and the limit comes back */
    { int b = cnt(PART_BASS, 1), l = cnt(PART_LEAD, 1), c0 = cnt(PART_CHORDS, 1);
      n434_player_part_key(&pl, PART_CHORDS, 50, 1, 0); run(4); c0 = cnt(PART_CHORDS, 1);
      for (int i = 0; i < 40; i++) { n434fx_overload(&pl.pool, 99); run(16); }
      CHECK(cnt(PART_CHORDS, 1) <= c0 && cnt(PART_CHORDS, 1) <= 1 && b > 0 && l > 0 && cnt(PART_BASS, 1) >= 1 && cnt(PART_LEAD, 1) >= 1, "safety net: %d chords, bass %d, solo %d", cnt(PART_CHORDS, 1), cnt(PART_BASS, 1), cnt(PART_LEAD, 1));
      CHECK(pl.pool.trim > 0, "safety net: limit not lowered");
 for (int i = 0; i < 20000; i++) n434fx_overload(&pl.pool, 50);
      CHECK(pl.pool.trim == 0, "safety net: limit doesn't come back (%d)", pl.pool.trim); }

    /* single peaks (a heavy strike) cost no voice, and RAVE PAD keeps 8 of them, with the rhythm 7 */
    for (int d = 0; d < 2; d++) { int n0, w = 8 - d; n434_player_init(&pl, SR); sound(PART_LEAD, "RAVE PAD"); n434_player_fx_part(&pl, PART_LEAD); if (d) n434_player_rhythm_toggle(&pl); run(4);
      for (int i = 0; i < 8; i++) n434_player_part_key(&pl, PART_LEAD, 48 + 3 * i, 1, 0);
      run(16); n0 = cnt(PART_LEAD, 1);
      for (int i = 0; i < 200; i++) { n434fx_overload(&pl.pool, i % 3 ? 88 : 105); run(16); }
      CHECK(n0 == w && cnt(PART_LEAD, 1) == w && pl.pool.trim == 0, "RAVE PAD: %d voices, after peaks %d", n0, cnt(PART_LEAD, 1)); }

    /* random playing with all kinds of sounds: never too much, never hanging voices */
    for (int t = 0; t < 40; t++) {
        n434_player_init(&pl, SR);
        for (int k = 0; k < 3; k++) { N434Patch p; n434_preset_load(rnd(N434_NPRESETS), &p); p.v[P_ARP_SW] = 0; n434_player_part_patch(&pl, k, &p); }
        n434_player_fx_part(&pl, rnd(3));
        uint8_t on[3][128]; memset(on, 0, sizeof on);
        for (int e = 0; e < 150; e++) {
            int k = rnd(3), n = 30 + rnd(60), max = 0;
            on[k][n] ^= 1; n434_player_part_key(&pl, k, n, on[k][n], 0); run(1 + rnd(12));
            for (int i = 0; i < 3; i++) max += cnt(i, 0) > 0;
            CHECK(cost() + pl.pool.fx_cost <= 111 || (max < 2) || cnt(PART_CHORDS, 0) <= 1, "CPU time %d + %d", cost(), pl.pool.fx_cost);
            CHECK(n434fx_pool_voices(&pl.pool) <= 8, "too many voices");
        }
        for (int k = 0; k < 3; k++) for (int n = 0; n < 128; n++) if (on[k][n]) n434_player_part_key(&pl, k, n, 0, 0);
        run(2);
        for (int k = 0; k < 3; k++) CHECK(cnt(k, 1) == 0, "track %d hangs", k);
    }

    /* two arpeggiators and the rhythm run together; tempo goes for all */
    n434_player_init(&pl, SR);
    for (int k = 0; k < 2; k++) { N434Patch p; n434_preset_load(n434_preset_find(k ? "GARAGE CHORD" : "RUBBER BASS"), &p); p.v[P_TEMPO] = 1240; p.v[P_ARP_SW] = 1; p.v[P_ARP_STYLE] = k ? 36 : 56; p.v[P_ARP_GRID] = 5; n434_player_part_patch(&pl, k, &p); }
    n434_player_rhythm_toggle(&pl); run(1000);
    n434_player_part_key(&pl, 0, 33, 1, 0); run(377); n434_player_part_key(&pl, 1, 60, 1, 0);
    for (int i = 0; i < 200; i++) { run(7); CHECK(pl.part[0].arp.pending || pl.part[1].arp.pending || pl.part[0].arp.ticks_left == pl.part[1].arp.ticks_left, "the arps drift apart"); CHECK(pl.part[0].arp.ticks_left == pl.rhy.ticks_left, "arp and rhythm drift apart"); }
    CHECK(pl.part[2].synth.patch.v[P_TEMPO] == 1240, "tempo not shared");

    /* muted track: no sound, in the reverb neither */
    n434_player_init(&pl, SR); sound(PART_LEAD, "GLASS KEYS"); n434_player_fx_part(&pl, PART_LEAD); pl.part[PART_LEAD].mute = 1; run(200);
    peak = 0; n434_player_part_key(&pl, PART_LEAD, 72, 1, 0); run(500); CHECK(peak == 0, "muted track sounds (%d)", peak);
    pl.part[PART_LEAD].mute = 0; run(500); CHECK(peak > 500, "track doesn't come back (%d)", peak);

    /* MIX: DRUMS at 0 is silent, at 50 a quarter (12 dB softer) */
    { int p100, p50; N434DrumSet ds; n434_drumset_init(&ds, 2);
      n434_player_init(&pl, SR); pl.dset = &ds; peak = 0; n434_player_drum(&pl, 36, 100); run(300); p100 = peak;
      n434_player_init(&pl, SR); pl.dset = &ds; pl.dlevel = 50; run(200); peak = 0; n434_player_drum(&pl, 36, 100); run(300); p50 = peak;
      n434_player_init(&pl, SR); pl.dset = &ds; pl.dlevel = 0; run(200); peak = 0; n434_player_drum(&pl, 36, 100); run(300);
      CHECK(peak == 0, "drums at 0 sound (%d)", peak); CHECK(p100 > 2000 && abs(p50 * 4 - p100) < p100 / 10, "drums at 50: %d of %d", p50, p100); }

    /* the temporary arp style belongs to a track: when another track takes the place, the first one gets its own style back */
    n434_player_init(&pl, SR); n434_player_select(&pl, PART_BASS); n434_player_grid_begin_arp(&pl);
    CHECK(pl.part[PART_BASS].arp.style == &pl.rec.st, "GRID ARP doesn't take the track");
    n434_player_select(&pl, PART_LEAD); n434_player_grid_begin_arp(&pl);
    CHECK(pl.part[PART_BASS].arp.style != &pl.rec.st && pl.part[PART_LEAD].arp.style == &pl.rec.st, "GRID ARP: style not back");
    n434_player_select(&pl, PART_BASS); n434_player_rec_start(&pl, REC_RHYTHM, 0, 16);
    CHECK(pl.part[PART_LEAD].arp.style != &pl.rec.st, "RECORD: style not back"); n434_player_rec_stop(&pl);

    /* the same note on twice (panel and MIDI) and up once: nothing hangs, with a SOLO sound neither */
    n434_player_init(&pl, SR); sound(PART_BASS, "SUB BASS");
    n434_player_part_key(&pl, PART_BASS, 40, 1, 0); run(5); n434_player_part_key(&pl, PART_BASS, 40, 1, 0); run(5);
    n434_player_part_key(&pl, PART_BASS, 40, 0, 0); run(4000); CHECK(n434fx_pool_voices(&pl.pool) == 0, "double note hangs");
    /* ARP on and off while you hold keys, another chord, another sound: nothing hangs, no ghost notes */
    for (int t = 0; t < 400; t++) {
        N434Patch p; uint8_t on[128] = { 0 };
        if (t % 20 == 0) n434_player_init(&pl, SR);
        n434_preset_load(rnd(90), &p); p.v[P_TEMPO] = 2000;
        n434_player_part_patch(&pl, PART_CHORDS, &p);
        for (int i = 0; i < 60; i++) {
            int n = 48 + rnd(24), w = rnd(10);
            if (w < 5) { on[n] = rnd(5) > 1; n434_player_part_key(&pl, PART_CHORDS, n, on[n], 0); }
            else if (w == 5) { p.v[P_ARP_SW] ^= 1; n434_player_part_patch(&pl, PART_CHORDS, &p); }
            else if (w == 6) { p.v[P_CHORD_SW] ^= 1; p.v[P_CHORD_FORM] = (uint16_t)rnd(64); n434_player_part_patch(&pl, PART_CHORDS, &p); }
            else if (w == 7) { p.v[P_ARP_DUR] = (uint16_t)rnd(12); n434_player_part_patch(&pl, PART_CHORDS, &p); }
            else if (w == 8 && !rnd(4)) { n434_player_part_panic(&pl, PART_CHORDS); }
            run(rnd(40));
        }
        for (int n = 0; n < 128; n++) if (on[n]) n434_player_part_key(&pl, PART_CHORDS, n, 0, 0);
        run(2);
        CHECK(cnt(PART_CHORDS, 1) == 0 && !pl.part[PART_CHORDS].arp.running && !pl.part[PART_CHORDS].arp.nphys, "round %d: %d voices hang, arp %d with %d keys", t, cnt(PART_CHORDS, 1), pl.part[PART_CHORDS].arp.running, pl.part[PART_CHORDS].arp.nphys);
    }
    /* hold a chord and then ARP on: the arpeggiator takes it over */
    n434_player_init(&pl, SR); sound(PART_LEAD, "GLIDE SQUARE");
    { N434Patch p = pl.part[PART_LEAD].synth.patch; for (int i = 0; i < 3; i++) n434_player_part_key(&pl, PART_LEAD, CH[i], 1, 0);
      p.v[P_ARP_SW] = 1; n434_player_part_patch(&pl, PART_LEAD, &p); CHECK(pl.part[PART_LEAD].arp.running && pl.part[PART_LEAD].arp.nkeys == 3, "ARP doesn't take over the chord"); }

    /* MUTE and volume glide without a click: the largest jump between two samples stays that of the sound itself */
    { int j[2]; for (int m = 0; m < 2; m++) { int prev = 0; n434_player_init(&pl, SR); sound(PART_BASS, "SUB BASS"); n434_player_part_key(&pl, PART_BASS, 40, 1, 0); run(400); j[m] = 0;
        for (int b = 0; b < 400; b++) { int16_t o[32]; if (m && b % 40 == 20) pl.part[PART_BASS].mute ^= 1; n434_player_render_s16(&pl, o, 16);
            for (int i = 0; i < 32; i += 2) { int d = abs(o[i] - prev); prev = o[i]; if ((b || i) && d > j[m]) j[m] = d; } } }
      CHECK(j[1] < j[0] * 5 / 4 + 40, "MUTE clicks: jump %d against %d", j[1], j[0]); }

    /* SEND: a track can go to the reverb even when the sound of FX TRACK has it off; AUTO (-1) doesn't do that */
    { int tail[2]; for (int m = 0; m < 2; m++) { n434_player_init(&pl, SR); sound(PART_BASS, "RUBBER BASS"); sound(PART_LEAD, "GLIDE SQUARE"); n434_player_fx_part(&pl, PART_LEAD);
        { N434Patch p = pl.part[PART_LEAD].synth.patch; p.v[P_REV_SW] = 0; p.v[P_REV_LEVEL] = 32768 + 100; n434_player_part_patch(&pl, PART_LEAD, &p); }
        n434_player_send(&pl, PART_BASS, m ? 127 : 0); n434_player_part_key(&pl, PART_BASS, 40, 1, 0); run(500); n434_player_part_key(&pl, PART_BASS, 40, 0, 0);
        for (int i = 0; i < 4000 && cnt(PART_BASS, 0); i++) run(1);
        run(8); peak = 0; run(1200); tail[m] = peak; }
      CHECK(tail[0] == 0 && tail[1] > 20, "SEND: reverb tail %d without, %d with", tail[0], tail[1]); }

    /* VOICES down while voices sound: they die out fast, and don't come back when VOICES goes up again */
    n434_player_init(&pl, SR); sound(PART_LEAD, "RAVE PAD");
    for (int i = 0; i < 6; i++) n434_player_part_key(&pl, PART_LEAD, 50 + 3 * i, 1, 0);
    run(200); CHECK(cnt(PART_LEAD, 0) == 6, "VOICES: %d of 6 voices", cnt(PART_LEAD, 0));
    n434fx_set_voices(&pl.pool, 2); run(300); CHECK(n434fx_pool_voices(&pl.pool) == 2, "VOICES 2: still %d voices", n434fx_pool_voices(&pl.pool));
    for (int i = 0; i < 6; i++) n434_player_part_key(&pl, PART_LEAD, 50 + 3 * i, 0, 0);
    n434fx_set_voices(&pl.pool, 8); CHECK(cnt(PART_LEAD, 1) == 0, "VOICES: %d voices hang", cnt(PART_LEAD, 1));

    /* a silent track is skipped, but its LFOs and volume go on: afterwards it sounds exactly like a track that ran along all the time */
    { static int32_t o[2][64][16]; for (int m = 0; m < 2; m++) { int32_t l[16], r[16]; n434_player_init(&pl, SR); sound(PART_LEAD, "GLIDE SQUARE"); sound(PART_BASS, "SUB BASS");
        if (m) n434_player_fx_part(&pl, PART_BASS); else n434_player_fx_part(&pl, PART_LEAD);
        for (int i = 0; i < N434FX_PARTS; i++) { N434Patch p = pl.part[i].synth.patch; p.v[P_INSFX_SW] = p.v[P_REV_SW] = 0; n434_player_part_patch(&pl, i, &p); }
        pl.part[PART_BASS].level = 60; run(30); n434_player_part_key(&pl, PART_BASS, 40, 1, 0);
        for (int b = 0; b < 64; b++) { n434_player_render(&pl, l, r, 16); memcpy(o[m][b], l, sizeof l); } }
      CHECK(!memcmp(o[0], o[1], sizeof o[0]), "silent track: different after skipping"); }
    /* the output: soft stays exactly x4 (one block later), loud is turned down and never clips */
    { static N434Out ob; static int32_t in[400][16]; int late = 0, top = 0, over = 0;
      for (int b = 0; b < 400; b++) { int32_t l[16], r[16]; int amp = b < 100 ? 1 << 20 : b < 200 ? (1 << 26) + rnd(1 << 26) : 1 << 21;
        for (int i = 0; i < 16; i++) { in[b][i] = l[i] = (rnd(2 * amp + 1) - amp); r[i] = -l[i]; }
        n434_out_block(&ob, l, r);
        for (int i = 0; i < 16; i++) {
            if (b && b < 100 && abs(l[i] - (in[b - 1][i] >> 7)) > 1) late++;
            if (abs(l[i]) > top) top = abs(l[i]);
            if (b > 101 && b < 200 && (abs(l[i]) >= 32767 || abs(r[i]) >= 32767)) over++; } }
      CHECK(!late, "output: %d samples not equal", late); CHECK(top <= 32767 && top > 28000, "output: top %d", top); CHECK(!over, "output: %d samples clipped", over);
      for (int b = 0; b < 1500; b++) { int32_t l[16] = { 1 << 20 }, r[16] = { 0 }; n434_out_block(&ob, l, r); }   /* 0,5 s zacht */
      CHECK(ob.g > 16500000 && ob.g <= 1 << 24, "limiter doesn't come back: %d", (int)ob.g); }
    /* a sound is about as loud on every track, without its insert effect too */
    { static const char *const NM[] = { "BOOM BASS", "OCTAVE BASS", "FUZZ BASS", "DONK", "NYLON", "DUB STAB", "ROBOT VOWEL" };
      for (unsigned k = 0; k < sizeof NM / sizeof NM[0]; k++) { double e[2];
        for (int m = 0; m < 2; m++) { N434Patch p; n434_player_init(&pl, SR); n434_player_fx_part(&pl, m ? PART_BASS : PART_LEAD);
          n434_preset_load(n434_preset_find(NM[k]), &p); p.v[P_REV_SW] = p.v[P_ARP_SW] = 0; n434_player_part_patch(&pl, PART_BASS, &p); run(20);
          n434_player_part_key(&pl, PART_BASS, 48, 1, 100); e[m] = 0;
          for (int b = 0; b < 1000; b++) { int32_t l[16], r[16]; n434_player_render(&pl, l, r, 16); for (int i = 0; i < 16; i++) e[m] += (double)l[i] * l[i]; } }
        CHECK(e[0] > e[1] * 0.4 && e[0] < e[1] * 2.5, "%s: %.2f times the energy on another track", NM[k], e[0] / e[1]); } }
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
