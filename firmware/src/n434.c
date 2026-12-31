/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - synthesizer firmware for the M-VAVE FM-1, built on Dinghy (zvenson), which in turn builds on Felucca
 * (Leo Kuroshita, Hügelton Instruments) and SLOOP (isod89).
 *
 * Two oscillators with sub, ring and sync, a multimode filter, envelopes, LFOs, arpeggiator, chords,
 * a drum part with grid and recording, 35 insert effects plus reverb and delay. The sound engine is in n434/
 * (fixed point: the chip has no FPU).
 *
 * Structure (one compilation unit; the parts are included below in their places):
 *   app_audio.inc    queue main loop -> audio, MIDI clock, MIDI in, the audio interrupt, start-up voice
 *   app_data.inc     text, sound numbers and descriptions, button lights, rhythm/recording, settings
 *   app_draw.inc     colours, 7-segment digits, start screen, pages, drawing, grid
 *   app_screens.inc  monitor page, storing (sound, drum kit, style)
 *   app_setup.inc    SETUPs: storing and loading the four tracks together
 *   app_input.inc    turning, going to a section, MIDI while drawing
 *   app_groove.inc   groovebox: PADS, chance, ratchet, sound locks, euclidean, solo
 *   app_live.inc     LIVE: SETUPs one after the other, the SET LIST; loading while the music plays
 *   app_edit.inc     what the web page asks (with app_pages, app_beats and app_cockpit.inc in it)
 *   app_midi.inc     controllers (CC in and out), bank select and program change, MIDI clock out
 *   app_loop.inc     the steps of the main loop
 *   (here)           app_main */
#include <stdint.h>
static void app_idle(void);
static void clock_rt(uint32_t st);
#define MIDI_RT_HOOK(st) clock_rt(st)          /* the MIDI clock and START/STOP as soon as they come in (kit_clock.h) */
#define APP_NAME "N434"
#define N434_VER "1.10.1"                    /* the version number, apart from build.sh --release */
#undef APP_VER
#define APP_VER N434_VER
#define LCD_IDLE app_idle
#define LCD_MIRROR 1
#define STORE_MAGIC 0x3433344Eu               /* "N434": its own storage; data of other firmware isn't read */
#define APP_SYSEX(p, n) ((n) >= 3u && (p)[0] == 0x7Du && (p)[1] == 'N' && (p)[2] == '4')   /* what kit_backup.h answers: platform_poll leaves it alone */
#include "platform.c"
#include "n434/setup_store.h"

/* probes in the sound engine (n434_fx.c): time per part, added up over all voices */
static volatile uint32_t prof_acc[5], audio_calls;
static volatile uint32_t prof_on;               /* only while MONITOR is on screen: reading the clock takes time too */
#ifndef DINGHY_HOST
static uint32_t prof_t;
#define N434_PROF_BEGIN() do { if (prof_on) prof_t = fm1_ticks(); } while (0)
#define N434_PROF_MARK(k) do { if (prof_on) { uint32_t t_ = fm1_ticks(); prof_acc[k] += t_ - prof_t; prof_t = t_; } } while (0)
#endif
#define N434_POOL __attribute__((section(".pool")))   /* big effect buffers (228 KB) in the memory pool */
#define N434_LOW __attribute__((section(".lowram")))  /* the patterns, below .data (app.ld) */
#include "n434/n434_all.c"
#include "n434/intro_data.h"                  /* the pictures and the voice at start-up (tools/n434/gen_intro.py) */
#include "n434/colundi.h"                     /* SCALE = COLNDI: the 128 Colundi pitches (tools/n434/gen_colundi.py) */

#include "n434/app_audio.inc"
#include "n434/app_data.inc"
#include "n434/app_draw.inc"
#include "n434/app_roll.inc"
#include "n434/app_song.inc"
#include "n434/app_screens.inc"
#include "n434/app_setup.inc"
#include "n434/app_input.inc"
#include "n434/app_groove.inc"
#include "n434/app_live.inc"
#include "n434/app_midi.inc"
#include "n434/app_edit.inc"

/* backup over USB (kit_backup.h, OberVave's protocol with letters of our own "N4"): n434-backup.html in Chrome/Edge */
#define BACKUP_TAG0 'N'
#define BACKUP_TAG1 '4'
#define BACKUP_STOP() (all_off_ev(), ev_put(EV_RSTOP, 0, 0))
#define BACKUP_MORE edit_handle                  /* n434-sounds.html (app_edit.inc) */
#include "kit_backup.h"
#include "n434/app_loop.inc"

static void app_main(void)
{
    uint32_t prev = 0, k;
    uint32_t t_splash;
    n434_player_init(&pl, FS);
    n434_player_select(&pl, syn);
    n434_player_fx_part(&pl, fx_trk);
    for (k = 0; k < N434FX_PARTS; k++) { n434_preset_load(0, &isr_patch[k]); n434_player_part_patch(&pl, (int)k, &isr_patch[k]); }
    memset(rchance, 100, sizeof rchance); memset(achance, 100, sizeof achance); memset(rratch, 1, sizeof rratch);
    pl.rhy.chance = rchance; pl.rhy.ratch = rratch; pl.part[fx_trk].arp.chance = achance;   /* (groovebox: per step) */
    pl.nx_take = nx_take;
    RING_PUBLISH();
    pl_ready = 1;                                               /* from here on the audio interrupt may touch the player */
    draw_blocks(INTRO_P16, 16);                                 /* start-up intro: pictures + "hello boom boom" */
    su_boot();                                                  /* which SETUPs there are; those of before v1.5 move to their new place (once, up to ~2 s with 12 of them) */
    intro_on = 1;
    t_splash = fm1_ms;
    settings_boot();                                            /* settings, your own styles, the last chosen sound */
    {   /* the picture changes and gets coarser, flips to the start screen in four strips, then ~1.8 s of running light; a key or button skips it */
        uint32_t r;
        int skip;
        intro_caption("HELLO", 0, INTRO_P16, 16);                              /* the words appear as they sound */
        skip = intro_wait(t_splash, 590u);
        if (!skip) { intro_caption("BOOM", -1, INTRO_P16, 16); skip = intro_wait(t_splash, 1000u); }
        if (!skip) { draw_blocks(INTRO_P8, 8); intro_caption("BOOM", 1, INTRO_P8, 8); skip = intro_wait(t_splash, 1250u); }
        if (!skip) { draw_blocks(INTRO_P4, 4); skip = intro_wait(t_splash, 1370u); }
        if (!skip) { draw_blocks(INTRO_P2, 2); skip = intro_wait(t_splash, 1490u); }
        for (k = 0; k < 4u && !skip; k++) { draw_splash_strip((int32_t)k * 64); skip = intro_wait(t_splash, 1490u + 80u * (k + 1u)); }
        if (skip) intro_on = 0;                                 /* (skipped: the voice stops too) */
        t_splash = fm1_ms;
        while (!skip && fm1_ms - t_splash < 1800u) {
            uint32_t step = (fm1_ms - t_splash) / 60u;
            platform_poll();
            for (k = 0; k < 14u; k++) fm1_led_key(k, k == step % 14u || k == (step + 7u) % 14u);
            if (fm1_in.notes || fm1_input_edges(&r)) break;
        }
        for (k = 0; k < 14u; k++) fm1_led_key(k, 0);
    }
    apply_light();
    lcd_fill(0, 0, 240, 240, K_PANEL);
    dirty = D_ALL;

    for (;;) {
        uint32_t keys, down, up;
        if (mirror_poll()) dirty = D_ALL;
        if (backup_poll()) { platform_poll(); continue; }   /* restoring from the backup page: all else stands still */
        platform_poll();
        keys = fm1_in.notes;
        down = keys & ~prev; up = prev & ~keys; prev = keys;
        loop_keys(keys, down, up);
        loop_buttons();
        loop_encoders();
        midi_poll(0);
        midi_apply();                                           /* CCs and program change */
        clock_out_poll();                                       /* CLOCK = OUT: MIDI clock to the outside */
        loop_settings();
        loop_leds_buttons();
        clock_poll();
        loop_watch();
        loop_leds_keys(keys);
        loop_draw();
    }
}
