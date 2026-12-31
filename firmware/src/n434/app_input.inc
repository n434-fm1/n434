/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - turning a parameter, going to a section, MIDI while drawing.
 * Part of n434.c (included there in its place; doesn't compile on its own). */
/* ---- turning a parameter */
static void set_turn(int32_t id, int32_t e);            /* (app_live.inc) */
static void live_ready(int32_t e);
static void live_msg(const char *s);
static void live_kit(int32_t e)                         /* LIVE: another drum kit for the same rhythm; 0: its tones change, on a copy (SU), so that K1 and K2 stay as they are */
{
    int32_t to = rset + (e > 0 ? 1 : -1), max = su_set >= 0 ? SET_SU : 3;
    if (e) { rset = to < 0 ? 0 : to > max ? max : to; send_rhy(); dirty = D_ALL; return; }
    if (rset == SET_SU) return;
    ui_sets[SET_SU] = ui_sets[rset]; ev_put(EV_DCOPY, (uint32_t)rset, SET_SU);
    if (su_cur >= 0) su_set = su_cur;
    rset = SET_SU; send_rhy(); dirty |= D_HEAD | D_COLS;
}
static void tone_send(int par, int32_t v)                  /* one Rhythm Tone setting to the audio */
{
    send_tone(rset, rtone, par, v);
    sets_edited = 1;
}
/* ---- one fixed curve for all knobs: the step depends on the time between the ticks, not on
 * how busy the screen was. Slow = 1 a tick; faster = 2, 3, 4 a tick; very fast (KN_FAST) lets choices
 * go on in big jumps (places by 8, length by 4, notes by octave). */
static int32_t acc(int32_t e) { return e * kn_mul; }
static void knob_speed(int32_t enc, int32_t e)         /* for each turn: how fast was it? */
{
    static uint32_t t_last[8];
    uint32_t dt = fm1_ms - t_last[enc & 7], n = (uint32_t)(e < 0 ? -e : e), per = n ? dt / n : dt;
    t_last[enc & 7] = fm1_ms;
    kn_mul = per < 40u ? 4 : per < 70u ? 3 : per < 110u ? 2 : 1;
}

static void lf_turn(int32_t id, int32_t e);
static void groove_turn(int32_t id, int32_t e)          /* GROOVE */
{
    int32_t one = e > 0 ? 1 : -1, v;
#define STEP_TO(f, d, max) do { v = (int32_t)(f) + (d); (f) = (uint8_t)(v < 0 ? 0 : v > (max) ? (max) : v); } while (0)
    if (id == SP_FEEL) STEP_TO(groove.feel, one, N434_NFEEL - 1);
    else if (id == SP_AMOUNT) STEP_TO(groove.amount, one * 10, 100);
    else if (id == SP_LATE) STEP_TO(groove.late[trk], one, N434_LATE_MAX);
    else STEP_TO(groove.human, one, 10);
#undef STEP_TO
    groove_send(); settings_dirty = 1; dirty |= D_TITLE | (id == SP_FEEL ? D_COLS : 0);
}
static void turn(int32_t id, int32_t e)
{
    int32_t rid, range, step;
    if (id == SP_NONE) return;
    if ((ask == ASK_MOTION && id != SP_MOTION) || (ask == ASK_PATTERN && id != SP_LCLR)) ask_no();   /* another knob: no */
    if (sec == S_GRID && g_whold >= 0 && id <= SP_GINST && id >= SP_GLEN) {   /* lower key held + KNOB 1-4: p-lock on that step */
        int32_t l = SP_GINST - id, step = g_page * 16 + WKEY[g_whold], v = plock[l][step];
        int32_t lo = n434_params[LANE_ID[l]].min, hi = n434_params[LANE_ID[l]].max;
        if (v == 255) v = fx_ui()->v[LANE_ID[l]];
        v += acc(e);
        plock[l][step] = (uint8_t)(v < lo ? lo : v > hi ? hi : v);
        g_lockl = l; g_wlocked = 1;
        if (!motion) motion = 1;                                /* (locks play at once) */
        settings_dirty = 1; dirty |= D_TITLE | D_COLS;
        return;
    }
    if (id <= SP_MIX0 && id >= SP_MIX3) {                       /* MIX: the volume of a track */
        int32_t k = SP_MIX0 - id, v = trk_lev[k] + acc(e);
        trk_lev[k] = v < 0 ? 0 : v > 127 ? 127 : v;
        ev_put(EV_LEVEL, (uint32_t)k, (uint32_t)trk_lev[k]);
        return;                                                 /* (storing: loop_settings, at a quiet moment) */
    }
    if (id <= SP_SEND0 && id >= SP_SEND2) {                     /* all the way left: AUTO, as the sound says */
        int32_t k = SP_SEND0 - id, v = trk_send[k] + acc(e);
        trk_send[k] = v < -1 ? -1 : v > 127 ? 127 : v;
        ev_put(EV_SEND, (uint32_t)k, (uint32_t)(trk_send[k] + 1));
        return;
    }
    if (id <= SP_LNOTE && id >= SP_CCOPY) { roll_turn(id, e); return; }
    if (id == SP_FXTRK) {
        int32_t k = fx_trk + (e > 0 ? 1 : -1);
        fx_trk = k < 0 ? 0 : k >= N434FX_PARTS ? N434FX_PARTS - 1 : k;
        ev_put(EV_FXTRK, (uint32_t)fx_trk, 0); dirty |= D_FOOT;
        return;
    }
    if (id == P_INSFX_SW && e > 0 && syn != fx_trk) {           /* ON on a track without the effect: it comes here */
        fx_trk = syn; ev_put(EV_FXTRK, (uint32_t)fx_trk, 0);
        if (!ui.v[P_INSFX_SW]) pset(P_INSFX_SW, 1);
        put(put(title_msg, "FX NOW ON "), TRK_N[syn]); title_msg_t = fm1_ms; keep_msg = 2; dirty |= D_FOOT | D_TITLE;   /* (2: stays its 4 s while you turn on) */
        return;
    }
    if (id == SP_MIDI) {
        int32_t m = e > 0, k;
        if (m == midi_multi) return;
        all_off_ev(); memset(mk_sus, 0, sizeof mk_sus); midi_sustain = 0;   /* (nothing hangs on on the old channel) */
        for (k = 0; k < N434FX_PARTS; k++) mt_bend[k] = mt_mod[k] = 0;
        midi_multi = m;
        return;
    }
    if (id == SP_SETUP) { su_no += e > 0 ? 1 : -1; su_no = su_no < 0 ? 0 : su_no >= (int32_t)NLOAD ? (int32_t)NLOAD - 1 : su_no; dirty |= D_TITLE | D_COLS; return; }
    if (id == SP_SLOAD) {                                       /* turn right: load (once per turn) */
        static uint32_t t_last; uint32_t t = fm1_ms - t_last;
        t_last = fm1_ms;
        if (e < 0 || t < 700u) return;
        su_load(su_no);
        t_last = fm1_ms;
        return;
    }
    if (id <= SP_TLINE && id >= SP_TDEL) { set_turn(id, e); return; }
    if (id == SP_NEXT) { live_ready(e); return; }
    if (id <= SP_LCUT && id >= SP_THROW) { lf_turn(id, e); return; }
    if (id <= SP_FEEL && id >= SP_HUMAN) { groove_turn(id, e); return; }
    if (id == SP_SOUND) { live_slot(slot + (e > 0 ? 1 : -1) * (KN_FAST ? 8 : 1)); return; }
    if (id == SP_KIT || (live && id == SP_RSET)) { live_kit(e); return; }
    if (live && (id == SP_RSTYLE || (id == SP_MOTION && e > 0 && motion))) { live_msg("LIVE: LOCKED"); return; }
    if (live && ((id <= SP_TTUNE && id >= SP_TPAN) || id == SP_RLEVEL)) live_kit(0);
    if ((id <= SP_SLINE && id >= SP_STIMES) || (id <= SP_ELCOPY && id >= SP_EEND)) { song_turn(id, e); return; }
    if ((id <= SP_TRANS && id >= SP_MOTION) || id == SP_SCALE) {                    /* PERFORM */
        int32_t one = e > 0 ? 1 : -1;
        switch (id) {
        case SP_TRANS:  transp += one; transp = transp < -12 ? -12 : transp > 12 ? 12 : transp; dirty |= D_FOOT; break;
        case SP_SWING:  swing += one; swing = swing < 50 ? 50 : swing > 75 ? 75 : swing; ev_put(EV_SWING, (uint32_t)swing, 0); settings_dirty = 1; break;
        case SP_MOTION: { int32_t m = (int32_t)motion + one; m = m < 0 ? 0 : m;
                          if (m == 3) { ask_save(ASK_MOTION); break; }   /* CLR: ask first; MOTION stays on REC */
                          if (ask == ASK_MOTION) { ask_no(); break; }    /* (turned back: no) */
                          motion = (uint32_t)m; settings_dirty = 1; break; }
        case SP_SCALE:  scale += one; scale = scale < 0 ? 0 : scale >= SC_N ? SC_N - 1 : scale; ev_put(EV_TUNE, scale == SC_COLUNDI, 0); settings_dirty = 1; break;
        }
        return;
    }    if (id <= SP_RSET && id >= SP_TPAN) {                       /* the drum part */
        int32_t big = acc(e), one = e > 0 ? 1 : -1;
        N434DrumTone *t = cur_tone();
        switch (id) {
        case SP_RSET:   rset = rset + one < 0 ? 0 : rset + one > (su_set >= 0 ? SET_SU : 3) ? rset : rset + one; send_rhy(); settings_dirty = 1; break;
        case SP_RSTYLE: rstyle = (rstyle + one + N434_NRHY) % N434_NRHY; send_rhy(); settings_dirty = 1; break;
        case SP_RGRID:  rgrid = rgrid + one < 0 ? 0 : rgrid + one > 8 ? 8 : rgrid + one; send_rhy(); settings_dirty = 1; break;
        case SP_RKEYS:  rkeys = e > 0; send_rhy(); settings_dirty = 1; break;
        case SP_RLEVEL: { int32_t v = ui_sets[rset].level + big; v = v < 0 ? 0 : v > 127 ? 127 : v;
                          ui_sets[rset].level = (uint8_t)v; tone_send(5, v); break; }
        case SP_TTUNE:  { int32_t v = t->tune + one; v = v < 40 ? 40 : v > 88 ? 88 : v; t->tune = (uint8_t)v; tone_send(2, v); break; }
        default: {
            uint8_t *f = id == SP_TDECAY ? &t->decay : id == SP_TTONE ? &t->tone : id == SP_TLEVEL ? &t->level : &t->pan;
            int32_t v = *f + big; v = v < 0 ? 0 : v > 127 ? 127 : v; *f = (uint8_t)v;
            tone_send(id == SP_TDECAY ? 3 : id == SP_TTONE ? 4 : id == SP_TLEVEL ? 0 : 1, v);
            break; }
        }
        /* building: the rhythm stands still, so let the instrument be heard at once. Playing: the rhythm runs,
         * you hear the difference in the beat; no extra hit (so you can adjust it subtly). */
        if (!rhy_run && id <= SP_TTUNE)
            ev_put(EV_DRUM, (uint32_t)(rtone + N434_DRUM_LO), (uint32_t)velocity);
        return;
    }
    if (id <= SP_GINST && id >= SP_GLEN) {
        int32_t one = e > 0 ? 1 : -1;
        const N434ArpStyle *st = grid_style();
        if (id == SP_GINST && g_part()) {                      /* GRID ARP: the note of the row (C1..C8) */
            int32_t nn = (g_hk >= 0 ? g_hto : a_note) + (KN_FAST ? one * 12 : one);
            nn = nn < 24 ? 24 : nn > 108 ? 108 : nn;
            if (g_hk >= 0) { g_hto = nn; g_hturn = 1; dirty |= D_TITLE; } else a_note = nn;
        } else if (id == SP_GINST) {                           /* next key of the drum kit that does something */
            int32_t k, nn = g_hk >= 0 ? g_hto : g_note;
            for (k = 0; k < N434_DRUM_N; k++) {
                nn += one;
                if (nn < N434_DRUM_LO) nn = N434_DRUM_LO + N434_DRUM_N - 1;
                if (nn >= N434_DRUM_LO + N434_DRUM_N) nn = N434_DRUM_LO;
                if (n434_drum_kits[ui_sets[rset].kit].inst[nn - N434_DRUM_LO].model != DM_NONE) break;
            }
            if (g_hk >= 0) { g_hto = nn; g_hturn = 1; dirty |= D_TITLE; }   /* upper key held: the row gets this instrument */
            else g_note = nn;
            if (!rhy_run) ev_put(EV_DRUM, (uint32_t)nn, (uint32_t)g_vel);
        } else if (id == SP_GVEL) { g_vel += e * 4; g_vel = g_vel < 1 ? 1 : g_vel > 127 ? 127 : g_vel; }
        else if (id == SP_GPAGE) g_page = (st->length > 16 && e > 0) ? 1 : 0;
        else {
            int32_t len = (st->length ? st->length : 16) + (KN_FAST ? one * 4 : one);
            len = len < 1 ? 1 : len > 32 ? 32 : len;
            if (!grid_own()) return;
            ev_put(EV_GRIDLEN, (uint32_t)len, 0);
            if (len <= 16) g_page = 0;
        }
        return;
    }
    if (id == SP_CLOCK) {                                         /* INT, MIDI (follow), OUT (give the clock) */
        int32_t c = (clock_out ? 2 : (int32_t)clock_midi) + (e > 0 ? 1 : -1);
        c = c < 0 ? 0 : c > 2 ? 2 : c;
        clock_midi = c == 1; clock_out = c == 2; clock_set_sync(!clock_midi); settings_dirty = 1; return;
    }
    if (id <= SP_RCPART && id >= SP_RCLEN) {
        int32_t one = e > 0 ? 1 : -1;
        if (rc_on || (id == SP_RCPART && trk == TRK_DRUMS)) return;   /* (while recording everything is fixed) */
        if (id == SP_RCPART) { rc_part += one; rc_part = rc_part < 0 ? 0 : rc_part > 2 ? 2 : rc_part; }
        else if (id == SP_RCMODE) rc_mode = e > 0;
        else { rc_len += KN_FAST ? one * 4 : one; rc_len = rc_len < 1 ? 1 : rc_len > 32 ? 32 : rc_len; }
        return;
    }
    if (id == SP_LIGHT) {
        light += e > 0 ? 1 : -1; light = light < 0 ? 0 : light > 3 ? 3 : light;
        apply_light(); settings_dirty = 1; return;
    }
    if (id == SP_VOICES) {
        settings_dirty = 1;
        nvoices += e > 0 ? 1 : -1;
        nvoices = nvoices < 1 ? 1 : nvoices > N434FX_MAX_VOICES ? N434FX_MAX_VOICES : nvoices;
        ev_put(EV_VOICES, (uint32_t)nvoices, 0); cpu_peak = 0; return;
    }
    if (id == SP_VEL) {
        settings_dirty = 1;
        velocity += e * 4; velocity = velocity < 1 ? 1 : velocity > 127 ? 127 : velocity;
        ev_put(EV_VEL, (uint32_t)velocity, 0); return;
    }
    rid = real_param(id);
    if (rid < 0) return;
    range = n434_params[rid].max - n434_params[rid].min;
    if (rid == P_TEMPO) step = acc(e) * 10;                                  /* 1 BPM a tick, up to 4 when you turn faster */
    else if (rid == P_REV_TIME && rev_kind() == 2) step = e > 0 ? 77 : -77;  /* note: one note value a tick */
    else if (rid == P_REV_TIME && rev_kind() != 0) step = acc(e) * 5;                       /* 5 ms a tick */
    else if (rid == P_REV_TIME) {                                             /* reverb: 0..127 */
        int32_t r = (int32_t)ui.v[rid] - 32768 + acc(e);
        pset((N434ParamId)rid, 32768 + (r < 0 ? 0 : r > 127 ? 127 : r)); return;
    }
    else if (ins_knob(rid) >= 0) {                                            /* INS-FX: only the settings of this type */
        int32_t mx = n434_insfx_knob_max((int)ui.v[P_INS_TYPE], ins_knob(rid));
        int32_t r = (int32_t)ui.v[rid] - 32768;
        if (r > mx) r = mx;
        r += mx < 16 ? (e > 0 ? 1 : -1) : acc(e);
        pset((N434ParamId)rid, 32768 + (r < 0 ? 0 : r > mx ? mx : r)); return;
    }
    else if (rid == P_INS_TYPE) {                                             /* another type: on, with start settings you can hear; turning back brings the old settings */
        int32_t t = (int32_t)ui.v[rid], u = t + (e > 0 ? 1 : -1), k;
        if (u < 0 || u > 34) return;
        ins_mem[t][4] = 1;
        for (k = 0; k < 4; k++) ins_mem[t][k] = (uint8_t)(ui.v[P_INS_INT + k] - 32768);
        pset(P_INS_TYPE, u);
        for (k = 0; k < 4; k++) pset((N434ParamId)(P_INS_INT + k), 32768 + (ins_mem[u][4] ? ins_mem[u][k] : n434_insfx_start[u][k]));
        if (!ui.v[P_INSFX_SW]) pset(P_INSFX_SW, 1);
        return;
    }
    else if (range < 16 || rid == P_REV_TYPE) step = e > 0 ? 1 : -1;   /* choices and effect types: one at a time */
    else step = acc(e);
    pset((N434ParamId)rid, (int32_t)ui.v[rid] + step);
    if (motion == 2u && lock_step >= 0 && syn == fx_trk) {                         /* knob recording: this setting on the step that sounds now */
        int32_t l;
        for (l = 0; l < NLANE; l++) if (LANE_ID[l] == rid) { plock[l][lock_step] = (uint8_t)ui.v[rid]; settings_dirty = 1; }
    }
}

/* ---- going to a section */
static void go_sec(int32_t s)
{
    if (sec == S_REC && s != S_REC && rc_on) { ev_put(EV_RECSTOP, 1, 0); rc_on = 0; }   /* leaving RECORD: recording done (ROLL: the music goes on) */
    if (s == S_GRID && sec != S_GRID) g_page = 0;
    roll_drop();
    g_whold = -1; g_wpend = 0;
    if (saving) dirty |= D_HEAD;
    sec = s; active = -1; meet = 0; saving = 0; title_msg[0] = 0; dirty |= D_TITLE | D_COLS;
}
static void go_grp(const uint8_t *g, uint32_t n)
{
    uint32_t i;
    int32_t s = g[0];
    for (i = 0; i < n; i++)
        if (g[i] == sec && !meet) { s = g[(i + 1) % n]; break; }
    if (s == S_REC && sec == S_ROLL) rc_part = 2;
    if (g == GRP_SEQ || g == GRP_SEQ_D) sec_page[s] = 0;  /* SEQ always opens the page where the keys draw, not the one you left */
    go_sec(s);
}
static int in_grp(const uint8_t *g, uint32_t n) { uint32_t i; for (i = 0; i < n; i++) if (g[i] == sec) return 1; return 0; }
#define GRP(g) g, (uint32_t)sizeof g

/* ---- holding SEL: MIX over the page; let go = back to where you were */
#define MIX_KEYS 0x55u                                  /* the lower keys F G A B: MUTE for BASS, CHORDS, LEAD, DRUMS */
static int32_t mix_back = -1, mix_meet;                 /* the section you came from (-1: MIX is closed) */
static void mix_open(void)
{
    mix_back = sec; mix_meet = meet;
    roll_drop();
    g_whold = -1; g_wpend = 0; g_hk = -1; g_lockl = -1;  /* (GRID: keys that are held don't count any more) */
    hint_t0 = fm1_ms;
    sec = S_TMIX; meet = 0; active = -1; title_msg[0] = 0; dirty |= D_TITLE | D_COLS;
}
static void mix_close(void)
{
    if (mix_back < 0) return;
    if (sec == S_TMIX) { sec = mix_back; meet = (int)mix_meet; }
    mix_back = -1; active = -1; title_msg[0] = 0; dirty |= D_TITLE | D_COLS;
}
static void mute_key(uint32_t k)                        /* key 0, 2, 4, 6 */
{
    int32_t t = (int32_t)(k / 2u);
    trk_mute[t] = !trk_mute[t];
    ev_put(EV_TMUTE, (uint32_t)t, (uint32_t)trk_mute[t]); dirty |= D_HEAD | D_TITLE | D_COLS;
}

/* ---- SEL: the next track. Pages that don't exist on that track give way to HOME. */
static int no_drums(void)                               /* 1 = this button does nothing on DRUMS (and say so) */
{
    if (trk != TRK_DRUMS) return 0;
    put(title_msg, "NOT ON DRUMS"); title_msg_t = fm1_ms; dirty |= D_TITLE;
    return 1;
}
/* Track t. DRUMS lacks some pages: there you get another one, and back on a synth track the page you came from. With MIX open
 * (SEL held) this is about the page underneath. */
static void trk_go(int32_t t)
{
    static int32_t was_sec = -1, was_page, was_part, dr_sec, dr_page;
    int32_t mix = mix_back >= 0, from = trk;
    if (saving || t == trk) return;
    if (rc_on) { put(title_msg, "STOP FIRST (REC)"); title_msg_t = fm1_ms; dirty |= D_TITLE; return; }
    if (mix) sec = mix_back;
    trk_set(t);
    roll_drop(); r_bar = r_bmin = 0;
    if (trk == TRK_DRUMS) {
        was_sec = sec; was_page = sec_page[sec]; was_part = rc_part;
        rc_part = 0;
        if (sec == S_ROLL) { sec = S_GRID; g_page = 0; }
        if (sec == S_GRID) sec_page[S_GRID] = 0;
        else if (sec == S_COMMON) sec_page[S_COMMON] = 2;
        else if (sec != S_HOME && sec != S_LIVE && sec != S_RHY && sec != S_REC && sec != S_SONG && sec != S_PERF) { sec = live ? S_LIVE : S_HOME; sec_page[S_HOME] = 0; }
        dr_sec = sec; dr_page = sec_page[sec];
    } else if (from == TRK_DRUMS) {
        if (was_sec >= 0 && sec == dr_sec && sec_page[sec] == dr_page) { sec = was_sec; sec_page[sec] = was_page; rc_part = was_part; }
        else if (sec == S_GRID) { sec = S_ROLL; sec_page[S_ROLL] = 0; }   /* (drawing the beat, on to drawing notes) */
        else if (sec == S_RHY && sec_page[S_RHY] >= 2) { sec = live ? S_LIVE : S_HOME; sec_page[S_HOME] = 0; }   /* (TONE is about DRUMS) */
        was_sec = -1;
    }
    if (mix) { mix_back = sec; sec = S_TMIX; }
    g_hk = -1; g_whold = -1; g_wpend = 0; g_lockl = -1;
    active = -1; title_msg[0] = 0; dirty = D_ALL;
}
static void trk_next(void) { trk_go((trk + 1) % NTRK); }

/* ---- TAP TEMPO: SEL held, the last key of the lower row */
#define TAP_KEY 26
static void tap_tempo(void)
{
    static uint32_t tap_t[5], tap_n;
    uint32_t now = fm1_ms, i;
    if (tap_n && now - tap_t[tap_n - 1] > 2000u) tap_n = 0;             /* (a while nothing: start again) */
    if (tap_n == 5u) { for (i = 0; i < 4u; i++) tap_t[i] = tap_t[i + 1]; tap_n = 4; }
    tap_t[tap_n++] = now;
    if (tap_n >= 2u && !(clock_midi && clk_ext())) {
        uint32_t avg = (now - tap_t[0]) / (tap_n - 1u), bpm = avg ? 600000u / avg : 1200u;
        bpm = bpm < 200u ? 200u : bpm > 2500u ? 2500u : bpm;
        pset(P_TEMPO, (int32_t)bpm);
        { char *q = put(title_msg, "TAP TEMPO "); put_tempo(q, bpm); }
    } else put(title_msg, "TAP TEMPO ...");
    title_msg_t = now;
    dirty |= D_TITLE | D_HEAD | D_COLS;
}
static int mix_key(uint32_t k)                          /* a key while SEL is held; 1 = it did something else than play */
{
    if (MIX_KEYS >> k & 1u) mute_key(k);
    else if (BKEY[k] >= 0 && BKEY[k] < NTRK) trk_go(BKEY[k]);
    else if (k == TAP_KEY) tap_tempo();
    else return 0;
    return 1;
}

/* ---- MIDI while drawing (LCD_IDLE) */
static uint32_t idle_ok;
static void clock_out_poll(void);
static void app_idle(void) { if (idle_ok) { midi_poll(1); clock_out_poll(); } }
