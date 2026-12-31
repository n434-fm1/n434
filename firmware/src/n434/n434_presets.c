/* n434_presets.c - see n434_presets.h. Integers only: runs on the FM-1 too. */
#include "n434_presets.h"

#define SET(id, v) n434_patch_set(p, id, v)
static void fx_ins(N434Patch *p, int type, int i, int c, int r, int l);
#define GAIN6(p)  fx_ins(p, 7, 0, 10, 15, 1)               /* COMPRESSOR without a threshold: only +6 dB (all just as loud) */

/* ---- sounds (batch 2) */
static void pr_bas(N434Patch *p) {
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 0); SET(OSC1_SUB, 1);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 38); SET(P_RESO, 35);
    SET(P_FENV_DEPTH, 64 + 32); SET(P_FENV_A, 0); SET(P_FENV_D, 52); SET(P_FENV_S, 20); SET(P_FENV_R, 30);
    SET(P_AENV_A, 0); SET(P_AENV_D, 60); SET(P_AENV_S, 95); SET(P_AENV_R, 18);
    SET(P_SOLO, 0); SET(P_AMP_VEL, 64 + 30);
    SET(P_LEVEL, 127);
    GAIN6(p); SET(P_LEVEL, 104);   /* as loud as the rest of its group (measured) */
}
static void pr_supersaw(N434Patch *p) {
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 11);
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 96); SET(P_RESO, 12);
    SET(P_FENV_DEPTH, 64 + 12); SET(P_FENV_D, 60); SET(P_FENV_S, 40);
    SET(P_AENV_A, 8); SET(P_AENV_D, 70); SET(P_AENV_S, 100); SET(P_AENV_R, 55);
    SET(P_LEVEL, 76);   /* as loud as the rest of its group (measured) */
}
static void pr_pwm(N434Patch *p) {
    SET(OSC1_WAVE, 3); SET(OSC1_PWMDEP, 95);
    SET(OSC2_WAVE, 3); SET(OSC2_PWMDEP, 80); SET(OSC2_FINE, 64 + 9);
    SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64);
    SET(LFO2_SW, 1); SET(LFO2_WAVE, 0); SET(LFO2_RATE, 42);
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 82); SET(P_RESO, 8); SET(P_CUT_KF, 69);
    SET(P_AENV_A, 78); SET(P_AENV_D, 80); SET(P_AENV_S, 110); SET(P_AENV_R, 78);
    SET(P_ANALOGFEEL, 45);
    SET(P_LEVEL, 59);
}
static void pr_sync(N434Patch *p) {
    SET(P_OSC_MODE, 2); SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64 - 35);
    SET(OSC1_WAVE, 0); SET(OSC1_COARSE, 64 + 12); SET(OSC1_PENVDEP, 64 + 38);
    SET(OSC2_WAVE, 0);
    SET(P_PENV_A, 0); SET(P_PENV_D, 72);
    SET(P_SOLO, 0); SET(P_LEGATO, 1); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 38);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, 1); SET(LFO1_RATE, 72); SET(LFO1_FADE, 70);
    SET(LFO1_D_OSC1, 64 + 12); SET(LFO1_D_OSC2, 64 + 12);
    SET(P_AENV_A, 2); SET(P_AENV_D, 60); SET(P_AENV_S, 105); SET(P_AENV_R, 30);
    SET(P_LEVEL, 90);
}
static void pr_ring(N434Patch *p) {
    SET(P_OSC_MODE, 1); SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64 - 25);
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 19);
    SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1);
    SET(P_FLT_TYPE, 3); SET(P_CUTOFF, 35);
    SET(P_AENV_A, 0); SET(P_AENV_D, 92); SET(P_AENV_S, 0); SET(P_AENV_R, 92);
    GAIN6(p);
    SET(P_LEVEL, 75);   /* as loud as the rest of its group (measured) */
}
static void pr_acid(N434Patch *p) {
    SET(OSC1_WAVE, 1); SET(OSC1_SQR, 0);
    SET(P_SOLO, 0); SET(P_LEGATO, 1); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 30);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 30); SET(P_RESO, 108);
    SET(P_FENV_DEPTH, 64 + 48); SET(P_FENV_A, 0); SET(P_FENV_D, 46); SET(P_FENV_S, 0); SET(P_FENV_R, 20);
    SET(P_CUT_VEL, 64 + 35);
    SET(P_AENV_A, 0); SET(P_AENV_D, 70); SET(P_AENV_S, 100); SET(P_AENV_R, 10);
    SET(P_LEVEL, 63);
}
static void pr_spect(N434Patch *p) {
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 5);
    SET(OSC2_WAVE, 5); SET(OSC2_SPECT, 7); SET(OSC2_FINE, 64 + 6);
    SET(P_OSC_SW, 2);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, 1); SET(LFO1_RATE, 66); SET(LFO1_FADE, 60);
    SET(LFO1_D_OSC1, 64 + 9); SET(LFO1_D_OSC2, 64 + 9);
    SET(P_AENV_A, 50); SET(P_AENV_D, 80); SET(P_AENV_S, 110); SET(P_AENV_R, 60);
    SET(P_ANALOGFEEL, 30);
    SET(P_LEVEL, 73);
}
static void pr_sweep(N434Patch *p) {
    SET(OSC1_WAVE, 0);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 20); SET(P_RESO, 64);
    SET(P_FENV_DEPTH, 127); SET(P_FENV_A, 100); SET(P_FENV_D, 100); SET(P_FENV_S, 0); SET(P_FENV_R, 60);
    SET(P_AENV_A, 0); SET(P_AENV_S, 127); SET(P_AENV_R, 40);
    SET(P_LEVEL, 75);   /* as loud as the rest of its group (measured) */
}

/* ---- arpeggiator (batch 3) */
static void pr_pluck(N434Patch *p) {
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 52); SET(P_RESO, 40);
    SET(P_FENV_DEPTH, 64 + 34); SET(P_FENV_D, 48); SET(P_FENV_S, 10);
    SET(P_AENV_D, 62); SET(P_AENV_S, 70); SET(P_AENV_R, 30); SET(P_CUT_VEL, 64 + 30);
}
static void pr_a1(N434Patch *p) { pr_pluck(p); SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 0); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 0); SET(P_ARP_DUR, 2);
    GAIN6(p); SET(P_LEVEL, 98);
}
static void pr_a2(N434Patch *p) { pr_pluck(p); SET(P_CUTOFF, 60); SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 48); SET(P_ARP_GRID, 7);
                               SET(P_ARP_MOTIF, 2); SET(P_ARP_DUR, 5); SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 16);
    GAIN6(p); SET(P_LEVEL, 74);
}
static void pr_a3(N434Patch *p) { SET(OSC1_WAVE, 1); SET(P_CUTOFF, 75); SET(P_RESO, 20); SET(P_AENV_D, 50); SET(P_AENV_S, 60); SET(P_AENV_R, 20);
                               SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 2); SET(P_ARP_GRID, 4); SET(P_ARP_MOTIF, 0); SET(P_ARP_DUR, 0); SET(P_ARP_OCT, 66);
    SET(P_LEVEL, 120);
    GAIN6(p); SET(P_LEVEL, 105);   /* as loud as the rest of its group (measured) */
}
static void pr_a4(N434Patch *p) { SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 38); SET(P_RESO, 85);
                               SET(P_AENV_A, 20); SET(P_AENV_S, 120); SET(P_AENV_R, 50);
                               SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 16); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 0); SET(P_ARP_DUR, 10);
    SET(P_LEVEL, 72);
}
static void pr_a5(N434Patch *p) { SET(OSC1_WAVE, 1); SET(OSC1_SUB, 1); SET(P_SOLO, 0); SET(P_LEGATO, 1); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 25);
                               SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 35); SET(P_RESO, 60); SET(P_FENV_DEPTH, 64 + 30); SET(P_FENV_D, 55); SET(P_FENV_S, 30);
                               SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 49); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 6); SET(P_ARP_DUR, 9); SET(P_ARP_OCT, 63);
    SET(P_LEVEL, 93);   /* as loud as the rest of its group (measured) */
}

/* ---- rave pack: hoover, reese, stabs, acid, pads. Effects: R(x) = raw effect value 0..127 */
#define R(v) (32768 + (v))
/* INS-FX: type and the four knobs (see n434_effects.c: INTENSITY is a knob 0..127,
 * COLOR/RATE/LEVEL the setting itself, e.g. EQ gain 15 = 0 dB, phase in steps of 2 degrees) */
static void fx_ins(N434Patch *p, int type, int i, int c, int r, int l) {
    SET(P_INSFX_SW, 1); SET(P_INS_TYPE, type); SET(P_INS_INT, R(i)); SET(P_INS_COLOR, R(c)); SET(P_INS_RATE, R(r)); SET(P_INS_LEVEL, R(l));
}
static void fx_rev(N434Patch *p, int type, int send, int level, int time, int fbk, int hf) {
    SET(P_REV_SW, 1); SET(P_REV_TYPE, type); SET(P_REV_SEND, send); SET(P_REV_LEVEL, R(level)); SET(P_REV_TIME, R(time));
    SET(P_REV_FBK, R(fbk)); SET(P_REV_HF, R(hf));
}
static void pr_hoover(N434Patch *p) {                       /* hoover:
                                                              * a bass two octaves below the note that carries the sound, above it a
                                                              * beating stack of saws with a sub, and every note dives in from ~7 semitones
                                                              * above the note (~0.6 s). */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 0); SET(OSC1_OCTAVE, 62);               /* bass: triangle, -2 octaves */
    SET(OSC2_WAVE, 0); SET(OSC2_SAW, 10); SET(OSC2_SUB, 1); SET(OSC2_FINE, 64 + 7);   /* stack of saws + sub (-1 oct) */
    SET(P_OSC_SW, 2); SET(P_OSC_BAL, 55);
    SET(P_PENV_A, 0); SET(P_PENV_D, 96); SET(OSC1_PENVDEP, 88); SET(OSC2_PENVDEP, 88);   /* dive: +7 semitones, ~0.6 s */
    SET(LFO1_SW, 1); SET(LFO1_WAVE, 1); SET(LFO1_RATE, 70); SET(LFO1_FADE, 85); SET(LFO1_D_OSC1, 64 + 5); SET(LFO1_D_OSC2, 64 + 5);   /* the vibrato only comes when the note stands */
    SET(P_SOLO, 0); SET(P_LEGATO, 1); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 55); SET(P_UNISON, 1);
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 115); SET(P_RESO, 20);
    SET(P_AENV_A, 3); SET(P_AENV_D, 80); SET(P_AENV_S, 115); SET(P_AENV_R, 50);
    fx_ins(p, 13, 20, 90, 110, 50);                          /* WIDE CHORUS */
    fx_rev(p, 2, 40, 70, 100, 0, 90);
    SET(P_LEVEL, 119);
}
static void pr_stab(N434Patch *p) {                         /* wide minor stab on one key: 5 notes over an octave and a half */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 10);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 66); SET(P_RESO, 25);
    SET(P_FENV_DEPTH, 64 + 34); SET(P_FENV_A, 0); SET(P_FENV_D, 58); SET(P_FENV_S, 12); SET(P_FENV_R, 40);
    SET(P_AENV_A, 0); SET(P_AENV_D, 68); SET(P_AENV_S, 0); SET(P_AENV_R, 50); SET(P_CUT_VEL, 64 + 20);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 12);               /* 13 MIN WIDE */
    fx_rev(p, 0, 80, 90, 85, 0, 100);
    GAIN6(p); SET(P_LEVEL, 59);
}
static void pr_organ(N434Patch *p) {                        /* house organ: sine + square an octave up, clicky */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 + 12);
    SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64 - 22);
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 85); SET(P_RESO, 5);
    SET(P_AENV_A, 0); SET(P_AENV_D, 58); SET(P_AENV_S, 35); SET(P_AENV_R, 30);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 17);               /* 18 MIN7 */
    fx_rev(p, 0, 50, 70, 60, 0, 100);
    SET(P_LEVEL, 105);
}
static void pr_aciddist(N434Patch *p) {                     /* acid with distortion */
    pr_acid(p); SET(P_RESO, 115); SET(P_CUTOFF, 26);
    fx_ins(p, 5, 70, 1, 16, 35);                             /* DISTORTION 1 */
    fx_rev(p, 4, 35, 55, 539, 35, 70);                       /* DELAY SYNC 1/8. */
    SET(P_LEVEL, 55);
    SET(P_INS_LEVEL, R(47));   /* as loud as the rest of its group (measured) */
}
static void pr_jsub(N434Patch *p) {                         /* jungle sub bass: a sine that sinks in from above */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_OCTAVE, 63);
    SET(P_PENV_A, 0); SET(P_PENV_D, 34); SET(OSC1_PENVDEP, 64 + 14);
    SET(P_SOLO, 0); SET(P_LEGATO, 0);
    SET(P_FLT_TYPE, 0);
    SET(P_AENV_A, 0); SET(P_AENV_D, 90); SET(P_AENV_S, 105); SET(P_AENV_R, 28);
    fx_ins(p, 4, 25, 0, 13, 100);                            /* a touch of overdrive: can be heard on small speakers */
    SET(P_LEVEL, 63);
    SET(P_INS_LEVEL, R(127)); SET(P_LEVEL, 65);   /* as loud as the rest of its group (measured) */
}
static void pr_bleep(N434Patch *p) {                        /* Sheffield bleep: high sine, short, with echo */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_OCTAVE, 65);
    SET(P_FLT_TYPE, 0);
    SET(P_AENV_A, 0); SET(P_AENV_D, 40); SET(P_AENV_S, 0); SET(P_AENV_R, 30);
    fx_rev(p, 4, 90, 80, 539, 45, 80);                       /* DELAY SYNC 1/8. */
    GAIN6(p); SET(P_LEVEL, 127);
    SET(P_INS_LEVEL, R(2)); SET(P_LEVEL, 127);   /* as loud as the rest of its group (measured) */
}
static void pr_ravepad(N434Patch *p) {                      /* wide stack of saws, slow, a lot of reverb */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 10); SET(OSC2_WAVE, 0); SET(OSC2_SAW, 9); SET(OSC2_COARSE, 64 + 12);   /* (3 + 2 saws: light enough for 8 voices) */
    SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64 - 18);
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 70); SET(P_RESO, 18); SET(P_FENV_DEPTH, 64 + 18); SET(P_FENV_A, 80); SET(P_FENV_D, 100); SET(P_FENV_S, 60);
    SET(P_AENV_A, 75); SET(P_AENV_D, 90); SET(P_AENV_S, 115); SET(P_AENV_R, 85);
    fx_ins(p, 11, 90, 20, 25, 70);                           /* CHORUS 6X */
    fx_rev(p, 2, 80, 80, 120, 0, 85);
    SET(P_LEVEL, 56);
}
static void pr_neuro(N434Patch *p) {                        /* wobble: filter on the tempo, distorted */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 - 12);
    SET(P_OSC_SW, 2); SET(P_OSC_BAL, 64 - 15);
    SET(P_SOLO, 0); SET(P_LEGATO, 1);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 40); SET(P_RESO, 70);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, 1); SET(LFO1_BPMSYNC, 1); SET(LFO1_BEAT, 4); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_FILT, 64 + 45);
    SET(P_AENV_A, 0); SET(P_AENV_S, 120); SET(P_AENV_R, 20);
    fx_ins(p, 5, 60, 2, 15, 45);                             /* DISTORTION 1 */
    SET(P_LEVEL, 62);
    SET(P_INS_LEVEL, R(54));   /* as loud as the rest of its group (measured) */
}
static void pr_siren(N434Patch *p) {                        /* siren: pitch up and down */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 3);
    SET(P_SOLO, 0);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, 0); SET(LFO1_RATE, 58); SET(LFO1_D_OSC1, 64 + 52);
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 95); SET(P_RESO, 10);
    SET(P_AENV_A, 0); SET(P_AENV_S, 127); SET(P_AENV_R, 40);
    fx_rev(p, 7, 60, 75, 300, 50, 90);                       /* PAN DELAY */
    SET(P_LEVEL, 75);   /* as loud as the rest of its group (measured) */
}
static void pr_tpluck(N434Patch *p) {                       /* trance pluck with synced echo */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 10);
    SET(P_FLT_SLOPE, 1); SET(P_CUTOFF, 50); SET(P_RESO, 35);
    SET(P_FENV_DEPTH, 64 + 38); SET(P_FENV_A, 0); SET(P_FENV_D, 46); SET(P_FENV_S, 5); SET(P_FENV_R, 30);
    SET(P_AENV_A, 0); SET(P_AENV_D, 58); SET(P_AENV_S, 10); SET(P_AENV_R, 45); SET(P_CUT_VEL, 64 + 30);
    fx_rev(p, 4, 80, 80, 539, 50, 75);                       /* DELAY SYNC 1/8. */
    GAIN6(p); SET(P_LEVEL, 127);
    SET(P_INS_LEVEL, R(2)); SET(P_LEVEL, 112);   /* as loud as the rest of its group (measured) */
}
static void pr_piano(N434Patch *p) {                        /* house piano kind of chord (as well as a synth can do it) */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 4);                     /* saw with an octave in it: one oscillator, light for 8 voices */
    SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 62); SET(P_RESO, 8); SET(P_CUT_KF, 80);
    SET(P_FENV_DEPTH, 64 + 35); SET(P_FENV_A, 0); SET(P_FENV_D, 60); SET(P_FENV_S, 15); SET(P_FENV_R, 50);
    SET(P_AENV_A, 0); SET(P_AENV_D, 78); SET(P_AENV_S, 0); SET(P_AENV_R, 55); SET(P_AMP_VEL, 64 + 35);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 17);               /* 18 MIN7 */
    GAIN6(p); SET(P_ANALOGFEEL, 40); SET(P_LEVEL, 45);                       /* the beating is from Analog Feel; the effect gives +6 dB */
    fx_rev(p, 0, 55, 75, 70, 0, 100);
}

/* ---- IDM pack: glitch hop, ambient, detuned/lo-fi, drill'n'bass. After public synth tutorials
 * (Reverb Machine, Syntorial, Attack Magazine): approaches of our own, no samples or presets of others. */
#define MONO()  do { SET(P_SOLO, 0); SET(P_LEGATO, 1); } while (0)
#define DUAL(b) do { SET(P_OSC_SW, 2); SET(P_OSC_BAL, b); } while (0)
#define AENV(a, d, s, r) do { SET(P_AENV_A, a); SET(P_AENV_D, d); SET(P_AENV_S, s); SET(P_AENV_R, r); } while (0)
#define FENV(dep, a, d, s, r) do { SET(P_FENV_DEPTH, 64 + (dep)); SET(P_FENV_A, a); SET(P_FENV_D, d); SET(P_FENV_S, s); SET(P_FENV_R, r); } while (0)
#define LPF(sl, c, q) do { SET(P_FLT_TYPE, 1); SET(P_FLT_SLOPE, sl); SET(P_CUTOFF, c); SET(P_RESO, q); } while (0)
#define LFO(n, w, rate) do { SET(n##_SW, 1); SET(n##_WAVE, w); SET(n##_RATE, rate); } while (0)
#define LFOS(n, w, beat) do { SET(n##_SW, 1); SET(n##_WAVE, w); SET(n##_BPMSYNC, 1); SET(n##_BEAT, beat); } while (0)
enum { LT = 0, LSIN, LSAW, LSQR, LTRP, LSH, LRND };                   /* LFO-golven */
enum { RROOM = 0, RSTAGE, RHALL, RDLY, RDLYS, RLDL, RLDLS, RPAN, RMOD, RCHO };
#define SYNC16 154
#define SYNC16D 308
#define SYNC8 385
#define SYNC8D 539
#define SYNC4 616

/* glitch hop: gritty mid basses, zaps, slices and bitcrush (90-110 BPM, halftime) */
static void pr_g_bass(N434Patch *p) {                       /* mid bass: saw + square an octave lower, S&H on the filter */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 - 12); DUAL(64 - 8); MONO();
    LPF(1, 42, 60); FENV(30, 0, 40, 30, 20);
    LFOS(LFO1, LSH, 6); SET(LFO1_D_FILT, 64 + 22);
    AENV(0, 70, 115, 15);
    fx_ins(p, 6, 55, 1, 70, 45);                             /* DISTORTION 2 */
    SET(P_INS_LEVEL, R(34));   /* as loud as the rest of its group (measured) */
}
static void pr_g_growl(N434Patch *p) {                      /* FM-like growl: ring modulation at a fifth, filter on the tempo */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 0); SET(OSC1_COARSE, 64 + 7); SET(OSC2_WAVE, 0); DUAL(64 - 10); MONO();
    LPF(1, 55, 45); LFOS(LFO1, LT, 4); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_FILT, 64 + 30);
    AENV(0, 70, 115, 15);
    fx_ins(p, 4, 60, 1, 14, 85);                             /* OVERDRIVE */
    SET(P_INS_LEVEL, R(64));   /* as loud as the rest of its group (measured) */
}
static void pr_g_zap(N434Patch *p) {                        /* zap: short dive in pitch through a band filter */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 0); SET(P_PENV_A, 0); SET(P_PENV_D, 30); SET(OSC1_PENVDEP, 64 + 22);
    LPF(0, 100, 35);
    AENV(0, 55, 0, 30);
    fx_ins(p, 7, 0, 10, 15, 1);                              /* COMPRESSOR as an amplifier: +6 dB */
    fx_rev(p, RDLYS, 70, 70, SYNC16D, 40, 70);
    SET(P_LEVEL, 127);
    SET(P_INS_LEVEL, R(2)); SET(P_LEVEL, 127);   /* as loud as the rest of its group (measured) */
}
static void pr_g_wob(N434Patch *p) {                        /* triplet wobble: filter at 1/3 bar, firmly distorted */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 - 12); DUAL(64 - 12); MONO();
    LPF(1, 35, 72); LFOS(LFO1, LT, 5); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_FILT, 64 + 40);
    AENV(0, 70, 120, 18);
    fx_ins(p, 5, 55, 2, 15, 50);
}
static void pr_g_slice(N434Patch *p) {                      /* wide stack of saws, chopped into slices by the slicer */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); LPF(0, 88, 15);
    AENV(5, 80, 115, 50);
    fx_ins(p, 21, 31, 11, 40, 20);                           /* SLICER (SYNC) 1/16, patroon 12 */
    fx_rev(p, RHALL, 50, 70, 90, 0, 90);
    SET(P_LEVEL, 80);   /* as loud as the rest of its group (measured) */
}
static void pr_g_lofi(N434Patch *p) {                       /* bitcrush lead with glide */
    SET(OSC1_WAVE, 1); SET(OSC1_SQR, 0); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 28);
    LPF(0, 90, 10); AENV(0, 70, 105, 25);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, LSIN); SET(LFO1_RATE, 72); SET(LFO1_FADE, 70); SET(LFO1_D_OSC1, 64 + 8);
    fx_ins(p, 18, 95, 7, 1, 0);                              /* LO-FI: grof */
    fx_rev(p, RDLYS, 55, 65, SYNC8, 35, 75);
    SET(P_LEVEL, 91);   /* as loud as the rest of its group (measured) */
}
static void pr_g_vox(N434Patch *p) {                        /* talking sound: spectrum wave through an auto-wah */
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 12); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 8); DUAL(64); MONO();
    LPF(0, 80, 20); AENV(0, 70, 110, 20);
    fx_ins(p, 3, 45, 0, 100, 75);                            /* AUTO WAH, laagdoorlaat */
    fx_rev(p, RROOM, 35, 65, 50, 0, 100);
    SET(P_LEVEL, 127);
}

/* ambient: slow, little movement, a lot of space */
static void pr_a_slowpad(N434Patch *p) {                    /* PWM pad that breathes very slowly */
    SET(OSC1_WAVE, 3); SET(OSC1_PWMDEP, 90); SET(OSC2_WAVE, 3); SET(OSC2_PWMDEP, 70); SET(OSC2_FINE, 64 + 9); DUAL(64);
    LPF(0, 62, 15); SET(P_CUT_KF, 70);
    LFO(LFO2, LT, 10); SET(LFO2_D_FILT, 64 + 14);
    AENV(95, 90, 115, 100); SET(P_ANALOGFEEL, 40);
    fx_ins(p, 11, 90, 15, 20, 70);                           /* CHORUS 6X */
    fx_rev(p, RHALL, 80, 80, 120, 0, 80);
    SET(P_LEVEL, 71);
}
static void pr_a_shimmer(N434Patch *p) {                    /* shimmer: an octave above that feeds back */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 0); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 14);
    LPF(0, 84, 0); AENV(60, 90, 110, 105);
    fx_ins(p, 27, 127, 1, 60, 128);                          /* FBK PITCH SHIFTER +12, terugkoppeling ±50% */
    fx_rev(p, RHALL, 80, 80, 120, 0, 85);
    SET(P_LEVEL, 42);
}
static void pr_a_glass(N434Patch *p) {                      /* glass keys: sine, slightly detuned, long decay */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_FINE, 64 + 3); DUAL(64);
    SET(P_FLT_TYPE, 0); AENV(0, 112, 0, 108); SET(P_AMP_VEL, 64 + 50);
    fx_rev(p, RHALL, 60, 80, 120, 0, 90);
    SET(P_LEVEL, 63);
}
static void pr_a_cliff(N434Patch *p) {                      /* drone: one saw, filter closed, swells up and down */
    SET(OSC1_WAVE, 0); LPF(0, 40, 40); FENV(30, 85, 90, 127, 110);
    AENV(85, 90, 127, 120);
    fx_ins(p, 28, 106, 10, 98, 45);                          /* DELAY: one echo at 200 ms */
    fx_rev(p, RHALL, 80, 80, 120, 0, 70);
    SET(P_LEVEL, 70);
}
static void pr_a_flute(N434Patch *p) {                      /* breathing flute: square + triangle, the filter opens slowly */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 3); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); DUAL(64);
    LPF(0, 64, 10); SET(P_CUT_KF, 74); FENV(22, 45, 80, 80, 80);
    AENV(25, 90, 110, 100);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, LSIN); SET(LFO1_RATE, 68); SET(LFO1_FADE, 80); SET(LFO1_D_OSC1, 64 + 4); SET(LFO1_D_OSC2, 64 + 4);
    fx_ins(p, 27, 127, 1, 40, 120);                          /* a hint of shimmer */
    fx_rev(p, RLDLS, 70, 70, SYNC4, 55, 60);
    SET(P_LEVEL, 123);
}
static void pr_a_brass(N434Patch *p) {                      /* soft brass swell */
    SET(OSC1_WAVE, 0); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); DUAL(64 + 10);
    LPF(0, 56, 30); SET(P_CUT_KF, 70); AENV(90, 90, 120, 105);
    fx_rev(p, RHALL, 80, 80, 115, 0, 80);
    SET(P_LEVEL, 80);
}
static void pr_a_spect(N434Patch *p) {                      /* deep swell with slow filter movement */
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 3); SET(OSC2_WAVE, 5); SET(OSC2_SPECT, 9); SET(OSC2_FINE, 64 + 5); DUAL(64);
    LPF(0, 55, 25); LFO(LFO1, LT, 6); SET(LFO1_D_FILT, 64 + 18);
    AENV(100, 90, 120, 110); SET(P_ANALOGFEEL, 50);
    fx_rev(p, RHALL, 80, 80, 120, 0, 75);
    SET(P_LEVEL, 95);
}
static void pr_a_arp(N434Patch *p) {                        /* glittering arpeggio with echo */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 0); SET(OSC2_WAVE, 4); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 20);
    SET(P_FLT_TYPE, 0); AENV(0, 70, 20, 60);
    SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 0); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 6); SET(P_ARP_DUR, 3); SET(P_ARP_OCT, 65);
    fx_rev(p, RDLYS, 80, 80, SYNC8D, 60, 65);
    SET(P_LEVEL, 127);
}
static void pr_a_rain(N434Patch *p) {                       /* soft ring bell, drops left and right */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 24); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); DUAL(64 - 30);
    SET(P_FLT_TYPE, 0); AENV(0, 105, 0, 100);
    fx_rev(p, RPAN, 90, 80, 420, 60, 60);
    SET(P_LEVEL, 72);
}
static void pr_a_wind(N434Patch *p) {                       /* wind: noise through a resonant band filter */
    SET(OSC1_WAVE, 6); SET(OSC1_NOISE, 0);
    LPF(0, 64, 62); SET(P_CUT_KF, 68);
    LFO(LFO1, LT, 8); SET(LFO1_D_FILT, 64 + 25);
    AENV(100, 90, 120, 110);
    fx_rev(p, RHALL, 80, 80, 120, 0, 80);
    SET(P_LEVEL, 122);
}

/* detuned / lo-fi: drifting tuning, tape wow, dark filters */
static void pr_d_balloon(N434Patch *p) {                    /* square + saw (6 dB softer), +12 cents, low filter */
    SET(OSC1_WAVE, 1); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 12); DUAL(64 - 22);
    LPF(0, 52, 15); AENV(35, 90, 115, 85); SET(P_ANALOGFEEL, 60);
    fx_ins(p, 12, 30, 45, 25, 90);                           /* TREMOLO CHORUS */
    fx_rev(p, RHALL, 80, 80, 110, 0, 75);
    SET(P_LEVEL, 127);
}
static void pr_d_roygbiv(N434Patch *p) {                    /* dusty bass: saw + sub, glides, the pitch wobbles */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(OSC1_SUB, 1); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 22);
    LPF(1, 76, 30); SET(P_CUT_KF, 70); FENV(10, 0, 90, 100, 90);
    LFO(LFO1, LSIN, 30); SET(LFO1_D_OSC1, 64 + 3);
    AENV(0, 120, 100, 95); SET(P_ANALOGFEEL, 70);
    fx_ins(p, 11, 70, 10, 25, 60);
    fx_rev(p, RROOM, 45, 70, 60, 0, 70);
    SET(P_LEVEL, 88);   /* as loud as the rest of its group (measured) */
}
static void pr_d_sundown(N434Patch *p) {                    /* pad that comes in slowly: detuned saw + noise, the pitch waves */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(OSC2_WAVE, 6); DUAL(64 - 30);
    LPF(0, 76, 38); SET(P_CUT_KF, 72);
    LFOS(LFO1, LT, 3); SET(LFO1_D_OSC1, 64 + 6);
    AENV(98, 90, 120, 92); SET(P_ANALOGFEEL, 50);
    fx_rev(p, RHALL, 80, 80, 120, 0, 75);
    SET(P_LEVEL, 47);
}
static void pr_d_tape(N434Patch *p) {                       /* strings from an old tape: narrow pulses, wow */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 6); SET(OSC2_WAVE, 2); SET(OSC2_PLS, 7); SET(OSC2_FINE, 64 + 7); DUAL(64);
    LPF(0, 64, 10); AENV(80, 90, 115, 90);
    LFO(LFO2, LRND, 18); SET(LFO2_D_OSC1, 64 + 3); SET(LFO2_D_OSC2, 64 + 3);
    SET(P_ANALOGFEEL, 90);
    fx_ins(p, 11, 90, 20, 18, 70);
    fx_rev(p, RHALL, 80, 80, 110, 0, 70);
    SET(P_LEVEL, 62);
}
static void pr_d_warmstr(N434Patch *p) {                    /* warm string machine: pulses with an octave above */
    SET(OSC1_WAVE, 3); SET(OSC1_PWMDEP, 60); SET(OSC2_WAVE, 3); SET(OSC2_PWMDEP, 75); SET(OSC2_COARSE, 64 + 12); SET(OSC2_FINE, 64 + 5); DUAL(64 - 12);
    LPF(0, 60, 8); SET(P_CUT_KF, 70); FENV(8, 80, 90, 110, 90);
    LFO(LFO2, LT, 35);
    AENV(85, 90, 120, 88); SET(P_ANALOGFEEL, 55);
    fx_ins(p, 12, 40, 50, 30, 95);                           /* TREMOLO CHORUS: the ensemble feel */
    fx_rev(p, RHALL, 80, 80, 110, 0, 75);
    SET(P_LEVEL, 92);
}
static void pr_d_grass(N434Patch *p) {                      /* two square waves, B a bit higher, slow vibrato */
    SET(OSC1_WAVE, 3); SET(OSC1_PWMDEP, 20); SET(OSC2_WAVE, 3); SET(OSC2_PWMDEP, 100); SET(OSC2_FINE, 64 + 22); DUAL(64);
    LPF(0, 66, 10); AENV(60, 90, 115, 90);
    LFO(LFO1, LT, 8); SET(LFO1_D_OSC1, 64 + 3); SET(LFO1_D_OSC2, 64 + 3);
    fx_ins(p, 11, 80, 20, 22, 70);
    fx_rev(p, RHALL, 80, 80, 115, 0, 75);
    SET(P_LEVEL, 67);
}
static void pr_d_dusty(N434Patch *p) {                      /* lead with a wah on every note: the filter opens in ~150 ms */
    SET(OSC1_WAVE, 0); MONO();
    LPF(1, 46, 60); FENV(34, 48, 80, 60, 60);
    AENV(0, 80, 110, 55); SET(P_ANALOGFEEL, 60);
    fx_ins(p, 7, 0, 10, 15, 1);                              /* +6 dB */
    fx_rev(p, RDLYS, 60, 70, SYNC8D, 45, 60);
    SET(P_LEVEL, 74);
}
static void pr_d_haze(N434Patch *p) {                       /* haze lead: pulse + saw +13 cents, dark */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 2); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 13); DUAL(64); MONO();
    SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 20);
    LPF(1, 54, 45); SET(P_CUT_KF, 70); AENV(5, 80, 115, 60); SET(P_ANALOGFEEL, 60); SET(P_LEVEL, 99);
    fx_ins(p, 7, 0, 10, 15, 1);
    fx_rev(p, RHALL, 70, 80, 110, 0, 70);
}
static void pr_d_vhs(N434Patch *p) {                        /* VHS choir: spectrum wave, tape wow, crushed */
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 15); SET(OSC2_WAVE, 5); SET(OSC2_SPECT, 16); SET(OSC2_FINE, 64 + 8); DUAL(64);
    LPF(0, 60, 15); AENV(70, 90, 115, 90);
    LFO(LFO2, LRND, 15); SET(LFO2_D_OSC1, 64 + 3); SET(LFO2_D_OSC2, 64 + 3);
    fx_ins(p, 18, 75, 3, 1, 1);
    fx_rev(p, RHALL, 80, 80, 115, 0, 70);
    SET(P_LEVEL, 69);
}

/* drill'n'bass: fast (160-180 BPM), monophonic melodies up high, rubber basses, rolls */
static void pr_n_rubber(N434Patch *p) {                     /* rubber bass: a square that springs up for a moment */
    SET(OSC1_WAVE, 1); MONO();
    SET(P_PENV_A, 0); SET(P_PENV_D, 22); SET(OSC1_PENVDEP, 64 + 14);
    LPF(1, 38, 72); FENV(40, 0, 36, 15, 20);
    AENV(0, 60, 90, 12);
    SET(P_LEVEL, 106);   /* as loud as the rest of its group (measured) */
}
static void pr_n_tracker(N434Patch *p) {                    /* tracker lead: high, monophonic, hard start */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 2); MONO(); SET(P_LEGATO, 0);
    LPF(0, 85, 25); FENV(20, 0, 40, 60, 20);
    AENV(0, 55, 60, 18);
    fx_rev(p, RDLYS, 55, 65, SYNC16D, 30, 70);
    fx_ins(p, 7, 0, 10, 15, 1);                              /* +6 dB */
    SET(P_LEVEL, 115);
    SET(P_INS_LEVEL, R(2)); SET(P_LEVEL, 102);   /* as loud as the rest of its group (measured) */
}
static void pr_n_rush(N434Patch *p) {                       /* raging arpeggio in triplets, random over two octaves */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); LPF(1, 60, 35); FENV(30, 0, 35, 10, 20);
    AENV(0, 40, 0, 15); SET(P_CUT_VEL, 64 + 20);
    SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 0); SET(P_ARP_GRID, 8); SET(P_ARP_MOTIF, 9); SET(P_ARP_DUR, 2); SET(P_ARP_OCT, 66);
    fx_rev(p, RROOM, 40, 65, 50, 0, 100);
    fx_ins(p, 7, 0, 10, 15, 2);                              /* +12 dB */
    SET(P_LEVEL, 79);   /* as loud as the rest of its group (measured) */
}
static void pr_n_chord(N434Patch *p) {                      /* square wave pad under the chaos, with chorus */
    SET(OSC1_WAVE, 1); SET(OSC2_WAVE, 1); SET(OSC2_FINE, 64 + 18); DUAL(64);
    LPF(0, 58, 12); AENV(50, 90, 115, 90);
    fx_ins(p, 13, 20, 90, 100, 50);                          /* WIDE CHORUS */
    fx_rev(p, RHALL, 80, 80, 115, 0, 75);
    SET(P_LEVEL, 67);
}
static void pr_n_acid(N434Patch *p) {                       /* acid with a filter that jumps at random */
    pr_acid(p); SET(P_RESO, 110);
    LFOS(LFO1, LSH, 6); SET(LFO1_D_FILT, 64 + 20);
    fx_ins(p, 4, 45, 1, 14, 45);
    SET(P_INS_LEVEL, R(52));   /* as loud as the rest of its group (measured) */
}
static void pr_n_snare(N434Patch *p) {                      /* noise snare to play rolls with */
    SET(OSC1_WAVE, 6); SET(OSC1_NOISE, 0); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_COARSE, 64 - 12); DUAL(64 - 15);
    SET(P_PENV_A, 0); SET(P_PENV_D, 20); SET(OSC2_PENVDEP, 64 + 20);
    SET(P_FLT_TYPE, 3); SET(P_CUTOFF, 70); SET(P_RESO, 10);
    AENV(0, 42, 0, 30); SET(P_AMP_VEL, 64 + 50);
    fx_rev(p, RROOM, 40, 65, 40, 0, 100);
    fx_ins(p, 7, 0, 10, 15, 1);                              /* +6 dB */
    SET(P_LEVEL, 127);
    SET(P_INS_LEVEL, R(2)); SET(P_LEVEL, 127);   /* as loud as the rest of its group (measured) */
}
static void pr_n_dxstr(N434Patch *p) {                      /* DX-like strings with a lot of reverb and echo */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 5); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 16);
    LPF(0, 58, 10); AENV(50, 90, 115, 95);
    fx_ins(p, 30, 60, 12, 98 + 45, 40);                      /* LONG DELAY */
    fx_rev(p, RHALL, 80, 80, 120, 0, 75);
    SET(P_LEVEL, 69);
}
static void pr_n_crush(N434Patch *p) {                      /* short crushed FM bell */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 14); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); DUAL(64 - 15);
    SET(P_FLT_TYPE, 0); AENV(0, 50, 0, 25);
    fx_ins(p, 18, 85, 5, 1, 1);
    fx_rev(p, RDLYS, 45, 60, SYNC16, 30, 70);
    SET(P_LEVEL, 127);
}
static void pr_n_squelch(N434Patch *p) {                    /* sync lead that squeaks and jumps */
    SET(P_OSC_MODE, 2); DUAL(64 - 30); SET(OSC1_WAVE, 0); SET(OSC1_COARSE, 64 + 12); SET(OSC1_PENVDEP, 64 + 30); SET(OSC2_WAVE, 0);
    SET(P_PENV_A, 0); SET(P_PENV_D, 40); MONO();
    LPF(0, 75, 40); LFOS(LFO1, LSH, 6); SET(LFO1_D_OSC1, 64 + 15);
    AENV(0, 60, 100, 18); SET(P_LEVEL, 75);
    fx_rev(p, RDLYS, 45, 60, SYNC16D, 30, 70);
}

/* ---- rave, dub, dubstep, melodic and gabber pack: approaches of our own after public tutorials */
/* rave and big beat (130-140 BPM) */
static void pr_r_acid(N434Patch *p) {                       /* screaming acid lead: saw, resonant, distorted */
    SET(OSC1_WAVE, 0); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 22);
    LPF(1, 36, 100); FENV(42, 0, 42, 25, 25); SET(P_CUT_VEL, 64 + 30);
    AENV(0, 70, 110, 20);
    fx_ins(p, 5, 70, 1, 16, 45);
    fx_rev(p, RDLYS, 45, 60, SYNC16D, 35, 70);
    SET(P_INS_LEVEL, R(54));   /* as loud as the rest of its group (measured) */
}
static void pr_r_stab(N434Patch *p) {                       /* big beat stab: wide stack of saws, minor on one key */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); LPF(1, 62, 30); FENV(34, 0, 50, 10, 35);
    AENV(0, 62, 0, 40);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 1);                /* 02 MINOR */
    fx_ins(p, 4, 45, 1, 14, 95);
    fx_rev(p, RROOM, 50, 70, 70, 0, 90);
    SET(P_INS_LEVEL, R(127)); SET(P_LEVEL, 102);   /* as loud as the rest of its group (measured) */
}
static void pr_r_dreese(N434Patch *p) {                     /* dirty reese: detuned saws through distortion */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); SET(OSC1_SUB, 1); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 14); DUAL(64); MONO();
    LFO(LFO2, LSIN, 18); SET(LFO2_D_OSC2, 64 + 5);
    LPF(1, 56, 30); AENV(0, 70, 120, 22);
    fx_ins(p, 6, 60, 1, 80, 40);
    SET(P_INS_LEVEL, R(30));   /* as loud as the rest of its group (measured) */
}
static void pr_r_alarm(N434Patch *p) {                      /* alarm: a square wave that jumps back and forth */
    SET(OSC1_WAVE, 1); SET(OSC2_WAVE, 0); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 20); MONO();
    LFO(LFO1, LSQR, 82); SET(LFO1_D_OSC1, 64 + 9); SET(LFO1_D_OSC2, 64 + 9);
    LPF(0, 92, 20); AENV(0, 70, 115, 20);
    fx_ins(p, 4, 40, 1, 14, 80);
    fx_rev(p, RPAN, 45, 65, 300, 40, 80);
    SET(P_LEVEL, 54);
}
static void pr_r_hollow(N434Patch *p) {                     /* hollow rave bass: pulse through a resonant filter */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 4); SET(OSC1_SUB, 1); MONO();
    LPF(1, 40, 62); FENV(30, 0, 38, 15, 20);
    AENV(0, 60, 100, 15);
    SET(P_LEVEL, 108);   /* as loud as the rest of its group (measured) */
}
static void pr_r_dub(N434Patch *p) {                        /* dubby progressive bass: a sine with an edge of saw, echo */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC2_WAVE, 0); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 22); MONO();
    LPF(1, 46, 35); FENV(18, 0, 60, 30, 30);
    AENV(0, 80, 110, 25);
    fx_rev(p, RDLYS, 35, 55, SYNC8D, 40, 50);
    SET(P_LEVEL, 115);
}
static void pr_r_space(N434Patch *p) {                      /* rave strings: pulses, chorus, reverb */
    SET(OSC1_WAVE, 3); SET(OSC1_PWMDEP, 80); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 8); DUAL(64 - 10);
    LFO(LFO2, LT, 40);
    LPF(0, 78, 10); AENV(35, 90, 115, 70);
    fx_ins(p, 11, 85, 20, 25, 70);
    fx_rev(p, RHALL, 70, 80, 110, 0, 80);
    SET(P_LEVEL, 72);
}
static void pr_r_sweep(N434Patch *p) {                      /* rising FX: noise + saw, the filter climbs, flanger */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(OSC2_WAVE, 6); DUAL(64);
    LPF(1, 20, 95); FENV(56, 110, 110, 127, 80);
    AENV(40, 90, 127, 80);
    fx_ins(p, 14, 30, 60, 100, 160);                         /* FLANGER */
    fx_rev(p, RHALL, 60, 70, 110, 0, 80);
    SET(P_LEVEL, 127);
}
/* ambient house and dub (100-115 BPM) */
static void pr_h_clouds(N434Patch *p) {                     /* cloud pad: two detuned saws, slow, chorus */
    SET(OSC1_WAVE, 0); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 10); DUAL(64);
    LPF(0, 66, 15); SET(P_CUT_KF, 70); LFO(LFO1, LT, 9); SET(LFO1_D_FILT, 64 + 12);
    AENV(90, 90, 120, 95); SET(P_ANALOGFEEL, 40);
    fx_ins(p, 12, 30, 45, 25, 85);
    fx_rev(p, RHALL, 80, 80, 120, 0, 80);
    SET(P_LEVEL, 127);
}
static void pr_h_chime(N434Patch *p) {                      /* chime bass: FM-like spectrum wave an octave lower, two voices */
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 4); SET(OSC1_OCTAVE, 63); SET(OSC2_WAVE, 5); SET(OSC2_SPECT, 4); SET(OSC2_OCTAVE, 63); SET(OSC2_FINE, 64 + 10); DUAL(64);
    LPF(1, 66, 25); FENV(22, 0, 50, 40, 30);
    AENV(0, 70, 90, 25);
    fx_ins(p, 4, 22, 0, 13, 127);                            /* a bit of saturation */
    SET(P_LEVEL, 127);
    SET(P_INS_LEVEL, R(95));   /* as loud as the rest of its group (measured) */
}
static void pr_h_organ(N434Patch *p) {                      /* organ with drawbars 16', 8', 5 1/3' and a bit of 2 2/3', valves and a rotary speaker */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 4); SET(OSC1_SUB, 2); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_COARSE, 64 + 7); DUAL(64 - 12);
    LPF(0, 82, 0); SET(P_CUT_KF, 70); FENV(16, 0, 32, 0, 20); AENV(3, 60, 122, 68); SET(P_ANALOGFEEL, 20);
    LFO(LFO1, LSIN, 88); SET(LFO1_D_OSC1, 64 + 3); SET(LFO1_D_OSC2, 64 + 3); SET(LFO1_D_AMP, 64 + 10); SET(LFO1_D_PAN, 64 + 22);   /* rotary speaker */
    fx_ins(p, 4, 20, 2, 12, 64);                             /* OVERDRIVE: a hint of valves */
    fx_rev(p, RROOM, 40, 60, 70, 0, 60);
    SET(P_LEVEL, 74);
    SET(P_INS_LEVEL, R(74));   /* as loud as the rest of its group (measured) */
}
static void pr_h_arp(N434Patch *p) {                        /* melancholic arpeggio with dotted echo */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(OSC2_WAVE, 4); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 10);
    LPF(1, 55, 30); FENV(30, 0, 45, 10, 35); AENV(0, 60, 10, 40);
    SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 0); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 6); SET(P_ARP_DUR, 3); SET(P_ARP_OCT, 65);
    fx_ins(p, 7, 0, 10, 15, 2);                              /* +12 dB */
    fx_rev(p, RDLYS, 70, 70, SYNC8D, 50, 60);
    SET(P_LEVEL, 85);
}
static void pr_h_dubsub(N434Patch *p) {                     /* filtered square bass with long echoes */
    SET(OSC1_WAVE, 1); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 18);
    LPF(1, 42, 45); FENV(24, 0, 55, 20, 30);
    AENV(0, 70, 100, 25);
    fx_rev(p, RLDLS, 45, 60, SYNC4, 55, 50);
}
static void pr_h_glimmer(N434Patch *p) {                    /* glittering bells with shimmer */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 19); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); DUAL(64 - 30);
    LPF(0, 88, 0); AENV(0, 100, 0, 95);
    fx_ins(p, 27, 127, 1, 40, 118);
    fx_rev(p, RHALL, 70, 80, 120, 0, 85);
    SET(P_LEVEL, 71);
}
/* dubstep, early and deep (140 BPM halftime) */
static void pr_d_swob(N434Patch *p) {                       /* sine sub that wobbles: filter on the eighth, again with every note */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_OCTAVE, 63); SET(OSC2_WAVE, 1); SET(OSC2_OCTAVE, 63); DUAL(64 - 26); MONO();
    LPF(1, 40, 40); LFOS(LFO1, LSIN, 4); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_FILT, 64 + 32);
    AENV(0, 80, 120, 20);
    fx_ins(p, 4, 35, 0, 13, 90);
    SET(P_LEVEL, 41);
    SET(P_INS_LEVEL, R(120));   /* as loud as the rest of its group (measured) */
}
static void pr_d_sqlead(N434Patch *p) {                     /* square wave lead that glides */
    SET(OSC1_WAVE, 1); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 32);
    LPF(0, 78, 15); AENV(0, 70, 110, 30);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, LSIN); SET(LFO1_RATE, 70); SET(LFO1_FADE, 80); SET(LFO1_D_OSC1, 64 + 6);
    fx_rev(p, RDLYS, 50, 60, SYNC8D, 40, 60);
    SET(P_LEVEL, 88);
}
static void pr_d_growl(N434Patch *p) {                      /* mid growl: saw + square, filter at 1/4 beat */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 - 12); DUAL(64 - 10); MONO();
    LPF(1, 38, 75); LFOS(LFO1, LT, 6); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_FILT, 64 + 36);
    AENV(0, 70, 120, 18);
    fx_ins(p, 5, 55, 2, 15, 45);
}
static void pr_d_dubstab(N434Patch *p) {                    /* dub stab: min7, short, long echo */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); LPF(1, 52, 45); FENV(26, 0, 45, 5, 30);
    AENV(0, 55, 0, 40);
    GAIN6(p);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 17);               /* 18 MIN7 */
    fx_rev(p, RLDLS, 55, 70, SYNC4, 65, 45);
    SET(P_LEVEL, 113);
}
static void pr_d_dark(N434Patch *p) {                       /* deep dark pad */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 - 12); DUAL(64 - 15);
    LPF(1, 56, 25); LFO(LFO1, LT, 5); SET(LFO1_D_FILT, 64 + 16);
    AENV(95, 90, 120, 100); SET(P_ANALOGFEEL, 50);
    fx_rev(p, RHALL, 75, 80, 120, 0, 60);
    SET(P_LEVEL, 76);
}
static void pr_d_bplk(N434Patch *p) {                       /* broken pluck: short dive, band-pass, small room */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 0); SET(P_PENV_A, 0); SET(P_PENV_D, 25); SET(OSC1_PENVDEP, 64 + 12);
    LPF(0, 90, 30); SET(P_CUT_KF, 80);
    AENV(0, 60, 0, 30); SET(P_AMP_VEL, 64 + 40);
    fx_ins(p, 7, 0, 10, 15, 2);                              /* +12 dB */
    fx_rev(p, RROOM, 45, 65, 60, 0, 90);
    SET(P_INS_LEVEL, R(3)); SET(P_LEVEL, 91);   /* as loud as the rest of its group (measured) */
}
/* Melodic and acid */
static void pr_w_fmplk(N434Patch *p) {                      /* FM-like pluck: ring modulation at a twelfth */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 19); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); DUAL(64 - 10);
    LPF(0, 85, 10); FENV(20, 0, 40, 30, 30);
    AENV(0, 58, 0, 45);
    fx_ins(p, 7, 0, 10, 15, 2);                              /* +12 dB */
    fx_rev(p, RDLYS, 50, 60, SYNC16D, 40, 60);
    SET(P_INS_LEVEL, R(3)); SET(P_LEVEL, 98);   /* as loud as the rest of its group (measured) */
}
static void pr_w_mbox(N434Patch *p) {                       /* music box: high triangle, short, an edge of ring */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_OCTAVE, 65); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_COARSE, 64 + 12); SET(OSC2_OCTAVE, 65); DUAL(64 - 30);
    SET(P_FLT_TYPE, 0); AENV(0, 70, 0, 60); SET(P_AMP_VEL, 64 + 30);
    GAIN6(p);
    fx_rev(p, RROOM, 55, 70, 80, 0, 80);
    SET(P_LEVEL, 115);   /* as loud as the rest of its group (measured) */
}
static void pr_w_soft(N434Patch *p) {                       /* soft analog keys (folktronica) */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 5); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); SET(OSC2_FINE, 64 + 5); DUAL(64);
    LPF(1, 50, 15); SET(P_CUT_KF, 74); FENV(22, 0, 70, 30, 50);
    AENV(0, 85, 40, 60); SET(P_ANALOGFEEL, 60);
    fx_ins(p, 7, 0, 10, 15, 2);                              /* +12 dB (the beating is from Analog Feel) */
    fx_rev(p, RHALL, 50, 70, 100, 0, 70);
    SET(P_LEVEL, 39);
}
static void pr_w_squelch(N434Patch *p) {                    /* squelchy acid bass: square, high resonance, glide */
    SET(OSC1_WAVE, 1); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 26);
    LPF(1, 28, 112); FENV(50, 0, 40, 0, 20); SET(P_CUT_VEL, 64 + 40);
    AENV(0, 70, 100, 12);
    fx_ins(p, 4, 30, 1, 14, 70);
    SET(P_LEVEL, 43);
    SET(P_INS_LEVEL, R(93));   /* as loud as the rest of its group (measured) */
}
static void pr_w_ep(N434Patch *p) {                         /* jazzy electric piano: sine with a soft bell, tremolo */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 12); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); DUAL(64 + 25);
    SET(P_FLT_TYPE, 0); AENV(0, 95, 20, 60); SET(P_AMP_VEL, 64 + 40);
    fx_ins(p, 22, 50, 1, 30, 15);                            /* TREMOLO */
    fx_rev(p, RROOM, 45, 70, 70, 0, 90);
    SET(P_LEVEL, 127);
}
static void pr_w_quirk(N434Patch *p) {                      /* headstrong little lead: sync with a dive in pitch */
    SET(P_OSC_MODE, 2); DUAL(64 - 20); SET(OSC1_WAVE, 0); SET(OSC1_COARSE, 64 + 7); SET(OSC1_PENVDEP, 64 + 20); SET(OSC2_WAVE, 1);
    SET(P_PENV_A, 0); SET(P_PENV_D, 50); MONO(); SET(P_LEGATO, 0);
    LPF(0, 90, 20); AENV(0, 60, 80, 20);
    GAIN6(p);
    fx_rev(p, RDLYS, 40, 60, SYNC16D, 30, 70);
    SET(P_LEVEL, 73);
}
static void pr_w_crunch(N434Patch *p) {                     /* gritty drill bass: saw + sub, short filter, overdrive */
    SET(OSC1_WAVE, 0); SET(OSC1_SUB, 1); MONO();
    LPF(1, 48, 45); FENV(42, 0, 30, 10, 15);
    AENV(0, 50, 80, 12);
    fx_ins(p, 5, 105, 3, 18, 50);                            /* DISTORTION: grit without a whistle */
    SET(P_LEVEL, 77);
    SET(P_INS_LEVEL, R(37));   /* as loud as the rest of its group (measured) */
}
/* gabber and happy hardcore (170-190 BPM) */
static void pr_g_kick(N434Patch *p) {                       /* gabber kick as a bass you can play: deep dive, hard distortion */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_OCTAVE, 63); MONO(); SET(P_LEGATO, 0);
    SET(P_PENV_A, 0); SET(P_PENV_D, 22); SET(OSC1_PENVDEP, 64 + 46);
    SET(P_FLT_TYPE, 0); AENV(0, 66, 0, 30);
    fx_ins(p, 6, 110, 1, 60, 52);                            /* DISTORTION 2, flink */
    SET(P_INS_LEVEL, R(66));   /* as loud as the rest of its group (measured) */
}
static void pr_g_hsaw(N434Patch *p) {                       /* hardcore supersaw stab */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 11); LPF(0, 90, 10);
    AENV(0, 62, 30, 35);
    fx_ins(p, 4, 30, 1, 14, 127);
    fx_rev(p, RROOM, 45, 65, 70, 0, 90);
    SET(P_LEVEL, 127);
    SET(P_INS_LEVEL, R(89));   /* as loud as the rest of its group (measured) */
}
static void pr_g_piano(N434Patch *p) {                      /* rave piano: hard, bright attack and a big major chord under one key at once */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 4); SET(OSC2_WAVE, 2); SET(OSC2_PLS, 2); SET(OSC2_COARSE, 64 + 12); SET(OSC2_FINE, 64 + 4); DUAL(64 - 18);
    LPF(0, 80, 6); SET(P_CUT_KF, 78); FENV(46, 0, 58, 10, 40); SET(P_CUT_VEL, 64 + 20);
    AENV(0, 86, 0, 48); SET(P_AMP_VEL, 64 + 30);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 61);               /* 62 MAJ RAVE */
    GAIN6(p);
    fx_rev(p, RROOM, 55, 70, 80, 0, 110);
    SET(P_LEVEL, 34);
}
static void pr_g_hoot(N434Patch *p) {                       /* hoover hoot: high, glides in 0.1 s, chorus */
    SET(OSC1_WAVE, 3); SET(OSC1_PWMDEP, 90); SET(OSC2_WAVE, 0); SET(OSC2_SAW, 9); SET(OSC2_FINE, 64 + 7); DUAL(64);
    SET(P_PENV_A, 0); SET(P_PENV_D, 70); SET(OSC1_PENVDEP, 64 + 14); SET(OSC2_PENVDEP, 64 + 14);
    MONO(); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 40);
    LPF(0, 100, 15); AENV(0, 80, 115, 40);
    fx_ins(p, 13, 20, 90, 110, 50);                          /* WIDE CHORUS */
    fx_rev(p, RHALL, 45, 65, 100, 0, 90);
    SET(P_LEVEL, 96);
}
static void pr_g_harp(N434Patch *p) {                       /* happy hardcore arpeggio */
    SET(OSC1_WAVE, 1); SET(OSC2_WAVE, 0); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 15);
    LPF(0, 82, 20); FENV(20, 0, 40, 30, 30); AENV(0, 50, 20, 25);
    SET(P_ARP_SW, 1); SET(P_ARP_STYLE, 0); SET(P_ARP_GRID, 5); SET(P_ARP_MOTIF, 1); SET(P_ARP_DUR, 3); SET(P_ARP_OCT, 65);
    GAIN6(p);
    fx_rev(p, RDLYS, 45, 60, SYNC8D, 35, 70);
    SET(P_LEVEL, 75);   /* as loud as the rest of its group (measured) */
}

/* ---- added when the sounds were put in a new order: a lead, five stabs, three effects */
static void pr_x_monold(N434Patch *p) {                     /* fat mono lead: two saws, glide, 24 dB filter */
    SET(OSC1_WAVE, 0); SET(OSC1_SUB, 1); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 8); DUAL(64); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 30);
    LPF(1, 62, 35); FENV(28, 0, 55, 50, 30);
    SET(LFO1_SW, 1); SET(LFO1_WAVE, LSIN); SET(LFO1_RATE, 72); SET(LFO1_FADE, 85); SET(LFO1_D_OSC1, 64 + 5); SET(LFO1_D_OSC2, 64 + 5);
    AENV(0, 80, 115, 30);
    fx_rev(p, RDLYS, 40, 60, SYNC8D, 35, 70);
    SET(P_LEVEL, 127);
}
static void pr_x_detroit(N434Patch *p) {                    /* detroit chord: min9 on one key, a filter that opens for a moment */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); LPF(1, 50, 40); FENV(30, 0, 55, 10, 40);
    AENV(0, 65, 20, 45);
    fx_ins(p, 7, 0, 10, 15, 2);                              /* +12 dB */
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 25);               /* 26 MIN9 */
    fx_rev(p, RDLYS, 45, 60, SYNC8D, 40, 60);
    SET(P_LEVEL, 82);
}
static void pr_x_hstab(N434Patch *p) {                      /* hoover stab: exactly the hoover (HOOVER), but as a short hit */
    pr_hoover(p);
    SET(P_AENV_D, 84); SET(P_AENV_S, 0); SET(P_AENV_R, 45);  /* short: a hit, not a long note */
    SET(LFO1_SW, 0);                                         /* (no vibrato: the note is gone before it would come) */
    SET(P_LEVEL, 127);   /* as loud as the rest of its group (measured) */
}
static void pr_x_brass(N434Patch *p) {                      /* synth brass stab: saw, a filter that opens fast and sinks */
    SET(OSC1_WAVE, 0); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 6); DUAL(64);
    LPF(1, 44, 20); FENV(40, 18, 60, 40, 40);
    AENV(4, 70, 80, 35);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 56);                /* 57 MAJ7 LOW */
    fx_rev(p, RROOM, 45, 70, 70, 0, 90);
    SET(P_LEVEL, 60);
}
static void pr_x_garage(N434Patch *p) {                     /* 2-step organ chord: round sine + square, open min9, rings on for a moment */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC2_WAVE, 1); SET(OSC2_SQR, 2); SET(OSC2_FINE, 64 + 5); DUAL(64 - 12); SET(P_ANALOGFEEL, 30);
    LPF(0, 74, 10); FENV(30, 0, 56, 15, 40); AENV(0, 78, 18, 50);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 25);               /* 26 MIN9 */
    GAIN6(p);
    fx_rev(p, RSTAGE, 60, 75, 85, 0, 95);
    SET(P_LEVEL, 43);
}
static void pr_x_minhit(N434Patch *p) {                     /* minor hit: saw + square, very short, reverb */
    SET(OSC1_WAVE, 0); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 + 12); DUAL(64);
    LPF(0, 78, 5); AENV(4, 48, 0, 36);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 12);               /* 13 MIN WIDE */
    fx_ins(p, 7, 0, 10, 15, 2);                              /* +12 dB */
    fx_rev(p, RROOM, 32, 60, 60, 0, 60);
    SET(P_LEVEL, 105);
    SET(P_INS_LEVEL, R(3)); SET(P_LEVEL, 105);   /* as loud as the rest of its group (measured) */
}
static void pr_x_tom(N434Patch *p) {                        /* synth tom: a sine that sinks, playable over the keyboard */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(P_PENV_A, 0); SET(P_PENV_D, 40); SET(OSC1_PENVDEP, 64 + 20);
    SET(P_FLT_TYPE, 0); AENV(0, 60, 0, 40); SET(P_AMP_VEL, 64 + 40);
    fx_ins(p, 7, 0, 10, 15, 1);
    fx_rev(p, RROOM, 40, 65, 60, 0, 90);
    SET(P_INS_LEVEL, R(2)); SET(P_LEVEL, 100);   /* as loud as the rest of its group (measured) */
}
static void pr_x_down(N434Patch *p) {                       /* downward sweep: pitch and filter fall together */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); SET(OSC2_WAVE, 6); DUAL(64 - 20);
    SET(P_PENV_A, 0); SET(P_PENV_D, 105); SET(OSC1_PENVDEP, 64 + 40);
    LPF(1, 70, 60); FENV(30, 0, 100, 0, 60);
    AENV(0, 105, 0, 70);
    fx_rev(p, RHALL, 60, 70, 110, 0, 80);
    SET(P_LEVEL, 95);
}
static void pr_x_ocean(N434Patch *p) {                      /* ocean: noise that swells and draws back */
    SET(OSC1_WAVE, 6); SET(OSC1_NOISE, 0);
    LPF(0, 70, 20); LFO(LFO1, LT, 10); SET(LFO1_D_FILT, 64 + 30); SET(LFO1_D_AMP, 64 + 30);
    AENV(90, 90, 120, 110);
    fx_ins(p, 7, 0, 10, 15, 2);                              /* +12 dB */
    fx_rev(p, RHALL, 70, 80, 120, 0, 70);
    SET(P_LEVEL, 45);
}

/* ---- sounds of v1.2.1: keys, plucks, simple basses and light sounds to go next to other tracks */
static void vibrato(N434Patch *p, int rate, int fade, int depth) {          /* vibrato that comes later */
    LFO(LFO1, LSIN, rate); SET(LFO1_FADE, fade); SET(LFO1_D_OSC1, 64 + depth); SET(LFO1_D_OSC2, 64 + depth);
}
static void pr_k_round(N434Patch *p) {                      /* round bass: triangle, soft filter */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 3); MONO();
    LPF(0, 58, 5); FENV(18, 0, 45, 20, 20); AENV(3, 80, 95, 22);
    GAIN6(p); SET(P_LEVEL, 69);
}
static void pr_k_pick(N434Patch *p) {                       /* picked bass: narrow pulse, the filter snaps shut */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 3); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); DUAL(64); MONO();
    LPF(1, 36, 14); FENV(58, 0, 68, 8, 20); AENV(0, 90, 30, 18); SET(P_CUT_VEL, 64 + 25);
    GAIN6(p); SET(P_LEVEL, 109);
}
static void pr_k_offbeat(N434Patch *p) {                    /* trance bass for between the kicks: short and tight */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(OSC1_SUB, 1); MONO(); SET(P_LEGATO, 0);
    LPF(1, 62, 30); FENV(36, 0, 62, 0, 15); AENV(0, 74, 40, 12);
    GAIN6(p); SET(P_LEVEL, 86);
}
static void pr_k_boom(N434Patch *p) {                       /* long kick bass: a sine with a tick and a long tail, glides when you play legato */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(P_PENV_A, 0); SET(P_PENV_D, 24); SET(OSC1_PENVDEP, 64 + 30); MONO();
    SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 45);
    SET(P_FLT_TYPE, 0); AENV(0, 108, 0, 60);
    fx_ins(p, 4, 120, 2, 12, 90);                             /* OVERDRIVE: overtones, so that a small speaker lets you hear it too */
    SET(P_LEVEL, 27);
    SET(P_INS_LEVEL, R(81));   /* as loud as the rest of its group (measured) */
}
static void pr_k_slap(N434Patch *p) {                       /* metal slap bass: ring modulation that fades fast */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 0); SET(OSC1_COARSE, 64 + 12); SET(OSC2_WAVE, 0); SET(OSC2_SAW, 0); DUAL(64 - 8); MONO(); SET(P_LEGATO, 0);
    LPF(1, 40, 34); FENV(63, 0, 66, 12, 15); AENV(0, 72, 45, 15); SET(P_CUT_VEL, 64 + 30);
    fx_ins(p, 7, 0, 10, 15, 2); SET(P_LEVEL, 85);
}
static void pr_k_octave(N434Patch *p) {                     /* disco bass: saw with a square an octave higher */
    SET(OSC1_WAVE, 0); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 18); MONO(); SET(P_LEGATO, 0);
    LPF(1, 40, 20); FENV(50, 0, 70, 10, 15); AENV(0, 66, 60, 14);
    GAIN6(p); SET(P_LEVEL, 119);
}
static void pr_k_reedep(N434Patch *p) {                     /* electric piano with reeds: hollow and warm, an edge when you play harder, drifts from left to right */
    SET(OSC1_WAVE, 1); SET(OSC1_SQR, 2); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 2); DUAL(64 - 12); SET(P_ANALOGFEEL, 15);
    LPF(0, 70, 22); SET(P_CUT_KF, 72); FENV(26, 0, 58, 8, 40); AENV(1, 92, 40, 38); SET(P_CUT_VEL, 64 + 40); SET(P_AMP_VEL, 64 + 30);
    fx_ins(p, 24, 60, 2, 70, 15);                            /* AUTO PAN: the back and forth of an old electric piano */
    fx_rev(p, RROOM, 38, 62, 60, 0, 75);
    SET(P_LEVEL, 100);
}
static void pr_k_vibes(N434Patch *p) {                      /* vibraphone: sine with a fourth overtone, tremolo */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_COARSE, 64 + 24); DUAL(64 - 28);
    LPF(0, 88, 0); SET(P_CUT_KF, 74); FENV(30, 0, 72, 0, 50); AENV(0, 108, 0, 78); SET(P_AMP_VEL, 64 + 35);
    fx_ins(p, 22, 58, 2, 55, 15);                            /* TREMOLO */
    fx_rev(p, RROOM, 55, 70, 85, 0, 90);
    SET(P_LEVEL, 119);
}
static void pr_k_marimba(N434Patch *p) {                    /* marimba: dry, wooden tick and a short round tone */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 3); SET(OSC2_COARSE, 64 + 24); DUAL(64 + 4);
    LPF(1, 62, 0); SET(P_CUT_KF, 74); FENV(50, 0, 44, 0, 20); AENV(0, 90, 0, 60); SET(P_AMP_VEL, 64 + 35);
    fx_ins(p, 7, 0, 10, 15, 2);
    fx_rev(p, RROOM, 40, 65, 60, 0, 80);
    SET(P_LEVEL, 56);
}
static void pr_k_kalimba(N434Patch *p) {                    /* kalimba: round wooden tone with a touch of metal in the attack only */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 17); SET(OSC1_OCTAVE, 65); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); DUAL(64 + 28);
    LPF(0, 56, 0); SET(P_CUT_KF, 72); FENV(30, 0, 40, 0, 40); AENV(2, 100, 0, 80); SET(P_AMP_VEL, 64 + 30);
    GAIN6(p);
    fx_rev(p, RROOM, 45, 68, 75, 0, 60);
    SET(P_LEVEL, 90);
}
static void pr_k_harp(N434Patch *p) {                       /* harp: warm saw, rings on for long */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); DUAL(64 + 10);
    LPF(0, 62, 5); SET(P_CUT_KF, 74); FENV(36, 0, 62, 0, 60); AENV(0, 106, 0, 88); SET(P_CUT_VEL, 64 + 25); SET(P_AMP_VEL, 64 + 30);
    GAIN6(p);
    fx_rev(p, RHALL, 60, 75, 95, 0, 80);
    SET(P_LEVEL, 49);
}
static void pr_k_nylon(N434Patch *p) {                      /* nylon string: soft thumb, dark and round */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); DUAL(64 + 22); SET(P_ANALOGFEEL, 15);
    LPF(1, 54, 4); SET(P_CUT_KF, 74); FENV(22, 0, 66, 0, 40); AENV(5, 98, 0, 62); SET(P_CUT_VEL, 64 + 20); SET(P_AMP_VEL, 64 + 35);
    GAIN6(p);
    fx_rev(p, RROOM, 42, 65, 70, 0, 60);
    SET(P_LEVEL, 85);
}
static void pr_k_drawbar(N434Patch *p) {                    /* bright organ: fundamental and octave, notes run into each other, the speaker turns slowly */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 4); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 4); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 8);
    SET(P_FLT_TYPE, 0); AENV(8, 60, 127, 66);
    LFO(LFO1, LSIN, 40); SET(LFO1_D_PAN, 64 + 18); SET(LFO1_D_OSC1, 64 + 2); SET(LFO1_D_OSC2, 64 + 2);
    fx_rev(p, RROOM, 40, 65, 70, 0, 80);
    SET(P_LEVEL, 55);
}
static void pr_k_reed(N434Patch *p) {                       /* harmonium: two reeds that beat softly */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 4); SET(OSC2_WAVE, 2); SET(OSC2_PLS, 2); SET(OSC2_FINE, 64 + 6); DUAL(64);
    LPF(0, 78, 12); SET(P_CUT_KF, 68); AENV(28, 70, 118, 30);
    LFO(LFO1, LSIN, 62); SET(LFO1_D_AMP, 64 + 8);
    fx_rev(p, RROOM, 45, 65, 80, 0, 80);
    SET(P_LEVEL, 60);
}
static void pr_k_trance(N434Patch *p) {                     /* trance lead: stack of saws, one voice, echo on the tempo */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 11); SET(OSC2_WAVE, 0); SET(OSC2_SAW, 9); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 16); MONO(); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 28);
    LPF(0, 92, 12); FENV(18, 0, 60, 50, 40); AENV(0, 80, 112, 38);
    fx_rev(p, RDLYS, 60, 65, SYNC8D, 45, 75);
    SET(P_LEVEL, 110);
}
static void pr_k_chip(N434Patch *p) {                       /* game console lead: quarter pulse, late vibrato */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 4); MONO(); SET(P_LEGATO, 0);
    SET(P_FLT_TYPE, 0); AENV(0, 60, 85, 10); vibrato(p, 84, 75, 7);
    fx_rev(p, RDLYS, 35, 55, SYNC8, 30, 90);
    SET(P_LEVEL, 87);
}
static void pr_k_whistle(N434Patch *p) {                    /* whistle: pure tone without noise, glides from note to note */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 46); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 32);
    SET(P_FLT_TYPE, 0); AENV(22, 70, 118, 44); vibrato(p, 80, 70, 7);
    fx_rev(p, RHALL, 60, 70, 85, 0, 70);
    SET(P_LEVEL, 81);
}
static void pr_k_brass(N434Patch *p) {                      /* solo brass: saw, the filter swells with the note */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(OSC2_WAVE, 0); SET(OSC2_FINE, 64 + 5); DUAL(64); MONO(); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 22);
    LPF(1, 50, 14); SET(P_CUT_KF, 70); FENV(36, 30, 68, 60, 35); AENV(12, 80, 115, 30); vibrato(p, 74, 85, 6);
    fx_rev(p, RSTAGE, 48, 70, 80, 0, 85);
    SET(P_LEVEL, 122);
}
static void pr_k_fifth(N434Patch *p) {                      /* fifth lead: two saws a fifth apart */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(OSC2_WAVE, 0); SET(OSC2_COARSE, 64 + 7); DUAL(64 - 10); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 24);
    LPF(1, 72, 30); FENV(24, 0, 58, 40, 30); AENV(0, 80, 112, 28);
    GAIN6(p);
    fx_rev(p, RDLYS, 45, 60, SYNC8D, 38, 70);
    SET(P_LEVEL, 76);
}
static void pr_k_choir(N434Patch *p) {                      /* choir on "aah": a saw through vowel filters, with chorus */
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 0); 
    LPF(0, 88, 0); AENV(66, 80, 118, 72); vibrato(p, 72, 60, 4); SET(P_ANALOGFEEL, 60);
    fx_ins(p, 11, 75, 25, 25, 80);                           /* CHORUS 6X: makes a group of one voice */
    fx_rev(p, RHALL, 75, 78, 105, 0, 80);
    SET(P_LEVEL, 103);
}
static void pr_k_pipe(N434Patch *p) {                       /* church organ: flute pipes, octave and twelfth, large space */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 3); SET(OSC1_SUB, 2); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 4); SET(OSC2_COARSE, 64 + 24); DUAL(64 - 12);
    SET(P_FLT_TYPE, 0); AENV(26, 60, 127, 50); SET(P_ANALOGFEEL, 10);
    fx_rev(p, RHALL, 85, 85, 118, 0, 80);
    SET(P_LEVEL, 41);
}
static void pr_k_glasspad(N434Patch *p) {                   /* glass pad: sines with a thin ring above */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 24); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_FINE, 64 + 3); DUAL(64 + 14);
    SET(P_FLT_TYPE, 0); AENV(84, 95, 105, 92); LFO(LFO2, LT, 28); SET(LFO2_D_PAN, 64 + 30);
    GAIN6(p);
    fx_rev(p, RHALL, 85, 82, 115, 0, 95);
    SET(P_LEVEL, 28);
}
static void pr_k_step(N434Patch *p) {                       /* step pad: the filter jumps on the tempo */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); LPF(1, 62, 58); LFOS(LFO1, LSH, 4); SET(LFO1_D_FILT, 64 + 40);
    LFO(LFO2, LT, 24); SET(LFO2_D_PAN, 64 + 26); AENV(48, 90, 118, 74);
    fx_rev(p, RDLYS, 60, 70, SYNC8D, 50, 75);
    SET(P_LEVEL, 99);
}
static void pr_k_reverse(N434Patch *p) {                    /* reversed pad: swells for long and then breaks off at once */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); LPF(1, 34, 24); FENV(56, 108, 100, 127, 10); AENV(104, 100, 127, 8);
    fx_rev(p, RSTAGE, 35, 65, 70, 0, 85);
    SET(P_LEVEL, 78);
}
static void pr_k_disco(N434Patch *p) {                      /* disco stab: strings with an octave in a wide chord */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 4); LPF(0, 90, 5); FENV(14, 0, 50, 20, 30); AENV(6, 82, 25, 46);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 25);               /* 26 MIN9 */
    fx_rev(p, RSTAGE, 60, 75, 85, 0, 95);
    SET(P_LEVEL, 51);
}
static void pr_k_techno(N434Patch *p) {                     /* techno stab: square, resonant filter, dark echo */
    SET(OSC1_WAVE, 1); SET(OSC1_SQR, 6); LPF(1, 56, 58); FENV(32, 0, 60, 0, 25); AENV(0, 78, 0, 30);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 11);               /* 12 MIN OPEN */
    fx_ins(p, 7, 0, 10, 15, 2);
    fx_rev(p, RDLYS, 65, 70, SYNC16D, 55, 50);
    SET(P_LEVEL, 33);
}
static void pr_k_chipstab(N434Patch *p) {                   /* game console chord: pulses, short and dry */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 2); SET(P_FLT_TYPE, 0); AENV(0, 76, 25, 14);
    SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, 0);                /* 01 MAJOR */
    fx_ins(p, 18, 100, 3, 0, 0);                             /* LO-FI */
    SET(P_LEVEL, 78);
}
static void pr_k_bubbles(N434Patch *p) {                    /* bubbles: a sine that jumps at random on the tempo, with echo */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); LFOS(LFO1, LSH, 6); SET(LFO1_D_OSC1, 64 + 40);
    SET(P_FLT_TYPE, 0); AENV(10, 90, 110, 55);
    fx_rev(p, RDLYS, 70, 72, SYNC8D, 50, 70);
    SET(P_LEVEL, 66);
}
static void pr_k_subdrop(N434Patch *p) {                    /* sub drop: a low sine that sinks for long */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 2); SET(P_PENV_A, 0); SET(P_PENV_D, 118); SET(OSC1_PENVDEP, 64 + 45); MONO();
    LPF(0, 74, 0); AENV(0, 118, 0, 60);
    fx_ins(p, 4, 35, 1, 12, 90);                             /* OVERDRIVE */
    fx_rev(p, RHALL, 40, 65, 100, 0, 50);
    SET(P_LEVEL, 59);
    SET(P_INS_LEVEL, R(111));   /* as loud as the rest of its group (measured) */
}

/* ---- sounds 129-160 (v1.2.1): rave and breakbeat, early dubstep, dub and ambient, melodic IDM, acid and drill'n'bass,
 * happy hardcore and gabber. Our own sounds in the style of that music: no samples, no presets of others. */
static void arp(N434Patch *p, int style, int grid, int motif, int dur, int oct) {
    SET(P_ARP_SW, 1); SET(P_ARP_STYLE, style); SET(P_ARP_GRID, grid); SET(P_ARP_MOTIF, motif); SET(P_ARP_DUR, dur); SET(P_ARP_OCT, 64 + oct);
}
static void chord(N434Patch *p, int nr) { SET(P_CHORD_SW, 1); SET(P_CHORD_FORM, nr - 1); }      /* nr = the number on the screen */
/* rave and breakbeat */
static void pr_s_riff(N434Patch *p) {                       /* breakbeat riff: growling saws in fifths, the filter snaps at every note */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 0); SET(OSC1_COARSE, 64 + 7); SET(OSC2_WAVE, 0); SET(OSC2_SAW, 2); DUAL(64 - 16); MONO(); SET(P_LEGATO, 0);
    LPF(1, 50, 58); FENV(46, 0, 50, 6, 15); AENV(0, 70, 55, 12); SET(P_CUT_VEL, 64 + 25);
    fx_ins(p, 5, 80, 3, 18, 127); fx_rev(p, RROOM, 35, 60, 50, 0, 90);
    SET(P_LEVEL, 127);
}
static void pr_s_toy(N434Patch *p) {                        /* toy rave: thin, nasal high line that trembles on the tempo */
    SET(OSC1_WAVE, 2); SET(OSC1_PLS, 1); SET(OSC1_OCTAVE, 65); SET(P_FLT_TYPE, 2); SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 86); SET(P_RESO, 15);
    LFOS(LFO1, LSQR, 6); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_OSC1, 64 + 14); AENV(0, 62, 35, 16); fx_ins(p, 7, 0, 10, 15, 2);
    fx_rev(p, RDLYS, 45, 60, SYNC8, 35, 85);
    SET(P_LEVEL, 94);
}
static void pr_s_chop(N434Patch *p) {                       /* chopped chord: saws, through the slicer on the tempo */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); LPF(0, 84, 25); AENV(3, 80, 118, 24); chord(p, 26);
    fx_ins(p, 21, 31, 4, 20, 10); fx_rev(p, RSTAGE, 50, 70, 70, 0, 85);
    SET(P_LEVEL, 46);
}
static void pr_s_fuzz(N434Patch *p) {                       /* fuzz bass: saw and square, heavily distorted, the filter bites */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 3); SET(OSC2_WAVE, 1); SET(OSC2_FINE, 64 + 6); DUAL(64); MONO(); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 20);
    LPF(1, 48, 40); FENV(36, 0, 58, 30, 20); AENV(0, 80, 110, 14);
    fx_ins(p, 6, 80, 2, 60, 60);
    SET(P_LEVEL, 7);
}
static void pr_s_tribe(N434Patch *p) {                      /* deep house bass: round sine with a fifth in it, sways on the half beat */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 2); SET(OSC2_WAVE, 1); SET(OSC2_SQR, 1); SET(OSC2_COARSE, 64 + 7); DUAL(64 - 34); MONO(); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 30);
    LPF(1, 46, 40); LFOS(LFO1, LT, 4); SET(LFO1_D_FILT, 64 + 16); FENV(20, 0, 60, 30, 20); AENV(2, 84, 100, 24);
    fx_rev(p, RDLYS, 25, 55, SYNC8D, 35, 40);
    SET(P_LEVEL, 108);
}
static void pr_s_loop(N434Patch *p) {                       /* bell loop: the arpeggiator plays ring bells over two octaves */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 0); SET(OSC1_COARSE, 64 + 12); SET(OSC2_WAVE, 1); DUAL(64 - 6);
    LPF(0, 76, 20); FENV(28, 0, 52, 10, 40); AENV(0, 78, 0, 56); arp(p, 0, 5, 6, 3, 1);
    fx_rev(p, RDLYS, 65, 70, SYNC8D, 48, 80);
    SET(P_LEVEL, 96);
}
/* early dubstep */
static void pr_s_half(N434Patch *p) {                       /* halftime wobble: saw with sub, the filter opens and closes per beat */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(OSC1_SUB, 2); MONO(); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 26);
    LPF(1, 50, 66); LFOS(LFO1, LSIN, 5); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_FILT, 64 + 40); AENV(2, 80, 122, 16);
    fx_ins(p, 4, 40, 2, 14, 80);
    SET(P_LEVEL, 49);
}
static void pr_s_night(N434Patch *p) {                      /* night lead: hollow square that glides plaintively, long echo */
    SET(OSC1_WAVE, 1); SET(OSC1_SQR, 1); SET(OSC2_WAVE, 4); SET(OSC2_COARSE, 64 - 12); DUAL(64 - 14); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 46);
    LPF(0, 70, 22); AENV(14, 80, 112, 48); vibrato(p, 72, 78, 8);
    fx_rev(p, RLDLS, 65, 70, SYNC4, 52, 60);
    SET(P_LEVEL, 93);
}
static void pr_s_snarl(N434Patch *p) {                      /* talking bass: vowel filter with a wobble over it */
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 1); SET(OSC1_SUB, 1); MONO();
    LPF(1, 60, 50); LFOS(LFO1, LT, 4); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_FILT, 64 + 30); AENV(0, 80, 120, 14);
    fx_ins(p, 5, 65, 2, 18, 50);
    SET(P_LEVEL, 102);
    SET(P_INS_LEVEL, R(37));   /* as loud as the rest of its group (measured) */
}
static void pr_s_subpl(N434Patch *p) {                      /* sub with a pluck: you hear the tick, you feel the rest */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_SUB, 1); SET(OSC2_WAVE, 0); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 24); MONO(); SET(P_LEGATO, 0);
    LPF(1, 30, 30); FENV(60, 0, 54, 0, 15); AENV(0, 86, 90, 24); GAIN6(p);
    SET(P_LEVEL, 98);
}
/* dub and ambient */
static void pr_s_mist(N434Patch *p) {                       /* fog chord: muffled, behind a band filter, with a long echo */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(P_FLT_TYPE, 2); SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 48); SET(P_RESO, 20); FENV(26, 34, 74, 10, 60);
    AENV(30, 88, 20, 70); chord(p, 35); SET(P_ANALOGFEEL, 80);
    fx_ins(p, 7, 0, 10, 15, 2); fx_rev(p, RLDLS, 70, 75, SYNC4, 60, 50);
    SET(P_LEVEL, 22);
}
static void pr_s_frozen(N434Patch *p) {                     /* frozen pad: thin high tones above a soft fundamental */
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 17); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); DUAL(64 - 4);
    SET(P_FLT_TYPE, 3); SET(P_CUTOFF, 48); SET(P_RESO, 0); AENV(92, 100, 118, 104); LFO(LFO1, LRND, 30); SET(LFO1_D_AMP, 64 + 16); LFO(LFO2, LT, 20); SET(LFO2_D_PAN, 64 + 36);
    fx_rev(p, RHALL, 100, 90, 122, 0, 100);
    SET(P_LEVEL, 60);
}
static void pr_s_blip(N434Patch *p) {                       /* dub blip: a short beep that hangs in the echo */
    SET(OSC1_WAVE, 1); SET(OSC1_PENVDEP, 64 + 12); SET(P_PENV_A, 0); SET(P_PENV_D, 34);
    SET(P_FLT_TYPE, 2); SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 74); SET(P_RESO, 60); AENV(0, 64, 0, 36);
    fx_ins(p, 7, 0, 10, 15, 3); fx_rev(p, RDLYS, 100, 90, SYNC8D, 78, 55);
    SET(P_LEVEL, 82);
}
static void pr_s_phase(N434Patch *p) {                      /* phase pad: full, slightly detuned saws that float through a deep phaser */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 5); SET(OSC2_WAVE, 0); SET(OSC2_SAW, 1); SET(OSC2_COARSE, 64 + 12); SET(OSC2_FINE, 64 + 6); DUAL(64 - 14);
    LPF(0, 88, 5); SET(P_CUT_KF, 70); AENV(68, 90, 118, 84);
    fx_ins(p, 9, 18, 70, 62, 90); fx_rev(p, RHALL, 60, 75, 105, 0, 80);
    SET(P_LEVEL, 36);
}
static void pr_s_flutter(N434Patch *p) {                    /* flutter pad: triangles that tremble on the tempo, left and right */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 3); SET(OSC2_WAVE, 1); SET(OSC2_SQR, 1); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 18);
    LPF(0, 78, 5); AENV(40, 90, 115, 80);
    fx_ins(p, 25, 32, 0, 120, 15); fx_rev(p, RLDLS, 55, 70, SYNC4, 45, 75);
    SET(P_LEVEL, 81);
}
/* melodieuze IDM */
static void pr_s_wire(N434Patch *p) {                       /* wire bell: skewed ring modulation, metallic but small */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 17); SET(OSC1_FINE, 64 + 30); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 0); DUAL(64 - 14);
    SET(P_FLT_TYPE, 0); AENV(0, 92, 0, 84); SET(P_AMP_VEL, 64 + 35); GAIN6(p);
    fx_rev(p, RPAN, 55, 70, 300, 40, 70);
    SET(P_LEVEL, 66);
}
static void pr_s_clock(N434Patch *p) {                      /* clockwork: small tick with a tone, every eighth coloured differently, echoes left and right */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 3); SET(OSC2_WAVE, 2); SET(OSC2_PLS, 3); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 12);
    SET(P_FLT_TYPE, 2); SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 70); SET(P_RESO, 38); LFOS(LFO1, LSH, 4); SET(LFO1_D_FILT, 64 + 26); AENV(2, 82, 0, 64); SET(P_AMP_VEL, 64 + 30);
    fx_ins(p, 7, 0, 10, 15, 2); fx_rev(p, RPAN, 70, 75, 333, 50, 70);
    SET(P_LEVEL, 47);
}
static void pr_s_pump(N434Patch *p) {                       /* pump pad: warm pad that ducks on every beat and comes up again */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 1); SET(OSC2_COARSE, 64 - 12); DUAL(64 - 6);
    LPF(1, 58, 18); SET(P_CUT_KF, 70); FENV(22, 78, 90, 60, 70); AENV(30, 90, 120, 72);
    fx_ins(p, 23, 68, 3, 112, 15); fx_rev(p, RHALL, 45, 70, 95, 0, 65);
    SET(P_LEVEL, 108);
}
static void pr_s_cut(N434Patch *p) {                        /* cut glass: very short bright tick, fast echoes */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 0); SET(OSC1_OCTAVE, 65); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 4); SET(OSC2_COARSE, 64 + 19); DUAL(64 - 14);
    SET(P_FLT_TYPE, 0); AENV(0, 76, 0, 60); SET(P_AMP_VEL, 64 + 35); fx_ins(p, 7, 0, 10, 15, 2);
    fx_rev(p, RDLYS, 85, 80, SYNC16D, 62, 90);
    SET(P_LEVEL, 45);
}
static void pr_s_robot(N434Patch *p) {                      /* robot voice: flat tone, another vowel every eighth, gritty like an old speech chip, no vibrato */
    SET(OSC1_WAVE, 5); SET(OSC1_SPECT, 1); SET(OSC2_WAVE, 5); SET(OSC2_SPECT, 4); SET(OSC2_COARSE, 64 - 12); DUAL(64 - 6); MONO(); SET(P_LEGATO, 0);
    SET(P_FLT_TYPE, 4); SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 76); SET(P_RESO, 96); LFOS(LFO1, LSH, 4); SET(LFO1_KEYSYNC, 1); SET(LFO1_D_FILT, 64 + 34); AENV(6, 70, 112, 14);
    fx_ins(p, 18, 118, 3, 0, 2); fx_rev(p, RROOM, 32, 60, 50, 0, 85);
    SET(P_LEVEL, 18);
}
static void pr_s_sad(N434Patch *p) {                        /* sad strings: high and widely detuned, sinks a bit in pitch */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 9); SET(OSC2_WAVE, 0); SET(OSC2_SAW, 1); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 6);
    SET(P_PENV_A, 0); SET(P_PENV_D, 84); SET(OSC1_PENVDEP, 64 + 6); SET(OSC2_PENVDEP, 64 + 6);
    SET(P_FLT_TYPE, 3); SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 50); SET(P_RESO, 5); AENV(44, 90, 116, 78); vibrato(p, 66, 60, 5);
    fx_rev(p, RHALL, 72, 78, 100, 0, 90);
    SET(P_LEVEL, 61);
}
static void pr_s_forgan(N434Patch *p) {                     /* fuzz organ: little organ through a broken amplifier */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 4); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 20);
    LPF(0, 90, 10); AENV(3, 60, 122, 34); fx_ins(p, 5, 75, 2, 15, 45); fx_rev(p, RROOM, 38, 62, 55, 0, 80);
    SET(P_LEVEL, 25);
    SET(P_INS_LEVEL, R(51));   /* as loud as the rest of its group (measured) */
}
/* acid and drill'n'bass */
static void pr_s_sacid(N434Patch *p) {                      /* soft acid: round tone, the filter says "wow" but doesn't scream */
    SET(OSC1_WAVE, 4); SET(OSC1_TRI, 2); SET(OSC2_WAVE, 0); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 12); MONO(); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 34);
    LPF(0, 48, 104); FENV(34, 14, 74, 10, 25); SET(P_CUT_VEL, 64 + 35); AENV(0, 82, 95, 18); fx_rev(p, RDLYS, 35, 60, SYNC8D, 40, 70);
    SET(P_LEVEL, 87);
}
static void pr_s_wacid(N434Patch *p) {                      /* wah acid: saw with a slow wah over the sharp filter */
    SET(OSC1_WAVE, 0); MONO(); SET(P_PORTA_SW, 2); SET(P_PORTA_TIME, 24);
    LPF(1, 44, 92); FENV(34, 0, 46, 0, 15); SET(P_CUT_VEL, 64 + 30); LFO(LFO1, LSIN, 30); SET(LFO1_D_FILT, 64 + 26); AENV(0, 72, 90, 12);
    fx_ins(p, 9, 40, 70, 55, 70); fx_rev(p, RDLYS, 35, 60, SYNC16D, 40, 70);
    SET(P_LEVEL, 63);
}
static void pr_s_fretless(N434Patch *p) {                   /* fretless bass: sings, glides and beats slightly */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 1); SET(OSC1_PENVDEP, 64 - 3); SET(P_PENV_A, 0); SET(P_PENV_D, 50); MONO(); SET(P_PORTA_SW, 1); SET(P_PORTA_TIME, 40);
    SET(P_FLT_TYPE, 1); SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 54); SET(P_RESO, 40); FENV(14, 20, 80, 20, 25); AENV(10, 92, 88, 30); vibrato(p, 74, 72, 9);
    GAIN6(p);
    SET(P_LEVEL, 64);
}
static void pr_s_drill(N434Patch *p) {                      /* drill pluck: dry and very short, for fast runs */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 0); SET(OSC1_COARSE, 64 + 19); SET(OSC2_WAVE, 1); DUAL(64); 
    LPF(1, 60, 35); FENV(40, 0, 40, 0, 20); AENV(0, 68, 0, 24); SET(P_CUT_VEL, 64 + 40); fx_ins(p, 7, 0, 10, 15, 2);
    fx_rev(p, RROOM, 30, 60, 40, 0, 100);
    SET(P_LEVEL, 71);
}
static void pr_s_mad(N434Patch *p) {                        /* mad arp: fast, jumps over three octaves, the filter glides along at random */
    SET(OSC1_WAVE, 1); SET(OSC1_SQR, 3); LPF(1, 64, 42); LFO(LFO1, LRND, 78); SET(LFO1_D_FILT, 64 + 24); FENV(16, 0, 56, 20, 40); AENV(6, 70, 60, 46);
    GAIN6(p); arp(p, 0, 5, 6, 6, 2); fx_rev(p, RDLYS, 40, 60, SYNC8D, 40, 80);
    SET(P_LEVEL, 34);
}
/* happy hardcore and gabber */
static void pr_s_cheer(N434Patch *p) {                      /* cheering lead: wide, warm stack of saws with an open attack, happy but not shrill */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 11); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 3); DUAL(64 - 8);
    LPF(0, 60, 8); SET(P_CUT_KF, 70); FENV(26, 0, 62, 25, 40); AENV(2, 78, 72, 40); GAIN6(p);
    fx_rev(p, RHALL, 48, 70, 75, 0, 70);
    SET(P_LEVEL, 97);
}
static void pr_s_bounce(N434Patch *p) {                     /* bounce bass: short octave in between the kicks */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 2); SET(OSC2_WAVE, 1); SET(OSC2_COARSE, 64 + 12); DUAL(64 - 12); MONO(); SET(P_LEGATO, 0);
    LPF(1, 56, 45); FENV(36, 0, 46, 0, 15); AENV(0, 74, 30, 12); fx_ins(p, 7, 0, 10, 15, 2);
    SET(P_LEVEL, 94);
}
static void pr_s_gabber(N434Patch *p) {                     /* gabber lead: two saws in fifths through heavy distortion */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 8); SET(OSC2_WAVE, 0); SET(OSC2_COARSE, 64 - 5); DUAL(64); MONO(); SET(P_LEGATO, 0);
    LPF(0, 84, 30); FENV(24, 0, 62, 40, 25); AENV(0, 80, 110, 18); fx_ins(p, 6, 95, 2, 80, 45); fx_rev(p, RROOM, 40, 65, 60, 0, 90);
    SET(P_LEVEL, 29);
    SET(P_INS_LEVEL, R(31));   /* as loud as the rest of its group (measured) */
}
static void pr_s_hard(N434Patch *p) {                       /* hard hit: minor chord, distorted and cut off dry */
    SET(OSC1_WAVE, 0); SET(OSC1_SAW, 7); LPF(0, 80, 25); FENV(30, 0, 50, 0, 20); AENV(0, 66, 0, 18); chord(p, 61);
    fx_ins(p, 5, 60, 2, 16, 60); fx_rev(p, RROOM, 45, 70, 45, 0, 90);
    SET(P_LEVEL, 112);
    SET(P_INS_LEVEL, R(66));   /* as loud as the rest of its group (measured) */
}
static void pr_s_donk(N434Patch *p) {                       /* donk: hollow, metallic hit with a tone that sinks */
    SET(P_OSC_MODE, 1); SET(OSC1_WAVE, 4); SET(OSC1_TRI, 1); SET(OSC1_COARSE, 64 + 7); SET(OSC1_PENVDEP, 64 + 16); SET(OSC2_WAVE, 4); SET(OSC2_TRI, 2); SET(OSC2_PENVDEP, 64 + 12);
    SET(P_PENV_A, 0); SET(P_PENV_D, 26); DUAL(64 - 8); SET(P_FLT_TYPE, 2); SET(P_FLT_SLOPE, 0); SET(P_CUTOFF, 56); SET(P_RESO, 30); MONO(); SET(P_LEGATO, 0);
    AENV(0, 78, 0, 24); fx_ins(p, 4, 100, 2, 16, 110);
    SET(P_LEVEL, 77);
    SET(P_INS_LEVEL, R(127)); SET(P_LEVEL, 81);   /* as loud as the rest of its group (measured) */
}

const N434Preset n434_presets[N434_NPRESETS] = {
    /* 001-011 arpeggios and runs */
    { "CHORD ARP",    pr_a1,         1120 },
    { "ARP+CHORD",    pr_a2,         1000 },
    { "TRIPLET ARP",  pr_a3,          960 },
    { "ARP FILTER",   pr_a4,         1100 },
    { "BASS ARP",     pr_a5,         1180 },
    { "GLINT ARP",    pr_a_arp,       800 },
    { "DUSK ARP",     pr_h_arp,      1120 },
    { "BELL LOOP",    pr_s_loop,     1300 },
    { "HAPPY ARP",    pr_g_harp,     1700 },
    { "RUSH ARP",     pr_n_rush,     1700 },
    { "MAD ARP",      pr_s_mad,      1600 },
    /* 012-046 bassen */
    /* - deep and round */
    { "SUB BASS",     pr_bas,        1120 },
    { "SUB PLUCK",    pr_s_subpl,    1400 },
    { "JUNGLE SUB",   pr_jsub,       1700 },
    { "BOOM BASS",    pr_k_boom,     1400 },
    { "ECHO BASS",    pr_h_dubsub,   1050 },
    { "ROUND BASS",   pr_k_round,    1100 },
    { "FRETLESS",     pr_s_fretless, 1000 },
    { "DUSTY BASS",   pr_d_roygbiv,   800 },
    /* - plucked and danceable */
    { "PICK BASS",    pr_k_pick,     1120 },
    { "RUBBER BASS",  pr_n_rubber,   1700 },
    { "FM SLAP",      pr_k_slap,     1150 },
    { "CHIME BASS",   pr_h_chime,    1200 },
    { "PROG BASS",    pr_r_dub,      1250 },
    { "OCTAVE BASS",  pr_k_octave,   1200 },
    { "OFFBEAT BASS", pr_k_offbeat,  1380 },
    { "BOUNCE BASS",  pr_s_bounce,   1700 },
    { "TRIBE BASS",   pr_s_tribe,    1240 },
    { "DONK",         pr_s_donk,     1650 },
    /* - ruig */
    { "HOLLOW BASS",  pr_r_hollow,   1350 },
    { "DIRTY REESE",  pr_r_dreese,   1350 },
    { "FUZZ BASS",    pr_s_fuzz,     1300 },
    { "CRUNCH BASS",  pr_w_crunch,   1650 },
    { "GLITCH BASS",  pr_g_bass,     1000 },
    /* - wobble and growl */
    { "SINE WOBBLE",  pr_d_swob,     1400 },
    { "HALF WOBBLE",  pr_s_half,     1400 },
    { "TRIPLET WOB",  pr_g_wob,      1000 },
    { "NEURO WOB",    pr_neuro,      1740 },
    { "SNARL BASS",   pr_s_snarl,    1400 },
    { "MID GROWL",    pr_d_growl,    1400 },
    { "FM GROWL",     pr_g_growl,    1000 },
    /* - acid */
    { "SOFT ACID",    pr_s_sacid,    1200 },
    { "SQUELCH BASS", pr_w_squelch,  1300 },
    { "WAH ACID",     pr_s_wacid,    1280 },
    { "ACID JUMP",    pr_n_acid,     1700 },
    { "ACID DIST",    pr_aciddist,   1380 },
    /* 047-072 leads */
    /* - zacht */
    { "WHISTLE",      pr_k_whistle,   960 },
    { "AIR FLUTE",    pr_a_flute,     800 },
    { "HAZE LEAD",    pr_d_haze,      900 },
    { "NIGHT LEAD",   pr_s_night,    1400 },
    { "GLIDE SQUARE", pr_d_sqlead,   1400 },
    { "SOLO BRASS",   pr_k_brass,    1000 },
    /* - quirky and talking */
    { "LOFI LEAD",    pr_g_lofi,     1000 },
    { "TRACKER LD",   pr_n_tracker,  1700 },
    { "CHIP LEAD",    pr_k_chip,     1400 },
    { "QUIRK LEAD",   pr_w_quirk,    1300 },
    { "WAH LEAD",     pr_d_dusty,     900 },
    { "TALK WAH",     pr_g_vox,      1000 },
    { "ROBOT VOWEL",  pr_s_robot,    1240 },
    /* - acid */
    { "SQUELCH LD",   pr_n_squelch,  1700 },
    { "ACID SCREAM",  pr_r_acid,     1350 },
    /* - groot */
    { "FAT MONO LD",  pr_x_monold,   1300 },
    { "FIFTH LEAD",   pr_k_fifth,    1300 },
    { "SYNC LEAD",    pr_sync,       1000 },
    { "TRANCE LEAD",  pr_k_trance,   1380 },
    { "CHEER LEAD",   pr_s_cheer,    1700 },
    /* - rave */
    { "BREAK RIFF",   pr_s_riff,     1380 },
    { "TOY RAVE",     pr_s_toy,      1450 },
    { "ALARM LEAD",   pr_r_alarm,    1350 },
    { "HOOVER",       pr_hoover,     1450 },
    { "HOOVER HOOT",  pr_g_hoot,     1700 },
    { "GABBER LEAD",  pr_s_gabber,   1800 },
    /* 073-101 pads and strings */
    /* - strijkers */
    { "WARM STRING",  pr_d_warmstr,   900 },
    { "PWM STRINGS",  pr_pwm,         800 },
    { "TAPE STRING",  pr_d_tape,      900 },
    { "SAD STRINGS",  pr_s_sad,       960 },
    { "DX STRINGS",   pr_n_dxstr,    1700 },
    { "RAVE STRINGS", pr_r_space,    1350 },
    /* - warm */
    { "CALM SQUARE",  pr_n_chord,    1700 },
    { "TWIN SQUARE",  pr_d_grass,     900 },
    { "SLOW PAD",     pr_a_slowpad,   800 },
    { "BALLOON PAD",  pr_d_balloon,   900 },
    { "SUNDOWN PAD",  pr_d_sundown,   900 },
    { "PHASE PAD",    pr_s_phase,     900 },
    { "BRASS SWELL",  pr_a_brass,     800 },
    { "DEEP SWELL",   pr_a_spect,     800 },
    { "DEEP DARK",    pr_d_dark,     1400 },
    /* - wide and choir */
    { "SUPERSAW",     pr_supersaw,   1000 },
    { "RAVE PAD",     pr_ravepad,    1350 },
    { "CHOIR AAH",    pr_k_choir,     800 },
    { "VHS CHOIR",    pr_d_vhs,       900 },
    /* - ijl */
    { "SPECTRUM",     pr_spect,       900 },
    { "SHIMMER",      pr_a_shimmer,   800 },
    { "CLOUDS PAD",   pr_h_clouds,   1120 },
    { "GLASS PAD",    pr_k_glasspad,  800 },
    { "FROZEN PAD",   pr_s_frozen,    800 },
    /* - bewegend */
    { "FLUTTER PAD",  pr_s_flutter,  1000 },
    { "REVERSE PAD",  pr_k_reverse,   900 },
    { "STEP PAD",     pr_k_step,     1100 },
    { "SLICE PAD",    pr_g_slice,    1000 },
    { "PUMP PAD",     pr_s_pump,     1220 },
    /* 102-111 keys and organs */
    /* - piano */
    { "JAZZ EP",      pr_w_ep,       1050 },
    { "REED EP",      pr_k_reedep,    960 },
    { "SOFT KEYS",    pr_w_soft,     1000 },
    { "HOUSE PIANO",  pr_piano,      1250 },
    { "RAVE PIANO",   pr_g_piano,    1700 },
    /* - orgel */
    { "RICHARD",      pr_h_organ,    1120 },
    { "DRAWBAR",      pr_k_drawbar,  1200 },
    { "REED ORGAN",   pr_k_reed,      900 },
    { "FUZZ ORGAN",   pr_s_forgan,   1300 },
    { "PIPE ORGAN",   pr_k_pipe,      900 },
    /* 112-131 plucks and bells */
    /* - strings and bars */
    { "NYLON",        pr_k_nylon,     960 },
    { "HARP",         pr_k_harp,      900 },
    { "KALIMBA",      pr_k_kalimba,  1000 },
    { "MARIMBA",      pr_k_marimba,  1160 },
    { "VIBES",        pr_k_vibes,     900 },
    /* - bellen */
    { "MUSIC BOX",    pr_w_mbox,     1100 },
    { "GLASS KEYS",   pr_a_glass,     800 },
    { "GLIMMER",      pr_h_glimmer,  1050 },
    { "RAIN BELL",    pr_a_rain,      800 },
    { "RING BELL",    pr_ring,       1000 },
    { "CRUSH BELL",   pr_n_crush,    1700 },
    { "WIRE BELL",    pr_s_wire,     1000 },
    { "CUT GLASS",    pr_s_cut,      1120 },
    { "CLOCKWORK",    pr_s_clock,    1080 },
    /* - plucks */
    { "FM PLUCK",     pr_w_fmplk,    1300 },
    { "TRANCE PLUCK", pr_tpluck,     1380 },
    { "BROKEN PLUCK", pr_d_bplk,     1300 },
    { "DRILL PLUCK",  pr_s_drill,    1700 },
    { "BLEEP",        pr_bleep,      1250 },
    { "DUB BLIP",     pr_s_blip,     1100 },
    /* 132-147 stabs and chords */
    /* - soft and house */
    { "ORGAN STAB",   pr_organ,      1240 },
    { "GARAGE CHORD", pr_x_garage,   1300 },
    { "DETROIT CHRD", pr_x_detroit,  1250 },
    { "DUB STAB",     pr_d_dubstab,  1400 },
    { "MIST CHORD",   pr_s_mist,     1240 },
    { "DISCO STAB",   pr_k_disco,    1200 },
    { "BRASS STAB",   pr_x_brass,    1200 },
    { "CHIP STAB",    pr_k_chipstab, 1400 },
    /* - hard and rave */
    { "TECHNO STAB",  pr_k_techno,   1320 },
    { "CHOP CHORD",   pr_s_chop,     1320 },
    { "MINOR HIT",    pr_x_minhit,   1350 },
    { "BIGBEAT STAB", pr_r_stab,     1300 },
    { "RAVE STAB",    pr_stab,       1400 },
    { "HOOVER STAB",  pr_x_hstab,    1400 },
    { "HARDCORE SAW", pr_g_hsaw,     1700 },
    { "HARD STAB",    pr_s_hard,     1750 },
    /* 148-160 drums, effects and drones */
    /* - slagwerk */
    { "GABBER KICK",  pr_g_kick,     1800 },
    { "SYNTH TOM",    pr_x_tom,      1300 },
    { "NOISE SNARE",  pr_n_snare,    1700 },
    { "ZAP",          pr_g_zap,      1000 },
    /* - effecten */
    { "SUB DROP",     pr_k_subdrop,  1400 },
    { "DOWN SWEEP",   pr_x_down,     1350 },
    { "RISE SWEEP",   pr_r_sweep,    1350 },
    { "FILTERSWEEP",  pr_sweep,       600 },
    { "SIREN",        pr_siren,      1450 },
    { "BUBBLES",      pr_k_bubbles,  1200 },
    /* - drones */
    { "WIND",         pr_a_wind,      800 },
    { "OCEAN",        pr_x_ocean,     900 },
    { "CLIFF DRONE",  pr_a_cliff,     800 },
};
void n434_preset_load(int i, N434Patch *p)
{
    if (i < 0 || i >= N434_NPRESETS) i = 0;
    n434_patch_init(p);
    n434_presets[i].setup(p);
    n434_patch_set(p, P_TEMPO, n434_presets[i].tempo);
}

int n434_preset_find(const char *name)                     /* number of a sound by name (for tests and demos), -1 = not found */
{
    for (int i = 0; i < N434_NPRESETS; i++) {
        const char *a = n434_presets[i].name, *b = name;
        while (*a && *a == *b) { a++; b++; }
        if (!*a && !*b) return i;
    }
    return -1;
}
