/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - LIVE: playing SETUPs one after the other without a gap, and the SET LIST with their order.
 * Part of n434.c (included there in its place; doesn't compile on its own).
 *
 * The next number is read from flash into nxd and a second set of patterns while the music plays. At the start of a bar the
 * audio side takes it (nx_take: the player says when, n434_player.c); after that the main loop follows with what is on
 * screen (nx_sync). nx_state says whose turn it is. Outside LIVE a SETUP that you load while the rhythm runs goes this way too. */
static struct {
    Setup s;
    N434SongLine song[N434_SONG_LINES];
    N434ArpStyle ed_st;
    Steps st;
    N434Patch sl[4];
    int32_t kit;
    uint8_t stop, ed, ed_no, play, has;
    N434Groove groove;
} nxd N434_LOW;
static N434Roll nx_roll[N434FX_PARTS][N434_NPAT] N434_LOW;
static N434Roll *nx_pat = &nx_roll[0][0];               /* the set of patterns that isn't playing */
static int32_t nx_want;                                 /* when nx_n (app_setup.inc) comes in (NX_...) */
static uint32_t nx_open;                                /* outside LIVE: there was work that isn't stored already when you said yes */
static void live_taken(int32_t n);

/* ---- audio side: all of the next number at once, at the start of a bar or while nothing runs. No waiting, no flash. */
static int nx_take(N434Player *p)
{
    const Setup *const s = &nxd.s;
    N434Roll *was = p->part[0].pat;
    int k, sel = p->sel;
    if (nx_state != NX_READY) return 0;
    if (p->rhy.running) p->rhy_mode = RHY_MANUAL;       /* (keys that go up don't stop it) */
    for (k = 0; k < N434FX_PARTS; k++) {
        n434_player_part_hold(p, k, 0);
        n434_player_part_panic(p, k);
        p->part[k].pat = nx_pat + k * N434_NPAT;
        memcpy(isr_patch[k].v, s->v[k], sizeof isr_patch[k].v);
    }
    nx_pat = was;
    memcpy(p->song, nxd.song, sizeof p->song); p->song_stop = nxd.stop;
    memcpy((void *)plock, nxd.st.plock, sizeof plock); memcpy(rchance, nxd.st.rchance, 32); memcpy(achance, nxd.st.achance, 32);
    memcpy(rratch, nxd.st.rratch, 32); memcpy((void *)slock, nxd.st.slock, 32); memcpy(sl_cache, nxd.sl, sizeof sl_cache);
    if (nxd.has) motion = nxd.play; else if (motion == 2u) motion = 1;
    lk_live = 0; lk_last = -1;
    for (k = 0; k < N434FX_PARTS; k++) { p->part[k].level = s->level[k]; p->part[k].mute = s->mute >> k & 1; p->part[k].arp.chance = NULL; }
    p->dlevel = s->level[TRK_DRUMS]; p->dmute = s->mute >> TRK_DRUMS & 1;
    p->part[s->fx].arp.chance = achance;
    n434_player_fx_part(p, s->fx);
    transp = s->transp; p->rtransp = (int)transp;
    n434_swing = s->swing; n434_player_groove(p, &nxd.groove);
    p->rtemp = p->rkeep = p->atemp = p->akeep = 0;
    if (nxd.kit == SET_SU) isr_sets[SET_SU] = s->set;
    if (nxd.kit >= 0) p->dset = &isr_sets[nxd.kit];
    p->rstyle = s->rstyle; p->rgrid = s->rgrid; p->rhy_keys = s->rkeys;
    for (k = 0; k < N434FX_PARTS; k++) {
        p->part[k].synth.tune = s->scale == SC_COLUNDI ? N434_COLUNDI_P8 : NULL;
        if (k != sel) n434_player_part_patch(p, k, &isr_patch[k]);
    }
    n434_player_part_patch(p, sel, &isr_patch[sel]);    /* (last: the tempo of all) */
    for (k = 0; k < N434FX_PARTS; k++) n434_player_send(p, k, s->send[k]);
    if (nxd.ed) n434_player_temp_load(p, &nxd.ed_st, nxd.ed - 2, nxd.ed_no);
    nx_state = NX_TAKEN; nx_lock = 1;
    return 1;
}

/* ---- main loop: fill it, say when, take it back */
static void nx_when(int32_t when) { nx_want = when; ev_put(EV_NEXT, (uint32_t)when, 0); }
static void nx_sync(void);
static int nx_drop(void)                                /* nothing waits any more; 1 = it just came in, then that is how it is */
{
    uint32_t t = fm1_ms;
    if (nx_state == NX_IDLE) return 0;
    nx_when(NX_NONE);
    while (nx_state == NX_READY && evq_r != evq_w && fm1_ms - t < 100u) platform_poll();
    if (nx_state == NX_TAKEN) { nx_sync(); return 1; }
    nx_state = NX_IDLE; nx_n = -1;
    return 0;
}
static int nx_fill(int32_t n, int32_t when)             /* SETUP n waits from now on; 0 = it can't be read */
{
    int32_t k, p, st, tempo;
    nx_drop();
    if (!su_get(n)) return 0;
    nxd.s = srec->s; su_clean(&nxd.s);
    tempo = nxd.s.v[PART_LEAD][P_TEMPO];
    for (k = 0; k < N434FX_PARTS; k++) nxd.s.v[k][P_TEMPO] = (uint16_t)tempo;
    nxd.kit = su_kit(&nxd.s);
    st_get(&nxd.st); nxd.has = sr.st != 0; nxd.play = sr.play; groove_from(&nxd.groove, sr.groove);
    song_get(1, nxd.song); nxd.stop = sr.stop <= 2u ? sr.stop : 0;
    nxd.ed = 0;
    if (sr.ed >= 1u && sr.ed <= N434FX_PARTS + 1u && sr.ed_st->length <= N434_ARP_STEPS && sr.ed_st->nrows <= N434_ARP_ROWS) { nxd.ed = sr.ed; nxd.ed_no = sr.ed_no; nxd.ed_st = *sr.ed_st; }
    for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) sq_get(1, k, p, &nx_pat[k * N434_NPAT + p]);
    for (k = 0; k < 4; k++) if (nxd.st.sl_slot[k]) slot_patch((int32_t)nxd.st.sl_slot[k] - 1, &nxd.sl[k], &st);
    nx_n = n;
    RING_PUBLISH();
    nx_state = NX_READY;
    nx_when(when);
    return 1;
}
static void nx_sync(void)                               /* the audio side has it: the screen and the knobs follow */
{
    const Setup *const s = &nxd.s;
    int32_t k, n = nx_n;
    N434Patch q;
    for (k = 0; k < N434FX_PARTS; k++) {
        int32_t st, ed, sl = s->slot[k];
        slot_patch(sl, &q, &st);
        q.v[P_TEMPO] = s->v[k][P_TEMPO];
        ed = memcmp(q.v, s->v[k], sizeof q.v) != 0;
        if (k == syn) { memcpy(ui.v, s->v[k], sizeof ui.v); slot = sl; hold = 0; edited = ed; cur_state = st; memset(ins_mem, 0, sizeof ins_mem); }
        else { memcpy(parked[k].ui.v, s->v[k], sizeof ui.v); parked[k].slot = sl; parked[k].hold = 0; parked[k].edited = ed; parked[k].cur_state = st; memset(parked[k].ins_mem, 0, sizeof parked[k].ins_mem); }
        kept[k].slot = -1; trk_send[k] = s->send[k];
        r_pat[k] = 0; r_sum[k] = roll_sum(k);
    }
    for (k = 0; k < NTRK; k++) { trk_lev[k] = s->level[k]; trk_mute[k] = s->mute >> k & 1; trk_oct[k] = s->oct[k]; }
    octave = trk_oct[trk]; fx_trk = s->fx;
    for (k = 0; k < 4; k++) sl_slot[k] = (int32_t)nxd.st.sl_slot[k] - 1;
    if (nxd.kit == SET_SU) { ui_sets[SET_SU] = s->set; su_set = n; }
    if (nxd.kit >= 0) rset = nxd.kit;
    rstyle = s->rstyle; rgrid = s->rgrid; rkeys = s->rkeys; swing = s->swing; groove = nxd.groove; scale = s->scale;
    sg_line = 0; sg_sum = sg_hash(); r_edited = 0; r_bar = r_bmin = 0;
    su_cur = su_no = n; su_from = 7u;
    sets_edited = 0; settings_dirty = 1;
    ev_put(EV_NEXT, 255, 0);
    nx_n = -1; nx_want = NX_NONE; nx_state = NX_IDLE;
    roll_drop();
    wk_mark(1);
    if (live) live_taken(n);
    else { char *p = su_name(title_msg, n); put(p, " LOADED"); title_msg_t = fm1_ms; keep_msg = 1; su_demo(n); }
    dirty = D_ALL;
}
/* outside LIVE: LOAD while the rhythm runs */
static void nx_say(const char *s) { char *p = su_name(title_msg, nx_n); put(p, s); title_msg_t = fm1_ms; keep_msg = 1; dirty = D_ALL; }
static void nx_off(void)                                /* the SETUP screen, KNOB 4 to the left: it doesn't come after all */
{
    if (nx_state != NX_READY) return;
    saving = 0; nx_say(" CALLED OFF"); nx_drop();
}
static int nx_queue(int32_t n)
{
    if (!nx_fill(n, NX_END)) return 0;
    nx_open = (uint32_t)wk_open();
    nx_say(" IS READY");
    return 1;
}
static int nx_again(int32_t n)                          /* LOAD once more: not at the end of the pattern but at the next bar */
{
    if (nx_state == NX_TAKEN && nx_n == n) { saving = 0; nx_sync(); return 1; }   /* (it came in this very moment: not once more) */
    if (nx_state != NX_READY || nx_n != n || !rhy_run) return 0;
    saving = 0; nx_when(NX_BAR); nx_say(": NEXT BAR");
    return 1;
}
static void nx_poll(void)
{
    static uint32_t t;
    if (nx_state == NX_TAKEN) { nx_sync(); return; }
    if (live || nx_state != NX_READY) return;
    if (rc_on) { nx_drop(); return; }
    if (!nx_open && fm1_ms - t >= 250u) {               /* edited while it waited: that work stays, and you choose again */
        t = fm1_ms;
        if (wk_open()) { nx_drop(); if (nx_state == NX_IDLE && title_msg[0] != 'S') { put(title_msg, "EDITED: NOT LOADED"); title_msg_t = fm1_ms; keep_msg = 1; dirty |= D_TITLE; } }
    }
}

/* ================================================================ SET LIST: third page of SONG */
static int32_t sl_line;
static int32_t sl_count(void) { int32_t n = 0; while (n < SET_MAX && set_list[n]) n++; return n; }
static int32_t su_step(int32_t n, int32_t d)            /* the next SETUP there is, that way; n when there is none */
{
    int32_t i;
    for (i = n + d; i >= 0 && i < (int32_t)NSETUP; i += d) if (su_used >> i & 1u) return i;
    return n;
}
static void set_turn(int32_t id, int32_t e)
{
    static uint32_t made, t_last;
    static int32_t made_id;
    int32_t one = e > 0 ? 1 : -1, n = sl_count(), i;
    dirty |= D_TITLE | D_COLS;
    if (id == SP_TLINE) { sl_line += one; sl_line = sl_line < 0 ? 0 : sl_line > n ? n : sl_line; if (sl_line >= SET_MAX) sl_line = SET_MAX - 1; return; }
    if (id == SP_TDEL) {                                /* once per turn */
        uint32_t t = fm1_ms - t_last;
        t_last = fm1_ms;
        if (e < 0 || t < 700u) return;
        if (sl_line >= n) { sg_msg("CHOOSE A LINE"); return; }
        for (i = sl_line; i < SET_MAX - 1; i++) set_list[i] = set_list[i + 1];
        set_list[SET_MAX - 1] = 0; settings_dirty = 1;
        { char *p = put(title_msg, "LINE "); p = put_u(p, (uint32_t)sl_line + 1u); put(p, " DELETED"); title_msg_t = fm1_ms; keep_msg = 1; }
        return;
    }
    if (sl_line >= n) {                                 /* END: to the right makes a line, with the SETUP after the one above */
        if (e < 0) return;
        if (!(su_used & ((1u << NSETUP) - 1u))) { sg_msg("NO SETUPS YET"); return; }
        i = su_step(n ? set_list[n - 1] - 1 : -1, 1);
        if (i < 0) return;
        set_list[n] = (uint8_t)(i + 1); settings_dirty = 1; made = fm1_ms; made_id = id;
        return;
    }
    if (id == made_id && fm1_ms - made < 250u) return;  /* (the rest of that same turn) */
    if (id == SP_TSET) set_list[sl_line] = (uint8_t)(su_step(set_list[sl_line] - 1, one) + 1);
    else {
        uint8_t v = set_list[sl_line];
        i = sl_line + one;
        if (i < 0 || i >= n) return;
        set_list[sl_line] = set_list[i]; set_list[i] = v; sl_line = i;
    }
    settings_dirty = 1;
}
static void set_title(char *t) { char *p = put(t, "SET LIST"); if (!set_list[0]) put(p, ": KNOB 2 >"); }
static void draw_knobs(void) { int32_t k; cv_rect(0, 190, 240, 1, K_LINE); for (k = 0; k < 4; k++) ut_c(30 + k * 60, 189, cur_page()->lab[k], k == active ? K_RED : K_BLUE, K_PANEL, 1); }
static void draw_set(void)
{
    int32_t y0, i, n = sl_count(), top = sl_line < 4 ? 0 : sl_line - 3;
    if (top > n - 6) top = n - 6;
    if (top < 0) top = 0;
    for (y0 = 76; y0 < 204; y0 += 64) {
        cv_begin(240, 64, K_PANEL);
        cv_oy = -y0;
        ut(28, 76, &FONT_S, "SETUP", K_BLUE, K_PANEL, 0); ut(100, 76, &FONT_S, "SOUNDS", K_BLUE, K_PANEL, 0);
        for (i = top; i < top + 7 && i < SET_MAX && i <= n; i++) {
            int32_t y = 91 + (i - top) * 14, me = i == sl_line;
            uint16_t bg = me ? K_SEL : K_PANEL;
            char a[24];
            if (me) cv_rect(24, y + 1, 212, 14, K_SEL);
            put_u(a, (uint32_t)i + 1u);
            ut(i < 9 ? 6 : 2, y, &FONT_S, a, me ? K_INK : K_DIM, K_PANEL, me);
            if (!set_list[i]) { ut(28, y, &FONT_S, n ? "END" : "END: AS NUMBERED", K_DIM, bg, 0); continue; }
            put_u(a, set_list[i]);
            ut(28, y, &FONT_S, a, me ? K_RED : K_INK, bg, 1);
            su_label(a, set_list[i] - 1);
            ut(100, y, &FONT_S, a, su_used >> (set_list[i] - 1) & 1u ? K_INK : K_DIM, bg, 0);
        }
        draw_knobs();
        cv_oy = 0;
        cv_blit(0, (uint32_t)y0);
    }
}

/* ================================================================ LIVE */
/* The order: the lines of the SET LIST (without one: every SETUP there is, as numbered), and behind them the SETUPs that aren't
 * in it. Those you only get with PRESETS; after such an extra the list goes on where it was. */
static uint8_t lv_ent[SET_MAX + NSETUP];                /* SETUP + 1 */
static int32_t lv_m, lv_l;                              /* how many, and how many of those are the list */
static int32_t lv_pos = -1, lv_next = -1;               /* where we are in the list (-1: before it), and what comes (-1: nothing) */
static int32_t lv_now = -1;                             /* the SETUP that plays (-1: none) */
static int32_t lv_off;                                  /* END = NEXT, called off with KNOB 4 */
static uint32_t lv_ends, lv_t;                          /* (the count of pl.song_ends seen; when PRESETS turned last) */
static int32_t lv_adv;                                  /* the song stopped by itself: PLAY starts the next number */
static int live_page(void) { return sec == S_LIVE && !meet && !saving; }
static int live_fx(void) { return sec == S_LIVE && sec_page[S_LIVE] == 1; }
static void lf_turn(int32_t id, int32_t e)
{
    if (id == SP_LCUT) { int32_t v = lf_cut + acc(e); if ((lf_cut < 0 && v > 0) || (lf_cut > 0 && v < 0)) v = 0;   /* (stops at OFF) */
                         lf_cut = v < -64 ? -64 : v > 64 ? 64 : v; ev_put(EV_LFX, 0, (uint32_t)(lf_cut + 64)); }
    else if (id == SP_LRESO) { lf_reso += acc(e); lf_reso = lf_reso < 0 ? 0 : lf_reso > 127 ? 127 : lf_reso; ev_put(EV_LFX, 1, (uint32_t)lf_reso); }
    else if (e > 0 && trk != TRK_DRUMS) ev_put(EV_LFX, 2, (uint32_t)syn);
}
static void lf_off(void) { if (lf_cut) { lf_cut = 0; ev_put(EV_LFX, 0, 64); } }
static void live_msg(const char *s) { put(title_msg, s); title_msg_t = fm1_ms; keep_msg = 1; dirty |= D_TITLE; }
static void live_order(void)
{
    int32_t i, j, n = sl_count();
    lv_m = 0;
    for (i = 0; i < n; i++) if (su_used >> (set_list[i] - 1) & 1u) lv_ent[lv_m++] = set_list[i];   /* (a SETUP that isn't there any more is skipped) */
    lv_l = lv_m;
    for (i = 0; i < (int32_t)NSETUP; i++) {
        if (!(su_used >> i & 1u)) continue;
        for (j = 0; j < lv_l && lv_ent[j] != i + 1; j++) ;
        if (j == lv_l) lv_ent[lv_m++] = (uint8_t)(i + 1);
    }
    if (!lv_l) lv_l = lv_m;
}
static void live_after(void) { lv_next = lv_pos + 1 < lv_l ? lv_pos + 1 : -1; }
static void live_go(void)                               /* the question is answered: LIVE begins */
{
    int32_t k;
    nx_drop();
    live = 1; live_order();
    lv_now = su_cur; lv_pos = -1; lv_off = lv_adv = 0; lv_ends = pl.song_ends;
    for (k = 0; k < lv_l; k++) if (lv_ent[k] == su_cur + 1) { lv_pos = k; break; }
    live_after();
    for (k = 0; k < N434FX_PARTS; k++) kept[k].slot = -1;
    if (motion == 2u) motion = 1;
    go_sec(S_LIVE); sec_page[S_LIVE] = 0; dirty = D_ALL;
    if (lv_now < 0 && lv_next >= 0 && !rhy_run) nx_fill(lv_ent[lv_next] - 1, NX_END);   /* (nothing loaded yet: the first one is there at once) */
}
static void live_on(void)
{
    if (rc_on) { live_msg("STOP FIRST (REC)"); return; }
    if (!(su_used & ((1u << NSETUP) - 1u))) { live_msg("NO SETUPS YET"); return; }
    if (wk_open()) { if (saving) { saving = 0; dirty = D_ALL; } meet = 0; ask_save(ASK_LIVE); return; }
    live_go();
}
static void live_stop(void)                             /* out of LIVE: the music plays on */
{
    nx_drop();
    ev_put(EV_LOOP, LP_OFF, 0); ev_put(EV_TRIP, 0, 0);
    live = 0; lf_off();
    go_sec(S_HOME); sec_page[S_HOME] = 0; dirty = D_ALL;
    live_msg("LIVE IS OFF");
}
static void live_taken(int32_t n)
{
    int32_t k;
    for (k = 0; k < lv_l; k++) if (k == lv_next && lv_ent[k] == n + 1) lv_pos = k;   /* (an extra doesn't move the place in the list) */
    lv_now = n; lv_off = lv_adv = 0;
    live_after();
    title_msg[0] = 0;
}
static void live_pick(int32_t e)                        /* PRESETS on the LIVE page */
{
    int32_t one = e > 0 ? 1 : -1;
    if (!lv_m) return;
    lv_adv = 0;
    if (nx_state != NX_IDLE) nx_drop();                 /* (what was ready isn't any more) */
    lv_next = lv_next < 0 ? (one > 0 ? (lv_l < lv_m ? lv_l : 0) : lv_l - 1) : (lv_next + one + lv_m) % lv_m;
    lv_t = fm1_ms; dirty |= D_COLS | D_TITLE;
}
static void live_ready(int32_t e)                       /* KNOB 4: ready, again = the next bar; left = call it off */
{
    static uint32_t t_last;
    uint32_t t = fm1_ms - t_last;
    t_last = e < 0 ? fm1_ms - 400u : fm1_ms;
    dirty |= D_COLS | D_TITLE;
    if (e < 0) { if (nx_state == NX_READY) { if (nx_want == NX_SONG) lv_off = 1; nx_drop(); } return; }
    if (t < 400u) return;                               /* (still the same turn) */
    if (nx_state == NX_TAKEN) { nx_sync(); return; }    /* (it came in this very moment: not once more) */
    if (lv_next < 0) { live_msg("END OF SET"); return; }
    if (nx_state == NX_READY && nx_n == lv_ent[lv_next] - 1) nx_when(nx_want == NX_END ? NX_BAR : NX_END);
    else if (!nx_fill(lv_ent[lv_next] - 1, NX_END)) live_msg("CAN'T READ IT");
}
static void live_play(void)                             /* PLAY while all stands still */
{
    if (lv_adv && lv_next >= 0 && nx_fill(lv_ent[lv_next] - 1, NX_END)) {   /* (only now: what rings out keeps its own sound) */
        uint32_t t = fm1_ms;
        while (nx_state != NX_TAKEN && fm1_ms - t < 100u) platform_poll();
        nx_poll();
    }
    lv_adv = 0;
    if (pl.song[0].times) ev_put(EV_SONG, 1, 0); else ev_put(EV_RTOG, 0, 0);
}
static uint32_t live_buttons(uint32_t b, uint32_t rel)  /* the buttons that are different in LIVE; returns the others */
{
    static uint32_t p_t0, r_t0;
    static int p_down, r_down;
    if (b & (1u << BTN_PLAY)) { p_down = 0; if (rhy_run) { p_down = 1; p_t0 = fm1_ms; } else live_play(); }
    if (p_down && rel & (1u << BTN_PLAY)) { p_down = 0; live_msg("HOLD PLAY = STOP"); }
    if (p_down && fm1_ms - p_t0 >= 500u) { p_down = 0; if (rhy_run) ev_put(EV_RSTOP, 0, 0); }
    if (b & (1u << BTN_REC)) {                          /* LOOP: at once this line; held: only this bar; on: off */
        r_down = 0;
        if (!rhy_run) live_msg("LOOP: PRESS PLAY FIRST");
        else if (pl.loop) ev_put(EV_LOOP, LP_OFF, 0);
        else { ev_put(EV_LOOP, LP_LINE, 0); r_down = 1; r_t0 = fm1_ms; }
        dirty |= D_COLS;
    }
    if (r_down && rel & (1u << BTN_REC)) { r_down = 0; if (!pl.song_on) live_msg("NO SONG: IT LOOPS"); }
    if (r_down && fm1_ms - r_t0 >= 500u) { r_down = 0; ev_put(EV_LOOP, LP_BAR, 0); }
    if (b & (1u << BTN_SEQ | 1u << BTN_SAVE)) live_msg("LIVE: LOCKED");
    return b & ~(1u << BTN_PLAY | 1u << BTN_REC | 1u << BTN_SEQ | 1u << BTN_SAVE);
}
static void live_poll(void)
{
    static uint32_t seen;
    uint32_t x;
    if (!live) return;
    if (pl.song_ends != lv_ends) { lv_ends = pl.song_ends; lv_adv = lv_next >= 0; dirty |= D_COLS; }
    if (active >= 0 && live_page() && fm1_ms - lv_knob > 2000u) { active = -1; dirty |= D_TITLE | D_COLS; }
    if (nx_state == NX_IDLE && pl.song_on && !pl.song_wait && pl.song_stop == 2 && !lv_off && lv_next >= 0 && fm1_ms - lv_t > 500u) nx_fill(lv_ent[lv_next] - 1, NX_SONG);
    x = (uint32_t)(pl.song_on ? 1 + pl.song_pos * 2 + pl.song_pass * 64 : 0) + (uint32_t)pl.loop * 2048u + (uint32_t)nx_want * 8192u + (uint32_t)pl.trip * 32768u + nx_state * 65536u + (uint32_t)(pl.thr[syn] > 0) * 131072u * 128u
        + (uint32_t)(pl.rhy.running ? ((pl.rhy.bars - pl.nx_from) & 15) + 1 : 0) * 262144u;
    if (x != seen) { seen = x; if (live_page()) dirty |= D_COLS | D_TITLE; }
}
static void live_title(char *t)
{
    char *p = put(t, live_fx() ? "LIVE FX" : "LIVE");
    if (live_fx() && active < 0 && lf_cut) { put(p, "  HOME = OFF"); return; }
    if (active == 2 && cur_page()->p[2] == SP_THROW) { put(put(t, TRK_N[trk]), trk == TRK_DRUMS ? ": NO REVERB" : pl.thr[syn] > 0 ? " THROW: 1 BAR" : " THROW >"); return; }
    if (active >= 0 && active < 3) {                    /* the knob you turn */
        int32_t id = cur_page()->p[active], pos; int bip; char s[16];
        if (id == SP_SOUND) { p = put(put(t, TRK_N[syn]), " "); slot_label(slot, s); put(p, s); return; }
        if (id == SP_KIT) { put(put(t, "KIT "), n434_drum_kits[ui_sets[rset].kit].name); return; }
        if (id != SP_NONE) { val_text(id, s, &pos, &bip); put(put(put(t, cur_page()->lab[active]), " "), s); return; }
    }
    if (lv_pos >= 0) { p = put(p, "  SET "); p = put_u(p, (uint32_t)lv_pos + 1u); *p++ = '/'; put_u(p, (uint32_t)lv_l); }
}
static void draw_live(void)
{
    static const char *const PN[11] = { "FILL", "STUT", "KICK", "SNARE", "HATS", "PERC", "RND", "ORIG", "<PAT", "PAT>", "RST" };
    int32_t y0, i, x;
    char a[32], *p;
    for (y0 = 76; y0 < 204; y0 += 64) {
        cv_begin(240, 64, K_PANEL);
        cv_oy = -y0;
        ut(6, 80, &FONT_S, "NOW", K_BLUE, K_PANEL, 1);
        if (lv_now >= 0) { p = a; if (lv_now >= (int32_t)NSETUP) *p++ = 'D'; put_u(p, (uint32_t)(lv_now % (int32_t)NSETUP) + 1u); /* (a demo song: D2) */
            ut(46, 74, &FONT_L, a, K_RED, K_PANEL, 1); su_names(a, su_slots[lv_now]); } else put(a, "-");
        ut(92, 76, &FONT_S, a, K_INK, K_PANEL, 0);
        a[0] = 0;
        if (pl.loop) p = put(a, pl.loop == LP_BAR ? "LOOP: BAR " : "LOOP: LINE "), put_u(p, (uint32_t)(pl.loop == LP_BAR ? pl.rhy.bars - (pl.song_on ? pl.song_from : pl.nx_from) : pl.song_pos) + 1u);
        else if (pl.song_on) {
            p = put(a, "LINE "); p = put_u(p, (uint32_t)pl.song_pos + 1u); *p++ = '/'; p = put_u(p, (uint32_t)sg_count());
            if (pl.line.times > 1) { p = put(p, "   "); p = put_u(p, (uint32_t)pl.song_pass + 1u); *p++ = '/'; put_u(p, pl.line.times); }
        } else put(a, rhy_run ? "PATTERN A" : pl.song[0].times ? "PLAY = SONG" : "PLAY = PATTERN A");
        ut(92, 90, &FONT_S, a, pl.loop ? K_RED : K_DIM, K_PANEL, pl.loop != 0);
        cv_rect(0, 108, 240, 1, K_LINE);
        ut(6, 116, &FONT_S, "NEXT", K_BLUE, K_PANEL, 1);
        if (lv_next >= 0) { put_u(a, lv_ent[lv_next]); ut(46, 110, &FONT_L, a, K_INK, K_PANEL, 1); su_names(a, su_slots[lv_ent[lv_next] - 1]); } else put(a, "END OF SET");
        ut(92, 112, &FONT_S, a, K_INK, K_PANEL, 0);
        i = nx_state == NX_READY ? nx_want : NX_NONE;
        put(a, i == NX_BAR ? "READY: NEXT BAR" : i == NX_END ? (pl.song_on ? "READY: END OF LINE" : "READY: AFTER PATT.") : i == NX_SONG ? "AFTER THE SONG" : lv_next < 0 ? "PRESETS = CHOOSE" : lv_adv ? "PLAY = START IT" : lv_next >= lv_l ? "EXTRA: KNOB 4 > READY" : "KNOB 4 > = READY");
        ut(92, 126, &FONT_S, a, i > NX_SONG ? K_RED : K_DIM, K_PANEL, i > NX_SONG);
        cv_rect(0, 144, 240, 1, K_LINE);
        for (i = 0; i < 11; i++) {                      /* the upper row, as on PADS */
            static const uint8_t PX[11] = { 4, 40, 78, 116, 160, 200, 4, 40, 78, 116, 160 };
            int32_t on = pad_lit(i);
            x = PX[i];
            ut(x, i < 6 ? 147 : 165, &FONT_S, PN[i], on ? K_RED : K_INK, K_PANEL, on);
        }
        draw_knobs();
        cv_oy = 0;
        cv_blit(0, (uint32_t)y0);
    }
}
