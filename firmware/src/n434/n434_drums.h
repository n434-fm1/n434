/*
 * n434_drums.h - drum sounds by synthesis (no samples).
 *
 * No samples: each instrument is a small synthesis model (a sine with a pitch envelope,
 * filtered noise, six "metal" square waves, ...).
 * Integers only (the FM-1 has no FPU); audio in Q24, as in n434_fx.
 *
 * A drum kit (Rhythm Set) links each key (note 35..98) to an instrument.
 * Per key: level, pan, tune, decay and tone (the "Rhythm Tone" settings).
 */
#ifndef N434_DRUMS_H
#define N434_DRUMS_H

#include <stdint.h>

#define N434_DRUM_LO     35                     /* lowest note of a drum kit */
#define N434_DRUM_N      64                     /* notes 35..98 */
#define N434_DRUM_SOUND  6             /* hits that may ring at once */
#define N434_DRUM_VOICES 8             /* + 2 that fade out to make room */

enum {                                          /* the synthesis models */
    DM_NONE, DM_KICKA, DM_KICKB, DM_KICKC, DM_KICKTIGHT, DM_SNRA, DM_SNRB, DM_SNRBREAK,
    DM_CLAP, DM_RIMA, DM_RIMB, DM_HHCA, DM_HHPA, DM_HHOA, DM_HHCB, DM_HHPB, DM_HHOB,
    DM_TOM, DM_COWBELL, DM_CRASH, DM_CRASHREV, DM_RIDE, DM_TAMB, DM_SHAKER, DM_BONGOHI, DM_BONGOLO,
    DM_BEAT, DM_BLIP, DM_ZAP, DM_ZING, DM_KICKGAB, DM_COUNT
};

typedef struct {                                /* the instrument under a key (fixed) */
    uint8_t model;
    int8_t  tune;                               /* semitones from the model */
    uint8_t decay, tone;                        /* 64 = the model as it is */
} N434DrumInst;

typedef struct {                                /* Rhythm Tone: what you set per key */
    uint8_t level;                              /* 0..127 */
    uint8_t pan;                                /* 0..127, 64 = midden */
    uint8_t tune;                               /* 40..88, 64 = 0 (-24..+24 semitones) */
    uint8_t decay;                              /* 0..127, 64 = as the instrument */
    uint8_t tone;                               /* 0..127, 64 = as the instrument */
} N434DrumTone;

typedef struct {
    uint8_t      kit;                           /* which key layout (n434_drum_kits) */
    uint8_t      level;                         /* Rhythm Set Level 0..127 */
    N434DrumTone tone[N434_DRUM_N];
} N434DrumSet;

typedef struct {
    const char  *name;
    N434DrumInst inst[N434_DRUM_N];
} N434DrumKit;

typedef struct {
    int32_t ic1, ic2, a1, a2, a3, k;            /* TPT filter (as in n434_fx) */
} N434DrumSvf;

typedef struct {
    uint8_t  active, model, note, group;        /* group: mute group (hi-hats choke each other) */
    uint8_t  drive, nfilt, mono;
    uint32_t age;
    int32_t  gl, gr;                            /* gain left/right, Q24 */
    uint32_t ph[6], inc[6];                     /* oscillatoren */
    uint32_t inc_end;                           /* pitch envelope: end step */
    int32_t  pitch, pk16;                       /* Q24, 1 = start, runs to 0; decay per 16 samples */
    int32_t  amp, ak, ak16;                     /* main envelope (Q24), decay per sample and per 16 (Q31) */
    int32_t  amp2, k216;                        /* second tone (snare A, rim) */
    int32_t  namp, nk, nk16;                    /* ruisenvelope */
    int32_t  gnoise, sq;                        /* noise mix; amplitude of one metal square wave */
    int32_t  hp_s, hp_a;                        /* high-pass (one pole) for the cymbals */
    int32_t  t;                                 /* samples since the strike */
    int32_t  len;                               /* reversed cymbal, clap, shaker: length */
    uint32_t rnd;
    N434DrumSvf f1;
} N434DrumVoice;

typedef struct {
    int32_t       sr;
    N434DrumVoice v[N434_DRUM_VOICES];
    uint32_t      clock, rnd;
} N434Drums;

extern const N434DrumKit n434_drum_kits[];
extern const int         n434_drum_nkits;
extern const char *const n434_drum_model_names[DM_COUNT];   /* short, for the screen */

void n434_drums_init(N434Drums *d, int32_t samplerate);
/* A hit on key note with velocity 1..127, following drum kit set. */
void n434_drums_hit(N434Drums *d, const N434DrumSet *set, int note, int vel);
/* Adds the sound to L and R (Q24); any number of frames. */
void n434_drums_render(N434Drums *d, int32_t *L, int32_t *R, int frames);
int  n434_drums_active(const N434Drums *d);
/* Fill a drum kit with the default settings of kit k. */
void n434_drumset_init(N434DrumSet *s, int kit);

#endif
