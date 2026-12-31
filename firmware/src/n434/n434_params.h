/*
 * n434_params.h - the list with all settings of a sound.
 *
 * A sound is a row of integers; converting to times, frequencies and
 * levels happens in the engine.
 *
 * Columns of X(...):
 *   ID      name in the enum
 *   MIN/MAX range of the stored value
 *   CTR     centre: display = value - CTR
 *   SCL     scale for the display (1 = none; 10 = x10; -10 = /10)
 *   NAME    readable name
 *   EN      list with names of choices, or NULL
 */
#ifndef N434_PARAMS_H
#define N434_PARAMS_H

#include <stdint.h>

#define N434_OSC_PARAMS(X, P) \
    X(P##_OCTAVE,   62, 66, 64, 1, #P " Octave",        NULL) \
    X(P##_COARSE,   40, 88, 64, 1, #P " Coarse Tune",   NULL) \
    X(P##_FINE,     14,114, 64, 1, #P " Fine Tune",     NULL) \
    X(P##_PENVDEP,  0,127, 64, 1, #P " Pitch Env Depth", NULL) \
    X(P##_WAVE,     0,  6,  0, 1, #P " Wave Group",    n434_en_wave) \
    X(P##_SAW,      0, 11,  0, 1, #P " Saw Variation", NULL) \
    X(P##_SQR,      0,  9,  0, 1, #P " Square Variation", NULL) \
    X(P##_PLS,      0,  8,  0, 1, #P " Pulse Variation", NULL) \
    X(P##_TRI,      0,  4,  0, 1, #P " Tri/Sine Variation", NULL) \
    X(P##_SPECT,    0, 19,  0, 1, #P " Spectrum Variation", NULL) \
    X(P##_NOISE,    0,  9,  0, 1, #P " Noise Variation", NULL) \
    X(P##_PWMDEP,   0,127,  0, 1, #P " PWM Depth",     NULL) \
    X(P##_SUB,      0,  2,  0, 1, #P " Sub Oscillator", n434_en_sub)

#define N434_LFO_PARAMS(X, P) \
    X(P##_SW,       0,  1,  0, 1, #P " Switch",     n434_en_offon) \
    X(P##_WAVE,     0,  6,  0, 1, #P " Wave",       n434_en_lfowave) \
    X(P##_RATE,     0,127,  0, 1, #P " Rate",       NULL) \
    X(P##_BPMSYNC,  0,  1,  0, 1, #P " BPM Sync",   n434_en_offon) \
    X(P##_BEAT,     0,  6,  0, 1, #P " Sync Beat",  n434_en_beat) \
    X(P##_FADE,     0,127,  0, 1, #P " Fade Time",  NULL) \
    X(P##_KEYSYNC,  0,  1,  0, 1, #P " Key Sync",   n434_en_offon) \
    X(P##_D_OSC1,   1,127, 64, 1, #P " OSC1 Depth", NULL) \
    X(P##_D_OSC2,   1,127, 64, 1, #P " OSC2 Depth", NULL) \
    X(P##_D_FILT,   1,127, 64, 1, #P " Filter Depth", NULL) \
    X(P##_D_AMP,    1,127, 64, 1, #P " Amp Depth",  NULL) \
    X(P##_D_PAN,    1,127, 64, 1, #P " Pan Depth",  NULL)

#define N434_PARAMS(X) \
    /* --- algemeen --- */ \
    X(P_LEVEL,      0, 127,  0,  1, "Level",        NULL) \
    X(P_PAN,        0, 127, 64,  1, "Pan",          NULL) \
    X(P_ANALOGFEEL, 0, 127,  0,  1, "Analog Feel",        NULL) \
    X(P_SOLO,       0,   1,  0,  1, "Solo Switch",        n434_en_solo) \
    X(P_UNISON,     0,   1,  0,  1, "Unison Switch",      n434_en_offon) \
    X(P_LEGATO,     0,   2,  0,  1, "Legato Switch",      n434_en_legato) \
    X(P_PORTA_SW,   0,   2,  0,  1, "Portamento Switch",  n434_en_porta) \
    X(P_PORTA_TYPE, 0,   1,  0,  1, "Portamento Type",    n434_en_portatype) \
    X(P_PORTA_TIME, 0, 127,  0,  1, "Portamento Time",    NULL) \
    X(P_TEMPO,      200,2500,  0,-10, "Tempo (BPM)",  NULL) \
    X(P_INSFX_SW,   0,   1,  0,  1, "INS-FX Switch",      n434_en_offon) \
    X(P_REV_SW,     0,   1,  0,  1, "REV/DELAY Switch",   n434_en_offon) \
    X(P_REV_SEND,   0, 127,  0,  1, "REV/DELAY Send",     NULL) \
    X(P_INS_SERIES, 0,   1,  0,  1, "INS > REV Routing",  n434_en_series) \
    X(P_OSC_BAL,    1, 127, 64,  1, "OSC 1:2 Balance",    NULL) \
    X(P_OSC_SW,     0,   2,  0,  1, "Oscillator Switch",  n434_en_oscsw) \
    X(P_OSC_MODE,   0,   2,  0,  1, "OSC 1x2 Mode",       n434_en_oscmode) \
    X(P_BEND_RANGE, 0,  24,  0,  1, "Pitch Bend Range",   NULL) \
    X(P_MOD_LFOPIT, 1, 127, 64,  1, "CC1 LFO1 Pitch Sens",  NULL) \
    X(P_MOD_LFOCUT, 1, 127, 64,  1, "CC1 LFO1 Cutoff Sens", NULL) \
    X(P_MOD_LFOAMP, 1, 127, 64,  1, "CC1 LFO1 Amp Sens",  NULL) \
    X(P_MOD_CUT,    1, 127, 64,  1, "CC1 Cutoff Sens",    NULL) \
    X(P_AFT_AMP,    1, 127, 64,  1, "Aftertouch Amp Sens",    NULL) \
    X(P_AFT_CUT,    1, 127, 64,  1, "Aftertouch Cutoff Sens", NULL) \
    X(P_ARP_SW,     0,   1,  0,  1, "Arpeggiator Switch", n434_en_offon) \
    X(P_ARP_STYLE,  0,  63,  0,  1, "Arpeggio Style",     NULL) \
    X(P_ARP_GRID,   0,   8,  0,  1, "Arp Grid Type",      n434_en_grid) \
    X(P_ARP_MOTIF,  0,   9,  0,  1, "Arp Motif",          n434_en_motif) \
    X(P_ARP_DUR,    0,  11,  0,  1, "Arp Duration",       n434_en_dur) \
    X(P_ARP_OCT,    61,  67, 64,  1, "Arp Octave Range",   NULL) \
    X(P_CHORD_SW,   0,   1,  0,  1, "Chord Switch",       n434_en_offon) \
    X(P_CHORD_FORM, 0,  63,  0,  1, "Chord Form",         NULL) \
    X(P_PENV_A,     0, 127,  0,  1, "Pitch Env Attack",   NULL) \
    X(P_PENV_D,     0, 127,  0,  1, "Pitch Env Decay",    NULL) \
    X(P_FLT_TYPE,   0,   4,  0,  1, "Filter Type",        n434_en_filter) \
    X(P_FLT_SLOPE,  0,   1,  0,  1, "Filter Slope",       n434_en_slope) \
    X(P_CUTOFF,     0, 127,  0,  1, "Cutoff",             NULL) \
    X(P_CUT_KF,     44,  84, 64, 10, "Cutoff Keyfollow",   NULL) \
    X(P_CUT_VEL,    1, 127, 64,  1, "Cutoff Velocity Sens", NULL) \
    X(P_RESO,       0, 127,  0,  1, "Resonance",          NULL) \
    X(P_FENV_DEPTH, 1, 127, 64,  1, "Filter Env Depth",   NULL) \
    X(P_FENV_AVEL,  1, 127, 64,  1, "Filter Env Attack Vel Sens", NULL) \
    X(P_FENV_A,     0, 127,  0,  1, "Filter Env Attack",  NULL) \
    X(P_FENV_D,     0, 127,  0,  1, "Filter Env Decay",   NULL) \
    X(P_FENV_S,     0, 127,  0,  1, "Filter Env Sustain", NULL) \
    X(P_FENV_R,     0, 127,  0,  1, "Filter Env Release", NULL) \
    X(P_AMP_VEL,    1, 127, 64,  1, "Amp Level Vel Sens", NULL) \
    X(P_AENV_AVEL,  1, 127, 64,  1, "Amp Env Attack Vel Sens", NULL) \
    X(P_AENV_KF,    54,  74, 64, 10, "Amp Env Time Keyfollow", NULL) \
    X(P_AENV_A,     0, 127,  0,  1, "Amp Env Attack",     NULL) \
    X(P_AENV_D,     0, 127,  0,  1, "Amp Env Decay",      NULL) \
    X(P_AENV_S,     0, 127,  0,  1, "Amp Env Sustain",    NULL) \
    X(P_AENV_R,     0, 127,  0,  1, "Amp Env Release",    NULL) \
    N434_LFO_PARAMS(X, LFO1) \
    N434_LFO_PARAMS(X, LFO2) \
    /* --- INS-FX --- */ \
    X(P_INS_TYPE,   0,  34, 0, 1, "INS-FX Type",      n434_en_insfx) \
    X(P_INS_INT,    32768, 32895, 32768, 1, "INS-FX Intensity", NULL) \
    X(P_INS_COLOR,  32768, 32895, 32768, 1, "INS-FX Color",     NULL) \
    X(P_INS_RATE,   32768, 32895, 32768, 1, "INS-FX Rate",      NULL) \
    X(P_INS_LEVEL,  32768, 32895, 32768, 1, "INS-FX Level",     NULL) \
    /* --- REV/DELAY --- */ \
    X(P_REV_TYPE,   0,   9, 0, 1, "REV/DELAY Type",   n434_en_rev) \
    X(P_REV_LEVEL,  32768, 32895, 32768, 1, "REV/DELAY Level",  NULL) \
    X(P_REV_TIME,   32768, 33768, 32768, 1, "REV/DELAY Time",   NULL) \
    X(P_REV_FBK,    32768, 32866, 32768, 1, "REV/DELAY Feedback", NULL) \
    X(P_REV_LR,     32768, 32895, 32768, 1, "L-R Shift / Mod Depth", NULL) \
    X(P_REV_HF,     32768, 32893, 32768, 1, "HF Damp / Mod Rate", NULL) \
    /* --- Oscillatoren --- */ \
    N434_OSC_PARAMS(X, OSC1) \
    N434_OSC_PARAMS(X, OSC2)

#define N434_ENUM_ID(ID, ...) ID,
typedef enum { N434_PARAMS(N434_ENUM_ID) N434_NPARAMS } N434ParamId;
#undef N434_ENUM_ID

typedef struct {
    uint16_t    min, max, ctr;
    int8_t      scl;
    const char *name;
    const char *const *en;   /* list ending in NULL, or NULL */
} N434ParamDesc;

extern const N434ParamDesc n434_params[N434_NPARAMS];

#endif
