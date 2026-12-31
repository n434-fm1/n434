/* n434_patch.c - start sound, setting values and showing them as text. */
#ifndef N434_FIRMWARE
#include <stdio.h>
#include <string.h>
#endif
#include "n434_patch.h"

/* Neutral start sound: sawtooth, open low-pass filter, organ envelope. */
void n434_patch_init(N434Patch *p)
{
    for (int i = 0; i < N434_NPARAMS; i++) {
        const N434ParamDesc *d = &n434_params[i];
        int v = d->ctr ? d->ctr : d->min;
        if (v < d->min) v = d->min;
        if (v > d->max) v = d->max;
        p->v[i] = (uint16_t)v;
    }
    p->v[P_LEVEL]      = 100;
    p->v[P_SOLO]       = 1;      /* POLY */
    p->v[P_TEMPO]      = 1200;   /* 120.0 BPM */
    p->v[P_BEND_RANGE] = 2;
    p->v[P_OSC_SW]     = 0;      /* only OSC1 */
    p->v[P_FLT_TYPE]   = 1;      /* LPF */
    p->v[P_CUTOFF]     = 127;
    p->v[P_AENV_S]     = 127;
    p->v[P_AENV_R]     = 20;
    p->v[P_FENV_S]     = 127;
    p->v[P_REV_SEND]   = 90;     /* effects are off; they sound at once when switched on */
    p->v[P_INS_INT]    = 32768 + 64;
    p->v[P_INS_COLOR]  = 32768 + 64;
    p->v[P_INS_RATE]   = 32768 + 64;
    p->v[P_INS_LEVEL]  = 32768 + 100;
    p->v[P_REV_TYPE]   = 2;      /* hall */
    p->v[P_REV_LEVEL]  = 32768 + 80;
    p->v[P_REV_TIME]   = 32768 + 90;
    p->v[P_REV_FBK]    = 32768 + 35;
    p->v[P_REV_LR]     = 32768 + 64;
    p->v[P_REV_HF]     = 32768 + 100;
    p->v[LFO1_RATE]    = 64;
    p->v[LFO2_RATE]    = 64;
    p->v[P_ARP_GRID]   = 5;      /* 16_ */
    p->v[P_ARP_DUR]    = 5;      /* 80% */
}

int n434_patch_set(N434Patch *p, N434ParamId id, int raw)
{
    const N434ParamDesc *d = &n434_params[id];
    int clamped = 0;
    if (raw < d->min) { raw = d->min; clamped = 1; }
    if (raw > d->max) { raw = d->max; clamped = 1; }
    p->v[id] = (uint16_t)raw;
    return clamped;
}

#ifndef N434_FIRMWARE   /* display as text only on the computer (snprintf) */
int n434_param_display(N434ParamId id, int raw)
{
    const N434ParamDesc *d = &n434_params[id];
    int v = raw - d->ctr;
    if (d->scl > 1) v *= d->scl;
    return v;   /* for scl < 0 apply the divisor itself (see format) */
}

void n434_param_format(N434ParamId id, int raw, char *buf, size_t n)
{
    const N434ParamDesc *d = &n434_params[id];
    if (d->en) {
        int k = 0;
        while (d->en[k] && k < raw - d->min) k++;
        snprintf(buf, n, "%s", d->en[k] ? d->en[k] : "?");
        return;
    }
    /* Wave variations count from 1. */
    if ((id >= OSC1_SAW && id <= OSC1_NOISE) || (id >= OSC2_SAW && id <= OSC2_NOISE)) {
        snprintf(buf, n, "%d", raw + 1);
        return;
    }
    /* Styles and chords: 01..64. */
    if (id == P_ARP_STYLE || id == P_CHORD_FORM) {
        snprintf(buf, n, "%02d", raw + 1);
        return;
    }
    int v = n434_param_display(id, raw);
    if (d->scl < 0)
        snprintf(buf, n, "%d.%d", v / -d->scl, v % -d->scl);
    else if (d->ctr && d->ctr < 256)
        snprintf(buf, n, "%+d", v);
    else
        snprintf(buf, n, "%d", v);
}
#endif
