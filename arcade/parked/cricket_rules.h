/* SPDX-License-Identifier: GPL-3.0-or-later
 * CRICKET: the rules (an idea of Junaid Syed's). Both face the same balls, to the same field: fast, medium, swinging, off spin
 * and leg spin. The knob chooses where to, a key is held for power and let go to hit - when the ball is there. Softly it goes
 * along the grass, and no one can catch it; harder it flies, for six, or to somebody's hands. Out costs 5 runs.
 * Units: metres, seconds, degrees; 0 is straight back over the bowler, + to the right (the off side). */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos */

#define KT_ROPE 65.0f
#define KT_AIM 66.0f
#define KT_CLICK 4.0f
#define KT_FULL 0.95f                    /* seconds to full power */
#define KT_RED 0.86f                     /* harder is a slog: it may go anywhere */
#define KT_LOFT 0.55f                    /* harder than this flies */
#define KT_PITCH 10.0f                   /* from the bowler's hand to the bat (shorter than life) */
#define KT_MEN 9
enum { KTB_FAST, KTB_MEDIUM, KTB_SWING, KTB_OFF, KTB_LEG, KTB_KINDS };
enum { KTK_RUN, KTK_BALL, KTK_SHOW, KTK_OVER };
enum { KTR_NONE, KTR_DOT, KTR_RUNS, KTR_FOUR, KTR_SIX, KTR_CAUGHT, KTR_BOWLED };
enum { KTV_NEW = 1, KTV_HIT = 2, KTV_SWEET = 4, KTV_FOUR = 8, KTV_SIX = 16, KTV_OUT = 32, KTV_RUNS = 64, KTV_MISS = 128, KTV_END = 256, KTV_BOWL = 512, KTV_BOUNCE = 1024 };

typedef struct {
    float a, hold, power, late, dir, far, t, len, stop, to, press, off;  /* late: < 0 too early; far: where it lands, or ends on the grass; stop: where somebody has it; len: seconds until all is known; to, press, off: a computer's */
    int runs, outs, last, man;                                   /* man: who fields it, -1 nobody */
    uint8_t cpu, key, was, swung, hit, air, how, told;
} bats_t;
typedef struct {
    bats_t p[2];
    float t, len, line, turn, swing, at, full;                   /* the ball: len: seconds to the bat; line: where it goes; at: where it bounces, 0 .. 1 */
    float mr[KT_MEN], ma[KT_MEN];                                /* the field: how far, which way */
    int n, of, men;
    uint8_t st, level, kind;
    uint32_t rnd;
} over_t;

/* the ball t seconds after it was let go: to the side, how far before the bat, how high */
static void kt_ball(const over_t *g, float t, float *x, float *out, float *up)
{
    float u = t / g->len, k, pitched = g->line - g->turn;        /* spin: it would have gone there */
    *out = KT_PITCH * (1.0f - u);
    k = u / g->at;
    if (k < 1.0f) {
        *x = 0.45f + (pitched - 0.45f) * k;
        *up = 2.2f * (1.0f - k * k) + 0.05f;
    } else {
        float q = (u - g->at) / (1.0f - g->at);
        *x = pitched + g->turn * q;
        *up = 0.05f + 0.8f * (q < 1.0f ? q * (2.0f - q) : 1.0f);
    }
    if (g->swing != 0.0f) { k = u < 1.0f ? u : 1.0f; *x += g->swing * (k * k - k); }        /* the air takes it out, and brings it back */
}

static void kt_new_ball(over_t *g)
{
    static const float SLOW[KTB_KINDS] = {0.80f, 1.02f, 0.96f, 1.42f, 1.36f}, PACE[3] = {1.18f, 1.0f, 0.88f};
    static const float RUN[KTB_KINDS] = {2.5f, 2.0f, 2.1f, 1.45f, 1.45f};
    static const int8_t SLOT[KT_MEN] = {-60, -44, -28, -12, 10, 25, 41, 57, 0};
    float r = u_rand(&g->rnd);
    int k = (int)(u_next(&g->rnd) % KTB_KINDS);
    if (g->n == 1) k = KTB_MEDIUM;
    g->kind = (uint8_t)k;
    g->len = SLOW[k] * PACE[g->level] * (1.0f + 0.05f * u_rand(&g->rnd));
    g->full = g->t = RUN[k];
    g->line = 0.08f + 0.42f * r;
    g->turn = k == KTB_OFF ? -0.42f - 0.12f * u_rand(&g->rnd) : k == KTB_LEG ? 0.42f + 0.12f * u_rand(&g->rnd) : 0.0f;
    g->swing = k == KTB_SWING ? (u_rand(&g->rnd) > 0.0f ? 1.9f : -1.9f) : 0.0f;
    g->at = 0.70f + 0.08f * u_rand(&g->rnd);
    g->men = g->level == 0 ? 5 : g->level == 1 ? 7 : 8;
    for (int i = 0; i < KT_MEN; i++) {                           /* the field changes all the time */
        g->mr[i] = u_rand(&g->rnd) > -0.1f ? 57.0f + 3.0f * u_rand(&g->rnd) : 29.0f + 4.0f * u_rand(&g->rnd);
        g->ma[i] = (float)SLOT[i] + 5.0f * u_rand(&g->rnd);
    }
    for (int i = 7; i > 0; i--) {                                /* who isn't there: the last ones */
        int j = (int)(u_next(&g->rnd) % (uint32_t)(i + 1));
        float q = g->mr[i]; g->mr[i] = g->mr[j]; g->mr[j] = q;
        q = g->ma[i]; g->ma[i] = g->ma[j]; g->ma[j] = q;
    }
    g->st = KTK_RUN;
    for (int s = 0; s < 2; s++) {
        bats_t *p = &g->p[s];
        p->a = p->hold = p->power = p->late = p->t = p->far = p->len = p->stop = 0.0f;
        p->swung = p->hit = p->air = p->told = 0;
        p->how = KTR_NONE;
        p->was = 1;
        p->last = 0;
        p->man = -1;
        if (p->cpu) {                                            /* it looks for the widest gap, and what the ball will do */
            static const float OFF[3] = {0.160f, 0.084f, 0.042f};
            float wide = -1.0f;
            for (float a = -60.0f; a <= 60.0f; a += 4.0f) {
                float gap = 99.0f;
                for (int i = 0; i < g->men; i++) { float d = u_abs(a - g->ma[i]) + (g->mr[i] < 40.0f ? 3.0f : 0.0f); if (d < gap) gap = d; }
                gap = (gap < 14.0f ? gap : 14.0f) - 0.34f * u_abs(a - u_clamp(g->line * 115.0f, -52.0f, 52.0f));
                gap += 5.0f * u_rand(&g->rnd) * (float)(2 - g->level);
                if (gap > wide) { wide = gap; p->to = a; }
            }
            p->press = u_rand(&g->rnd) > (g->level ? 0.1f : 0.3f) ? 0.78f + 0.05f * u_rand(&g->rnd) : 0.47f + 0.05f * u_rand(&g->rnd);
            p->off = OFF[g->level] * (u_rand(&g->rnd) + u_rand(&g->rnd)) * 0.75f;
        }
    }
}

static void kt_new(over_t *g, int cpu0, int cpu1, int level, int of, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->level = (uint8_t)level;
    g->of = of;
    g->n = 1;
    for (int s = 0; s < 2; s++) {
        bats_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->runs = p->outs = 0;
        p->key = 0;
    }
    kt_new_ball(g);
}

static void kt_turn(over_t *g, int s, int d)
{
    bats_t *p = &g->p[s];
    if (g->st < KTK_SHOW && !p->swung) p->a = u_clamp(p->a + KT_CLICK * (float)d, -KT_AIM, KT_AIM);
}

static float kt_own(const over_t *g) { return u_clamp(g->line * 115.0f, -52.0f, 52.0f); }        /* where such a ball is best hit to */

static float kt_window(const over_t *g) { return g->level == 0 ? 0.20f : g->level == 1 ? 0.15f : 0.12f; }

static float kt_from(float r, float a, float mr, float ma)       /* how far a fielder is from a place */
{
    float x = r * dr_sin(a) - mr * dr_sin(ma), y = r * dr_cos(a) - mr * dr_cos(ma), v = x * x + y * y, l = u_abs(x) > u_abs(y) ? u_abs(x) : u_abs(y);
    if (l < 0.01f) return 0.0f;
    for (int i = 0; i < 4; i++) l = 0.5f * (l + v / l);
    return l;
}

static void kt_field(over_t *g, bats_t *p)       /* what becomes of a hit */
{
    float roll = p->air ? p->far + 12.0f : p->far, first = 1e9f;
    p->stop = roll < KT_ROPE ? roll : KT_ROPE;
    if (p->air && p->far >= KT_ROPE) { p->how = KTR_SIX; p->last = 6; p->stop = p->far; p->len = 1.9f; return; }
    for (int i = 0; i < g->men; i++) {
        float d;
        if (p->air && kt_from(p->far, p->dir, g->mr[i], g->ma[i]) < 8.0f) {
            p->how = KTR_CAUGHT; p->last = -5; p->man = i; p->stop = p->far; p->len = 1.7f;
            return;
        }
        if (g->mr[i] > roll || (p->air && g->mr[i] < p->far)) continue;          /* it goes by him along the grass: */
        d = kt_from(g->mr[i] * dr_cos(p->dir - g->ma[i]), p->dir, g->mr[i], g->ma[i]);
        if (d < (g->mr[i] < 40.0f ? 4.5f : 7.0f) && g->mr[i] < first) { first = g->mr[i]; p->man = i; }
    }
    if (p->man >= 0) { p->stop = first; p->last = first < 40.0f ? 0 : 1; }
    else if (roll >= KT_ROPE) { p->how = KTR_FOUR; p->last = 4; p->len = 1.8f; return; }
    else {                                                       /* somebody has to fetch it */
        float near = 1e9f;
        for (int i = 0; i < g->men; i++) { float d = kt_from(p->stop, p->dir, g->mr[i], g->ma[i]); if (d < near) { near = d; p->man = i; } }
        p->last = p->stop < 14.0f ? 0 : near < 13.0f ? 1 : near < 28.0f ? 2 : 3;
    }
    p->how = p->last ? KTR_RUNS : KTR_DOT;
    p->len = 0.8f + p->stop * 0.016f;
}

static uint32_t kt_swing(over_t *g, bats_t *p)
{
    float w = kt_window(g), e = u_abs(p->late), q, own;
    p->swung = 1;
    p->power = u_clamp(p->hold / KT_FULL, 0.0f, 1.0f);
    if (e > w) return KTV_MISS;
    q = e < w * 0.22f ? 1.0f : 1.0f - 0.62f * (e - w * 0.22f) / (w * 0.78f);
    own = kt_own(g);                                             /* where such a ball wants to go */
    p->dir = p->a + p->late / w * 26.0f;
    q *= 1.0f - 0.55f * u_abs(p->a - own) / 90.0f;
    if (p->power > KT_RED) { q *= 0.80f + 0.18f * u_rand(&g->rnd); p->dir += 22.0f * u_rand(&g->rnd); }
    p->dir = u_clamp(p->dir, -80.0f, 80.0f);
    p->air = p->power > KT_LOFT;
    p->far = p->air ? 10.0f + 78.0f * p->power * q : 6.0f + 160.0f * p->power * q;
    p->hit = 1;
    p->t = 0.0f;
    kt_field(g, p);
    return KTV_HIT | (q > 0.86f ? KTV_SWEET : 0u);
}

static uint32_t kt_step(over_t *g, uint32_t by[2])
{
    int done = 0;
    by[0] = by[1] = 0;
    if (g->st == KTK_OVER) return 0;
    if (g->st == KTK_SHOW) {
        if ((g->t -= STEP) > 0.0f) return 0;
        if (g->n >= g->of) { g->st = KTK_OVER; return KTV_END; }
        g->n++;
        kt_new_ball(g);
        return KTV_NEW;
    }
    {
        uint32_t ev = 0;
        float when;                                              /* until the ball is there: > 0 before */
        if (g->st == KTK_RUN) {
            if ((g->t -= STEP) <= 0.0f) { g->st = KTK_BALL; g->t = 0.0f; ev |= KTV_BOWL; }
        } else {
            float was = g->t / g->len;
            g->t += STEP;
            if (was < g->at && g->t / g->len >= g->at) ev |= KTV_BOUNCE;
        }
        when = g->st == KTK_RUN ? g->t + g->len : g->len - g->t;
        for (int s = 0; s < 2; s++) {
            bats_t *p = &g->p[s];
            if (!p->swung) {
                if (p->cpu) {
                    if (when < 2.0f) p->a += u_clamp(p->to - p->a, -120.0f * STEP, 120.0f * STEP);
                    p->was = 0;
                    p->key = when < p->press * KT_FULL - p->off && when > -p->off;
                }
                if (p->key && !p->was) p->hold += STEP;
                else if (!p->key) {
                    p->was = 0;
                    if (p->hold > 0.03f) { p->late = -when; by[s] |= kt_swing(g, p); }
                    p->hold = p->swung ? p->hold : 0.0f;
                }
            } else if (p->hit && !p->told) {
                p->t += STEP;
                if (p->t >= p->len) {
                    p->told = 1;
                    p->runs += p->last;
                    if (p->last < 0) p->outs++;
                    if (p->runs < 0) p->runs = 0;
                    by[s] |= p->how == KTR_SIX ? KTV_SIX : p->how == KTR_FOUR ? KTV_FOUR : p->how == KTR_CAUGHT ? KTV_OUT : p->last ? KTV_RUNS : KTV_MISS;
                }
            }
            if (!p->hit && !p->told && when < -g->len * 0.09f && when < -kt_window(g)) {         /* past the bat */
                p->told = 1;
                p->swung = 1;
                if (u_abs(g->line) < 0.17f) {
                    p->how = KTR_BOWLED;
                    p->last = -5;
                    p->outs++;
                    p->runs = p->runs > 5 ? p->runs - 5 : 0;
                    by[s] |= KTV_OUT;
                } else { p->how = KTR_DOT; by[s] |= KTV_MISS; }
            }
            done += p->told;
        }
        if (done == 2) { g->st = KTK_SHOW; g->t = 1.6f; }
        return ev;
    }
}
