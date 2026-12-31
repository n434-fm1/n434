/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - colours, 7-segment digits, start screen, pages, drawing, grid.
 * Part of n434.c (included there in its place; doesn't compile on its own). */
/* ---- the colours */
#define K_PANEL  RGB(236, 233, 224)     /* off-white panel */
#define K_PANEL2 RGB(218, 214, 202)     /* bottom bar */
#define K_LINE   RGB(206, 201, 188)     /* dividing lines */
#define K_BLUE   RGB(38, 84, 164)       /* the blue areas */
#define K_RED    RGB(212, 30, 36)       /* red titles and lights */
#define K_LEDOFF RGB(206, 190, 184)
#define K_INK    RGB(36, 38, 46)        /* text */
#define K_SLOT   RGB(70, 70, 76)        /* slider slot */
#define K_TICK   RGB(160, 156, 146)     /* ticks and dots, never text: too light to read */
#define K_DIM    RGB(124, 68, 20)       /* rust: text that is not chosen, off or empty */
#define K_SEL    RGB(238, 212, 172)     /* the field behind the chosen row or cell */
#define K_CAP    RGB(242, 234, 206)     /* cream slider cap */
#define K_DISP   RGB(20, 16, 16)        /* display */
#define K_SEG    RGB(255, 44, 28)       /* red 7-segment */
#define K_SEGOFF RGB(42, 18, 16)
#define K_DTXT   RGB(240, 236, 226)
#define K_DDIM   RGB(196, 188, 178)
#define K_ORANGE RGB(160, 72, 0)

/* text on a coloured background; sty: 1 bold, 2 slanted */
static void ut(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t fg, uint16_t bg, int sty)
{
    uint16_t ramp[16];
    int32_t a, fr = fg >> 11, fgc = (fg >> 5) & 63, fb = fg & 31, br = bg >> 11, bgc = (bg >> 5) & 63, bb = bg & 31;
    for (a = 0; a < 16; a++)
        ramp[a] = (uint16_t)(((br + (fr - br) * a / 15) << 11) | ((bgc + (fgc - bgc) * a / 15) << 5) | (bb + (fb - bb) * a / 15));
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++) {
            int32_t sh = (sty & 2) ? (int32_t)(f->h - 1u - gy) / 4 : 0;
            for (gx = 0; gx < w; gx++) {
                uint32_t v = gd[gy * bpr + gx / 2u];
                v = (gx & 1u) ? (v & 15u) : (v >> 4);
                if (!v) continue;
                cv_pset(x - f->pad + (int32_t)gx + sh, y + (int32_t)gy, ramp[v]);
                if ((sty & 1) && v >= 8u) cv_pset(x - f->pad + (int32_t)gx + sh + 1, y + (int32_t)gy, ramp[v]);
            }
        }
        x += f->adv[gi];
    }
}
static void ut_c(int32_t cx, int32_t y, const char *s, uint16_t fg, uint16_t bg, int sty)   /* gecentreerd */
{
    ut(cx - text_w(&FONT_S, s) / 2, y, &FONT_S, s, fg, bg, sty);
}

/* ---- 7-segment digit */
static uint8_t seg_bits(char c)                         /* bit 0..6 = a b c d e f g */
{
    static const uint8_t D[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
    if (c >= '0' && c <= '9') return D[c - '0'];
    switch (c) {
    case 'A': return 0x77; case 'b': return 0x7C; case 'C': return 0x39; case 'd': return 0x5E;
    case 'E': return 0x79; case 'F': return 0x71; case 'P': return 0x73; case '-': return 0x40;
    case 'H': return 0x76; case 't': return 0x78; case 'n': return 0x54; case 'U': return 0x3E;
    default: return 0;
    }
}
static void seg_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, int32_t ybot)   /* slanted: shifted per row */
{
    int32_t r;
    for (r = y; r < y + h; r++) cv_rect(x + (ybot - r) / 6, r, w, 1, c);
}
static void seg_digit(int32_t x, int32_t y, char c)     /* 20 x 34, slightly slanted */
{
    const int32_t w = 20, h = 34, t = 4, m = h / 2, yb = y + h;
    uint8_t b = seg_bits(c);
    int32_t k;
    for (k = 0; k < 7; k++) {
        uint16_t col = (b >> k & 1u) ? K_SEG : K_SEGOFF;
        switch (k) {
        case 0: seg_rect(x + t, y, w - 2 * t, t, col, yb); break;                       /* a */
        case 1: seg_rect(x + w - t, y + t + 1, t, m - t - 2, col, yb); break;           /* b */
        case 2: seg_rect(x + w - t, y + m + 1, t, m - t - 2, col, yb); break;           /* c */
        case 3: seg_rect(x + t, y + h - t, w - 2 * t, t, col, yb); break;               /* d */
        case 4: seg_rect(x, y + m + 1, t, m - t - 2, col, yb); break;                   /* e */
        case 5: seg_rect(x, y + t + 1, t, m - t - 2, col, yb); break;                   /* f */
        default: seg_rect(x + t, y + m - t / 2, w - 2 * t, t, col, yb); break;          /* g */
        }
    }
}

/* ---- the start screen */
static void ut2(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t fg, uint16_t bg)   /* 2× bold slanted */
{
    uint16_t ramp[16];
    int32_t a, fr = fg >> 11, fgc = (fg >> 5) & 63, fb = fg & 31, br = bg >> 11, bgc = (bg >> 5) & 63, bb = bg & 31;
    for (a = 0; a < 16; a++)
        ramp[a] = (uint16_t)(((br + (fr - br) * a / 15) << 11) | ((bgc + (fgc - bgc) * a / 15) << 5) | (bb + (fb - bb) * a / 15));
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++) {
            int32_t sh = (int32_t)(f->h - 1u - gy) / 3;              /* schuin */
            for (gx = 0; gx < w; gx++) {
                uint32_t v = gd[gy * bpr + gx / 2u];
                v = (gx & 1u) ? (v & 15u) : (v >> 4);
                if (v) cv_rect(x + 2 * ((int32_t)gx - f->pad) + sh, y + 2 * (int32_t)gy, v >= 6u ? 4 : 2, v >= 8u ? 3 : 2, ramp[v]);   /* extra bold */
            }
        }
        x += 2 * f->adv[gi];
    }
}
static void draw_splash_strip(int32_t y0)                  /* one strip, 64 high (the size of the canvas) */
{
    static const char D[3] = { '4', '3', '4' };
    int32_t k;
    {
        cv_begin(240, 64, K_PANEL);
        cv_oy = -y0;
        cv_rect(0, 10, 240, 5, K_BLUE);
        cv_rect(0, 17, 240, 2, K_RED);
        ut2(120 - text_w(&FONT_L, "N434") - 4, 28, &FONT_L, "N434", K_INK, K_PANEL);
        cv_rect(36, 102, 168, 54, K_DISP);
        for (k = 0; k < 4; k++) seg_digit(56 + k * 33, 112, k ? D[k - 1] : 'n');
        ut(120 - text_w(&FONT_L, "SYNTHESIZER") / 2, 164, &FONT_L, "SYNTHESIZER", K_RED, K_PANEL, 3);
        ut_c(120, 204, "v" N434_VER, K_BLUE, K_PANEL, 1);
        cv_oy = 0;
        cv_blit(0, (uint32_t)y0);
    }
}
static void draw_blocks(const uint16_t *px, int32_t n)   /* a picture of n x n blocks */
{
    int32_t i, j, bs = 240 / n;
    for (j = 0; j < n; j++) for (i = 0; i < n; i++)
        lcd_fill((uint32_t)(i * bs), (uint32_t)(j * bs), (uint32_t)bs, (uint32_t)bs, px[j * n + i]);
}
static void intro_caption(const char *w, int32_t align, const uint16_t *px, int32_t n)   /* caption at the bottom over that picture: 0 centre, -1 left, 1 right */
{
    int32_t i, j, x, tw = text_w(&FONT_L, w) * 2, bs = 240 / n;
    cv_begin(240, 64, 0);
    cv_oy = -176;
    for (j = 176 / bs; j < n; j++) for (i = 0; i < n; i++) cv_rect(i * bs, j * bs, bs, bs, px[j * n + i]);
    x = align < 0 ? 10 : align > 0 ? 230 - tw : 120 - tw / 2;
    ut2(x + 3, 183, &FONT_L, w, RGB(0, 0, 0), RGB(0, 0, 0));          /* shadow: readable on any block */
    ut2(x, 180, &FONT_L, w, RGB(255, 255, 255), RGB(40, 20, 50));
    cv_oy = 0;
    cv_blit(0, 176);
}
static int intro_wait(uint32_t t0, uint32_t ms)           /* wait until t0 + ms; 1 = skipped with a key or button */
{
    uint32_t r;
    while (fm1_ms - t0 < ms) {
        platform_poll();
        if (fm1_in.notes || fm1_input_edges(&r)) return 1;
    }
    return 0;
}

/* ---- the pages: up to 3 pages of 4 parameters per section (KNOB 1..4) */
enum { SP_NONE = -1, SP_VAR1 = -2, SP_VAR2 = -3, SP_VOICES = -4, SP_VEL = -5, SP_LIGHT = -6,
       SP_RSET = -7, SP_RSTYLE = -8, SP_RGRID = -9, SP_RLEVEL = -10, SP_RKEYS = -11,
       SP_TTUNE = -12, SP_TDECAY = -13, SP_TTONE = -14, SP_TLEVEL = -15, SP_TPAN = -16,
       SP_CLOCK = -17, SP_RCPART = -18, SP_RCMODE = -19, SP_RCLEN = -20,
       SP_GINST = -22, SP_GVEL = -23, SP_GPAGE = -24, SP_GLEN = -25,
       SP_TRANS = -26, SP_SWING = -27, SP_MOTION = -28, SP_SLINE = -29, SP_SPATT = -30, SP_SMODE = -31, SP_STIMES = -32, SP_SCALE = -33,
       SP_MIX0 = -36, SP_MIX3 = -39,                      /* MIX: the volume per track (KNOB 1-4) */
       SP_SEND0 = -44, SP_SEND2 = -46, SP_FXTRK = -47, SP_MIDI = -48, SP_SETUP = -49, SP_SLOAD = -50,
       SP_LNOTE = -51, SP_LLEN = -52, SP_LVEL = -53, SP_LBAR = -54, SP_LBARS = -55, SP_LON = -56, SP_LCLR = -57, SP_LCOPY = -58,   /* ROLL */
       SP_CFROM = -59, SP_CTO = -60, SP_CCOPY = -61, SP_ELCOPY = -62, SP_ELDEL = -63, SP_EEND = -64,
       SP_TLINE = -65, SP_TSET = -66, SP_TMOVE = -67, SP_TDEL = -68,   /* SET LIST */
       SP_SOUND = -69, SP_KIT = -70, SP_NEXT = -71,   /* LIVE */
       SP_FEEL = -72, SP_AMOUNT = -73, SP_LATE = -74, SP_HUMAN = -75,   /* GROOVE */
       SP_LCUT = -76, SP_LRESO = -77, SP_THROW = -78 };   /* LIVE FX */   /* COPY PATTERN, SONG EDIT */
enum { PG_PERFORM, PG_PADS, PG_GROOVE };       /* the pages of PERFORM (GLO twice, then SELECT) */
typedef struct { const char *title; int16_t p[4]; const char *lab[4]; } UiPage;
typedef struct { uint8_t first, count; } UiSec;

#define PG_OSC(N, V) \
    { "OSC " #N,       { OSC##N##_WAVE, V, OSC##N##_PWMDEP, OSC##N##_SUB }, { "WAVE", "VAR", "PWM", "SUB" } }, \
    { "OSC " #N " PITCH", { OSC##N##_OCTAVE, OSC##N##_COARSE, OSC##N##_FINE, OSC##N##_PENVDEP }, { "OCTAVE", "COARSE", "FINE", "P.ENV" } }
#define PG_LFO(N) \
    { "LFO " #N,       { LFO##N##_WAVE, LFO##N##_RATE, LFO##N##_FADE, LFO##N##_KEYSYNC }, { "WAVE", "RATE", "FADE", "KEY" } }, \
    { "LFO " #N " DEPTH", { LFO##N##_D_OSC1, LFO##N##_D_OSC2, LFO##N##_D_FILT, LFO##N##_D_AMP }, { "OSC 1", "OSC 2", "FILTER", "AMP" } }, \
    { "LFO " #N " SYNC", { LFO##N##_SW, LFO##N##_BPMSYNC, LFO##N##_BEAT, LFO##N##_D_PAN }, { "ON", "BPM", "BEAT", "PAN" } }

static const UiPage PAGES[] = {
    /* 0 HOME */
    { "HOME",          { P_CUTOFF, P_RESO, P_FENV_DEPTH, P_AENV_R }, { "CUTOFF", "RESO", "F.ENV", "RELEASE" } },
    /* 1-2 SEND and TRACKS (SAVE stores a SETUP there) */
    { "SEND",          { SP_SEND0, SP_SEND0 - 1, SP_SEND2, SP_NONE }, { "BASS", "CHORDS", "LEAD", "" } },
    { "TRACKS",        { SP_FXTRK, SP_MIDI, SP_SETUP, SP_SLOAD }, { "FX TRK", "MIDI", "SETUP", "LOAD >" } },
    /* 3 MIX: the volume of each track. Fourth page of HOME (the keys just play), and as long as you hold SEL from
     * any page (then MUTE is on the first four lower keys) */
    { "MIX", { SP_MIX0, SP_MIX0 - 1, SP_MIX0 - 2, SP_MIX3 }, { "BASS", "CHORDS", "LEAD", "DRUMS" } },
    /* 4-5 OSC 1, 6-7 OSC 2 */
    PG_OSC(1, SP_VAR1), PG_OSC(2, SP_VAR2),
    /* 8-9 OSC MIX */
    { "OSC MIX",       { P_OSC_SW, P_OSC_BAL, P_OSC_MODE, P_ANALOGFEEL }, { "OSC", "BALANCE", "MODE", "ANALOG" } },
    { "PITCH ENV",     { P_PENV_A, P_PENV_D, OSC1_PENVDEP, OSC2_PENVDEP }, { "ATTACK", "DECAY", "OSC 1", "OSC 2" } },
    /* 10-12 FILTER */
    { "FILTER",        { P_CUTOFF, P_RESO, P_FENV_DEPTH, P_CUT_KF }, { "CUTOFF", "RESO", "ENV", "KEYFLW" } },
    { "FILTER ENV",    { P_FENV_A, P_FENV_D, P_FENV_S, P_FENV_R }, { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" } },
    { "FILTER TYPE",   { P_FLT_TYPE, P_FLT_SLOPE, P_CUT_VEL, P_FENV_AVEL }, { "TYPE", "SLOPE", "VELO", "A.VELO" } },
    /* 13-14 AMP */
    { "AMP ENV",       { P_AENV_A, P_AENV_D, P_AENV_S, P_AENV_R }, { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" } },
    { "AMP",           { P_LEVEL, P_AMP_VEL, P_AENV_AVEL, P_AENV_KF }, { "LEVEL", "VELO", "A.VELO", "KEYFLW" } },
    /* 15-17 LFO 1, 18-20 LFO 2 */
    PG_LFO(1), PG_LFO(2),
    /* 21-22 ARPEGGIO */
    { "ARPEGGIO",      { P_ARP_STYLE, P_ARP_GRID, P_ARP_MOTIF, P_ARP_DUR }, { "STYLE", "GRID", "MOTIF", "DUR" } },
    { "ARP + CHORD",   { P_ARP_OCT, P_TEMPO, P_CHORD_SW, P_CHORD_FORM }, { "RANGE", "TEMPO", "CHORD", "FORM" } },
    /* 23-25 GLO */
    { "SOLO + GLIDE",  { P_SOLO, P_LEGATO, P_PORTA_SW, P_PORTA_TIME }, { "SOLO", "LEGATO", "GLIDE", "TIME" } },
    { "PAN + BEND",    { P_PAN, P_PORTA_TYPE, P_BEND_RANGE, P_UNISON }, { "PAN", "G.TYPE", "BEND", "UNISON" } },
    { "SETTINGS",      { SP_VOICES, SP_VEL, SP_LIGHT, SP_CLOCK }, { "VOICES", "VELO", "LIGHT", "CLOCK" } },
    /* 26-29 RHYTHM (the drum part) */
    { "RHYTHM",        { SP_RSET, SP_RSTYLE, SP_RGRID, SP_RLEVEL }, { "SET", "STYLE", "GRID", "LEVEL" } },
    { "RHYTHM 2",      { SP_RKEYS, SP_NONE, SP_NONE, SP_NONE }, { "KEY", "", "", "" } },
    { "TONE",          { SP_TTUNE, SP_TDECAY, SP_TTONE, SP_TLEVEL }, { "TUNE", "DECAY", "TONE", "LEVEL" } },
    { "TONE 2",        { SP_TPAN, SP_NONE, SP_NONE, SP_NONE }, { "PAN", "", "", "" } },
    /* 30-33 EFFECTS (the names under INS-FX knobs depend on the type: see col_label) */
    { "INS-FX",        { P_INSFX_SW, P_INS_TYPE, P_INS_INT, P_INS_COLOR }, { "ON", "TYPE", "INTENS", "COLOR" } },
    { "INS-FX 2",      { P_INS_RATE, P_INS_LEVEL, P_INS_SERIES, SP_NONE }, { "RATE", "LEVEL", "ROUTE", "" } },
    { "REV/DELAY",     { P_REV_SW, P_REV_TYPE, P_REV_LEVEL, P_REV_SEND }, { "ON", "TYPE", "LEVEL", "SEND" } },
    { "REV/DELAY 2",   { P_REV_TIME, P_REV_FBK, P_REV_LR, P_REV_HF }, { "TIME", "FBK", "L-R", "HF" } },
    /* 34 RECORD: record your own rhythm and arpeggio patterns (REC starts/stops, SAVE stores) */
    { "RECORD",        { SP_RCPART, SP_RCMODE, SP_RCLEN, SP_NONE }, { "PART", "MODE", "LENGTH", "" } },
    /* 35 GRID: the rhythm pattern as a grid; lower keys = steps 1-16 (see draw_grid) */
    { "GRID",          { SP_GINST, SP_GVEL, SP_GPAGE, SP_GLEN }, { "INST", "VELO", "STEPS", "LENGTH" } },
    /* 36 GRID ARP: the same grid for the arpeggio style of the sound (SELECT switches) */
    { "GRID ARP",      { SP_GINST, SP_GVEL, SP_GPAGE, SP_GLEN }, { "NOTE", "VELO", "STEPS", "LENGTH" } },
    /* 37 PERFORM: playing live */
    { "PERFORM",       { SP_TRANS, SP_SWING, SP_MOTION, SP_SCALE }, { "TRANSP", "SWING", "MOTION", "SCALE" } },
    /* 38 PADS: the upper keys are live buttons (see draw_pads), the lower ones play the sound */
    { "PADS",          { SP_NONE, SP_NONE, SP_NONE, SP_NONE }, { "", "", "", "" } },
    /* 39 GROOVE: the notes a bit off the grid; LATE is for the chosen track */
    { "GROOVE",        { SP_FEEL, SP_AMOUNT, SP_LATE, SP_HUMAN }, { "FEEL", "AMOUNT", "LATE", "HUMAN" } },
    /* 40-42 ROLL: the pattern of a synth track (app_roll.inc) */
    { "ROLL",          { SP_LNOTE, SP_LLEN, SP_LVEL, SP_LBAR }, { "NOTE", "LEN", "VELO", "BAR" } },
    { "PATTERN",       { SP_LBARS, SP_LON, SP_LCLR, SP_LCOPY }, { "BARS", "PLAY", "CLEAR >", "COPY >" } },
    { "COPY PATTERN",  { SP_CFROM, SP_CTO, SP_CCOPY, SP_NONE }, { "FROM", "TO", "COPY >", "" } },
    /* 43 RECORD with PART = ROLL: play into the pattern of the chosen track */
    { "RECORD ROLL",   { SP_RCPART, SP_LBARS, SP_LCLR, SP_NONE }, { "PART", "BARS", "CLEAR >", "" } },
    /* 44-45 SONG: the song as a list of lines (app_song.inc) */
    { "SONG",          { SP_SLINE, SP_SPATT, SP_SMODE, SP_STIMES }, { "LINE", "PATT", "MODE", "TIMES" } },
    { "SONG EDIT",     { SP_SLINE, SP_ELCOPY, SP_ELDEL, SP_EEND }, { "LINE", "COPY >", "DEL >", "END" } },
    /* 46 SET LIST: the order of the SETUPs for LIVE (app_live.inc) */
    { "SET LIST",      { SP_TLINE, SP_TSET, SP_TMOVE, SP_TDEL }, { "LINE", "SETUP", "MOVE", "DEL >" } },
    /* 47-48 LIVE, on a synth track and on DRUMS; 49 LIVE FX */
    { "LIVE",          { P_CUTOFF, P_RESO, SP_SOUND, SP_NEXT }, { "CUTOFF", "RESO", "SOUND", "NEXT >" } },
    { "LIVE",          { SP_RLEVEL, SP_NONE, SP_KIT, SP_NEXT }, { "LEVEL", "", "KIT", "NEXT >" } },
    { "LIVE FX",       { SP_LCUT, SP_LRESO, SP_THROW, SP_NEXT }, { "FILTER", "RESO", "THROW >", "NEXT >" } },
};
enum { S_HOME, S_OSC1, S_OSC2, S_MIX, S_FILTER, S_AMP, S_LFO1, S_LFO2, S_ARP, S_COMMON, S_RHY, S_FX, S_REC, S_GRID, S_PERF, S_TMIX, S_ROLL, S_SONG, S_LIVE, NSECS };
static const UiSec SECS[NSECS] = { {0,4}, {4,2}, {6,2}, {8,2}, {10,3}, {13,2}, {15,3}, {18,3}, {21,2}, {23,3}, {26,4}, {30,4}, {34,1}, {35,2}, {37,3}, {3,1}, {40,3}, {44,3}, {47,2} };
/* which button picks which sections (press again = the next section of that button) */
static const uint8_t GRP_EDIT[] = { S_OSC1, S_OSC2, S_MIX }, GRP_ENV[] = { S_FILTER, S_AMP },
                     GRP_LFO[] = { S_LFO1, S_LFO2 }, GRP_SEQ[] = { S_ROLL, S_REC, S_SONG, S_RHY, S_GRID }, GRP_SEQ_D[] = { S_GRID, S_REC, S_SONG, S_RHY }, GRP_GLO[] = { S_PERF, S_COMMON },
                     GRP_FX[] = { S_FX };

static int32_t sec = S_HOME, sec_page[NSECS], active = -1, meet = 0;
static int home_drums(void) { return trk == TRK_DRUMS && sec == S_HOME && sec_page[S_HOME] == 0; }   /* DRUMS: HOME shows the rhythm */
static int rhy_page(void) { return sec == S_RHY || home_drums(); }
static int32_t sec_count(void) { return trk == TRK_DRUMS && (sec == S_GRID || sec == S_COMMON) ? 1 : SECS[sec].count; }   /* DRUMS: no GRID ARP, of GLO only SETTINGS */
#define PG_RECROLL 43
static const UiPage *cur_page(void) { return &PAGES[sec == S_REC && rc_part == 2 ? PG_RECROLL : home_drums() ? SECS[S_RHY].first : sec == S_LIVE ? SECS[S_LIVE].first + (sec_page[S_LIVE] ? 2 : trk == TRK_DRUMS) : SECS[sec].first + sec_page[sec]]; }
static int32_t g_part(void);
static int32_t g_sel(void);
static void roll_title(char *t);
static int roll_copyable(void);
static void song_title(char *t);
static void live_title(char *t);
static int32_t cp_from, cp_to;                          /* COPY PATTERN */
static int cp_sync(void);
static int32_t r_pat[N434FX_PARTS];                     /* ROLL: the pattern on screen per track, 0..15 = A..P */
static int32_t r_bar;                                   /* ROLL: the bar on screen */
static char *grid_label(char *p, int32_t note);
static const N434ArpStyle *grid_style(void);

/* the variation goes with the chosen waveform */
static int32_t var_param(int osc)
{
    static const int16_t V1[7] = { OSC1_SAW, OSC1_SQR, OSC1_PLS, -1, OSC1_TRI, OSC1_SPECT, OSC1_NOISE };
    static const int16_t V2[7] = { OSC2_SAW, OSC2_SQR, OSC2_PLS, -1, OSC2_TRI, OSC2_SPECT, OSC2_NOISE };
    uint32_t w = ui.v[osc == 1 ? OSC1_WAVE : OSC2_WAVE];
    return w < 7u ? (osc == 1 ? V1[w] : V2[w]) : -1;
}
static int32_t real_param(int32_t id)                   /* SP_VAR -> the real parameter, or -1 */
{
    if (id == SP_VAR1) return var_param(1);
    if (id == SP_VAR2) return var_param(2);
    return id;
}

static int en_count(const char *const *en) { int n = 0; while (en && en[n]) n++; return n; }
static const char *en_short(const char *s)              /* short names for a narrow column */
{
    static const char *const L[][2] = {
        { "LEGATO ONLY", "LEG" }, { "FULLTIME", "FULL" }, { "RETRIGGER", "RETR" }, { "SUBSONIC", "SUBS" },
        { "PARALLEL", "PARA" }, { "SERIES", "SER" }, { "NORMAL", "NORM" }, { "SAW-UP", "SAW" },
        { "SPECT", "SPC" }, { "NOISE", "NOI" }, { "-12dB", "-12" }, { "-24dB", "-24" },
    };
    uint32_t i;
    for (i = 0; i < sizeof L / sizeof L[0]; i++) {
        const char *a = L[i][0], *b = s;
        while (*a && *a == *b) { a++; b++; }
        if (!*a && !*b) return L[i][1];
    }
    return s;
}

/* list of choices for an SP parameter (0: no list) */
static int sp_list(int32_t id, const char *const **names, int *sel)
{
    static const char *const SETN[NSET] = { "K1", "K2", "K3", "K4", "SU" }, *const ONOFF[2] = { "OFF", "ON" };
    if (id == SP_FXTRK) { static const char *const F[3] = { "BASS", "CHRD", "LEAD" }; *names = F; *sel = fx_trk; return 3; }
    if (id == SP_MIDI) { static const char *const M[2] = { "SEL", "MULTI" }; *names = M; *sel = midi_multi; return 2; }
    if (sec == S_REC && pl.rec.mode == REC_STEP && id <= SP_RCPART && id >= SP_RCLEN) return 0;   /* (step: the columns show buttons) */
    if (id == SP_RSET) { *names = SETN; *sel = rset; return su_set >= 0 ? NSET : 4; }
    if (id == SP_RKEYS) { *names = ONOFF; *sel = rkeys; return 2; }
    if (id == SP_CLOCK) { static const char *const C[3] = { "INT", "MIDI", "OUT" }; *names = C; *sel = clock_out ? 2 : (int)clock_midi; return 3; }
    if (id == SP_FEEL) { static const char *const F[N434_NFEEL] = { "OFF", "LAID", "LAZY", "STUM" }; *names = F; *sel = groove.feel; return N434_NFEEL; }
    if (id == SP_MOTION) { static const char *const M[4] = { "OFF", "PLAY", "REC", "CLR" }; *names = M; *sel = (int)motion; return 4; }
    if (id == SP_LBARS) { static const char *const B[3] = { "1", "2", "4" }; *names = B; *sel = ROLL_ED(syn)->bars / 2; return 3; }
    if (id == SP_LON) { *names = ONOFF; *sel = ROLL_ED(syn)->on; return 2; }
    if (id == SP_RCPART) { static const char *const P[3] = { "RHY", "ARP", "ROLL" }; *names = P; *sel = rc_part; return trk == TRK_DRUMS ? 1 : 3; }   /* (DRUMS: a rhythm is all there is to record) */
    if (id == SP_RCMODE) { static const char *const M[2] = { "REAL", "STEP" }; *names = M; *sel = rc_mode; return 2; }
    return 0;
}
static const char *const GRID_N[9] = { "04_", "08_", "08L", "08H", "08t", "16_", "16L", "16H", "16t" };
static N434DrumTone *cur_tone(void) { return &ui_sets[rset].tone[rtone]; }

/* INS-FX: names, settings and display per type come from n434_effects.c */
static int ins_knob(int32_t rid) { return rid == P_INS_INT ? 0 : rid == P_INS_COLOR ? 1 : rid == P_INS_RATE ? 2 : rid == P_INS_LEVEL ? 3 : -1; }
static int rev_kind(void)                              /* 0 reverb, 1 delay (ms), 2 delay (note), 3 chorus/mod delay */
{
    uint32_t t = ui.v[P_REV_TYPE];
    return t <= 2u ? 0 : t == 4u || t == 6u ? 2 : t >= 8u ? 3 : 1;
}
static const char *col_label(const UiPage *pg, int32_t k)
{
    if (sec == S_REC && pl.rec.mode == REC_STEP) { static const char *const L[4] = { "TIE", "REST", "TOP", "BACK" }; return L[k]; }
    int32_t id = pg->p[k];
    if (ins_knob(id) >= 0) return n434_insfx_label((int)ui.v[P_INS_TYPE], ins_knob(id));
    if (id == P_REV_FBK && rev_kind() == 0) return "";
    if (id == P_REV_LR) return rev_kind() == 0 ? "" : rev_kind() == 3 ? "DEPTH" : "L-R";
    if (id == P_REV_HF) return rev_kind() == 3 ? "RATE" : "HF";
    return pg->lab[k];
}

/* the SETUPs (app_setup.inc): which are stored, and with which sounds */
#define NLOAD (NSETUP + 4u)                            /* what can be loaded: the SETUPs, then the demos in the firmware itself */
static int32_t su_no;                                   /* TRACKS: the chosen SETUP */
static uint32_t su_used, su_newer;                      /* bit per SETUP: there is one; there is one that only a newer N434 can read */
static char *su_label(char *p, int32_t n);

/* value as text, and the position 0..1000 for the slider (bip: the middle is zero) */
static void val_text(int32_t id, char *s, int32_t *pos, int *bip)
{
    *bip = 0; *pos = 0; s[0] = 0;
    if (id == SP_SCALE) { static const char *const SN[SC_N] = { "OFF", "MAJOR", "MINOR", "DORIAN", "PHRYG", "LYDIAN", "MIXO", "PENTA", "m.PENT", "BLUES", "HARM", "COLNDI" };
                          put(s, SN[scale]); *pos = scale * 1000 / (SC_N - 1); return; }
    if (id <= SP_MIX0 && id >= SP_MIX3) { int32_t v = trk_lev[SP_MIX0 - id]; if (trk_mute[SP_MIX0 - id]) put(s, "MUTE"); else put_u(s, (uint32_t)v); *pos = v * 1000 / 127; return; }
    if (id <= SP_SEND0 && id >= SP_SEND2) { int32_t v = trk_send[SP_SEND0 - id]; if (v < 0) put(s, "AUTO"); else put_u(s, (uint32_t)v); *pos = v < 0 ? 0 : v * 1000 / 127; return; }
    if (id == SP_SETUP) { if (su_no >= (int32_t)NSETUP) put_u(put(s, "DEMO"), (uint32_t)su_no + 1u - NSETUP); else put_u(s, (uint32_t)su_no + 1u); *pos = su_no * 1000 / ((int32_t)NLOAD - 1); return; }
    if (id == SP_SLOAD) { put(s, su_newer >> su_no & 1u ? "-" : su_used >> su_no & 1u ? "READY" : "NEW"); *pos = 0; return; }
    if (id == SP_LCLR) { int32_t n = ROLL_ED(syn)->n; if (n) put_u(s, (uint32_t)n); else put(s, "EMPTY"); *pos = n * 1000 / N434_ROLL_NOTES; return; }   /* (so many notes) */
    if (id == SP_VOICES) { put_u(s, (uint32_t)nvoices); *pos = (nvoices - 1) * 1000 / (N434FX_MAX_VOICES - 1); return; }
    if (id == SP_VEL) { put_u(s, (uint32_t)velocity); *pos = (velocity - 1) * 1000 / 126; return; }
    if (id == SP_LIGHT) { static const char *const L[4] = { "OFF", "DIM", "MID", "BRIGHT" }; put(s, L[light]); *pos = light * 1000 / 3; return; }
    if (id == SP_RSTYLE) { put_rhy(s, rstyle); *pos = rstyle * 1000 / (N434_NRHY - 1); return; }
    if (id == SP_RGRID) { put(s, GRID_N[rgrid]); *pos = rgrid * 1000 / 8; return; }
    if (id == SP_CFROM || id == SP_CTO) {               /* the letter; a pattern without notes in brackets, as on SONG */
        int32_t v; char *q = s;
        cp_sync(); v = id == SP_CFROM ? cp_from : cp_to;
        if (pl.part[syn].pat[v].n) *q++ = (char)('A' + v); else { *q++ = '('; *q++ = (char)('A' + v); *q++ = ')'; }
        *q = 0; *pos = v * 1000 / (N434_NPAT - 1); return;
    }
    if (id == SP_CCOPY) { cp_sync(); put(s, pl.part[syn].pat[cp_to].n ? "USED" : "EMPTY"); *pos = 0; return; }   /* (what the copy goes over) */
    if (id == SP_LCOPY) { char *q; if (roll_copyable()) { q = put_u(s, (uint32_t)r_bar + 1u); q = put(q, " > "); put_u(q, (uint32_t)r_bar + 2u); } else put(s, "-"); *pos = 0; return; }
    if (id == SP_TRANS) { put_i(s, transp); *pos = (transp + 12) * 1000 / 24; *bip = 1; return; }
    if (id == SP_AMOUNT) { if (groove.feel) { char *q = put_u(s, groove.amount); put(q, "%"); } else put(s, "-"); *pos = groove.amount * 10; return; }
    if (id == SP_LATE) { int32_t v = groove.late[trk]; if (v) put_u(s, (uint32_t)v); else put(s, "OFF"); *pos = v * 1000 / N434_LATE_MAX; return; }
    if (id == SP_HUMAN) { if (groove.human) put_u(s, groove.human); else put(s, "OFF"); *pos = groove.human * 100; return; }
    if (id == SP_LCUT) { if (lf_cut) put_i(s, lf_cut); else put(s, "OFF"); *pos = (lf_cut + 64) * 1000 / 128; *bip = 1; return; }
    if (id == SP_LRESO) { put_u(s, (uint32_t)lf_reso); *pos = lf_reso * 1000 / 127; return; }
    if (id == SP_THROW) { put(s, trk == TRK_DRUMS ? "-" : pl.thr[syn] > 0 ? "ON" : "OFF"); return; }
    if (id == SP_SWING) { if (swing <= 50) put(s, "OFF"); else { char *q = put_u(s, (uint32_t)swing); put(q, "%"); } *pos = (swing - 50) * 1000 / 25; return; }
    if (sec == S_REC && pl.rec.mode == REC_STEP && id <= SP_RCPART && id >= SP_RCLEN) {   /* step: which button */
        static const char *const B[4] = { "ENV", "LFO", "EDIT", "GLO" };
        put(s, B[SP_RCPART - id]); *pos = 500; return;
    }
    if (id == SP_RCLEN) { char *q = put(s, "G."); if (rc_len < 10) *q++ = '0'; put_u(q, (uint32_t)rc_len); *pos = (rc_len - 1) * 1000 / 31; return; }
    if (id == SP_RLEVEL) { put_u(s, ui_sets[rset].level); *pos = ui_sets[rset].level * 1000 / 127; return; }
    if (id <= SP_TTUNE && id >= SP_TPAN) {
        const N434DrumTone *t = cur_tone();
        int32_t v = id == SP_TTUNE ? t->tune : id == SP_TDECAY ? t->decay : id == SP_TTONE ? t->tone : id == SP_TLEVEL ? t->level : t->pan;
        if (id == SP_TLEVEL) { put_u(s, (uint32_t)v); *pos = v * 1000 / 127; return; }
        if (id == SP_TTUNE) { put_i(s, v - 64); *pos = (v - 40) * 1000 / 48; *bip = 1; return; }
        put_i(s, v - 64); *pos = v * 1000 / 127; *bip = 1; return;
    }
    {
        int32_t rid = real_param(id);
        const N434ParamDesc *d;
        int32_t v;
        if (rid < 0 || rid >= N434_NPARAMS) { put(s, "-"); return; }
        d = &n434_params[rid]; v = ui.v[rid];
        *pos = d->max > d->min ? (v - d->min) * 1000 / (d->max - d->min) : 0;
        if (d->min == 32768) {                                     /* effect parameter (stored as 32768 + value) */
            int32_t r = v - 32768;
            if (rid == P_REV_TIME) {
                int kd = rev_kind();
                if (kd == 0) { put_u(s, (uint32_t)(r > 127 ? 127 : r)); *pos = (r > 127 ? 127 : r) * 1000 / 127; }
                else if (kd == 2) put(s, n434_sync_name(r));
                else if (ui.v[P_REV_TYPE] == 9u) put_u(s, (uint32_t)r);      /* chorus: delay, no ms */
                else { uint32_t t = ui.v[P_REV_TYPE]; put(put_u(s, (uint32_t)(t == 5u ? 2 * (r ? r : 1) : (r ? r : 1))), "ms"); }
            }
            else if (rid == P_REV_FBK) put(put_u(s, (uint32_t)r), "%");
            else if (rid == P_REV_HF && r >= 125 && rev_kind() != 3) put(s, "BYPASS");
            else if (rid == P_REV_LR && rev_kind() == 1) { put_i(s, (r - 64) * 50 / 64); *bip = 1; }
            else if (ins_knob(rid) >= 0) {                          /* INS-FX: in real units (dB, Hz, note, LPF...) */
                int32_t mx = n434_insfx_knob_max((int)ui.v[P_INS_TYPE], ins_knob(rid));
                n434_insfx_format((int)ui.v[P_INS_TYPE], ins_knob(rid), r, s);
                *pos = mx > 0 ? (r > mx ? mx : r) * 1000 / mx : 0;
            }
            else put_u(s, (uint32_t)r);
        }
        else if (id == SP_VAR1 || id == SP_VAR2) put_u(s, (uint32_t)v + 1u);
        else if (rid == P_TEMPO) put_tempo(s, (uint32_t)v);
        else if (rid == P_ARP_STYLE) put_style(s, (uint32_t)v);
        else if (rid == P_CHORD_FORM) put_style(s, (uint32_t)v);
        else if (d->en) put(s, d->en[v - d->min]);
        else if (d->ctr) { put_i(s, (v - d->ctr) * (d->scl > 1 ? d->scl : 1)); *bip = 1; }
        else put_u(s, (uint32_t)v);
    }
}

/* ---- tekenen */
static void draw_header(void)                           /* 0..47: display with patch number and name */
{
    char s[24], *p;
    cv_begin(240, 48, K_DISP);
    if (trk == TRK_DRUMS && saving != 1) put_drhy(s, rstyle);   /* d01: the rhythm, U01: one of your own */
    else slot_label(saving == 1 ? save_to : slot, s);
    if (s[3]) { int32_t i; for (i = 0; i < 4; i++) seg_digit(1 + i * 22, 7, s[i]); }   /* U001: four digits, closer together */
    else { seg_digit(10, 7, s[0]); seg_digit(36, 7, s[1]); seg_digit(62, 7, s[2]); }
    ut(96, 0, &FONT_S, TRK_N[trk], K_SEG, K_DISP, 1);            /* the chosen track; the blocks: which track, and what runs on by itself (a flat block: MUTE) */
    { int32_t k; for (k = 0; k < NTRK; k++) { cv_rect(178 + k * 14, trk_mute[k] ? 9 : 4, 10, trk_mute[k] ? 3 : 8, k == trk ? K_SEG : K_SEGOFF); if (trk_runs(k) && !trk_mute[k]) cv_rect(181 + k * 14, 6, 4, 4, K_DTXT); } }
    { char t[24]; if (trk == TRK_DRUMS) put(t, rhy_name(rstyle)); else cur_title(t); ut(96, 16, &FONT_S, t, K_DTXT, K_DISP, 0); }
    if (trk == TRK_DRUMS) { p = put(s, n434_drum_kits[ui_sets[rset].kit].name); *p++ = ' '; put_tempo(p, clock_midi && clk_ext() ? clock_bpm10() : ui.v[P_TEMPO]); }
    else if (cur_state == ST_EMPTY && saving != 1) put(s, "EMPTY");
    else if (cur_state == ST_USER && saving != 1) { p = put(s, "USER "); put_tempo(p, ui.v[P_TEMPO]); }
    else if (clock_midi && clk_ext()) { p = put_tempo(s, clock_bpm10()); put(p, " MIDI"); }   /* the master sets the tempo */
    else { p = put_tempo(s, ui.v[P_TEMPO]); put(p, " BPM"); }
    ut(96, 32, &FONT_S, s, K_DDIM, K_DISP, 0);
    if (trk == TRK_DRUMS ? sets_edited : edited) { cv_rect(226, 37, 7, 7, K_SEG); ut(206, 32, &FONT_S, "ED", K_SEG, K_DISP, 0); }   /* edited, not stored yet */
    cv_blit(0, 0);
}

/* GRID: a key held and nothing turned yet: every 1.2 s the title shows what you can do then.
 * 0 = no key held, 1 = the usual line, 2..4 = the hints */
static int own_atemp(void) { return pl.atemp && pl.atemp_part == syn; }   /* the temporary arp style belongs to this track */
static uint32_t roll_hint(void);
static uint32_t hold_hint_frame(void)
{
    uint32_t t0;
    if (sec == S_ROLL) return roll_hint();
    if (sec != S_GRID || g_part()) return 0;
    if (g_whold >= 0 && g_lockl < 0) t0 = g_t0[g_whold];
    else if (g_hk >= 0 && !g_hturn && g_euk < 0) t0 = (uint32_t)g_ht0;
    else return 0;
    return 1u + ((fm1_ms - t0) / 1200u) % 4u;
}
/* a title that takes turns with what else you can do here (0 = the title itself): FX on a track without the effect */
static uint32_t hint_t0;
static uint32_t hint_frame(void)
{
    if (sec == S_REC && !rc_on) return fm1_ms / 2000u & 1u;
    return sec == S_FX && sec_page[S_FX] == 0 && syn != fx_trk && trk != TRK_DRUMS ? (fm1_ms / 1500u) & 1u : 0u;
}
/* MIX: the left end of the keyboard on the title bar. Lit as on the FM-1: 1-4 of the upper row = the chosen track, F G A B = the
 * track can be heard (MUTE). TAP TEMPO, on the last lower key, is only in the manual. */
static void mix_keys(void)
{
    static const char LOW[NTRK + 1] = "FGAB";
    int32_t i, up = 0;
    char c[2] = { 0, 0 };
    ut(42, -1, &FONT_S, "TRACK", K_BLUE, K_PANEL, 0);
    ut(42, 12, &FONT_S, "MUTE", K_RED, K_PANEL, 0);
    for (i = 0; i < 8; i++) {
        const int32_t x = 90 + i * 18;
        const uint16_t low = i < NTRK && !trk_mute[i] ? K_RED : K_SLOT, high = up == trk ? K_BLUE : K_SLOT;
        cv_rect(x, 13, 17, 12, low);
        if (i < NTRK) { c[0] = LOW[i]; ut(x + 5, 12, &FONT_S, c, K_DTXT, low, 0); }
        if (i == 3 || i == 6) continue;                  /* (no upper key between B and C, E and F) */
        cv_rect(x + 11, 0, i == 7 ? 6 : 13, 12, high);
        if (up < NTRK) { c[0] = (char)('1' + up); ut(x + 14, -1, &FONT_S, c, K_DTXT, high, 0); }
        up++;
    }
}

static void draw_title(void)                            /* 48..75: red slanted title, page blocks, blue line */
{
    const UiPage *pg = meet ? NULL : cur_page();
    int32_t i, n = sec == S_COMMON ? sec_count() + 1 : meet ? 1 : sec_count();   /* (GLO: MONITOR comes after SETTINGS) */
    int32_t at = sec == S_COMMON && meet ? n - 1 : sec == S_COMMON && n == 2 ? 0 : sec_page[sec];
    cv_begin(240, 28, K_PANEL);
    {
        char t[64];                             /* (a long name of an effect with (OFF) is over 28) */
        const char *tt = saving && saving != 5 ? "WRITE" : title_msg[0] ? title_msg : meet ? "MONITOR" : pg->title;
        char *p = put(t, tt);
        /* on an OSC page of an oscillator that doesn't sound now: (OFF) behind it */
        if (!saving && !title_msg[0] && !meet && rhy_page()) {      /* RHYTHM HOUSE 3, TONE 38 SNARE 909 */
            if (home_drums() || sec_page[sec] < 2) { p = put(t, "RHYTHM "); put(p, rhy_name(rstyle)); }
            else {
                p = put(t, sec_page[sec] == 2 ? "" : "PAN ");
                p = put_u(p, (uint32_t)(rtone + N434_DRUM_LO)); *p++ = ' ';
                put(p, n434_drum_model_names[n434_drum_kits[ui_sets[rset].kit].inst[rtone].model]);
            }
        }
        if (!saving && !title_msg[0] && !meet && sec == S_FX) {       /* INS-FX CHORUS 6X, REV/DELAY 2 HALL */
            int rev = sec_page[sec] >= 2;
            uint32_t ty = ui.v[rev ? P_REV_TYPE : P_INS_TYPE];
            const char *full = rev ? n434_rev_names[ty < 10u ? ty : 0] : n434_insfx_names[ty < 35u ? ty : 0];
            const char *code = n434_params[rev ? P_REV_TYPE : P_INS_TYPE].en[rev ? (ty < 10u ? ty : 0) : (ty < 35u ? ty : 0)];
            const char *tail = !rev && !n434_insfx_supported((int)ty) ? " (N/A)" : !(rev ? ui.v[P_REV_SW] : ui.v[P_INSFX_SW]) ? " (OFF)" : "";
            int32_t room = 232 - SECS[S_FX].count * 13 - 14;    /* up to the page blocks */
            char *q = p; *q++ = ' '; put(put(q, full), tail);
            if (text_w(&FONT_S, t) + 16 > room) { q = p; *q++ = ' '; put(put(q, code), tail); }   /* doesn't fit: the short code */
            if (syn != fx_trk && !rev && hint_frame()) put(t, "KNOB 1 > = FX HERE");
            else if (syn != fx_trk) put(put(t, rev ? "TYPE: FROM " : "INS-FX: ONLY "), TRK_N[fx_trk]);   /* the insert effect and the kind of reverb are those of FX TRACK */
        }
        if (!saving && !title_msg[0] && !meet && sec == S_ARP && sec_page[sec] == 1 && (ui.v[P_CHORD_SW] || active == 3)) {   /* CHORD 18 MIN7 */
            put(put(put(t, "CHORD "), n434_chord_names[ui.v[P_CHORD_FORM] & 63u]), ui.v[P_CHORD_SW] ? "" : " (OFF)");
        }
        if (!saving && !title_msg[0] && !meet && sec == S_REC) {
            int m = pl.rec.mode;
            if (m == REC_COUNT) { p = put(t, "REC  COUNT "); *p++ = '-'; put_u(p, (uint32_t)((pl.rec.count + 95) / 96)); }
            else if (m == REC_REAL && pl.rec.roll) {            /* REC BAR 2/4 BEAT 3 */
                int32_t st = pl.part[syn].pstep < 0 ? 0 : pl.part[syn].pstep;
                p = put(t, "REC  BAR "); p = put_u(p, (uint32_t)st / 16u + 1u); *p++ = '/'; p = put_u(p, ROLL_ED(syn)->bars); p = put(p, "  "); put_u(p, (uint32_t)(st / 4 % 4) + 1u);
                if (ROLL_ED(syn)->n >= N434_ROLL_NOTES) put(t, "PATTERN FULL (64)");
            }
            else if (m == REC_REAL) { p = put(t, "REC  G."); p = put_u(p, (uint32_t)pl.rec.step + 1u); *p++ = '/'; put_u(p, (uint32_t)pl.rec.length); }
            else if (m == REC_STEP) { p = put(t, "STEP  G."); put_u(p, (uint32_t)pl.rec.cursor + 1u); }
            else if (hint_frame()) put(t, "REC=RECORD PLAY=START");
            else if (rc_part == 2) { p = put(put(t, "RECORD ROLL "), TRK_N[syn]); *p++ = ' '; *p++ = (char)('A' + r_pat[syn]); *p = 0; }
            else if (rc_part ? own_atemp() : pl.rtemp) put(t, "RECORD (NOT STORED)");
        }
        if (!saving && !title_msg[0] && !meet && sec == S_GRID && g_whold >= 0 && g_lockl < 0 && !g_part()) {   /* lower key held, not turned yet: what can you do? */
            static const char *const HW[4] = { "", "PRESETS = CHANCE", "ALGORITHM = RATCHET", "SELECT = SOUND" };
            uint32_t f = hold_hint_frame() - 1u;
            if (f) put(t, HW[f]); else { p = put(t, "STEP "); p = put_u(p, (uint32_t)(g_page * 16 + WKEY[g_whold]) + 1u); put(p, ": K1-4 = LOCK"); }
        } else if (!saving && !title_msg[0] && !meet && sec == S_GRID && g_hk >= 0 && !g_hturn && g_euk < 0 && !g_part() && hold_hint_frame() > 1u) {   /* upper key held */
            static const char *const HB[4] = { "", "PRESETS = EUCLID", "LET GO = MUTE", "HOLD LONGER = SOLO" };
            put(t, HB[hold_hint_frame() - 1u]);
        } else if (!saving && !title_msg[0] && !meet && sec == S_GRID && g_whold >= 0 && g_lockl >= 0) {   /* LOCK 5 CUTOFF 40 */
            int32_t st5 = g_page * 16 + WKEY[g_whold];
            p = put(t, "STEP "); p = put_u(p, (uint32_t)st5 + 1u); *p++ = ' ';
            if (g_lockl < NLANE) { int32_t v = plock[g_lockl][st5]; p = put(p, PAGES[0].lab[g_lockl]); *p++ = ' '; if (v == 255) put(p, "-"); else put_u(p, v); }
            else if (g_lockl == 4) { p = put(p, "CHANCE "); p = put_u(p, g_part() ? achance[st5] : rchance[st5]); put(p, "%"); }
            else if (g_lockl == 5) { p = put(p, "RATCHET "); if (g_part()) put(p, "(RHY)"); else put_u(p, rratch[st5]); }
            else { p = put(p, "SOUND "); if (!slock[st5]) put(p, "-"); else { char l[5]; slot_label(sl_slot[slock[st5] - 1], l); put(p, l); } }
        } else if (!saving && !title_msg[0] && !meet && sec == S_GRID && g_hk >= 0 && g_euk >= 0) {   /* EUCLID 5/16 +2 */
            const N434ArpStyle *es = grid_style();
            p = put(t, "EUCLID "); p = put_u(p, (uint32_t)g_euk); *p++ = '/'; p = put_u(p, es->length ? es->length : 16u);
            if (g_eur) { *p++ = ' '; put_i(p, g_eur); }
        } else if (!saving && !title_msg[0] && !meet && sec == S_GRID && g_hk >= 0) {   /* MOVE BD36 > CH42 */
            p = put(t, "MOVE "); p = grid_label(p, g_hfrom);
            p = put(p, " > "); grid_label(p, g_hto);
        } else if (!saving && !title_msg[0] && !meet && sec == S_GRID && g_part()) {
            p = put(t, "GRID ARP "); p = grid_label(p, a_note); *p++ = ' '; put_style(p, ui.v[P_ARP_STYLE]);
        } else if (!saving && !title_msg[0] && !meet && sec == S_GRID) {
            p = put(t, "GRID "); p = put_u(p, (uint32_t)g_note); *p++ = ' ';
            put(p, n434_drum_model_names[n434_drum_kits[ui_sets[rset].kit].inst[g_note - N434_DRUM_LO].model]);
        }
        if (!saving && !title_msg[0] && !meet && sec == S_HOME && sec_page[sec] == 3) put(t, "MIX  HOLD SEL=MUTE");
        if (!saving && !title_msg[0] && !meet && sec == S_ROLL && sec_page[sec] == 0) roll_title(t);
        if (!saving && !title_msg[0] && !meet && sec == S_ROLL && sec_page[sec] == 1) { *p++ = ' '; *p++ = (char)('A' + r_pat[syn]); *p = 0; }   /* PATTERN B */
        if (!saving && !title_msg[0] && !meet && sec == S_SONG) song_title(t);
        if (!saving && !title_msg[0] && !meet && sec == S_PERF && sec_page[sec] == PG_GROOVE) {   /* GROOVE LAID BACK, BASS LATE 5 */
            static const char *const FN[N434_NFEEL] = { " STRAIGHT", " LAID BACK", " LAZY SNARE", " STUMBLE" };
            if (active == 2) { p = put(put(t, TRK_N[trk]), " LATE "); if (groove.late[trk]) put_u(p, groove.late[trk]); else put(p, "OFF"); }
            else put(p, FN[groove.feel]);
        }
        if (!saving && !title_msg[0] && !meet && sec == S_LIVE) live_title(t);
        if (!saving && !title_msg[0] && !meet && rhy_page() && sec_page[sec] < 2 && pl.rhy.next) {
            p = put(t, "NEXT "); put(p, rhy_name(rstyle));   /* changes at the next bar */
        }
        if (!saving && !title_msg[0] && !meet && cur_page()->p[2] == SP_SETUP && active >= 2) { p = put(t, "S"); p = put_u(p, (uint32_t)su_no + 1u); p = put(p, ": "); su_label(p, su_no); }   /* S3: 010 081 030 */
        if (saving == 4) put(t, "SETUP");
        if (saving == 2) put(t, "WRITE RHYTHM SET");
        if (saving == 3) put(t, sv_kind ? "WRITE ARP STYLE" : "WRITE RHYTHM STYLE");
        if (!saving && !title_msg[0] && !meet && (sec == S_OSC1 || sec == S_OSC2)) {
            uint32_t sw = ui.v[P_OSC_SW];
            if ((sec == S_OSC1 && sw == 1u) || (sec == S_OSC2 && sw == 0u)) put(p, " (OFF)");
        }
        ut(8, 5, &FONT_S, t, K_RED, K_PANEL, 3);
    }
    if (sec == S_TMIX && !title_msg[0]) mix_keys();
    for (i = 0; i < n && n > 1 && !saving; i++) {
        int32_t x = 232 - (n - i) * 13;
        cv_rect(x, 9, 9, 9, i == at ? K_BLUE : K_LINE);
    }
    cv_rect(0, 25, 240, 3, K_BLUE);
    cv_blit(0, 48);
}

/* ---- GRID: the pattern as a grid (76..203, in two strips of 64) */
static const char *drum_abbr(int32_t note)               /* "BD", "SD", "CH" ... from the model of the drum kit */
{
    static const char *const AB[DM_COUNT] = { "--", "BD", "BD", "BD", "BD", "SD", "SD", "SD", "CP", "RS", "RS", "CH", "PH", "OH",
        "CH", "PH", "OH", "TM", "CB", "CY", "CY", "RD", "TB", "SH", "BG", "BG", "FX", "FX", "FX", "FX", "BD" };
    int32_t m;
    if (note < N434_DRUM_LO || note >= N434_DRUM_LO + N434_DRUM_N) return "--";
    m = n434_drum_kits[ui_sets[rset].kit].inst[note - N434_DRUM_LO].model;
    return m >= 0 && m < DM_COUNT ? AB[m] : "--";
}
static int32_t g_part(void) { return sec_page[S_GRID]; }    /* GRID: 0 the rhythm, 1 the arp (page GRID ARP) */
static const N434ArpStyle *grid_saved(void) { return g_part() ? pl.styles[ui.v[P_ARP_STYLE] & 63] : pl.rstyles[rstyle]; }
static const N434ArpStyle *grid_style(void) { return (g_part() ? own_atemp() : pl.rtemp) ? &pl.rec.st : grid_saved(); }
static int32_t g_sel(void) { return g_part() ? a_note : g_note; }   /* chosen row: drum key or arp note */
static char *grid_label(char *p, int32_t note)             /* "BD36" of "C#4" */
{
    static const char *const NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    if (!g_part()) { p = put(p, drum_abbr(note)); return put_u(p, (uint32_t)note); }
    p = put(p, NN[note % 12]);
    if (note < 12) return put(p, "-1");
    return put_u(p, (uint32_t)(note / 12 - 1));
}
static int32_t grid_rows(int32_t *rowsnote)              /* the rows we show: those of the style, plus the chosen instrument */
{
    const N434ArpStyle *st = grid_style();
    int32_t n = 0, i, have = 0;
    for (i = 0; i < st->nrows && i < 16; i++) { rowsnote[n++] = st->orig[i]; if (st->orig[i] == g_sel()) have = 1; }
    if (!have) rowsnote[n++] = g_sel();
    return n;
}
static int32_t grid_cell(int32_t note, int32_t step)
{
    const N434ArpStyle *st = grid_style();
    int32_t i;
    if (step < 0 || step >= 32) return 0;
    for (i = 0; i < st->nrows && i < 16; i++) if (st->orig[i] == note) { int v = st->grid[i][step]; return v >= 1 && v <= 127 ? v : 0; }
    return 0;
}
static int32_t grid_cell_any(int32_t note)               /* does this instrument have a row in the style? */
{
    const N434ArpStyle *st = grid_style();
    int32_t i;
    for (i = 0; i < st->nrows && i < 16; i++) if (st->orig[i] == note) return 1;
    return 0;
}
static int32_t grid_play_step(void)                       /* the step that sounds now (-1: the rhythm stands still) */
{
    const N434ArpStyle *st = g_part() ? pl.part[syn].arp.style : pl.rhy.style;
    int32_t len = st && st->length ? st->length : 16;
    if (g_part() ? !pl.part[syn].arp.running : !rhy_run) return -1;
    return ((g_part() ? pl.part[syn].arp.step : pl.rhy.step) + len - 1) % len;
}
static void draw_grid(void)
{
    int32_t rows[17], n = grid_rows(rows), i, s, y0, top = 0, sel = 0, play = grid_play_step();
    const N434ArpStyle *st = grid_style();
    int32_t len = st->length ? st->length : 16, base = g_page * 16;
    char a[40], *p;
    for (i = 0; i < n; i++) if (rows[i] == g_sel()) sel = i;
    if (sel >= 8) top = sel - 7;                         /* 8 rows on screen at most: the chosen instrument always */
    for (y0 = 76; y0 < 204; y0 += 64) {
        cv_begin(240, 64, K_PANEL);
        cv_oy = -y0;
        p = put(a, "VELO "); p = put_u(p, (uint32_t)g_vel); p = put(p, "   ");
        p = put_u(p, (uint32_t)base + 1u); *p++ = '-'; p = put_u(p, (uint32_t)(base + 16 < len ? base + 16 : len));
        p = put(p, " OF "); put_u(p, (uint32_t)len);
        ut(4, 77, &FONT_S, a, K_INK, K_PANEL, 0);
        if (st == &pl.rec.st && !n434_style_same(&pl.rec.st, grid_saved())) ut(218, 77, &FONT_S, "ED", K_RED, K_PANEL, 1);   /* differs from the stored one */
        for (s = 0; s < 16; s++) {                           /* step header: beat marks, the step that sounds */
            int32_t x = 38 + s * 12, step = base + s;
            if (step >= len) break;
            cv_rect(x, 96, 10, (step % 4) == 0 ? 4 : 2, (step % 4) == 0 ? K_RED : K_TICK);
            if (step == play) cv_rect(x - 1, 101, 12, 101, K_CAP);
            { int32_t l, any = slock[step] || (g_part() ? achance[step] < 100 : rchance[step] < 100 || rratch[step] > 1);
              for (l = 0; l < NLANE; l++) if (plock[l][step] != 255) any = 1;
              if (any) cv_rect(x, 99, 10, 2, K_BLUE); }   /* lock, chance, ratchet or sound on this step */
        }
        for (i = 0; i < 8 && top + i < n; i++) {             /* rows */
            int32_t note = rows[top + i], y = 104 + i * 12, me = note == g_sel();
            int32_t shown = (g_hk >= 0 && note == g_hfrom) ? g_hto : note;   /* (held: where it goes) */
            grid_label(a, shown);
            int32_t mu = !g_part() && g_muted(note);
            uint16_t on = mu ? K_LEDOFF : K_RED;                 /* muted: grey */
            if (me) cv_rect(0, y - 1, 36, 12, K_SEL);
            ut(2, y - 3, &FONT_S, a, mu ? K_DIM : me ? K_RED : K_INK, me ? K_SEL : K_PANEL, me ? 1 : 0);
            for (s = 0; s < 16; s++) {
                int32_t x = 38 + s * 12, step = base + s, v;
                if (step >= len) break;
                v = grid_cell(note, step);
                if (v >= 100) cv_rect(x, y, 10, 10, on);                        /* accent */
                else if (v) { cv_rect(x, y, 10, 10, on); cv_rect(x + 2, y + 2, 6, 6, K_CAP); }   /* zachter */
                else cv_rect(x + 4, y + 4, 2, 2, me ? K_INK : K_TICK);           /* empty */
            }
        }
        if (top > 0) ut(230, 102, &FONT_S, "^", K_DIM, K_PANEL, 0);
        if (top + 8 < n) ut(230, 186, &FONT_S, "v", K_DIM, K_PANEL, 0);
        cv_oy = 0;
        cv_blit(0, (uint32_t)y0);
    }
}
static int ed_other(int32_t *x, int32_t *no);
static void ask_grid(void);
static int grid_own(void)                                 /* before an edit: a copy to work in (if there is one already, that one). Only looking at GRID changes nothing. 0 = no: another edit would go, and a question is up */
{
    int32_t x, no;
    if (ed_other(&x, &no)) { ask_grid(); return 0; }
    ev_put(EV_GRIDBEGIN, (uint32_t)g_part(), 0);
    return 1;
}
static void grid_toggle(int32_t wk)                       /* lower key wk: the hit of the chosen instrument on or off */
{
    const N434ArpStyle *st = grid_style();
    int32_t step = g_page * 16 + wk, v;
    if (step >= (st->length ? st->length : 16)) return;
    v = grid_cell(g_sel(), step) ? 0 : g_vel;
    if (!grid_own()) return;
    ev_put(EV_GRIDSET, (uint32_t)step, (uint32_t)(g_sel() | v << 7));
    if (v && !rhy_run && !g_part()) ev_put(EV_DRUM, (uint32_t)g_note, (uint32_t)g_vel);   /* (standing still: let it be heard) */
}

/* ---- PADS: the upper keys as live buttons */
static const char *const PAD_N[11] = { "FILL", "STUTTER", "KICK", "SNARE", "HATS", "PERC", "RANDOM", "ORIGINAL", "< PATT", "PATT >", "RESTART" };
static int pad_lit(int32_t i);
static void draw_pads(void)
{
    int32_t y0, i;
    for (y0 = 76; y0 < 204; y0 += 64) {
        cv_begin(240, 64, K_PANEL);
        cv_oy = -y0;
        for (i = 0; i < 11; i++) {
            int32_t x = i < 6 ? 6 : 124, y = 92 + (i < 6 ? i : i - 6) * 17, on = pad_lit(i);   /* left 1-6, right 7-11 (like the keys) */
            char a[16], *p = put_u(a, (uint32_t)i + 1u); *p++ = ' '; put(p, PAD_N[i]);
            cv_rect(x, y + 3, 8, 8, on ? K_RED : K_LEDOFF);
            ut(x + 13, y - 2, &FONT_S, a, on ? K_RED : K_INK, K_PANEL, on ? 1 : 0);
        }
        if (pl.rhy.next) { char a[16]; char *p = put(a, "NEXT "); p = put_rhy(p, pl.rstyle); ut(124, 92 + 5 * 17 - 2, &FONT_S, a, K_BLUE, K_PANEL, 1); }   /* queue: this comes after this bar */
        cv_oy = 0;
        cv_blit(0, (uint32_t)y0);
    }
}
/* ---- MIX: a meter next to each slider, 3 dB per light: green, yellow from -6 dB, red at 3 dB over full: there one track by itself
 * makes the limiter push the others away */
#define MT_N 14
#define K_MGREEN RGB(40, 140, 60)
#define K_MYEL   RGB(232, 176, 0)
static uint8_t mt_now[NTRK], mt_seen[NTRK];              /* lights that are on; how many there are on the screen */
static uint32_t ck_seen;                                /* when the cockpit page asked last (app_cockpit.inc); 0 = never */
#define CK_GONE 1000u
static int ck_on(void) { return ck_seen && fm1_ms - ck_seen < CK_GONE; }
static int mix_shown(void) { return !meet && !saving && (sec == S_TMIX || (sec == S_HOME && sec_page[S_HOME] == 3)); }
static void meter_cells(int32_t k, int32_t x, int32_t y)
{
    int32_t i;
    for (i = 0; i < MT_N; i++) cv_rect(x, y + (MT_N - 1 - i) * 6, 6, 5, i >= mt_now[k] ? K_LINE : i >= MT_N - 1 ? K_RED : i >= MT_N - 4 ? K_MYEL : K_MGREEN);
    mt_seen[k] = mt_now[k];
}
static void meter_poll(void)
{
    static const int32_t TH[MT_N] = { 66474, 93896, 132632, 187346, 264633, 373801, 528004, 745820, 1053490, 1488082, 2101954, 2969064, 4194304, 5924532 };   /* 1 << 22 less 36, 33 .. 0, and 3 dB over it */
    static uint32_t t0;
    int32_t k, n;
    const int shown = mix_shown(), on = shown || ck_on();
    if (on != pl.meter) { for (k = 0; k < NTRK; k++) { pl.peak[k] = 0; mt_now[k] = 0; } pl.meter = on; }
    if (!on || fm1_ms - t0 < 40u) return;
    t0 = fm1_ms;
    for (k = 0; k < NTRK; k++) {
        const int32_t p = pl.peak[k];
        pl.peak[k] = 0;
        for (n = 0; n < MT_N && p >= TH[n]; n++) ;
        mt_now[k] = (uint8_t)(n >= mt_now[k] ? n : mt_now[k] - 1);   /* up at once, down 3 dB per 40 ms */
        if (!shown || mt_now[k] == mt_seen[k]) continue;
        cv_begin(6, MT_N * 6, K_PANEL);
        meter_cells(k, 0, 0);
        cv_blit((uint32_t)(k * 60 + 50), 76 + 23);
    }
}

static void draw_col(int32_t k)                         /* 76..203: one column, 60 wide, for KNOB k+1 */
{
    const UiPage *pg = cur_page();
    int32_t id = pg->p[k], rid = real_param(id), act = (k == active);
    cv_begin(60, 128, K_PANEL);
    if (k) cv_rect(0, 4, 1, 120, K_LINE);
    if (id != SP_NONE) {
        const N434ParamDesc *d = rid >= 0 ? &n434_params[rid] : NULL;
        const char *const *names = NULL;
        int sel = 0;
        int n = d ? en_count(d->en) : sp_list(id, &names, &sel);
        if (d) { names = d->en; sel = ui.v[rid] - d->min; }
        if (n >= 1 && n <= 7 && id != SP_VAR1 && id != SP_VAR2) {      /* list of choices with lights */
            int32_t i, y0 = 2 + (7 - n) * 15 / 2;
            for (i = 0; i < n; i++) {
                int32_t y = y0 + i * 15;
                cv_rect(5, y + 5, 7, 7, i == sel ? K_RED : K_LEDOFF);
                ut(16, y, &FONT_S, en_short(names[i]), i == sel ? K_INK : K_DIM, K_PANEL, i == sel ? 1 : 0);
            }
        } else {                                                        /* slider */
            char s[16];
            int32_t pos, i, cy;
            int bip;
            val_text(id, s, &pos, &bip);
            ut_c(30, 2, s, act ? K_RED : K_INK, K_PANEL, 1);
            for (i = 0; i <= 10; i++) {                                 /* schaalstreepjes */
                int32_t ty = 26 + i * 76 / 10, len = (i == 0 || i == 10 || (bip && i == 5)) ? 8 : 5;
                cv_rect(25 - len, ty, len, 1, bip && i == 5 ? K_RED : K_TICK);
                cv_rect(36, ty, len, 1, bip && i == 5 ? K_RED : K_TICK);
            }
            cv_rect(28, 24, 4, 80, K_SLOT);
            cy = 24 + (1000 - pos) * 68 / 1000;                         /* knob: 28 x 12 */
            cv_rect(16, cy, 28, 12, K_INK);
            cv_rect(17, cy + 1, 26, 10, K_CAP);
            cv_rect(17, cy + 5, 26, 2, act ? K_RED : K_INK);
        }
        ut_c(30, 110, col_label(pg, k), act ? K_RED : K_BLUE, K_PANEL, 1);
    }
    if (mix_shown()) meter_cells(k, 50, 23);
    cv_blit((uint32_t)(k * 60), 76);
}

static void led_item(int32_t x, int32_t y, const char *s, int on)
{
    cv_rect(x, y + 5, 7, 7, on ? K_RED : K_LEDOFF);
    ut(x + 11, y, &FONT_S, s, K_INK, K_PANEL2, 0);
}

static void draw_footer(void)                           /* 204..239: lights, octave, voices, CPU meter */
{
    char s[32], *p;
    uint32_t avg = cpu_avg8 >> 3, pp = cpu_peak * 100u / 5805u, pa = avg * 100u / 5805u;
    cv_begin(240, 36, K_PANEL2);
    int synth = trk != TRK_DRUMS;                               /* (ARP, HOLD, CHORD and FX: of the chosen track) */
    led_item(6, 1, "ARP", synth && ui.v[P_ARP_SW] != 0);
    led_item(56, 1, "HOLD", synth && hold);
    led_item(114, 1, "CHORD", synth && ui.v[P_CHORD_SW] != 0);
    if (!transp) { p = put(s, "OCT "); put_i(p, octave); }
    else {                                                      /* PERFORM: transpose (short, it fits next to CHORD) */
        p = s;
        if (octave) { p = put(p, "O"); p = put_i(p, octave); *p++ = ' '; }
        p = put(p, "T"); put_i(p, transp);
    }
    ut(234 - text_w(&FONT_S, s), 1, &FONT_S, s, K_INK, K_PANEL2, 0);
    { int32_t mx = n434fx_voice_limit(&pl.part[syn].synth); if (mx > nvoices) mx = nvoices;   /* heavy sound: fewer voices */
      { int32_t i; for (i = 0; i < N434FX_MAX_VOICES; i++) if (pl.pool.voice[i].active && pl.pool.voice[i].part != syn) mx = nvoices; }   /* more tracks: together */
      p = put(s, "ST "); p = put_u(p, voices_on); *p++ = '/'; put_u(p, (uint32_t)mx); }
    ut(6, 18, &FONT_S, s, K_INK, K_PANEL2, 0);
    led_item(58, 18, "RHY", rhy_run != 0);
    led_item(98, 18, "FX", synth && ((syn == fx_trk && ui.v[P_INSFX_SW]) || ui.v[P_REV_SW]));
    p = put(s, "CPU "); p = put_u(p, pa); p = put(p, "% ");
    p = put(p, pp >= 97u ? "OVER" : pp >= 80u ? "HIGH" : "OK");   /* OVER: the safety net (96%) steps in; the text says so, without colour too */
    ut(234 - text_w(&FONT_S, s), 18, &FONT_S, s, pp >= 97u ? K_RED : pp >= 80u ? K_ORANGE : K_INK, K_PANEL2,
       pp >= 80u ? 1 : 0);
    cv_blit(0, 204);
}
