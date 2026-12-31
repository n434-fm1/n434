/* SPDX-License-Identifier: GPL-3.0-only */
/* For midi_page_test.js: twenty SETUPs of anything at all (with own rhythms and arpeggios) made by the whole firmware on the host,
 * written as a backup file; and the notes that the firmware, with all its sound, plays for each of them.
 *   midi_ref FILE > notes */
#define N434_PLAYER_HOOK "../../../tests/n434/midi_hook.h"
#define main host_main
#include "../../firmware/src/n434.c"
#undef main
static FILE *notes;
static void ref_event(int kind, int tick, int a, int b) { if (notes) fprintf(notes, "%d %d %d %d\n", kind, tick, a, b); }
static uint32_t rs = 11;
static uint32_t rnd(uint32_t n) { rs = rs * 1103515245u + 12345u; return (rs >> 8) % n; }
static void settle(int n) { wav_n = 0; while (n--) platform_poll(); }
static void style(N434ArpStyle *s, int rows)
{
    int r, i;
    memset(s, 0, sizeof *s); memset(s->orig, 128, sizeof s->orig);
    s->length = (uint8_t)(4 + rnd(29)); s->nrows = (uint8_t)rows;
    for (r = 0; r < rows; r++) { s->orig[r] = (uint8_t)(rows > 4 ? 35 + r * 3 : 60 + r); for (i = 0; i < s->length; i++) if (rnd(4) == 0) s->grid[r][i] = (uint8_t)(1 + rnd(127)); }
}
static void any(int n)
{
    int32_t k, i, q;
    static Steps st; static N434ArpStyle es;
    su_new(n); settle(20);
    for (k = 0; k < N434FX_PARTS; k++) {
        trk_set(k); settle(2); load_slot((int32_t)rnd(160));
        n434_patch_set(&ui, P_ARP_SW, (int32_t)rnd(2)); n434_patch_set(&ui, P_ARP_STYLE, rnd(3) ? (int32_t)rnd(64) : 5 + k); n434_patch_set(&ui, P_ARP_GRID, (int32_t)rnd(9)); n434_patch_set(&ui, P_ARP_MOTIF, (int32_t)rnd(10));
        n434_patch_set(&ui, P_ARP_DUR, (int32_t)rnd(12)); n434_patch_set(&ui, P_CHORD_SW, (int32_t)rnd(2)); n434_patch_set(&ui, P_CHORD_FORM, (int32_t)rnd(64)); n434_patch_set(&ui, P_TEMPO, 900 + (int32_t)rnd(900)); edited = 1; send_patch(); settle(2);
        for (i = 0; i < N434_NPAT; i++) { N434Roll *r = &pl.part[k].pat[i]; n434_roll_init(r); r->bars = (uint8_t)(1u << rnd(3)); for (q = rnd(2) ? 0 : (int32_t)rnd(20); q > 0; q--) n434_roll_put(r, (int)rnd(64), 40 + (int)rnd(30), 1 + (int)rnd(8), 1 + (int)rnd(127)); if (n % 3 == 1) for (q = 0; q < r->n; q++) r->note[q].miss = rnd(15); for (q = 0; q < r->n; q++) if (r->note[q].start && r->note[q].miss == N434_ROLL_TIE) r->note[q].miss = 0; }
        trk_mute[k] = rnd(5) == 0;
    }
    for (i = 0; i < 1 + (int32_t)rnd(6); i++) { N434SongLine l = { { (uint8_t)rnd(17), (uint8_t)rnd(17), (uint8_t)rnd(17), (uint8_t)(rnd(3) ? rnd(89) : 89 + rnd(4)) }, (uint8_t)rnd(16), (uint8_t)(1 + rnd(3)) }; pl.song[i] = l; }
    fx_trk = (int32_t)rnd(3); rstyle = (int32_t)rnd(92); rgrid = (int32_t)rnd(9); swing = 50 + (int32_t)(rnd(2) * rnd(25)); groove_from(&groove, n % 2 ? rs * 5u : 0u); transp = (int32_t)rnd(25) - 12;
    scale = n % 4 == 1 ? SC_COLUNDI : SC_OFF;
    send_rhy(); settle(2);
    st_empty(&st);
    if (n & 1) for (i = 0; i < 32; i++) { if (rnd(4) == 0) st.plock[rnd(NLANE)][i] = (uint8_t)rnd(128); if (rnd(3) == 0) st.rchance[i] = (uint8_t)rnd(101); if (rnd(3) == 0) st.achance[i] = (uint8_t)rnd(101); if (rnd(3) == 0) st.rratch[i] = (uint8_t)(1 + rnd(4)); }
    memcpy((void *)plock, st.plock, sizeof plock); memcpy(rchance, st.rchance, 32); memcpy(achance, st.achance, 32); memcpy(rratch, st.rratch, 32);
    motion = 1;
    if (n % 5 == 2) { style(&es, 6); n434_player_temp_load(&pl, &es, -1, rstyle); }
    if (n % 5 == 3) { style(&es, 3); n434_player_temp_load(&pl, &es, (int)rnd(3), 5); }
    su_to = n; do_save_setup(); settle(20);
    if (!(su_used >> n & 1u)) exit(3);
}
static void region(FILE *f, uint32_t at, uint32_t n, const uint8_t *p, const char *end)
{
    static const char B[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    uint32_t i;
    fprintf(f, "{\"at\":%u,\"sectors\":%u,\"data\":\"", at, n / 4096u);
    for (i = 0; i < n; i += 3) {
        uint32_t v = (uint32_t)p[i] << 16 | (i + 1 < n ? (uint32_t)p[i + 1] << 8 : 0u) | (i + 2 < n ? p[i + 2] : 0u);
        fputc(B[v >> 18], f); fputc(B[v >> 12 & 63], f); fputc(i + 1 < n ? B[v >> 6 & 63] : '=', f); fputc(i + 2 < n ? B[v & 63] : '=', f);
    }
    fprintf(f, "\"}%s", end);
}

int main(int argc, char **argv)
{
    static uint8_t slots[NSLOT * SLOT_SECT * 0x1000u];
    static N434ArpStyle s; static uint32_t r0, a0;
    uint32_t h[3]; int32_t i, k, n;
    FILE *f, *out;
    if (argc < 2 || !(out = fdopen(dup(1), "w")) || !freopen("/dev/null", "w", stdout)) return 2;
    script_n = 0; end_ms = ~0u; host_out = "build/n434/midi_ref";
    n434_player_init(&pl, FS); n434_player_select(&pl, syn); n434_player_fx_part(&pl, fx_trk);
    pl.rhy.chance = rchance; pl.rhy.ratch = rratch; pl.part[fx_trk].arp.chance = achance; pl.nx_take = nx_take;
    r0 = pl.rhy.rnd; a0 = pl.part[0].arp.rnd;
    for (k = 0; k < N434FX_PARTS; k++) { n434_preset_load(0, &isr_patch[k]); n434_player_part_patch(&pl, k, &isr_patch[k]); }
    pl_ready = 1; su_boot(); settings_boot(); settle(20);
    for (i = 0; i < 4; i++) { style(&s, 6); if (ov_change(0, 88 + i, &s, -1, 0)) return 4; }
    for (i = 0; i < 3; i++) { style(&s, 3); if (ov_change(1, 5 + i, &s, -1, 0)) return 5; }
    for (n = 0; n < 20; n++) any(n);
    /* the flash as it would be: the slots (0 is BEATS_A, 1 has the arpeggios), the SETUPs, BEATS_B */
    memset(slots, 0xFF, sizeof slots); memcpy(slots, host_fl, BEATS_SECT * 0x1000u);
    h[0] = 0x544F4C53u ^ STORE_MAGIC; h[1] = (uint32_t)(host_slot[1][1] | host_slot[1][2] << 8); h[2] = ~ss_crc(~0u, host_slot[1] + 4, h[1]);
    memcpy(slots + 0x4000, h, 12); memcpy(slots + 0x400C, host_slot[1] + 4, h[1]);
    if (!(f = fopen(argv[1], "w"))) return 6;
    fprintf(f, "{\"format\":\"n434-backup\",\"version\":1,\"app\":\"N434 %s\",\"made\":\"\",\"regions\":[", N434_VER);
    region(f, SLOTS_AT, sizeof slots, slots, ","); region(f, SETUPS_AT, SETUPS_SECT * 0x1000u, host_fl + 2u * BEATS_SECT * 0x1000u, ","); region(f, BEATS_B, BEATS_SECT * 0x1000u, host_fl + BEATS_SECT * 0x1000u, "]}\n");
    fclose(f);
    for (n = 0; n < 20; n++) {
        su_apply(n, 1, 7u); settle(60);
        pl.song_stop = 1; pl.rhy.rnd = r0; pl.roll_rnd = 1; pl.grnd = 0x2545F491u; for (k = 0; k < N434FX_PARTS; k++) pl.part[k].arp.rnd = pl.part[k].arp.hrnd = a0;
        fprintf(out, "SETUP %d %d %d\n", n, ui.v[P_TEMPO], swing);
        ref_pl = &pl; notes = out; ev_put(EV_SONG, 1, 0); for (i = 0; i < 200 && !pl.rhy.running; i++) settle(1);
        for (i = 0; i < 2000000 && pl.rhy.running; i++) settle(1);
        settle(2); notes = 0; ref_pl = 0;
    }
    return 0;
}
