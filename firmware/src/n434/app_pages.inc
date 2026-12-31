/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - the SET LIST and the patterns of ROLL, read and changed by n434-setlist.html and n434-roll.html over USB. The messages are as in app_edit.inc.
 * Part of n434.c (included there in its place; doesn't compile on its own).
 *
 *   18 LISTS                  -> 18, protocol (1), flags (ED_F_, PG_F_), the 32 lines (SETUP + 1, 0 = the end), which SETUPs there are (3 x 7 bits)
 *   19 LIST 32 lines          -> 19, rc            (not in LIVE)
 *   1A NAMES n                -> 1A, n, for SETUP n * 4 and the 3 after it: the names of BASS, CHORDS and LEAD, each with a 0 (all empty = no SETUP)
 *   1B PATTERNS trk           -> 1B, protocol (1), trk, flags, the synth track on the FM-1, pattern chosen for trk, 16 x (notes, bars, sum (4))
 *   1C PATTERN trk pat        -> 1C, trk, pat, bars, on, sum (4), notes, notes x (start | bit 3 of miss << 6, pitch, length - 1, velocity),
 *                                then CHANCE for two notes a byte: bits 0-2 of miss | those of the next one << 3 (n434_roll.h)
 *   1D PUT trk pat sum(4) bars on notes, notes x (as 1C)
 *                             -> 1D, rc, sum of the pattern now   (sum in the request: as the page read it. Another one now = ED_TRACK: it was changed on the FM-1)
 *   1E HEAR trk pitch vel     -> 1E, rc            (a note, for a moment; not while the music runs)
 *   1F PLACE trk              -> 1F, trk, flags, pattern that sounds (127 = none), its sixteenth, pattern chosen for trk
 *   20 RUN on                 -> 20, rc            (start or stop the music, as PLAY)
 *   21 CHOOSE trk pat         -> 21, rc            (as the knob on ROLL: while the music runs it comes in at the next bar; not while a song runs)
 *   22 STORE n                -> 22, rc, the SETUP you are working on (0 = none, or a demo), which there are (3 x 7 bits), which are of a newer version (3 x 7 bits)
 *                                (n 0..19: the music and all of the FM-1 into that SETUP, as SAVE; 127: only the answer)
 *
 * PUT replaces the pattern in one go, also while the music runs: the audio side takes it between two blocks, and a note that sounds and is no
 * longer in it ends at the next sixteenth (roll_ends). In LIVE and while recording nothing can be changed from the page. */
enum { PG_F_RUN = 32, PG_F_KEEP = 64 };                 /* the music runs; the SET LIST waits to be stored in flash */

static uint32_t pg_flags(void) { return (live ? ED_F_LIVE : 0u) | (rc_on ? ED_F_REC : 0u) | (saving ? ED_F_SAVING : 0u) | (rhy_run ? PG_F_RUN : 0u) | (settings_dirty ? PG_F_KEEP : 0u); }
static uint32_t pg_get4(const uint8_t *p) { return ed_get2(p) | ed_get2(p + 2) << 14; }
static uint32_t pg_put4(uint8_t *o, uint32_t v) { ed_put2(o, v); ed_put2(o + 2, v >> 14); return 4; }
static uint32_t pg_sum(const N434Roll *r) { return roll_hash(r) & 0xFFFFFFFu; }
static void pg_name(int32_t s, char *a)
{
    if (s < NPRE) cpy_name(a, n434_presets[s].name);
    else { const UserPatch *e = user_at(s - NPRE); if (e->used && !e->need) describe(e->v, a); else put(a, "INIT"); }
}
static uint32_t pg_put(const uint8_t *p, uint32_t n)    /* PUT; p: from trk on */
{
    const N434Roll *now;
    uint32_t i, k = p[0], sum = pg_get4(p + 2);
    if (n != 9u + 4u * p[8] + (p[8] + 1u) / 2u || k >= N434FX_PARTS || p[1] >= N434_NPAT || p[8] > N434_ROLL_NOTES || (p[6] != 1u && p[6] != 2u && p[6] != 4u) || p[7] > 1u) return ED_BAD;
    if (live || rc_on || saving) return ED_LOCKED;
    sr_wait();
    if (xfer_rbusy) return ED_LOCKED;
    n434_roll_init(&xfer_roll);
    xfer_roll.bars = p[6]; xfer_roll.on = p[7];
    for (i = 0; i < p[8]; i++) {
        const uint8_t *q = p + 9u + 4u * i;
        const N434RollNote *w = &xfer_roll.note[i];
        const uint32_t c = p[9u + 4u * p[8] + i / 2u], at = q[0] & 63u;
        if (!q[3] || n434_roll_put(&xfer_roll, (int)at, q[1], q[2] + 1, q[3]) || xfer_roll.n != i + 1u || w->len != q[2] + 1u || c > 63u) return ED_BAD;   /* (two on the same place, or past the end) */
        if (n434_roll_miss(&xfer_roll, (int)at, q[1], (int)((c >> (i & 1u) * 3u & 7u) | (uint32_t)(q[0] >> 6) << 3))) return ED_BAD;   /* (TIE only on the first step) */
    }
    now = &pl.part[k].pat[p[1]];
    if (pg_sum(now) != sum && pg_sum(now) != pg_sum(&xfer_roll)) return ED_TRACK;   /* (the same already: asked again after a lost answer) */
    xfer_rbusy = 1; RING_PUBLISH();
    ev_trk((int32_t)k, EV_ROLLLOAD, p[1], 0);
    if ((int32_t)k == syn && p[1] == (uint32_t)r_pat[k]) {   /* (it can be on the screen of ROLL) */
        roll_drop(); r_bmin = 0;
        if (r_bar >= p[6]) r_bar = p[6] - 1;
        dirty |= D_TITLE | D_COLS;
    }
    sr_wait();
    return ED_OK;
}

#include "app_beats.inc"

/* as edit_handle, with p from cmd on */
static uint32_t pages_handle(const uint8_t *p, uint32_t n, uint8_t *o, uint32_t w)
{
    const uint32_t cmd = *p++;
    uint32_t i, k, v;
    char a[32];
    n--;
    switch (cmd) {
    case 0x18:
        if (n) return 0;
        o[w++] = 1; o[w++] = (uint8_t)pg_flags();
        for (i = 0; i < SET_MAX; i++) o[w++] = set_list[i];
        for (i = 0; i < 21u; i += 7u) o[w++] = (uint8_t)((su_used & ((1u << NSETUP) - 1u)) >> i & 127u);
        break;
    case 0x19:
        if (n != SET_MAX) return 0;
        if (live) { o[w++] = ED_LOCKED; break; }
        for (i = 0, v = 0; i < SET_MAX; i++) { if (p[i] > NSETUP || (i && p[i] && !p[i - 1])) v = 1; }
        if (v) { o[w++] = ED_BAD; break; }
        if (memcmp(set_list, p, SET_MAX)) { memcpy(set_list, p, SET_MAX); settings_dirty = 1; if (sl_line > sl_count()) sl_line = sl_count(); dirty |= D_TITLE | D_COLS; }
        o[w++] = ED_OK;
        break;
    case 0x1A:
        if (n != 1u || p[0] >= (NSETUP + 3u) / 4u) return 0;
        o[w++] = p[0];
        for (i = p[0] * 4u; i < p[0] * 4u + 4u; i++) for (k = 0; k < N434FX_PARTS; k++) {
            a[0] = 0;
            if (i < NSETUP && su_used >> i & 1u) pg_name(su_slots[i][k], a);
            w += ed_name(o + w, a);
        }
        break;
    case 0x1B:
        if (n != 1u || p[0] >= N434FX_PARTS) return 0;
        k = p[0];
        o[w++] = 1; o[w++] = (uint8_t)k; o[w++] = (uint8_t)pg_flags(); o[w++] = (uint8_t)syn; o[w++] = (uint8_t)r_pat[k];
        for (i = 0; i < N434_NPAT; i++) { const N434Roll *r = &pl.part[k].pat[i]; o[w++] = r->n; o[w++] = r->bars; w += pg_put4(o + w, pg_sum(r)); }
        break;
    case 0x1C: {
        const N434Roll *r;                              /* (no copy, that is 260 bytes of stack; when it changes meanwhile, the page sees it by the sum) */
        if (n != 2u || p[0] >= N434FX_PARTS || p[1] >= N434_NPAT) return 0;
        r = &pl.part[p[0]].pat[p[1]]; k = r->n;
        o[w++] = p[0]; o[w++] = p[1]; o[w++] = r->bars; o[w++] = r->on != 0; w += pg_put4(o + w, pg_sum(r)); o[w++] = (uint8_t)k;
        for (i = 0; i < k; i++) { o[w++] = (uint8_t)(r->note[i].start | (r->note[i].miss >> 3) << 6); o[w++] = (uint8_t)r->note[i].note; o[w++] = (uint8_t)(r->note[i].len - 1u); o[w++] = r->note[i].vel; }
        for (i = 0; i < k; i += 2u) o[w++] = (uint8_t)((r->note[i].miss & 7u) | (i + 1u < k ? (r->note[i + 1u].miss & 7u) << 3 : 0u));
        break; }
    case 0x1D:
        if (n < 9u) return 0;
        o[w++] = (uint8_t)pg_put(p, n);
        w += pg_put4(o + w, p[0] < N434FX_PARTS && p[1] < N434_NPAT ? pg_sum(&pl.part[p[0]].pat[p[1]]) : 0u);
        break;
    case 0x1E:
        if (n != 3u || p[0] >= N434FX_PARTS || !p[2]) return 0;
        i = (uint32_t)((int32_t)p[1] + transp);
        if (rhy_run || live || rc_on || i > 127u || (rkeys && isr_patch[p[0]].v[P_ARP_SW])) { o[w++] = ED_LOCKED; break; }   /* (RHYTHM KEY: the arp would start the rhythm) */
        roll_hush();
        r_snd = (int32_t)i; r_strk = p[0]; r_skey = -1; r_st = fm1_ms;
        ev_trk(r_strk, EV_NOTE_ON, i, p[2]);
        o[w++] = ED_OK;
        break;
    case 0x1F:
        if (n != 1u || p[0] >= N434FX_PARTS) return 0;
        k = p[0];
        {
            const N434Part *q = &pl.part[k];
            const int32_t at = pl.rstep < 0 || q->play < 0 || !(q->pat[q->play].on || pl.song_on) ? -1 : q->pstep;
            o[w++] = (uint8_t)k; o[w++] = (uint8_t)pg_flags(); o[w++] = (uint8_t)(at < 0 ? 127 : q->play); o[w++] = (uint8_t)(at < 0 ? 0 : at); o[w++] = (uint8_t)r_pat[k];
        }
        break;
    case 0x20:
        if (n != 1u || p[0] > 1u) return 0;
        if (live || rc_on || saving) { o[w++] = ED_LOCKED; break; }
        if (!rhy_run != !p[0]) {
            uint32_t t = fm1_ms;
            ev_put(EV_RTOG, 0, 0);
            while (!rhy_run != !p[0] && fm1_ms - t < 50u) platform_poll();   /* (else the same question, asked again, would turn it back) */
        }
        o[w++] = ED_OK;
        break;
    case 0x22:
        if (n != 1u || (p[0] >= NSETUP && p[0] != 127u)) return 0;
        i = ED_OK;
        if (p[0] < NSETUP) {
            if (live || rc_on || saving) i = ED_LOCKED;
            else if (su_newer >> p[0] & 1u) i = ED_NEWER;
            else { su_to = p[0]; k = (uint32_t)do_save_setup(); i = !k ? ED_OK : k == 1u ? ED_LOCKED : k == 2u ? ED_BAD : ED_FLASH; }
        }
        o[w++] = (uint8_t)i;
        o[w++] = (uint8_t)(su_cur >= 0 && su_cur < (int32_t)NSETUP ? su_cur + 1 : 0);
        for (i = 0; i < 21u; i += 7u) o[w++] = (uint8_t)((su_used & ((1u << NSETUP) - 1u)) >> i & 127u);
        for (i = 0; i < 21u; i += 7u) o[w++] = (uint8_t)(su_newer >> i & 127u);
        break;
    case 0x21:
        if (n != 2u || p[0] >= N434FX_PARTS || p[1] >= N434_NPAT) return 0;
        if (live || rc_on || saving || pl.song_on) { o[w++] = ED_LOCKED; break; }
        if (r_pat[p[0]] != p[1]) { roll_pat(p[0], p[1]); if (p[0] == syn) { roll_drop(); r_bmin = r_bar = 0; dirty |= D_TITLE | D_COLS; } }
        o[w++] = ED_OK;
        break;
    default:
        return beats_handle(p - 1, n + 1u, o, w);        /* the SONG and the rhythms (app_beats.inc) */
    }
    o[w++] = 0xF7;
    return w;
}
