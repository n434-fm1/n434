/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - the part of n434-midi.html that plays a SETUP and writes down the notes, as WebAssembly (make.sh puts it in the page).
 *
 * It is the player of the firmware itself (n434_player.c) and the firmware's own way of reading a SETUP (setup_read.h), so songs,
 * arpeggios, chords, swing, groove, chance and ratchets come out as the FM-1 plays them. Only the sound is left out: whatever would start or
 * stop a note goes to the page (note_event), with its place in ticks: 96 a quarter, 384 a bar. */
#define N434_FIRMWARE 1
#include <stddef.h>
#include <stdint.h>
#include "n434_player.h"
#include "n434_presets.h"
#include "n434_arp_data.h"

#ifdef __wasm__
#define EXPORT(name) __attribute__((export_name(#name))) name
__attribute__((import_module("page"), import_name("event"))) void note_event(int kind, int tick, int a, int b);
void *memset(void *d, int c, size_t n) { char *p = d; while (n--) *p++ = (char)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { char *p = d; const char *q = s; while (n--) *p++ = *q++; return d; }
int memcmp(const void *a, const void *b, size_t n) { const unsigned char *p = a, *q = b; for (; n--; p++, q++) if (*p != *q) return *p - *q; return 0; }
#else
#define EXPORT(name) name
void note_event(int kind, int tick, int a, int b);
#endif
enum { EV_OFF_ON = 0, EV_DRUM = 3, EV_CC = 4, EV_LINE = 5, EV_END = 6 };   /* 0..2: a note on that track (b = velocity, 0 = off) */

/* ---- the flash, as the page read it: from the slots up to and including the second copy of the rhythms */
#define STORE_MAGIC 0x3433344Eu                         /* "N434" (n434.c) */
#include "store.h"
#define IMG_AT SLOTS_AT
#define IMG_N (BEATS_B + BEATS_SECT * 0x1000u - IMG_AT)
static uint8_t img[IMG_N];
static const uint8_t flash_ok = 1;
static int st_read(uint32_t off, void *d, uint32_t n) { if (off < IMG_AT || off + n > IMG_AT + IMG_N) return -1; memcpy(d, img + (off - IMG_AT), n); return 0; }
static int fl_erase4k(uint32_t off, uint32_t *took) { (void)off; (void)took; return -1; }   /* (nothing is ever written) */
static int fl_write(uint32_t off, const uint8_t *s, uint32_t n) { (void)off; (void)s; (void)n; return -1; }
static void fm1_wdt_feed(void) {}
#include "setup_store.h"
#include "beats_read.h"
#define NTRK (N434FX_PARTS + 1)
#define NSLOTS (N434_NPRESETS + 128)
#define SC_COLUNDI 11
#define SC_N 12
#define NOV 24
static uint8_t ov_buf[NOV * 531 + 8] __attribute__((aligned(4)));   /* (as in app_data.inc) */
static N434Patch tmp_patch;
#include "setup_read.h"
#include "colundi.h"

/* ---- your own rhythms and arpeggios */
static N434ArpStyle own_rhy[N434_NRHY], own_arp[64];
static uint8_t has_rhy[N434_NRHY], has_arp[64];
static int style_ok(int n, int len, int nr) { return n && len >= 1 && len <= N434_ARP_STEPS && nr <= N434_ARP_ROWS; }
static void old_styles(uint32_t slot, N434ArpStyle *to, uint8_t *has, int max)   /* slot 1: the arpeggios; slot 0: the rhythms of before v1.5 */
{
    const uint32_t at = SLOTS_AT + slot * SLOT_SECT * 0x1000u;
    uint32_t h[3], p = 4;
    int k, r;
    if (st_read(at, h, 12u) || h[0] != (0x544F4C53u ^ STORE_MAGIC) || h[1] != sizeof ov_buf || st_read(at + 12u, ov_buf, sizeof ov_buf) || h[2] != ~ss_crc(~0u, ov_buf, sizeof ov_buf)) return;
    for (k = 0; k < ov_buf[0] && k < NOV; k++) {
        int idx = ov_buf[p], len = ov_buf[p + 1], nr = ov_buf[p + 2];
        N434ArpStyle *st = &to[idx < max ? idx : 0];
        if (idx >= max || !style_ok(1, len, nr) || p + 3u + (uint32_t)(nr + nr * len) > sizeof ov_buf) return;
        memset(st, 0, sizeof *st); memset(st->orig, 128, sizeof st->orig);
        st->length = (uint8_t)len; st->nrows = (uint8_t)nr; p += 3;
        for (r = 0; r < nr; r++) st->orig[r] = ov_buf[p++];
        for (r = 0; r < nr; r++) { memcpy(st->grid[r], &ov_buf[p], (size_t)len); p += (uint32_t)len; }
        has[idx] = 1;
    }
}
static void styles_load(void)                           /* as ov_load in app_data.inc */
{
    uint32_t h[2][4];
    int ok[2], i;
    memset(has_rhy, 0, sizeof has_rhy); memset(has_arp, 0, sizeof has_arp);
    for (i = 0; i < 2; i++) ok[i] = ar_check(BT_AT(i), BT_MAX, BT_MAGIC, h[i]) == 0;
    if (ok[0] || ok[1]) {
        int cur = ok[0] && ok[1] ? (int32_t)(h[1][2] - h[0][2]) > 0 : ok[1];
        int32_t len = (int32_t)h[cur][1], at = 4, n, idx, k;
        static N434ArpStyle st;
        if (st_read(BT_AT(cur) + 16u, ov_buf, (uint32_t)len) == 0 && ov_buf[0] == 'B' && ov_buf[1] == 1u)
            for (k = 0; k < ov_buf[2] && (n = bt_unpack(&ov_buf[at], len - at, &idx, &st)) != 0; k++, at += n) { own_rhy[idx] = st; has_rhy[idx] = 1; }
    } else old_styles(0, own_rhy, has_rhy, N434_NRHY);
    old_styles(1, own_arp, has_arp, 64);
}

/* ---- the player, without sound */
static N434Player pl;
static int now(void) { return pl.rhy.running ? pl.rhy.bars * 384 + pl.rhy.bar : -1; }
static void on_(N434FxSynth *s, int n, int v) { note_event(s == &pl.part[0].synth ? 0 : s == &pl.part[1].synth ? 1 : 2, now(), n, v); }
static void off_(N434FxSynth *s, int n) { on_(s, n, 0); }
static void hit_(N434Drums *d, const N434DrumSet *s, int n, int v) { (void)d; (void)s; note_event(EV_DRUM, now(), n, v); }
#define n434fx_note_on on_
#define n434fx_note_off off_
#define n434_drums_hit hit_
#define n434fx_quiet(a, b) 1
#define n434fx_render(...) ((void)0)
#define n434_effects_insert(...) ((void)0)
#define n434_effects_reverb(...) ((void)0)
#define n434_drums_render(...) ((void)0)
#include "n434_player.c"

static uint8_t rchance[32], achance[32], rratch[32];
static Steps steps;
static int kit, info[13];

uint8_t *EXPORT(image)(void) { return img; }
int EXPORT(image_at)(void) { return (int)IMG_AT; }
int EXPORT(image_size)(void) { return (int)IMG_N; }
int *EXPORT(setup)(int n)                               /* what there is under this number (0 = nothing) */
{
    N434SongLine song[N434_SONG_LINES];
    int i, k, p, notes = 0;
    if (!su_get(n)) return 0;
    su_clean(&srec->s);
    for (k = 0; k < 3; k++) info[k] = srec->s.slot[k] + 1;
    info[3] = srec->s.v[PART_LEAD][P_TEMPO]; info[4] = srec->s.swing; info[5] = srec->s.rstyle; info[6] = srec->s.mute; info[7] = srec->s.scale == SC_COLUNDI;
    song_get(1, song);
    for (i = 0; i < N434_SONG_LINES && song[i].times; i++) ;
    info[8] = i; info[9] = sr.st != 0; info[10] = sr.play && sr.st; info[11] = srec->s.fx;
    for (k = 0; k < 3; k++) for (p = 0; p < N434_NPAT; p++) { static N434Roll r; sq_get(1, k, p, &r); notes += r.n; }
    info[12] = notes;
    return info;
}
int EXPORT(newer)(int n) { return !su_get(n) && ss_ok((uint32_t)n); }   /* there is one, but only a newer version can read it */
const char *EXPORT(drum)(int key)                       /* the name of a drum in the kit of the SETUP that was played last */
{
    int i = key - N434_DRUM_LO;
    return n434_drum_model_names[n434_drum_kits[kit].inst[i < 0 || i >= N434_DRUM_N ? 0 : i].model];
}
int EXPORT(colundi)(int note)                           /* SCALE = COLNDI: the ordinary note nearest to what this one sounds like */
{
    int p = (note << 8) + N434_COLUNDI_P8[note & 127] + 128;
    return p < 0 ? 0 : p >> 8 > 127 ? 127 : p >> 8;
}
static int cc_last[NLANE], step_last;
static void motion(int fx)                              /* the knob movements (locks) of the step that starts now, as perform_block in app_audio.inc */
{
    static const uint16_t ID[NLANE] = { P_CUTOFF, P_RESO, P_FENV_DEPTH, P_AENV_R };
    static const uint8_t CC[NLANE] = { 74, 71, 81, 72 };
    const N434ArpStyle *st = pl.rhy.style;
    int l, s;
    if (!pl.rhy.running || !st || !st->length) return;
    s = (pl.rhy.step + st->length - 1) % st->length;
    if (s == step_last) return;
    step_last = s;
    for (l = 0; l < NLANE; l++) {
        int v = steps.plock[l][s] != 255 ? steps.plock[l][s] : pl.part[fx].synth.patch.v[ID[l]];
        if (v != cc_last[l]) note_event(EV_CC, now(), CC[l], v);
        cc_last[l] = v;
    }
}
static uint32_t dice0 = 1;
void EXPORT(dice)(uint32_t x) { dice0 = x | 1u; }           /* other dice for CHANCE; without it they fall the same each time (the tests) */
int EXPORT(play)(int n, int straight)                   /* SETUP n from beginning to end; straight: without swing and groove. How many bars, 0 = nothing there */
{
    static N434Patch pat;
    int32_t L[16], R[16];
    int k, i, p, m, fx, play, line = -1, bars = 0;
    if (!su_get(n)) return 0;
    su_clean(&srec->s);
    styles_load();                                      /* (this uses ov_buf, so the SETUP is read again) */
    if (!su_get(n)) return 0;
    su_clean(&srec->s);
    n434_player_init(&pl, 44100);
    pl.roll_rnd = dice0;
    if (dice0 != 1u) { pl.rhy.rnd = dice0 * 2654435761u; for (k = 0; k < N434FX_PARTS; k++) pl.part[k].arp.rnd = pl.part[k].arp.hrnd = (dice0 + 2u * (uint32_t)k) * 40503u; }
    for (i = 0; i < N434_NRHY; i++) if (has_rhy[i]) pl.rstyles[i] = &own_rhy[i];
    for (i = 0; i < 64; i++) if (has_arp[i]) pl.styles[i] = &own_arp[i];
    fx = srec->s.fx; play = sr.play && sr.st; kit = srec->s.set.kit < n434_drum_nkits ? srec->s.set.kit : 0;
    n434_swing = straight ? 50 : srec->s.swing;
    if (!straight) { N434Groove g; groove_from(&g, sr.groove); if (dice0 != 1u) pl.grnd = dice0; n434_player_groove(&pl, &g); }
    pl.rtransp = srec->s.transp; pl.rstyle = srec->s.rstyle; pl.rgrid = srec->s.rgrid;
    st_get(&steps);
    memcpy(rchance, steps.rchance, 32); memcpy(achance, steps.achance, 32); memcpy(rratch, steps.rratch, 32);
    pl.rhy.chance = rchance; pl.rhy.ratch = rratch; pl.part[fx].arp.chance = achance;
    n434_player_fx_part(&pl, fx);
    for (k = 0; k < N434FX_PARTS; k++) {
        for (p = 0; p < N434_NPAT; p++) sq_get(1, k, p, &pl.part[k].pat[p]);
        memcpy(pat.v, srec->s.v[k], sizeof pat.v); pat.v[P_TEMPO] = srec->s.v[PART_LEAD][P_TEMPO];
        n434_player_part_patch(&pl, k, &pat);
    }
    if (sr.ed >= 1u && sr.ed <= N434FX_PARTS + 1u && sr.ed_st->length <= N434_ARP_STEPS && sr.ed_st->nrows <= N434_ARP_ROWS) n434_player_temp_load(&pl, sr.ed_st, sr.ed - 2, sr.ed_no);
    song_get(1, pl.song);
    if (!pl.song[0].times) {                            /* no song: every letter that has notes in it, one after the other, with the rhythm */
        for (p = 0, m = 0; p < N434_NPAT; p++) {
            N434SongLine l = { { 0, 0, 0, (uint8_t)(pl.rstyle + 1) }, 0, 1 };
            for (k = 0, i = 0; k < N434FX_PARTS; k++) if (pl.part[k].pat[p].n) { l.pat[k] = (uint8_t)(p + 1); pl.part[k].pat[p].on = 1; i = 1; }
            if (i || (!m && p == N434_NPAT - 1)) pl.song[m++] = l;   /* (no notes at all: just the rhythm) */
        }
    }
    pl.song_stop = 1;
    for (i = 0; i < NLANE; i++) cc_last[i] = -1;
    step_last = -1;
    n434_player_set_ext(&pl, 1);
    n434_player_song_start(&pl, 0);
    for (i = 0; pl.rhy.running && i < 384 * 4 * 16 * 40; i++) {
        if (i) n434_player_ext_ticks(&pl, 1);
        n434_player_render(&pl, L, R, 16);
        if (!pl.rhy.running || !pl.song_on) break;      /* (the end of the song falls on the bar after it) */
        bars = pl.rhy.bars + 1;
        if (pl.song_pos != line) {                      /* a line of the song (without one: a letter) starts */
            const N434SongLine *l = &pl.line;
            line = pl.song_pos;
            for (k = 0, p = 0; k < N434FX_PARTS; k++) if (l->pat[k]) p = l->pat[k];
            note_event(EV_LINE, pl.song_line * 384, line, p);
        }
        if (play) motion(fx);
    }
    note_event(EV_END, bars * 384, 0, 0);
    return bars;
}
