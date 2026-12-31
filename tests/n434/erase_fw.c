/* SPDX-License-Identifier: GPL-3.0-only */
/* For erase_test.js and keep_test.js: the whole firmware on the host, with its storage as one piece of flash of 1 MB in a file.
 *   erase_fw fill FILE KIND   fills it with work of every kind (KIND 0: settings where v1.7.0 kept them, 1: in the eight sectors)
 *   erase_fw look FILE...     starts N434 from each file and says in one line what it finds there
 *   erase_fw work FILE        fills it with work that uses all there is to store (keep_test.js made tests/n434/keep/v1.8.0 of it)
 *   erase_fw dump FILE        starts N434 from the file, loads all of it as you would, and writes out every value
 *   erase_fw newer FILE       the same file as a later version could have left it: N434 must refuse that, and never write over it */
#define main host_main
#include "../../firmware/src/n434.c"
#undef main
#include <sys/wait.h>
static uint8_t FL[0x100000];
static FILE *say;
static void settle(int n) { wav_n = 0; while (n--) platform_poll(); }
static void area_out(uint32_t at, uint32_t magic, const uint8_t *a)
{
    uint32_t h[3] = { magic, (uint32_t)(a[1] | a[2] << 8 | a[3] << 16), 0 };
    if (!a[0]) return;
    h[2] = ~ss_crc(~0u, a + 4, h[1]); memcpy(FL + at, h, 12); memcpy(FL + at + 12, a + 4, h[1]);
}
static void area_in(uint32_t at, uint32_t max, uint32_t magic, uint8_t *a)
{
    uint32_t h[3];
    memcpy(h, FL + at, 12); a[0] = 0;
    if (h[0] != magic || h[1] > max || ~ss_crc(~0u, FL + at + 12, h[1]) != h[2]) return;
    a[0] = 1; a[1] = (uint8_t)h[1]; a[2] = (uint8_t)(h[1] >> 8); a[3] = (uint8_t)(h[1] >> 16); memcpy(a + 4, FL + at + 12, h[1]);
}
#define SLOT_M (0x544F4C53u ^ STORE_MAGIC)
static void own_in(int out)                             /* what lies in host_fl */
{
    uint32_t a;
    for (a = SLOTS_AT; a < BEATS_B + BEATS_SECT * 0x1000u; a += 0x1000u) if (host_at(a, 0x1000u)) { if (out) memcpy(FL + a, host_at(a, 0x1000u), 0x1000u); else memcpy(host_at(a, 0x1000u), FL + a, 0x1000u); }
}
static void start(void)
{
    int k;
    script_n = 0; end_ms = ~0u; host_out = "build/n434/erase_fw";
    n434_player_init(&pl, FS); n434_player_select(&pl, syn); n434_player_fx_part(&pl, fx_trk);
    for (k = 0; k < N434FX_PARTS; k++) { n434_preset_load(0, &isr_patch[k]); n434_player_part_patch(&pl, k, &isr_patch[k]); }
    pl.nx_take = nx_take; pl_ready = 1; su_boot(); settings_boot(); settle(20);
}
static uint32_t rs = 434;
static uint32_t rnd(uint32_t n) { rs = rs * 1103515245u + 12345u; return (rs >> 8) % n; }
static void sound(N434Patch *p) { int i; for (i = 0; i < N434_NPARAMS; i++) n434_patch_set(p, (N434ParamId)i, n434_params[i].min + (int32_t)rnd((uint32_t)(n434_params[i].max - n434_params[i].min) + 1u)); }
static void style(N434ArpStyle *s, int kind, int i) { int k; n434_style_copy(s, ov_builtin(kind, i)); for (k = 0; k < 12; k++) s->grid[rnd(s->nrows)][rnd(s->length)] = (uint8_t)(rnd(3) ? 1 + rnd(127) : 0); }
static void work(void)
{
    static N434ArpStyle st;
    int n, k, p, i;
    start();
    for (i = 0; i < 24; i++) { sound(&ui); ui.v[P_TEMPO] = 1200; save_to = NPRE + i * 5; do_save(); settle(3); }
    for (i = 0; i < 20; i++) { style(&st, 0, i); if (ov_change(0, i & 1 ? i : N434_NRSTY + i * 4, &st, -1, 0)) exit(3); }
    for (i = 0; i < 8; i++) { style(&st, 1, i * 7); if (ov_change(1, i * 7, &st, -1, 0)) exit(3); }
    for (n = 0; n < 12; n++) {
        for (k = 0; k < N434FX_PARTS; k++) { N434Patch *q = k == syn ? &ui : &parked[k].ui; sound(q); trk_send[k] = (int)rnd(128); }
        ui.v[P_TEMPO] = (uint16_t)(600 + rnd(1200));
        for (k = 0; k < NTRK; k++) { trk_lev[k] = (int32_t)rnd(128); trk_mute[k] = rnd(5) == 0; trk_oct[k] = (int32_t)rnd(5) - 2; }
        octave = trk_oct[trk]; fx_trk = (int32_t)rnd(3); swing = 50 + (int32_t)rnd(26); scale = (int32_t)rnd(SC_N); transp = (int32_t)rnd(13) - 6; rset = n % 5; rstyle = (int32_t)rnd(N434_NRHY); rgrid = (int32_t)rnd(6); rkeys = (int32_t)rnd(2);
        ui_sets[4].level = (uint8_t)rnd(100); ui_sets[4].tone[3].tune = (uint8_t)rnd(100);
        groove_from(&groove, n ? rnd(1u << 24) << 2 | rnd(4) : 0); motion = (int)rnd(2);
        for (k = 0; k < NLANE; k++) for (i = 0; i < 32; i++) plock[k][i] = (uint8_t)(n % 3 && rnd(4) == 0 ? rnd(128) : 255);
        for (i = 0; i < 32; i++) { rchance[i] = (uint8_t)(n % 3 && !rnd(3) ? rnd(10) : 0); achance[i] = (uint8_t)(n % 3 && !rnd(3) ? rnd(10) : 0); rratch[i] = (uint8_t)(n % 3 && !rnd(4) ? rnd(4) : 0); slock[i] = (uint8_t)(n % 3 && !rnd(4) ? 1 + rnd(4) : 0); }
        for (i = 0; i < 4; i++) sl_slot[i] = n % 3 ? (int32_t)rnd(NSLOTS) : -1;
        for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) {
            N434Roll *r = &pl.part[k].pat[p];
            n434_roll_init(r); if (rnd(3)) continue;
            r->bars = (uint8_t)(1u << rnd(3)); r->on = rnd(5) != 0;
            for (i = (int)rnd(40); i >= 0; i--) n434_roll_put(r, (int)rnd(64), (int)rnd(128), 1 + (int)rnd(64), 1 + (int)rnd(127));
            if (n & 1) for (i = 0; i < r->n; i++) n434_roll_miss(r, r->note[i].start, r->note[i].note, (int)rnd(15));   /* (TIE after the first step: refused) */
        }
        memset(pl.song, 0, sizeof pl.song);
        for (i = n ? (int)rnd(33) : 0; i > 0; i--) { N434SongLine *l = &pl.song[i - 1]; for (k = 0; k < N434FX_PARTS; k++) l->pat[k] = (uint8_t)rnd(N434_NPAT + 1u); l->pat[k] = (uint8_t)rnd(N434_NRHY + 1u); l->once = (uint8_t)rnd(16); l->times = (uint8_t)(1 + rnd(16)); }
        pl.song_stop = (int)rnd(3);
        su_to = n + (n > 6); do_save_setup(); if (!(su_used >> su_to & 1u) || strncmp(title_msg, "SETUP", 5)) exit(4);
    }
    ui_sets[0].level = 33; ui_sets[1].tone[3].tune = 71; velocity = 77; nvoices = 6; light = 2; motion = 0;
    for (i = 0; i < 9; i++) set_list[i] = (uint8_t)(1 + rnd(12));
    for (i = 0; i < 3; i++) { swing = 60 + i; if (settings_store()) exit(5); }
}
static void bytes(const char *name, const void *p, uint32_t n) { const uint8_t *q = p; fprintf(say, "%s", name); while (n--) fprintf(say, " %d", *q++); fprintf(say, "\n"); }
static void say_style(const char *what, int i, const N434ArpStyle *s)
{
    int r, k;
    fprintf(say, "%s %d length %d", what, i, s->length);
    for (r = 0; r < s->nrows; r++) { fprintf(say, " | %d:", s->orig[r]); for (k = 0; k < s->length; k++) fprintf(say, " %d", s->grid[r][k]); }
    fprintf(say, "\n");
}
#define KEEP_PARAMS 114                                 /* what v1.8.0 has: a later version adds its own behind these */
_Static_assert(N434_NPARAMS >= KEEP_PARAMS, "settings of a sound are never taken away");
static void say_sound(const char *what, int n, const N434Patch *p) { int i; fprintf(say, "%s %d:", what, n); for (i = 0; i < KEEP_PARAMS; i++) fprintf(say, " %d", p->v[i]); fprintf(say, "\n"); }
static void dump(void)
{
    int n, k, p, i;
    fprintf(say, "settings %d %d %d %d\n", nvoices, velocity, light, swing); bytes("set list", set_list, SET_MAX);
    for (k = 0; k < 2; k++) bytes(k ? "K2" : "K1", &ui_sets[k], 322);
    for (k = 0; k < 2; k++) for (i = 0; i < OV_N(k); i++) if (ov_own(k, i)) say_style(k ? "arpeggio" : "rhythm", i, ov_get(k, i));
    for (i = 0; i < NUSER; i++) { N434Patch q; int32_t st; slot_patch(NPRE + i, &q, &st); if (st == ST_USER) say_sound("sound", i + 1, &q); }
    for (n = 0; n < (int)NSETUP; n++) {
        if (!(su_used >> n & 1u)) continue;
        if (!su_apply(n, 1, 7u)) { fprintf(say, "SETUP %d DOES NOT LOAD\n", n + 1); continue; }
        settle(20);
        fprintf(say, "SETUP %d fx %d swing %d scale %d transp %d kit %d rhythm %d %d %d motion %d end %d groove %u\n", n + 1, fx_trk, swing, scale, transp, rset, rstyle, rgrid, rkeys, (int)motion, pl.song_stop, groove_bits(&groove));
        for (k = 0; k < N434FX_PARTS; k++) { say_sound(TRK_N[k], trk_slot(k), k == syn ? &ui : &parked[k].ui); fprintf(say, "send %d\n", trk_send[k]); }
        for (k = 0; k < NTRK; k++) fprintf(say, "%s level %d mute %d oct %d\n", TRK_N[k], trk_lev[k], trk_mute[k], trk_oct[k]);
        bytes("kit", &ui_sets[rset], 322); bytes("locks", (const void *)plock, sizeof plock); bytes("rhythm chance", rchance, 32); bytes("arpeggio chance", achance, 32); bytes("ratchet", rratch, 32); bytes("sound locks", (const void *)slock, 32);
        fprintf(say, "sounds of those %d %d %d %d\n", sl_slot[0], sl_slot[1], sl_slot[2], sl_slot[3]);
        for (i = 0; i < N434_SONG_LINES && pl.song[i].times; i++) fprintf(say, "line %d: %d %d %d %d once %d times %d\n", i + 1, pl.song[i].pat[0], pl.song[i].pat[1], pl.song[i].pat[2], pl.song[i].pat[3], pl.song[i].once, pl.song[i].times);
        for (k = 0; k < N434FX_PARTS; k++) for (p = 0; p < N434_NPAT; p++) {
            const N434Roll *r = &pl.part[k].pat[p];
            if (roll_new(r)) continue;
            fprintf(say, "%s %c bars %d on %d:", TRK_N[k], 'A' + p, r->bars, r->on);
            for (i = 0; i < r->n; i++) fprintf(say, " %d,%d,%d,%d,%d", r->note[i].start, r->note[i].note, r->note[i].len, r->note[i].vel, r->note[i].miss);
            fprintf(say, "\n");
        }
    }
}
/* what a later version may have left behind, each kind as this version must notice it */
static int bad;
#define MUST(c) do { if (!(c)) { bad++; fprintf(say, "FAIL %s\n", #c); } } while (0)
static void newer(void)
{
    static uint8_t was[sizeof host_fl], blob[sizeof host_blob], arps[SLOT_MAX + 4], rec[SS_MAX];
    static N434ArpStyle st;
    static struct { uint32_t base; Settings s; uint8_t more[40]; } big;
    uint32_t h[4];
    int i, two = 0, slot0 = slot;
    /* SETUP 1: a higher version, 2: something in it that this version must know, 3: another kind of record */
    for (i = 0; i < 3; i++) { memset(rec, 0, sizeof rec); MUST(ss_load((uint32_t)i, rec, SS_MAX) == 0); ss_check((uint32_t)i, h); if (i == 0) rec[1] = 3; else if (i == 1) ((SetupRec2 *)rec)->spare[6] = 1; else rec[0] = 'T'; MUST(ss_save((uint32_t)i, rec, h[1]) == 0); }
    /* USER 1-16: longer sounds; U21: one that needs more. The arpeggios and the rhythms: version 2. The settings: a longer record */
    host_blob[0][1]++; { UserPatch *e = (UserPatch *)(void *)(host_blob[1] + 4); MUST(e[4].used); e[4].need = 1; }
    host_slot[1][4 + 1] = 1;
    { int c = ar_check(BT_AT(1), BT_MAX, BT_MAGIC, h) == 0 && (bt_cur == 1); static uint8_t b[BT_MAX]; ar_check(BT_AT(c), BT_MAX, BT_MAGIC, h); st_read(BT_AT(c) + 16u, b, h[1]); b[1] = 2; MUST(ar_put(BT_AT(!c), BEATS_SECT, BT_MAGIC, h[2] + 1u, b, h[1]) == 0); }
    MUST(rg_load()); memcpy(&big, &set_rec, sizeof set_rec); big.s.ver = SETTINGS_VER + 1u; big.s.velocity = 99; memset(big.more, 7, sizeof big.more); MUST(ar_put(RG_AT((rg_cur + 1) % (int)RG_N), 1u, RG_MAGIC, rg_seq + 1u, &big, sizeof big) == 0);
    bank_blob = -1; rg_crc = 0; velocity = 1; start();
    MUST(velocity == 99 && sl_count() == 9);            /* (the settings are read, up to what this version knows) */
    MUST((su_newer & 7u) == 7u && !(su_used & 7u) && su_used >> 3 & 1u && !(su_newer >> 3));
    memcpy(was, host_fl, sizeof was); memcpy(blob, host_blob, sizeof blob); memcpy(arps, host_slot[1], sizeof arps);
    for (i = 0; i < 3; i++) {
        char a[40]; *su_label(a, i) = 0; MUST(!strcmp(a, NEWER));
        su_to = i; saving = 4; do_save_setup(); MUST(!strcmp(title_msg, NEWER) && !saving);
        title_msg[0] = 0; su_load(i); MUST(!strcmp(title_msg, NEWER) && !saving && su_cur != i);
    }
    su_cur = -1; su_open(); MUST(su_to >= 3); saving = 0;
    for (i = 0; i < 16; i++) { save_to = NPRE + i; do_save(); MUST(!strcmp(title_msg, NEWER)); }
    save_to = NPRE + 20; do_save(); MUST(!strcmp(title_msg, NEWER) && slot == slot0);
    for (i = 0; i < 2; i++) { style(&st, i, 3); MUST(ov_newer[i] && ov_change(i, 3, &st, -1, 0) == 3 && !ov_own(i, 3)); }
    MUST(!memcmp(was, host_fl, sizeof was) && !memcmp(blob, host_blob, sizeof blob) && !memcmp(arps, host_slot[1], sizeof arps));   /* not a byte changed */
    { uint8_t m[8] = { 0x7D, 0x4E, 0x34, 0x15, (uint8_t)syn, 3 }, o[64]; MUST(edit_handle(m, 6, o, 0) >= 1 && o[0] == ED_NEWER); }
    save_to = NPRE + 22; do_save(); MUST(!strncmp(title_msg, "WRITTEN", 7));   /* a place next to it: U23, and U21 is still as it was */
    { UserPatch *e = (UserPatch *)(void *)(host_blob[1] + 4); MUST(e[4].used && e[4].need == 1 && !memcmp(&e[4], blob + sizeof host_blob[0] + 4 + 4 * sizeof *e, sizeof *e)); }
    su_to = 13; do_save_setup(); MUST(su_used >> 13 & 1u); start(); MUST((su_newer & 7u) == 7u);
    for (two = 0; two < 3; two++) MUST(ss_ok((uint32_t)two));
    fprintf(say, "newer: %d failed\n", bad);
}
static void look(void)
{
    static N434DrumSet kit;
    int i, sets = 0, snd = 0, own[2] = { 0, 0 }, k, kits = 0;
    for (i = 0; i < (int)NSETUP; i++) sets += su_get(i);
    for (i = 0; i < NUSER; i++) snd += user_at(i)->used == 1;
    for (k = 0; k < 2; k++) for (i = 0; i < OV_N(k); i++) own[k] += ov_own(k, i);
    for (k = 0; k < 2; k++) { n434_drumset_init(&kit, k); kits += memcmp(&kit, &ui_sets[k], sizeof kit) != 0; }
    fprintf(say, "setups=%d sounds=%d beats=%d arps=%d kits=%d list=%d settings=%d\n", sets, snd, own[0], own[1], kits, sl_count(), velocity == 77 && swing == 63);
    settle(50);                                         /* (and it plays) */
    ev_put(EV_RTOG, 0, 0); settle(200);
}
int main(int argc, char **argv)
{
    int i, k;
    FILE *f;
    if (argc < 3 || !(say = fdopen(dup(1), "w")) || !freopen("/dev/null", "w", stdout)) return 2;
    memset(host_fl, 0xFF, sizeof host_fl); memset(FL, 0xFF, sizeof FL);
    if (!strcmp(argv[1], "work")) { work(); goto out; }
    if (!strcmp(argv[1], "fill")) {
        static N434ArpStyle s;
        start();
        for (i = 0; i < 6; i++) { su_to = i * 3; do_save_setup(); settle(20); }
        for (i = 0; i < 128; i += 11) { save_to = NPRE + i; do_save(); settle(5); }
        for (i = 0; i < 5; i++) { n434_style_copy(&s, ov_builtin(0, i)); s.grid[0][1] = 99; if (ov_change(0, 90 + i, &s, -1, 0)) return 3; }
        for (i = 0; i < 4; i++) { n434_style_copy(&s, ov_builtin(1, i)); s.grid[0][1] = 99; if (ov_change(1, 9 + i, &s, -1, 0)) return 3; }
        ui_sets[0].level = 33; ui_sets[1].tone[3].tune = 71; velocity = 77; swing = 63;
        for (i = 0; i < 3; i++) set_list[i] = (uint8_t)(i * 3 + 1);
        if (atoi(argv[3])) { for (i = 0; i < 11; i++) { light = i & 3; if (settings_store()) return 4; } }
        else { memset(host_at(HOST_RG, 0xA000u), 0xFF, 0xA000u); settings_store(); settings_save(&set_buf, sizeof set_buf); memset(host_at(HOST_RG, 0xA000u), 0xFF, 0xA000u); }
    out:
        own_in(1); area_out(SETTINGS_AT, STORE_MAGIC, host_set); area_out(SLOTS_AT + 0x4000u, SLOT_M, host_slot[1]);
        for (i = 0; i < (int)NBLOB; i++) area_out(BLOBS_AT + (uint32_t)i * 0x1000u, STORE_MAGIC, host_blob[i]);
        if (!(f = fopen(argv[2], "wb")) || fwrite(FL, 1, sizeof FL, f) != sizeof FL || fclose(f)) return 5;
        return 0;
    }
    for (k = 2; k < argc; k++) {                        /* (each start in a process of its own) */
        int st = 0; pid_t p;
        fflush(say);
        if ((p = fork()) == 0) {
            if (!(f = fopen(argv[k], "rb")) || fread(FL, 1, sizeof FL, f) != sizeof FL) _exit(6);
            own_in(0); area_in(SETTINGS_AT, SECTOR_MAX, STORE_MAGIC, host_set); area_in(SLOTS_AT + 0x4000u, SLOT_MAX, SLOT_M, host_slot[1]);
            for (i = 0; i < (int)NBLOB; i++) area_in(BLOBS_AT + (uint32_t)i * 0x1000u, SECTOR_MAX, STORE_MAGIC, host_blob[i]);
            start(); if (argv[1][0] == 'd') dump(); else if (argv[1][0] == 'n') newer(); else look(); fflush(say); _exit(0);
        }
        waitpid(p, &st, 0);
        if (st) { fprintf(say, "CRASH %d\n", st); fflush(say); }
    }
    return 0;
}
