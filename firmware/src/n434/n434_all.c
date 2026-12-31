/*
 * n434_all.c - the sound engine in one go.
 *
 * The firmware compiles as one file (n434.c, which includes platform.c).
 * After platform.c, n434.c includes this file. N434_FIRMWARE makes sure that
 * <string.h>/<stdio.h> aren't needed: Dinghy's libc.c provides memset/memcpy.
 */
#ifndef N434_FIRMWARE
#define N434_FIRMWARE 1
#endif
#include "n434_params.c"
#include "n434_patch.c"
#include "n434_tables.c"
#include "n434_fx.c"
#include "n434_arp.c"
#include "n434_arp_data.c"
#include "n434_drums.c"
#include "n434_rhythm.c"
#include "n434_rhythm_data.c"
#include "n434_effects.c"
#include "n434_roll.c"
#include "n434_player.c"
#include "n434_presets.c"
