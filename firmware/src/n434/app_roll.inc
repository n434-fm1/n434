/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - ROLL: drawing the pattern of a synth track (lower keys = steps, upper keys 1-8 = pitch).
 * Part of n434.c (included there in its place; doesn't compile on its own). */
#define R_LO 24                                         /* C1 .. C8 */
#define R_HI 108
static int32_t r_note[N434FX_PARTS] = { 36, 60, 60 };   /* per track: the chosen pitch, and the lowest row on screen */
static int32_t r_low[N434FX_PARTS] = { 36, 60, 60 };
static int32_t r_len = 1, r_vel = 100;                  /* for new notes */
static void roll_pat(int32_t k, int32_t p)              /* another pattern of track k on screen; it plays from the next bar (unless a song runs) */
{
    r_pat[k] = p;
    ev_trk(k, EV_ROLLSEL, (uint32_t)p, 0);
}
static uint32_t r_sum[N434FX_PARTS], r_edited;          /* the patterns as they are in the SETUP (fingerprint); bit: changed since */
static uint32_t r_wait, r_t0[27], r_pend;               /* keys: pressed too short so far / pressed steps */
static int32_t r_hold = -1, r_has, r_turned, r_to;      /* held step: is there a note, was it turned, new pitch */
static N434RollNote r_e;                                /* that note */
static int32_t r_snd = -1, r_strk, r_skey;              /* preview: the note, the track, the key (-1: goes off by itself) */
static uint32_t r_st;

static int roll_grid(void) { return sec == S_ROLL && sec_page[S_ROLL] == 0 && !meet && !saving; }
static N434Roll *roll_cur(void) { return &pl.part[syn].pat[r_pat[syn]]; }
static int32_t roll_play_step(void)                     /* the step of this pattern that sounds now, or -1 */
{
    const N434Part *q = &pl.part[syn];
    return pl.rstep < 0 || q->play != r_pat[syn] || !(roll_cur()->on || pl.song_on) ? -1 : q->pstep;
}
static void roll_msg(const char *s) { put(title_msg, s); title_msg_t = fm1_ms; keep_msg = 1; dirty |= D_TITLE; }
static void roll_drop(void) { r_wait = r_pend = 0; r_hold = -1; }   /* held keys don't count any more */

/* ---- preview, only when the rhythm stands still */
static void roll_hush(void) { if (r_snd >= 0) { ev_trk(r_strk, EV_NOTE_OFF, (uint32_t)r_snd, 0); r_snd = -1; } }
static void roll_hear(int32_t note, int32_t vel, int32_t key)
{
    roll_hush();
    note += transp;
    if (rhy_run || note < 0 || note > 127 || (rkeys && ui.v[P_ARP_SW])) return;   /* (RHYTHM KEY: the arp would start the rhythm) */
    r_snd = note; r_strk = syn; r_skey = key; r_st = fm1_ms;
    ev_trk(syn, EV_NOTE_ON, (uint32_t)note, (uint32_t)vel);
}
static void roll_poll(uint32_t keys)
{
    if (r_snd >= 0 && (r_skey >= 0 ? !(keys >> r_skey & 1u) : fm1_ms - r_st >= 250u)) roll_hush();
}

/* ---- changing the pattern (the audio side does it) */
static int roll_put(int32_t start, int32_t note, int32_t len, int32_t vel)
{
    if (roll_cur()->n >= N434_ROLL_NOTES && n434_roll_find(roll_cur(), (int)start, (int)note) < 0) { roll_msg("PATTERN FULL (64)"); return 0; }
    ev_trk(syn, EV_ROLLSET, (uint32_t)start, (uint32_t)(note | vel << 7));
    ev_trk(syn, EV_ROLLLEN, (uint32_t)start, (uint32_t)(note | len << 7));
    return 1;
}
static void roll_show(int32_t note)                     /* the view scrolls until this pitch is in it */
{
    if (note < r_low[syn]) r_low[syn] = note;
    if (note > r_low[syn] + 7) r_low[syn] = note - 7;
}
static void roll_view(int32_t note)                     /* pick a pitch */
{
    note = note < R_LO ? R_LO : note > R_HI ? R_HI : note;
    r_note[syn] = note;
    roll_show(note);
    dirty |= D_TITLE | D_COLS;
}
static void roll_oct(int32_t d)                         /* OCT- and OCT+: look an octave further */
{
    if (r_note[syn] + 12 * d < R_LO || r_note[syn] + 12 * d > R_HI) return;
    r_low[syn] += 12 * d;
    roll_view(r_note[syn] + 12 * d);
}
static int32_t roll_room(const N434Roll *r, int32_t start, int32_t note)   /* how long can this note become: up to the next one, or the end */
{
    int32_t i, m = r->bars * 16 - start;
    for (i = 0; i < r->n; i++) if (r->note[i].note == note && r->note[i].start > start && r->note[i].start - start < m) m = r->note[i].start - start;
    return m;
}
static int32_t r_bmin;                                  /* just copied: so many bars are coming */
static int roll_copyable(void) { return r_bar < 3; }
static int roll_copy_fits(void)
{
    const N434Roll *r = roll_cur();
    int32_t i, n = r->n;
    for (i = 0; i < r->n; i++) n += (r->note[i].start >> 4 == r_bar) - (r->note[i].start >> 4 == r_bar + 1);
    return n <= N434_ROLL_NOTES;
}
/* ---- COPY PATTERN: a whole pattern over another one of this track */
static int cp_sync(void)                                /* another track or pattern on screen: from that one to the next */
{
    static int32_t seen = -1;
    int32_t now = syn * N434_NPAT + r_pat[syn];
    if (now == seen) return 0;
    seen = now; cp_from = r_pat[syn]; cp_to = (cp_from + 1) % N434_NPAT;
    return 1;
}
static void cp_turn(int32_t id, int32_t e)
{
    static uint32_t t_last;
    uint32_t t;
    char *p;
    cp_sync();
    if (id == SP_CFROM || id == SP_CTO) {
        int32_t *q = id == SP_CFROM ? &cp_from : &cp_to, v = *q + (e > 0 ? 1 : -1);
        *q = v < 0 ? 0 : v >= N434_NPAT ? N434_NPAT - 1 : v;
        return;
    }
    t = fm1_ms - t_last; t_last = fm1_ms;               /* (once per turn, as COPY and CLEAR) */
    if (e < 0 || t < 700u) return;
    if (rc_on) { roll_msg("STOP FIRST (REC)"); return; }
    if (cp_from == cp_to) { roll_msg("CHOOSE ANOTHER ONE"); return; }
    if (!pl.part[syn].pat[cp_from].n) { roll_msg("NOTHING TO COPY"); return; }
    ev_trk(syn, EV_ROLLCFG, 4, (uint32_t)(cp_from | cp_to << 4));
    p = put(title_msg, "COPIED "); *p++ = (char)('A' + cp_from); p = put(p, " > "); *p++ = (char)('A' + cp_to); *p = 0;
    title_msg_t = fm1_ms; keep_msg = 1;
}
/* ---- A question before something is wiped: the knob asks, SAVE says yes. Anything else is no. The question holds as long as
 * it is on screen, five seconds at most. A new one: a value here, its text in ask_save(), what yes does in ask_yes(). */
enum { ASK_NONE, ASK_PATTERN, ASK_MOTION,
       ASK_LOAD,                                        /* load a SETUP (or start empty) over work that isn't stored */
       ASK_LIVE,                                        /* LIVE while there is work that isn't stored */
       ASK_GRID };                                      /* edit a rhythm or arpeggio while another one has edits: there is room for one */
static uint32_t ask, ask_t0, ask_k4, k4_rest;            /* the last tick of KNOB 4 for LOAD; its turn still goes on */
static char ask_who[8];                                 /* the rhythm or arpeggio with edits that ASK_GRID is about: d01, U01, A01 */
static int32_t su_ask;                                  /* the SETUP that ASK_LOAD is about */
static void su_yes(void);
static void su_open(void);
static void live_go(void);
static int ed_other(int32_t *x, int32_t *no);
#define ASK_SCREEN(w) ((w) >= ASK_LOAD)                 /* work that isn't stored would go: a screen of its own (draw_ask_load), and SAVE never means yes there */
static int ask_on(void) { return ask && title_msg[0]; }
static void ask_no(void) { if (ask_on()) { title_msg[0] = 0; dirty |= D_TITLE; } ask = ASK_NONE; if (saving == 5) { saving = 0; dirty = D_ALL; } }
static int locks_any(void)
{
    uint32_t l, s;
    for (l = 0; l < NLANE; l++) for (s = 0; s < sizeof plock[0]; s++) if (plock[l][s] != 255) return 1;
    return 0;
}
static void ask_save(uint32_t what)
{
    char *p;
    if ((what == ASK_MOTION && !locks_any()) || (what == ASK_PATTERN && !roll_cur()->n)) { ask_no(); roll_msg("ALREADY EMPTY"); return; }
    if (what == ASK_LOAD) {
        if (su_used >> su_ask & 1u) { p = put(title_msg, "LOAD "); p = put_u(p, (uint32_t)su_ask + 1u); } else p = put(title_msg, "START EMPTY");
        put(p, "?");
    } else if (what == ASK_LIVE) put(title_msg, "LIVE?");
    else if (what == ASK_GRID) {
        int32_t x = 0, no = 0;
        if (!ed_other(&x, &no)) return;
        put(title_msg, "EDIT THIS ONE?");
        if (x > 1) { p = put(ask_who, "A"); put_style(p, (uint32_t)no); } else put_drhy(ask_who, no);
    } else {
        p = put(title_msg, "CLEAR ");
        if (what == ASK_MOTION) p = put(p, "MOTION"); else *p++ = (char)('A' + r_pat[syn]);
    }
    if (ASK_SCREEN(what)) { saving = 5; active = -1; ask_k4 = fm1_ms; dirty = D_ALL; }
    else put(p, "? SAVE = YES");
    title_msg_t = ask_t0 = fm1_ms; keep_msg = 1; ask = what; dirty |= D_TITLE;
}
static void ask_grid(void) { ask_save(ASK_GRID); }
static void ask_yes(void)
{
    char *p;
    if (ASK_SCREEN(ask)) { saving = 0; dirty = D_ALL; }
    if (ask == ASK_LOAD) { ask = ASK_NONE; su_yes(); return; }
    if (ask == ASK_LIVE) { ask = ASK_NONE; live_go(); return; }
    if (ask == ASK_GRID) { ev_put(EV_GRIDBEGIN, (uint32_t)g_part(), 0); put(title_msg, "GO AHEAD"); }   /* (the next key draws) */
    else if (ask == ASK_MOTION) { memset((void *)plock, 255, sizeof plock); settings_dirty = 1; put(title_msg, "MOTION CLEARED"); }
    else {
        ev_trk(syn, EV_ROLLCFG, 2, 0);
        p = put(title_msg, "PATTERN "); *p++ = (char)('A' + r_pat[syn]); put(p, " CLEARED");
    }
    ask = ASK_NONE;
    title_msg_t = fm1_ms; dirty |= D_TITLE | D_COLS;
}
static uint32_t ask_buttons(uint32_t b)                 /* what was pressed; returns what is left for the others */
{
    if (!b || !ask_on()) return b;
    if (!(b & (1u << BTN_SAVE))) { ask_no(); return b & ~(1u << BTN_HOME); }   /* (HOME only cancels) */
    if (ask == ASK_GRID) { ask_no(); return 0; }         /* (SAVE stores what you see on GRID, and that isn't the one with edits: so back) */
    if (ASK_SCREEN(ask)) { ask_no(); su_open(); return 0; }   /* (SAVE: store first, in the SETUP you are working on) */
    ask_yes();
    return 0;
}
static void ask_turn(int32_t e)                         /* a question with a screen: KNOB 4 (for LOAD once more) = yes, but not the rest of the same turn */
{
    const uint32_t t = ask_k4;
    ask_k4 = fm1_ms; k4_rest = 1;
    if (e < 0) ask_no(); else if (fm1_ms - t >= 400u) ask_yes();
}
static void ask_poll(void)
{
    if (!ask_on()) { ask_no(); return; }
    if (fm1_ms - ask_t0 >= (ASK_SCREEN(ask) ? 10000u : 5000u)) ask_no(); else title_msg_t = fm1_ms;
}
/* ---- LEN past the end of the pattern: a TIE on step 1 of the pattern after it, and that note gets longer. Back again: as it was when you pressed the step */
static struct { uint8_t seen, len, tied, len0, miss0; } r_nx;   /* the note there: looked at, now, and when you pressed */
static int next_turn(int32_t one, uint32_t t)                    /* 0 = not for this: LEN of the note itself */
{                                                       /* (t: ms since the last tick of LEN) */
    const N434Roll *r = roll_cur() + 1;
    int32_t i;
    if (r_pat[syn] + 1 >= N434_NPAT) return 0;
    if (!r_nx.seen) {
        i = n434_roll_find(r, 0, r_e.note);
        memset(&r_nx, 0, sizeof r_nx); r_nx.seen = 1;
        if (i >= 0) { r_nx.len = r_nx.len0 = (uint8_t)n434_roll_len(r, (int)i); r_nx.miss0 = (uint8_t)r->note[i].miss; r_nx.tied = r_nx.miss0 == N434_ROLL_TIE; }
    }
    if (one < 0) {
        if (r_nx.len > r_nx.len0 && r_nx.len > 1) r_nx.len--;
        else if (r_nx.len > r_nx.len0) r_nx.len = r_nx.tied = 0;
        else if (r_nx.tied && r_nx.miss0 != N434_ROLL_TIE) {
            r_nx.tied = 0; r_turned = 2;
            ev_trk(syn, EV_ROLLNEXT, 0, (uint32_t)(r_e.note | r_nx.miss0 << 7 | 1u << 14));
            return 1;
        } else return 0;
    } else if (!r_nx.tied) {
        if (r_turned == 2 && t < 400u) return 1;        /* (the same turn: it stops at the end first) */
        if (!r_nx.len && r->n >= N434_ROLL_NOTES) { roll_msg("NEXT ONE IS FULL"); return 1; }
        r_nx.tied = 1; if (!r_nx.len) r_nx.len = 1;
    } else if (r_nx.len < roll_room(r, 0, r_e.note)) r_nx.len++;
    r_turned = r_nx.tied ? 5 : 2;
    i = n434_roll_find(r, 0, r_e.note);                 /* (one that was there keeps its velocity) */
    ev_trk(syn, EV_ROLLNEXT, r_nx.len, r_e.note | (uint32_t)(r_nx.len0 && i >= 0 ? r->note[i].vel : r_e.vel) << 7);
    return 1;
}
static void roll_turn(int32_t id, int32_t e)            /* KNOB 1-4, with or without a step held */
{
    N434Roll *r = roll_cur();
    int32_t one = e > 0 ? 1 : -1, v;
    dirty |= D_TITLE | D_COLS;
    if (id != SP_LCLR || e < 0) ask_no();
    if (id <= SP_CFROM) { cp_turn(id, e); return; }
    if (rc_on && (id == SP_LBARS || id == SP_LCLR)) { roll_msg("STOP FIRST (REC)"); return; }
    if (id == SP_LBARS) {
        v = r->bars == 4 ? 2 : r->bars - 1;             /* 1, 2, 4 bars */
        v += one; v = v < 0 ? 0 : v > 2 ? 2 : v;
        ev_trk(syn, EV_ROLLCFG, 0, 1u << v); r_bmin = 0;
        if (r_bar >= 1 << v) r_bar = (1 << v) - 1;
        return;
    }
    if (id == SP_LCOPY) {                               /* the bar on screen over the next one; you look at the copy after that */
        static uint32_t t_copy;
        uint32_t t = fm1_ms - t_copy;
        char *p;
        t_copy = fm1_ms;
        if (e < 0 || t < 700u) return;
        if (!roll_copyable()) { roll_msg("LAST BAR"); return; }
        if (!roll_copy_fits()) { roll_msg("PATTERN FULL (64)"); return; }
        ev_trk(syn, EV_ROLLCFG, 3, (uint32_t)r_bar);
        p = put(title_msg, "BAR "); p = put_u(p, (uint32_t)r_bar + 1u); p = put(p, " > BAR "); put_u(p, (uint32_t)r_bar + 2u);
        title_msg_t = fm1_ms; keep_msg = 1;
        r_bar++; r_bmin = r_bar + 1;
        return;
    }
    if (id == SP_LON) { ev_trk(syn, EV_ROLLCFG, 1, e > 0); return; }
    if (id == SP_LCLR) { if (e > 0) ask_save(ASK_PATTERN); return; }
    if (r_hold >= 0 && roll_grid()) {                   /* a step held: that one note (if there is none, it appears) */
        if (id == SP_LBAR) return;
        if (!r_has) {
            if (!roll_put(r_e.start, r_e.note, r_len, r_vel)) return;
            v = roll_room(r, r_e.start, r_e.note);
            r_e.len = (uint8_t)(r_len < v ? r_len : v); r_e.vel = (uint8_t)r_vel; r_has = 1;
        }
        if (id == SP_LNOTE) {
            r_to += KN_FAST ? 12 * one : one;
            r_to = r_to < R_LO ? R_LO : r_to > R_HI ? R_HI : r_to;
            roll_show(r_to); roll_hear(r_to, r_e.vel, -1); r_turned = 1;
        } else if (id == SP_LLEN) {
            static uint32_t t_len;
            const uint32_t t = fm1_ms - t_len;
            int32_t m = roll_room(r, r_e.start, r_e.note);
            t_len = fm1_ms;
            if (r_e.len >= m && r_e.start + m == r->bars * 16 && next_turn(one, t)) return;
            v = r_e.len + one; v = v < 1 ? 1 : v > m ? m : v;
            r_e.len = (uint8_t)v; r_turned = 2;
            ev_trk(syn, EV_ROLLLEN, r_e.start, (uint32_t)(r_e.note | v << 7));
        } else {
            v = r_e.vel + e * 4; v = v < 1 ? 1 : v > 127 ? 127 : v;
            r_e.vel = (uint8_t)v; r_turned = 3;
            ev_trk(syn, EV_ROLLSET, r_e.start, (uint32_t)(r_e.note | v << 7));
        }
        return;
    }
    if (id == SP_LNOTE) { roll_view(r_note[syn] + (KN_FAST ? 12 * one : one)); roll_hear(r_note[syn], r_vel, -1); }
    else if (id == SP_LLEN) { r_len += one; r_len = r_len < 1 ? 1 : r_len > r->bars * 16 ? r->bars * 16 : r_len; }
    else if (id == SP_LVEL) { r_vel += e * 4; r_vel = r_vel < 1 ? 1 : r_vel > 127 ? 127 : r_vel; }
    else if (id == SP_LBAR) {                           /* on past the last bar: the next pattern */
        if (!KN_FAST && r_bar + one >= 0 && r_bar + one < r->bars) r_bar += one;   /* (turned very fast: a pattern a tick) */
        else if (r_pat[syn] + one >= 0 && r_pat[syn] + one < N434_NPAT) { roll_pat(syn, r_pat[syn] + one); r_bmin = 0; r_bar = one > 0 || KN_FAST ? 0 : roll_cur()->bars - 1; }
        else if (KN_FAST) r_bar = one > 0 ? r->bars - 1 : 0;
    }
}

/* ---- keys on ROLL (loop_keys): pressed for 25 ms counts; a step goes on or off when let go */
static void roll_key(uint32_t k, uint32_t keys, uint32_t down, uint32_t up)
{
    N434Roll *r = roll_cur();
    uint32_t bit = 1u << k;
    if (down & bit) { r_wait |= bit; r_t0[k] = fm1_ms; }
    if (r_wait & bit) {
        if (!(keys & bit)) r_wait &= ~bit;              /* (a flash: ghost key) */
        else if (fm1_ms - r_t0[k] >= 25u) {
            r_wait &= ~bit;
            if (WKEY[k] >= 0) {
                int32_t s = r_bar * 16 + WKEY[k], i = n434_roll_at(r, (int)s, (int)r_note[syn]);
                r_pend |= bit; r_hold = (int32_t)k; r_turned = 0; r_nx.seen = 0; r_has = i >= 0; r_to = r_note[syn];
                if (r_has) { r_e = r->note[i]; r_e.len = (uint8_t)n434_roll_len(r, i); }   /* (also when you press on its tail) */
                else { r_e.start = (uint8_t)s; r_e.note = (uint8_t)r_note[syn]; r_e.len = (uint8_t)r_len; r_e.vel = (uint8_t)r_vel; r_e.miss = 0; }
                roll_hear(r_note[syn], r_e.vel, (int32_t)k);
            } else if (BKEY[k] < 8) { roll_view(r_low[syn] + BKEY[k]); roll_hear(r_note[syn], r_vel, (int32_t)k); }
            dirty |= D_TITLE | D_COLS;
        }
    }
    if (up & bit && r_pend & bit) {
        int32_t held_it = (int32_t)k == r_hold;
        r_pend &= ~bit;
        if (held_it && r_turned) {
            if (r_to != r_e.note) { ev_trk(syn, EV_ROLLMOVE, r_e.start, (uint32_t)(r_e.note | r_to << 7)); roll_view(r_to); }
        } else {
            int32_t s = r_bar * 16 + WKEY[k], i = n434_roll_at(r, (int)s, (int)r_note[syn]);
            if (i >= 0) ev_trk(syn, EV_ROLLSET, r->note[i].start, r->note[i].note);   /* (velocity 0: gone) */
            else roll_put(s, r_note[syn], r_len, r_vel);
        }
        if (held_it) r_hold = -1;
        dirty |= D_TITLE | D_COLS;
    }
}

/* ---- the screen */
static char *roll_name(char *p, int32_t n)              /* "C#4" */
{
    static const char *const NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    p = put(p, NN[n % 12]);
    return put_u(p, (uint32_t)(n / 12 - 1));
}
static uint32_t roll_hint(void)                         /* a step held and nothing turned yet: 1 = what the knobs do, 2 = PRESETS = CHANCE; else 0 */
{
    return roll_grid() && r_hold >= 0 && !r_turned ? 1u + ((fm1_ms - r_t0[r_hold]) / 1200u) % 2u : 0u;
}
static void roll_chance(int32_t e)                      /* a step held and PRESETS turned, as on GRID: CHANCE of that note (if there is none, it appears) */
{
    int32_t v;
    dirty |= D_TITLE | D_COLS;
    if (!r_has) {
        if (!roll_put((int32_t)r_e.start, (int32_t)r_e.note, r_len, r_vel)) return;
        r_e.miss = 0; r_has = 1;
    }
    if (e > 0) v = r_e.miss ? n434_roll_odds_miss(n434_odds_turn(n434_roll_odds((int)r_e.miss), 1)) : r_e.start ? 0 : N434_ROLL_TIE;   /* (on the first step TIE is one past 100%) */
    else v = r_e.miss == N434_ROLL_TIE ? 0 : n434_roll_odds_miss(n434_odds_turn(n434_roll_odds((int)r_e.miss), 0));
    if (e > 0 && r_e.miss == N434_ROLL_TIE) v = N434_ROLL_TIE;
    r_e.miss = (uint32_t)v & 15u; r_turned = 4;
    ev_trk(syn, EV_ROLLMISS, r_e.start, r_e.note | (uint32_t)v << 7);
}
static void roll_title(char *t)
{
    char *p;
    if (r_hold < 0) {
        p = put(t, "ROLL "); *p++ = (char)('A' + r_pat[syn]); p = put(p, ": "); p = roll_name(p, r_note[syn]);
        if (!roll_cur()->on) p = put(p, " (OFF)");
        if (r_edited >> syn & 1u) put(p, " ED");         /* (not in a SETUP yet) */
        return;
    }
    if (r_turned == 5) { p = put(t, "TIE > "); *p++ = (char)('B' + r_pat[syn]); p = put(p, " LEN "); put_u(p, r_nx.len); return; }
    if (r_turned == 1) { p = put(t, "MOVE "); p = roll_name(p, r_e.note); p = put(p, " > "); roll_name(p, r_to); return; }
    p = put(t, "STEP "); p = put_u(p, r_e.start + 1u);
    if (r_turned == 4 && r_e.miss == N434_ROLL_TIE) put(p, " TIE");
    else if (r_turned == 4) { p = put(p, " CHANCE "); p = put_u(p, (uint32_t)n434_roll_odds((int)r_e.miss)); put(p, "%"); }
    else if (r_turned) { p = put(p, r_turned == 2 ? " LEN " : " VELO "); put_u(p, r_turned == 2 ? r_e.len : r_e.vel); }
    else if (hold_hint_frame() == 2u) put(t, "PRESETS = CHANCE");
    else put(p, ": K1-3 = EDIT");
}
static void draw_roll(void)                             /* 76..203: 16 steps, 8 pitches, the highest at the top */
{
    const N434Roll *r = roll_cur();
    int32_t y0, i, s, k, base, play = roll_play_step(), low = r_low[syn], above = 0, below = 0;
    int32_t moving = r_hold >= 0 && r_turned == 1, sel = moving ? r_to : r_note[syn];   /* (a note moves: its new row) */
    char a[40], *p;
    if (r->bars >= r_bmin) r_bmin = 0;
    if (r_bar >= r->bars && !r_bmin) r_bar = r->bars - 1;
    base = r_bar * 16;
    for (y0 = 76; y0 < 204; y0 += 64) {
        cv_begin(240, 64, K_PANEL);
        cv_oy = -y0;
        p = put(a, "LEN "); p = put_u(p, (uint32_t)r_len); p = put(p, "  VELO "); p = put_u(p, (uint32_t)r_vel);
        p = put(p, "  "); *p++ = (char)('A' + r_pat[syn]); p = put(p, "  BAR "); p = put_u(p, (uint32_t)r_bar + 1u); *p++ = '/'; put_u(p, r->bars);
        ut(4, 77, &FONT_S, a, K_INK, K_PANEL, 0);
        for (s = 0; s < 16; s++) {
            cv_rect(38 + s * 12, 96, 10, (s % 4) == 0 ? 4 : 2, (s % 4) == 0 ? K_RED : K_TICK);
            if (base + s == play) cv_rect(37 + s * 12, 101, 12, 101, K_CAP);
        }
        for (i = 0; i < 8; i++) {
            int32_t note = low + 7 - i, y = 104 + i * 12, me = note == sel;
            roll_name(a, note);
            if (me) cv_rect(0, y - 1, 36, 12, K_SEL);
            ut(2, y - 3, &FONT_S, a, me ? K_RED : K_INK, me ? K_SEL : K_PANEL, me);
            for (s = 0; s < 16; s++) cv_rect(42 + s * 12, y + 4, 2, 2, me ? K_INK : K_TICK);
        }
        for (k = 0; k < r->n; k++) {                         /* the notes in this bar */
            const N434RollNote *q = &r->note[k];
            int32_t from = q->start - base, to = from + n434_roll_len(r, (int)k), nn = q->note, y, x, w, more;
            if (moving && q->start == r_e.start && nn == r_e.note) nn = r_to;   /* (held: where it goes) */
            if (to <= 0 || from >= 16 || to <= from) continue;
            if (nn > low + 7) { above = 1; continue; }
            if (nn < low) { below = 1; continue; }
            more = from < 0;                                 /* (began in the bar before) */
            if (more) from = 0;
            if (to == r->bars * 16 - base && r_pat[syn] + 1 < N434_NPAT) {   /* (up to the end: does the next pattern pick it up?) */
                int f = n434_roll_find(r + 1, 0, nn);
                if (f >= 0 && r[1].note[f].miss == N434_ROLL_TIE) to = 17;
            }
            if (to > 16) to = 17;                            /* (goes on into the next one) */
            y = 104 + (low + 7 - nn) * 12;
            x = 38 + from * 12 - (more ? 2 : 0); w = 38 + to * 12 - 2 - x;
            if (x + w > 232) w = 232 - x;
            cv_rect(x, y, w, 10, nn == sel ? K_RED : K_BLUE);
            if (q->vel < 100 && w > 4) cv_rect(x + 2, y + 2, w - 4, 6, K_CAP);   /* softer: open, as on GRID */
            if (q->miss == N434_ROLL_TIE) { if (!more) cv_rect(x - 5, y + 3, 5, 4, nn == sel ? K_RED : K_BLUE); }   /* TIE: a tail to what came before */
            else if (q->miss) for (s = 3; s < w; s += 4) cv_rect(x + s, y, 1, 10, K_PANEL);   /* CHANCE: in slices */
        }
        if (above) ut(231, 102, &FONT_S, "^", K_RED, K_PANEL, 0);
        if (below) ut(231, 186, &FONT_S, "v", K_RED, K_PANEL, 0);
        cv_oy = 0;
        cv_blit(0, (uint32_t)y0);
    }
}
static uint32_t roll_hash(const N434Roll *r)            /* (the order of the notes doesn't count) */
{
    uint32_t h = r->n ? r->bars * 8u + r->on : 0u, i;
    for (i = 0; i < r->n; i++) { uint32_t x = (r->note[i].start | (uint32_t)r->note[i].note << 8 | (uint32_t)r->note[i].len << 16 | (uint32_t)r->note[i].vel << 24) * 2654435761u + r->note[i].miss * 40503u; h += x ^ x >> 15; }
    return h;
}
static uint32_t roll_sum(int32_t k)                     /* the patterns of a track together (an empty one doesn't count) */
{
    uint32_t h = 0, i;
    for (i = 0; i < N434_NPAT; i++) h += roll_hash(&pl.part[k].pat[i]) * (2u * i + 1u);
    return h;
}
static void roll_watch(void)                            /* does the light column move, or did the pattern change? draw again */
{
    static int32_t play_seen = -2;
    static uint32_t sum_seen;
    const N434Roll *r = roll_cur();
    int32_t p = roll_play_step();
    uint32_t h = roll_hash(r), ed = roll_sum(syn) != r_sum[syn];
    if (ed != (r_edited >> syn & 1u)) { r_edited ^= 1u << syn; dirty |= D_TITLE; }
    if (r_pat[syn] + 1 < N434_NPAT) h += roll_hash(r + 1);   /* (a note at the end can go on into the next pattern) */
    if (sec_page[S_ROLL] == 2) h += pl.part[syn].pat[cp_to].n;   /* (COPY PATTERN: USED or EMPTY) */
    h += (uint32_t)(syn * 97 + r_pat[syn] * 7919) + r->bars * 8u + r->on;
    if (p >= 0 && p / 16 != r_bar) p = -1;               /* (another bar plays) */
    if (h != sum_seen) { sum_seen = h; dirty |= D_COLS | D_TITLE; }
    if (p != play_seen) { play_seen = p; if (roll_grid()) dirty |= D_COLS; }
}
static void roll_leds(void)                             /* lower: bright = a note on the chosen pitch, dim = another note; upper 1-8: the chosen row */
{
    const N434Roll *r = roll_cur();
    int32_t k, i, play = roll_play_step(), base = r_bar * 16;
    uint32_t own = 0, any = 0, rows = 0;
    for (i = 0; i < r->n; i++) {
        int32_t s, a = r->note[i].start - base, b = a + n434_roll_len(r, (int)i), n = r->note[i].note - r_low[syn];
        uint32_t m = 0;
        for (s = a < 0 ? 0 : a; s < b && s < 16; s++) m |= 1u << s;
        if (r->note[i].note == r_note[syn]) own |= m;
        any |= m;
        if (m && n >= 0 && n < 8) rows |= 1u << n;
    }
    for (k = 0; k < 27; k++) {
        int32_t w = WKEY[k], b = BKEY[k];
        if (w >= 0) { int on = own >> w & 1u; fm1_led_key(KEY_LED(k), base + w == play ? !on : on); fm1_led_key_glow(KEY_LED(k), any >> w & 1u); }
        else { fm1_led_key(KEY_LED(k), b < 8 && b == r_note[syn] - r_low[syn]); fm1_led_key_glow(KEY_LED(k), b < 8 && rows >> b & 1u); }
    }
}
