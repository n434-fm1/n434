/* SPDX-License-Identifier: GPL-3.0-only */
/* For midi_ref.c: in n434_player.c (N434_PLAYER_HOOK), so that every note that starts or stops is also written down. */
static void ref_event(int kind, int tick, int a, int b);
static N434Player *ref_pl;
static int ref_now(void) { return ref_pl->rhy.running ? ref_pl->rhy.bars * 384 + ref_pl->rhy.bar : -1; }
static int ref_trk(const N434FxSynth *s) { return s == &ref_pl->part[0].synth ? 0 : s == &ref_pl->part[1].synth ? 1 : 2; }
static void ref_on(N434FxSynth *s, int n, int v) { if (ref_pl) ref_event(ref_trk(s), ref_now(), n, v); n434fx_note_on(s, n, v); }
static void ref_off(N434FxSynth *s, int n) { if (ref_pl) ref_event(ref_trk(s), ref_now(), n, 0); n434fx_note_off(s, n); }
static void ref_hit(N434Drums *d, const N434DrumSet *s, int n, int v) { if (ref_pl) ref_event(3, ref_now(), n, v); n434_drums_hit(d, s, n, v); }
#define n434fx_note_on ref_on
#define n434fx_note_off ref_off
#define n434_drums_hit ref_hit
