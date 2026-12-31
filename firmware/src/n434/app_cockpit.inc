/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - the live cockpit: what the FM-1 plays and how its knobs stand, for n434-cockpit.html over USB, and the controls of that page. The messages are as in app_edit.inc.
 * Part of n434.c (included there in its place; doesn't compile on its own). Nothing is stored in here.
 *
 * The page asks STATE some 20 times a second. An answer stays under 192 bytes (SXQ in usb.c), so that the main loop never waits for USB. When no STATE comes
 * for CK_GONE ms (cable out, page closed) the pads that the page holds are let go, and the meters stop.
 * seq = another number for each new action, 1..127: the same one again is the same action, asked again after a lost answer: it does nothing
 * and gets the same rc. An answer says what it belongs to, so that a late one is never taken for the next.
 *
 *   31 STATE screen           -> 31, protocol (1), flags, trk (3 = DRUMS), tempo x 10 (2), 4 x volume, MUTE (bit per track), which tracks run (bit per track),
 *                                4 x meter (0..14), FILTER + 64 (2), RESO, THROW (bit per track), FEEL, AMOUNT, HUMAN, 4 x LATE, pads that are on (2 x 7 bits),
 *                                NOW (SETUP + 1, over 20 = a demo, 0 = none), place of NEXT in ORDER + 1 (0 = none), when it comes in (0 not ready, 1 end of the
 *                                song, 2 end of the line, 3 next bar), LOOP (0, 1 line, 2 bar), song (0 none, 1 plays), its line, how often it was round, times, lines,
 *                                sixteenth (127 = silent), rhythm that plays (2), drum kit, 3 x pattern + 1 that plays (0 = none), CPU peak in %, the last seq, place of NOW in ORDER + 1
 *                                screen: 1 = send the screen of the FM-1 too (screen_mirror/README.md), 2 = all of it again, 0 = not
 *   32 MOVE what trk value(2) -> 32, what, trk, value (2), rc   (CK_...: a volume, a knob; always the value itself, so asking twice does no harm)
 *   33 PAD seq pad down       -> 33, seq, rc       (as the upper row on PADS and LIVE)
 *   34 LIVE seq act value     -> 34, seq, rc       (act 0: LIVE on or off; 1: PLAY on or off; 2: NEXT is 0 called off, 1 ready, 2 at the next bar; 3: NEXT is place
 *                                value of ORDER; 4: LOOP 0 off, 1 line, 2 bar).  LIVE on with work that isn't stored: the FM-1 asks on its own screen (flag 16)
 *   35 ORDER                  -> 35, lines of the list, all, all x (SETUP + 1): as LIVE goes through them (app_live.inc) */
enum { CK_LEVEL, CK_MUTE, CK_FILTER, CK_RESO, CK_THROW, CK_FEEL, CK_AMOUNT, CK_HUMAN, CK_LATE, CK_TEMPO };

static void ck_poll(void)                               /* every pass of the main loop: is the page still there? */
{
    uint32_t i;
    if (!ck_pads || ck_on()) return;
    for (i = 0; i < 11u; i++) if (ck_pads >> i & 1u) { ck_pads &= ~(1u << i); pad_press((int32_t)i, 0); }
}
static void ck_seen_on(uint32_t d) { if (sec == S_HOME || sec == S_TMIX || sec == S_LIVE || sec == S_PERF) dirty |= d; }   /* (the other pages don't show it) */

static uint32_t ck_move(uint32_t what, uint32_t k, int32_t v)
{
    if (rc_on || saving) return ED_LOCKED;
    if (k >= NTRK) return ED_BAD;
    switch (what) {
    case CK_LEVEL:
        if (v > 127) return ED_BAD;
        trk_lev[k] = v; ev_put(EV_LEVEL, k, (uint32_t)v); ck_seen_on(D_COLS);
        return ED_OK;
    case CK_MUTE:
        if (v > 1) return ED_BAD;
        if (!trk_mute[k] != !v) mute_key(k * 2u);
        return ED_OK;
    case CK_FILTER: case CK_RESO: case CK_THROW:        /* (only in LIVE, as on the FM-1) */
        if (!live) return ED_LOCKED;
        if (what == CK_FILTER) { if (v > 128) return ED_BAD; lf_cut = v - 64; ev_put(EV_LFX, 0, (uint32_t)v); }
        else if (what == CK_RESO) { if (v > 127) return ED_BAD; lf_reso = v; ev_put(EV_LFX, 1, (uint32_t)v); }
        else { if (k >= N434FX_PARTS) return ED_BAD; ev_put(EV_LFX, 2, k); }
        if (sec == S_LIVE) dirty |= D_COLS | D_TITLE;
        return ED_OK;
    case CK_FEEL: if (v >= N434_NFEEL) return ED_BAD; groove.feel = (uint8_t)v; break;
    case CK_AMOUNT: if (v > 100) return ED_BAD; groove.amount = (uint8_t)v; break;
    case CK_HUMAN: if (v > 10) return ED_BAD; groove.human = (uint8_t)v; break;
    case CK_LATE: if (v > N434_LATE_MAX) return ED_BAD; groove.late[k] = (uint8_t)v; break;
    case CK_TEMPO:
        if (v < n434_params[P_TEMPO].min || v > n434_params[P_TEMPO].max) return ED_BAD;
        if (clock_midi && clk_ext()) return ED_LOCKED;  /* (the MIDI clock sets it) */
        pset(P_TEMPO, v); dirty |= D_HEAD; ck_seen_on(D_COLS);
        return ED_OK;
    default: return ED_BAD;
    }
    groove_send(); settings_dirty = 1; ck_seen_on(D_COLS | D_TITLE);
    return ED_OK;
}
static uint32_t ck_live(uint32_t act, uint32_t v)
{
    uint32_t t = fm1_ms;
    if (rc_on || saving) return ED_LOCKED;
    if (act == 0) {
        if (!v == !live) return ED_OK;
        if (live) { live_stop(); return ED_OK; }
        live_on();
        return live || saving ? ED_OK : ED_BAD;         /* (no SETUPs yet) */
    }
    if (act == 1) {
        if (!rhy_run == !v) return ED_OK;
        if (!v) ev_put(EV_RSTOP, 0, 0); else if (live) live_play(); else ev_put(EV_RTOG, 0, 0);
        while (!rhy_run != !v && fm1_ms - t < 50u) platform_poll();
        return ED_OK;
    }
    if (!live) return ED_LOCKED;
    dirty |= D_COLS | D_TITLE;
    if (act == 2) {
        if (!v) { live_ready(-1); return ED_OK; }
        if (nx_state == NX_TAKEN) { nx_sync(); return ED_OK; }
        if (lv_next < 0 || v > 2u) return ED_BAD;
        if (nx_state != NX_READY || nx_n != lv_ent[lv_next] - 1) return nx_fill(lv_ent[lv_next] - 1, v == 2u ? NX_BAR : NX_END) ? ED_OK : ED_FLASH;
        nx_when(v == 2u ? NX_BAR : NX_END);
        return ED_OK;
    }
    if (act == 3) {
        if ((int32_t)v >= lv_m) return ED_BAD;
        if (nx_state != NX_IDLE && nx_drop()) return ED_OK;   /* (it came in this very moment) */
        lv_adv = 0; lv_next = (int32_t)v; lv_t = fm1_ms;
        return ED_OK;
    }
    if (act == 4) {
        if (v > LP_BAR || (v && !rhy_run)) return ED_BAD;
        ev_put(EV_LOOP, v, 0);
        return ED_OK;
    }
    return ED_BAD;
}
/* as pages_handle: p from cmd on */
static uint32_t cockpit_handle(const uint8_t *p, uint32_t n, uint8_t *o, uint32_t w)
{
    static uint8_t seq, seq_rc;                         /* of the last action */
    const uint32_t cmd = *p++;
    uint32_t i, v;
    n--;
    switch (cmd) {
    case 0x31:
        if (n != 1u) return 0;
        ck_seen = fm1_ms | 1u;
        if (p[0]) { const uint8_t m[6] = { 0xF0, 0x7D, 'F', 'S', p[0] == 2u, 0xF7 }; sm_sysex(m, 6); }
        o[w++] = 1; o[w++] = (uint8_t)pg_flags(); o[w++] = (uint8_t)trk; w += ed_put2(o + w, clock_midi && clk_ext() ? clock_bpm10() : ui.v[P_TEMPO]);
        for (i = 0; i < NTRK; i++) o[w++] = (uint8_t)trk_lev[i];
        for (i = 0, v = 0; i < NTRK; i++) v |= (uint32_t)(trk_mute[i] != 0) << i;
        o[w++] = (uint8_t)v;
        for (i = 0, v = 0; i < NTRK; i++) v |= (uint32_t)(trk_runs((int32_t)i) != 0) << i;
        o[w++] = (uint8_t)v;
        for (i = 0; i < NTRK; i++) o[w++] = mt_now[i];
        w += ed_put2(o + w, (uint32_t)(lf_cut + 64)); o[w++] = (uint8_t)lf_reso;
        for (i = 0, v = 0; i < N434FX_PARTS; i++) v |= (uint32_t)(pl.thr[i] > 0) << i;
        o[w++] = (uint8_t)v;
        o[w++] = groove.feel; o[w++] = groove.amount; o[w++] = groove.human;
        for (i = 0; i < NTRK; i++) o[w++] = groove.late[i];
        for (i = 0, v = 0; i < 11u; i++) v |= (uint32_t)(pad_lit((int32_t)i) != 0) << i;
        w += ed_put2(o + w, v);
        o[w++] = (uint8_t)(live ? lv_now + 1 : 0); o[w++] = (uint8_t)(live ? lv_next + 1 : 0);
        o[w++] = (uint8_t)(live && nx_state == NX_READY ? nx_want : NX_NONE);
        o[w++] = (uint8_t)pl.loop; o[w++] = pl.song_on != 0; o[w++] = (uint8_t)pl.song_pos; o[w++] = (uint8_t)pl.song_pass; o[w++] = (uint8_t)pl.line.times; o[w++] = (uint8_t)sg_count();
        o[w++] = (uint8_t)(pl.rstep & 127); w += ed_put2(o + w, (uint32_t)pl.rstyle); o[w++] = (uint8_t)rset;
        for (i = 0; i < N434FX_PARTS; i++) o[w++] = (uint8_t)((pl.part[i].play < 0 ? -1 : pl.part[i].play) + 1);
        v = cpu_peak * 100u / 5805u; o[w++] = (uint8_t)(v > 127u ? 127u : v);
        o[w++] = seq; o[w++] = (uint8_t)(live ? lv_pos + 1 : 0);
        break;
    case 0x32:
        if (n != 4u) return 0;
        for (i = 0; i < 4u; i++) o[w++] = p[i];
        o[w++] = (uint8_t)ck_move(p[0], p[1], (int32_t)ed_get2(p + 2));
        break;
    case 0x33:
        if (n != 3u || !p[0] || p[1] > 10u || p[2] > 1u) return 0;
        if (p[0] != seq) {
            v = ED_OK;
            if (p[2] && (rc_on || saving)) v = ED_LOCKED;
            else if (p[2] || ck_pads >> p[1] & 1u) {
                if (p[2]) ck_pads |= 1u << p[1]; else ck_pads &= ~(1u << p[1]);
                pad_press(p[1], p[2]);
            }
            seq = p[0]; seq_rc = (uint8_t)v;
        }
        o[w++] = seq; o[w++] = seq_rc;
        break;
    case 0x34:
        if (n != 3u || !p[0]) return 0;
        if (p[0] != seq) { seq_rc = (uint8_t)ck_live(p[1], p[2]); seq = p[0]; }
        o[w++] = seq; o[w++] = seq_rc;
        break;
    case 0x35:
        if (n) return 0;
        if (!live) live_order();
        o[w++] = (uint8_t)lv_l; o[w++] = (uint8_t)lv_m;
        for (i = 0; i < (uint32_t)lv_m; i++) o[w++] = lv_ent[i];
        break;
    default:
        return 0;
    }
    o[w++] = 0xF7;
    return w;
}
