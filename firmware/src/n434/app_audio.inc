/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - the queue main loop -> audio, the MIDI clock, MIDI in, the audio interrupt, the start-up voice.
 * Part of n434.c (included there in its place; doesn't compile on its own). */
/* ---------------------------------------------------------------- main loop -> audio: a queue
 * The sound is only changed in the audio interrupt; the main loop sends messages. One writer,
 * one reader, 32-bit words: safe without turning interrupts off. */
#ifndef RING_PUBLISH
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")   /* (host: platform.c defines it for the chip only) */
#endif
#define EVQ 128u
enum { EV_NOTE_ON = 1, EV_NOTE_OFF, EV_PARAM, EV_PATCH, EV_HOLD, EV_VOICES, EV_VEL,
       EV_RHY, EV_RTOG, EV_RSTOP, EV_DRUM, EV_DTONE, EV_DCOPY,
       EV_REC, EV_RECSTOP, EV_RECBTN, EV_TEMPCLR, EV_TEMPLOAD, EV_GRIDBEGIN, EV_GRIDSET, EV_GRIDLEN, EV_MUTE, EV_GRIDMOVE,
       EV_SWING, EV_SONG, EV_CMP, EV_FILL, EV_STUT, EV_MUTATE, EV_UNDO, EV_RESTART, EV_TUNE,
       EV_SELECT, EV_LEVEL, EV_ALLOFF, EV_TMUTE, EV_SEND, EV_FXTRK,
       EV_ROLLSET, EV_ROLLLEN, EV_ROLLMOVE, EV_ROLLCFG, EV_ROLLLOAD, EV_ROLLSEL, EV_SONGED, EV_ROLLMISS, EV_ROLLNEXT,
       EV_NEXT, EV_TRIP, EV_LOOP, EV_GROOVE, EV_LFX, EV_GRIDLOAD, EV_SONGLOAD, EV_COUNT };
_Static_assert(EV_COUNT <= 64, "six bits for the kind, two for the track");
static volatile uint32_t evq[EVQ];
static volatile uint32_t evq_w, evq_r;

static void ev_put(uint32_t type, uint32_t a, uint32_t b)
{
    uint32_t w = evq_w;
#ifndef DINGHY_HOST
    uint32_t t = fm1_ms;                                /* full: wait for the next block of sound (6 ms), or a note could hang */
    while (w - evq_r >= EVQ && fm1_ms - t < 20u) ;      /* (longer only when the sound stands still: then drop it) */
#endif
    if (w - evq_r >= EVQ) return;
    evq[w % EVQ] = type << 24 | (a & 0xFFu) << 16 | (b & 0xFFFFu);
    RING_PUBLISH();
    evq_w = w + 1u;
}
/* ---- tracks: BASS, CHORDS, LEAD (synth, the same numbers as in the player) and DRUMS */
enum { TRK_DRUMS = N434FX_PARTS, NTRK };
static int32_t fx_trk = PART_LEAD;                      /* FX TRACK: insert effect, kind of reverb, locks per step and chance */
static int32_t trk = PART_LEAD, syn = PART_LEAD;        /* the chosen track; the chosen synth track (stays as it is on DRUMS) */
static void ev_trk(int32_t t, uint32_t type, uint32_t a, uint32_t b) { ev_put(type | (uint32_t)t << 6, a, b); }

/* ---------------------------------------------------------------- MIDI clock (kit_clock.h): CLOCK = MIDI
 * 24 ticks a quarter in the audio interrupt; each becomes 4 ticks of our 96. ofs = where in the block. */
static volatile uint32_t clock_midi;                    /* SETTINGS CLOCK: 0 INT, 1 MIDI */
static uint16_t tk_ofs[48];                             /* ticks of this block (frame) */
static uint32_t tk_n, tk_start;
static void app_tick(uint32_t tick, uint32_t ofs)
{
    if (tk_n < 48u) tk_ofs[tk_n++] = (uint16_t)ofs;
    if (tick == 0u) tk_start = 1;                       /* START of the master: the rhythm begins on this beat */
}
#define CLOCK_TICK(tick, ofs) app_tick(tick, ofs)
#include "kit_clock.h"

/* ---------------------------------------------------------------- MIDI in (kit_midi.h) */
static int32_t transp;                                  /* PERFORM: transpose live, -12..+12 semitones (keys and MIDI in) */
static int32_t scale;                                   /* PERFORM: scale (0 off; SC_COLUNDI: note n = step n of the Colundi series) */
enum { SC_OFF, SC_MAJOR, SC_MINOR, SC_DORIAN, SC_PHRYG, SC_LYDIAN, SC_MIXO, SC_PENTA, SC_MPENTA, SC_BLUES, SC_HARM, SC_COLUNDI, SC_N };
static const uint16_t SC_MASK[SC_N] = { 0xFFF, 0xAB5, 0x5AD, 0x6AD, 0x5AB, 0xAD5, 0x6B5, 0x295, 0x4A9, 0x4E9, 0x9AD, 0xFFF };   /* bit = semitone above C */
static int32_t note_map(int32_t n)                      /* scale (to the nearest lower note), then transpose */
{
    if (scale > SC_OFF && scale < SC_COLUNDI) { int32_t k = 0; while (k < 11 && !(SC_MASK[scale] >> ((n - k + 1200) % 12) & 1u)) k++; n -= k; }
    return n + transp;
}
/* ---- MIDI per track (TRACKS, MIDI = MULTI): BASS on channel 1, CHORDS 2, LEAD 3, DRUMS 10. Otherwise all goes to the chosen track. */
static int32_t midi_multi;
static uint32_t midi_in_ch;                             /* (kit_midi.h) the channel of the message that comes in now */
static const uint8_t TRK_CH[NTRK] = { 0, 1, 2, 9 };
static int32_t ch_trk(uint32_t ch) { int32_t k; for (k = 0; k < NTRK; k++) if (TRK_CH[k] == ch) return k; return -1; }
static volatile int32_t mt_bend[N434FX_PARTS], mt_mod[N434FX_PARTS];   /* bend (-8192..8191) and mod wheel per track (MULTI) */
static uint32_t nm_pan[NTRK][4];                        /* bit: this note began on our own keys (MULTI: MIDI doesn't let go of it then, and the other way round) */
static uint8_t nm_on[NTRK][128];                        /* per track: which note (+ 1) came out when it was struck; the release goes to the track where it began */
static int32_t nm_raw;                                  /* our own keys: loop_keys() has done scale and transpose */
static void midi_note_tr(uint32_t on, uint32_t note, uint32_t vel)
{
    int32_t n, k, t = midi_multi && !nm_raw ? ch_trk(midi_in_ch) : trk;
    uint32_t bit = 1u << (note & 31u);
    note &= 127u;
    if (t < 0) return;                                  /* (MULTI: a channel without a track) */
    if (on) {
        n = nm_raw || t == TRK_DRUMS ? (int32_t)note : note_map((int32_t)note);
        if (nm_on[t][note] && nm_on[t][note] != n + 1) ev_trk(t, EV_NOTE_OFF, nm_on[t][note] - 1u, 0);
        nm_on[t][note] = 0;
        if (n < 0 || n > 127) return;
        nm_on[t][note] = (uint8_t)(n + 1);
        if (nm_raw) nm_pan[t][note >> 5] |= bit; else nm_pan[t][note >> 5] &= ~bit;
        ev_trk(t, EV_NOTE_ON, (uint32_t)n, vel);
    } else for (k = 0; k < NTRK; k++) if (nm_on[k][note]) {
        if (midi_multi && (nm_raw ? !(nm_pan[k][note >> 5] & bit) : k != t || nm_pan[k][note >> 5] & bit)) continue;
        ev_trk(k, EV_NOTE_OFF, nm_on[k][note] - 1u, 0); nm_on[k][note] = 0; }
}
#define MIDI_NOTE(on, note, vel) midi_note_tr((on), (note), (vel))
static void all_off_ev(void) { memset(nm_on, 0, sizeof nm_on); ev_put(EV_ALLOFF, 0, 0); }   /* all keys up, on all tracks */
#define MIDI_PANIC() do { if (!midi_multi) all_off_ev(); } while (0)   /* (MULTI: only the notes of that channel, kit_midi.h has let go of those) */
static int midi_ctl(int32_t kind, int32_t v);
#define MIDI_CTL(kind, v) midi_ctl((kind), (int32_t)(v))
#define MK_BANK() (midi_multi ? midi_in_ch : 0u)
#define MIDI_OUT_CH() (midi_multi ? (uint32_t)TRK_CH[trk] : midi_ch ? midi_ch - 1u : 0u)
static void cc_in(uint32_t n, uint32_t v);
static void pc_in(uint32_t n);
#define MIDI_CC(n, v) cc_in((n), (v))            /* controllers: app_midi.inc */
#define MIDI_PROGRAM(n) pc_in(n)
#include "kit_midi.h"
#include "kit_mirror.h"

/* ---------------------------------------------------------------- the sound (audio interrupt) */
static N434Player pl;
#define ROLL_ED(k) (&pl.part[k].pat[pl.part[k].ed])       /* the pattern shown on ROLL */
static volatile uint32_t pl_ready;                      /* 1: app_main has set up the player; on the FM-1 the audio interrupt runs before that */
/* ---- PERFORM: p-locks / knob recording and song mode (the main loop writes, the interrupt reads) */
#include "setup_steps.h"
static const uint16_t LANE_ID[NLANE] = { P_CUTOFF, P_RESO, P_FENV_DEPTH, P_AENV_R };   /* the knobs of HOME */
static volatile uint8_t plock[NLANE][32];               /* 255 = no lock on that step */
static volatile uint32_t motion;                        /* 0 OFF, 1 PLAY, 2 REC */
#define NSONG 16
static uint8_t song_old[NSONG][2];                      /* the song of before v1.3 (rhythm, bars): only kept in the settings */
static volatile uint32_t isr_frames;                    /* MIDI clock out: counts along with the sound */
static volatile int32_t lock_step = -1;                 /* the step of the locks (rhythm, or the arp when the rhythm stands still) */
static const uint16_t KEEP[] = { P_TEMPO, P_ARP_SW, P_ARP_STYLE, P_ARP_GRID, P_ARP_MOTIF, P_ARP_DUR, P_ARP_OCT, P_CHORD_SW, P_CHORD_FORM };   /* another sound for the same notes: this stays */
static N434Patch lk_patch;
static int32_t lk_last = -1, lk_live;
/* ---- groovebox: chance, ratchet, sound locks per step */
static uint8_t rchance[32], achance[32], rratch[32];    /* chance 0..100 (rhythm, arp), ratchet 1..4 (rhythm) */
static volatile uint8_t slock[32];                      /* sound lock: 0 = none, 1..4 = a sound from sl_cache */
static N434Patch sl_cache[4];                           /* (the main loop only fills a place when no step uses it) */
static int32_t sl_slot[4] = { -1, -1, -1, -1 };          /* which number in which place */
static N434Patch isr_patch[N434FX_PARTS];                /* the sound of each synth track (audio side) */
static N434Patch xfer_patch;                            /* a whole sound, from the main loop to the audio */
#define NSET 5
#define SET_SU 4                                        /* the drum kit that came along with a SETUP */
/* the next number (app_live.inc fills it): the main loop writes in NX_IDLE, the audio side takes it in NX_READY */
enum { NX_IDLE, NX_READY, NX_TAKEN };
static volatile uint32_t nx_state;
static volatile uint32_t nx_lock;                       /* taken, but the main loop doesn't know yet: what it sends is about the number before */
static N434DrumSet isr_sets[NSET];                      /* the drum kits K1..K4 and SU (audio side) */
static N434Roll xfer_roll;                              /* a whole pattern, out of a SETUP */
static const N434ArpStyle *xfer_sty;                     /* an edited rhythm or arpeggio, out of a SETUP */
static volatile uint32_t xfer_rbusy;
static volatile int32_t song_arm;                        /* SONG on screen: START of the MIDI clock plays it from this line (+ 1; 0 = no) */
static volatile uint32_t rhy_run, rhy_beat;             /* does the rhythm run, and which step (for the lights) */
static volatile uint32_t xfer_busy;                     /* 1: the audio still has to take it */
static volatile uint32_t cpu_last, cpu_peak, cpu_avg8, voices_on;   /* CPU time in us; average × 8 */

#ifdef DINGHY_HOST
static uint32_t synth_ticks(void) { return 0; }        /* (host: no clock; DINGHY_PERF counts instructions) */
#define TICKS_PER_US 24u
#else
#define synth_ticks() fm1_ticks()
#define TICKS_PER_US FM1_TICKS_PER_US
#endif

static void isr_tempo(uint32_t t10) { int k; for (k = 0; k < N434FX_PARTS; k++) isr_patch[k].v[P_TEMPO] = (uint16_t)t10; }   /* one tempo for all tracks */
static void isr_note(int k, int note, int on, int vel)
{
    if (pl.rec.mode != REC_OFF && ((k == TRK_DRUMS && !pl.rec.roll) || k == pl.sel)) n434_player_key(&pl, note, on, vel);   /* (recording) */
    else if (k < TRK_DRUMS) n434_player_part_key(&pl, k, note, on, vel);
    else if (on) n434_player_drum(&pl, note, vel);
}
static void roll_dice(void) { if (!pl.roll_rnd) pl.roll_rnd = audio_calls * 2654435761u | 1u; }   /* CHANCE on notes: the first PLAY after switching on decides how the dice fall */
static void apply_events(void)
{
    while (evq_r != evq_w) {
        uint32_t e = evq[evq_r % EVQ], type = e >> 24 & 63u, a = (e >> 16) & 0xFFu, b = e & 0xFFFFu;
        int k = (int)(e >> 30), s = k < N434FX_PARTS ? k : 0;   /* the track; and as a synth track */
        evq_r++;
        if (nx_lock) switch (type) {                    /* (late news about the number before: gone) */
        case EV_PATCH: case EV_CMP: xfer_busy = 0; continue;
        case EV_ROLLLOAD: case EV_TEMPLOAD: case EV_GRIDLOAD: case EV_SONGLOAD: xfer_rbusy = 0; continue;
        case EV_PARAM: case EV_HOLD: case EV_RHY: case EV_DTONE: case EV_DCOPY: case EV_TEMPCLR: case EV_GRIDBEGIN: case EV_GRIDSET: case EV_GRIDLEN:
        case EV_GRIDMOVE: case EV_SWING: case EV_TUNE: case EV_LEVEL: case EV_TMUTE: case EV_SEND: case EV_FXTRK: case EV_ROLLSET: case EV_ROLLLEN:
        case EV_ROLLMOVE: case EV_ROLLCFG: case EV_ROLLSEL: case EV_SONGED: case EV_ROLLMISS: case EV_ROLLNEXT: continue;
        case EV_NEXT: if (a != 255u) continue; break;
        default: break;
        }
        switch (type) {
        case EV_NOTE_ON:  isr_note(k, (int)a, 1, (int)b); break;
        case EV_NOTE_OFF: isr_note(k, (int)a, 0, 0); break;
        case EV_PARAM:
            if (a < N434_NPARAMS) {
                n434_patch_set(&isr_patch[s], (N434ParamId)a, (int)b);
                if (a == P_TEMPO) isr_tempo(isr_patch[s].v[P_TEMPO]);
                n434_player_part_patch(&pl, s, &isr_patch[s]);
                lk_last = -1; if (s == pl.fxp) lk_live = 0;
            }
            break;
        case EV_PATCH:
            if (!a) n434_player_part_panic(&pl, s);     /* (1: what sounds goes on, with the new sound) */
            isr_patch[s] = xfer_patch; isr_tempo(xfer_patch.v[P_TEMPO]);
            n434_player_part_patch(&pl, s, &isr_patch[s]);
            xfer_busy = 0; lk_last = -1; if (s == pl.fxp) lk_live = 0;
            break;
        case EV_HOLD:     n434_player_part_hold(&pl, s, (int)a); break;
        case EV_SELECT:   n434_player_select(&pl, (int)a); break;
        case EV_LEVEL:    if (a < N434FX_PARTS) pl.part[a].level = (int)(b & 127u); else pl.dlevel = (int)(b & 127u); break;
        case EV_TMUTE:    if (a < N434FX_PARTS) pl.part[a].mute = b != 0; else pl.dmute = b != 0; break;
        case EV_SEND:     n434_player_send(&pl, (int)a, (int)b - 1); break;
        case EV_FXTRK:
            if (a >= N434FX_PARTS || (int)a == pl.fxp) break;
            if (lk_live) n434_player_part_patch(&pl, pl.fxp, &isr_patch[pl.fxp]);   /* the locks move along: the old track sounds normal again */
            lk_live = 0; lk_last = -1;
            pl.part[pl.fxp].arp.chance = NULL; pl.part[a].arp.chance = achance;
            n434_player_fx_part(&pl, (int)a);
            break;
        case EV_ALLOFF:   { int n, j; for (n = 0; n < 128; n++) { if (pl.rec.mode != REC_OFF) n434_player_key(&pl, n, 0, 0); for (j = 0; j < N434FX_PARTS; j++) n434_player_part_key(&pl, j, n, 0, 0); } } break;
        case EV_VOICES:   n434fx_set_voices(&pl.pool, (int)a); break;
        case EV_VEL:      pl.velocity = a < 1u ? 1 : (int)a; break;
        case EV_RHY:      n434_player_rhythm(&pl, &isr_sets[a & 128u ? SET_SU : (int)(a & 3u)], b & 256u ? pl.rstyle : (int)(b & 255u), (int)((a >> 3) & 15u), (int)((a >> 2) & 1u)); break;
        case EV_RTOG:     roll_dice(); n434_player_rhythm_toggle(&pl); break;
        case EV_RSTOP:    n434_player_rhythm_stop(&pl); break;
        case EV_DRUM:     n434_player_drum(&pl, (int)a, (int)b); break;
        case EV_DTONE: {                                /* a: set << 6 | key; b: parameter << 8 | value, bit 15: drum kit SU */
            N434DrumSet *ds = &isr_sets[b & 0x8000u ? SET_SU : (int)(a >> 6)];
            N434DrumTone *tn = &ds->tone[a & 63u];
            uint32_t val = b & 255u;
            switch (b >> 8 & 127u) {
            case 0: tn->level = (uint8_t)val; break;
            case 1: tn->pan = (uint8_t)val; break;
            case 2: tn->tune = (uint8_t)val; break;
            case 3: tn->decay = (uint8_t)val; break;
            case 4: tn->tone = (uint8_t)val; break;
            case 5: ds->level = (uint8_t)val; break;
            }
            break; }
        case EV_DCOPY:    if (a < NSET && b < NSET) isr_sets[b] = isr_sets[a]; break;
        case EV_REC:      if (a & 4u) n434_player_roll_rec(&pl); else n434_player_rec_start(&pl, (int)(a & 1u), (int)((a >> 1) & 1u) == 0, (int)b); break;
        case EV_RECSTOP:  if (a) n434_player_rec_stop_go(&pl); else n434_player_rec_stop(&pl); break;   /* a: the music goes on */
        case EV_RECBTN:   n434_player_rec_button(&pl, (int)a); break;
        case EV_TEMPCLR:  n434_player_temp_clear(&pl); break;
        case EV_TEMPLOAD: n434_player_temp_load(&pl, xfer_sty, (int)a - 1, (int)b); RING_PUBLISH(); xfer_rbusy = 0; break;   /* a: 0 the rhythm, else the track + 1 */
        case EV_GRIDLOAD: n434_player_grid_load(&pl, xfer_sty, (int)a); RING_PUBLISH(); xfer_rbusy = 0; break;   /* a whole rhythm from the page: number a */
        case EV_SONGLOAD: n434_player_song_load(&pl, (const N434SongLine *)(const void *)xfer_sty, (int)a, (int)b); RING_PUBLISH(); xfer_rbusy = 0; break;   /* a: lines, b: after the last one */
        case EV_GRIDBEGIN: if (a) n434_player_grid_begin_arp(&pl); else n434_player_grid_begin(&pl); break;
        case EV_GROOVE:   { N434Groove g; groove_from(&g, e >> 30 << 24 | a << 16 | b); n434_player_groove(&pl, &g); break; }   /* (the track holds the top two bits) */
        case EV_LFX:      if (a == 0u) pl.lf_to = (int)b - 64; else if (a == 1u) pl.lf_reso = (int)b; else n434_player_throw(&pl, (int)b); break;
        case EV_SWING:    n434_swing = a < 50u ? 50 : a > 75u ? 75 : (int)a; break;
        case EV_SONG:     roll_dice(); if (a) n434_player_song_start(&pl, (int)b); else n434_player_song_off(&pl); break;   /* b: from this line */
        case EV_SONGED:   if (a) n434_player_song_del(&pl, (int)b); else n434_player_song_copy(&pl, (int)b); break;
        case EV_NEXT:     if (a == 255u) nx_lock = 0; else pl.nx = nx_state == NX_READY ? (int)a : NX_NONE; break;   /* a: NX_...; 255: the main loop knows */
        case EV_TRIP:     if (!a) n434_player_trip_end(&pl); else n434_player_trip(&pl, a == 1u ? -1 : (int)b, b * 2654435761u + audio_calls); break;   /* a: 0 let go, 1 RANDOM, 2 rhythm b */
        case EV_LOOP:     n434_player_loop(&pl, (int)a); break;
        case EV_FILL:     n434_rhythm_fill(&pl.rhy, (int)a); break;
        case EV_STUT:     n434_rhythm_stutter(&pl.rhy, (int)a); break;
        case EV_MUTATE:   n434_player_mutate(&pl, b * 2654435761u + audio_calls); break;
        case EV_UNDO:     n434_player_rhythm_orig(&pl); break;   /* PADS 8: ORIGINAL */
        case EV_RESTART:  n434_rhythm_restart(&pl.rhy); break;
        case EV_TUNE:     { int k; for (k = 0; k < N434FX_PARTS; k++) pl.part[k].synth.tune = a ? N434_COLUNDI_P8 : NULL; } break;
        case EV_CMP:      n434_player_part_patch(&pl, s, a ? &xfer_patch : &isr_patch[s]); xfer_busy = 0; break;   /* COMPARE: the stored sound for a moment */
        case EV_GRIDSET:  n434_player_grid_set(&pl, (int)a, (int)(b & 127u), (int)(b >> 7)); break;
        case EV_GRIDLEN:  n434_player_grid_len(&pl, (int)a); break;
        case EV_MUTE:     n434_player_mute(&pl, (int)a, (int)b); break;
        case EV_ROLLSET: {                              /* a: first step; b: pitch | velocity << 7 (0 = gone); the length stays, or becomes 1 */
            N434Roll *r = ROLL_ED(s);
            int nn = (int)(b & 127u), i = n434_roll_find(r, (int)a, nn);
            if (b >> 7) n434_roll_put(r, (int)a, nn, i < 0 ? 1 : r->note[i].len, (int)(b >> 7)); else n434_roll_del(r, (int)a, nn);
            break; }
        case EV_ROLLLEN: {                              /* b: pitch | length << 7 */
            N434Roll *r = ROLL_ED(s);
            int nn = (int)(b & 127u), i = n434_roll_find(r, (int)a, nn);
            if (i >= 0) n434_roll_put(r, (int)a, nn, (int)(b >> 7), r->note[i].vel);
            break; }
        case EV_ROLLMISS: n434_roll_miss(ROLL_ED(s), (int)a, (int)(b & 127u), (int)(b >> 7)); break;   /* b: pitch | miss << 7 */
        case EV_ROLLNEXT: {                             /* step 1 of the pattern after this one. b: pitch | velocity << 7: a tied note of length a (0: none); with bit 14: pitch | CHANCE << 7 */
            N434Roll *r;
            if (pl.part[s].ed + 1 >= N434_NPAT) break;
            r = ROLL_ED(s) + 1;
            if (b >> 14) n434_roll_miss(r, 0, (int)(b & 127u), (int)(b >> 7 & 127u));
            else if (!a) n434_roll_del(r, 0, (int)(b & 127u));
            else if (!n434_roll_put(r, 0, (int)(b & 127u), (int)a, (int)(b >> 7))) n434_roll_miss(r, 0, (int)(b & 127u), N434_ROLL_TIE);
            break; }
        case EV_ROLLMOVE: n434_roll_move(ROLL_ED(s), (int)a, (int)(b & 127u), (int)(b >> 7)); break;
        case EV_ROLLCFG:                                /* a: 0 bars, 1 on/off, 2 empty, 3 bar b over the next one, 4 a whole pattern: from | to << 4 */
            if (a == 4) n434_player_roll_dup(&pl, s, (int)(b & 15u), (int)(b >> 4 & 15u)); else if (a == 3) n434_roll_copy(ROLL_ED(s), (int)b); else if (a == 0) ROLL_ED(s)->bars = (uint8_t)b; else if (a == 1) ROLL_ED(s)->on = b != 0; else n434_player_roll_clear(&pl, s);
            break;
        case EV_ROLLSEL:  n434_player_pattern(&pl, s, (int)a); break;   /* A..P */
        case EV_ROLLLOAD: pl.part[s].pat[a % N434_NPAT] = xfer_roll; RING_PUBLISH(); xfer_rbusy = 0; break;   /* (what sounds and is no longer in it, goes off) */
        case EV_GRIDMOVE: n434_player_grid_move(&pl, (int)a, (int)b); break;
        }
    }
}

/* ---- start-up voice: IMA-ADPCM at 22050 Hz, doubled to 44100 Hz (a straight line in between) */
static volatile uint32_t intro_on;                     /* 1 = the voice plays; the main program sets it to 0 when it is skipped */
static const int16_t IV_STEP[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66,
    73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724,
    796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
    5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
static const int8_t IV_IDX[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };
static int32_t iv_pred, iv_idx, iv_prev, iv_cur;
static uint32_t iv_n, iv_half;
static int32_t iv_decode(void)
{
    uint32_t code = (uint32_t)(INTRO_VOICE[iv_n >> 1] >> ((iv_n & 1u) * 4u)) & 15u;
    int32_t step = IV_STEP[iv_idx], d = step >> 3;
    if (code & 4u) d += step;
    if (code & 2u) d += step >> 1;
    if (code & 1u) d += step >> 2;
    iv_pred += (code & 8u) ? -d : d;
    iv_pred = iv_pred > 32767 ? 32767 : iv_pred < -32768 ? -32768 : iv_pred;
    iv_idx += IV_IDX[code & 7u]; iv_idx = iv_idx < 0 ? 0 : iv_idx > 88 ? 88 : iv_idx;
    iv_n++;
    return iv_pred;
}
static void intro_mix(int32_t *out, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n && intro_on; i++) {
        int32_t v;
        if (!iv_half) {
            if (iv_n >= INTRO_VOICE_N) { intro_on = 0; break; }
            iv_prev = iv_cur; iv_cur = iv_decode();
            v = (iv_prev + iv_cur) >> 1;
        } else v = iv_cur;
        iv_half ^= 1u;
        v = (v * 22000) >> 15;                              /* -3,5 dB */
        out[2u * i] += v; out[2u * i + 1u] += v;
    }
}

/* after each block of 16: locks of the step that sounds now */
static int32_t ticks_now(int ext, int ticks, uint32_t acc, int tempo, uint32_t thresh)   /* so many come in the block that is made next */
{
    return ext ? ticks : (int32_t)((acc + (uint32_t)N434FX_BLOCK * (uint32_t)tempo * N434_ARP_PPQ) / thresh);
}
static void perform_block(void)                         /* before the block: a step that starts in it has its locks from its first note on */
{
    const N434ArpStyle *st;
    const N434Arp *fa = &pl.part[pl.fxp].arp;           /* the locks belong to FX TRACK */
    const N434Patch *fp = &isr_patch[pl.fxp];
    int32_t s = -1, l, ch = 0;
    if (pl.rhy.running && (st = pl.rhy.style) && st->length) {
        const N434Rhythm *r = &pl.rhy;
        int32_t t = ticks_now(r->ext, r->ext_ticks, r->acc, r->tempo, r->thresh);
        if (r->next && (r->pending || r->bar + t >= 384)) s = 0;                        /* (another rhythm starts) */
        else s = (r->step + (r->pending || r->ticks_left <= t ? 0 : st->length - 1)) % st->length;
    } else if (fa->running && (st = fa->style) && st->length)
        s = (fa->step + (fa->pending || fa->ticks_left <= ticks_now(fa->ext, fa->ext_ticks, fa->acc, fa->tempo, fa->thresh) ? 0 : st->length - 1)) % st->length;
    lock_step = s;
    if (motion && s >= 0) {
        if (s != lk_last) {
            lk_last = s;
            if (slock[s] >= 1 && slock[s] <= 4) {      /* sound lock: another sound on this step (arp and tempo stay) */
                uint32_t k;
                lk_patch = sl_cache[slock[s] - 1];
                for (k = 0; k < sizeof KEEP / sizeof KEEP[0]; k++) lk_patch.v[KEEP[k]] = fp->v[KEEP[k]];
                ch = 1;
            } else lk_patch = *fp;
            for (l = 0; l < NLANE; l++) if (plock[l][s] != 255) { n434_patch_set(&lk_patch, (N434ParamId)LANE_ID[l], plock[l][s]); ch = 1; }
            if (ch || lk_live) n434_player_part_patch(&pl, pl.fxp, ch ? &lk_patch : fp);
            lk_live = ch;
        }
    } else if (lk_live) { n434_player_part_patch(&pl, pl.fxp, fp); lk_live = 0; lk_last = -1; }
    else lk_last = -1;
}

static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t t0 = synth_ticks(), i, pos, us;
    static N434Out outb;
    int32_t L[N434FX_BLOCK], R[N434FX_BLOCK], vol, bend;
    if (!pl_ready) { for (pos = 0; pos < n; pos += 32u) audio_out(out + 2u * pos, 32u); return; }   /* (still silent: the buffer is zero) */
    clock_audio(n);                                     /* (the clock first: its ticks for this block) */
    apply_events();
    {   /* CLOCK = MIDI and a clock comes in: arp, rhythm and recording run on the master */
        int ext = clock_midi && clk_ext();
        static uint32_t was_run;
        if (ext != pl.ext) n434_player_set_ext(&pl, ext);
        if (ext) {
            uint32_t bpm = clock_bpm10();
            bpm = bpm < 200u ? 200u : bpm > 2500u ? 2500u : bpm;
            if (bpm != isr_patch[pl.sel].v[P_TEMPO]) { isr_tempo(bpm); n434_player_set_patch(&pl, &isr_patch[pl.sel]); }   /* LFO and delay sync follow */
            if (tk_start && clk_ext_lock && !pl.rhy.running && (!song_arm || n434_player_song_start(&pl, (int)song_arm - 1))) n434_player_rhythm_toggle(&pl);   /* START: the rhythm along, or the song */
            if (was_run && !clk_run && pl.rhy.running && pl.rhy_mode == RHY_MANUAL) n434_player_rhythm_stop(&pl);   /* STOP */
        }
        was_run = clk_run; tk_start = 0;
    }
    pl.rtransp = (int)transp;                           /* (TRANSP: the patterns of ROLL too) */
    bend = bend_q12() * 4;                              /* +-2 semitones (BEND_RANGE) -> Q15 of the patch bend */
    for (i = 0; i < N434FX_PARTS; i++) pl.part[i].synth.bend = pl.part[i].synth.modwheel = 0;   /* bend and mod wheel: the chosen track */
    n434_cur(&pl)->synth.bend = bend > 32767 ? 32767 : bend < -32767 ? -32767 : bend;
    n434_cur(&pl)->synth.modwheel = (int32_t)midi_mod * 258;
    if (midi_multi) for (i = 0; i < N434FX_PARTS; i++) {   /* MULTI: each channel its own bend and mod wheel */
        static int32_t sm[N434FX_PARTS];
        sm[i] += (mt_bend[i] * 4 - sm[i]) / 2;
        pl.part[i].synth.bend = sm[i] > 32767 ? 32767 : sm[i] < -32767 ? -32767 : sm[i];
        pl.part[i].synth.modwheel = mt_mod[i] * 258;
    }
    vol = midi_vol_q15();
    for (pos = 0; pos < n; pos += N434FX_BLOCK) {
        if (pl.ext) {                                   /* the ticks that fall in these 16 frames */
            uint32_t t, c = 0;
            for (t = 0; t < tk_n; t++) if (tk_ofs[t] >= pos && tk_ofs[t] < pos + N434FX_BLOCK) c++;
            if (c) n434_player_ext_ticks(&pl, (int)(c * 4u));
        }
        perform_block();
        n434_player_render(&pl, L, R, N434FX_BLOCK);
        n434_out_block(&outb, L, R);
        for (i = 0; i < N434FX_BLOCK; i++) {
            out[2u * (pos + i)]      += (L[i] * vol) >> 15;
            out[2u * (pos + i) + 1u] += (R[i] * vol) >> 15;
        }
        if (pos & N434FX_BLOCK) {                       /* 32 frames are done: out with them (platform.c) */
            int32_t *o = out + 2u * (pos - N434FX_BLOCK);
            if (intro_on) intro_mix(o, 2u * N434FX_BLOCK);
            audio_out(o, 2u * N434FX_BLOCK);
        }
    }
    tk_n = 0;
    voices_on = (uint32_t)n434fx_pool_voices(&pl.pool);
    rhy_run = (uint32_t)pl.rhy.running; rhy_beat = pl.rhy.beats;
    us = (synth_ticks() - t0) / TICKS_PER_US;
    cpu_last = us;
    n434fx_overload(&pl.pool, (int)(us * 100u / 5805u));   /* too heavy: rather a voice less than crackle */
    if (us > cpu_peak) cpu_peak = us;
    cpu_avg8 += us - (cpu_avg8 >> 3);
    isr_frames += n;
    audio_calls++;
}
