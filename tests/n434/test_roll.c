/* test_roll.c - patterns per track (ROLL): editing, playing on the bar, together with keys, ARP, HOLD and CHORD. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_player.h"
#include "../../firmware/src/n434/n434_presets.h"
#define SR 44100
static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; if (fails < 40) { printf("FAIL l%d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static N434Player pl;
static uint32_t x = 1; static int rnd(int n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (int)(x % (uint32_t)n); }
static void blk(void) { int32_t l[16], r[16]; n434_player_render(&pl, l, r, 16); }
static void run(int b) { while (b-- > 0) blk(); }
static int cnt(int k) { int c = 0; for (int i = 0; i < N434FX_MAX_VOICES; i++) { N434FxVoice *v = &pl.pool.voice[i]; c += v->active && v->part == k && !v->dying && !v->released; } return c; }
static int sounds(int k, int note) { for (int i = 0; i < N434FX_MAX_VOICES; i++) { N434FxVoice *v = &pl.pool.voice[i]; if (v->active && !v->released && !v->dying && v->part == k && v->note == note) return 1; } return 0; }
static void setup(void)
{
    static const char *const S[3] = { "RUBBER BASS", "GARAGE CHORD", "GLIDE SQUARE" };
    n434_player_init(&pl, SR);
    for (int k = 0; k < 3; k++) { N434Patch p; n434_preset_load(n434_preset_find(S[k]), &p); p.v[P_TEMPO] = 1200; p.v[P_ARP_SW] = p.v[P_CHORD_SW] = p.v[P_UNISON] = p.v[P_OSC_MODE] = 0; p.v[P_SOLO] = 1; n434_player_part_patch(&pl, k, &p); }
}
static void param(int k, int id, int v) { N434Patch p = pl.part[k].synth.patch; p.v[id] = (uint16_t)v; n434_player_part_patch(&pl, k, &p); }
static void to_step(int s) { int g = 0; while (pl.rstep != s && g++ < 40000) blk(); CHECK(pl.rstep == s, "step %d doesn't come", s); }
static int idle(void) { for (int k = 0; k < 3; k++) { N434Part *q = &pl.part[k]; if (cnt(k) || q->arp.running || q->arp.nphys || q->arp.nkeys) return 0; for (int i = 0; i < 4; i++) if (q->ukey[i] | q->rkey[i]) return 0; for (int i = 0; i < 128; i++) if (q->nexp[i]) return 0; } return 1; }

int main(void)
{
    N434Roll r;
    /* editing: never an overlap on one pitch, never outside the grid */
    n434_roll_init(&r);
    CHECK(!n434_roll_put(&r, 0, 40, 8, 100) && !n434_roll_put(&r, 4, 40, 8, 90) && r.n == 2 && r.note[0].len == 4, "the note before isn't shortened");
    n434_roll_put(&r, 2, 40, 9, 90); CHECK(r.note[0].len == 2 && r.note[2].len == 2, "insert: %d and %d", r.note[0].len, r.note[2].len);
    n434_roll_put(&r, 0, 40, 64, 80); CHECK(r.n == 3 && r.note[0].len == 2 && r.note[0].vel == 80, "longer than the next note");
    CHECK(n434_roll_at(&r, 1, 40) == 0 && n434_roll_at(&r, 13, 40) < 0, "what sounds on a step");
    n434_roll_put(&r, 14, 50, 8, 80); CHECK(n434_roll_len(&r, n434_roll_find(&r, 14, 50)) == 2, "past the end of the pattern");
    r.bars = 2; CHECK(n434_roll_len(&r, n434_roll_find(&r, 14, 50)) == 8, "longer pattern: the note is whole again"); r.bars = 1;
    CHECK(!n434_roll_move(&r, 14, 50, 40) && n434_roll_find(&r, 14, 40) >= 0 && r.n == 4, "move"); CHECK(n434_roll_move(&r, 14, 50, 41) < 0, "moving nothing");
    n434_roll_init(&r);
    for (int i = 0; i < 64; i++) CHECK(!n434_roll_put(&r, i, 40, 1, 100), "note %d", i);
    CHECK(n434_roll_put(&r, 0, 41, 1, 100) < 0 && !n434_roll_put(&r, 0, 40, 1, 50), "65th note"); CHECK(!n434_roll_del(&r, 5, 40) && r.n == 63 && !n434_roll_put(&r, 0, 41, 1, 100), "room again");
    n434_roll_init(&r); r.bars = 4;
    for (int t = 0; t < 40000; t++) {
        int s = rnd(64), n = 40 + rnd(4), w = rnd(8);
        if (w < 5) n434_roll_put(&r, s, n, 1 + rnd(20), rnd(128)); else if (w < 7) n434_roll_del(&r, s, n); else n434_roll_move(&r, s, n, 40 + rnd(4));
        static uint8_t g[4][65]; memset(g, 0, sizeof g); int bad = r.n > 64;
        for (int i = 0; i < r.n; i++) { N434RollNote *q = &r.note[i]; if (q->len < 1 || q->start + q->len > 64 || !q->vel) bad = 1; else for (int j = 0; j < q->len; j++) if (g[q->note - 40][q->start + j]++) bad = 1; }
        CHECK(!bad, "round %d: overlap or invalid", t); if (bad) break;
    }

    /* playing: every note on its step, as long as drawn; every track its own length */
    setup();
    n434_roll_put(&pl.part[0].pat[0], 0, 36, 2, 100); n434_roll_put(&pl.part[0].pat[0], 8, 36, 1, 100); n434_roll_put(&pl.part[0].pat[0], 9, 36, 7, 100);
    pl.part[1].pat[0].bars = 2; for (int i = 0; i < 3; i++) n434_roll_put(&pl.part[1].pat[0], 16, 60 + 4 * i, 16, 90);
    pl.part[2].pat[0].bars = 4; n434_roll_put(&pl.part[2].pat[0], 63, 72, 4, 90);
    run(200); CHECK(idle(), "pattern sounds without the rhythm");
    for (int swing = 50; swing <= 75; swing += 25) {
        long t0 = -1, f = 0; int last = -1;
        n434_swing = swing; n434_player_rhythm_toggle(&pl);
        for (int b = 0; b < 2 * 5513 * 4; b++) {          /* 8 bars of 2 s, in blocks of 16 */
            blk();
            int s = pl.rstep, i = s % 16;
            if (s != last) {
                double ms = (double)(f - (t0 < 0 ? t0 = f : t0)) * 1000 / SR, w = (last < 0 ? 0 : 0);
                static int turn; if (last < 0) turn = 0; else if (s < last) turn++;
                w = turn * 8000.0 + s / 2 * 250.0 + (s & 1 ? 250.0 * swing / 100 : 0);
                CHECK(ms - w < 7 && w - ms < 7, "swing %d step %d at %.1f ms, expected %.1f", swing, s, ms, w);
                CHECK(last < 0 || s == (last + 1) % 64, "step %d after %d", s, last);
                CHECK(sounds(0, 36) == (i < 2 || i >= 8), "BASS step %d: %d", s, sounds(0, 36));
                CHECK(cnt(1) == (s % 32 >= 16 ? 3 : 0), "CHORDS step %d: %d voices", s, cnt(1));
                CHECK(cnt(2) == (s == 63), "LEAD step %d", s);
                last = s;
            }
            f += 16;
        }
        n434_player_rhythm_stop(&pl); CHECK(idle() && pl.rstep < 0, "stop: something hangs"); run(50);
    }
    n434_swing = 50;

    /* pattern off, empty, TRANSP, and a note you take away while it sounds */
    n434_player_rhythm_toggle(&pl); to_step(10); pl.part[0].pat[0].on = 0; to_step(16); CHECK(!cnt(0), "off: the last note ends"); to_step(25); CHECK(!cnt(0), "pattern off plays anyway");
    pl.part[0].pat[0].on = 1; pl.rtransp = 5; to_step(33); CHECK(sounds(0, 41) && !sounds(0, 36), "TRANSP"); pl.rtransp = 0; to_step(34); CHECK(!cnt(0), "TRANSP back: the old note hangs");
    to_step(50); CHECK(cnt(1) == 3, "chord"); n434_roll_del(&pl.part[1].pat[0], 16, 64); to_step(51); CHECK(cnt(1) == 2, "a note taken away sounds on");
    n434_player_roll_clear(&pl, 1); CHECK(cnt(1) == 0 && !pl.part[1].pat[0].n, "clear");
    n434_rhythm_restart(&pl.rhy); run(2); CHECK(pl.rstep == 0 && sounds(0, 36), "RESTART: step %d", pl.rstep);

    /* playing along yourself: the same note stays with whoever lets go of it last */
    to_step(4); n434_player_part_key(&pl, 0, 36, 1, 0); to_step(8); to_step(12); n434_player_part_key(&pl, 0, 36, 0, 0); run(2); CHECK(sounds(0, 36), "key up: the pattern was still holding it");
    to_step(16); n434_player_part_key(&pl, 0, 36, 1, 0); to_step(20); CHECK(sounds(0, 36), "pattern note over: you were still holding it"); n434_player_part_key(&pl, 0, 36, 0, 0); CHECK(!cnt(0), "hangs");
    n434_player_part_key(&pl, 0, 43, 1, 0); to_step(24); CHECK(sounds(0, 43) && sounds(0, 36), "playing along"); n434_player_part_key(&pl, 0, 43, 0, 0);
    /* another sound in the middle of a note: silent, and the next note plays again */
    to_step(26); n434_player_part_panic(&pl, 0); CHECK(!cnt(0), "another sound"); to_step(32); CHECK(sounds(0, 36), "the pattern doesn't go on after another sound");
    n434_player_rhythm_stop(&pl);

    /* CHORD and ARP: the pattern plays like a key */
    setup(); param(1, P_CHORD_SW, 1); n434_roll_put(&pl.part[1].pat[0], 0, 60, 4, 100); n434_player_rhythm_toggle(&pl); run(2);
    CHECK(cnt(1) == pl.chords[pl.part[1].synth.patch.v[P_CHORD_FORM] & 63]->count, "CHORD: %d voices", cnt(1)); to_step(4); CHECK(!cnt(1), "CHORD hangs"); n434_player_rhythm_stop(&pl);
    for (int hold = 0; hold < 2; hold++) {
        setup(); param(2, P_ARP_SW, 1); n434_player_part_hold(&pl, 2, hold);
        for (int i = 0; i < 3; i++) { n434_roll_put(&pl.part[2].pat[0], 0, 60 + 4 * i, 8, 100); n434_roll_put(&pl.part[2].pat[0], 8, 57 + 4 * i, 4, 100); }
        n434_player_rhythm_toggle(&pl); run(2); CHECK(pl.part[2].arp.running && pl.part[2].arp.nkeys == 3 && pl.part[2].arp.step == 1, "ARP doesn't start along (step %d)", pl.part[2].arp.step);
        CHECK(pl.part[2].arp.ticks_left == pl.rhy.ticks_left && pl.part[2].arp.acc == pl.rhy.acc, "ARP doesn't run with the rhythm: %d/%d, %u/%u", pl.part[2].arp.ticks_left, pl.rhy.ticks_left, pl.part[2].arp.acc, pl.rhy.acc);
        to_step(8); CHECK(pl.part[2].arp.running && pl.part[2].arp.nkeys == 3 && pl.part[2].arp.keys[0] == 57, "ARP: chord change (%d keys, lowest %d)", pl.part[2].arp.nkeys, pl.part[2].arp.keys[0]);
        to_step(12); CHECK(pl.part[2].arp.running == hold, "ARP after the note: %d", pl.part[2].arp.running);
        n434_player_rhythm_stop(&pl); CHECK(idle(), "ARP%s goes on after stopping", hold ? " with HOLD" : "");
    }
    /* short note with ARP: no extra tick at the end */
    setup(); param(2, P_ARP_SW, 1); n434_roll_put(&pl.part[2].pat[0], 4, 60, 1, 100); n434_player_rhythm_toggle(&pl); to_step(4); run(2); { int st = pl.part[2].arp.step; to_step(5); CHECK(!pl.part[2].arp.running && pl.part[2].arp.step == st, "short note with ARP: extra step"); }
    n434_player_rhythm_stop(&pl);

    /* RHYTHM KEY: your keys start and stop everything, even when the pattern itself feeds the arp */
    setup(); param(2, P_ARP_SW, 1); n434_player_rhythm(&pl, NULL, 0, 5, 1); n434_roll_put(&pl.part[2].pat[0], 0, 60, 16, 100); n434_roll_put(&pl.part[0].pat[0], 0, 36, 4, 100);
    n434_player_part_key(&pl, 2, 67, 1, 0); run(3); CHECK(pl.rhy.running && sounds(0, 36), "RHYTHM KEY doesn't start the patterns"); to_step(6); n434_player_part_key(&pl, 2, 67, 0, 0); run(2); CHECK(!pl.rhy.running && idle(), "RHYTHM KEY doesn't stop");

    /* joining a running arp: the pattern begins with the rhythm, not before it */
    setup(); param(2, P_ARP_SW, 1); n434_roll_put(&pl.part[0].pat[0], 0, 36, 4, 100); n434_player_part_key(&pl, 2, 60, 1, 0); run(77); n434_player_rhythm_toggle(&pl); run(1); CHECK(pl.rstep == -1, "too early");
    { int g = 0; while (pl.rhy.beats == 0 && g++ < 9999) blk(); CHECK(pl.rstep == 0 && sounds(0, 36), "doesn't begin with the rhythm"); }
    n434_player_part_key(&pl, 2, 60, 0, 0); n434_player_rhythm_stop(&pl);

    /* MIDI clock: 24 ticks from outside per sixteenth */
    setup(); n434_roll_put(&pl.part[0].pat[0], 1, 36, 1, 100); n434_player_set_ext(&pl, 1); n434_player_rhythm_toggle(&pl); run(4000); CHECK(pl.rstep == 0, "runs without a clock");
    for (int i = 0; i < 6; i++) { n434_player_ext_ticks(&pl, 4); run(9); } CHECK(pl.rstep == 1 && sounds(0, 36), "MIDI clock: step %d", pl.rstep); n434_player_rhythm_stop(&pl);

    /* copy a bar */
    n434_roll_init(&r); n434_roll_put(&r, 0, 40, 4, 100); n434_roll_put(&r, 14, 41, 2, 90); n434_roll_put(&r, 20, 50, 1, 80);
    CHECK(!n434_roll_copy(&r, 0) && r.bars == 2 && r.n == 4 && n434_roll_find(&r, 16, 40) >= 0 && n434_roll_find(&r, 30, 41) >= 0 && n434_roll_find(&r, 20, 50) < 0, "copy: %d notes, %d bars", r.n, r.bars);
    CHECK(!n434_roll_copy(&r, 1) && r.bars == 4 && r.n == 6 && !n434_roll_copy(&r, 2) && r.n == 8 && n434_roll_copy(&r, 3) < 0, "copy on");
    n434_roll_init(&r); for (int i = 0; i < 40; i++) n434_roll_put(&r, i % 16, 40 + i / 16, 1, 100); CHECK(n434_roll_copy(&r, 0) < 0 && r.n == 40 && r.bars == 1, "the copy doesn't fit: nothing changed");

    /* playing in: count-in, on the grid, stacking, never twice in the same round */
    for (int late = -40; late <= 40; late += 20) {        /* so many ms off the beat (a sixteenth is 125 ms) */
        int off = late * SR / 16000, hits = 0, was = 0, b0 = 0;
        setup(); n434_player_select(&pl, 2); pl.part[2].pat[0].bars = 1; n434_roll_put(&pl.part[2].pat[0], 8, 76, 2, 90); pl.rtransp = 2;
        n434_player_roll_rec(&pl); CHECK(pl.rec.mode == REC_COUNT && !pl.rhy.running, "count-in");
        while (pl.rstep < 0 && b0 < 9999) { blk(); b0++; } CHECK(b0 * 16 > SR * 199 / 100 && b0 * 16 < SR * 201 / 100, "count-in takes %d blocks", b0);
        int on = 1378 + off, up = 1378 + 689 - 30 + off;    /* step 5 (1378 blocks = 500 ms), two steps long */
        for (int b = 0; b < 5512 * 2 - 20; b++) {
            if (b == on) n434_player_key(&pl, 74, 1, 77);
            if (b == up) n434_player_key(&pl, 74, 0, 0);
            int s = sounds(2, 74); if (s && !was && b < 5000) hits++; was = s; blk();
            if (b == 3 * 689 + 100) CHECK(!sounds(2, 74), "sounds on");
        }
        int i = n434_roll_find(&pl.part[2].pat[0], 4, 72); CHECK(i >= 0 && pl.part[2].pat[0].n == 2 && pl.part[2].pat[0].note[i].len == 2 && pl.part[2].pat[0].note[i].vel == 77, "%d ms: note %d of %d, length %d", late, i, pl.part[2].pat[0].n, i < 0 ? 0 : pl.part[2].pat[0].note[i].len);
        CHECK(hits == 1, "%d ms: heard %d times in the first round", late, hits);
        n434_player_roll_rec_stop(&pl, late > 0); CHECK(pl.rhy.running == (late > 0) && pl.rec.mode == REC_OFF, "stop"); if (late > 0) { to_step(5); CHECK(sounds(2, 74), "doesn't play after the recording"); n434_player_rhythm_stop(&pl); } CHECK(idle(), "recording: something hangs");
    }
    pl.rtransp = 0;
    /* just before the first beat: step 1. Held when it stops: the note stays. The rhythm runs already: record at once */
    setup(); n434_player_select(&pl, 0); n434_player_roll_rec(&pl); run(5512 - 60); n434_player_key(&pl, 40, 1, 90); run(400); CHECK(pl.part[0].pat[0].n == 0 && sounds(0, 40), "stored too early"); n434_player_key(&pl, 40, 0, 0); CHECK(n434_roll_find(&pl.part[0].pat[0], 0, 40) == 0, "just before the first beat");
    to_step(6); n434_player_key(&pl, 45, 1, 90); to_step(9); n434_player_rec_stop(&pl); CHECK(n434_roll_find(&pl.part[0].pat[0], 6, 45) >= 0 && pl.part[0].pat[0].note[1].len == 3 && !pl.rhy.running, "held when it stops"); n434_player_key(&pl, 45, 0, 0); CHECK(idle(), "hangs after the recording");
    n434_player_rhythm_toggle(&pl); to_step(2); n434_player_roll_rec(&pl); CHECK(pl.rec.mode == REC_REAL, "runs already: counts in anyway"); n434_player_key(&pl, 50, 1, 90); run(100); n434_player_key(&pl, 50, 0, 0); CHECK(n434_roll_find(&pl.part[0].pat[0], 2, 50) >= 0, "record at once"); n434_player_roll_rec_stop(&pl, 0);
    /* MIDI clock: count-in and recording on the clock from outside; START during the count-in: go on at once */
    setup(); n434_player_select(&pl, 0); n434_player_set_ext(&pl, 1); n434_player_roll_rec(&pl); run(6000); CHECK(pl.rec.mode == REC_COUNT, "counts in without a clock"); for (int i = 0; i < 97; i++) { n434_player_ext_ticks(&pl, 4); run(3); } CHECK(pl.rec.mode == REC_REAL && pl.rstep == 0, "MIDI clock: mode %d step %d", pl.rec.mode, pl.rstep);
    n434_player_roll_rec_stop(&pl, 0); for (int i = 0; i < 50; i++) { n434_player_ext_ticks(&pl, 4); run(3); } n434_player_rhythm_toggle(&pl); run(1); CHECK(pl.rstep == 0, "the clock ran on in silence: the rhythm races ahead to step %d", pl.rstep); n434_player_rhythm_stop(&pl); n434_player_roll_rec(&pl); n434_player_rhythm_toggle(&pl); run(2); CHECK(pl.rec.mode == REC_REAL, "START during the count-in"); n434_player_roll_rec_stop(&pl, 0); CHECK(idle(), "hangt");

    /* everything mixed: after stopping and letting go nothing ever hangs */
    for (int t = 0; t < 250; t++) {
        static uint8_t on[3][128];
        if (t % 10 == 0) { memset(on, 0, sizeof on); setup(); }
        for (int i = 0; i < 90; i++) {
            int k = rnd(3), n = 48 + rnd(12), w = rnd(20); N434Roll *q = &pl.part[k].pat[0];
            if (w < 5) { int at = rnd(3) ? rnd(64) : 0; n434_roll_put(q, at, n, 1 + rnd(20), 1 + rnd(127)); if (!at) n434_roll_miss(q, 0, n, N434_ROLL_TIE); } else if (w < 7) { if (q->n) n434_roll_del(q, q->note[0].start, q->note[0].note); }
            else if (w == 7) q->bars = (uint8_t)(1 << rnd(3)); else if (w == 8) q->on = (uint8_t)rnd(4) != 0; else if (w == 9 && !rnd(6)) n434_player_roll_clear(&pl, k);
            else if (w < 13) { on[k][n] = !on[k][n]; if (k == pl.sel) n434_player_key(&pl, n, on[k][n], 0); else n434_player_part_key(&pl, k, n, on[k][n], 0); } else if (w == 13) param(k, P_ARP_SW, rnd(2)); else if (w == 14) param(k, P_CHORD_SW, rnd(2));
            else if (w == 15) n434_player_part_hold(&pl, k, rnd(2)); else if (w == 16) { if (!pl.rhy.running || !rnd(4)) n434_player_rhythm_toggle(&pl); } else if (w == 17) pl.rtransp = rnd(25) - 12;
            else if (w == 18) { if (!rnd(3)) { n434_player_part_panic(&pl, k); } else n434_rhythm_restart(&pl.rhy); } else if (rnd(2)) n434_swing = 50 + rnd(26); else if (pl.rec.mode == REC_OFF) { n434_player_select(&pl, k); n434_player_roll_rec(&pl); } else n434_player_roll_rec_stop(&pl, rnd(2));
            run(rnd(100));
        }
        for (int k = 0; k < 3; k++) { n434_player_part_hold(&pl, k, 0); for (int n = 0; n < 128; n++) if (on[k][n]) { on[k][n] = 0; if (k == pl.sel) n434_player_key(&pl, n, 0, 0); else n434_player_part_key(&pl, k, n, 0, 0); } }
        n434_player_rec_stop(&pl); n434_player_rhythm_stop(&pl); run(2); CHECK(idle(), "round %d: something hangs (%d %d %d)", t, cnt(0), cnt(1), cnt(2));
    }
    /* CHANCE: as often as it says; a note without it always, and it stays with the note */
    setup();
    for (int m = 0; m < 15; m++) if (m != N434_ROLL_TIE) { n434_roll_put(&pl.part[0].pat[0], m, 40 + m, 1, 100); CHECK(!n434_roll_miss(&pl.part[0].pat[0], m, 40 + m, m), "set"); }
    CHECK(n434_roll_miss(&pl.part[0].pat[0], 0, 40, 15) && n434_roll_miss(&pl.part[0].pat[0], 1, 40, 1), "no such CHANCE or note");
    { int hit[15] = { 0 }, seen = -1, rounds = 0; n434_player_rhythm_toggle(&pl); while (rounds < 400) { blk(); if (pl.rabs == seen) continue; seen = pl.rabs; int s = seen % 16; if (s == 15) rounds++; if (s < 15) hit[s] += sounds(0, 40 + s); }
      for (int m = 0; m < 15; m++) if (m != N434_ROLL_TIE) CHECK(m ? abs(hit[m] - 4 * n434_roll_odds(m)) < 45 : hit[m] == 400, "CHANCE %d%%: %d of 400", n434_roll_odds(m), hit[m]);
      { int v = 100, n = 0; while (v) { int a = n434_odds_turn(v, 0); CHECK(a < v && n434_odds_turn(a, 1) == v && n434_roll_odds(n434_roll_odds_miss(v)) == v, "turning: %d %d", v, a); v = a; n++; } CHECK(n == 14 && !n434_odds_turn(0, 0) && n434_odds_turn(100, 1) == 100, "%d chances", n); }
      n434_player_rhythm_stop(&pl); CHECK(idle(), "stop: something hangs"); }
    { N434Roll *r = &pl.part[0].pat[0]; n434_roll_move(r, 5, 45, 50); CHECK(r->note[n434_roll_find(r, 5, 50)].miss == 5, "moved"); n434_roll_put(r, 5, 50, 2, 80); CHECK(r->note[n434_roll_find(r, 5, 50)].miss == 5, "changed");
      n434_roll_copy(r, 0); CHECK(r->note[n434_roll_find(r, 21, 50)].miss == 5, "copied"); n434_roll_del(r, 5, 50); n434_roll_put(r, 5, 50, 1, 80); CHECK(!r->note[n434_roll_find(r, 5, 50)].miss, "a new one"); }
    /* TIE: a note on the first step goes on with that key when it still sounds; struck otherwise. Also over the lines of a song */
    for (int w = 0; w < 8; w++) {
        int arp = w & 1, late = w >> 1 & 1, song = w >> 2, steps = 0, seen = -1, hit[3] = { 0 }, gap = 0;
        uint32_t was[3] = { 0 };
        static const int KEY[3] = { 60, 64, 67 };
        setup(); if (arp) param(1, P_ARP_SW, 1);
        if (late) { N434Groove g; memset(&g, 0, sizeof g); g.late[1] = 9; n434_player_groove(&pl, &g); }
        for (int p = 0; p <= song; p++) {
            N434Roll *q = &pl.part[1].pat[p];
            for (int i = 0; i < 3; i++) n434_roll_put(q, 0, KEY[i], i == 1 ? 4 : 16, 100);
            CHECK(!n434_roll_miss(q, 0, 60, N434_ROLL_TIE) && !n434_roll_miss(q, 0, 64, N434_ROLL_TIE), "tie");
            n434_roll_put(q, 4, 72, 1, 90); CHECK(n434_roll_miss(q, 4, 72, N434_ROLL_TIE), "TIE is for the first step only"); n434_roll_del(q, 4, 72);
            if (song) { pl.song[p].pat[1] = (uint8_t)(p + 1); pl.song[p].times = 1; }
        }
        if (song) CHECK(!n434_player_song_start(&pl, 0), "start"); else n434_player_rhythm_toggle(&pl);
        while (steps < 65) {
            blk();
            if (pl.rabs != seen) { seen = pl.rabs; steps++; }
            for (int i = 0; i < 3; i++) {
                uint32_t a = 0;
                for (int j = 0; j < N434FX_MAX_VOICES; j++) { N434FxVoice *v = &pl.pool.voice[j]; if (v->active && !v->released && !v->dying && v->part == 1 && v->note == KEY[i]) a = v->age + 1; }
                if (a && a != was[i]) { hit[i]++; was[i] = a; }
                if (!i && hit[0] && !a) gap++;
            }
        }
        if (!arp) CHECK(hit[0] == 1 && !gap && hit[1] >= 4 && hit[2] >= 4, "TIE (late %d, song %d): struck %d %d %d times, %d gaps", late, song, hit[0], hit[1], hit[2], gap);
        n434_player_rhythm_stop(&pl); run(2); CHECK(idle(), "TIE: something hangs");
    }
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
