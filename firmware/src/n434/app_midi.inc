/* ---------------------------------------------------------------- MIDI controllers
 *
 * Received (and sent when you turn the knob), on the MIDI channel of SETTINGS:
 *   CC 5  Portamento Time        CC 71 Resonance            CC 80 LFO1 Amp Depth (64 = 0)
 *   CC 65 Portamento on/off      CC 72 Amp Env Release      CC 81 Filter Env Depth (64 = 0)
 *   CC 68 Legato on/off          CC 73 Amp Env Attack       CC 82 Filter Env Attack
 *   CC 70 Unison on/off          CC 74 Cutoff               CC 83 Filter Env Decay
 *                                CC 75 Amp Env Decay        CC 91 REV/DELAY Send
 *   CC 76 OSC2 Fine (64 = 0)     CC 78 OSC1 PWM Depth       CC 93 INS-FX Intensity
 *   CC 77 OSC1 Fine (64 = 0)                                CC 94 REV/DELAY Level
 *   RPN 0 (CC 101/100 = 0, then CC 6): Pitch Bend Range 0..24
 *   Bank select (CC 0 / 32) + program change: 0/0 = built-in sounds 001 and up (without bank select too),
 *   0/2 = built-in sounds 129 and up, 0/1 = USER places U001..U128. Other banks and empty numbers do nothing.
 * CC 1, 7, 64, 120, 123 and pitch bend are kit_midi.h's own.
 *
 * With MIDI = MULTI (TRACKS) this goes per track: channel 1 BASS, 2 CHORDS, 3 LEAD; CC 7 is then the volume on MIX.
 *
 * What comes in is noted first (that may be in the middle of drawing) and only applied in the main loop. */

static const struct { uint8_t cc; uint8_t kind; uint16_t id; } CCMAP[] = {   /* kind: 0 0..127, 1 on/off, 2 bipolar 1..127, 3 fine 14..114, 4 effect 32768+ */
    {5, 0, P_PORTA_TIME}, {65, 1, P_PORTA_SW}, {68, 1, P_LEGATO}, {70, 1, P_UNISON},
    {71, 0, P_RESO}, {72, 0, P_AENV_R}, {73, 0, P_AENV_A}, {74, 0, P_CUTOFF}, {75, 0, P_AENV_D},
    {76, 3, OSC2_FINE}, {77, 3, OSC1_FINE}, {78, 0, OSC1_PWMDEP},
    {80, 2, LFO1_D_AMP}, {81, 2, P_FENV_DEPTH}, {82, 0, P_FENV_A}, {83, 0, P_FENV_D},
    {91, 0, P_REV_SEND}, {93, 4, P_INS_INT}, {94, 4, P_REV_LEVEL},
};
#define NCCMAP (sizeof CCMAP / sizeof CCMAP[0])

/* per track (MULTI), otherwise only the first row: it is for the chosen track then */
static volatile uint32_t cc_pend[N434FX_PARTS][4];      /* bit per CC number: still to apply */
static volatile uint8_t cc_val[N434FX_PARTS][128];
static volatile int32_t pc_pend[N434FX_PARTS] = { -1, -1, -1 };
static struct { uint8_t bank_msb, bank_lsb, rpn_msb, rpn_lsb; } cc_st[N434FX_PARTS] = { { 0, 0, 127, 127 }, { 0, 0, 127, 127 }, { 0, 0, 127, 127 } };
static uint8_t cc_quiet;                                /* (a CC that came in doesn't go out again) */

static int32_t cc_row(void) { int32_t t = midi_multi ? ch_trk(midi_in_ch) : 0; return t < N434FX_PARTS ? t : -1; }   /* (DRUMS: no controllers) */
static void cc_in(uint32_t n, uint32_t v)
{
    int32_t t = cc_row();
    if (t < 0) return;
    n &= 127u;
    cc_val[t][n] = (uint8_t)v;
    cc_pend[t][n >> 5] |= 1u << (n & 31u);
}
static void pc_in(uint32_t n) { int32_t t = cc_row(); if (t >= 0) pc_pend[t] = (int32_t)(n & 127u); }
static int midi_ctl(int32_t kind, int32_t v)            /* MULTI: bend, mod wheel and CC 7 (= the volume on MIX) belong to the track of that channel */
{
    int32_t t;
    if (!midi_multi) return 0;
    t = ch_trk(midi_in_ch);
    if (t < 0) return 1;
    if (kind == 7) { trk_lev[t] = v; ev_put(EV_LEVEL, (uint32_t)t, (uint32_t)v); if (sec == S_TMIX || (sec == S_HOME && sec_page[S_HOME] == 3)) dirty |= D_COLS; }
    else if (t < N434FX_PARTS) { if (kind == 0) mt_bend[t] = v; else mt_mod[t] = v; }
    return 1;
}
static void pset_on(int32_t t, N434ParamId id, int32_t v)   /* a parameter of a track that may not be the chosen one */
{
    if (t == syn) { pset(id, v); return; }
    n434_patch_set(&parked[t].ui, id, v);
    ev_trk(t, EV_PARAM, id, parked[t].ui.v[id]);
    parked[t].edited = 1;
}

static int32_t cc_to_raw(uint32_t kind, uint32_t v, uint32_t id)
{
    switch (kind) {
    case 1: return v < 64u ? 0 : id == P_PORTA_SW ? 2 : 1;   /* (portamento: FULLTIME, legato: ON) */
    case 2: return v < 1u ? 1 : (int32_t)v;
    case 3: return 14 + (int32_t)(v * 100u + 63u) / 127;
    case 4: return 32768 + (int32_t)v;
    default: return (int32_t)v;
    }
}
static uint32_t raw_to_cc(uint32_t kind, int32_t r)
{
    int32_t v;
    switch (kind) {
    case 1: v = r ? 127 : 0; break;
    case 3: v = ((r - 14) * 127 + 50) / 100; break;
    case 4: v = r - 32768; break;
    default: v = r;
    }
    return v < 0 ? 0u : v > 127 ? 127u : (uint32_t)v;
}

/* pset() reports every change from the panel here: the CC goes out (USB) */
static void cc_out(uint32_t id, int32_t raw)
{
    uint32_t i;
    if (cc_quiet) return;
    for (i = 0; i < NCCMAP; i++)
        if (CCMAP[i].id == id) { midi_send(0xB0u | midi_out_ch(), CCMAP[i].cc, raw_to_cc(CCMAP[i].kind, raw)); return; }
}

static void midi_apply_trk(int32_t r, int32_t t)        /* row r of the controllers, for synth track t */
{
    uint32_t w, b, n, i;
    int32_t p = pc_pend[r];
    for (w = 0; w < 4u; w++) {
        uint32_t m = cc_pend[r][w];
        if (!m) continue;
        cc_pend[r][w] &= ~m;
        for (b = 0; b < 32u; b++) {
            uint32_t v;
            if (!(m >> b & 1u)) continue;
            n = w * 32u + b; v = cc_val[r][n];
            if (n == 0u) cc_st[r].bank_msb = (uint8_t)v;
            else if (n == 32u) cc_st[r].bank_lsb = (uint8_t)v;
            else if (n == 101u) cc_st[r].rpn_msb = (uint8_t)v;
            else if (n == 100u) cc_st[r].rpn_lsb = (uint8_t)v;
            else if (n == 6u) {
                if (cc_st[r].rpn_msb == 0u && cc_st[r].rpn_lsb == 0u) { cc_quiet = 1; pset_on(t, P_BEND_RANGE, v > 24u ? 24 : (int32_t)v); cc_quiet = 0; }
            } else
                for (i = 0; i < NCCMAP; i++)
                    if (CCMAP[i].cc == n) {
                        cc_quiet = 1; pset_on(t, (N434ParamId)CCMAP[i].id, cc_to_raw(CCMAP[i].kind, v, CCMAP[i].id)); cc_quiet = 0;
                        if (CCMAP[i].kind == 1) dirty |= D_FOOT;
                        dirty |= D_COLS;
                        break;
                    }
        }
    }
    if (p >= 0) {
        pc_pend[r] = -1;
        if (cc_st[r].bank_msb == 0u && cc_st[r].bank_lsb == 1u) p = p < NUSER ? p + NPRE : -1;
        else if (cc_st[r].bank_msb == 0u && cc_st[r].bank_lsb == 2u) p = p + 128 < NPRE ? p + 128 : -1;
        else if (cc_st[r].bank_msb || cc_st[r].bank_lsb || p >= NPRE) p = -1;
        if (p >= 0 && p < NSLOTS) {
            int32_t was_trk = trk, was_syn = syn;
            if (rc_on && t != syn) return;                      /* (while recording the track stays) */
            trk_set(t);
            load_slot(p); hold = 0; ev_trk(syn, EV_HOLD, 0, 0); title_msg[0] = 0; dirty = D_ALL;
            trk_set(was_syn); trk_set(was_trk);
        }
    }
}
static void midi_apply(void)                            /* main loop, after midi_poll(0) */
{
    int32_t k;
    if (!midi_multi) midi_apply_trk(0, syn);
    else for (k = 0; k < N434FX_PARTS; k++) midi_apply_trk(k, k);
}

/* ---------------------------------------------------------------- CLOCK = OUT: the FM-1 gives the MIDI clock (24 a quarter)
 * Counted by the sound (isr_frames), so the tempo is exact; the tick itself can shift a few ms (main loop).
 * START (FA) when the rhythm begins, STOP (FC) when it stops. */
static void clock_out_poll(void)
{
    static uint32_t last_f, acc, was_run;
    uint32_t f = isr_frames, d = f - last_f, n = 0;
    last_f = f;
    if (!clock_out) { was_run = rhy_run; return; }
    if (rhy_run && !was_run) { midi_send(0xFA, 0, 0); acc = 26460000u; }   /* (START, and the first tick at once) */
    if (!rhy_run && was_run) midi_send(0xFC, 0, 0);
    was_run = rhy_run;
    if (d > 44100u) d = 44100u;
    acc += d * ui.v[P_TEMPO] * 24u;                       /* frames x BPM*10 x 24 / (60 x 10 x 44100) */
    while (acc >= 26460000u && n < 8u) { acc -= 26460000u; midi_send(0xF8, 0, 0); n++; }
}
