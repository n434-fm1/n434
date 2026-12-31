/* SPDX-License-Identifier: GPL-3.0-only */
/* Tempo and transport, from OberVave 3.5.4: our own tempo, or a MIDI clock's (USB or the TRS jack), locked to the
 * master so a song in the DAW and your firmware stay together for as long as it plays.
 *
 * Include it after platform.c (n434.c shows how). What you get:
 *   in the audio ISR    clock_audio(n) once per app_audio, first: it runs the transport and calls
 *                       CLOCK_TICK(tick, ofs) 24 times a quarter (tick: since START, 0 = the downbeat; ofs: the frame
 *                       in this block where it falls). tick % 24 == 0 is a beat, tick % 6 == 0 a 16th
 *   in the main loop    clock_start(), clock_stop(), clock_toggle(), clock_tap() (tap tempo), clock_poll() (each pass:
 *                       a clock that stopped coming gives the tempo back), clock_bpm10() (the tempo now, x10)
 *   variables           clk_tempo (our BPM, 40..240), clk_sync_int (1: SYNC INTERNAL, MIDI clock and transport are
 *                       ignored), clk_run (the transport runs), clk_ext() (a MIDI clock leads), clk_ui_beat (counts
 *                       the beats: the PLAY light)
 *
 * How the lock works (OberVave #10, #17, #46). The clock's F8 is taken where it arrives (MIDI_RT_HOOK: usb.c,
 * midi_uart.c, in TIMER5), never when the main loop gets round to it, so a screen redraw cannot move the beats. The
 * master's quarter is measured in rendered frames, with the time since the last audio block added (N434 1.3.1: whole
 * blocks of 256 frames made the tempo jump by 0.5 % at some tempos). A quarter's time is the mean of its 24 clocks, not
 * its first one: a computer may send each of them up to 16 ms late (a browser on Windows). The tempo is the mean of up to
 * 15 quarters, begun again as soon as the last two or four say that it moved. That alone would let our beat slide off
 * the master's (~0.4 s in 5 min), so each quarter of ours is stretched or shortened by part of what it starts early or
 * late against the master's, at most ~3 % (no audible lurch; 1.3.1: measured on that very beat). One quarter is
 * latched on each beat: a tempo change inside a beat never puts the ticks already counted off it.
 *
 * START and CONTINUE start the transport from the top (no song position), STOP stops it. Without a master, PLAY on
 * the panel (clock_toggle) runs our own tempo. Costs: a few compares per 16 frames. */
#pragma once

#ifndef CLOCK_TICK
#define CLOCK_TICK(tick, ofs) ((void)(tick), (void)(ofs))
#endif
#define CLK_CTL 16u                             /* the transport's step in the ISR: frames */
#define CLK_PPQN 24u

/* the main loop writes */
static volatile uint32_t clk_tempo = 120;       /* our own tempo, BPM */
static volatile uint32_t clk_sync_int;          /* 1: SYNC INTERNAL (a MIDI clock is ignored); 0: SYNC AUTO */
static volatile uint32_t clk_req;               /* 1 start, 2 stop: taken by the ISR on its next block */
/* TIMER5 (clock_rt) writes, the ISR reads */
static volatile uint32_t clk_ext_quarter;       /* the master's quarter in frames, 0 = no MIDI clock */
static volatile uint32_t clk_ext_lock;          /* the transport came from the master's START: its phase is locked on */
static volatile uint32_t clk_ext_beats;         /* the master's quarters (24 clocks) since its START */
static volatile uint32_t clk_n, clk_last;
static volatile uint32_t clk_ext_at;            /* when the master's last quarter began (since START), frames */
static uint32_t clk_w[16], clk_wi, clk_wn;      /* when the last quarters were (their middle), frames; how many of them count */
static uint32_t clk_pos, clk_first, clk_whole;  /* the clock in this quarter, 0..23; when the quarter began; 1: none is missing */
static int32_t clk_sum, clk_lo, clk_hi;         /* this quarter's clocks: their sum, and how early and late they came, frames */
static volatile uint32_t clk_jit;               /* the last quarter: latest minus earliest, frames (MONITOR) */
/* the ISR writes, the main loop reads */
static volatile uint32_t clk_frames;            /* frames rendered so far: the MIDI clock is measured in them */
static volatile uint32_t clk_run, clk_tick, clk_ui_beat;

static volatile uint32_t clk_blk, clk_blk_f[2], clk_blk_t[2];   /* the last block: its frame and its time (two, so TIMER5 never reads half) */

static int clk_ext(void) { return clk_ext_quarter != 0u; }

/* ---- TIMER5: MIDI clock and transport as they arrive (MIDI_RT_HOOK) */
static uint32_t clk_now(void)                   /* now, in frames: the last block and the time since it began */
{
    uint32_t i = clk_blk & 1u, us = (fm1_ticks() - clk_blk_t[i]) / FM1_TICKS_PER_US;
    if (us > 20000u) us = 20000u;
    return clk_blk_f[i] + us * (FS / 100u) / 10000u;
}
static void clk_quarter(uint32_t now)           /* a quarter is complete, its middle was now: the tempo */
{
    uint32_t k, q;
    clk_w[clk_wi++ & 15u] = now;
    for (k = 2; k <= 4u; k += 2u) {             /* a new tempo: the mean starts again with the last 2 (> 0.8 %) or 4 (> 0.3 %) */
        uint32_t d;
        if (clk_wn <= k) break;
        q = (now - clk_w[(clk_wi - 1u - k) & 15u]) / k;
        d = q > clk_ext_quarter ? q - clk_ext_quarter : clk_ext_quarter - q;
        if (d * 1000u > (k == 2u ? 8u : 3u) * q) { clk_wn = k; break; }
    }
    if (clk_wn) {
        q = (now - clk_w[(clk_wi - 1u - clk_wn) & 15u] + clk_wn / 2u) / clk_wn;
        if (q > FS / 5u && q < FS * 8u / 5u) clk_ext_quarter = q;
    }
    if (clk_wn < 15u) clk_wn++;
}
static void clock_rt(uint32_t st)
{
    if (clk_sync_int) return;
    if (st == 0xF8u) {                          /* 24 a quarter */
        uint32_t now = clk_now(), q = clk_ext_quarter;
        int32_t d;
        if (!clk_n || fm1_ms - clk_last > 250u) {   /* the first one, or after a pause: start measuring again */
            clk_n = 0; clk_wn = 0; clk_whole = 0; clk_first = now;
            if (!clk_ext_lock) clk_pos = 0;
        }
        clk_last = fm1_ms;
        if (clk_pos == 0u) {
            if (clk_n >= CLK_PPQN && !q && now - clk_first > FS / 5u && now - clk_first < FS * 8u / 5u)
                clk_ext_quarter = q = now - clk_first;   /* no tempo yet: one quarter's guess, so a master that starts its
                                                 * clock with PLAY leads from the second beat */
            clk_first = now; clk_sum = 0; clk_whole = 1; clk_lo = clk_hi = 0;
        }
        clk_n++;
        d = (int32_t)(now - clk_first);
        clk_sum += d;
        d -= (int32_t)(clk_pos * q / CLK_PPQN);
        if (d < clk_lo) clk_lo = d;
        if (d > clk_hi) clk_hi = d;
        if (++clk_pos == CLK_PPQN) {
            clk_pos = 0;
            if (clk_whole) {
                uint32_t mid = clk_first + (uint32_t)(clk_sum / (int32_t)CLK_PPQN);
                clk_quarter(mid);
                clk_jit = (uint32_t)(clk_hi - clk_lo);
                if (clk_ext_lock && clk_ext_quarter) {   /* where it began, for the phase lock: 11.5 clocks before its middle */
                    clk_ext_at = mid - clk_ext_quarter * 23u / 48u;
                    clk_ext_beats++;
                }
            }
        }
    } else if (st == 0xFAu || st == 0xFBu) {    /* START, CONTINUE: from the top; the next clock is the downbeat */
        clk_n = 0; clk_pos = 0;
        clk_ext_lock = 1;
        clk_req = 1;
    } else if (st == 0xFCu) {                   /* STOP */
        clk_ext_lock = 0;
        clk_req = 2;
    }
}

/* ---- the ISR: the beat, the lock, the ticks */
static uint32_t clk_seen;                       /* the master's beats at our START */
static uint32_t clk_q;                          /* the quarter latched on this beat, frames (0: stopped) */
static uint32_t clk_beat_cnt, clk_tick_in;      /* frames into this beat; the next tick in it (0..23) */
static int32_t clk_clamp(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }

/* a quarter in frames: the master's, else our tempo rounded to 48 frames (~1 ms), so 1/2, 1/3, 1/4, 1/6, 1/8, 1/12,
 * 1/16 (and 1/24) of it come out whole and nothing drifts off the beat (the tempo is off by at most 0.1 % for it) */
static uint32_t clock_quarter(void)
{
    uint32_t bpm = clk_tempo < 40u ? 40u : clk_tempo > 240u ? 240u : clk_tempo;
    if (clk_ext_quarter) return clk_ext_quarter;
    return (60u * FS / bpm + 24u) / 48u * 48u;
}

static void clk_latch(uint32_t at)              /* our beat starts at this frame: the quarter that starts with it */
{
    uint32_t n, q0, from;
    int32_t q, d;
    clk_q = clock_quarter();
    do { n = clk_ext_beats; q0 = clk_ext_quarter; from = clk_ext_at; } while (n != clk_ext_beats);   /* (TIMER5 may come between) */
    if (!q0 || !clk_ext_lock || n == clk_seen) return;   /* (nothing measured since START) */
    q = (int32_t)q0;
    d = (int32_t)(at - from);
    if (d < -q || d > 4 * q) return;            /* (the master's last beat is long ago) */
    d %= q;                                     /* the master's beats counted on from its last one: how late are we? */
    if (d > q / 2) d -= q;
    else if (d < -q / 2) d += q;
    d = d > (int32_t)(FS / 125u) || d < -(int32_t)(FS / 125u) ? d / 2 : d / 8;   /* > 8 ms (START, a new tempo): pull hard;
                                                 * else softly, that is jitter. It is measured on this very beat, so
                                                 * what the last beats made up for is in it and it cannot overshoot */
    clk_q = q0 - (uint32_t)clk_clamp(d, -q / 32, q / 32);
}

static void clk_block(uint32_t ofs)             /* CLK_CTL frames from ofs in this audio block */
{
    uint32_t q, r = clk_req;
    if (r) {
        clk_req = 0;
        if (r == 1u) {                          /* start: tick 0 in this block */
            clk_run = 1; clk_tick = 0; clk_beat_cnt = 0; clk_tick_in = 0;
            clk_q = 0; clk_seen = clk_ext_beats;
        } else clk_run = 0;
    }
    if (!clk_run) { clk_q = 0; return; }
    if (clk_beat_cnt < CLK_CTL) {
        clk_latch(clk_frames - clk_beat_cnt);
#ifdef TRACE
        TRACE('B', clk_tick / CLK_PPQN, clk_frames - clk_beat_cnt);   /* (tests/clock_sync_test.py: the beat's frame) */
#endif
        clk_ui_beat++;
    }
    q = clk_q;
    while (clk_tick_in < CLK_PPQN) {            /* the ticks of this beat that fall in these frames */
        uint32_t at = clk_tick_in * q / CLK_PPQN;
        if (at >= clk_beat_cnt + CLK_CTL) break;
        CLOCK_TICK(clk_tick, ofs + (at > clk_beat_cnt ? at - clk_beat_cnt : 0u));
        clk_tick++;
        clk_tick_in++;
    }
    clk_beat_cnt += CLK_CTL;
    if (clk_beat_cnt >= q) {                    /* the next beat (a DAW's quarter is any length) */
        clk_beat_cnt = clk_beat_cnt - q < CLK_CTL ? clk_beat_cnt - q : 0u;
        while (clk_tick_in < CLK_PPQN) { CLOCK_TICK(clk_tick, ofs + CLK_CTL - 1u); clk_tick++; clk_tick_in++; }   /* (none left, unless q shrank) */
        clk_tick_in = 0;
    }
}

static void clock_audio(uint32_t n)             /* the audio ISR, once per block, before you render */
{
    uint32_t f, i = (clk_blk + 1u) & 1u;
    clk_blk_f[i] = clk_frames; clk_blk_t[i] = fm1_ticks();
    __asm__ volatile("" ::: "memory");
    clk_blk = i;
    for (f = 0; f < n; f += CLK_CTL) {
        clk_block(f);
        clk_frames += CLK_CTL;
    }
}

/* ---- the main loop */
static void clock_start(void) { clk_req = 1; }
static void clock_stop(void) { clk_req = 2; }
static void clock_toggle(void) { clk_req = clk_run ? 2u : 1u; }

static void clock_set_sync(uint32_t internal)   /* SYNC INTERNAL (1) or AUTO (0) */
{
    clk_sync_int = internal ? 1u : 0u;
    if (internal) { clk_ext_quarter = 0; clk_ext_lock = 0; clk_n = 0; }
}

static void clock_poll(void)                    /* each pass: a master that went quiet gives the tempo back */
{
    if (clk_ext_quarter && fm1_ms - clk_last > 1000u) { clk_ext_quarter = 0; clk_ext_lock = 0; clk_n = 0; }
}

static uint32_t clock_bpm10(void)               /* the tempo now, BPM x 10 */
{
    static volatile uint32_t shown;             /* (a tempo between two tenths stays on one of them) */
    uint32_t q = clk_ext_quarter, b, d;
    if (!q) return clk_tempo * 10u;
    b = (6000u * FS + q / 2u) / q;
    d = b > shown * 10u ? b - shown * 10u : shown * 10u - b;
    if (d > 7u) shown = (b + 5u) / 10u;
    return shown;
}

static void clock_tap(void)                     /* tap tempo: the mean of the last taps (a pause > 2 s starts again) */
{
    static uint32_t t_last, sum, n;
    uint32_t d = fm1_ms - t_last;
    t_last = fm1_ms;
    if (d > 2000u || d < 150u) { sum = n = 0; return; }
    if (n == 4u) { sum -= sum / 4u; n = 3; }
    sum += d; n++;
    d = sum / n;
    clk_tempo = (60000u + d / 2u) / d;
    if (clk_tempo < 40u) clk_tempo = 40u;
    if (clk_tempo > 240u) clk_tempo = 240u;
}
