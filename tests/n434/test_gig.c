/* SPDX-License-Identifier: GPL-3.0-only */
/* LIVE in the whole firmware on the host (app_live.inc): a SETUP that comes in while the music plays is the same, to the last
 * byte, as one that you load while all stands still; its locks, chance and motion come along; the SET LIST; the settings of
 * v1.6; what LIVE keeps shut; saving or editing while a number waits. */
#define main host_main
#include "../../firmware/src/n434.c"
#undef main
static int fails, checks;
static uint32_t rs = 3;
static uint32_t rnd(uint32_t n) { rs = rs * 1103515245u + 12345u; return (rs >> 8) % n; }
#ifndef NTIMES
#define NTIMES 60                                            /* how many numbers come in */
#endif
#define CHECK(c) do { checks++; if (!(c)) { if (fails++ < 30) fprintf(stderr, "FAIL line %d: %s   (title: %s)\n", __LINE__, #c, title_msg); } } while (0)
static void settle(int n) { wav_n = 0; while (n--) platform_poll(); }
static void ms(uint32_t n) { uint32_t t = fm1_ms; while (fm1_ms - t < n) { wav_n = 0; platform_poll(); loop_watch(); } }
/* everything a SETUP sets, from both sides (audio and screen) */
typedef struct { N434Patch p[N434FX_PARTS]; N434Roll pat[N434FX_PARTS][N434_NPAT]; N434SongLine song[N434_SONG_LINES]; Steps st; N434Patch sl[4]; N434DrumSet set, dset;
    int32_t v[96]; } All;
static void grab(All *a)
{
    int32_t k, i, j, n = 0;
    memset(a, 0, sizeof *a);
    st_now(&a->st);
    for (k = 0; k < N434FX_PARTS; k++) {
        a->p[k] = pl.part[k].synth.patch;
        for (i = 0; i < N434_NPAT; i++) { a->pat[k][i] = pl.part[k].pat[i]; for (j = a->pat[k][i].n; j < N434_ROLL_NOTES; j++) memset(&a->pat[k][i].note[j], 0, sizeof a->pat[k][i].note[j]); }
        a->v[n++] = pl.part[k].level; a->v[n++] = pl.part[k].mute; a->v[n++] = pl.part[k].send; a->v[n++] = pl.part[k].arp.chance != 0; a->v[n++] = pl.part[k].synth.tune != 0;
        a->v[n++] = pl.part[k].ed; a->v[n++] = (int32_t)wk_snd(k); a->v[n++] = trk_slot(k); a->v[n++] = r_pat[k]; a->v[n++] = (int32_t)r_sum[k]; a->v[n++] = trk_send[k]; a->v[n++] = k == syn ? edited : parked[k].edited;
    }
    memcpy(a->song, pl.song, sizeof a->song);
    for (k = 0; k < 4; k++) if (a->st.sl_slot[k]) a->sl[k] = sl_cache[k];
    a->set = ui_sets[rset]; a->dset = *pl.dset;
    for (k = 0; k < NTRK; k++) { a->v[n++] = trk_lev[k]; a->v[n++] = trk_mute[k]; a->v[n++] = trk_oct[k]; }
    a->v[n++] = pl.dlevel; a->v[n++] = pl.dmute; a->v[n++] = pl.fxp; a->v[n++] = pl.rstyle; a->v[n++] = pl.rgrid; a->v[n++] = pl.rhy_keys; a->v[n++] = pl.rtransp; a->v[n++] = n434_swing;
    a->v[n++] = pl.song_stop; a->v[n++] = pl.rtemp; a->v[n++] = pl.atemp; a->v[n++] = pl.rkeep; a->v[n++] = pl.akeep; a->v[n++] = (int32_t)motion;
    a->v[n++] = fx_trk; a->v[n++] = rset; a->v[n++] = rstyle; a->v[n++] = rgrid; a->v[n++] = rkeys; a->v[n++] = (int32_t)transp; a->v[n++] = swing; a->v[n++] = scale;
    a->v[n++] = su_cur; a->v[n++] = su_no; a->v[n++] = su_set; a->v[n++] = octave; a->v[n++] = wk_open(); a->v[n++] = r_edited; a->v[n++] = lk_live; a->v[n++] = (int32_t)groove_bits(&groove); a->v[n++] = (int32_t)groove_bits(&pl.groove);
}
static int same(const All *a, const All *b)
{
    int i, ok = !memcmp(a, b, sizeof *a);
    if (!ok) {
        for (i = 0; i < 96; i++) if (a->v[i] != b->v[i]) fprintf(stderr, "  v[%d] %d, not %d\n", i, a->v[i], b->v[i]);
        fprintf(stderr, "  sounds %d patterns %d song %d steps %d lock sounds %d kit %d %d\n", !!memcmp(a->p, b->p, sizeof a->p), !!memcmp(a->pat, b->pat, sizeof a->pat), !!memcmp(a->song, b->song, sizeof a->song), !!memcmp(&a->st, &b->st, sizeof a->st), !!memcmp(a->sl, b->sl, sizeof a->sl), !!memcmp(&a->set, &b->set, sizeof a->set), !!memcmp(&a->dset, &b->dset, sizeof a->dset));
    }
    return ok;
}
static void any(int n, int lines)                       /* make a SETUP, anything at all, and store it as number n */
{
    int32_t k, i, q;
    static Steps st;
    su_new(n); settle(20);
    for (k = 0; k < N434FX_PARTS; k++) {
        trk_set(k); settle(2); load_slot((int32_t)rnd(160)); n434_patch_set(&ui, P_CUTOFF, (int32_t)rnd(128)); n434_patch_set(&ui, P_TEMPO, 1000 + (int32_t)rnd(1000)); edited = 1; send_patch(); settle(2);
        for (i = 0; i < N434_NPAT; i++) { N434Roll *r = &pl.part[k].pat[i]; n434_roll_init(r); r->bars = (uint8_t)(1u << rnd(3)); for (q = rnd(3) ? 0 : (int32_t)rnd(20); q > 0; q--) n434_roll_put(r, (int)rnd(64), 40 + (int)rnd(30), 1 + (int)rnd(8), 1 + (int)rnd(127)); }
        trk_lev[k] = 60 + (int32_t)rnd(60); trk_mute[k] = rnd(4) == 0; trk_oct[k] = (int32_t)rnd(3) - 1; trk_send[k] = (int32_t)rnd(129) - 1;
    }
    trk_lev[TRK_DRUMS] = 80; trk_mute[TRK_DRUMS] = rnd(4) == 0;
    octave = trk_oct[trk];
    for (i = 0; i < lines; i++) { N434SongLine l = { { (uint8_t)rnd(17), (uint8_t)rnd(17), (uint8_t)rnd(17), (uint8_t)rnd(89) }, (uint8_t)rnd(16), (uint8_t)(1 + rnd(2)) }; pl.song[i] = l; }
    pl.song_stop = (int)rnd(3);
    fx_trk = (int32_t)rnd(3); rset = (int32_t)rnd(4); rstyle = (int32_t)rnd(88); rgrid = (int32_t)rnd(9); rkeys = (int32_t)rnd(2); swing = 50 + (int32_t)rnd(25); groove_from(&groove, rs * 5u); if (rnd(2)) groove_from(&groove, 0); transp = (int32_t)rnd(25) - 12; scale = rnd(2) ? SC_COLUNDI : 0;
    st_empty(&st);
    if (rnd(4)) {
        for (i = 0; i < 32; i++) { if (rnd(4) == 0) st.plock[rnd(NLANE)][i] = (uint8_t)rnd(128); if (rnd(4) == 0) st.rchance[i] = (uint8_t)rnd(101); if (rnd(4) == 0) st.achance[i] = (uint8_t)rnd(101); if (rnd(4) == 0) st.rratch[i] = (uint8_t)(1 + rnd(4)); if (rnd(4) == 0) st.slock[i] = (uint8_t)(1 + rnd(4)); }
        for (k = 0; k < 4; k++) { sl_slot[k] = (int32_t)rnd(160); }
    }
    memcpy((void *)plock, st.plock, sizeof plock); memcpy(rchance, st.rchance, 32); memcpy(achance, st.achance, 32); memcpy(rratch, st.rratch, 32); memcpy((void *)slock, st.slock, 32);
    motion = rnd(2);
    su_to = n; do_save_setup(); settle(20); CHECK(su_used >> n & 1u);
}
static void stop(void) { int i; ev_put(EV_RSTOP, 0, 0); settle(4); for (i = 0; i < 500 && lk_live; i++) settle(1); }   /* (an arpeggio that is held keeps its locks) */

int main(void)
{
    static All want[8], got, first;
    static Settings old;
    int32_t i, k, n;
    if (!freopen("/dev/null", "w", stdout)) return 2;
    script_n = 0; end_ms = ~0u; host_out = "build/n434/test_gig";
    n434_player_init(&pl, FS); n434_player_select(&pl, syn); n434_player_fx_part(&pl, fx_trk);
    for (k = 0; k < N434FX_PARTS; k++) { n434_preset_load(0, &isr_patch[k]); n434_player_part_patch(&pl, k, &isr_patch[k]); }
    pl.nx_take = nx_take; memset((void *)plock, 255, sizeof plock);
    pl_ready = 1; su_boot(); settings_boot(); settle(20);
    CHECK(!(su_used & ((1u << NSETUP) - 1u)));
    for (n = 0; n < 8; n++) any((int)n, n & 1 ? (int)(1 + rnd(4)) : 0);
    /* what is stored comes back, locks and chance included, also over those of another number */
    for (n = 0; n < 8; n++) {
        static Steps a, b;
        CHECK(su_apply(n, 1, 7u)); settle(30); trk_go(PART_LEAD); settle(4); grab(&want[n]);
        CHECK(!wk_open()); st_now(&a); su_get(n); st_get(&b); CHECK(!memcmp(&a, &b, sizeof a));
    }
    n = 0; for (i = 0; i < 8; i++) { static Steps e; st_empty(&e); n += memcmp(&want[i].st, &e, sizeof e) != 0; } CHECK(n >= 3);
    /* the same number, but it comes in while another one plays */
    for (i = 0; i < NTIMES; i++) {
        int32_t from = (int32_t)rnd(8), to = (int32_t)rnd(8); uint32_t t;
        if (from == to) continue;
        stop(); su_apply(from, 1, 7u); settle(30); trk_go(PART_LEAD);
        if (pl.song[0].times && rnd(2)) ev_put(EV_SONG, 1, 0); else ev_put(EV_RTOG, 0, 0);
        ms(50 + rnd(3000));
        if (!pl.rhy.running) continue;
        grab(&first); first.v[95] = 0;
        CHECK(nx_queue(to)); settle(2);
        ms(30); if (nx_state == NX_READY) { grab(&got); CHECK(got.v[3 * 12 + 12 + 3] == first.v[3 * 12 + 12 + 3] && !memcmp(got.pat, first.pat, sizeof got.pat)); }   /* (until then nothing changes) */
        if (rnd(2)) CHECK(nx_state == NX_IDLE || nx_again(to));   /* (it can be in already) */
        for (t = fm1_ms; nx_state != NX_IDLE && fm1_ms - t < 60000u;) ms(10);
        CHECK(nx_state == NX_IDLE && pl.rhy.running && su_cur == to); settle(10);
        CHECK(!pl.song[0].times == !pl.song_on);
        stop(); grab(&got); if (pl.song[0].times) { got.v[51] = want[to].v[51]; got.v[64] = want[to].v[64]; }   /* (a song sets the rhythm) */
        su_get(to); if (!sr.st) got.v[61] = want[to].v[61];    /* (without locks: PLAY stays as it was) */
        CHECK(same(&got, &want[to]));
        CHECK(!nx_lock);
    }
    /* save, edit or record while a number waits: your work wins */
    stop(); su_apply(1, 1, 7u); settle(30); ev_put(EV_RTOG, 0, 0); ms(100);
    CHECK(nx_queue(2)); turn(P_CUTOFF, 1); turn(P_CUTOFF, 1); edited = 1; ms(400); CHECK(nx_state == NX_IDLE && su_cur == 1 && wk_open());
    CHECK(nx_queue(2)); su_to = 9; do_save_setup(); CHECK(nx_state == NX_IDLE && su_cur == 9 && !wk_open()); settle(20);
    ev_put(EV_RSTOP, 0, 0); ev_put(EV_RTOG, 0, 0); ms(100); CHECK(nx_queue(2)); nx_off(); CHECK(nx_state == NX_IDLE); ms(100); CHECK(su_cur == 9 && pl.nx == NX_NONE);
    /* SAVE or LOAD in the very moment that it comes in: nothing is written over, and it doesn't come in twice */
    for (n = 0; n < 2; n++) {
        static uint8_t was[SS_SIZE];
        uint32_t t;
        stop(); su_apply(1, 1, 7u); settle(30); ev_put(EV_RTOG, 0, 0); ms(100); CHECK(nx_queue(2));
        memcpy(was, host_at(SS_AT(9), SS_SIZE), SS_SIZE);
        for (t = fm1_ms; nx_state != NX_TAKEN && fm1_ms - t < 60000u;) platform_poll();
        CHECK(nx_state == NX_TAKEN); su_to = 9;
        if (n) CHECK(nx_again(2)); else do_save_setup();
        CHECK(nx_state == NX_IDLE && su_cur == 2 && !saving && !wk_open() && !memcmp(was, host_at(SS_AT(9), SS_SIZE), SS_SIZE));
        settle(20); CHECK(nx_state == NX_IDLE && !nx_lock);
    }
    /* SET LIST, and a whole gig with END = NEXT: every number of the list, in that order */
    stop(); for (n = 0; n < 4; n++) { su_apply(n, 1, 7u); settle(30); memset(pl.song, 0, sizeof pl.song); for (i = 0; i < 1 + n % 2; i++) { N434SongLine l = { { 1, 0, 0, (uint8_t)(1 + n) }, 0, 1 }; pl.song[i] = l; } n434_roll_init(&pl.part[0].pat[0]); pl.song_stop = n == 1 ? 1 : 2; su_to = 10 + n; do_save_setup(); settle(20); }
    { static const uint8_t L[5] = { 13, 11, 14, 12, 11 }; memcpy(set_list, L, 5); }
    CHECK(sl_count() == 5);
    settings_store(); memset(set_list, 0, 32); settings_boot(); settle(20); CHECK(set_list[0] == 13 && set_list[4] == 11 && !set_list[5]);
    su_apply(12, 1, 7u); settle(30); live_on(); CHECK(live && lv_m == lv_l + 9 && lv_l == 5 && lv_pos == 0 && lv_next == 1);
    live_play(); for (i = 0; i < 1000 && (i < 5 || pl.rhy.running); i++) ms(100);
    CHECK(lv_pos == 3 && su_cur == 11 && !pl.rhy.running && lv_adv && lv_next == 4);   /* 13, 11, 14, 12: that one stops at its end */
    live_play(); ms(300); CHECK(lv_pos == 4 && su_cur == 10 && pl.song_on && lv_next < 0);
    ms(9000); CHECK(pl.song_on && su_cur == 10);        /* (the last one goes on) */
    live_pick(1); CHECK(lv_next == lv_l); live_ready(1); ms(9000); CHECK(su_cur == lv_ent[lv_l] - 1 && lv_pos == 4);
    for (k = 0; k < 200 && nx_state != NX_IDLE; k++) ms(100);
    nx_drop(); lv_next = -1; pl.song_stop = 0;           /* (and this one stays) */
    /* LIVE: other sounds and another kit, the notes stay as they are; K1 and K2 as well; back to the sound of the SETUP */
    { static N434DrumSet k1[2]; static N434Roll was[N434FX_PARTS][N434_NPAT]; int32_t s0 = slot, c = ui.v[P_CUTOFF], style = ui.v[P_ARP_STYLE], tempo = ui.v[P_TEMPO];
      memcpy(k1, ui_sets, sizeof k1); memcpy(was, pl.part[0].pat, sizeof was);
      if (trk == TRK_DRUMS) trk_go(PART_LEAD);
      live_slot(slot + 5); settle(3); CHECK(slot != s0 && ui.v[P_ARP_STYLE] == style && ui.v[P_TEMPO] == tempo && pl.rhy.running);
      live_slot(slot - 5); settle(3); CHECK(slot == s0 && ui.v[P_CUTOFF] == c);
      trk_go(TRK_DRUMS); for (i = 0; i < 9; i++) live_kit(1); for (i = 0; i < 9; i++) live_kit(-1); CHECK(rset == 0); settle(3); CHECK(pl.dset == &isr_sets[0]);
      turn(SP_RLEVEL, -9); turn(SP_TLEVEL, -9); ms(50); CHECK(rset == SET_SU && !memcmp(k1, ui_sets, sizeof k1) && !memcmp(k1, isr_sets, sizeof k1) && pl.dset == &isr_sets[SET_SU]);
      n = rstyle; turn(SP_RSTYLE, 3); CHECK(rstyle == n); CHECK(!memcmp(was, pl.part[0].pat, sizeof was));
      CHECK((live_buttons(1u << BTN_SEQ | 1u << BTN_SAVE | 1u << BTN_REC | 1u << BTN_FX, 0) & ~(1u << BTN_FX)) == 0u); }
    live_stop(); CHECK(!live && pl.rhy.running && pl.loop == LP_OFF); stop();
    /* a sound lock with a SOLO sound on a track that isn't: that step sounds, from its first note on */
    { int st, c = 0, bad = 0, b; uint32_t bar; N434Patch poly, solo;
      n434_preset_load(20, &poly); for (b = 0; b < 160; b++) { n434_preset_load(b, &solo); if (is_mono(&solo) && solo.v[P_AENV_S] > 60) break; }
      poly.v[P_ARP_SW] = poly.v[P_CHORD_SW] = 0; poly.v[P_SOLO] = 1; poly.v[P_UNISON] = 0; CHECK(!is_mono(&poly) && is_mono(&solo));
      trk_go(PART_LEAD); fx_trk = PART_LEAD; ev_put(EV_FXTRK, PART_LEAD, 0); ui = poly; hold = 0; send_patch(); settle(3);
      memset((void *)plock, 255, sizeof plock); memset((void *)slock, 0, 32); memset(rchance, 100, 32); pl.song[0].times = 0; n434_player_rhythm_orig(&pl); rstyle = 0; rgrid = 5; send_rhy(); swing = 50; ev_put(EV_SWING, 50, 0); groove_from(&groove, 0); groove_send();
      for (k = 0; k < N434FX_PARTS; k++) { n434_roll_init(&pl.part[k].pat[pl.part[k].ed]); pl.part[k].mute = 0; }
      for (st = 0; st < 16; st += 4) n434_roll_put(&pl.part[PART_LEAD].pat[pl.part[PART_LEAD].ed], st, 60, 2, 100);
      sl_cache[0] = solo; sl_slot[0] = b; slock[4] = slock[12] = 1; motion = 1; settle(5);
      ev_put(EV_RTOG, 0, 0); settle(5); CHECK(pl.rhy.running); bar = fm1_ms;
      while (fm1_ms - bar < 8000u) {
          int at; settle(1); at = pl.rhy.bar;
          if ((at / 24 & 3) == 0 && at % 24 >= 8 && at % 24 <= 16 && pl.rhy.bars >= 0) { int i2, v = 0; for (i2 = 0; i2 < N434FX_MAX_VOICES; i2++) v += pl.part[PART_LEAD].synth.voice[i2].active && !pl.part[PART_LEAD].synth.voice[i2].released; c++; if (!v) bad++; }
      }
      CHECK(c > 20 && !bad); fprintf(stderr, "sound lock: %d moments, %d silent\n", c, bad); stop(); }
    /* the settings of v1.6 */
    settings_store(); settings_load(&old, sizeof old); old.ver = 4; old.swing = 61; settings_save(&old, 1024u); memset(set_list, 0, 32); settings_boot(); settle(20);
    CHECK(swing == 61 && !set_list[0]);
    fprintf(stderr, "%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
