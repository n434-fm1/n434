/* SPDX-License-Identifier: GPL-3.0-only */
/* N434 - the sound of the chosen track, read and changed by n434-sounds.html over USB (SysEx, next to the backup: F0 7D 4E 34 cmd ... F7).
 * Part of n434.c (included there in its place; doesn't compile on its own).
 *
 * Every request gets one reply with the same cmd. Numbers are 7 bits, the low part first. A value goes as (value - its minimum), 2 x 7 bits.
 * syn = the synth track the page thinks it is on (0 BASS, 1 CHORDS, 2 LEAD); when that isn't so any more the answer is ED_TRACK.
 *   10 STATE                  -> 10, protocol (1), trk (3 = DRUMS), syn, flags (ED_F_), slot(2), sum of all values (4), name, 0
 *   11 GET                    -> 11, syn, number of values, all values
 *   12 SET syn id value       -> 12, rc, id, the value it got
 *   13 ALL syn all values     -> 13, rc            (the tempo stays as it is)
 *   14 TRACK trk              -> 14, rc
 *   15 STORE syn place        -> 15, rc            (USER place 0..127; not in LIVE, not while recording)
 *   16 LOAD syn slot(2)       -> 16, rc            (as PRESETS: an edited sound comes back when you return to its number)
 *   17 USERS n                -> 17, n, 8 x name + 0  (USER places n * 8 and on; an empty name = an empty place) */
enum { ED_OK, ED_TRACK, ED_BAD, ED_LOCKED, ED_FLASH, ED_NEWER };
enum { ED_F_EDITED = 1, ED_F_LIVE = 2, ED_F_REC = 4, ED_F_FX = 8, ED_F_SAVING = 16 };

static uint32_t ed_get2(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 7; }
static uint32_t ed_put2(uint8_t *o, uint32_t v) { o[0] = v & 127u; o[1] = v >> 7 & 127u; return 2; }
static uint32_t ed_name(uint8_t *o, const char *a) { uint32_t w = 0; while (*a && w < 24u) o[w++] = (uint8_t)*a++ & 127u; o[w++] = 0; return w; }

#include "app_pages.inc"

/* p: the bytes after F0, n of them; o: the reply, w bytes in it already (up to and including cmd). Returns its length, 0 = no request of ours. */
static uint32_t edit_handle(const uint8_t *p, uint32_t n, uint8_t *o, uint32_t w)
{
    uint32_t i, cmd = p[3], v;
    char a[32];
    p += 4; n -= 4u;
    switch (cmd) {
    case 0x10:
        if (n) return 0;
        for (i = 0, v = 2166136261u; i < N434_NPARAMS; i++) v = (v ^ ui.v[i]) * 16777619u;
        o[w++] = 1; o[w++] = (uint8_t)trk; o[w++] = (uint8_t)syn;
        o[w++] = (uint8_t)((edited ? ED_F_EDITED : 0) | (live ? ED_F_LIVE : 0) | (rc_on ? ED_F_REC : 0) | (syn == fx_trk ? ED_F_FX : 0) | (saving ? ED_F_SAVING : 0));
        w += ed_put2(o + w, (uint32_t)slot);
        w += ed_put2(o + w, v); w += ed_put2(o + w, v >> 14);
        cur_title(a); w += ed_name(o + w, a);
        break;
    case 0x11:
        if (n) return 0;
        o[w++] = (uint8_t)syn; o[w++] = N434_NPARAMS;
        for (i = 0; i < N434_NPARAMS; i++) w += ed_put2(o + w, (uint32_t)ui.v[i] - n434_params[i].min);
        break;
    case 0x12:
        if (n != 4u) return 0;
        i = p[1]; v = ed_get2(p + 2);
        if (i >= N434_NPARAMS || i == P_TEMPO) { o[w++] = ED_BAD; break; }
        if (p[0] != (uint32_t)syn) { o[w++] = ED_TRACK; break; }
        if (i == P_INSFX_SW && v && syn != fx_trk) { fx_trk = syn; ev_put(EV_FXTRK, (uint32_t)fx_trk, 0); }   /* (as the knob: the effect comes to this track) */
        cc_quiet = 1; pset((N434ParamId)i, (int32_t)(v + n434_params[i].min)); cc_quiet = 0;
        dirty |= D_COLS | D_FOOT;
        o[w++] = ED_OK; o[w++] = (uint8_t)i; w += ed_put2(o + w, (uint32_t)ui.v[i] - n434_params[i].min);
        break;
    case 0x13:
        if (n != 1u + 2u * N434_NPARAMS) return 0;
        if (p[0] != (uint32_t)syn) { o[w++] = ED_TRACK; break; }
        for (i = 0; i < N434_NPARAMS; i++)
            if (i != P_TEMPO) n434_patch_set(&ui, (N434ParamId)i, (int32_t)(ed_get2(p + 1u + 2u * i) + n434_params[i].min));
        edited = 1; memset(ins_mem, 0, sizeof ins_mem); dirty = D_ALL;
        send_patch_as(1);
        o[w++] = ED_OK;
        break;
    case 0x14:
        if (n != 1u || p[0] >= NTRK) return 0;
        i = p[0];
        if (rc_on || saving) { o[w++] = ED_LOCKED; break; }
        trk_go((int32_t)i); dirty = D_ALL;
        o[w++] = trk == (int32_t)i ? ED_OK : ED_LOCKED;
        break;
    case 0x15:
        if (n != 2u) return 0;
        i = p[1];
        if (p[0] != (uint32_t)syn) { o[w++] = ED_TRACK; break; }
        if (live || rc_on || saving) { o[w++] = ED_LOCKED; break; }
        if (user_newer((int32_t)i)) { o[w++] = ED_NEWER; break; }   /* (stored by a newer version: never written over) */
        save_to = NPRE + (int32_t)i;
        do_save();
        o[w++] = slot == NPRE + (int32_t)i && !edited ? ED_OK : ED_FLASH;
        break;
    case 0x16:
        if (n != 3u) return 0;
        v = ed_get2(p + 1);
        if (v >= NSLOTS) { o[w++] = ED_BAD; break; }
        if (p[0] != (uint32_t)syn) { o[w++] = ED_TRACK; break; }
        if (rc_on || saving) { o[w++] = ED_LOCKED; break; }
        turn_slot((int32_t)v); dirty = D_ALL;
        o[w++] = ED_OK;
        break;
    case 0x17:
        if (n != 1u || p[0] >= NUSER / 8) return 0;
        v = p[0]; o[w++] = (uint8_t)v;
        for (i = 0; i < 8u; i++) { const UserPatch *e = user_at((int32_t)(v * 8u + i)); a[0] = 0; if (user_newer((int32_t)(v * 8u + i))) put(a, NEWER); else if (e->used) describe(e->v, a); w += ed_name(o + w, a); }
        break;
    default:
        return pages_handle(p - 1, n + 1u, o, w);         /* the SET LIST and the patterns (app_pages.inc) */
    }
    o[w++] = 0xF7;
    return w;
}
