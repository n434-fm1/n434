/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - groovebox functions: PADS (fill, stutter, mute groups, random, jumping between patterns),
 * GRID with a step held (chance, ratchet, sound lock) or a row held (euclidean, solo).
 * Part of n434.c (included there in its place; doesn't compile on its own). */

static int32_t solo_note = -1;                          /* GRID: solo for this row (-1: none) */
static uint32_t solo_save[4];                           /* the mutes of before the solo */
static int32_t trip_no;                                 /* LIVE: the other rhythm that PADS plays for a moment */
static uint32_t ck_pads;                                /* the pads that the cockpit page holds, bit per pad (app_cockpit.inc) */
static uint8_t pad_down[11];                            /* PADS: which upper key is pressed now */

/* ---- drum groups for the mute pads: KICK, SNARE (clap and rim too), HATS (cymbals too), PERC (the rest) */
static int32_t drum_group(int32_t note)
{
    const char *a = drum_abbr(note);
    if (a[0] == '-') return -1;
    if (a[0] == 'B' && a[1] == 'D') return 0;
    if ((a[0] == 'S' && a[1] == 'D') || (a[0] == 'C' && a[1] == 'P') || (a[0] == 'R' && a[1] == 'S')) return 1;
    if (a[1] == 'H' || (a[0] == 'C' && a[1] == 'Y') || (a[0] == 'R' && a[1] == 'D')) return 2;   /* CH PH OH, CY, RD */
    return 3;
}
static void mute_set(int32_t n, int32_t on)
{
    if (g_muted(n) == !!on) return;
    if (on) g_mute[n >> 5] |= 1u << (n & 31); else g_mute[n >> 5] &= ~(1u << (n & 31));
    ev_put(EV_MUTE, (uint32_t)n, (uint32_t)!!on);
}
static int group_muted(int32_t g)                       /* all instruments of the group are muted */
{
    int32_t n, any = 0;
    for (n = N434_DRUM_LO; n < N434_DRUM_LO + N434_DRUM_N; n++) if (drum_group(n) == g) { any = 1; if (!g_muted(n)) return 0; }
    return any;
}
static void group_toggle(int32_t g)
{
    int32_t n, on = !group_muted(g);
    for (n = N434_DRUM_LO; n < N434_DRUM_LO + N434_DRUM_N; n++) if (drum_group(n) == g) mute_set(n, on);
}

/* ---- PADS */
static int pad_lit(int32_t i)
{
    if (i >= 2 && i <= 5) return group_muted(i - 2);
    return pad_down[i];
}
static void pad_press(int32_t i, int down)
{
    if (i < 0 || i > 10) return;
    pad_down[i] = (uint8_t)down;
    dirty |= D_COLS;
    if (i == 0) { ev_put(EV_FILL, (uint32_t)down, 0); return; }           /* as long as you hold it */
    if (i == 1) { ev_put(EV_STUT, (uint32_t)down, 0); return; }
    if (live && (i == 6 || i == 8 || i == 9)) {         /* LIVE: for a bar, or as long as you hold it; the number itself doesn't change */
        char *p;
        if (!down) { if (!pad_down[6] && !pad_down[8] && !pad_down[9]) ev_put(EV_TRIP, 0, 0); return; }
        if (!rhy_run) return;
        title_msg_t = fm1_ms; keep_msg = 1; dirty |= D_TITLE;
        if (i == 6) { ev_put(EV_TRIP, 1, fm1_ms & 0xFFFFu); put(title_msg, "RANDOM"); return; }
        if (!pl.trip || !(pl.trip_pat || pl.trip_want >= 0)) trip_no = pl.rstyle;
        do trip_no = (trip_no + (i == 9 ? 1 : N434_NRHY - 1)) % N434_NRHY; while (IS_UBEAT(trip_no) && !ov_own(0, trip_no));
        ev_put(EV_TRIP, 2, (uint32_t)trip_no);
        p = put(title_msg, "FOR A BAR: "); put_rhy(p, trip_no);
        return;
    }
    if (!down) return;
    if (live && i == 7) { ev_put(EV_TRIP, 0, 0); put(title_msg, "ORIGINAL (NEXT BAR)"); title_msg_t = fm1_ms; dirty |= D_TITLE; return; }
    switch (i) {
    case 2: case 3: case 4: case 5: group_toggle(i - 2); break;
    case 6: ev_put(EV_MUTATE, 0, fm1_ms & 0xFFFFu); put(title_msg, "RANDOM"); title_msg_t = fm1_ms; dirty |= D_TITLE; break;
    case 7: ev_put(EV_UNDO, 0, 0); put(title_msg, "ORIGINAL (NEXT BAR)"); title_msg_t = fm1_ms; dirty |= D_TITLE; break;   /* all RANDOM and GRID edits gone */
    case 8: case 9:                                     /* previous / next pattern: on the bar */
        do rstyle = (rstyle + (i == 9 ? 1 : N434_NRHY - 1)) % N434_NRHY; while (IS_UBEAT(rstyle) && !ov_own(0, rstyle));   /* (never into silence: empty U numbers are skipped) */
        send_rhy(); settings_dirty = 1;
        { char *p = put(title_msg, "NEXT "); put_rhy(p, rstyle); title_msg_t = fm1_ms; dirty |= D_TITLE; }
        break;
    case 10: ev_put(EV_RESTART, 0, 0); break;
    }
}
static void pads_release_all(void)                       /* leaving PADS: nothing hangs on */
{
    if (pad_down[0]) ev_put(EV_FILL, 0, 0);
    if (pad_down[1]) ev_put(EV_STUT, 0, 0);
    if (live) ev_put(EV_TRIP, 0, 0);
    memset(pad_down, 0, sizeof pad_down); ck_pads = 0;
}

/* ---- GRID: solo and euclidean */
static void solo_toggle(int32_t note)
{
    int32_t rows[17], n = grid_rows(rows), i, k;
    char *p;
    if (solo_note == note) {                             /* off: back to the mutes of before */
        for (k = 0; k < 128; k++) mute_set(k, (int32_t)(solo_save[k >> 5] >> (k & 31) & 1u));
        solo_note = -1; put(title_msg, "SOLO OFF");
    } else {
        if (solo_note < 0) memcpy(solo_save, g_mute, sizeof solo_save);
        for (i = 0; i < n; i++) mute_set(rows[i], rows[i] != note);
        solo_note = note; p = put(title_msg, "SOLO "); grid_label(p, note);
    }
    title_msg_t = fm1_ms; dirty |= D_TITLE | D_COLS;
}
static void euclid_apply(void)                           /* row g_hfrom: g_euk hits spread evenly over the length, rotated by g_eur */
{
    const N434ArpStyle *st = grid_style();
    int32_t n = st->length ? st->length : 16, i;
    if (!grid_own()) return;
    for (i = 0; i < n; i++) {
        int32_t j = (i - g_eur + n * 4) % n, hit = g_euk > 0 && (j * g_euk) % n < g_euk;
        if (!hit != !grid_cell(g_hfrom, i)) ev_put(EV_GRIDSET, (uint32_t)i, (uint32_t)(g_hfrom | (hit ? g_vel : 0) << 7));
    }
}

/* ---- sound locks: at most 4 different sounds in the places */
static int32_t sl_assign(int32_t s, int32_t step)
{
    int32_t i, j, use;
    for (i = 0; i < 4; i++) if (sl_slot[i] == s) return i;
    for (i = 0; i < 4; i++) {
        for (use = 0, j = 0; j < 32; j++) if (j != step && slock[j] == i + 1) use = 1;
        if (!use) { int32_t st; slot_patch(s, &sl_cache[i], &st); sl_slot[i] = s; return i; }
    }
    return -1;
}

/* GRID with a key held: PRESETS / ALGORITHM / SELECT (which 0, 1, 2) */
static void grid_hold_enc(int32_t which, int32_t e)
{
    int32_t one = e > 0 ? 1 : -1;
    if (g_whold >= 0) {                                  /* a step held */
        int32_t st = g_page * 16 + WKEY[g_whold];
        if (which == 0 && g_part() && syn != fx_trk) { put(put(title_msg, "CHANCE: ONLY "), TRK_N[fx_trk]); title_msg_t = fm1_ms; }   /* (chance per arp step belongs to FX TRACK) */
        else if (which == 0) { uint8_t *c = g_part() ? &achance[st] : &rchance[st]; *c = (uint8_t)n434_odds_turn(*c, one > 0); g_lockl = 4; }
        else if (which == 1) { if (!g_part()) { int32_t v = rratch[st] + one; rratch[st] = (uint8_t)(v < 1 ? 1 : v > 4 ? 4 : v); } g_lockl = 5; }
        else {
            int32_t cur = slock[st] ? sl_slot[slock[st] - 1] : -1, nx = cur + (KN_FAST ? one * 8 : one);
            if (nx < 0) slock[st] = 0;
            else {
                int32_t idx;
                if (nx >= NSLOTS) nx = NSLOTS - 1;
                idx = sl_assign(nx, st);
                if (idx < 0) { put(title_msg, "MAX 4 SOUNDS"); title_msg_t = fm1_ms; }
                else { slock[st] = (uint8_t)(idx + 1); if (!motion) motion = 1; }
            }
            g_lockl = 6;
        }
        g_wlocked = 1;
    } else if (g_hk >= 0) {                              /* a row held: euclidean */
        const N434ArpStyle *gs = grid_style();
        int32_t n = gs->length ? gs->length : 16, i;
        if (which == 2) return;
        if (g_euk < 0) { g_euk = 0; for (i = 0; i < n; i++) if (grid_cell(g_hfrom, i)) g_euk++; g_eur = 0; }
        if (which == 0) { g_euk += one; g_euk = g_euk < 0 ? 0 : g_euk > n ? n : g_euk; }
        else g_eur = (g_eur + one + n) % n;
        euclid_apply();
        g_hturn = 1;
    }
    settings_dirty = 1; dirty |= D_TITLE | D_COLS;
}
