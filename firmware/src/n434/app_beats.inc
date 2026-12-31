/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - the SONG and the rhythms of GRID, read and changed by n434-song.html and n434-grid.html over USB. The messages are as in app_edit.inc.
 * Part of n434.c (included there in its place; doesn't compile on its own).
 *
 * n = the number of a rhythm: 0..87 built in, 88..175 = U01..U88, as 2 x 7 bits. BT_NONE = none.
 * song  = after the last line (0 LOOP, 1 STOP, 2 NEXT), lines, lines x (BASS, CHORDS, LEAD: 0 or pattern + 1; DRUMS (2): 0 or n + 1; 1x: bit per track; times)
 * rows  = rows x (drum key, 32 velocities, 0 = no hit)
 * A sum (4 x 7 bits) is bt_hash over the bytes of all of the song, or over length, rows, and all rows. The page works it out from what it has.
 *
 *   23 SONG                   -> 23, protocol (1), flags, tempo x 10 (2), sum (4), song, lines x (bars it lasts, once through), 3 x which patterns have notes (3 x 7 bits)
 *   24 PUT SONG sum(4) song   -> 24, rc, sum now   (sum in the request: as the page read it. Another one now = ED_TRACK: it was changed on the FM-1)
 *   25 SONG AT                -> 25, flags, 0 no song | 1 starts at the next bar | 2 plays | 3 plays a line that is gone, line, how often it was round, sum (4)
 *   26 SONG FROM line         -> 26, rc            (PLAY on SONG, from this line)
 *   27 GRID n part            -> 27, protocol (1), n, part, sum (4), length, rows, BT_F_, rows of this part (8 x part and on, at most 8).  n = BT_NONE: the chosen one
 *   28 PUT GRID n part force sum(4) newsum(4) length rows, rows of this part
 *                             -> 28, rc, sum now, what else is being edited (0 nothing, 1 a rhythm, 2..4 the arpeggio of BASS, CHORDS, LEAD), its number (2)
 *                                (the last part puts all of it in place, if newsum is right. There is room for one edited rhythm or arpeggio:
 *                                ED_OTHER when that is another one. force 1: it goes)
 *   29 GRID AT n              -> 29, flags, n (chosen), n (playing; BT_NONE = none), step, length of what plays, sum of rhythm n (4), sum of the steps (4), drum kit, song plays,
 *                                sum of which rhythms are your own (4)
 *   2A STEPS                  -> 2A, 32 x CHANCE (0..100), 32 x RATCHET (1..4), which steps have a lock or sound of their own (5 x 7 bits)
 *   2B PUT STEPS chances ratchets -> 2B, rc
 *   2C RHYTHM n               -> 2C, rc            (as the knob: while the music runs it comes in at the next bar; not while a song runs)
 *   2D HIT key vel            -> 2D, rc            (a drum; not while the music runs)
 *   2E KEEP n to              -> 2E, rc            (rhythm n, as edited, into number to; as WRITE on GRID)
 *   2F NAMES part             -> 2F, part, 8 x (1 = your own, name + 0): rhythm part * 8 and on
 *   30 KIT part               -> 30, part, 16 x name + 0: the instrument on key 35 + part * 16 and on ("-" = none) */
enum { ED_OTHER = ED_NEWER + 1, ED_ROOM };
enum { BT_NONE = 16383, BT_F_ED = 1, BT_F_OWN = 2 };    /* differs from what is stored; one of your own */
#define BT_PART 8u                                      /* rows in one message */

static uint32_t bt_hash(uint32_t h, const uint8_t *p, uint32_t n) { while (n--) h = (h ^ *p++) * 16777619u; return h; }
static uint32_t bt_song(uint8_t *o)                     /* the song as it goes over USB; its length */
{
    uint32_t w = 0, i, k, n = (uint32_t)sg_count();
    o[w++] = (uint8_t)pl.song_stop; o[w++] = (uint8_t)n;
    for (i = 0; i < n; i++) {
        const N434SongLine *l = &pl.song[i];
        for (k = 0; k < N434FX_PARTS; k++) o[w++] = l->pat[k];
        w += ed_put2(o + w, l->pat[N434_SONG_DRUMS]);
        o[w++] = l->once; o[w++] = l->times;
    }
    return w;
}
static uint32_t bt_song_put(const uint8_t *p, uint32_t n, uint8_t *tmp)   /* PUT SONG; p: from the sum on */
{
    N434SongLine *const s = (N434SongLine *)(void *)&ov_a;   /* (all bytes, 192 of its 530) */
    const uint8_t *q = p + 6;
    uint32_t i, k, lines, d;
    if (n < 6u) return ED_BAD;
    lines = p[5];
    if (lines > N434_SONG_LINES || n != 6u + 7u * lines || p[4] > 2u) return ED_BAD;
    if (live || rc_on || saving) return ED_LOCKED;
    sr_wait();
    if (xfer_rbusy) return ED_LOCKED;
    d = bt_hash(2166136261u, tmp, bt_song(tmp)) & 0xFFFFFFFu;
    if (d != pg_get4(p) && d != (bt_hash(2166136261u, p + 4, n - 4u) & 0xFFFFFFFu)) return ED_TRACK;   /* (the same already: asked again after a lost answer) */
    memset(s, 0, N434_SONG_LINES * sizeof *s);
    for (i = 0; i < lines; i++, q += 7) {
        for (k = 0; k < N434FX_PARTS; k++) { if (q[k] > N434_NPAT) return ED_BAD; s[i].pat[k] = q[k]; }
        d = ed_get2(q + 3);
        if (d > N434_NRHY || q[5] > 15u || !q[6] || q[6] > 16u) return ED_BAD;
        s[i].pat[N434_SONG_DRUMS] = (uint8_t)d; s[i].once = q[5]; s[i].times = q[6];
    }
    xfer_sty = &ov_a; xfer_rbusy = 1; RING_PUBLISH();
    ev_put(EV_SONGLOAD, lines, p[4]);
    sr_wait();
    if (sg_line > (int32_t)lines) sg_line = (int32_t)lines;
    if (sg_line >= N434_SONG_LINES) sg_line = N434_SONG_LINES - 1;
    return ED_OK;
}

static const N434ArpStyle *bt_style(uint32_t n)         /* rhythm n as it plays: the edited one, or what is stored */
{
    return (pl.rtemp && (uint32_t)pl.rstyle == n) || (pl.rkeep && (uint32_t)pl.ridx == n) ? &pl.rec.st : pl.rstyles[n];
}
static uint32_t bt_sum(const N434ArpStyle *s)
{
    const uint8_t a[2] = { s->length ? s->length : 16, s->nrows };
    uint32_t h = bt_hash(2166136261u, a, 2), i;
    for (i = 0; i < s->nrows && i < N434_ARP_ROWS; i++) { h = bt_hash(h, &s->orig[i], 1); h = bt_hash(h, s->grid[i], N434_ARP_STEPS); }
    return h & 0xFFFFFFFu;
}
static uint32_t bt_steps_sum(void) { return bt_hash(bt_hash(2166136261u, rchance, 32), rratch, 32) & 0xFFFFFFFu; }
static uint32_t bt_locks(uint8_t *o)
{
    uint32_t s, l;
    memset(o, 0, 5);
    for (s = 0; s < 32u; s++) { uint32_t any = slock[s]; for (l = 0; l < NLANE; l++) any |= plock[l][s] != 255u; if (any) o[s / 7u] |= (uint8_t)(1u << s % 7u); }
    return 5;
}
static uint32_t bt_grid_put(const uint8_t *p, uint32_t n)    /* PUT GRID; p: from n on */
{
    N434ArpStyle *const s = &ov_b;                      /* (when something else used it between two parts, the sum is wrong and the page sends it all again) */
    uint32_t no, part, rows, here, i, k, sum;
    int32_t x, other = 0;
    if (n < 14u) return ED_BAD;
    no = ed_get2(p); part = p[2]; rows = p[13];
    here = part * BT_PART < rows ? rows - part * BT_PART : 0u;
    if (here > BT_PART) here = BT_PART;
    if (no >= N434_NRHY || p[3] > 1u || !p[12] || p[12] > N434_ARP_STEPS || rows > N434_ARP_ROWS || (part && !here) || n != 14u + here * (1u + N434_ARP_STEPS)) return ED_BAD;
    if (live || rc_on || saving) return ED_LOCKED;
    sr_wait();
    if (xfer_rbusy) return ED_LOCKED;
    if (!part) { memset(s, 0, sizeof *s); memset(s->orig, 128, sizeof s->orig); s->length = p[12]; s->nrows = (uint8_t)rows; }
    for (i = 0, p += 14; i < here; i++, p += 1 + N434_ARP_STEPS) { s->orig[part * BT_PART + i] = p[0]; memcpy(s->grid[part * BT_PART + i], p + 1, N434_ARP_STEPS); }
    p -= 14u + here * (1u + N434_ARP_STEPS);
    if ((part + 1u) * BT_PART < rows) return ED_OK;
    if (s->length != p[12] || s->nrows != rows || bt_sum(s) != pg_get4(p + 8)) return ED_BAD;
    for (i = 0; i < rows; i++) for (k = 0; k < i; k++) if (s->orig[i] == s->orig[k]) return ED_BAD;
    sum = bt_sum(bt_style(no));
    if (sum == bt_sum(s)) return ED_OK;                 /* (there already) */
    if (sum != pg_get4(p + 4)) return ED_TRACK;
    x = ed_now(&other);
    if (x && !(x == 1 && (uint32_t)other == no) && !p[3]) return ED_OTHER;
    xfer_sty = s; xfer_rbusy = 1; RING_PUBLISH();
    ev_put(EV_GRIDLOAD, no, 0);
    sr_wait();
    if (s->length <= 16u && (int32_t)no == rstyle && !g_part()) g_page = 0;
    dirty |= D_COLS | D_TITLE;
    return ED_OK;
}
static uint32_t bt_keep(uint32_t from, uint32_t to)     /* rhythm from into number to, as do_save_style */
{
    const N434ArpStyle *s;
    int32_t ed, r;
    if (from >= N434_NRHY || to >= N434_NRHY) return ED_BAD;
    if (live || rc_on || saving) return ED_LOCKED;
    s = bt_style(from); ed = s == &pl.rec.st;
    n434_style_copy(&ov_a, s);
    r = ov_change(0, (int32_t)to, &ov_a, -1, 0);
    if (r) return r == 1 ? ED_ROOM : r == 3 ? ED_NEWER : ED_FLASH;
    if (ed) ev_put(EV_TEMPCLR, 0, 0);
    if (rstyle == (int32_t)from && !pl.song_on) { rstyle = (int32_t)to; send_rhy(); settings_dirty = 1; }
    dirty |= D_HEAD | D_TITLE | D_COLS;
    { uint32_t t = fm1_ms; while ((ed && (pl.rtemp || pl.rkeep)) && fm1_ms - t < 50u) platform_poll(); }   /* (so that the next answer has it) */
    return ED_OK;
}

#include "app_cockpit.inc"

/* as pages_handle: p from cmd on */
static uint32_t beats_handle(const uint8_t *p, uint32_t n, uint8_t *o, uint32_t w)
{
    const uint32_t cmd = *p++;
    const N434ArpStyle *s;
    uint32_t i, k, v;
    n--;
    switch (cmd) {
    case 0x23:
        if (n) return 0;
        o[w++] = 1; o[w++] = (uint8_t)pg_flags(); w += ed_put2(o + w, ui.v[P_TEMPO]);
        k = bt_song(o + w + 4); w += pg_put4(o + w, bt_hash(2166136261u, o + w + 4, k)); w += k;
        for (i = 0; i < (uint32_t)sg_count(); i++) o[w++] = (uint8_t)n434_player_song_bars(&pl, (int)i);
        for (k = 0; k < N434FX_PARTS; k++) { for (i = 0, v = 0; i < N434_NPAT; i++) v |= (uint32_t)(pl.part[k].pat[i].n != 0) << i; for (i = 0; i < 21u; i += 7u) o[w++] = (uint8_t)(v >> i & 127u); }
        break;
    case 0x24:
        v = bt_song_put(p, n, o + w);                   /* (the place of the answer is free until then) */
        o[w] = (uint8_t)v;
        k = bt_song(o + w + 5); w += 1u + pg_put4(o + w + 1, bt_hash(2166136261u, o + w + 5, k));
        break;
    case 0x25:
        if (n) return 0;
        o[w++] = (uint8_t)pg_flags();
        o[w++] = (uint8_t)(!pl.song_on ? 0 : pl.song_wait ? 1 : pl.song_gone ? 3 : 2); o[w++] = (uint8_t)pl.song_pos; o[w++] = (uint8_t)pl.song_pass;
        k = bt_song(o + w + 4); w += pg_put4(o + w, bt_hash(2166136261u, o + w + 4, k));
        break;
    case 0x26:
        if (n != 1u || p[0] >= N434_SONG_LINES) return 0;
        if (live || rc_on || saving) { o[w++] = ED_LOCKED; break; }
        if (!pl.song[p[0]].times) { o[w++] = ED_BAD; break; }
        if (!(pl.song_on && pl.song_wait && pl.song_pos == p[0])) {   /* (asked again: once is enough) */
            v = fm1_ms; ev_put(EV_SONG, 1, p[0]);
            while (!(pl.song_on && rhy_run) && fm1_ms - v < 50u) platform_poll();
        }
        o[w++] = ED_OK;
        break;
    case 0x27:
        if (n != 3u) return 0;
        v = ed_get2(p); k = p[2];
        if (v == BT_NONE) v = (uint32_t)rstyle;
        if (v >= N434_NRHY || k > 1u) return 0;
        s = bt_style(v);
        o[w++] = 1; w += ed_put2(o + w, v); o[w++] = (uint8_t)k; w += pg_put4(o + w, bt_sum(s)); o[w++] = s->length ? s->length : 16; o[w++] = s->nrows;
        o[w++] = (uint8_t)((s == &pl.rec.st && !n434_style_same(s, pl.rstyles[v]) ? BT_F_ED : 0) | (ov_own(0, (int32_t)v) ? BT_F_OWN : 0));
        for (i = k * BT_PART; i < s->nrows && i < (k + 1u) * BT_PART; i++) { o[w++] = s->orig[i] & 127u; for (v = 0; v < N434_ARP_STEPS; v++) o[w++] = s->grid[i][v] & 127u; }
        break;
    case 0x28: {
        int32_t no = 0, x;
        if (n < 2u) return 0;
        o[w++] = (uint8_t)bt_grid_put(p, n);
        v = ed_get2(p); w += pg_put4(o + w, v < N434_NRHY ? bt_sum(bt_style(v)) : 0u);
        x = ed_now(&no); o[w++] = (uint8_t)x; w += ed_put2(o + w, (uint32_t)no);
        break; }
    case 0x29:
        if (n != 2u) return 0;
        v = ed_get2(p);
        if (v >= N434_NRHY) return 0;
        o[w++] = (uint8_t)pg_flags(); w += ed_put2(o + w, (uint32_t)rstyle); w += ed_put2(o + w, rhy_run && !pl.song_hush ? (uint32_t)pl.rstyle : (uint32_t)BT_NONE);
        s = pl.rhy.style; k = s && s->length ? s->length : 16u;
        o[w++] = (uint8_t)(((uint32_t)pl.rhy.step + k - 1u) % k); o[w++] = (uint8_t)k;
        w += pg_put4(o + w, bt_sum(bt_style(v))); w += pg_put4(o + w, bt_steps_sum());
        o[w++] = (uint8_t)ui_sets[rset].kit; o[w++] = pl.song_on != 0;
        for (i = 0, v = 2166136261u; i < N434_NRHY; i++) v = (v ^ (uint32_t)ov_own(0, (int32_t)i)) * 16777619u;
        w += pg_put4(o + w, v);
        break;
    case 0x2A:
        if (n) return 0;
        memcpy(o + w, rchance, 32); memcpy(o + w + 32, rratch, 32); w += 64u;
        w += bt_locks(o + w);
        break;
    case 0x2B:
        if (n != 64u) return 0;
        for (i = 0, v = ED_OK; i < 32u; i++) if (p[i] > 100u || p[32u + i] < 1u || p[32u + i] > 4u) v = ED_BAD;
        if (live || rc_on || saving) v = ED_LOCKED;
        if (v == ED_OK && (memcmp(rchance, p, 32) || memcmp(rratch, p + 32, 32))) { memcpy(rchance, p, 32); memcpy(rratch, p + 32, 32); settings_dirty = 1; dirty |= D_COLS; }
        o[w++] = (uint8_t)v;
        break;
    case 0x2C:
        if (n != 2u || (v = ed_get2(p)) >= N434_NRHY) return 0;
        if (live || rc_on || saving || pl.song_on) { o[w++] = ED_LOCKED; break; }
        if ((uint32_t)rstyle != v) {
            rstyle = (int32_t)v; send_rhy(); settings_dirty = 1; dirty |= D_HEAD | D_TITLE | D_COLS;
            v = fm1_ms; while (pl.rstyle != rstyle && fm1_ms - v < 50u) platform_poll();
        }
        o[w++] = ED_OK;
        break;
    case 0x2D:
        if (n != 2u || !p[1]) return 0;
        if (rhy_run || live || rc_on || p[0] < N434_DRUM_LO || p[0] >= N434_DRUM_LO + N434_DRUM_N) { o[w++] = ED_LOCKED; break; }
        ev_put(EV_DRUM, p[0], p[1]);
        o[w++] = ED_OK;
        break;
    case 0x2E:
        if (n != 4u) return 0;
        o[w++] = (uint8_t)bt_keep(ed_get2(p), ed_get2(p + 2));
        break;
    case 0x2F:
        if (n != 1u || p[0] >= N434_NRHY / 8) return 0;
        o[w++] = p[0];
        for (i = p[0] * 8u; i < p[0] * 8u + 8u; i++) { o[w++] = (uint8_t)(ov_own(0, (int32_t)i) != 0); w += ed_name(o + w, IS_UBEAT((int32_t)i) ? "" : n434_rhythm_names[i]); }
        break;
    case 0x30:
        if (n != 1u || p[0] >= N434_DRUM_N / 16) return 0;
        o[w++] = p[0];
        for (i = p[0] * 16u; i < p[0] * 16u + 16u; i++) { k = (uint32_t)n434_drum_kits[ui_sets[rset].kit].inst[i].model; w += ed_name(o + w, k < DM_COUNT ? n434_drum_model_names[k] : "-"); }
        break;
    default:
        return cockpit_handle(p - 1, n + 1u, o, w);   /* the live cockpit (app_cockpit.inc) */
    }
    o[w++] = 0xF7;
    return w;
}
