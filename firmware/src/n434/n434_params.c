/* n434_params.c - table with all settings (see n434_params.h). */
#include <stddef.h>
#include "n434_params.h"


/* Names of choices, short enough for a column on the screen. */
static const char *const n434_en_offon[]     = { "OFF", "ON", NULL };
static const char *const n434_en_solo[]      = { "SOLO", "POLY", NULL };
static const char *const n434_en_legato[]    = { "OFF", "ON", "RETRIGGER", NULL };
static const char *const n434_en_porta[]     = { "OFF", "LEGATO ONLY", "FULLTIME", NULL };
static const char *const n434_en_portatype[] = { "RATE", "TIME", NULL };
static const char *const n434_en_series[]    = { "SERIES", "PARALLEL", NULL };
static const char *const n434_en_oscsw[]     = { "OSC1", "OSC2", "DUAL", NULL };
static const char *const n434_en_oscmode[]   = { "NORMAL", "RING", "SYNC", NULL };
static const char *const n434_en_grid[]      = { "04_", "08_", "08L", "08H", "08t",
                                                 "16_", "16L", "16H", "16t", NULL };
static const char *const n434_en_motif[]     = { "UP.L", "UP.H", "UP._", "dn.L", "dn.H",
                                                 "dn._", "Ud.L", "Ud.H", "Ud._", "rn.L", NULL };
static const char *const n434_en_dur[]       = { "30%", "40%", "50%", "60%", "70%", "80%",
                                                 "90%", "100%", "120%", "FUL", "Ft1", "Ft2", NULL };
static const char *const n434_en_filter[]    = { "OFF", "LPF", "BPF", "HPF", "PEAK", NULL };
static const char *const n434_en_slope[]     = { "-12dB", "-24dB", NULL };
static const char *const n434_en_lfowave[]   = { "TRI", "SIN", "SAW-UP", "SQR", "TRP", "S&H", "RND", NULL };
static const char *const n434_en_beat[]      = { "8", "4", "2", "1", "1/2", "1/3", "1/4", NULL };
static const char *const n434_en_wave[]      = { "SAW", "SQR", "PLS", "PWM", "TRI", "SPECT", "NOISE", NULL };
static const char *const n434_en_sub[]       = { "OFF", "-OCT", "SUBSONIC", NULL };
static const char *const n434_en_insfx[]     = { "EQ", "FLt", "iSo", "AWh", "od", "dt1", "dt2", "CMP", "LMt", "PHr",
                                                 "rot", "Ch6", "Ctr", "WCh", "FLG", "SFL", "SF.S", "rnG", "LoF",
                                                 "Lon", "SLi", "SL.S", "trM", "tr.S", "APn", "AP.S", "PS",
                                                 "FPS", "dLy", "dL.S", "LdL", "Ld.S", "rdL", "rEv", "Grv", NULL };
static const char *const n434_en_rev[]       = { "r.ro", "r.SG", "r.HA", "dLy", "dL.S",
                                                 "LdL", "Ld.S", "PdL", "MdL", "Cho", NULL };

#define N434_DESC(ID, MIN, MAX, CTR, SCL, NAME, EN) \
    [ID] = { MIN, MAX, CTR, SCL, NAME, EN },
const N434ParamDesc n434_params[N434_NPARAMS] = { N434_PARAMS(N434_DESC) };
#undef N434_DESC
