/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - monitor page and the write screens.
 * Part of n434.c (included there in its place; doesn't compile on its own). */
/* ---- the MONITOR page */
static uint32_t prof_us[6], bench_ns[6];               /* parts: us per audio block; operations: ns */
static uint32_t prof_prev[5], calls_prev;

static void prof_update(void)                           /* every second: the average over that second */
{
    uint32_t k, calls = audio_calls, dc = calls - calls_prev, sum = 0;
    if (!dc) return;
    if (!prof_on) { memcpy(prof_prev, (const void *)prof_acc, sizeof prof_prev); calls_prev = calls; return; }   /* (only MONITOR counts) */
    for (k = 0; k < 5u; k++) {
        uint32_t a = prof_acc[k];
        prof_us[k] = (a - prof_prev[k]) / TICKS_PER_US / dc;
        prof_prev[k] = a;
        sum += prof_us[k];
    }
    calls_prev = calls;
    prof_us[5] = (cpu_avg8 >> 3) > sum ? (cpu_avg8 >> 3) - sum : 0;   /* the rest: arp, output, messages */
}

static __attribute__((noinline)) int32_t bench_call(int32_t a, int32_t b) { return mul24(a, b) + 1; }

static void run_bench(void)                             /* basic operations, 2000 times each, best of 3 */
{
    static volatile int32_t sink;
    const uint32_t N = 2000u;
    uint32_t r, k, i;
    for (k = 0; k < 6u; k++) bench_ns[k] = 0xFFFFFFFFu;
    for (r = 0; r < 3u; r++) {
        for (k = 0; k < 6u; k++) {
            int32_t x = 12345 + (int32_t)r, y = (int32_t)sink | 67891;
            uint32_t t0 = synth_ticks(), t;
            switch (k) {
            case 0: for (i = 0; i < N; i++) { x = (int32_t)((uint32_t)x + (uint32_t)y); sink = x; } break;                              /* empty */
            case 1: for (i = 0; i < N; i++) { x = (int32_t)((uint32_t)x * (uint32_t)y + 1u); sink = x; } break;                       /* 32-bit multiplication */
            case 2: for (i = 0; i < N; i++) { x = mul24(x, y) + 1; sink = x; } break;                 /* 64-bit (mul24) */
            case 3: for (i = 0; i < N; i++) { x = bench_call(x, y); sink = x; } break;                /* function call */
            case 4: for (i = 0; i < N; i++) { x = (int32_t)(0x7FFFFFFFu / ((uint32_t)y + ((uint32_t)x & 255u))); sink = x; } break;   /* division */
            default: for (i = 0; i < N; i++) { x = sin_q24((uint32_t)x * 2654435761u); sink = x; } break;   /* table */
            }
            t = (synth_ticks() - t0) * 1000u / TICKS_PER_US / N;
            if (t < bench_ns[k]) bench_ns[k] = t;
            platform_poll();
        }
    }
    for (k = 1; k < 6u; k++) bench_ns[k] = bench_ns[k] > bench_ns[0] ? bench_ns[k] - bench_ns[0] : 0;
}

static void draw_meet(void)                             /* in the column area, 76..203, in two halves (canvas: 240 x 64) */
{
    char a[40], *p;
    cv_begin(240, 64, K_PANEL);
    p = put(a, "US/BLOCK  PEAK "); p = put_u(p, cpu_peak); p = put(p, " CUT "); put_u(p, (uint32_t)pl.pool.trim);   /* of 5805; CUT: lowered by the safety net */
    ut(8, 0, &FONT_S, a, K_BLUE, K_PANEL, 1);
    p = put(a, "CONTROL "); p = put_u(p, prof_us[0]); p = put(p, "  OSC "); put_u(p, prof_us[1]);
    ut(8, 16, &FONT_S, a, K_INK, K_PANEL, 0);
    p = put(a, "MIX "); p = put_u(p, prof_us[2]); p = put(p, "  FILTER "); put_u(p, prof_us[3]);
    ut(8, 32, &FONT_S, a, K_INK, K_PANEL, 0);
    p = put(a, "AMP "); p = put_u(p, prof_us[4]); p = put(p, " REST "); p = put_u(p, prof_us[5]);
    {   /* KEYS: pressed keys / notes of them that this track holds */
        uint32_t k = fm1_in.notes, c = 0;
        for (; k; k &= k - 1u) c++;
        p = put(p, " KEYS "); p = put_u(p, c); *p++ = '/'; put_u(p, (uint32_t)pl.part[syn].synth.nheld);
    }
    ut(8, 48, &FONT_S, a, K_INK, K_PANEL, 0);
    cv_blit(0, 76);
    cv_begin(240, 64, K_PANEL);
    ut(8, 2, &FONT_S, "OPERATIONS (NS)", K_BLUE, K_PANEL, 1);
    p = put(a, "MUL32 "); p = put_u(p, bench_ns[1]); p = put(p, "  MUL64 "); put_u(p, bench_ns[2]);
    ut(8, 17, &FONT_S, a, K_INK, K_PANEL, 0);
    p = put(a, "CALL "); p = put_u(p, bench_ns[3]); p = put(p, "  DIV "); put_u(p, bench_ns[4]);
    ut(8, 32, &FONT_S, a, K_INK, K_PANEL, 0);
    p = put(a, "TABLE "); p = put_u(p, bench_ns[5]); p = put(p, "  LOOP "); p = put_u(p, bench_ns[0]);
    if (clk_ext()) { p = put(p, "  CLK "); p = put_u(p, (clk_jit * 10u + 220u) / 441u); put(p, "MS"); }   /* how unevenly the MIDI clock comes in */
    ut(8, 47, &FONT_S, a, K_INK, K_PANEL, 0);
    cv_blit(0, 140);
}

/* ---- the WRITE screen, in the column area */
static void draw_save(void)
{
    char lab[5], a[40], *p;
    const UserPatch *e = user_at(save_to - NPRE);
    cv_begin(240, 64, K_PANEL);
    ut(8, 6, &FONT_S, "TO", K_BLUE, K_PANEL, 1);
    slot_label(save_to, lab);
    ut(60, 0, &FONT_L, lab, K_RED, K_PANEL, 3);
    if (user_newer(save_to - NPRE)) put(a, NEWER);
    else if (e->used) { p = put(a, "USED: "); describe(e->v, p); }             /* red: a sound of your own is written over */
    else put(a, "EMPTY");
    ut(8, 40, &FONT_S, a, e->used ? K_RED : K_INK, K_PANEL, e->used ? 1 : 0);
    cv_blit(0, 76);
    cv_begin(240, 64, K_PANEL);
    p = put(a, "NEW: "); describe(ui.v, p);
    ut(8, 0, &FONT_S, a, K_INK, K_PANEL, 0);
    ut(8, 16, &FONT_S, "PRESETS  = CHOOSE", K_BLUE, K_PANEL, 0);
    ut(8, 32, &FONT_S, "SAVE     = WRITE", K_BLUE, K_PANEL, 0);
    cv_blit(0, 140);
    cv_begin(240, 16, K_PANEL);
    ut(8, 0, &FONT_S, "HOME     = CANCEL", K_BLUE, K_PANEL, 0);
    cv_blit(0, 188);
}

static void do_save(void)                               /* writes the sector with the target place (~0.2 s without sound) */
{
    int32_t u = save_to - NPRE, rc;
    uint32_t t, i;
    UserPatch *e;
    char lab[5];
    if (user_newer(u)) { saving = 0; put(title_msg, NEWER); title_msg_t = fm1_ms; dirty |= D_ALL; return; }
    all_off_ev(); hold = 0; ev_trk(syn, EV_HOLD, 0, 0);
    t = fm1_ms; while (fm1_ms - t < 120u) platform_poll();         /* let it ring out */
    bank_read(u / 16);
    e = &bank[u % 16];
    e->used = 1; e->need = 0;
    for (i = 0; i < N434_NPARAMS; i++) e->v[i] = ui.v[i];
    sp_put(SP_SOUNDS + (uint32_t)(u / 16), bank, sizeof bank);
    rc = blob_save((uint32_t)(u / 16), bank, sizeof bank);
    saving = 0;
    slot_label(save_to, lab);
    if (rc == 0) {
        slot = save_to; edited = 0; kept[syn].slot = -1; su_from &= ~(1u << syn); { N434Patch tmp; slot_patch(slot, &tmp, &cur_state); }
        settings_store();
        { char *p = put(title_msg, "WRITTEN TO "); put(p, lab); title_msg_t = fm1_ms; }
    } else {
        bank_blob = -1;                                             /* (read again: what is really there) */
        put(title_msg, "WRITE FAILED"); title_msg_t = fm1_ms;
    }
    dirty |= D_ALL;
}

/* ---- store a drum kit: to K1 or K2 (kept in the settings) */
static int32_t save_set = 0;
static void draw_save_set(void)
{
    static const char *const SETN[NSET] = { "K1", "K2", "K3", "K4", "SU" };
    char a[40], *p;
    cv_begin(240, 64, K_PANEL);
    ut(8, 6, &FONT_S, "TO", K_BLUE, K_PANEL, 1);
    ut(60, 0, &FONT_L, SETN[save_set], K_RED, K_PANEL, 3);
    p = put(a, "OLD: KIT "); put(p, n434_drum_kits[ui_sets[save_set].kit].name);
    ut(8, 40, &FONT_S, a, K_RED, K_PANEL, 1);
    cv_blit(0, 76);
    cv_begin(240, 64, K_PANEL);
    p = put(a, "NEW: "); p = put(p, SETN[rset]); p = put(p, " ("); p = put(p, n434_drum_kits[ui_sets[rset].kit].name); put(p, ")");
    ut(8, 0, &FONT_S, a, K_INK, K_PANEL, 0);
    ut(8, 16, &FONT_S, "PRESETS  = K1 / K2", K_BLUE, K_PANEL, 0);
    ut(8, 32, &FONT_S, "SAVE     = WRITE", K_BLUE, K_PANEL, 0);
    cv_blit(0, 140);
    cv_begin(240, 16, K_PANEL);
    ut(8, 0, &FONT_S, "HOME     = CANCEL", K_BLUE, K_PANEL, 0);
    cv_blit(0, 188);
}
/* ---- WRITE for a rhythm or arpeggio style (from GRID and RECORD): works as for a sound or drum kit.
 * KNOB 2 picks what happens: COPY (to the number; the original stays), SWAP (two numbers change places),
 * MOVE (to the number, the old number gets its built-in pattern back). Nothing is ever lost: the screen says what
 * is on the target number, built-in patterns can always come back (KNOB 1 = BUILT-IN), and when there is too little room
 * nothing happens. */
static const char *const SV_ACT[3] = { "COPY", "SWAP", "MOVE" };
static int sv_open(int32_t kind)
{
    sv_from = sv_to = kind ? (int32_t)(ui.v[P_ARP_STYLE] & 63u) : rstyle;
    sv_kind = kind; sv_edit = (kind ? own_atemp() : pl.rtemp) && !n434_style_same(&pl.rec.st, ov_get(kind, sv_from));   /* (a copy without a difference doesn't count as an edit) */
    sv_src = 0; sv_act = 0;
    if (!kind && !ov_own(0, sv_from)) { int32_t u = ubeat_free(); if (u >= 0 && !IS_UBEAT(sv_from)) sv_to = u; }   /* a built-in rhythm: your version goes to the first empty U number */
    return 1;
}
static void sv_away(void)                               /* MOVE: a rhythm of yours on a built-in number goes to an empty U number */
{
    int32_t u = ubeat_free();
    if (!sv_kind && sv_to == sv_from && !IS_UBEAT(sv_from) && u >= 0) sv_to = u;
}
static char *put_sty(char *p, int32_t i) { return sv_kind ? put_style(p, (uint32_t)i) : put_drhy(p, i); }
static const N434ArpStyle *sv_source(void) { return sv_edit ? &pl.rec.st : ov_get(sv_kind, sv_from); }   /* "this pattern" */
static void draw_save_style(void)
{
    char a[40], *p;
    int own = ov_own(sv_kind, sv_to);
    cv_begin(240, 64, K_PANEL);
    ut(8, 6, &FONT_S, sv_src ? "TO" : SV_ACT[sv_act], K_BLUE, K_PANEL, 1);
    put_sty(a, sv_to);
    ut(72, 0, &FONT_L, a, K_RED, K_PANEL, 3);
    p = put(a, "NOW: ");
    if (own) put(p, "USER PATTERN");
    else if (!sv_kind) put(p, rhy_name(sv_to));
    else put(p, "BUILT-IN");
    ut(8, 32, &FONT_S, a, own && !(sv_src == 0 && sv_act == 1) ? K_RED : K_INK, K_PANEL, 1);   /* red: this pattern of your own goes */
    if (sv_src) { p = put(a, !sv_kind && IS_UBEAT(sv_to) ? "NEW: EMPTY" : "NEW: BUILT-IN "); if (sv_kind) put(p, "PATTERN"); else if (!IS_UBEAT(sv_to)) put(p, rhy_name(sv_to)); }
    else {
        p = put(a, "FROM "); p = put_sty(p, sv_from);
        if (sv_edit) p = put(p, " (EDIT)");
        if (sv_act == 1) put(p, " <> SWAP"); else if (sv_act == 2) put(p, !sv_kind && IS_UBEAT(sv_from) ? " > EMPTY" : " > BUILT-IN");
    }
    ut(8, 48, &FONT_S, a, K_INK, K_PANEL, 0);
    cv_blit(0, 76);
    cv_begin(240, 64, K_PANEL);
    p = put(a, "PRESETS = NUMBER  FREE "); put_u(p, (uint32_t)ov_free(sv_kind));
    ut(8, 0, &FONT_S, a, K_BLUE, K_PANEL, 0);
    ut(8, 16, &FONT_S, "KNOB 1 = PATTERN / BUILT-IN", K_BLUE, K_PANEL, 0);
    ut(8, 32, &FONT_S, "KNOB 2 = COPY / SWAP / MOVE", K_BLUE, K_PANEL, 0);
    ut(8, 48, &FONT_S, "SAVE = DO IT   HOME = CANCEL", K_BLUE, K_PANEL, 0);
    cv_blit(0, 140);
}
static void do_save_style(void)
{
    int32_t kind = sv_kind, r = 0;
    char *q;
    if (sv_act == 1 && !kind && IS_UBEAT(sv_to) && !ov_own(0, sv_to)) sv_act = 2;   /* (swapping with an empty U number: a move, so no built-in number goes silent) */
    /* (copies first: source and target can touch) */
    n434_style_copy(&ov_a, sv_source()); n434_style_copy(&ov_b, ov_get(kind, sv_to));
    if (sv_src) r = ov_change(kind, sv_to, 0, -1, 0);      /* BUILT-IN back on the target number */
    else if (sv_act == 0 || sv_to == sv_from) r = ov_change(kind, sv_to, &ov_a, -1, 0);
    else r = ov_change(kind, sv_to, &ov_a, sv_from, sv_act == 1 ? &ov_b : 0);   /* SWAP / MOVE */
    saving = 0;
    if (r == 0) {
        q = put(title_msg, sv_src ? (!kind && IS_UBEAT(sv_to) ? "CLEARED " : "BUILT-IN BACK ON ") : sv_act == 1 && sv_to != sv_from ? "SWAPPED WITH " : sv_act == 2 && sv_to != sv_from ? "MOVED TO " : "WRITTEN TO ");
        put_sty(q, sv_to);
        if (kind) pset(P_ARP_STYLE, sv_to); else { rstyle = sv_to; send_rhy(); settings_dirty = 1; }
        if (!sv_src && sv_edit) ev_put(EV_TEMPCLR, 0, 0);
    } else put(title_msg, r == 1 ? "NO ROOM: NOT SAVED" : r == 3 ? NEWER : "WRITE ERROR");
    title_msg_t = fm1_ms;
    dirty |= D_HEAD | D_TITLE | D_COLS;
}
static void do_save_set(void)
{
    if (save_set != rset) {
        ui_sets[save_set] = ui_sets[rset];
        ev_put(EV_DCOPY, (uint32_t)rset, (uint32_t)save_set);
        if (rset == SET_SU) {}                                       /* (SU stays as it came out of the SETUP) */
        else if (rset >= 2) {                                            /* fixed sets: back to the start (in the audio too) */
            int32_t k, par;
            n434_drumset_init(&ui_sets[rset], rset);
            for (k = 0; k < N434_DRUM_N; k++) for (par = 0; par < 5; par++) {
                const N434DrumTone *t = &ui_sets[rset].tone[k];
                int32_t v = par == 0 ? t->level : par == 1 ? t->pan : par == 2 ? t->tune : par == 3 ? t->decay : t->tone;
                send_tone(rset, k, par, v);
                if ((k & 7) == 7) { uint32_t t0 = fm1_ms; while (fm1_ms - t0 < 7u) platform_poll(); }   /* (don't let the queue overflow) */
            }
            send_tone(rset, 0, 5, ui_sets[rset].level);
        }
        rset = save_set; send_rhy();
    }
    saving = 0;
    if (settings_store()) { sets_edited = settings_dirty = 1; put(title_msg, "WRITE ERROR"); }   /* (~0.1 s without sound) */
    else { char *p = put(title_msg, "WRITTEN TO "); put(p, save_set ? "K2" : "K1"); sets_edited = 0; }
    title_msg_t = fm1_ms;
    dirty |= D_ALL;
}
