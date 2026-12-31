/* app_loop.inc - the steps of the main loop (app_main in n434.c calls them in this order) */
static uint8_t held[27];                                /* per key: the note that sounds, or 0x80 = nothing to let go of */
static uint8_t held_ch[27];                             /* and on which MIDI channel it went out (MULTI) */
static void panel_note(uint32_t k, uint32_t on, uint32_t vel)   /* one of our own keys: loop_keys() has done scale and transpose */
{
    nm_raw = 1;
    if (!midi_multi) key_note(on, held[k], vel);
    else {                                               /* MULTI: on the channel of the track, and without the pedal from outside */
        if (on) held_ch[k] = (uint8_t)midi_out_ch();
        midi_send((on ? 0x90u : 0x80u) | held_ch[k], held[k], on ? vel : 0u);
        midi_note_tr(on, held[k], vel);
    }
    nm_raw = 0;
}

static int pads_on(void) { return ((sec == S_PERF && sec_page[S_PERF] == PG_PADS) || sec == S_LIVE) && !meet && !saving; }   /* the upper row is PADS here */

static void loop_keys(uint32_t keys, uint32_t down, uint32_t up)   /* keys: F3..G5 (bit 0..26), shifted by the octave */
{
    uint32_t k;
    roll_poll(keys);
    for (k = 0; k < 27u; k++) {
        if (roll_grid()) {                                  /* ROLL: the keys draw (a note from before this page just goes off) */
            if (down >> k & 1u) held[k] = 0x80;
            if (up >> k & 1u && !(held[k] & 0x80)) panel_note(k, 0, 0);
            roll_key(k, keys, down, up);
            continue;
        }
        if (sec == S_TMIX && down >> k & 1u && mix_key(k)) { g_wait &= ~(1u << k); held[k] = 0x80; continue; }
        if (pads_on() && BKEY[k] >= 0) {   /* PADS: upper key = live button */
            if (down >> k & 1u) { pad_press(BKEY[k], 1); held[k] = 0x80; }
            if (up >> k & 1u) {
                pad_press(BKEY[k], 0);
                if (!(held[k] & 0x80)) panel_note(k, 0, 0);   /* (a note from before this page goes off as well) */
                held[k] = 0x80;
            }
            continue;
        }
        int drumkeys = (sec == S_RHY && sec_page[S_RHY] >= 2 && !meet && !saving) || (trk == TRK_DRUMS && !rc_on);   /* TONE and track DRUMS: keys = drums */
        if (down >> k & 1u && sec == S_GRID && !meet && !saving) {   /* GRID: first see whether the key really stays pressed */
            g_wait |= 1u << k; g_t0[k] = fm1_ms; held[k] = 0x80;
            continue;
        }
        if ((g_wait >> k & 1u) && !(keys >> k & 1u)) g_wait &= ~(1u << k);   /* (a flash: ghost key, do nothing) */
        if ((g_wait >> k & 1u) && fm1_ms - g_t0[k] >= 25u) {               /* pressed for 25 ms: it counts */
            g_wait &= ~(1u << k);
            if (sec != S_GRID || meet || saving) continue;
            if (WKEY[k] >= 0) { g_wpend |= 1u << k; g_whold = (int32_t)k; g_wlocked = 0; g_lockl = -1; }   /* step: on/off when let go, or held + knob = p-lock */
            else if (g_hk < 0) {                                /* upper key i = row i on the screen: hold */
                int32_t rows[17], n = grid_rows(rows), top = 0, sel = 0, i;
                for (i = 0; i < n; i++) if (rows[i] == g_sel()) sel = i;
                if (sel >= 8) top = sel - 7;
                if (BKEY[k] < 8 && top + BKEY[k] < n) { g_hk = (int32_t)k; g_hfrom = g_hto = rows[top + BKEY[k]]; g_hturn = 0; g_euk = -1; g_ht0 = (int32_t)fm1_ms; }
            }
            held[k] = 0x80; dirty |= D_COLS;
            continue;
        }
        if (down >> k & 1u) {
            held[k] = (uint8_t)(53 + (int32_t)k + 12 * octave);
            if (drumkeys) {
                ev_put(EV_DRUM, held[k], (uint32_t)velocity);
                if (held[k] >= N434_DRUM_LO && held[k] < N434_DRUM_LO + N434_DRUM_N) {
                    rtone = held[k] - N434_DRUM_LO; active = -1; dirty |= D_TITLE | D_COLS;
                }
                held[k] |= 0x80;                                 /* (letting go does nothing) */
            } else {
                int32_t nt = trk == TRK_DRUMS ? (int32_t)held[k] : note_map((int32_t)held[k]);   /* PERFORM: scale (COLNDI: each note a Colundi step) and transpose */
                if (nt < 0 || nt > 127) held[k] = 0x80;
                else { held[k] = (uint8_t)nt; panel_note(k, 1, (uint32_t)velocity); }
            }
        }
        if (up >> k & 1u && (g_wpend >> k & 1u)) {          /* lower key up: no knob turned = step on/off */
            g_wpend &= ~(1u << k);
            if (sec == S_GRID && !meet && !saving && !((int32_t)k == g_whold && g_wlocked)) grid_toggle(WKEY[k]);
            if ((int32_t)k == g_whold) { g_whold = -1; g_lockl = -1; dirty |= D_TITLE; }
            dirty |= D_COLS;
        }
        if (up >> k & 1u && (int32_t)k == g_hk) {            /* upper key up: not turned = mute, turned = move */
            int32_t f = g_hfrom, to = g_hto;
            g_hk = -1; dirty |= D_TITLE | D_COLS;
            if (sec == S_GRID && !meet && !saving) {
                if (!g_hturn && !g_part() && (int32_t)fm1_ms - g_ht0 >= 500) solo_toggle(f);   /* held long, not turned: solo */
                else if (!g_hturn && !g_part()) {
                    int32_t on = !g_muted(f);
                    if (on) g_mute[f >> 5] |= 1u << (f & 31); else g_mute[f >> 5] &= ~(1u << (f & 31));
                    ev_put(EV_MUTE, (uint32_t)f, (uint32_t)on);
                } else if (to != f) {
                    int32_t merge = grid_cell_any(to);           /* (merge: the existing row keeps its mute) */
                    if (grid_cell_any(f) && !grid_own()) continue;
                    if (grid_cell_any(f)) {                      /* (an empty row: only the choice moves) */
                        ev_put(EV_GRIDMOVE, (uint32_t)f, (uint32_t)to);
                    }
                    if (g_muted(f)) {                            /* muted stays muted, on the new instrument */
                        g_mute[f >> 5] &= ~(1u << (f & 31)); ev_put(EV_MUTE, (uint32_t)f, 0);
                        if (!merge) { g_mute[to >> 5] |= 1u << (to & 31); ev_put(EV_MUTE, (uint32_t)to, 1); }
                    }
                    if (g_part()) { if (a_note == f) a_note = to; } else if (g_note == f) g_note = to;
                }
            }
        }
        if (up >> k & 1u && !(held[k] & 0x80)) panel_note(k, 0, 0);
    }
}

static void monitor(void)                              /* the last page of GLO, after SETTINGS */
{
    meet = 1; active = -1; title_msg[0] = 0;
    cv_begin(240, 64, K_PANEL); cv_blit(0, 76); cv_blit(0, 140); ut_c(120, 24, "MEASURING...", K_BLUE, K_PANEL, 1); cv_blit(0, 108);
    draw_title();
    run_bench();
    dirty |= D_TITLE | D_COLS;
}
static void loop_buttons(void)                         /* buttons: play, sections, store */
{
    uint32_t rel, b, k;
    /* buttons: play */
    b = ask_buttons(fm1_input_edges(&rel));
    if (sec == S_TMIX) b &= 1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP | 1u << BTN_ARP | 1u << BTN_PLAY | 1u << BTN_SEL;   /* MIX open: only the play buttons */
    if (live) b = live_buttons(b, rel);
    if (roll_grid()) {                                  /* ROLL: OCT scrolls the view */
        if (b & (1u << BTN_OCT_DOWN)) roll_oct(-1);
        if (b & (1u << BTN_OCT_UP)) roll_oct(1);
        b &= ~(1u << BTN_OCT_DOWN | 1u << BTN_OCT_UP);
    }
    if (b & (1u << BTN_OCT_DOWN) && octave > -3) { octave--; dirty |= D_FOOT; }
    if (b & (1u << BTN_OCT_UP) && octave < 3) { octave++; dirty |= D_FOOT; }
    {   /* ARP: short = arpeggiator on/off, long (0.5 s) = to the ARPEGGIO page */
        static uint32_t arp_t0; static int arp_down;
        if (b & (1u << BTN_ARP)) { arp_down = 1; arp_t0 = fm1_ms; }
        if (arp_down && !(rel & (1u << BTN_ARP)) && fm1_ms - arp_t0 >= 500u) {
            arp_down = 0; if (!no_drums()) { go_sec(S_ARP); sec_page[S_ARP] = 0; }
        }
        if (rel & (1u << BTN_ARP) && arp_down) { arp_down = 0; if (!no_drums()) { pset(P_ARP_SW, !ui.v[P_ARP_SW]); dirty |= D_FOOT; } }
    }
    {   /* PLAY: short (when let go) = start / stop, on SONG from the chosen line; held (0.5 s) = HOLD */
        static uint32_t p_t0; static int p_down;
        if (b & (1u << BTN_PLAY)) { p_down = 1; p_t0 = fm1_ms; }
        if (live) p_down = 0;
        if (p_down && !(rel & (1u << BTN_PLAY)) && fm1_ms - p_t0 >= 500u) { p_down = 0; if (!no_drums()) { hold = !hold; ev_trk(syn, EV_HOLD, (uint32_t)hold, 0); dirty |= D_FOOT; } }
        if (p_down && rel & (1u << BTN_PLAY)) {
            p_down = 0;
            if (rc_on) { ev_put(EV_RECSTOP, 0, 0); ev_put(EV_RSTOP, 0, 0); rc_on = 0; dirty |= D_TITLE | D_COLS; }   /* recording: all stops */
            else if (sec == S_SONG && sec_page[S_SONG] < 2 && !meet && !saving && !pl.song_on) song_play();
            else ev_put(EV_RTOG, 0, 0);
        }
    }
    if (b & (1u << BTN_FX) && !no_drums()) go_grp(GRP(GRP_FX));               /* (Chord Memory: page ARP + CHORD) */
    if (b & (1u << BTN_REC)) {
        if (sec == S_REC && !meet && !saving) {              /* RECORD: start / stop the recording; the music goes on */
            if (!rc_on) { ev_put(EV_REC, rc_part == 2 ? 4u : (uint32_t)(rc_part | rc_mode << 1), (uint32_t)rc_len); rc_on = 1; }
            else { ev_put(EV_RECSTOP, 1, 0); rc_on = 0; }
            dirty |= D_TITLE | D_COLS;
        } else {                                            /* from any other page: to RECORD, for the chosen track */
            rc_part = trk == TRK_DRUMS || sec == S_RHY || (sec == S_GRID && !g_part()) ? 0 : sec == S_GRID ? 1 : 2;
            go_sec(S_REC);
        }
    }
    if (sec == S_REC && rc_on && rc_mode == 1 && rc_part < 2 && !meet) {    /* step input: ENV TIE, LFO REST, EDIT TO TOP, GLO BACK */
        static const uint8_t BB[4] = { BTN_ENV, BTN_LFO, BTN_EDIT, BTN_GLO };
        for (k = 0; k < 4u; k++) if (b & (1u << BB[k])) { ev_put(EV_RECBTN, k, 0); b &= ~(1u << BB[k]); dirty |= D_TITLE; }
    }
    /* buttons: sections */
    {   /* HOME: short = always HOME; held (0.4 s) on an edited sound = COMPARE: the stored one as long as you hold it */
        static uint32_t h_t0; static int h_down, h_cmp;
        if (b & (1u << BTN_HOME)) { h_down = 1; h_t0 = fm1_ms; }
        if (h_down && !h_cmp && edited && trk != TRK_DRUMS && !(rel & (1u << BTN_HOME)) && fm1_ms - h_t0 >= 400u) {
            int32_t cst; uint32_t t = fm1_ms;
            slot_patch(slot, &tmp_patch, &cst);
            tmp_patch.v[P_TEMPO] = ui.v[P_TEMPO];                             /* (the tempo stays) */
            while (xfer_busy && fm1_ms - t < 100u) platform_poll();
            xfer_patch = tmp_patch; xfer_busy = 1; ev_trk(syn, EV_CMP, 1, 0); h_cmp = 1;
        }
        if (h_cmp && b & (1u << BTN_SAVE)) {              /* COMPARE, and SAVE: the edits go, this is the sound again */
            b &= ~(1u << BTN_SAVE); h_cmp = 0; h_down = 0;
            slot_reset();
        }
        if (h_cmp) { put(title_msg, (fm1_ms - h_t0) / 1500u & 1u ? "SAVE = UNDO EDITS" : "COMPARE (SAVED)"); title_msg_t = fm1_ms; dirty |= D_TITLE; }
        if (rel & (1u << BTN_HOME) && h_down) {
            h_down = 0;
            if (h_cmp) { ev_trk(syn, EV_CMP, 0, 0); h_cmp = 0; title_msg[0] = 0; dirty |= D_TITLE; }
            else if (saving == 4 && sec != S_HOME) go_sec(sec);
            else if (saving && sec == S_HOME) { int32_t p = sec_page[S_HOME]; go_sec(S_HOME); sec_page[S_HOME] = p; }   /* CANCEL: back to the page you were on */
            else { if (live && sec == S_LIVE) lf_off(); go_sec(live ? S_LIVE : S_HOME); sec_page[S_HOME] = sec_page[S_LIVE] = 0; }   /* (LIVE: FILTER off, so you never get stuck in a dull sound) */
        }
    }
    {   /* GLO: short = PERFORM (SELECT: PADS), again = SOLO + GLIDE and SETTINGS; held (0.5 s) = LIVE on / off */
        static uint32_t glo_t0; static int glo_down;
        if (b & (1u << BTN_GLO)) { glo_down = 1; glo_t0 = fm1_ms; }
        if (glo_down && rel & (1u << BTN_GLO)) {
            glo_down = 0;
            go_grp(GRP(GRP_GLO));
            if (sec == S_PERF) sec_page[S_PERF] = PG_PERFORM;
            else if (trk == TRK_DRUMS) sec_page[S_COMMON] = 2;      /* (DRUMS: only SETTINGS) */
        }
        if (glo_down && fm1_ms - glo_t0 >= 500u) {
            glo_down = 0;
            if (live) live_stop(); else live_on();
        }
    }
    if (trk == TRK_DRUMS) {                                      /* DRUMS: EDIT = the tones of the drum kit, SEQ without ARPEGGIO */
        if (b & (1u << BTN_EDIT)) { int32_t p = sec == S_RHY && sec_page[S_RHY] == 2 && !meet ? 3 : 2; go_sec(S_RHY); sec_page[S_RHY] = p; }
        if (b & (1u << BTN_ENV | 1u << BTN_LFO)) no_drums();
    } else {
        if (b & (1u << BTN_EDIT)) go_grp(GRP(GRP_EDIT));
        if (b & (1u << BTN_ENV)) go_grp(GRP(GRP_ENV));
        if (b & (1u << BTN_LFO)) go_grp(GRP(GRP_LFO));
    }
    {   /* SEQ: short = the next page of SEQ, held (0.5 s) = SONG, from anywhere */
        static uint32_t seq_t0; static int seq_down;
        if (b & (1u << BTN_SEQ)) { seq_down = 1; seq_t0 = fm1_ms; }
        if (seq_down && rel & (1u << BTN_SEQ)) { seq_down = 0; if (trk == TRK_DRUMS) go_grp(GRP(GRP_SEQ_D)); else go_grp(GRP(GRP_SEQ)); }
        if (seq_down && fm1_ms - seq_t0 >= 500u) { seq_down = 0; sec_page[S_SONG] = 0; go_sec(S_SONG); }
    }
    static uint32_t sel_t0; static int sel_down;     /* SEL: short = next track, held (0.3 s) = MIX until you let go */
    if (b & (1u << BTN_SEL) && !saving) { sel_down = 1; sel_t0 = fm1_ms; }
    if (sel_down && rel & (1u << BTN_SEL)) {
        if (mix_back >= 0) mix_close();
        else trk_next();
        sel_down = 0;
    }
    if (sel_down && mix_back < 0 && !saving && fm1_ms - sel_t0 >= 300u) mix_open();

    {   /* SAVE held (0.5 s), on any page: the SETUP screen, to write or load everything at once */
        static uint32_t sv_t0; static int sv_down;
        if (b & (1u << BTN_SAVE)) { sv_down = !saving; sv_t0 = fm1_ms; }
        if (sv_down && rel & (1u << BTN_SAVE)) sv_down = 0;
        if (sv_down && fm1_ms - sv_t0 >= 500u) {
            sv_down = 0;
            if (rc_on) { put(title_msg, "STOP FIRST (REC)"); title_msg_t = fm1_ms; dirty |= D_TITLE; }
            else if (saving != 4) su_open();
        }
    }
    if (b & (1u << BTN_SAVE) && (saving == 3 || (!saving && !meet && (sec == S_GRID || (sec == S_REC && rc_part < 2))))) {   /* store a style */
        if (saving == 3) do_save_style();
        else if (rc_on) { put(title_msg, "STOP FIRST (REC)"); title_msg_t = fm1_ms; dirty |= D_TITLE; }
        else if (sv_open(sec == S_GRID ? g_part() : rc_part)) { saving = 3; active = -1; title_msg[0] = 0; dirty |= D_TITLE | D_COLS; }
        b &= ~(1u << BTN_SAVE);
    }
    if (b & (1u << BTN_SAVE) && (saving == 4 || (!saving && !meet && ((sec == S_HOME && sec_page[S_HOME] > 0) || sec == S_ROLL || sec == S_SONG || (sec == S_REC && rc_part == 2))))) {   /* SEND, TRACKS, ROLL, SONG: store a SETUP */
        if (saving == 4) do_save_setup();
        else if (rc_on) { put(title_msg, "STOP FIRST (REC)"); title_msg_t = fm1_ms; dirty |= D_TITLE; }
        else su_open();
        b &= ~(1u << BTN_SAVE);
    }
    if (b & (1u << BTN_SAVE) && (saving == 2 || (!saving && (sec == S_RHY || trk == TRK_DRUMS) && !meet))) {   /* store a drum kit */
        if (!saving) { saving = 2; active = -1; title_msg[0] = 0; save_set = rset < 2 ? rset : 0; dirty |= D_TITLE | D_COLS; }
        else do_save_set();
        b &= ~(1u << BTN_SAVE);
    }
    if (b & (1u << BTN_SAVE)) {
        if (!saving) {                              /* to WRITE: target = this place, or the first empty one */
            saving = 1; meet = 0; active = -1; title_msg[0] = 0;
            if (IS_USER(slot)) save_to = slot;
            else { int32_t u; save_to = NPRE; for (u = 0; u < NUSER; u++) if (!user_at(u)->used) { save_to = NPRE + u; break; } }
            dirty |= D_HEAD | D_TITLE | D_COLS;
        } else do_save();
    }
}

static void loop_encoders(void)                        /* the knobs */
{
    uint32_t k;
    int32_t e;
    if (sec == S_GRID && !meet && !saving && (g_whold >= 0 || g_hk >= 0)) {   /* GRID, key held: the upper knobs */
        if ((e = fm1_enc_take(ENC_PRESETS)) != 0) { knob_speed(ENC_PRESETS, e); grid_hold_enc(0, e); }
        if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) { knob_speed(ENC_ALGORITHM, e); grid_hold_enc(1, e); }
        if ((e = fm1_enc_take(ENC_SELECT)) != 0) { knob_speed(ENC_SELECT, e); grid_hold_enc(2, e); }
    }
    if (r_hold >= 0 && roll_grid() && (e = fm1_enc_take(ENC_PRESETS)) != 0) { knob_speed(ENC_PRESETS, e); roll_chance(e); }   /* ROLL, step held */
    if (!pads_on() && !ck_pads && (pad_down[0] || pad_down[1] || pad_down[6] || pad_down[8] || pad_down[9])) pads_release_all();
    if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {
        int32_t st;
        knob_speed(ENC_PRESETS, e);
        st = KN_FAST ? (e > 0 ? 8 : -8) : e;               /* turned very fast: a row of 8 */
        if (saving == 3) { int32_t n = OV_N(sv_kind); sv_to = (sv_to + st % n + n) % n; dirty |= D_COLS; }
        else if (saving == 4) { su_to = ((su_to + e) % (int32_t)NLOAD + (int32_t)NLOAD) % (int32_t)NLOAD; dirty |= D_COLS; }
        else if (saving == 2) { save_set = !save_set; dirty |= D_COLS; }
        else if (saving == 5) ;                          /* (LOAD?: nothing to choose) */
        else if (saving) { save_to = NPRE + ((save_to - NPRE + st) % NUSER + NUSER) % NUSER; dirty |= D_HEAD | D_COLS; }
        else if (live_page()) live_pick(e);
        else if (live && trk == TRK_DRUMS) live_kit(e);
        else if (trk == TRK_DRUMS) { rstyle = ((rstyle + st) % N434_NRHY + N434_NRHY) % N434_NRHY; send_rhy(); settings_dirty = 1; title_msg[0] = 0; dirty |= D_ALL; }   /* DRUMS: the rhythm */
        else turn_slot(slot + st);
    }
    if ((e = fm1_enc_take(ENC_SELECT)) != 0 && !saving && (!meet || sec == S_COMMON)) {   /* page within the section */
        int32_t n = sec_count();
        if (sec == S_COMMON && !meet && (e > 0 ? n == 1 || sec_page[sec] == n - 1 : n == 1 || sec_page[sec] == 0)) { monitor(); e = 0; }   /* MONITOR is behind the last one */
        else if (meet) { meet = 0; if (n > 1) sec_page[sec] = e > 0 ? 0 : n - 1; n = 1; }
        if (e == 0) n = 1;
        if (n > 1) sec_page[sec] = (sec_page[sec] + (e > 0 ? 1 : -1) + n) % n;
        active = -1; title_msg[0] = 0; dirty |= D_TITLE | D_COLS;
        roll_drop();
        if (sec == S_GRID) { g_page = 0; g_hk = -1; g_whold = -1; g_wpend = 0; }   /* GRID / GRID ARP */
    }
    if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) { knob_speed(ENC_ALGORITHM, e); turn(P_TEMPO, e); dirty |= D_HEAD | D_COLS; }   /* tempo, everywhere */
    if (saving == 3 && (e = fm1_enc_take(ENC_KNOB1)) != 0) { sv_src = e > 0; dirty |= D_COLS; }   /* this pattern / BUILT-IN */
    if (saving == 3 && (e = fm1_enc_take(ENC_KNOB2)) != 0) { sv_act += e > 0 ? 1 : -1; sv_act = sv_act < 0 ? 0 : sv_act > 2 ? 2 : sv_act; if (sv_act == 2) sv_away(); dirty |= D_COLS; }   /* COPY / SWAP / MOVE */
    if (saving == 4 && (e = fm1_enc_take(ENC_KNOB4)) != 0) { ask_k4 = fm1_ms; k4_rest = 1; if (e > 0) su_load(su_to); else nx_off(); }   /* the SETUP screen: load it instead */
    else if (saving == 5 && (e = fm1_enc_take(ENC_KNOB4)) != 0) ask_turn(e);
    if (k4_rest && fm1_ms - ask_k4 >= 400u) k4_rest = 0;
    if (k4_rest && fm1_enc_take(ENC_KNOB4) != 0) ask_k4 = fm1_ms;   /* (the rest of the turn that loaded doesn't move a knob of the page behind it) */
    for (k = 0; k < 4u; k++)
        if ((e = fm1_enc_take(ENC_KNOB1 + k)) != 0 && !meet && !saving) {
            int32_t id = cur_page()->p[k], prev_act = active;
            knob_speed(ENC_KNOB1 + (int32_t)k, e);
            turn(id, e);
            if (keep_msg == 2 && title_msg[0] == 'F' && ui.v[P_INSFX_SW]) title_msg_t = fm1_ms;   /* FX NOW ON: 4 s from the last tick, gone when you turn it off */
            else {
                if (title_msg[0] && keep_msg != 1) { title_msg[0] = 0; dirty |= D_TITLE; }   /* WRITTEN TO isn't true any more */
                keep_msg = 0;
            }
            if (id == P_OSC_SW) dirty |= D_TITLE;
            active = (int32_t)k; lv_knob = fm1_ms;
            dirty |= 4u << k;
            if (prev_act >= 0 && prev_act != (int32_t)k) dirty |= 4u << prev_act;
            if (id == OSC1_WAVE || id == OSC2_WAVE || id == P_CHORD_SW) dirty |= D_COLS;
            if (sec == S_LIVE) dirty |= D_COLS | D_TITLE;
            if (sec == S_ARP) dirty |= D_TITLE;                    /* (chord name in the title) */
            if (sec == S_FX) dirty |= D_COLS | D_TITLE;            /* type or on/off: names and title change along */
            if (id == SP_RCPART) dirty |= D_COLS | D_TITLE;
            if (sec == S_GRID || sec == S_ROLL) dirty |= D_COLS | D_TITLE;   /* (instrument in the title) */
            if (id == SP_VOICES || id == P_CHORD_SW) dirty |= D_FOOT;
            if (rhy_page()) dirty |= D_TITLE | (id == SP_RSET ? D_COLS : 0) | (trk == TRK_DRUMS ? D_HEAD : 0);   /* (DRUMS: rhythm and drum kit are at the top) */
        }
}

static void loop_settings(void)
{
    /* SETTINGS changed and the page left: store now (the sound drops out for a moment) */
    if (settings_dirty && !rhy_run && !live && (meet || saving || (cur_page() != &PAGES[SECS[S_COMMON].first + 2] && !rhy_page() && sec != S_PERF && sec != S_GRID && sec != S_TMIX && !(sec == S_SONG && sec_page[S_SONG] == 2)))) {
        all_off_ev();
        settings_store();
    }
    {   /* another place, track or volume: store at a quiet moment (nothing turned for 5 s, no key, nothing sounds) */
        static uint32_t seen, t_seen;
        uint32_t sig = trk_sig();
        int32_t i, quiet = !live && !others_run(-1) && !hold && !fm1_in.notes && !saving && !rc_on;
        if (sig != seen) { seen = sig; t_seen = fm1_ms; }
        for (i = 0; quiet && i < N434FX_MAX_VOICES; i++) if (pl.pool.voice[i].active) quiet = 0;
        if (sig != trk_stored && quiet && fm1_ms - t_seen > 5000u) settings_store();
    }
}

static void loop_leds_buttons(void)                    /* lights of the buttons */
{
    fm1_led_key(BTN_ARP, trk != TRK_DRUMS && ui.v[P_ARP_SW] != 0);
    fm1_led_key(BTN_PLAY, rhy_run && ((rhy_beat - 1u) & 3u) < 2u);   /* the music runs: blinks on the beat */
    fm1_led_key(BTN_FX, in_grp(GRP(GRP_FX)) && !meet);
    fm1_led_key(BTN_HOME, sec == S_HOME && !meet);
    fm1_led_key(BTN_EDIT, in_grp(GRP(GRP_EDIT)) && !meet);
    fm1_led_key(BTN_ENV, in_grp(GRP(GRP_ENV)) && !meet);
    fm1_led_key(BTN_LFO, in_grp(GRP(GRP_LFO)) && !meet);
    fm1_led_key(BTN_SEQ, in_grp(GRP(GRP_SEQ)) && !meet);
    fm1_led_key(BTN_GLO, in_grp(GRP(GRP_GLO)) || meet || live);
    fm1_led_key(BTN_SEL, sec == S_TMIX);
    fm1_led_key(BTN_SAVE, saving || (((trk != TRK_DRUMS && snd_open()) || (sets_edited && (sec == S_RHY || trk == TRK_DRUMS)) || (r_edited && (sec == S_ROLL || sec == S_SONG || (sec == S_REC && rc_part == 2)))) && (fm1_ms / 500u & 1u)));   /* blinks: edited */
    if (ask_on() && !ASK_SCREEN(ask)) fm1_led_key(BTN_SAVE, fm1_ms / 150u & 1u);     /* (the question: SAVE = YES) */
    if (rc_on) fm1_led_key(BTN_REC, (fm1_ms / 150u) & 1u);      /* recording: blink fast */
    else fm1_led_key(BTN_REC, live && pl.loop);                 /* (LIVE: LOOP) */
}

static void loop_watch(void)                           /* what changes outside the controls: draw again */
{
    {   /* what the audio side changes: recording, waiting rhythm, tempo of the master */
        static int32_t rec_seen = -1, mode_seen = -1; static const void *next_seen; static uint32_t bpm_seen;
        int32_t m = pl.rec.mode, v = m == REC_COUNT ? (pl.rec.count + 95) / 96 : m == REC_REAL ? (pl.rec.roll ? pl.rstep / 4 : pl.rec.step) : m == REC_STEP ? pl.rec.cursor : -1;
        uint32_t bpm = clock_midi && clk_ext() ? clock_bpm10() : 0u;
        if (sec == S_REC && (v != rec_seen || m != mode_seen)) { dirty |= D_TITLE | (m != mode_seen ? D_COLS : 0); rec_seen = v; mode_seen = m; }
        if ((const void *)pl.rhy.next != next_seen) { next_seen = pl.rhy.next; if (rhy_page()) dirty |= D_TITLE; if (sec == S_PERF) dirty |= D_COLS; }
        if (bpm != bpm_seen) { bpm_seen = bpm; dirty |= D_HEAD; }
        if (sec == S_ROLL || (sec == S_REC && rc_part == 2)) roll_watch();
        if (sec == S_GRID) { static int32_t play_seen = -2; int32_t ps = grid_play_step(); if (ps != play_seen) { play_seen = ps; dirty |= D_COLS; } }
        if (sec == S_GRID) {                                 /* the pattern changed (the audio side does it): draw again */
            static uint32_t sum_seen; const N434ArpStyle *st = grid_style(); uint32_t h = st->nrows * 2654435761u + st->length, i, j;
            for (i = 0; i < st->nrows && i < 16u; i++) { h = h * 31u + st->orig[i]; for (j = 0; j < 32u; j++) h = h * 33u + st->grid[i][j]; }
            h ^= (uint32_t)(uintptr_t)st;
            if (h != sum_seen) { sum_seen = h; dirty |= D_COLS | D_TITLE; }
        }
    }
    nx_poll();
    live_poll();
    ck_poll();
    song_watch();
    ask_poll();
    { static uint32_t busy_seen; uint32_t m = 0; int32_t k; for (k = 0; k < NTRK; k++) if (trk_runs(k)) m |= 1u << k; if (m != busy_seen) { busy_seen = m; dirty |= D_HEAD; } }   /* which tracks run */
    if (trk == TRK_DRUMS) { static int32_t rhy_seen = -1; int32_t v = rstyle << 3 | rset; if (v != rhy_seen) { rhy_seen = v; dirty |= D_HEAD; } }   /* (the rhythm through PADS or a song too) */
    { static uint32_t run_drawn; if (rhy_run != run_drawn) { run_drawn = rhy_run; dirty |= D_FOOT | D_HEAD; } }
    { static uint32_t hint_seen; uint32_t h = hold_hint_frame() + 8u * hint_frame(); if (h != hint_seen) { hint_seen = h; dirty |= D_TITLE; } }   /* hint when holding */
    if (title_msg[0] && fm1_ms - title_msg_t > (keep_msg == 2 && title_msg[0] == 'F' ? 4000u : 2000u)) { title_msg[0] = 0; keep_msg = 0; dirty |= D_TITLE; }   /* a message: 2 s; FX NOW ON 4 s, you are looking at the knob */
}

static void loop_leds_keys(uint32_t keys)              /* lights of the keys and the octave */
{
    uint32_t k;
    fm1_led_key(BTN_OCT_DOWN, octave < 0);
    fm1_led_key(BTN_OCT_UP, octave > 0);
    if (pads_on()) {                                        /* PADS and LIVE: the upper keys show what is on */
        for (k = 0; k < 27u; k++) { fm1_led_key(KEY_LED(k), BKEY[k] >= 0 ? pad_lit(BKEY[k]) : (int)(keys >> k & 1u)); fm1_led_key_glow(KEY_LED(k), BKEY[k] >= 0); }
    } else if (roll_grid()) { fm1_led_key(BTN_OCT_DOWN, 0); fm1_led_key(BTN_OCT_UP, 0); roll_leds();
    } else if (sec == S_GRID && !meet && !saving) {                 /* GRID: the keys show the pattern, with a running light */
        int32_t play = grid_play_step();
        for (k = 0; k < 27u; k++) {
            int32_t wk = WKEY[k], step = g_page * 16 + wk;
            if (wk >= 0) {
                int32_t rows[17], n = grid_rows(rows), i, any = 0;
                for (i = 0; i < n && !any; i++) if (rows[i] != g_sel() && grid_cell(rows[i], step)) any = 1;
                fm1_led_key(KEY_LED(k), step == play ? !grid_cell(g_sel(), step) : grid_cell(g_sel(), step) != 0);
                fm1_led_key_glow(KEY_LED(k), any);       /* dim: another instrument hits on this step */
            } else {
                int32_t rows[17], n = grid_rows(rows), top = 0, sel = 0, i, bi = BKEY[k];
                for (i = 0; i < n; i++) if (rows[i] == g_sel()) sel = i;
                if (sel >= 8) top = sel - 7;
                fm1_led_key(KEY_LED(k), bi < 8 && top + bi < n && g_muted(rows[top + bi]));
            }
        }
    } else if (sec == S_TMIX) {                             /* MIX: F G A B are lit when the track can be heard */
        for (k = 0; k < 27u; k++) {
            int pick = BKEY[k] >= 0 && BKEY[k] < NTRK;       /* the first four of the upper row: the chosen track is lit */
            fm1_led_key(KEY_LED(k), MIX_KEYS >> k & 1u ? !trk_mute[k / 2u] : pick ? BKEY[k] == trk : (int)(keys >> k & 1u));
            fm1_led_key_glow(KEY_LED(k), (MIX_KEYS >> k & 1u) || pick || k == TAP_KEY);
        }
    } else for (k = 0; k < 27u; k++) { fm1_led_key(KEY_LED(k), keys >> k & 1u); fm1_led_key_glow(KEY_LED(k), 0); }
}

static void loop_draw(void)                            /* screen: only what changed */
{
    static uint32_t t_cpu, t_peak;
    uint32_t k;
    idle_ok = 1;
    if (dirty & D_HEAD) draw_header();
    if (dirty & D_TITLE) draw_title();
    if (dirty & D_COLS) {
        if (saving == 3) draw_save_style();
        else if (saving == 4) draw_save_setup();
        else if (saving == 2) draw_save_set();
        else if (saving == 5) draw_ask_load();
        else if (saving) draw_save();
        else if (meet) draw_meet();
        else if (sec == S_GRID) draw_grid();
        else if (roll_grid()) draw_roll();
        else if (sec == S_PERF && sec_page[S_PERF] == PG_PADS) draw_pads();
        else if (sec == S_LIVE) draw_live();
        else if (sec == S_SONG && sec_page[S_SONG] == 2) draw_set();
        else if (sec == S_SONG) draw_song();
        else for (k = 0; k < 4u; k++) if (dirty & (4u << k)) draw_col((int32_t)k);
    }
    meter_poll();
    if (fm1_ms - t_cpu > 250u) { t_cpu = fm1_ms; dirty |= D_FOOT; }
    if (dirty & D_FOOT) draw_footer();
    dirty = 0;
    { static uint32_t t_prof; if (fm1_ms - t_prof > 1000u) { t_prof = fm1_ms; prof_update(); if (meet) draw_meet(); } prof_on = (uint32_t)meet; }
    if (fm1_ms - t_peak > 3000u) { t_peak = fm1_ms; cpu_peak = cpu_last; }   /* the peak of the last ~3 s */
    idle_ok = 0;
}
