/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - text, sound numbers and descriptions, button lights, rhythm and recording, settings.
 * Part of n434.c (included there in its place; doesn't compile on its own). */
/* ================================================================ the controls (main loop) */
/* ---- text */
static char *put(char *p, const char *a) { while (*a) *p++ = *a++; *p = 0; return p; }
static char *put_u(char *p, uint32_t v)
{
    char b[10];
    uint32_t n = 0;
    do { b[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}
static char *put_i(char *p, int32_t v)
{
    if (v < 0) { *p++ = '-'; v = -v; } else if (v > 0) *p++ = '+';
    return put_u(p, (uint32_t)v);
}
static char *put_style(char *p, uint32_t v)             /* number of a rhythm, arpeggio or chord: 0 -> "01" */
{
    *p++ = (char)('0' + (v + 1u) / 10u); *p++ = (char)('0' + (v + 1u) % 10u); *p = 0;
    return p;
}
static char *put_tempo(char *p, uint32_t t10)            /* 1200 -> "120.0" */
{
    p = put_u(p, t10 / 10u); *p++ = '.'; *p++ = (char)('0' + t10 % 10u); *p = 0;
    return p;
}

#define NPRE   N434_NPRESETS
#define NUSER  128
#define NSLOTS (NPRE + NUSER)                          /* built in 001.., then the USER places U001..U128 */
#define IS_USER(s) ((s) >= NPRE)
static N434Patch ui;                                    /* copy of the sound, for the screen */
static int32_t slot = 0, octave = 0, hold = 0, nvoices = N434FX_MAX_VOICES, velocity = 100, edited = 0;
static uint32_t dirty;
static int32_t live;                                    /* 1 = LIVE (app_live.inc) */
enum { D_HEAD = 1, D_TITLE = 2, D_COLS = 0x3C, D_FOOT = 0x40, D_ALL = 0x7F };

static void cc_out(uint32_t id, int32_t raw);
static void pset(N434ParamId id, int32_t v)            /* change a parameter (and the sound is edited from then on) */
{
    n434_patch_set(&ui, id, v);
    ev_trk(syn, EV_PARAM, id, ui.v[id]);
    cc_out(id, ui.v[id]);                                       /* (CC out, app_midi.inc) */
    if (!edited || slot >= NPRE) dirty |= D_HEAD;               /* (USER place: the description can change) */
    edited = 1;
}
static void cpy_name(char *d, const char *a) { int i; for (i = 0; i < 12 && a[i]; i++) d[i] = a[i]; d[i] = 0; }

/* ---- places: the built-in sounds first, then the USER places where the player stores sounds */
typedef struct { uint8_t used, need; uint16_t v[N434_NPARAMS]; } UserPatch;   /* need: 0 = every version from v1.8.0 on can play it; more = a newer one (see SREC_NEED) */
#define NEWER "NEEDS NEWER N434"                       /* what is in this place was stored by a newer version: not read, and never written over */
static UserPatch bank[16];                              /* one sector of 16 sounds (blob 0..7) */
static int32_t bank_blob = -1;
static int bank_newer;                                  /* that sector is whole, but not ours to read */
_Static_assert(sizeof bank <= SECTOR_MAX, "16 sounds fit in one sector");

static void bank_read(int32_t b)
{
    if (b == bank_blob) return;
    bank_newer = 0;
    if (blob_load((uint32_t)b, bank, sizeof bank)) { memset(bank, 0, sizeof bank); bank_newer = blob_len((uint32_t)b) != 0; }
    bank_blob = b;
}
static const UserPatch *user_at(int32_t u) { bank_read(u / 16); return &bank[u % 16]; }
static int user_newer(int32_t u) { const UserPatch *e = user_at(u); return bank_newer || (e->used && e->need); }

static void slot_label(int32_t s, char out[5])          /* "001" (built in) or "U001" (USER) */
{
    int32_t n = (s < NPRE ? s : s - NPRE) + 1;
    if (s >= NPRE) *out++ = 'U';
    out[0] = (char)('0' + n / 100); out[1] = (char)('0' + n / 10 % 10); out[2] = (char)('0' + n % 10); out[3] = 0;
}
/* v1.2.1 got 160 built-in sounds in a new order. A number that an earlier version stored (settings, SETUPs)
 * leads here to the same sound in its new place; a USER place stays the same USER place. */
#define NPRE_V120 99
static int32_t slot_from_v120(int32_t s)
{
    static const uint8_t to[NPRE_V120] = {
          0,   1,   2,   3,   4,   9,   5,   6,   8,  11,  13,  45,  37,  30,  29,  23,  33,  40,  36,  20,
         44,  42,  32,  34,  39,  18,  22,  15, 147,  63,  69,  60,  68,  61,  52,  57,  53,  59,  55,  50,
         56,  48,  47,  70,  87,  73,  88,  77,  91,  99,  78,  76,  86,  80,  92,  93,  84,  85,  81,  82,
         74,  72,  79,  90, 104, 105, 126, 129, 120, 125, 121, 127, 116, 117, 119, 118, 103, 101, 106, 143,
        131, 142, 144, 141, 133, 137, 132, 134, 145, 154, 155, 153, 152, 150, 149, 148, 159, 157, 158,
    };
    if (s < 0) return s;                                /* (-1 = empty) */
    return s < NPRE_V120 ? to[s] : s < NPRE_V120 + NUSER ? s - NPRE_V120 + NPRE : 0;
}
_Static_assert(NPRE == 160, "another order or number? then convert the numbers of v1.2.1 here too");
static int32_t slot_wrap(int32_t s) { return (s % NSLOTS + NSLOTS) % NSLOTS; }

/* ---- the description of a USER sound, read from its settings (so no name to type in):
 * which oscillator(s) and waveform, sub, ring or sync, the filter type, SOLO. So it is always right. */
static char *put_wave(char *p, uint32_t w)
{
    static const char *const W[7] = { "SAW", "SQR", "PLS", "PWM", "TRI", "SPC", "NOI" };
    return put(p, W[w < 7u ? w : 0]);
}
static void describe(const uint16_t *v, char *out)
{
    char *p = out;
    uint32_t sw = v[P_OSC_SW], mode = v[P_OSC_MODE], w1 = v[OSC1_WAVE], w2 = v[OSC2_WAVE], f = v[P_FLT_TYPE];
    if (sw == 2u && mode == 1u) p = put(p, "RING");                 /* DUAL + RING */
    else if (sw == 2u && mode == 2u) p = put(p, "SYNC");            /* DUAL + SYNC */
    else if (sw == 2u) {                                            /* DUAL */
        if (w1 == w2) { p = put(p, "2x"); p = put_wave(p, w1); }
        else { p = put_wave(p, w1); *p++ = '+'; p = put_wave(p, w2); }
    } else {                                                        /* one oscillator, with or without sub */
        p = put_wave(p, sw == 1u ? w2 : w1);
        if (v[sw == 1u ? OSC2_SUB : OSC1_SUB]) p = put(p, "+SUB");
    }
    if (f >= 1u && f <= 4u) { static const char *const F[5] = { "", "LPF", "BPF", "HPF", "PEAK" }; *p++ = ' '; p = put(p, F[f]); }
    if (v[P_SOLO] == 0u) p = put(p, " SOLO");                       /* (0 = SOLO, 1 = POLY) */
    *p = 0;
}
static void cur_title(char *out)                                /* what is at the top */
{
    if (slot < NPRE) cpy_name(out, n434_presets[slot].name);    /* built in: the fixed name */
    else describe(ui.v, out);
}

static void send_patch_as(uint32_t on)                  /* the whole sound to the audio; on: the notes that sound go on */
{
    uint32_t t = fm1_ms;
    while (xfer_busy && fm1_ms - t < 100u) platform_poll();   /* (the one before is over within 6 ms as a rule) */
    xfer_patch = ui;
    xfer_busy = 1;
    ev_trk(syn, EV_PATCH, on, 0);
}
static void send_patch(void) { send_patch_as(0); }
/* a place as a sound, without loading it; *st: what is there */
enum { ST_PRESET, ST_EMPTY, ST_USER };                 /* built in, empty USER place (= start sound), stored USER sound */
static void slot_patch(int32_t s, N434Patch *p, int32_t *st)
{
    s = slot_wrap(s);
    if (s < NPRE) { n434_preset_load(s, p); *st = ST_PRESET; }
    else {
        const UserPatch *e = user_at(s - NPRE);
        uint32_t i;
        n434_patch_init(p);
        *st = ST_EMPTY;
        if (!e->used || e->need) return;
        for (i = 0; i < N434_NPARAMS; i++) n434_patch_set(p, (N434ParamId)i, e->v[i]);   /* (limited: safe) */
        *st = ST_USER;
    }
}
static int32_t cur_state;
static uint8_t ins_mem[35][5];                          /* browsing TYPE: the knob settings per type (0 = not visited yet), until the next sound */
/* ---- the tracks: ui, slot, hold, edited, cur_state and ins_mem belong to the chosen synth track; the others are parked here */
static const char *const TRK_N[NTRK] = { "BASS", "CHORDS", "LEAD", "DRUMS" };
static struct { N434Patch ui; int32_t slot, hold, edited, cur_state; uint8_t ins_mem[35][5]; } parked[N434FX_PARTS];
static int32_t trk_oct[NTRK] = { 0, 0, 0, -2 };         /* octave per track (DRUMS: the kick is on the left of the keyboard) */
#define DRUMS_LEVEL 75                                  /* MIX: here everything together stays clean (measured with all drum kits); louder is allowed, it overdrives then */
static int32_t trk_lev[NTRK] = { N434_LEVEL_1, N434_LEVEL_1, N434_LEVEL_1, DRUMS_LEVEL };   /* page MIX */
static int32_t trk_mute[NTRK];                          /* MUTE on MIX (not stored at power-off: after power-on everything sounds) */
static int32_t trk_send[N434FX_PARTS] = { -1, -1, -1 };  /* page SEND: -1 = as the sound says */
static int32_t su_cur = -1, su_set = -1;                /* the SETUP you are working on (-1: none), and that of drum kit SU */
static uint32_t su_from;                                /* bit per synth track: the sound still comes from that SETUP (with its edits) */
static char title_msg[40];                              /* temporary title ("WRITTEN TO U001"), 2 s */
static uint32_t title_msg_t;
static const N434Patch *fx_ui(void) { return syn == fx_trk ? &ui : &parked[fx_trk].ui; }   /* the sound of FX TRACK */
static int32_t trk_slot(int32_t k) { return k == syn ? slot : parked[k].slot; }
static int roll_runs(int32_t k)                         /* a pattern of this track plays along */
{
    const N434Part *q = &pl.part[k];
    const N434Roll *r = &q->pat[q->play < 0 ? 0 : q->play];
    return q->play >= 0 && q->pstep >= 0 && r->n && (r->on || pl.song_on);
}
static int trk_runs(int32_t k) { return k == TRK_DRUMS ? rhy_run != 0 : pl.part[k].arp.running || (rhy_run && roll_runs(k)); }   /* does this track run by itself */
static int others_run(int32_t me) { int32_t k; for (k = 0; k < NTRK; k++) if (k != me && trk_runs(k)) return 1; return 0; }
static void trk_set(int32_t t)                          /* another track; what sounds goes on */
{
    if (t == trk) return;
    trk_oct[trk] = octave; octave = trk_oct[t];
    if (t != TRK_DRUMS && t != syn) {
        uint16_t tempo = ui.v[P_TEMPO];
        parked[syn].ui = ui; parked[syn].slot = slot; parked[syn].hold = hold; parked[syn].edited = edited; parked[syn].cur_state = cur_state;
        memcpy(parked[syn].ins_mem, ins_mem, sizeof ins_mem);
        ui = parked[t].ui; slot = parked[t].slot; hold = parked[t].hold; edited = parked[t].edited; cur_state = parked[t].cur_state;
        memcpy(ins_mem, parked[t].ins_mem, sizeof ins_mem);
        ui.v[P_TEMPO] = tempo;                            /* one tempo for everything */
        syn = t;
        ev_put(EV_SELECT, (uint32_t)t, 0);
    }
    trk = t;
}
/* An edited sound waits here when you turn to another one: turn back to its number and it is there again (one per track). */
static struct { N434Patch p; int32_t slot; uint32_t from; } kept[N434FX_PARTS] = { { .slot = -1 }, { .slot = -1 }, { .slot = -1 } };
static N434Patch tmp_patch;                             /* scratch for the main loop: only good until the next call of anything here */
static int snd_diff(int32_t k)                          /* does the sound of track k differ from its number (the tempo doesn't count) */
{
    const N434Patch *q = k == syn ? &ui : &parked[k].ui;
    int32_t st;
    if (!(k == syn ? edited : parked[k].edited)) return 0;
    slot_patch(trk_slot(k), &tmp_patch, &st);
    tmp_patch.v[P_TEMPO] = q->v[P_TEMPO];
    return memcmp(&tmp_patch, q, sizeof tmp_patch) != 0;
}
static void live_slot(int32_t s)                        /* LIVE: another sound for the same notes. ARP, CHORD and the tempo stay, what sounds goes on */
{
    uint16_t was[sizeof KEEP / sizeof KEEP[0]];
    N434Patch st;
    uint32_t k;
    for (k = 0; k < sizeof KEEP / sizeof KEEP[0]; k++) was[k] = ui.v[KEEP[k]];
    if (kept[syn].slot < 0) { kept[syn].p = ui; kept[syn].slot = slot; }   /* (the sound of the SETUP: turn back and it is there again) */
    slot = slot_wrap(s);
    slot_patch(slot, &ui, &cur_state);
    st = ui;
    if (kept[syn].slot == slot) ui = kept[syn].p;
    for (k = 0; k < sizeof KEEP / sizeof KEEP[0]; k++) ui.v[KEEP[k]] = was[k];
    edited = memcmp(&st, &ui, sizeof ui) != 0;
    memset(ins_mem, 0, sizeof ins_mem);
    send_patch_as(1);
    title_msg[0] = 0; dirty = D_ALL;
}
static void load_slot(int32_t s)                        /* a sound on the chosen synth track */
{
    uint16_t keep_tempo = ui.v[P_TEMPO];
    su_from &= ~(1u << syn);
    slot = slot_wrap(s);
    slot_patch(slot, &ui, &cur_state);
    if (keep_tempo && (syn != PART_LEAD || others_run(syn))) ui.v[P_TEMPO] = keep_tempo;   /* something runs on (rhythm, another track): so does the tempo; BASS and CHORDS always follow */
    edited = 0;
    memset(ins_mem, 0, sizeof ins_mem);
    send_patch();
}

static void turn_slot(int32_t s)                        /* PRESETS: as load_slot, but an edited sound isn't lost */
{
    if (live) { live_slot(s); return; }
    if (snd_diff(syn)) { kept[syn].p = ui; kept[syn].slot = slot; kept[syn].from = su_from & 1u << syn; }
    load_slot(s);
    hold = 0; ev_trk(syn, EV_HOLD, 0, 0);
    title_msg[0] = 0; dirty = D_ALL;
    if (kept[syn].slot != slot) return;
    { uint16_t tempo = ui.v[P_TEMPO]; ui = kept[syn].p; if (syn != PART_LEAD || others_run(syn)) ui.v[P_TEMPO] = tempo; }   /* (the tempo as in load_slot) */
    edited = 1; su_from |= kept[syn].from;
    send_patch();
    put(title_msg, "YOUR EDIT IS BACK"); title_msg_t = fm1_ms;
}
static void slot_reset(void)                            /* the sound as it is stored, without the edits */
{
    kept[syn].slot = -1;
    load_slot(slot);
    put(title_msg, "BACK TO SAVED"); title_msg_t = fm1_ms; dirty = D_ALL;
}

/* ---- button lights: all buttons dim (readable in the dark), the active one full.
 * The FM-1 has one light per button with one line: on/off and dimmer, no choice of colour.
 * SOFT uses Dinghy's glow layer (4 us a scan, falls within the shifting: costs nothing);
 * MID and BRIGHT the background layer (7 and 11 us a column: the input interrupt waits then, which costs CPU time). */
static int32_t light = 1;                               /* 0 OFF, 1 SOFT, 2 MID, 3 BRIGHT */
static void led_bg_key(uint32_t id, int on)
{
#ifdef DINGHY_HOST
    (void)id; (void)on;
#else
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                if (on) fm1_led_bg[p] |= (uint8_t)(1u << r);
                else fm1_led_bg[p] &= (uint8_t)~(1u << r);
            }
#endif
}
static void apply_light(void)
{
    uint32_t id;
    for (id = 0; id < 14u; id++) {                      /* the 14 buttons (not the keys) */
        fm1_led_key_glow(id, light == 1);
        led_bg_key(id, light >= 2);
    }
#ifndef DINGHY_HOST
    fm1_led_bg_ns = light == 3 ? 11000u : light == 2 ? 7000u : 0u;
#endif
}

/* ---- the drum part (main loop side): mirror of isr_sets and the choices */
static N434DrumSet ui_sets[NSET];                       /* K1 K2 (can be stored) K3 K4 (fixed), SU (out of a SETUP) */
static int32_t rset = 2, rstyle = 0, rgrid = 5, rkeys = 1, rtone = 38 - N434_DRUM_LO, sets_edited;
static void send_rhy(void) { ev_put(EV_RHY, (uint32_t)((rset & 3) | rkeys << 2 | rgrid << 3 | (rset == SET_SU) << 7), live ? 256u : (uint32_t)rstyle); }   /* (LIVE: whatever rhythm plays, plays on) */
static void send_tone(int32_t set, int32_t key, int32_t par, int32_t v) { ev_put(EV_DTONE, (uint32_t)((set & 3) << 6 | key), (uint32_t)(par << 8 | (v & 255) | (set == SET_SU) << 15)); }

/* ---- recording (RECORD) and your own styles
 * The recording itself happens in the player (audio side). Here: the choices, and storing. Your own styles are in
 * two "slots" of the store (rhythm 0, arp 1), only the styles you wrote over; 24 of each kind at most. */
static int32_t rc_part = 0, rc_mode = 0, rc_len = 16, rc_on;   /* part 0 rhythm 1 arp; mode 0 realtime 1 step */
static int32_t a_note = 60, g_whold = -1, g_lockl = -1, g_wlocked;
static int32_t g_euk = -1, g_eur, g_ht0;                /* GRID, upper key held: euclidean (hits, rotation), when pressed */
static uint32_t g_wpend;                                /* lower keys that still have to do something when let go */   /* GRID ARP: chosen note; lower key held (p-lock), which knob, it was turned */
static int32_t g_note = 36, g_vel = 110, g_page;        /* GRID: chosen instrument, strength of new hits, steps 1-16 / 17-32 */
static uint32_t g_mute[4];
static uint32_t g_wait, g_t0[27];
static const char *drum_abbr(int32_t note);
static int32_t g_hk = -1, g_hfrom, g_hto, g_hturn;      /* GRID: upper key held (row g_hfrom), INST picks g_hto */                       /* GRID: keys that still have to prove they are really pressed */                              /* muted live (mirror of the player), bit per drum key */
static const int8_t BKEY[27] = { -1, 0, -1, 1, -1, 2, -1, -1, 3, -1, 4, -1, -1, 5, -1, 6, -1, 7, -1, -1, 8, -1, 9, -1, -1, 10, -1 };   /* key -> upper key 0..10 */
static int g_muted(int32_t n) { return n >= 0 && n < 128 && (g_mute[n >> 5] >> (n & 31) & 1u); }
static const int8_t WKEY[27] = { 0, -1, 1, -1, 2, -1, 3, 4, -1, 5, -1, 6, 7, -1, 8, -1, 9, -1, 10, 11, -1, 12, -1, 13, 14, -1, 15 };   /* key -> lower key 0..15 */
static int32_t sv_kind, sv_to, sv_src, sv_edit, sv_from, sv_act;   /* 0 rhythm 1 arp; target number; 0 = this pattern, 1 = the built-in one back; is there an edit; source number; COPY / SWAP / MOVE */
/* ---- your own rhythms and arpeggios, on any number. In memory one after the other in ov_mem, only the rows that are used (a
 * rhythm has 4 or 5 of the 16 as a rule), each still in the shape of an N434ArpStyle: the player points straight at them.
 * There is always room for 24 arpeggios of 9 rows; rhythms can have the rest: 88 of 7 rows (the most a built-in one has). */
#define NOV 24                                          /* arpeggios */
#define OV_MEM 27616                                    /* (leaves about 1 KB of the pool free) */
#define OV_ROW(nr) (18 + 32 * (nr))
#define OV_ARPS (NOV * OV_ROW(9))
_Static_assert(sizeof(N434ArpStyle) == OV_ROW(16) && OV_MEM - OV_ARPS >= N434_NUBEAT * OV_ROW(6) && OV_MEM >= 48 * OV_ROW(16), "room for 88 rhythms and 24 arpeggios, and for everything of before v1.5");
static uint8_t ov_mem[OV_MEM] N434_POOL;
static int32_t ov_used;
static N434ArpStyle ov_a, ov_b;                         /* whole styles to work with: ov_load, do_save_style */
static uint8_t ov_buf[NOV * 531 + 8] N434_POOL __attribute__((aligned(4)));   /* work buffer for what goes to and comes from the flash */
#define OV_N(kind) ((kind) ? 64 : N434_NRHY)            /* this kind has so many style numbers */
#define OV_IN(p) ((const uint8_t *)(p) >= ov_mem && (const uint8_t *)(p) < ov_mem + OV_MEM)
static const N434ArpStyle *ov_builtin(int32_t kind, int32_t idx) { return kind ? &n434_arp_styles[idx] : idx < N434_NRSTY ? &n434_rhythm_styles[idx] : &n434_rhythm_empty; }
static const N434ArpStyle *ov_get(int32_t kind, int32_t idx) { return kind ? pl.styles[idx] : pl.rstyles[idx]; }   /* what is on this number now (your own or built in) */
static int ov_own(int32_t kind, int32_t idx) { return OV_IN(ov_get(kind, idx)); }
static void ov_ref(const N434ArpStyle **r, const uint8_t *old, int32_t n, const N434ArpStyle *now)   /* n bytes at old are gone: what pointed there points to now, what came after moved up */
{
    if ((const uint8_t *)*r == old) *r = now;
    else if (OV_IN(*r) && (const uint8_t *)*r > old) *r = (const N434ArpStyle *)((const uint8_t *)*r - n);
}
static void ov_set(int32_t kind, int32_t idx, const N434ArpStyle *src)   /* src (not in ov_mem, and it fits) on this number; 0 = the built-in one */
{
    const N434ArpStyle *now = ov_builtin(kind, idx);
    uint8_t *old = ov_own(kind, idx) ? ov_mem + ((const uint8_t *)ov_get(kind, idx) - ov_mem) : 0;
    int32_t i, n = old ? OV_ROW(old[1]) : 0, k = src ? OV_ROW(src->nrows) : 0;
    uint32_t f = irq_save();                            /* (the player reads these: ~0.3 ms at most) */
    if (old) { ov_used -= n; for (i = (int32_t)(old - ov_mem); i < ov_used; i++) ov_mem[i] = ov_mem[i + n]; }
    if (src) { now = (const N434ArpStyle *)&ov_mem[ov_used]; memcpy(&ov_mem[ov_used], src, (uint32_t)k); ov_used += k; }
    if (old) {
        for (i = 0; i < 64; i++) ov_ref(&pl.styles[i], old, n, now);
        for (i = 0; i < N434_NRHY; i++) ov_ref(&pl.rstyles[i], old, n, now);
        for (i = 0; i < N434FX_PARTS; i++) ov_ref(&pl.part[i].arp.style, old, n, now);
        ov_ref(&pl.rhy.style, old, n, now); ov_ref(&pl.rhy.next, old, n, now);
    }
    if (kind) pl.styles[idx] = now; else pl.rstyles[idx] = now;
    irq_restore(f);
}
#define IS_UBEAT(i) ((i) >= N434_NRSTY)                 /* one of your own rhythms: U01..U88 */
static const char *rhy_name(int32_t i) { return !IS_UBEAT(i) ? n434_rhythm_names[i] : ov_own(0, i) ? "YOUR BEAT" : "EMPTY"; }
static char *put_rhy(char *p, int32_t i) { if (IS_UBEAT(i)) { *p++ = 'U'; i -= N434_NRSTY; } return put_style(p, (uint32_t)i); }   /* "12" or "U05" */
static char *put_drhy(char *p, int32_t i) { if (!IS_UBEAT(i)) *p++ = 'd'; return put_rhy(p, i); }                          /* "d12" or "U05" */
static int32_t ubeat_free(void) { int32_t i; for (i = N434_NRSTY; i < N434_NRHY; i++) if (!ov_own(0, i)) return i; return -1; }   /* the first empty U number, or -1 */

/* the rhythms in flash: per rhythm its number, length, rows, the note of each row, then per row a bit for every step and a byte
 * for every step that is on. Twice, in BEATS_A and BEATS_B in turns: a save that is cut off leaves the one before. */
#include "beats_read.h"
_Static_assert(BT_MAX <= sizeof ov_buf, "the rhythms fit the work buffer");
static uint8_t ov_newer[2];                             /* the rhythms, the arpeggios: stored by a newer version */
static int32_t bt_cur = -1;                             /* which of the two holds what was saved last (-1: none yet) */
static uint32_t bt_seq;
static int32_t bt_size(const N434ArpStyle *st)
{
    int32_t n = 3 + st->nrows * (1 + (st->length + 7) / 8), r, s;
    for (r = 0; r < st->nrows; r++) for (s = 0; s < st->length; s++) n += st->grid[r][s] != 0;
    return n;
}
static int32_t bt_pack(uint8_t *o, int32_t idx, const N434ArpStyle *st)
{
    int32_t at = 0, r, s;
    o[at++] = (uint8_t)idx; o[at++] = st->length; o[at++] = st->nrows;
    for (r = 0; r < st->nrows; r++) o[at++] = st->orig[r];
    for (r = 0; r < st->nrows; r++) {
        uint8_t *m = &o[at];
        memset(m, 0, (st->length + 7u) / 8u); at += (st->length + 7) / 8;
        for (s = 0; s < st->length; s++) if (st->grid[r][s]) { m[s >> 3] |= (uint8_t)(1u << (s & 7)); o[at++] = st->grid[r][s]; }
    }
    return at;
}
/* what one kind takes with p1 on number i1 and p2 on i2 (0 = the built-in one; i2 -1 = only one changes): 1 = it fits */
static void ov_sum(int32_t kind, int32_t i1, const N434ArpStyle *p1, int32_t i2, const N434ArpStyle *p2, int32_t *count, int32_t *mem, int32_t *fl)
{
    int32_t i;
    *count = *mem = *fl = 0;
    for (i = 0; i < OV_N(kind); i++) {
        const N434ArpStyle *q = i == i1 ? p1 : i == i2 ? p2 : ov_own(kind, i) ? ov_get(kind, i) : 0;
        if (q) { ++*count; *mem += OV_ROW(q->nrows); *fl += bt_size(q); }
    }
}
static int32_t ov_limit(int32_t kind)                   /* bytes of ov_mem this kind can have */
{
    int32_t c, m, f;
    ov_sum(!kind, -1, 0, -1, 0, &c, &m, &f);
    return OV_MEM - (!kind && m < OV_ARPS ? OV_ARPS : m);
}
static int ov_fits(int32_t kind, int32_t i1, const N434ArpStyle *p1, int32_t i2, const N434ArpStyle *p2)
{
    int32_t c, m, f;
    ov_sum(kind, i1, p1, i2, p2, &c, &m, &f);
    return c <= (kind ? NOV : N434_NUBEAT) && m <= ov_limit(kind) && (kind || f + 4 <= (int32_t)BT_MAX);
}
static int32_t ov_free(int32_t kind)                    /* how many more fit for sure, if they have no more than 6 rows (the built-in ones: 3 to 6, one has 7) */
{
    int32_t c, m, f, n, k;
    ov_sum(kind, -1, 0, -1, 0, &c, &m, &f);
    n = (kind ? NOV : N434_NUBEAT) - c;
    k = (ov_limit(kind) - m) / OV_ROW(kind ? 9 : 6); if (k < n) n = k;
    if (!kind) { k = ((int32_t)BT_MAX - 4 - f) / 99; if (k < n) n = k; }
    return n < 0 ? 0 : n;
}
static int ov_write(int32_t kind)                      /* all your own styles of this kind to the store: 0 = done, 2 = write error */
{
    int32_t n = 0, at = 4, i, r;
    for (i = 0; i < OV_N(kind); i++) {                  /* everything of this kind in a row */
        const N434ArpStyle *st = ov_get(kind, i);
        if (!ov_own(kind, i)) continue;
        n++;
        if (!kind) { at += bt_pack(&ov_buf[at], i, st); continue; }
        ov_buf[at++] = (uint8_t)i; ov_buf[at++] = st->length; ov_buf[at++] = st->nrows;
        for (r = 0; r < st->nrows; r++) ov_buf[at++] = st->orig[r];
        for (r = 0; r < st->nrows; r++) { memcpy(&ov_buf[at], st->grid[r], st->length); at += st->length; }
    }
    ov_buf[0] = kind ? (uint8_t)n : 'B'; ov_buf[1] = kind ? 0u : 1u; ov_buf[2] = kind ? 0u : (uint8_t)n; ov_buf[3] = 0;
    all_off_ev();
    if (!kind) {                                        /* over the older of the two, and read back; the first time that is BEATS_B: what v1.4 saved is in A */
        i = bt_cur == 1 ? 0 : 1;
        if (ar_put(BT_AT(i), BEATS_SECT, BT_MAGIC, bt_seq + 1u, ov_buf, (uint32_t)at)) return 2;
        bt_cur = i; bt_seq++;
        return 0;
    }
    memset(&ov_buf[at], 0, sizeof ov_buf - (uint32_t)at);
    sp_put(SP_ARPS, ov_buf, (uint32_t)at);              /* (more than fits there: about 24 long ones of 9 rows) */
    return slot_save((uint32_t)kind, ov_buf, sizeof ov_buf) ? 2 : 0;   /* the full buffer: loading asks for exactly this length */
}
/* change one number, or two at once; p1, p2 not in ov_mem. 0 = done, 1 = no room (nothing changed), 2 = flash error, 3 = of a newer version (nothing changed) */
static int ov_change(int32_t kind, int32_t i1, const N434ArpStyle *p1, int32_t i2, const N434ArpStyle *p2)
{
    int had;
    if (ov_newer[kind != 0]) return 3;
    had = ov_own(kind, i1) || (i2 >= 0 && ov_own(kind, i2));
    if (p1 && n434_style_same(p1, ov_builtin(kind, i1))) p1 = 0;       /* the same as the built-in one: takes no room */
    if (p2 && n434_style_same(p2, ov_builtin(kind, i2))) p2 = 0;
    if (!had && !p1 && !p2) return 0;
    if ((p1 || p2) && !ov_fits(kind, i1, p1, i2, p2)) return 1;
    ov_set(kind, i1, 0);                                /* (first both out, then in: there is never more than fits) */
    if (i2 >= 0) ov_set(kind, i2, 0);
    if (p1) ov_set(kind, i1, p1);
    if (p2) ov_set(kind, i2, p2);
    return ov_write(kind);
}
static void ov_load(void)
{
    N434ArpStyle *const st = &ov_a;
    uint32_t h[2][4];
    int32_t kind, n, k, at, i, len, ok[2];
    for (i = 0; i < 2; i++) ok[i] = ar_check(BT_AT(i), BT_MAX, BT_MAGIC, h[i]) == 0;
    if (ok[0] || ok[1]) {
        bt_cur = ok[0] && ok[1] ? (int32_t)(h[1][2] - h[0][2]) > 0 : ok[1];
        bt_seq = h[bt_cur][2]; len = (int32_t)h[bt_cur][1];
        ov_newer[0] = st_read(BT_AT(bt_cur) + 16u, ov_buf, (uint32_t)len) == 0 && (ov_buf[0] != 'B' || ov_buf[1] != 1u);
        if (ov_buf[0] == 'B' && ov_buf[1] == 1u)
            for (at = 4, k = 0; k < ov_buf[2]; k++) {
                if ((n = bt_unpack(&ov_buf[at], len - at, &i, st)) == 0 || !ov_fits(0, i, st, -1, 0)) break;
                ov_set(0, i, st); at += n;
            }
    }
    for (kind = bt_cur < 0 ? 0 : 1; kind < 2; kind++) {  /* the arpeggios; and the rhythms as v1.0 - v1.4 kept them, until the first save */
        if (slot_load((uint32_t)kind, ov_buf, sizeof ov_buf)) continue;   /* (always stored as the full buffer: loading asks for exactly that length) */
        if (kind && ov_buf[1]) { ov_newer[1] = 1; continue; }   /* (byte 1 is the version, 0 up to now; a later one keeps the length) */
        n = ov_buf[0]; at = 4;
        for (k = 0; k < n && k < NOV; k++) {
            int32_t idx = ov_buf[at], nr = ov_buf[at + 2], r;
            len = ov_buf[at + 1];
            if (idx >= OV_N(kind) || len < 1 || len > 32 || nr > 16) break;
            memset(st, 0, sizeof *st); memset(st->orig, 128, sizeof st->orig);
            st->length = (uint8_t)len; st->nrows = (uint8_t)nr; at += 3;
            for (r = 0; r < nr; r++) st->orig[r] = ov_buf[at++];
            for (r = 0; r < nr; r++) { memcpy(st->grid[r], &ov_buf[at], (size_t)len); at += len; }
            ov_set(kind, idx, st);
        }
    }
}

/* ---- settings: last chosen place, voices, velocity, light, rhythm, the drum kits K1 and K2, PERFORM and groovebox.
 * When this format changes, SETTINGS_VER gets a new number and settings_read() converts the old versions.
 * Each version is the start of the next one, so an older firmware reads that start of a newer record (rg_load): 1 (v1.0.0) had one sound, which goes to LEAD; 2 had no SEND, FX TRACK, MIDI and SETUP;
 * 4 (v1.2.1) is the same as 3, but with the new sound numbers; 5 (v1.7.0) has the SET LIST. */
#define SETTINGS_VER 5u
#define SET_MAX 32
static uint8_t set_list[SET_MAX];                       /* SET LIST: the order for LIVE, as in the settings */
typedef struct {
    uint32_t ver; int32_t slot, nvoices, velocity, light;
    int32_t rset, rstyle, rgrid, rkeys;
    N434DrumSet user[2];
    int32_t clock;                                      /* 0 INT, 1 MIDI, 2 OUT */
    int32_t swing, motion;
    uint8_t song[NSONG][2];
    uint8_t plock[4][32];
    uint8_t rchance[32], achance[32], rratch[32], slock[32];
    int32_t sl_slot[4], scale;
    /* version 2: the tracks (slot above is that of LEAD) */
    int32_t trk, tslot[2]; uint8_t level[NTRK];
    /* version 3 */
    int8_t send[N434FX_PARTS]; uint8_t fx, multi; int8_t su_cur, su_set; uint8_t su_from;
    /* version 5 */
    uint8_t set_list[SET_MAX] __attribute__((aligned(4)));   /* SETUP + 1; 0 = the end */
} Settings;
#define SETTINGS_V4 ((uint32_t)offsetof(Settings, set_list))   /* (and version 3) */
_Static_assert(SETTINGS_V4 == 1024u, "the settings of v1.6 must stay readable");
_Static_assert(offsetof(Settings, user) == 36u && sizeof(N434DrumSet) == 322u && offsetof(N434DrumSet, kit) == 0u && sizeof(Settings) == 1056u, "n434-backup.html (without) empties K1, K2 and the SET LIST in here");
#define SETTINGS_V2 ((uint32_t)offsetof(Settings, send))
#define SETTINGS_V1 ((uint32_t)offsetof(Settings, trk))   /* the length of version 1 */
static int32_t swing = 50, clock_out;                  /* PERFORM: swing %, MIDI clock out */
static N434Groove groove = { .amount = 100 };           /* GROOVE */
static int32_t lf_cut, lf_reso;                         /* LIVE FX: FILTER -64..64, RESO */
static void groove_send(void) { uint32_t g = groove_bits(&groove); ev_trk((int32_t)(g >> 24), EV_GROOVE, g >> 16 & 255u, g & 0xFFFFu); }
static int32_t settings_dirty;                          /* SETTINGS or RHYTHM changed: store when you leave */
static uint32_t trk_stored = 0;                         /* the tracks as they are in the stored settings now */
static uint32_t trk_sig(void)                           /* fingerprint of everything stored with the tracks */
{
    uint32_t h = (uint32_t)trk + 1u; int32_t k;
    for (k = 0; k < N434FX_PARTS; k++) h = h * 1000003u + (uint32_t)trk_slot(k);
    for (k = 0; k < NTRK; k++) h = h * 1000003u + (uint32_t)trk_lev[k];
    for (k = 0; k < N434FX_PARTS; k++) h = h * 1000003u + (uint32_t)trk_send[k];
    h = h * 1000003u + (uint32_t)(fx_trk | midi_multi << 2 | rset << 3 | (su_cur + 1) << 8 | (su_set + 1) << 16 | (int32_t)su_from << 24);
    return h;
}
/* Settings are stored far more often than anything else: after each other track, sound or volume, at the next quiet moment. One sector of
 * flash takes about 100,000 of those. So from v1.7.1 on they go round eight sectors, a whole record in each; the newest whole one counts,
 * so when the power goes while one is written, the one before it is still there. These are the slots where v1.1 - v1.4 kept their SETUPs:
 * su_boot() lets go of them (rg_on) once all of those are in their new places.
 * SETTINGS_AT itself, where earlier versions keep them, is only read. base is its checksum: when that is another one now, an earlier
 * version was here in between and what it stored is newer. */
static struct { uint32_t base; Settings s; } set_rec;
#define set_buf (set_rec.s)                             /* what goes to or comes from the flash: never both at a time */
#define RG_N 8u
#define RG_AT(i) (SLOTS_AT + (2u * SLOT_SECT + (uint32_t)(i)) * 0x1000u)
#define RG_MAGIC (STORE_MAGIC ^ 0x53544553u)            /* "SETS" */
_Static_assert(sizeof set_rec <= 0x1000u - 16u && RG_AT(RG_N) <= SETUPS_AT, "the settings go round in slots 2 and 3");
static int32_t rg_cur = -1;                             /* the newest one (-1: none) */
static uint32_t rg_seq, rg_crc;                         /* its number; the checksum of what was stored last (0: not yet) */
static uint32_t rg_base(void) { uint32_t h[3]; return st_read(SETTINGS_AT, h, sizeof h) || h[0] != STORE_MAGIC ? 0u : h[2]; }
static int rg_load(void)                                /* the newest one into set_rec: 1 = there is one */
{
    uint32_t h[4];
    int32_t i;
    rg_cur = -1; rg_seq = 0;
    for (i = 0; i < (int32_t)RG_N; i++)
        if (ar_check(RG_AT(i), 0x1000u - 16u, RG_MAGIC, h) == 0 && h[1] >= sizeof set_rec && (rg_cur < 0 || (int32_t)(h[2] - rg_seq) > 0)) { rg_cur = i; rg_seq = h[2]; }
    return rg_cur >= 0 && st_read(RG_AT(rg_cur) + 16u, &set_rec, sizeof set_rec) == 0 && set_buf.ver >= SETTINGS_VER;
}
static int rg_store(void)                               /* set_rec over the oldest one; a sector that is worn out is passed over */
{
    uint32_t i, at;
    for (i = 1; i < RG_N; i++) {                        /* (never over the newest) */
        at = (uint32_t)(rg_cur + (int32_t)i) % RG_N;
        if (ar_put(RG_AT(at), 1u, RG_MAGIC, rg_seq + 1u, &set_rec, sizeof set_rec) == 0) { rg_cur = (int32_t)at; rg_seq++; return 0; }
    }
    return -1;
}
static int settings_store(void)                         /* 0 = done */
{
    Settings *st = &set_buf;
    int32_t k;
    uint32_t crc;
    trk_stored = trk_sig();
    st->trk = trk; st->tslot[PART_BASS] = trk_slot(PART_BASS); st->tslot[PART_CHORDS] = trk_slot(PART_CHORDS);
    for (k = 0; k < NTRK; k++) st->level[k] = (uint8_t)trk_lev[k];
    for (k = 0; k < N434FX_PARTS; k++) st->send[k] = (int8_t)trk_send[k];
    st->fx = (uint8_t)fx_trk; st->multi = (uint8_t)midi_multi; st->su_cur = (int8_t)su_cur; st->su_set = (int8_t)su_set; st->su_from = (uint8_t)su_from;
    st->ver = SETTINGS_VER; st->slot = trk_slot(PART_LEAD); st->nvoices = nvoices; st->velocity = velocity; st->light = light;
    st->rset = rset; st->rstyle = rstyle; st->rgrid = rgrid; st->rkeys = rkeys | (int32_t)(groove_bits(&groove) << 1);   /* (earlier versions only look at bit 0) */
    st->user[0] = ui_sets[0]; st->user[1] = ui_sets[1];
    st->clock = clock_out ? 2 : (int32_t)clock_midi;
    st->swing = swing; st->motion = (int32_t)motion;
    memcpy(st->song, song_old, sizeof st->song);
    memcpy(st->plock, (const void *)plock, sizeof st->plock);
    memcpy(st->rchance, rchance, 32); memcpy(st->achance, achance, 32); memcpy(st->rratch, rratch, 32); memcpy(st->slock, (const void *)slock, 32);
    memcpy(st->sl_slot, sl_slot, sizeof st->sl_slot); st->scale = scale;
    memcpy(st->set_list, set_list, sizeof st->set_list);
    settings_dirty = 0;
    set_rec.base = rg_base();
    crc = ss_crc(~0u, (const uint8_t *)&set_rec, sizeof set_rec) | 1u;
    if (crc == rg_crc) return 0;                        /* (turned, and back again: it is there already) */
    if (rg_on) k = rg_store();
    else { sp_put(SP_SETTINGS, st, sizeof *st); k = settings_save(st, sizeof *st); }
    rg_crc = k ? 0u : crc;
    return k;
}

#define SLOT_BASS   11                                  /* 012 SUB BASS */
#define SLOT_CHORDS 131                                 /* 132 ORGAN STAB */
static void boot_slot(int32_t t, int32_t s, int32_t dflt) { trk_set(t); load_slot(s < 0 || s >= NSLOTS ? dflt : s); }
static void settings_slots(Settings *st)                /* sound numbers of before v1.2.1 */
{
    int32_t k;
    st->slot = slot_from_v120(st->slot);
    for (k = 0; k < 2; k++) st->tslot[k] = slot_from_v120(st->tslot[k]);
    for (k = 0; k < 4; k++) st->sl_slot[k] = slot_from_v120(st->sl_slot[k]);
}
static int settings_old(Settings *st)                   /* SETTINGS_AT, of any version. 1 = read, 0 = nothing (or unreadable) */
{
    int32_t k;
    if (settings_load(st, sizeof *st) == 0 && st->ver == SETTINGS_VER) return 1;
    memset(st, 0, sizeof *st);
    if (settings_load(st, SETTINGS_V4) == 0 && st->ver == 4u) return 1;
    if (settings_load(st, SETTINGS_V4) == 0 && st->ver == 3u) { settings_slots(st); return 1; }
    memset(st, 0, sizeof *st);
    for (k = 0; k < N434FX_PARTS; k++) st->send[k] = -1;
    st->fx = PART_LEAD; st->su_cur = st->su_set = -1;
    if (settings_load(st, SETTINGS_V2) == 0 && st->ver == 2u) { settings_slots(st); return 1; }
    if (settings_load(st, SETTINGS_V1) == 0 && st->ver == 1u) {   /* of v1.0.0: the sound on LEAD, the rest as in a fresh start */
        settings_slots(st);
        st->trk = PART_LEAD; st->tslot[PART_BASS] = SLOT_BASS; st->tslot[PART_CHORDS] = SLOT_CHORDS;
        for (k = 0; k < NTRK; k++) st->level[k] = k == TRK_DRUMS ? DRUMS_LEVEL : N434_LEVEL_1;
        return 1;
    }
    memset(st, 0, sizeof *st);
    return 0;
}
static int settings_read(Settings *st)                  /* the newest there are; st is &set_buf */
{
    if (rg_load() && set_rec.base == rg_base()) return 1;
    return settings_old(st) || rg_load();
}
static void sp_boot(uint32_t place)                               /* before anything is read: finish what was cut off (setup_store.h, sp_put) */
{
    uint32_t h[4], b;
    if (ss_check(place, h) || h[2] < SP_SETTINGS) return;
    b = h[2] - SP_SOUNDS;
    if (h[2] == SP_SETTINGS) {
        if (h[1] <= sizeof set_buf && !settings_read(&set_buf) && ss_get(place, h[2], &set_buf, sizeof set_buf) == 0) settings_save(&set_buf, h[1]);
    } else if (h[2] == SP_ARPS) {
        if (slot_load(1, ov_buf, sizeof ov_buf) && ss_get(place, h[2], ov_buf, sizeof ov_buf) == 0) slot_save(1, ov_buf, sizeof ov_buf);
    } else if (b < NBLOB && h[1] == sizeof bank && !blob_len(b)) {
        bank_blob = -1;
        if (ss_get(place, h[2], bank, sizeof bank) == 0) blob_save(b, bank, sizeof bank);
    }
}
static int su_apply(int32_t n, int whole, uint32_t from);
static int su_drums(int32_t n);
static void song_convert(void);
static void settings_boot(void)                         /* at start-up: read, apply, stored styles, the last place */
{
    const Settings *st = &set_buf;
    int32_t k, ok;
    for (k = 0; k < NSET; k++) { n434_drumset_init(&ui_sets[k], k < 4 ? k : 2); isr_sets[k] = ui_sets[k]; }
    memset((void *)plock, 255, sizeof plock);
    ok = settings_read(&set_buf);
    if (ok) {
        clock_midi = st->clock == 1;
        clock_out = st->clock == 2;
        clock_set_sync(!clock_midi);
        swing = st->swing < 50 || st->swing > 75 ? 50 : st->swing;
        for (k = 0; k < SET_MAX && st->set_list[k] && st->set_list[k] <= NSETUP; k++) set_list[k] = st->set_list[k];
        motion = st->motion == 1 ? 1u : 0u;                 /* (REC never starts by itself) */
        memcpy(song_old, st->song, sizeof song_old);
        memcpy((void *)plock, st->plock, sizeof plock);
        ev_put(EV_SWING, (uint32_t)swing, 0);
        for (k = 0; k < 32; k++) {                          /* chance, ratchet, sound locks */
            rchance[k] = st->rchance[k] > 100u ? 100u : st->rchance[k]; achance[k] = st->achance[k] > 100u ? 100u : st->achance[k];
            rratch[k] = st->rratch[k] < 1u || st->rratch[k] > 4u ? 1u : st->rratch[k];
            slock[k] = st->slock[k] > 4u ? 0u : st->slock[k];
        }
        scale = st->scale < 0 || st->scale >= SC_N ? 0 : st->scale;
        ev_put(EV_TUNE, scale == SC_COLUNDI, 0);
        for (k = 0; k < 4; k++) sl_slot[k] = st->sl_slot[k] >= 0 && st->sl_slot[k] < NSLOTS ? st->sl_slot[k] : -1;
        rset = st->rset >= 0 && st->rset < NSET ? st->rset : 2; rstyle = st->rstyle >= 0 && st->rstyle < N434_NRHY ? st->rstyle : 0; rgrid = st->rgrid < 0 || st->rgrid > 8 ? 5 : st->rgrid; rkeys = st->rkeys & 1; groove_from(&groove, (uint32_t)st->rkeys >> 1); groove_send();
        for (k = 0; k < 2; k++) if (st->user[k].kit < (uint8_t)n434_drum_nkits) { ui_sets[k] = st->user[k]; isr_sets[k] = st->user[k]; }
    }
    if (rset == SET_SU && !su_drums(st->su_set)) rset = 2;  /* the drum kit that came along with a SETUP */
    ov_load();                                              /* stored styles (GRID, RECORD) */
    if (ok) for (k = 0; k < 4; k++) {                       /* sound locks: the sounds in their places */
        int32_t sst;
        if (sl_slot[k] >= 0) slot_patch(sl_slot[k], &sl_cache[k], &sst);
        else { int32_t j; for (j = 0; j < 32; j++) if (slock[j] == k + 1) slock[j] = 0; }
    }
    send_rhy();
    if (ok) {
        light = st->light < 0 || st->light > 3 ? 1 : st->light;
        nvoices = st->nvoices < 1 || st->nvoices > N434FX_MAX_VOICES ? N434FX_MAX_VOICES : st->nvoices;
        velocity = st->velocity < 1 || st->velocity > 127 ? 100 : st->velocity;
        ev_put(EV_VOICES, (uint32_t)nvoices, 0); ev_put(EV_VEL, (uint32_t)velocity, 0);
        for (k = 0; k < NTRK; k++) { trk_lev[k] = st->level[k] > 127u ? N434_LEVEL_1 : st->level[k]; ev_put(EV_LEVEL, (uint32_t)k, (uint32_t)trk_lev[k]); }
        boot_slot(PART_BASS, st->tslot[PART_BASS], SLOT_BASS);
        boot_slot(PART_CHORDS, st->tslot[PART_CHORDS], SLOT_CHORDS);
        boot_slot(PART_LEAD, st->slot, 0);                  /* (last: the tempo comes from LEAD) */
        su_apply(st->su_cur, 0, st->su_from);               /* sounds that came out of a SETUP: with everything that was edited in it */
        for (k = 0; k < N434FX_PARTS; k++) { trk_send[k] = st->send[k]; ev_put(EV_SEND, (uint32_t)k, (uint32_t)(trk_send[k] + 1)); }
        fx_trk = st->fx < N434FX_PARTS ? st->fx : PART_LEAD; ev_put(EV_FXTRK, (uint32_t)fx_trk, 0);
        midi_multi = st->multi == 1;
        trk_set(st->trk < 0 || st->trk >= NTRK ? PART_LEAD : st->trk);
        trk_stored = trk_sig();
        song_convert();
    } else { ev_put(EV_LEVEL, TRK_DRUMS, DRUMS_LEVEL); boot_slot(PART_BASS, SLOT_BASS, 0); boot_slot(PART_CHORDS, SLOT_CHORDS, 0); boot_slot(PART_LEAD, 0, 0); }
}

static int32_t saving = 0, save_to = NPRE;              /* WRITE: busy (1 sound, 2 drum kit, 3 style, 4 the SETUP screen, 5 its question LOAD?), and to which place */
static int32_t keep_msg;                                  /* turn() put a message in the title itself; 2 = it stays when you go on turning */
static int32_t kn_mul = 1;                              /* multiplier of the knob that turns now */
#define KN_FAST (kn_mul >= 4)
