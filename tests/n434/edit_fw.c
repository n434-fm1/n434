/* SPDX-License-Identifier: GPL-3.0-only */
/* For sounds_page_test.js: the whole firmware on the host, that answers the requests of n434-sounds.html.
 * Line in: hex of the bytes between F0 and F7 | "KNOB id value" | "LIVE n" | "REC n". Line out: hex of the answer (F0..F7), "-" or "ok".
 * "SETUP n a b c": SETUP n is there, with these sounds | "NOTE start pitch len vel": drawn on the FM-1, on ROLL | "WAIT n": n ms | "KEEP": store
 * the settings when it is time | "BOOT": the SET LIST as it is in flash | "DOWN trk": the notes of the pattern that sound | "VOICES": how many voices sound.
 * "HIT step key vel", "ARPHIT step note vel": drawn on GRID on the FM-1 | "LINE": a new line at the end on SONG | "RHYTHM?": chosen, plays, is it an
 * edited one, which one waits | "REBOOT n": your own rhythms read from flash again; is n one of them.
 * "LOOP n": n ms with the main loop, as far as it is there | "TURN id n": a knob of the FM-1 | "CK": meters on, pads held
 * by the page, FILL held, FILTER, volume of DRUMS, LIVE | "SAVING0": a question on the screen, called off | "SCREEN": the whole screen as FM-1 Mirror sends it, or "-" when the page didn't ask; then "FB": what is on it | "PAGES": the settings that no page has. "PLAY": a note, measured. "AUDIO id": what the player has for that value on the chosen track. */
#define main host_main
#include "../../firmware/src/n434.c"
#undef main
#include <math.h>
static uint8_t eo[512];
static FILE *say;
static int sm_say(const uint8_t *m, unsigned n) { while (n--) fprintf(say, "%02x", *m++); fprintf(say, " "); return 0; }
static void settle(int n) { wav_n = 0; while (n--) platform_poll(); }
int main(void)
{
    static char line[4096];
    static uint8_t q[2048];
    int k, a, b;
    say = fdopen(dup(1), "w");
    if (!say || !freopen("/dev/null", "w", stdout)) return 2;
    script_n = 0; end_ms = ~0u; host_out = "build/n434/edit_fw";
    memset(host_fl, 0xFF, sizeof host_fl);
    memset(rchance, 100, sizeof rchance); memset(achance, 100, sizeof achance); memset(rratch, 1, sizeof rratch);   /* (as app_main) */
    n434_player_init(&pl, FS); n434_player_select(&pl, syn); n434_player_fx_part(&pl, fx_trk);
    for (k = 0; k < N434FX_PARTS; k++) { n434_preset_load(0, &isr_patch[k]); n434_player_part_patch(&pl, k, &isr_patch[k]); }
    pl.nx_take = nx_take; pl_ready = 1; su_boot(); settings_boot(); settle(20);
    while (fgets(line, sizeof line, stdin)) {
        uint32_t n = 0, i, w = 0;
        if (sscanf(line, "KNOB %d %d", &a, &b) == 2) { pset((N434ParamId)a, b); settle(3); fprintf(say, "ok\n"); }
        else if (sscanf(line, "LIVE %d", &a) == 1) { live = a; fprintf(say, "ok\n"); }
        else if (sscanf(line, "REC %d", &a) == 1) { rc_on = a; fprintf(say, "ok\n"); }
        else if (sscanf(line, "SETUP %d %d %d %d", &a, &b, &k, (int *)&i) == 4) { su_used |= 1u << a; su_slots[a][0] = (uint16_t)b; su_slots[a][1] = (uint16_t)k; su_slots[a][2] = (uint16_t)i; fprintf(say, "ok\n"); }
        else if (sscanf(line, "NOTE %d %d %d %d", &a, &b, &k, (int *)&i) == 4) { roll_put(a, b, k, (int32_t)i); settle(20); fprintf(say, "ok\n"); }
        else if (sscanf(line, "HIT %d %d %d", &a, &b, &k) == 3) { grid_own(); ev_put(EV_GRIDSET, (uint32_t)a, (uint32_t)(b | k << 7)); settle(20); fprintf(say, "ok\n"); }
        else if (sscanf(line, "ARPHIT %d %d %d", &a, &b, &k) == 3) { sec_page[S_GRID] = 1; grid_own(); ev_put(EV_GRIDSET, (uint32_t)a, (uint32_t)(b | k << 7)); settle(20); sec_page[S_GRID] = 0; fprintf(say, "ok\n"); }
        else if (!strncmp(line, "LINE", 4)) { sg_line = sg_count(); sg_new(); settle(5); fprintf(say, "%d\n", (int)sg_count()); }
        else if (!strncmp(line, "RHYTHM?", 7)) fprintf(say, "%d %d %d %d\n", (int)rstyle, pl.rstyle, pl.rtemp, pl.rkeep ? pl.ridx : -1);
        else if (sscanf(line, "REBOOT %d", &a) == 1) { for (k = 0; k < N434_NRHY; k++) pl.rstyles[k] = ov_builtin(0, k); ov_used = 0; ov_load(); fprintf(say, "%d\n", ov_own(0, a)); }
        else if (sscanf(line, "WAIT %d", &a) == 1) { settle(a); fprintf(say, "ok\n"); }
        else if (sscanf(line, "LOOP %d", &a) == 1) { while (a--) { loop_encoders(); loop_watch(); loop_draw(); settle(1); } fprintf(say, "ok\n"); }
        else if (sscanf(line, "TURN %d %d", &a, &b) == 2) { kn_mul = 1; turn(a, b); settle(2); fprintf(say, "ok\n"); }
        else if (!strncmp(line, "SCREEN", 6)) {
            sm_poll(fm1_ms, sm_say);
            if (sm_on()) { dirty = D_ALL; loop_draw(); for (k = 0; k < 240; k++) { if (!sm_rows(fb + 240 * k, 0, (unsigned)k, 240, 1)) return 4; sm_poll(fm1_ms, sm_say); } }
            fprintf(say, "-\n");
        }
        else if (!strncmp(line, "SAVING0", 7)) { saving = 0; dirty = D_ALL; fprintf(say, "ok\n"); }
        else if (!strncmp(line, "FB", 2)) { for (k = 0; k < 240 * 240; k++) fprintf(say, "%04x", fb[k]); fprintf(say, "\n"); }
        else if (!strncmp(line, "CK", 2)) fprintf(say, "%d %d %d %d %d %d\n", pl.meter, (int)ck_pads, (int)pad_down[0], pl.lf_to, pl.dlevel, (int)live);
        else if (!strncmp(line, "KEEP", 4)) { loop_settings(); fprintf(say, "%d\n", (int)settings_dirty); }
        else if (!strncmp(line, "BOOT", 4)) { memset(set_list, 0, sizeof set_list); settings_boot(); settle(5); for (k = 0; k < SET_MAX && set_list[k]; k++) fprintf(say, "%d ", set_list[k]); fprintf(say, "\n"); }
        else if (sscanf(line, "DOWN %d", &a) == 1) { for (k = 0; k < 128; k++) if (pl.part[a].rkey[k >> 5] >> (k & 31) & 1u) fprintf(say, "%d ", k); fprintf(say, "\n"); }
        else if (!strncmp(line, "VOICES", 6)) { for (k = 0, a = 0; k < N434FX_MAX_VOICES; k++) a += pl.pool.voice[k].active != 0; fprintf(say, "%d\n", a); }
        else if (sscanf(line, "AUDIO %d", &a) == 1) { settle(10); fprintf(say, "%d\n", pl.part[pl.sel].synth.patch.v[a]); }
        else if (!strncmp(line, "PAGES", 5)) {            /* the settings that are on no page and have no button */
            static uint8_t on[N434_NPARAMS]; const uint16_t w1 = ui.v[OSC1_WAVE], w2 = ui.v[OSC2_WAVE];
            on[P_ARP_SW] = 1;
            for (i = 0; i < sizeof PAGES / sizeof PAGES[0]; i++) for (k = 0; k < 4; k++) if (PAGES[i].p[k] >= 0) on[PAGES[i].p[k]] = 1;
            for (k = 0; k < 7; k++) { ui.v[OSC1_WAVE] = ui.v[OSC2_WAVE] = (uint16_t)k; for (a = 1; a < 3; a++) if (var_param(a) >= 0) on[var_param(a)] = 1; }
            ui.v[OSC1_WAVE] = w1; ui.v[OSC2_WAVE] = w2;
            for (i = 0; i < N434_NPARAMS; i++) if (!on[i]) fprintf(say, "%u ", i);
            fprintf(say, "\n");
        }
        else if (!strncmp(line, "PLAY", 4)) {             /* C3 (chosen track), 0.6 s held and 0.4 s after: loudness and peak in dB; brightness and loudness per quarter of a second */
            static int32_t L[64], R[64]; double e = 0, m = 0, last = 0, d[4] = { 0 }, p[4] = { 1e-9, 1e-9, 1e-9, 1e-9 }; int j, f;
            settle(10); n434_player_key(&pl, 48, 1, 100);
            for (j = 0; j < FS / 64; j++) { if (j == FS * 6 / 640) n434_player_key(&pl, 48, 0, 0); n434_player_render(&pl, L, R, 64);
                for (f = 0; f < 64; f++) { double x = (L[f] + R[f]) / 33554432.0; int z = j * 4 / (FS / 64); z = z > 3 ? 3 : z; e += x * x; p[z] += x * x; d[z] += (x - last) * (x - last); last = x; if (fabs(x) > m) m = fabs(x); } }
            n434_player_panic(&pl); for (j = 0; j < FS / 64; j++) n434_player_render(&pl, L, R, 64);
            fprintf(say, "%.1f %.1f %.4f %.4f %.4f %.4f %.1f %.1f %.1f %.1f\n", 10 * log10(e / FS + 1e-12), 20 * log10(m + 1e-9), d[0] / p[0], d[1] / p[1], d[2] / p[2], d[3] / p[3],
                    10 * log10(4 * p[0] / FS), 10 * log10(4 * p[1] / FS), 10 * log10(4 * p[2] / FS), 10 * log10(4 * p[3] / FS));
        }
        else {
            for (i = 0; line[i] && line[i + 1] && line[i] != '\n'; i += 2) { unsigned v; sscanf(line + i, "%2x", &v); q[n++] = (uint8_t)v; }
            if (n >= 4u && q[0] == 0x7D && q[1] == 'N' && q[2] == '4') { eo[0] = 0xF0; memcpy(eo + 1, q, 4); w = edit_handle(q, n, eo, 5); settle(3); }
            if (w > 309u) return 3;                     /* (bk_out of kit_backup.h) */
            for (i = 0; i < w; i++) fprintf(say, "%02x", eo[i]);
            fprintf(say, w ? "\n" : "-\n");
        }
        fflush(say);
    }
    return 0;
}
