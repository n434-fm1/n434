/*
 * n434_player.h - links keys, Chord Memory, arpeggiator and sound engine.
 *
 *   key -> (Chord Memory) -> (arpeggiator) -> sound engine
 *
 * The keys of the FM-1 aren't touch sensitive: they play with a
 * fixed velocity (which can be set). The arpeggiator uses the velocity per step
 * from the style, so accents do work. An external keyboard (USB/TRS MIDI)
 * can pass on its own velocity.
 */
#ifndef N434_PLAYER_H
#define N434_PLAYER_H

#include "n434_fx.h"
#include "n434_arp.h"
#include "n434_drums.h"
#include "n434_rhythm.h"
#include "n434_effects.h"
#include "n434_rhythm_data.h"
#include "n434_roll.h"

/* The drum part (mini Performance): runs apart from the sound. It starts with REC (by hand) or,
 * when RHYTHM KEY is on, together with the arpeggiator when you press a key. */
enum { RHY_STOPPED, RHY_KEYS, RHY_MANUAL };

/* Recording a style of your own:
 *   REALTIME  count in one bar with the metronome, then the loop (1..32 steps) goes round; what you play
 *             falls on the nearest step. You can play along in every round: stacking layers.
 *   STEP      each key (or chord) fills one step; TIE, REST, TO TOP, BACK as buttons.
 * The result is temporary until you store it; it plays as the style at once. */
enum { REC_OFF, REC_COUNT, REC_REAL, REC_STEP };
enum { REC_RHYTHM, REC_ARP };
enum { REC_TIE, REC_REST, REC_TOP, REC_BACK };
typedef struct {
    int      mode, target;                  /* REC_..., REC_RHYTHM / REC_ARP */
    N434ArpStyle st;                        /* what is being recorded (and after that the temporary style) */
    int      length, grid;                  /* realtime: length of the loop; grid of the style */
    int      count;                         /* counting in: ticks until the recording starts */
    int      step, ticks_left, step_len, elapsed;
    uint32_t touched;                       /* steps that were replaced in this round */
    int      mpos;                          /* metronome: ticks in the beat */
    uint32_t acc;                           /* tempo counter (as the arp) */
    int      cursor, top, held, chord, maxstep;   /* step input */
    int8_t   hrow[128], hstep[128];         /* realtime arp: pressed note -> row and first step (for the length) */
    int      ext_ticks;                     /* MIDI clock: ticks for the recording */
    int      roll;                          /* the recording goes to the pattern (ROLL) of the chosen track; st is left alone then */
} N434Rec;
/* A synth track: a sound with its own arpeggiator and pressed keys. The voices are shared (N434FxPool),
 * the drum part runs apart. Tempo, swing and clock go for all together. */
#define N434_LEVEL_1 100
#define N434_NUBEAT 88                           /* your own rhythms: U01..U88 */
#define N434_NRHY (N434_NRSTY + N434_NUBEAT)
extern const N434ArpStyle n434_rhythm_empty;     /* a U number with nothing on it: 16 steps of silence */
#define N434_NPAT 16                             /* patterns per synth track: A..P */
#define N434_ROLL_ACT 16                        /* so many notes from a pattern at a time */
enum { PART_BASS, PART_CHORDS, PART_LEAD };
typedef struct {
    N434FxSynth synth;
    N434Arp     arp;
    uint8_t     exp[128][16];           /* which notes a key switched on */
    uint8_t     nexp[128];
    int         level;                  /* volume in the mix, 0..127 (100 = the sound as it is, 127 = +4 dB) */
    int         send;                   /* how much to REV/DELAY, 0..127; -1 = as the sound says */
    int         mute;
    N434Roll   *pat;                    /* the N434_NPAT patterns A..P of this track (page ROLL); one of them runs along with the rhythm.
                                         * They live apart from this struct (n434_player_init: one set, so one player at a time has patterns) */
    int         ed;                     /* the pattern shown on ROLL: edits and recording go here, and it plays when no song runs */
    int         play, from, once;       /* the pattern that plays (-1: none), the bar it started on, 1x: play it once */
    int         pstep;                  /* the step of that pattern that sounds now, -1 = silent */
    struct { uint8_t start, note, key, age, used; } act[N434_ROLL_ACT];   /* notes from the pattern that sound now (key: with TRANSP) */
    uint32_t    ukey[4], rkey[4];       /* who holds a note: you (key, MIDI), the pattern */
    int         fresh;                  /* the pattern started the arpeggiator in this block: the tick in the bar + 1 */
    int         rfed;                   /* the last note for the arpeggiator came from the pattern */
    int32_t     ins;                    /* gain when this track misses its insert effect (n434_effects_ins_gain) */
    int32_t     sendg;                  /* the send that sounds now (Q24); glides like gain */
    int32_t     gain;                   /* the gain that sounds now (Q24); glides to level and mute in ~3 ms, without a click */
} N434Part;
/* SONG: a list of lines. A line holds a pattern per synth track and a rhythm, each looped or played once (1x).
 * It lasts as long as its longest pattern, TIMES over. */
#define N434_SONG_LINES 32
#define N434_SONG_DRUMS N434FX_PARTS
typedef struct {
    uint8_t pat[N434FX_PARTS + 1];      /* 0 = nothing; tracks: 1..16 = A..P; drums: 1..88 = the rhythm */
    uint8_t once;                       /* bit per track: 1x */
    uint8_t times;                      /* 1..16; 0 = the end of the song */
} N434SongLine;
enum { NX_NONE, NX_SONG, NX_END, NX_BAR };           /* the next number: at the end of the song, of the line (or the longest pattern), at the next bar */
enum { LP_OFF, LP_LINE, LP_BAR };
/* GROOVE: the notes stay where they are in the patterns, only the moment they sound moves, in ticks of 1/24 of a sixteenth.
 * FEEL says how late each sixteenth of the bar comes, for the kick, the snare, the hats, the other drums and the melodic tracks;
 * LATE holds a whole track back, HUMAN adds small differences in time and velocity. All 0 = as without it, to the last bit. */
enum { N434_FEEL_STRAIGHT, N434_FEEL_LAID, N434_FEEL_LAZY, N434_FEEL_STUMBLE, N434_NFEEL };
#define N434_LATE_MAX 12
typedef struct { uint8_t feel, amount, late[N434FX_PARTS + 1], human; } N434Groove;   /* N434_FEEL_..., 0..100 %, 0..12 ticks (the last one: DRUMS), 0..10 */
/* all of it in 26 bits, as SETUPs, the settings and the queue of the sound have it. FIXED: never change what a bit means */
static inline uint32_t groove_bits(const N434Groove *g)         /* 26 bits; 0 = as before v1.8 */
{
    uint32_t b = (uint32_t)(g->feel & 3u) | (uint32_t)(10 - g->amount / 10) << 2 | (uint32_t)g->human << 6, k;
    for (k = 0; k < N434FX_PARTS + 1u; k++) b |= (uint32_t)g->late[k] << (10u + 4u * k);
    return b;
}
static inline void groove_from(N434Groove *g, uint32_t b)
{
    uint32_t k, x = b >> 2 & 15u;
    g->feel = b & 3u; g->amount = (uint8_t)(x > 10u ? 100u : 100u - x * 10u);
    x = b >> 6 & 15u; g->human = (uint8_t)(x > 10u ? 0u : x);
    for (k = 0; k < N434FX_PARTS + 1u; k++) { x = b >> (10u + 4u * k) & 15u; g->late[k] = (uint8_t)(x > N434_LATE_MAX ? 0u : x); }
}
#define N434_GQ 32
typedef struct N434Player_s {
    N434FxPool  pool;                   /* the 8 voices */
    N434Part    part[N434FX_PARTS];
    int         sel;                    /* the chosen track: keys, sound, recording and ARP grid */
    int         fxp;                    /* FX TRACK: this track has its insert effect, and picks the reverb */
    const N434ArpStyle  *styles[64];    /* the built-in ones by default; can be replaced by an import */
    const N434ChordForm *chords[64];
    int         velocity;               /* fixed velocity for our own keys */
    N434Effects fx;                     /* INS-FX and REV/DELAY of the sound (not on the drums) */
    N434Drums   drums;
    int         dlevel;                 /* DRUMS in the mix, 0..127 (100 = as the drum kit is) */
    int         dmute;
    int32_t     dgain;
    N434Rhythm  rhy;
    const N434DrumSet   *dset;          /* the chosen drum kit */
    const N434ArpStyle  *rstyles[N434_NRHY];    /* the rhythms: 01..88 built in, then your own U01..U88 */
    int         rstyle, rgrid;
    int         rhy_keys;               /* Rhythm part switch: starts with the keys (through the arp) */
    int         rhy_mode;               /* RHY_STOPPED / RHY_KEYS / RHY_MANUAL */
    int         rstep;                  /* patterns: the step that sounds now (0..63), -1 = silent */
    int         rabs;                   /* sixteenths since the start (-1 = stopped) */
    struct { uint8_t note, vel, held, used; int start, end; } rn[N434_ROLL_ACT];   /* playing in: not in the pattern yet */
    N434SongLine song[N434_SONG_LINES]; /* written by the app; a line is read when it starts */
    N434SongLine line;                  /* the line that plays */
    int         song_on, song_wait;     /* playing a song; starts at the next bar */
    int         song_pos, song_pass;    /* line, and how often it has been played */
    int         song_line, song_from, song_len;   /* the bar the line started on, the bar this pass started on, bars per pass */
    int         song_hush;              /* the drums are silent on this line */
    int         song_stop;              /* after the last line: 0 from the top again, 1 stop, 2 the next number when one waits (nx), otherwise as 0 */
    uint32_t    song_ends;              /* how many times a song stopped by itself */
    int         song_gone;              /* the line that plays was deleted: song_pos is the one after it */
    int         song_over;              /* the end came: everything stops with the next block */
    /* LIVE. The next number waits outside the player; nx_take() puts it in place (patterns, song, sounds, rhythm) at the start
     * of a bar, or at once when all stands still. */
    int         nx;                     /* NX_...: when it comes in */
    int       (*nx_take)(struct N434Player_s *pl);   /* 1 = it is in place now */
    int         nx_from;                /* the bar this number started on */
    int         loop;                   /* LP_...: this line of the song, or this bar, again and again */
    int         trip, trip_hold;        /* PADS in LIVE: a side step of the rhythm, for a bar or as long as it is held */
    int         trip_want, trip_pat;    /* the rhythm that comes at the next bar (-1: none); another rhythm plays */
    int         home_step;              /* the step of its own rhythm at the start of this bar */
    uint32_t roll_rnd;                  /* the dice for CHANCE on notes; only used for those, so all else stays the same */
    N434Groove  groove;                 /* set with n434_player_groove() */
    int         gon;                    /* some of it is on */
    uint8_t     gtab[N434FX_PARTS + 4][16];   /* ticks late per sixteenth: the tracks, then kick, snare, hats and the rest */
    struct { uint8_t note, vel, left; } gq[N434_GQ];   /* drum hits that still have to come */
    int         gqn;
    struct { int step, left, late; } gs[N434FX_PARTS];   /* the step of the patterns that still has to come (left 0 = none), and how late it was */
    uint32_t    grnd;
    /* LIVE FX: a filter over the whole mix, and THROW: a track goes all the way into the reverb or delay for a bar */
    int         lf_to, lf_reso;         /* -64 (dull) .. 0 (off: nothing is computed) .. 64 (thin); 0..127 */
    int32_t     lf_pos;                 /* where the filter is now, x 256: it glides */
    int32_t     lf_k, lf_a1, lf_a2, lf_a3;   /* its factors (Q24), and for which place and RESO they are */
    int32_t     lf_at, lf_ic[4];
    int32_t     thr[N434FX_PARTS], thr_tail;   /* samples left; the reverb stays on until it has died away */
    N434ArpStyle trip_st;               /* RANDOM: the varied copy that plays */
    int         rtransp;                /* TRANSP for the notes from the patterns */
    N434Rec     rec;
    int         rtemp, atemp;           /* the recorded style plays (rhythm / arp), not stored yet */
    int         atemp_part;             /* arp: the track the temporary style belongs to */
    int         akeep;                  /* the same for an edited arpeggio (atemp_part, atemp_idx) */
    int         rkeep, ridx;            /* the edited rhythm waits in rec.st while another number plays, and of which number it is */
    int         atemp_idx;              /* arp: the style of the patch when the recording began */
    int         ext;                    /* the MIDI clock leads: arp, rhythm and recording run on n434_player_ext_ticks */
    uint32_t    rmute[4];               /* drum keys the rhythm doesn't play now (bit per note): live on/off */
    int         meter;                  /* 1 = measure each track (only while MIX is on the screen) */
    int32_t     peak[N434FX_PARTS + 1]; /* the highest sample since the app put it at 0, after insert effect, volume and mute, before
                                           reverb and delay; Q24, 1 << 22 = full. The last one: DRUMS */
} N434Player;

static inline int32_t n434_mul24(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 24); }
static inline N434Part *n434_cur(N434Player *pl) { return &pl->part[pl->sel]; }

void n434_player_init(N434Player *pl, int32_t samplerate);
void n434_player_set_patch(N434Player *pl, const N434Patch *p);
/* vel = 0 means: use the fixed velocity */
void n434_player_key(N434Player *pl, int note, int on, int vel);
/* the same for one track (0..2), whichever track is chosen */
void n434_player_part_patch(N434Player *pl, int part, const N434Patch *p);
void n434_player_part_key(N434Player *pl, int part, int note, int on, int vel);
void n434_player_part_hold(N434Player *pl, int part, int on);
void n434_player_select(N434Player *pl, int part);        /* the chosen track; what sounds goes on */
void n434_player_fx_part(N434Player *pl, int part);       /* FX TRACK */
void n434_player_send(N434Player *pl, int part, int send);   /* REV/DELAY send of a track, 0..127; -1 = as the sound says */
void n434_player_hold(N434Player *pl, int on);
/* All silent: stop the arpeggiator, let go of all voices. */
void n434_player_panic(N434Player *pl);
void n434_player_part_panic(N434Player *pl, int part);
void n434_player_render(N434Player *pl, int32_t *left, int32_t *right, int frames);
/* The output: +12 dB, with a limiter that looks one block ahead and turns down instead of distorting.
 * L and R are one block of N434FX_BLOCK (Q24) and become 16-bit samples, one block later. */
typedef struct { int32_t l[N434FX_BLOCK], r[N434FX_BLOCK], g, need; } N434Out;
void n434_out_block(N434Out *o, int32_t *L, int32_t *R);

/* Patterns (ROLL): start, stop and swing with the rhythm. Every note goes the same way as a key (CHORD, ARP);
 * edit with n434_roll_*() on part[k].pat[], a running note follows the change by itself. */
void n434_player_roll_clear(N434Player *pl, int part);
void n434_player_roll_dup(N434Player *pl, int part, int from, int to);   /* a whole pattern over another one */
/* Playing into the pattern of the chosen track: when the rhythm runs already, at once; otherwise a bar of count-in first. New notes
 * are added. Stop: n434_player_rec_stop(), and go = 1 lets the music go on. */
void n434_player_roll_rec(N434Player *pl);
void n434_player_roll_rec_stop(N434Player *pl, int go);

void n434_player_groove(N434Player *pl, const N434Groove *g);

void n434_player_throw(N434Player *pl, int part);         /* LIVE FX: this track into the reverb or delay for a bar; again = a bar from now */

/* drumpartij */
void n434_player_rhythm(N434Player *pl, const N434DrumSet *set, int style, int grid, int keys);
void n434_player_rhythm_toggle(N434Player *pl);            /* REC: start or stop */
void n434_player_rhythm_stop(N434Player *pl);
void n434_player_drum(N434Player *pl, int note, int vel);  /* one hit (preview) */
void n434_player_render_s16(N434Player *pl, int16_t *out, int frames);

/* MIDI clock: on (1) or off (0); ticks in 96 a quarter, before the next render */
void n434_player_set_ext(N434Player *pl, int on);
void n434_player_ext_ticks(N434Player *pl, int ticks);

/* recording */
void n434_player_rec_start(N434Player *pl, int target, int realtime, int length);
void n434_player_rec_stop(N434Player *pl);
void n434_player_rec_button(N434Player *pl, int which);   /* REC_TIE, REC_REST, REC_TOP, REC_BACK (step) */
void n434_player_temp_clear(N434Player *pl);              /* forget the temporary style */
void n434_player_temp_load(N434Player *pl, const N434ArpStyle *st, int part, int idx);

/* drum grid: edit the chosen rhythm style step by step (as a temporary style, like a recording) */
void n434_player_grid_begin(N434Player *pl);             /* a copy of the chosen style becomes the temporary one (if there is none yet) */
/* a whole rhythm as the edited one of number idx (the main loop asked first when another one goes) */
void n434_player_grid_load(N434Player *pl, const N434ArpStyle *st, int idx);
int  n434_player_grid_set(N434Player *pl, int step, int note, int vel);   /* vel 0 = off; 0 = done, -1 = too many instruments */
void n434_player_grid_len(N434Player *pl, int len);
void n434_player_grid_move(N434Player *pl, int from, int to);   /* row to another instrument; when that is there already: merge */
/* arp grid: edit the arpeggio style of the sound as a temporary style (grid_set/len/move work on that then) */
void n434_player_grid_begin_arp(N434Player *pl);
/* SONG: play from this line (at the next bar if something runs already); 0 = started, -1 = the song is empty */
int  n434_player_song_start(N434Player *pl, int line);
/* a copy of this line right after it (0 = done, -1 = the song is full), or the line gone; the song plays on where it was */
int  n434_player_song_copy(N434Player *pl, int line);
void n434_player_song_del(N434Player *pl, int line);
/* a whole song in its place (n lines, stop: song_stop). What plays goes on, also when lines came or went before it; when its own line is gone, as song_del */
void n434_player_song_load(N434Player *pl, const N434SongLine *s, int n, int stop);
int  n434_player_song_bars(const N434Player *pl, int line);   /* how many bars this line lasts, once through */
void n434_player_song_off(N434Player *pl);                /* leave the song: the patterns shown on ROLL go on at the next bar */
void n434_player_pattern(N434Player *pl, int part, int p);   /* the pattern shown on ROLL; it takes over at the next bar */
void n434_player_loop(N434Player *pl, int mode);          /* LIVE: LP_LINE (only in a song), LP_BAR, or LP_OFF: on from here */
/* PADS in LIVE: RANDOM at once (style -1), another rhythm at the next bar; back to its own at the bar after you let go */
void n434_player_trip(N434Player *pl, int style, uint32_t seed);
void n434_player_trip_end(N434Player *pl);
int  n434_player_rec_stop_go(N434Player *pl);             /* stop recording; a rhythm goes on right where the recording was */
/* RANDOM: vary the rhythm lightly (as a temporary style, the downbeats stay; a bit more every time);
 * ORIGINAL: back to the stored rhythm (on the bar) */
void n434_player_mutate(N434Player *pl, uint32_t seed);
void n434_player_rhythm_orig(N434Player *pl);
/* live: a drum key in the rhythm muted (1) or on again (0); preview and recording sound as usual */
void n434_player_mute(N434Player *pl, int note, int on);

#endif
