/* test_song.c — SONG: lines of patterns, looped or once (1x), TIMES, starting, stopping, and switching patterns live. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../firmware/src/n434/n434_player.h"
#include "../../firmware/src/n434/n434_presets.h"
#define SR 44100
static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; if (fails < 40) { printf("FAIL l%d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } } while (0)
static N434Player pl;
static uint32_t x = 7; static int rnd(int n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (int)(x % (uint32_t)n); }
static void blk(void) { int32_t l[16], r[16]; n434_player_render(&pl, l, r, 16); }
static int sounds(int k, int note) { for (int i = 0; i < N434FX_MAX_VOICES; i++) { N434FxVoice *v = &pl.pool.voice[i]; if (v->active && !v->released && !v->dying && v->part == k && v->note == note) return 1; } return 0; }
static int cnt(int k) { int c = 0; for (int i = 0; i < N434FX_MAX_VOICES; i++) { N434FxVoice *v = &pl.pool.voice[i]; c += v->active && v->part == k && !v->dying && !v->released; } return c; }
static int idle(void) { for (int k = 0; k < 3; k++) { N434Part *q = &pl.part[k]; if (cnt(k) || q->arp.running || q->arp.nphys || q->arp.nkeys) return 0; for (int i = 0; i < 4; i++) if (q->ukey[i] | q->rkey[i]) return 0; for (int i = 0; i < 128; i++) if (q->nexp[i]) return 0; } return 1; }
static void param(int k, int id, int v) { N434Patch p = pl.part[k].synth.patch; p.v[id] = (uint16_t)v; n434_player_part_patch(&pl, k, &p); }
/* bass: A 1 bar (36), B 1 bar (40), C 2 bars (43, 45); chords: A 4 bars (a note per bar 60..63), B 1 bar (70); lead: A 2 bars (80, 82), B 4 bars (90) */
#define PUT(k, p, s, n) n434_roll_put(&pl.part[k].pat[p], s, n, 8, 100)
static void setup(void)
{
    static const char *const S[3] = { "RUBBER BASS", "GARAGE CHORD", "GLIDE SQUARE" };
    n434_player_init(&pl, SR); n434_swing = 50;
    for (int k = 0; k < 3; k++) { N434Patch p; n434_preset_load(n434_preset_find(S[k]), &p); p.v[P_TEMPO] = 2400; p.v[P_ARP_SW] = p.v[P_CHORD_SW] = p.v[P_UNISON] = p.v[P_OSC_MODE] = 0; p.v[P_SOLO] = 1; n434_player_part_patch(&pl, k, &p); }
    PUT(0, 0, 0, 36); PUT(0, 1, 0, 40); pl.part[0].pat[2].bars = 2; PUT(0, 2, 0, 43); PUT(0, 2, 16, 45);
    pl.part[1].pat[0].bars = 4; for (int i = 0; i < 4; i++) PUT(1, 0, i * 16, 60 + i);
    PUT(1, 1, 0, 70);
    pl.part[2].pat[0].bars = 2; PUT(2, 0, 0, 80); PUT(2, 0, 16, 82); pl.part[2].pat[1].bars = 4; PUT(2, 1, 0, 90);
}
static void line(int i, int d, int a, int b, int c, int once, int times) { N434SongLine l = { { (uint8_t)a, (uint8_t)b, (uint8_t)c, (uint8_t)d }, (uint8_t)once, (uint8_t)times }; pl.song[i] = l; }
static void to_bar(int b) { int g = 0; while ((pl.rhy.bars < b || pl.rhy.bar < 20 || pl.rabs < b * 16) && g++ < 60000) blk(); CHECK(pl.rhy.bars == b, "bar %d never comes (%d)", b, pl.rhy.bars); }
/* what sounds just after the start of this bar: 0 = that track is silent */
static void bar(int b, int ln, int n0, int n1, int n2)
{
    int n[3] = { n0, n1, n2 };
    to_bar(b);
    CHECK(pl.song_pos == ln, "bar %d: line %d, not %d", b, pl.song_pos, ln);
    for (int k = 0; k < 3; k++) CHECK(n[k] ? sounds(k, n[k]) && cnt(k) == 1 : !cnt(k), "bar %d track %d: %d voices, no %d", b, k, cnt(k), n[k]);
}

int main(void)
{
    /* loops fill the line, the longest pattern sets its length, 1x plays once, TIMES repeats */
    setup();
    CHECK(n434_player_song_start(&pl, 0) < 0 && !pl.rhy.running, "an empty song starts");
    line(0, 0, 1, 1, 0, 0, 1); line(1, 1, 2, 0, 1, 4, 2); line(2, 0, 3, 2, 0, 0, 1); line(3, 0, 0, 0, 0, 0, 1);
    CHECK(!n434_player_song_start(&pl, 0), "start");
    bar(0, 0, 36, 60, 0); CHECK(pl.song_hush && pl.song_len == 4, "no drums: %d bars", pl.song_len);
    bar(1, 0, 36, 61, 0); bar(2, 0, 36, 62, 0); bar(3, 0, 36, 63, 0);
    bar(4, 1, 40, 0, 80); CHECK(!pl.song_hush && pl.rstyle == 0 && pl.song_len == 2, "drums");
    { int s = pl.rhy.shadow; CHECK(s >= 1 && s <= 2, "the rhythm starts at step %d", s); }
    bar(5, 1, 40, 0, 82); bar(6, 1, 40, 0, 0); bar(7, 1, 40, 0, 0);
    bar(8, 2, 43, 70, 0); CHECK(pl.song_hush, "drums go on"); bar(9, 2, 45, 70, 0);
    bar(10, 3, 0, 0, 0); CHECK(pl.song_len == 1, "an empty line lasts one bar");
    bar(11, 0, 36, 60, 0);                              /* (and from the top) */
    n434_player_rhythm_toggle(&pl); CHECK(!pl.song_on && !pl.rhy.running && idle() && !pl.song_hush, "stop");
    n434_player_rhythm_toggle(&pl); bar(0, 0, 36, 60, 80); CHECK(!pl.song_on, "after a song: just the patterns"); n434_player_rhythm_stop(&pl);

    /* from a chosen line; a rhythm once; after an odd line the next rhythm still starts on its first step */
    setup(); line(0, 0, 1, 0, 0, 0, 1); line(1, 5, 1, 1, 0, 8, 1); line(2, 0, 2, 0, 0, 0, 1); line(3, 5, 2, 0, 0, 0, 1);
    n434_player_song_start(&pl, 1); bar(0, 1, 36, 60, 0); CHECK(!pl.song_hush && pl.rstyle == 4, "rhythm of the line");
    to_bar(1); CHECK(!pl.song_hush, "drums 1x: too short"); to_bar(2); CHECK(pl.song_hush, "drums 1x: go on"); to_bar(3); CHECK(pl.song_hush, "drums 1x");
    bar(4, 2, 40, 0, 0); bar(5, 3, 40, 0, 0); CHECK(!pl.song_hush && pl.rhy.shadow <= 2 && pl.rhy.shadow >= 1, "rhythm step %d", pl.rhy.shadow);
    /* a line past the end starts at the top; emptied while playing: the song ends, the music goes on */
    n434_player_rhythm_stop(&pl); n434_player_song_start(&pl, 9); bar(0, 0, 36, 0, 0);
    memset(pl.song, 0, sizeof pl.song); to_bar(1); CHECK(!pl.song_on && pl.rhy.running && sounds(0, 36) && sounds(2, 80), "emptied"); n434_player_rhythm_stop(&pl); CHECK(idle(), "hangs");

    /* patterns run already: the song comes in on the next bar, and a long note is cut there */
    setup(); line(0, 0, 2, 0, 0, 0, 1); n434_roll_put(&pl.part[1].pat[0], 0, 60, 64, 100); n434_player_rhythm_toggle(&pl); to_bar(1); CHECK(sounds(1, 61), "chords");
    n434_player_song_start(&pl, 0); CHECK(pl.song_on && sounds(0, 36), "waits"); for (int i = 0; i < 50; i++) blk();
    CHECK(pl.rhy.bars == 1 && sounds(1, 60), "too early"); bar(2, 0, 40, 0, 0);
    n434_player_song_off(&pl); to_bar(3); CHECK(sounds(0, 36) && sounds(1, 60) && sounds(2, 80), "back to the patterns");

    /* no song: another pattern takes over at the bar, from its own first step */
    n434_player_pattern(&pl, 0, 2); CHECK(sounds(0, 36), "at once"); to_bar(4); CHECK(sounds(0, 43) && cnt(0) == 1 && sounds(2, 82), "live switch");
    to_bar(5); CHECK(sounds(0, 45) && sounds(2, 80), "live switch, bar 2"); n434_player_rhythm_stop(&pl);
    /* PLAY off: silent alone, but a song plays it */
    setup(); pl.part[0].pat[0].on = 0; n434_player_rhythm_toggle(&pl); bar(0, 0, 0, 60, 80); n434_player_rhythm_stop(&pl);
    line(0, 0, 1, 0, 0, 0, 1); n434_player_song_start(&pl, 0); bar(0, 0, 36, 0, 0); n434_player_rhythm_stop(&pl);

    /* recording goes to the pattern on screen, and leaves the song */
    setup(); line(0, 0, 1, 0, 0, 0, 1); n434_player_select(&pl, 0); n434_player_pattern(&pl, 0, 3); n434_player_song_start(&pl, 0); to_bar(2); n434_player_roll_rec(&pl);
    CHECK(!pl.song_on && pl.part[0].play == 3, "recording in a song");
    {
        int s0 = pl.rstep % 16;
        n434_player_key(&pl, 50, 1, 90); for (int i = 0; i < 100; i++) blk(); n434_player_key(&pl, 50, 0, 0); for (int i = 0; i < 400; i++) blk();
        CHECK(pl.part[0].pat[3].n == 1 && abs(pl.part[0].pat[3].note[0].start - s0) <= 1 && pl.part[0].pat[0].n == 1, "recorded in the wrong place");
    }
    n434_player_roll_rec_stop(&pl, 0); CHECK(idle(), "hangs");

    /* HOLD with ARP: a silent track really falls silent */
    setup(); param(2, P_ARP_SW, 1); n434_player_part_hold(&pl, 2, 1); line(0, 0, 0, 0, 1, 0, 1); line(1, 0, 1, 0, 0, 0, 1); line(2, 0, 0, 2, 1, 4, 2); n434_player_song_start(&pl, 0);
    to_bar(1); CHECK(pl.part[2].arp.running, "arp"); to_bar(2); CHECK(!pl.part[2].arp.running && !cnt(2) && sounds(0, 36), "HOLD goes on in a silent line");
    to_bar(3); CHECK(pl.part[2].arp.running, "arp back"); to_bar(5); CHECK(!pl.part[2].arp.running && !cnt(2), "HOLD goes on after 1x");
    n434_player_part_hold(&pl, 2, 0); n434_player_rhythm_stop(&pl); CHECK(idle(), "hangs");

    /* MIDI clock: the song counts the bars of the master */
    setup(); line(0, 0, 1, 0, 0, 0, 1); line(1, 0, 2, 0, 0, 0, 1); n434_player_set_ext(&pl, 1); n434_player_song_start(&pl, 0);
    for (int i = 0; i < 100; i++) { n434_player_ext_ticks(&pl, 4); blk(); }
    CHECK(pl.song_pos == 1 && sounds(0, 40), "MIDI clock: line %d", pl.song_pos); n434_player_rhythm_stop(&pl);

    /* the end: STOP. Everything falls silent on the bar line, without one more hit or note, and starts again when asked */
    setup(); line(0, 0, 1, 1, 0, 0, 1); line(1, 1, 2, 0, 0, 0, 1); pl.song_stop = 1; n434_player_song_start(&pl, 0);
    bar(3, 0, 36, 63, 0); bar(5, 1, 40, 0, 0);
    { int g = 0; while (pl.rhy.running && g++ < 60000) blk(); CHECK(g < 60000 && !pl.song_on && pl.rhy_mode == RHY_STOPPED && !pl.song_over && !pl.song_hush && idle(), "the end: STOP"); }
    for (int i = 0; i < 2000; i++) blk();
    CHECK(!pl.rhy.running && idle(), "goes on after the end");
    n434_player_song_start(&pl, 1); bar(0, 1, 40, 0, 0); n434_player_rhythm_stop(&pl);
    for (int i = 0; i < N434_SONG_LINES; i++) line(i, 0, 2, 0, 0, 0, 1);   /* (32 lines: the end is past the table) */
    n434_player_song_start(&pl, 31); bar(0, 31, 40, 0, 0); { int g = 0; while (pl.rhy.running && g++ < 60000) blk(); CHECK(g < 60000 && idle(), "the end of a full song"); }
    CHECK(n434_player_song_copy(&pl, 3) < 0, "a full song takes another line"); pl.song_stop = 0;
    n434_player_song_start(&pl, 31); bar(1, 0, 40, 0, 0); n434_player_rhythm_stop(&pl);

    /* the page sends the whole song: a line that moves takes the music along, every line to every place. Two lines that are the same (same = 1): one of the two */
    for (int same = 0; same < 2; same++) for (int from = 0; from < 4; from++) for (int to = 0; to < 4; to++) for (int at = 0; at < 4; at++) {
        N434SongLine s[4], m; int o[4], now = -1, id;
        setup(); line(0, 0, 1, 0, 0, 0, 2); line(1, 0, 2, 0, 0, 0, 1); line(2, 0, 2, 0, 0, !same, 1); line(3, 0, 1, 0, 0, 0, 1);
        n434_player_song_start(&pl, at); to_bar(0);
        memcpy(s, pl.song, sizeof s); for (int i = 0; i < 4; i++) o[i] = i;
        m = s[from]; id = o[from];
        for (int i = from; i < to; i++) { s[i] = s[i + 1]; o[i] = o[i + 1]; }
        for (int i = from; i > to; i--) { s[i] = s[i - 1]; o[i] = o[i - 1]; }
        s[to] = m; o[to] = id; for (int i = 0; i < 4; i++) if (o[i] == at) now = i;
        n434_player_song_load(&pl, s, 4, 0);
        CHECK(!memcmp(&pl.song[pl.song_pos], &pl.line, sizeof m) && !pl.song_gone, "line %d to %d while %d plays: at %d", from, to, at, pl.song_pos);
        if (!same) CHECK(pl.song_pos == now, "line %d to %d while %d plays: at %d, not %d", from, to, at, pl.song_pos, now);
        to_bar(at ? 1 : 2); if (!same) CHECK(pl.song_pos == (now + 1) % 4, "and then the line after it: %d", pl.song_pos);
        n434_player_rhythm_stop(&pl);
    }
    /* another change of the line that plays: it stays where it is */
    setup(); line(0, 0, 1, 0, 0, 0, 2); line(1, 0, 2, 0, 0, 0, 1); n434_player_song_start(&pl, 0); to_bar(0);
    { N434SongLine s[2]; memcpy(s, pl.song, sizeof s); s[0].times = 5; n434_player_song_load(&pl, s, 2, 0); CHECK(pl.song_pos == 0 && !pl.song_gone, "changed in place"); }
    n434_player_rhythm_stop(&pl);

    /* copying and deleting lines while they play: it goes on where it was */
    setup(); line(0, 0, 1, 0, 0, 0, 1); line(1, 0, 2, 0, 0, 0, 3); line(2, 0, 0, 2, 0, 0, 1); n434_player_song_start(&pl, 1); bar(0, 1, 40, 0, 0);
    CHECK(!n434_player_song_copy(&pl, 0) && pl.song_pos == 2 && pl.song[1].pat[0] == 1 && pl.song[2].times == 3 && pl.song[3].pat[1] == 2 && !pl.song[4].times, "copy above");
    bar(1, 2, 40, 0, 0); n434_player_song_del(&pl, 1); n434_player_song_del(&pl, 0); CHECK(pl.song_pos == 0 && pl.song[0].times == 3 && pl.song[1].pat[1] == 2 && !pl.song[2].times, "delete above");
    n434_player_song_del(&pl, 0); CHECK(pl.song_gone && sounds(0, 40), "the line that plays"); bar(2, 0, 0, 70, 0); CHECK(!pl.song_gone, "gone");
    CHECK(n434_player_song_copy(&pl, 1) < 0, "copied END"); n434_player_song_del(&pl, 5); n434_player_song_del(&pl, 0); to_bar(3); CHECK(!pl.song_on && pl.rhy.running && sounds(0, 36), "all lines deleted");
    n434_player_rhythm_stop(&pl); CHECK(idle(), "hangs");

    /* a whole pattern over another one, also the one that plays */
    setup(); n434_player_rhythm_toggle(&pl); to_bar(1); n434_player_roll_dup(&pl, 0, 1, 0); for (int i = 0; i < 400; i++) blk();
    CHECK(!memcmp(&pl.part[0].pat[0], &pl.part[0].pat[1], sizeof(N434Roll)), "copy of a pattern"); to_bar(2); CHECK(sounds(0, 40) && cnt(0) == 1, "it plays"); n434_player_rhythm_stop(&pl); CHECK(idle(), "hangs");

    /* the last one, P: on a line, copied to, chosen, and nothing behind it */
    setup(); PUT(0, 15, 0, 50); line(0, 0, 16, 0, 0, 0, 1); n434_player_song_start(&pl, 0); to_bar(1); CHECK(sounds(0, 50) && cnt(0) == 1, "pattern P in the song");
    n434_player_roll_dup(&pl, 0, 15, 14); CHECK(!memcmp(&pl.part[0].pat[15], &pl.part[0].pat[14], sizeof(N434Roll)), "copy P to O");
    n434_player_roll_dup(&pl, 0, 0, 16); n434_player_pattern(&pl, 0, 16); CHECK(pl.part[0].ed == 0 && !pl.part[1].pat[0].on == 0, "there is no 17th");
    n434_player_song_off(&pl); n434_player_pattern(&pl, 0, 15); to_bar(3); CHECK(sounds(0, 50) && pl.part[0].play == 15, "P chosen on ROLL"); n434_player_rhythm_stop(&pl);
    /* everything at random: nothing is left hanging */
    for (int t = 0; t < 120; t++) {
        static uint8_t on[3][128];
        if (t % 10 == 0) { memset(on, 0, sizeof on); setup(); }
        for (int i = 0; i < 90; i++) {
            int k = rnd(3), n = 48 + rnd(12), w = rnd(21); N434Roll *q = &pl.part[k].pat[rnd(N434_NPAT)];
            if (w == 18) n434_player_song_copy(&pl, rnd(6)); else if (w == 19) { if (rnd(2)) n434_player_song_del(&pl, rnd(6)); else pl.song_stop = rnd(2); } else if (w == 20) n434_player_roll_dup(&pl, k, rnd(4), rnd(4));
            else if (w < 3) n434_roll_put(q, rnd(64), n, 1 + rnd(20), 1 + rnd(127)); else if (w == 3) { if (q->n) n434_roll_del(q, q->note[0].start, q->note[0].note); }
            else if (w == 4) q->bars = (uint8_t)(1 << rnd(3)); else if (w == 5) line(rnd(4), rnd(89), rnd(N434_NPAT + 1), rnd(N434_NPAT + 1), rnd(N434_NPAT + 1), rnd(16), rnd(4)); else if (w < 8) n434_player_song_start(&pl, rnd(5)); else if (w == 8) n434_player_pattern(&pl, k, rnd(4));
            else if (w < 11) { on[k][n] = !on[k][n]; if (k == pl.sel) n434_player_key(&pl, n, on[k][n], 0); else n434_player_part_key(&pl, k, n, on[k][n], 0); } else if (w == 11) param(k, P_ARP_SW, rnd(2)); else if (w == 12) n434_player_part_hold(&pl, k, rnd(2));
            else if (w == 13) { if (!rnd(3)) n434_player_rhythm_toggle(&pl); } else if (w == 14) pl.rtransp = rnd(25) - 12; else if (w == 15) { if (rnd(2)) n434_player_song_off(&pl); else n434_rhythm_restart(&pl.rhy); }
            else if (w == 16) n434_player_rhythm(&pl, NULL, rnd(88), rnd(9), rnd(2)); else if (pl.rec.mode == REC_OFF) { n434_player_select(&pl, k); n434_player_roll_rec(&pl); } else n434_player_roll_rec_stop(&pl, rnd(2));
            for (int j = rnd(100); j > 0; j--) blk();
        }
        for (int k = 0; k < 3; k++) { n434_player_part_hold(&pl, k, 0); for (int n = 0; n < 128; n++) if (on[k][n]) { on[k][n] = 0; if (k == pl.sel) n434_player_key(&pl, n, 0, 0); else n434_player_part_key(&pl, k, n, 0, 0); } }
        n434_player_rec_stop(&pl); n434_player_rhythm_stop(&pl); blk(); blk(); CHECK(idle(), "round %d: something hangs (%d %d %d)", t, cnt(0), cnt(1), cnt(2));
    }
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
