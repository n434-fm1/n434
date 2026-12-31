/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 — SONG: a list of lines; a line holds a pattern per track, looped or played once (1x), and how often it plays.
 * Part of n434.c (included there; doesn't compile on its own). Playing it is in n434_player.c.
 *
 * The app writes pl.song, the audio side reads a line when it starts. SEL picks the column: the chosen track. */
static int32_t sg_line;                                 /* the line being edited (= sg_count(): END, a new line) */

static int32_t sg_count(void) { int32_t n = 0; while (n < N434_SONG_LINES && pl.song[n].times) n++; return n; }
static uint32_t sg_bit(void) { return 1u << trk; }      /* (track numbers are the columns: BASS, CHORDS, LEAD, DRUMS) */
static uint32_t sg_sum, sg_old;                         /* the song as it is in the SETUP (fingerprint); 1: it came from before v1.3 */
static uint32_t sg_hash(void)
{
    uint32_t h = (uint32_t)pl.song_stop, i;
    const uint8_t *b = (const uint8_t *)pl.song;
    if (!pl.song[0].times) return 0;                    /* (no song: LOOP or STOP doesn't count) */
    for (i = 0; i < (uint32_t)sg_count() * sizeof pl.song[0]; i++) h = (h ^ b[i]) * 16777619u;
    return h | 1u;
}
static void sg_msg(const char *s) { put(title_msg, s); title_msg_t = fm1_ms; keep_msg = 1; dirty |= D_TITLE; }

/* a new line starts as a copy of the one above; the first: pattern A where there are notes, and the rhythm of now */
static void sg_new(void)
{
    N434SongLine l;
    int32_t k;
    if (sg_line > 0) l = pl.song[sg_line - 1];
    else {
        memset(&l, 0, sizeof l);
        for (k = 0; k < N434FX_PARTS; k++) l.pat[k] = pl.part[k].pat[0].n != 0;
        l.pat[N434_SONG_DRUMS] = (uint8_t)(rstyle + 1);
    }
    l.times = 0;
    pl.song[sg_line] = l;
    RING_PUBLISH();
    pl.song[sg_line].times = 1;                         /* (last: from here on it counts) */
}
static void set_title(char *t);                         /* (app_live.inc) */
static uint32_t sg_made; static int32_t sg_knob = -1;   /* when the last line was made, and with which knob */
static void song_turn(int32_t id, int32_t e)
{
    int32_t one = e > 0 ? 1 : -1, n = sg_count(), v, max = trk == TRK_DRUMS ? N434_NRHY : N434_NPAT;
    N434SongLine *l = &pl.song[sg_line];
    dirty |= D_TITLE | D_COLS;
    if (id == SP_EEND) { v = pl.song_stop + one; pl.song_stop = v < 0 ? 0 : v > 2 ? 2 : v; return; }   /* LOOP, STOP, NEXT (for LIVE) */
    if (id == SP_ELCOPY || id == SP_ELDEL) {            /* once per turn to the right */
        static uint32_t t_last[2];
        uint32_t *q = &t_last[id == SP_ELDEL], t = fm1_ms - *q;
        char *p;
        *q = fm1_ms;
        if (e < 0 || t < 700u) return;
        if (!l->times) { sg_msg("CHOOSE A LINE"); return; }
        if (id == SP_ELCOPY && n >= N434_SONG_LINES) { sg_msg("SONG FULL (32)"); return; }
        ev_put(EV_SONGED, id == SP_ELDEL, (uint32_t)sg_line);
        p = put(title_msg, "LINE "); p = put_u(p, (uint32_t)sg_line + 1u); put(p, id == SP_ELDEL ? " DELETED" : " COPIED");
        title_msg_t = fm1_ms; keep_msg = 1;
        if (id == SP_ELCOPY) sg_line++;                 /* (on to the copy) */
        return;
    }
    if (id == SP_SLINE) {
        v = sg_line + one;
        sg_line = v < 0 ? 0 : v > n ? n : v;
        if (sg_line >= N434_SONG_LINES) sg_line = N434_SONG_LINES - 1;
        return;
    }
    if (!l->times) {                                    /* on END: any knob to the right makes a line, and nothing else */
        if (e > 0) { sg_new(); sg_made = fm1_ms; sg_knob = id; }
        return;
    }
    if (id == sg_knob && fm1_ms - sg_made < 250u) return;    /* (the rest of that same turn) */
    if (id == SP_SPATT) {
        v = l->pat[trk] + (trk == TRK_DRUMS && KN_FAST ? one * 8 : one);
        l->pat[trk] = (uint8_t)(v < 0 ? 0 : v > max ? max : v);
    } else if (id == SP_SMODE) {                        /* left LOOP, right 1x */
        if (e > 0) l->once |= (uint8_t)sg_bit(); else l->once &= (uint8_t)~sg_bit();
    } else {
        v = l->times + one;
        if (v < 1 && sg_line == n - 1) { l->times = 0; return; }   /* the last line: gone */
        l->times = (uint8_t)(v < 1 ? 1 : v > 16 ? 16 : v);
    }
}
static void song_play(void)                             /* PLAY on SONG */
{
    if (!pl.song[0].times) sg_msg("SONG EMPTY: TURN KNOB 2");
    else ev_put(EV_SONG, 1, (uint32_t)(pl.song[sg_line].times ? sg_line : 0));
}
static void song_title(char *t)
{
    char *p = put(t, sec_page[S_SONG] ? "SONG EDIT" : "SONG");
    if (sec_page[S_SONG] == 2) { set_title(t); return; }
    if (!pl.song_on) { if (r_edited >> TRK_DRUMS & 1u) put(p, " ED"); return; }   /* (not in a SETUP yet) */
    p = put(t, "SONG");
    if (pl.song_wait) { put(p, "  NEXT BAR"); return; }
    if (pl.song_gone) { put(p, "  LINE DELETED"); return; }
    p = put(p, "  LINE "); p = put_u(p, (uint32_t)pl.song_pos + 1u); *p++ = '/'; p = put_u(p, (uint32_t)sg_count());
    if (pl.line.times > 1) { p = put(p, "  "); p = put_u(p, (uint32_t)pl.song_pass + 1u); *p++ = '/'; put_u(p, pl.line.times); }
}
static uint32_t lv_knob;                                /* (when a knob was turned last) */
static void song_watch(void)                            /* what the audio side changes: the line that plays, and its rhythm */
{
    static uint32_t seen;
    static int32_t sty_seen = -1;
    uint32_t x = pl.song_on ? 1u + (uint32_t)(pl.song_wait + pl.song_pos * 2 + pl.song_pass * 128 + pl.song_gone * 4096) : 0u, h = sg_hash();
    static uint32_t h_seen;
    if (h != h_seen) { h_seen = h; if (sec == S_SONG) dirty |= D_TITLE | D_COLS; }
    if ((h != sg_sum) != (r_edited >> TRK_DRUMS & 1u)) { r_edited ^= 1u << TRK_DRUMS; if (sec == S_SONG) dirty |= D_TITLE; }
    song_arm = live ? pl.song[0].times != 0 : sec == S_SONG && pl.song[0].times ? (pl.song[sg_line].times ? sg_line + 1 : 1) : 0;
    if (x != seen) { seen = x; if (sec == S_SONG) dirty |= D_TITLE | D_COLS; }
    if (!pl.song_on) sty_seen = -1;
    else if (!pl.song_wait && pl.rstyle != sty_seen) { sty_seen = rstyle = pl.rstyle; if (rhy_page()) dirty |= D_TITLE | D_COLS; }   /* (it stays when the song stops) */
}
/* the SONG of before v1.3 (rhythm and bars, 16 places) becomes lines with only drums, until the first SETUP is stored */
static void song_convert(void)
{
    int32_t i, n = 0, b, len;
    if (pl.song[0].times) return;
    for (i = 0; i < NSONG && song_old[i][1]; i++) {
        N434SongLine *l = &pl.song[n];
        b = song_old[i][1]; if (b > 16) b = 16;
        if (song_old[i][0] >= N434_NRSTY) continue;
        len = n434_rhythm_styles[song_old[i][0]].length > 16u ? 2 : 1;   /* (an odd number of bars: rounded up) */
        memset(l, 0, sizeof *l);
        l->pat[N434_SONG_DRUMS] = (uint8_t)(song_old[i][0] + 1u);
        l->times = (uint8_t)((b + len - 1) / len);
        n++;
    }
    sg_old = n > 0;
}
static void draw_song(void)                             /* 76..203: the tracks across, seven lines down */
{
    static const char *const H[4] = { "BASS", "CHRD", "LEAD", "DRUMS" };
    static const int32_t X[4] = { 76, 118, 160, 28 };
    int32_t y0, i, k, n = sg_count(), top = sg_line < 4 ? 0 : sg_line - 3;
    if (top > n - 6) top = n - 6;
    if (top < 0) top = 0;
    for (y0 = 76; y0 < 204; y0 += 64) {
        cv_begin(240, 64, K_PANEL);
        cv_oy = -y0;
        for (k = 0; k < 4; k++) ut(X[k], 76, &FONT_S, H[k], k == trk ? K_RED : K_BLUE, K_PANEL, k == trk);
        for (i = top; i < top + 7 && i < N434_SONG_LINES && i <= n; i++) {
            const N434SongLine *l = &pl.song[i];
            int32_t y = 91 + (i - top) * 14, now = pl.song_on && !pl.song_wait && !pl.song_gone && pl.song_pos == i, me = i == sg_line;
            char a[8], *p;
            put_u(a, (uint32_t)i + 1u);
            if (me) cv_rect(X[trk] - 3, y + 1, 45, 14, K_SEL);
            ut(i < 9 ? 6 : 2, y, &FONT_S, a, now ? K_RED : me ? K_INK : K_DIM, K_PANEL, now || me);
            if (!l->times) { ut(X[3], y, &FONT_S, !n ? "END" : pl.song_stop == 1 ? "END: STOP" : pl.song_stop ? "END: NEXT" : "END: LOOP", K_DIM, me && trk == TRK_DRUMS ? K_SEL : K_PANEL, 0); continue; }
            for (k = 0; k < 4; k++) {
                int32_t v = l->pat[k], cell = me && k == trk, empty = k < N434FX_PARTS && v && !pl.part[k].pat[v - 1].n;   /* (a pattern without notes: rust, in brackets) */
                if (!v) put(a, "-");
                else {
                    if (k == TRK_DRUMS) p = put_drhy(a, v - 1); else { p = a; if (empty) *p++ = '('; *p++ = (char)('A' + v - 1); if (empty) *p++ = ')'; *p = 0; }
                    if (l->once >> k & 1u) put(p, k == TRK_DRUMS || empty ? "1x" : " 1x");
                }
                ut(X[k], y, &FONT_S, a, empty ? K_DIM : now ? K_RED : K_INK, cell ? K_SEL : K_PANEL, now || cell);
            }
            a[0] = 'x'; put_u(a + 1, l->times);
            ut(210, y, &FONT_S, a, now ? K_RED : K_INK, K_PANEL, now);
        }
        cv_rect(0, 190, 240, 1, K_LINE);
        for (k = 0; k < 4; k++) ut_c(30 + k * 60, 189, cur_page()->lab[k], k == active ? K_RED : K_BLUE, K_PANEL, 1);
        cv_oy = 0;
        cv_blit(0, (uint32_t)y0);
    }
}
