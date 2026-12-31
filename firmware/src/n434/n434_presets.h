/* n434_presets.h - the built-in sounds (001 and up). */
#ifndef N434_PRESETS_H
#define N434_PRESETS_H

#include "n434_patch.h"

#define N434_NPRESETS 160

typedef struct {
    const char *name;                  /* short: fits on one line of the screen */
    void (*setup)(N434Patch *p);
    int16_t tempo;                     /* BPM × 10 */
} N434Preset;

extern const N434Preset n434_presets[N434_NPRESETS];

int n434_preset_find(const char *name);                    /* number by name, -1 = not found */

/* Zet preset i in p. */
void n434_preset_load(int i, N434Patch *p);

#endif
