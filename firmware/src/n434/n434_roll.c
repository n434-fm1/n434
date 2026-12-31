/* n434_roll.c - see n434_roll.h. */
#ifndef N434_FIRMWARE
#include <string.h>
#endif
#include "n434_roll.h"

void n434_roll_init(N434Roll *r) { memset(r, 0, sizeof *r); r->bars = 1; r->on = 1; }

int n434_roll_find(const N434Roll *r, int start, int note)
{
    for (int i = 0; i < r->n; i++) if (r->note[i].start == start && r->note[i].note == note) return i;
    return -1;
}
int n434_roll_len(const N434Roll *r, int i)
{
    int left = r->bars * 16 - r->note[i].start, len = r->note[i].len;
    return left <= 0 ? 0 : len < left ? len : left;
}
int n434_roll_at(const N434Roll *r, int step, int note)
{
    for (int i = 0; i < r->n; i++) {
        const N434RollNote *q = &r->note[i];
        if (q->note == note && q->start <= step && step < q->start + n434_roll_len(r, i)) return i;
    }
    return -1;
}
int n434_roll_del(N434Roll *r, int start, int note)
{
    int i = n434_roll_find(r, start, note);
    if (i < 0) return -1;
    r->n--;
    r->note[i] = r->note[r->n];
    return 0;
}
int n434_roll_put(N434Roll *r, int start, int note, int len, int vel)
{
    int i;
    if (start < 0 || start >= N434_ROLL_STEPS || note < 0 || note > 127) return -1;
    i = n434_roll_find(r, start, note);
    if (i < 0 && r->n >= N434_ROLL_NOTES) return -1;
    if (len > N434_ROLL_STEPS - start) len = N434_ROLL_STEPS - start;
    if (len < 1) len = 1;
    for (int k = 0; k < r->n; k++) {            /* the neighbours on this pitch */
        N434RollNote *q = &r->note[k];
        if (q->note != note || k == i) continue;
        if (q->start < start && q->start + q->len > start) q->len = (uint32_t)(start - q->start) & 127u;
        if (q->start > start && start + len > q->start) len = q->start - start;
    }
    if (i < 0) i = r->n;
    r->note[i].start = (uint32_t)start & 63u; r->note[i].note = (uint32_t)note & 127u;
    r->note[i].len = (uint32_t)len & 127u; r->note[i].vel = (uint32_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel) & 127u;
    if (i == r->n) { r->note[i].miss = 0; r->n++; }
    return 0;
}
static const uint8_t ODDS[N434_ROLL_MISS + 1] = { 100, 90, 80, 70, 60, 50, 40, 30, 20, 10, 100, 75, 67, 33, 25 };
int n434_roll_odds(int miss) { return miss < 0 || miss > N434_ROLL_MISS ? 100 : ODDS[miss]; }
int n434_roll_odds_miss(int pct)
{
    int best = 0;
    for (int i = 1; i <= N434_ROLL_MISS; i++) if (i != N434_ROLL_TIE && ODDS[i] >= pct && ODDS[i] < ODDS[best]) best = i;
    return best;
}
int n434_odds_turn(int pct, int up)
{
    int to = up ? 100 : 0;
    for (int i = 0; i <= N434_ROLL_MISS; i++) if (up ? ODDS[i] > pct && ODDS[i] < to : ODDS[i] < pct && ODDS[i] > to) to = ODDS[i];
    return to;
}
int n434_roll_miss(N434Roll *r, int start, int note, int miss)
{
    int i = n434_roll_find(r, start, note);
    if (i < 0 || miss < 0 || miss > N434_ROLL_MISS || (start && miss == N434_ROLL_TIE)) return -1;
    r->note[i].miss = (uint32_t)miss;
    return 0;
}
int n434_roll_copy(N434Roll *r, int from)
{
    int i, n = r->n, a = from * 16, had;
    if (from < 0 || from > 2) return -1;
    for (i = 0; i < r->n; i++) { if (r->note[i].start >= a && r->note[i].start < a + 16) n++; if (r->note[i].start >= a + 16 && r->note[i].start < a + 32) n--; }
    if (n > N434_ROLL_NOTES) return -1;
    for (i = 0; i < r->n; ) if (r->note[i].start >= a + 16 && r->note[i].start < a + 32) n434_roll_del(r, r->note[i].start, r->note[i].note); else i++;
    had = r->n;
    for (i = 0; i < had; i++) {
        N434RollNote q = r->note[i];
        if (q.start >= a && q.start < a + 16) { n434_roll_put(r, q.start + 16, q.note, q.len, q.vel); n434_roll_miss(r, q.start + 16, q.note, q.miss); }
    }
    if (r->bars < from + 2) r->bars = from + 2 > 2 ? 4 : 2;
    return 0;
}
int n434_roll_move(N434Roll *r, int start, int note, int to)
{
    int i = n434_roll_find(r, start, note);
    N434RollNote q;
    if (i < 0 || to < 0 || to > 127) return -1;
    if (to == note) return 0;
    q = r->note[i];
    n434_roll_del(r, start, note);
    if (n434_roll_put(r, start, to, q.len, q.vel)) return -1;
    return n434_roll_miss(r, start, to, q.miss);
}
