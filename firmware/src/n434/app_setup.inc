/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - SETUPs: storing and loading the four tracks together. SAVE on SEND or TRACKS stores, TRACKS loads; holding SAVE can do both, on any page.
 * Part of n434.c (included there in its place; doesn't compile on its own).
 *
 * A SETUP is all you need to go on playing: the three sounds with their edits, the drum kit, rhythm,
 * patterns of ROLL, the song, volumes, MUTE, SEND, FX TRACK, tempo, swing, groove, scale, transpose and octaves. Rhythms and arpeggios are in it as a number;
 * only what you have edited in them now (GRID, RECORD) comes along itself. From v1.7 on locks, chance and ratchets per step are in it too.
 * From v1.5 on each of the twenty has its own place in flash (setup_store.h), as one SetupRec2 (v1.5: SetupRec); ov_buf is the work buffer
 * (never in use for two things at a time), so one SETUP is read or written at a time and none of them stays in RAM. */
#define N434_DEMOS 1
#include "demo_data.h"
_Static_assert(NLOAD == NSETUP + NDEMO, "app_draw.inc: the number of demos");
#include "setup_read.h"
static uint16_t su_slots[NLOAD][N434FX_PARTS];         /* for the screen */
static char *su_name(char *p, int32_t n) { int demo = n >= (int32_t)NSETUP; return put_u(put(p, demo ? "DEMO " : "SETUP "), (uint32_t)(demo ? n - (int32_t)NSETUP : n) + 1u); }
static int32_t su_to;                                   /* WRITE: the target */
static void su_demo(int32_t n)                          /* a demo came in: its song on the screen, so PLAY plays all of it */
{
    if (n < (int32_t)NSETUP || live) return;
    sec = S_SONG; sec_page[S_SONG] = 0; sg_line = 0; meet = 0; active = -1;
}

static int su_look(int32_t n)                           /* what is really there now, for the screen (leaves it in srec) */
{
    int ok = su_get(n);
    su_used &= ~(1u << n); su_newer &= ~(1u << n);
    if (ok) { su_used |= 1u << n; memcpy(su_slots[n], srec->s.slot, sizeof su_slots[n]); }
    else if (n < (int32_t)NSETUP && ss_ok((uint32_t)n)) su_newer |= 1u << n;   /* (whole, but not ours to read: never written over) */
    return ok;
}
#if !BOARD_SMK37
/* ---- SETUPs of before v1.5: twelve together in slot 2, their patterns and song in a sector each (slots 4..6, v1.3 and v1.4) or
 * together in slot 3 (v1.2, one pattern per track). They are only read until all of them are over: a copy that is cut off starts
 * again. After that the settings use slots 2 and 3 (app_data.inc), the second spare place slot 4. */
#define OLD_NSETUP 12
#define OLD_SETUPS 2u
#define OLD_ROLLS  3u
#define OLD_SEQ(n) (4u * SLOT_SECT + (uint32_t)(n))
_Static_assert(sizeof(Setup) * OLD_NSETUP + 4u <= sizeof ov_buf && OLD_SEQ(OLD_NSETUP) <= NSLOT * SLOT_SECT, "the old places");
_Static_assert(sizeof(Setup) + N434FX_PARTS * sizeof(N434Roll) <= sizeof bank, "bank is the scratch pad here");
static int old_get(int32_t n)                           /* old SETUP n into srec, as a new one: 1 = there is one */
{
    uint8_t *tmp = (uint8_t *)bank, *rolls = tmp + sizeof(Setup);
    int32_t k, ver, have = 0;
    if (slot_load(OLD_SETUPS, ov_buf, sizeof ov_buf) || ov_buf[0] != 'S' || ov_buf[1] < 1u || ov_buf[1] > 2u) return 0;
    ver = ov_buf[1];
    if (ov_buf[4u + (uint32_t)n * sizeof(Setup)] != 1u) return 0;   /* (Setup.used) */
    bank_blob = -1;
    memcpy(tmp, &ov_buf[4u + (uint32_t)n * sizeof(Setup)], sizeof(Setup));
    if (slot_sect_load(OLD_SEQ(n), sq, sizeof *sq) == 0 && sq->tag == 'Q' && sq->ver == SQ_VER) have = 2;
    else {
        memset(sq, 0, sizeof *sq);
        if (slot_sect_load(OLD_SEQ(n), sq, SQ_V1) == 0 && sq->tag == 'Q' && sq->ver == 1u) { sq->ed = 0; have = 2; }
        else if (slot_load(OLD_ROLLS, ov_buf, sizeof ov_buf) == 0 && ov_buf[0] == 'R' && ov_buf[1] == 1u) {
            memcpy(rolls, &ov_buf[4u + (uint32_t)n * N434FX_PARTS * sizeof(N434Roll)], N434FX_PARTS * sizeof(N434Roll)); have = 1;
        }
    }
    if (have != 2) {
        memset(sq, 0, sizeof *sq);
        for (k = 0; k < N434FX_PARTS && have; k++) memcpy(&sq->pat[k][0], rolls + (uint32_t)k * sizeof(N434Roll), sizeof(N434Roll));   /* (as pattern A) */
    }
    sq->tag = 'Q'; sq->ver = SQ_VER;
    srec->tag = SREC_TAG; srec->ver = SREC_VER; srec->spare[0] = srec->spare[1] = 0;
    memcpy(&srec->s, tmp, sizeof(Setup));
    if (ver == 1) for (k = 0; k < N434FX_PARTS; k++) srec->s.slot[k] = (uint16_t)slot_from_v120(srec->s.slot[k]);   /* (sound numbers of before v1.2.1) */
    return 1;
}
#else
#define OLD_NSETUP 0
static int old_get(int32_t n) { (void)n; return 0; }
#endif
static void su_boot(void)                               /* before the sound starts: finish a save that was cut off, bring over the old SETUPs, look what there is */
{
    int32_t n, told = 0;
    su_used = 0; rg_on = flash_ok;
    for (n = 0; n < (int32_t)NSETUP; n++) {
        if (!ss_ok((uint32_t)n) && flash_ok) {
            uint32_t len = SS_MAX;                       /* (a whole place: what is behind a shorter one is zero) */
            int got = ss_get(SS_SPARE, (uint32_t)n, ov_buf, SS_MAX) == 0 || ss_get(SS_SPARE2, (uint32_t)n, ov_buf, SS_MAX) == 0;
            if (!got && n < OLD_NSETUP) { got = old_get(n); len = sizeof *srec; }
            if (got) {
                if (!told) { told = 1; intro_caption("UPDATE", 0, INTRO_P16, 16); }
                if (ss_put((uint32_t)n, (uint32_t)n, ov_buf, len)) rg_on = 0;   /* (then the old one has to stay) */
            }
        }
        su_look(n);
    }
    for (; n < (int32_t)NLOAD; n++) su_look(n);           /* (the demos) */
    sp_boot(SS_SPARE); sp_boot(SS_SPARE2);
}
static char *su_names(char *p, const uint16_t *sl)      /* "010 081 030" */
{
    int32_t k; char l[5];
    for (k = 0; k < N434FX_PARTS; k++) { slot_label(sl[k], l); if (k) *p++ = ' '; p = put(p, l); }
    return p;
}
static char *su_label(char *p, int32_t n) { return su_used >> n & 1u ? su_names(p, su_slots[n]) : put(p, su_newer >> n & 1u ? NEWER : "EMPTY"); }
static int su_shut(int32_t n)                           /* SETUP n is of a newer N434: say so */
{
    if (!(su_newer >> n & 1u)) return 0;
    saving = 0; put(title_msg, NEWER); title_msg_t = fm1_ms; keep_msg = 1; dirty |= D_ALL;
    return 1;
}

/* ---- the packed patterns of SetupRec2 */
static void pk_put(uint32_t bit, uint32_t v, uint32_t n)   /* n bits of v, the lowest first (the room was cleared) */
{
    for (; n; n--, bit++, v >>= 1) srec2->notes[bit >> 3] |= (uint8_t)((v & 1u) << (bit & 7u));
}
static int roll_new(const N434Roll *r) { return !r->n && r->bars == 1u && r->on; }   /* as n434_roll_init() leaves it */
static uint32_t pk_fill(void)                           /* all patterns into srec2; how many bytes they need (more than PK_ROOM: not all are in) */
{
    uint32_t at = 0, i, bit;
    int32_t k, p;
    for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) {
        const N434Roll *r = &pl.part[k].pat[p];
        uint32_t n = r->n;
        if (roll_new(r)) continue;
        if (at + PK_SIZE(n) <= PK_ROOM) {
            srec2->notes[at] = (uint8_t)((uint32_t)(k * N434_NPAT + p) | (uint32_t)(r->bars >> 1) << 6);
            srec2->notes[at + 1u] = (uint8_t)(n | (r->on ? 128u : 0u));
            for (i = 0, bit = (at + 2u) * 8u; i < n; i++, bit += 26u) {
                const N434RollNote *q = &r->note[i];
                pk_put(bit, q->start | (uint32_t)q->note << 6 | (uint32_t)(q->len - 1u) << 13 | (uint32_t)q->vel << 19, 26u);
            }
        }
        at += PK_SIZE(n);
    }
    return at;
}
static uint32_t ch_fill(uint32_t at)                    /* CHANCE per note into srec2, from byte at on; how many bytes */
{
    uint32_t w = 0, i, any;
    int32_t k, p;
    for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) {
        const N434Roll *r = &pl.part[k].pat[p];
        for (i = 0, any = 0; i < r->n; i++) any |= r->note[i].miss;
        if (!any) continue;
        if (at + w + 1u + (r->n + 1u) / 2u <= PK_ROOM) {
            srec2->notes[at + w] = (uint8_t)(k * N434_NPAT + p);
            for (i = 0; i < r->n; i++) srec2->notes[at + w + 1u + i / 2u] |= (uint8_t)(r->note[i].miss << (i & 1u) * 4u);
        }
        w += 1u + (r->n + 1u) / 2u;
    }
    return w;
}
static void sq_song(int32_t from)
{
    song_get(from, pl.song);
    pl.song_stop = from && sr.stop <= 2u ? sr.stop : 0;
    sg_line = 0; sg_sum = sg_hash();
}
static void sr_wait(void)                               /* until the audio side took the last pattern */
{
    uint32_t t = fm1_ms;
    while (xfer_rbusy && fm1_ms - t < 100u) platform_poll();
}
static int32_t ed_now(int32_t *no)                      /* what is being edited now, as SetupSeq.ed; 0 when it doesn't differ from its number */
{
    int32_t arp = pl.atemp || pl.akeep, part = arp ? pl.atemp_part : -1, i = arp ? pl.atemp_idx : pl.rtemp ? pl.rstyle : pl.ridx;
    if (!arp && !pl.rtemp && !pl.rkeep) return 0;
    if (n434_style_same(&pl.rec.st, ov_get(part >= 0, i))) return 0;
    *no = i;
    return part + 2;
}
/* ---- locks, chance, ratchets and sound locks per step (Steps, setup_read.h) */
static Steps st_tmp;                                    /* scratch for the main loop */
static int st_now(Steps *t)                             /* as they are now; 0 = there are none */
{
    int32_t i, k;
    st_empty(t); st_tmp = *t;
    memcpy(t->plock, (const void *)plock, sizeof t->plock); memcpy(t->rchance, rchance, 32); memcpy(t->achance, achance, 32); memcpy(t->rratch, rratch, 32); memcpy(t->slock, (const void *)slock, 32);
    for (i = 0; i < 32; i++) for (k = 0; k < 4; k++) if (t->slock[i] == k + 1) t->sl_slot[k] = (uint16_t)(sl_slot[k] + 1);
    return memcmp(t, &st_tmp, sizeof *t) != 0;
}
static void st_set(void)                                /* they play from now on */
{
    static Steps t;
    int32_t k, st;
    st_get(&t);
    memset((void *)slock, 0, sizeof slock); RING_PUBLISH();   /* (first nothing uses sl_cache any more) */
    for (k = 0; k < 4; k++) { sl_slot[k] = (int32_t)t.sl_slot[k] - 1; if (sl_slot[k] >= 0) slot_patch(sl_slot[k], &sl_cache[k], &st); }
    RING_PUBLISH();
    memcpy((void *)plock, t.plock, sizeof plock); memcpy(rchance, t.rchance, 32); memcpy(achance, t.achance, 32); memcpy(rratch, t.rratch, 32); memcpy((void *)slock, t.slock, 32);
    if (sr.st) motion = sr.play; else if (motion == 2u) motion = 1;
}
/* ---- what is there and isn't in the SETUP you loaded or wrote last (nor stored on its own): LOAD asks before it goes, SAVE blinks */
static uint32_t wk_base[N434FX_PARTS + 3];              /* fingerprints: the sounds, the edited rhythm or arpeggio, the drum kit, the steps */
static uint32_t wk_hash(const void *p, uint32_t n) { const uint8_t *q = p; uint32_t h = 2166136261u; while (n--) h = (h ^ *q++) * 16777619u; return h | 1u; }
static uint32_t wk_snd(int32_t k)
{
    tmp_patch = k == syn ? ui : parked[k].ui;
    tmp_patch.v[P_TEMPO] = 0;
    return wk_hash(&tmp_patch, sizeof tmp_patch);
}
static uint32_t wk_ed(void) { int32_t no = 0, x = ed_now(&no); return x ? wk_hash(&pl.rec.st, sizeof pl.rec.st) + (uint32_t)(x * 256 + no) : 0u; }
static uint32_t wk_kit(void) { return sets_edited ? wk_hash(&ui_sets[rset], sizeof ui_sets[rset]) : 0u; }
static uint32_t wk_steps(void) { static Steps t; return st_now(&t) ? wk_hash(&t, sizeof t) : 0u; }
static void wk_mark(int stored)                         /* now everything is stored (1), or the sounds aren't (0: started empty) */
{
    int32_t k;
    for (k = 0; k < N434FX_PARTS; k++) wk_base[k] = stored ? wk_snd(k) : 0u;
    wk_base[N434FX_PARTS] = wk_ed(); wk_base[N434FX_PARTS + 1] = wk_kit(); wk_base[N434FX_PARTS + 2] = wk_steps();
}
static int ed_other(int32_t *x, int32_t *no)            /* is there edited work (in a SETUP or not: it would leave this one) in a rhythm or arpeggio other than the one on GRID (there is room for one) */
{
    if (g_part() ? own_atemp() : pl.rtemp) return 0;
    *x = ed_now(no);
    return *x != 0;
}
static int wk_open(void)                                /* is there work that would be lost */
{
    int32_t k;
    uint32_t h;
    for (k = 0; k < N434FX_PARTS; k++) if (snd_diff(k) && wk_snd(k) != wk_base[k]) return 1;
    if ((h = wk_ed()) != 0u && h != wk_base[N434FX_PARTS]) return 1;
    if ((h = wk_kit()) != 0u && h != wk_base[N434FX_PARTS + 1]) return 1;
    if ((h = wk_steps()) != 0u && h != wk_base[N434FX_PARTS + 2]) return 1;
    return r_edited != 0;
}
static int snd_open(void)                               /* for the light of SAVE: the sound of this track has edits that aren't stored (looked up now and then) */
{
    static uint32_t t; static int v; static int32_t k = -1;
    if (k == syn && fm1_ms - t < 250u) return v && edited;
    k = syn; t = fm1_ms;
    return v = edited && wk_snd(syn) != wk_base[syn];
}

static void sr_apply(int32_t from)                      /* the patterns and the song: 1 = from srec, 0 = empty */
{
    int32_t k, p;
    ev_put(EV_SONG, 0, 0);                              /* (a song that plays stops here; the patterns go on) */
    for (k = 0; k < N434FX_PARTS; k++) {
        r_sum[k] = 0;
        for (p = 0; p < N434_NPAT; p++) {
            sr_wait();
            sq_get(from, k, p, &xfer_roll);
            r_sum[k] += roll_hash(&xfer_roll) * (2u * (uint32_t)p + 1u);
            if (roll_new(&xfer_roll) && roll_new(&pl.part[k].pat[p])) continue;   /* (empty and it stays so: each one sent takes a block of sound) */
            xfer_rbusy = 1; RING_PUBLISH();
            ev_trk(k, EV_ROLLLOAD, (uint32_t)p, 0);
        }
        roll_pat(k, 0);
    }
    ev_put(EV_TEMPCLR, 0, 0);                           /* (an edited rhythm or arpeggio of before) */
    if (from && sr.ed >= 1u && sr.ed <= N434FX_PARTS + 1u && sr.ed_st->length <= N434_ARP_STEPS && sr.ed_st->nrows <= N434_ARP_ROWS) {
        sr_wait();
        xfer_sty = sr.ed_st; xfer_rbusy = 1; RING_PUBLISH();
        ev_put(EV_TEMPLOAD, (uint32_t)sr.ed - 1u, sr.ed_no);
    }
    sr_wait();                                          /* (so the song has stopped too) */
    sq_song(from);
    r_edited = 0; r_bar = r_bmin = 0;
}
static uint32_t sr_fill(void)                           /* the patterns and the song as they are now, into srec2 (cleared before); 0, or so many notes too many */
{
    static Steps t;
    int32_t no = 0;
    uint32_t need, ch;
    int has = st_now(&t);
    srec2->ed = (uint8_t)ed_now(&no);
    if (srec2->ed) { srec2->ed_no = (uint8_t)no; srec2->ed_st = pl.rec.st; }
    srec2->stop = (uint8_t)pl.song_stop;
    memcpy(srec2->song, pl.song, (uint32_t)sg_count() * sizeof srec2->song[0]);
    need = pk_fill() + (has ? (uint32_t)sizeof t : 0u);
    ch = ch_fill(need);
    if (need + ch > PK_ROOM) return ((need + ch - PK_ROOM) * 8u + 25u) / 26u;
    srec2->spare[0] = (uint8_t)ch; srec2->spare[1] = (uint8_t)(ch >> 8);
    ch = groove_bits(&groove); srec2->spare[2] = (uint8_t)ch; srec2->spare[3] = (uint8_t)(ch >> 8); srec2->spare[4] = (uint8_t)(ch >> 16); srec2->spare[5] = (uint8_t)(ch >> 24);
    srec2->plen = (uint16_t)need;
    if (has) { srec2->plen = (uint16_t)(need - sizeof t); srec2->steps = (uint8_t)(ST_HAS | (motion ? ST_PLAY : 0u)); memcpy(srec2->notes + srec2->plen, &t, sizeof t); }
    return 0;
}
static void sr_stored(void)                             /* they are in flash now */
{
    int32_t k;
    for (k = 0; k < N434FX_PARTS; k++) r_sum[k] = roll_sum(k);
    sg_sum = sg_hash(); r_edited = 0;
    if (sg_old) { sg_old = 0; memset(song_old, 0, sizeof song_old); settings_dirty = 1; }   /* (the song of before v1.3 is safe now) */
}

static int32_t su_kit(const Setup *s)                   /* the drum kit: when it is still the same as K1..K4, then that one; otherwise SU, so that your own K1 and K2 stay. -1: not good */
{
    return s->rset < 4u && !memcmp(&ui_sets[s->rset], &s->set, sizeof s->set) ? s->rset : s->set.kit < (uint8_t)n434_drum_nkits ? SET_SU : -1;
}
static int su_drums(int32_t n)                          /* only the drum kit of SETUP n, as SU (at start-up) */
{
    if (!su_get(n) || srec->s.set.kit >= (uint8_t)n434_drum_nkits) return 0;
    ui_sets[SET_SU] = srec->s.set; isr_sets[SET_SU] = srec->s.set; su_set = n;
    return 1;
}

/* load; whole 0: only the sounds of the tracks in from (at start-up: the rest comes from the settings). 1 = done */
static int su_apply(int32_t n, int whole, uint32_t from)
{
    int32_t k, was_trk = trk, was_syn = syn, tempo;
    if (!su_get(n)) return 0;
    su_clean(&srec->s);
    tempo = from >> PART_LEAD & 1u ? srec->s.v[PART_LEAD][P_TEMPO] : ui.v[P_TEMPO];
    for (k = 0; k < N434FX_PARTS; k++) {
        if (!(from >> k & 1u)) continue;
        trk_set(k);
        slot = srec->s.slot[k];
        slot_patch(slot, &tmp_patch, &cur_state);
        memcpy(ui.v, srec->s.v[k], sizeof ui.v);
        n434_patch_set(&ui, P_TEMPO, tempo);
        tmp_patch.v[P_TEMPO] = ui.v[P_TEMPO];
        edited = memcmp(&tmp_patch, &ui, sizeof ui) != 0;
        memset(ins_mem, 0, sizeof ins_mem);
        hold = 0; ev_trk(k, EV_HOLD, 0, 0);
        send_patch();
    }
    trk_set(was_syn); trk_set(was_trk);
    if (whole) st_set();                                /* (at start-up they come from the settings) */
    sr_apply(1);
    su_cur = su_no = n; su_from = from & 7u;
    for (k = 0; k < N434FX_PARTS; k++) kept[k].slot = -1;
    if (!whole) { static Steps t; wk_mark(1); st_get(&t); wk_base[N434FX_PARTS + 2] = wk_hash(&t, sizeof t); return 1; }
    for (k = 0; k < NTRK; k++) {
        trk_lev[k] = srec->s.level[k]; trk_mute[k] = srec->s.mute >> k & 1u;
        trk_oct[k] = srec->s.oct[k];
        ev_put(EV_LEVEL, (uint32_t)k, (uint32_t)trk_lev[k]); ev_put(EV_TMUTE, (uint32_t)k, (uint32_t)trk_mute[k]);
    }
    octave = trk_oct[trk];
    for (k = 0; k < N434FX_PARTS; k++) { trk_send[k] = srec->s.send[k]; ev_put(EV_SEND, (uint32_t)k, (uint32_t)(trk_send[k] + 1)); }
    fx_trk = srec->s.fx; ev_put(EV_FXTRK, (uint32_t)fx_trk, 0);
    k = su_kit(&srec->s);
    if (k == SET_SU) { ui_sets[SET_SU] = srec->s.set; isr_sets[SET_SU] = srec->s.set; su_set = n; }
    if (k >= 0) rset = k;
    rstyle = srec->s.rstyle; rgrid = srec->s.rgrid; rkeys = srec->s.rkeys;
    send_rhy();
    swing = srec->s.swing; ev_put(EV_SWING, (uint32_t)swing, 0);
    groove_from(&groove, sr.groove); groove_send();
    scale = srec->s.scale; ev_put(EV_TUNE, scale == SC_COLUNDI, 0);
    transp = srec->s.transp;
    sets_edited = 0; settings_dirty = 1;
    wk_mark(1);
    return 1;
}
static void su_new(int32_t n)                           /* an empty SETUP: start with empty patterns and no song; the sounds and the mix stay */
{
    int32_t k;
    sr.st = 0; st_set();
    sr_apply(0);
    if (sg_old) { sg_old = 0; memset(song_old, 0, sizeof song_old); }   /* (the song of before v1.3 doesn't come back either) */
    for (k = 0; k < NTRK; k++) { trk_mute[k] = 0; ev_put(EV_TMUTE, (uint32_t)k, 0); }
    su_cur = su_no = n; su_from = 0; settings_dirty = 1;
    wk_mark(0);
}

/* ---- load, from TRACKS or the SETUP screen: at once, or first a question when there is work that isn't stored */
static int nx_queue(int32_t n);
static int nx_drop(void);
static int32_t nx_n = -1;                               /* the SETUP that waits (-1: none) */
static int nx_again(int32_t n);
static void su_yes(void)
{
    char *p;
    if (su_used >> su_ask & 1u && rhy_run && nx_queue(su_ask)) return;   /* the music plays: it comes in on the beat (app_live.inc) */
    nx_drop();
    if (su_used >> su_ask & 1u && su_apply(su_ask, 1, 7u)) { p = su_name(title_msg, su_ask); put(p, " LOADED"); su_demo(su_ask); }
    else { su_new(su_ask); p = put(title_msg, "NEW: SETUP "); put_u(p, (uint32_t)su_ask + 1u); }
    title_msg_t = fm1_ms; keep_msg = 1; dirty = D_ALL;
}
static void su_load(int32_t n)
{
    dirty = D_ALL;
    if (rc_on) { put(title_msg, "STOP FIRST (REC)"); title_msg_t = fm1_ms; keep_msg = 1; return; }
    if (su_shut(n) || nx_again(n)) return;
    saving = 0;                                         /* (so SAVE, a moment late, can never write over this SETUP) */
    su_no = su_ask = n;
    if (!wk_open()) { su_yes(); return; }
    ask_save(ASK_LOAD);
}
static void su_open(void)                               /* the SETUP screen: the one you are working on, or the first empty one */
{
    int32_t n;
    su_to = su_cur >= 0 ? su_cur : su_no;
    if (su_to >= (int32_t)NSETUP) su_to = 0;             /* (a demo is never written over: the first empty SETUP) */
    if (su_cur < 0 || su_cur >= (int32_t)NSETUP) for (n = 0; n < (int32_t)NSETUP; n++) if (!((su_used | su_newer) >> n & 1u)) { su_to = n; break; }
    if (nx_state == NX_READY) su_to = nx_n;             /* (the one that waits: KNOB 4 again = the next bar, to the left = never mind) */
    saving = 4; meet = 0; active = -1; title_msg[0] = 0; dirty |= D_HEAD | D_TITLE | D_COLS;
}

static int do_save_setup(void)                          /* one SETUP to flash, first the spare place (the sound drops out for ~0.4 s). 0 = done, 1 = not now, 2 = too many notes, 3 = the flash */
{
    int32_t k, rc;
    uint32_t over;
    char *p;
    Setup *const s = &srec->s;
    const int32_t to = su_to;
    if (to >= (int32_t)NSETUP) { saving = 0; put(title_msg, "DEMO: READ ONLY"); title_msg_t = fm1_ms; keep_msg = 1; dirty |= D_ALL; return 1; }
    if (to < 0 || su_shut(to)) return 1;
    if (nx_drop()) { saving = 0; return 1; }              /* (a number that waits could be this one; it came in just now: then this isn't what you wanted to store) */
    memset(ov_buf, 0, SS_MAX);
    srec->tag = SREC_TAG; srec->ver = SREC_VER2;
    trk_oct[trk] = octave;
    s->used = 1; s->rset = (uint8_t)rset; s->rstyle = (uint8_t)rstyle; s->rgrid = (uint8_t)rgrid; s->rkeys = (uint8_t)rkeys;
    s->fx = (uint8_t)fx_trk; s->swing = (uint8_t)swing; s->scale = (uint8_t)scale; s->transp = (int8_t)transp;
    for (k = 0; k < NTRK; k++) { s->level[k] = (uint8_t)trk_lev[k]; s->oct[k] = (int8_t)trk_oct[k]; s->mute |= (uint8_t)(trk_mute[k] << k); }
    s->set = ui_sets[rset];
    for (k = 0; k < N434FX_PARTS; k++) {
        const N434Patch *q = k == syn ? &ui : &parked[k].ui;
        s->send[k] = (int8_t)trk_send[k]; s->slot[k] = (uint16_t)trk_slot(k);
        memcpy(s->v[k], q->v, sizeof s->v[k]); s->v[k][P_TEMPO] = ui.v[P_TEMPO];
    }
    over = sr_fill();
    if (over) {                                         /* nothing is written: what was there stays */
        saving = 0; p = put_u(title_msg, over); put(p, over == 1u ? " NOTE TOO MANY" : " NOTES TOO MANY");
        title_msg_t = fm1_ms; keep_msg = 1; dirty |= D_ALL;
        return 2;
    }
    all_off_ev();
    rc = ss_save((uint32_t)to, srec2, (uint32_t)sizeof *srec2 + srec2->plen + (srec2->steps & ST_HAS ? (uint32_t)sizeof(Steps) : 0u) + (srec2->spare[0] | (uint32_t)srec2->spare[1] << 8));
    if (!su_look(to) && rc == 0) rc = -1;                /* (read back: what is really there) */
    saving = 0;
    if (rc == 0) { sr_stored(); su_no = su_cur = to; su_from = 7u; if (rset == SET_SU) su_set = to; wk_mark(1); p = put(title_msg, "SETUP "); p = put_u(p, (uint32_t)to + 1u); put(p, " WRITTEN"); settings_store(); }   /* (right away: this SETUP comes back after a restart) */
    else put(title_msg, "WRITE ERROR");
    title_msg_t = fm1_ms; dirty |= D_ALL;
    return rc ? 3 : 0;
}

static void draw_save_setup(void)
{
    char a[40], *p;
    uint16_t now[N434FX_PARTS];
    int32_t k, used = su_used >> su_to & 1u, demo = su_to >= (int32_t)NSETUP, shut = su_newer >> su_to & 1u;
    for (k = 0; k < N434FX_PARTS; k++) now[k] = (uint16_t)trk_slot(k);
    cv_begin(240, 64, K_PANEL);
    ut(8, 6, &FONT_S, "NO.", K_BLUE, K_PANEL, 1);
    if (demo) su_name(a, su_to); else put_u(a, (uint32_t)su_to + 1u);
    ut(60, 0, &FONT_L, a, K_RED, K_PANEL, 3);
    p = put(a, used && !demo ? "USED: " : ""); su_label(p, su_to);        /* red: this SETUP is written over */
    ut(8, 40, &FONT_S, a, used && !demo ? K_RED : K_INK, K_PANEL, used && !demo ? 1 : 0);
    cv_blit(0, 76);
    cv_begin(240, 64, K_PANEL);
    p = put(a, "NOW: "); su_names(p, now);
    ut(8, 0, &FONT_S, a, K_INK, K_PANEL, 0);
    ut(8, 16, &FONT_S, "PRESETS = PICK   HOME = BACK", K_BLUE, K_PANEL, 0);
    ut(8, 32, &FONT_S, nx_state == NX_READY && su_to == nx_n ? "KNOB 4 > = NEXT BAR, < = OFF" : shut ? "" : used ? "KNOB 4 > = LOAD" : "KNOB 4 > = START EMPTY", K_BLUE, K_PANEL, 0);
    ut(8, 48, &FONT_S, shut ? "" : demo ? "A DEMO IS ONLY TO LOAD" : used ? "SAVE     = WRITE OVER IT" : "SAVE     = WRITE HERE", K_BLUE, K_PANEL, 0);
    cv_blit(0, 140);
}
static void draw_ask_load(void)                         /* LOAD 3?, LIVE? or another rhythm on GRID: the edits would be gone. SAVE keeps them first, so it never means yes here */
{
    char a[40];
    if (ask == ASK_GRID) put(put(a, ask_who), " HAS EDITS, NOT SAVED."); else put(a, "YOUR EDITS ARE NOT SAVED.");
    cv_begin(240, 64, K_PANEL);
    ut(8, 12, &FONT_S, a, K_RED, K_PANEL, 1);
    cv_blit(0, 76);
    cv_begin(240, 64, K_PANEL);
    ut(8, 0, &FONT_S, ask == ASK_LIVE ? "KNOB 4 > = LIVE, NOT SAVED" : ask == ASK_LOAD && su_used >> su_ask & 1u ? "KNOB 4 > = LOAD, LOSE THEM" : "KNOB 4 > = GO ON, LOSE THEM", K_BLUE, K_PANEL, 0);
    if (ask == ASK_GRID) { put(put(put(a, "KEEP: HOME, PICK "), ask_who), ", SAVE"); ut(8, 20, &FONT_S, a, K_BLUE, K_PANEL, 0); }
    else ut(8, 20, &FONT_S, "SAVE     = SAVE THEM FIRST", K_BLUE, K_PANEL, 0);
    ut(8, 40, &FONT_S, "HOME     = GO BACK", K_BLUE, K_PANEL, 0);
    cv_blit(0, 140);
}
