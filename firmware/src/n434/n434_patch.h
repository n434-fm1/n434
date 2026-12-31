/* n434_patch.h - a sound (patch): one value per setting. */
#ifndef N434_PATCH_H
#define N434_PATCH_H

#include <stddef.h>
#include <stdint.h>
#include "n434_params.h"

typedef struct {
    uint16_t v[N434_NPARAMS];
} N434Patch;

void n434_patch_init(N434Patch *p);

/* Set a value with limits; returns 1 when it was limited. */
int  n434_patch_set(N434Patch *p, N434ParamId id, int raw);

/* Display value (raw - centre, scaled). Tempo gives BPM*10. */
int  n434_param_display(N434ParamId id, int raw);

/* Readable text, e.g. "LPF", "-12", "120.0". */
void n434_param_format(N434ParamId id, int raw, char *buf, size_t n);

#endif
