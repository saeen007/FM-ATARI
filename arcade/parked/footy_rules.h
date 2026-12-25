/* SPDX-License-Identifier: GPL-3.0-or-later
 * FOOTY: the rules (an idea of Junaid Syed's). Set shots at an Australian goal: four posts, 6.4 metres apart. Between the two
 * tall ones is a goal, 6 points; between a tall one and a short one, or off a tall one, a behind, 1 point; else nothing.
 * The knob aims, a key is held for power and let go to kick. The wind is for both the same; it blows the ball about, and the
 * harder the kick the less. Too hard, and it goes anywhere. From NORMAL on the aim shakes, more from far off and while the
 * power builds, and some kicks are from the side, where the gaps look narrower; on HARD the wind comes in gusts.
 * Units: metres, seconds, degrees; 0 is straight at the goal, + is right. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos */

#define FT_GAP 6.4f                      /* from post to post */
#define FT_POST 0.28f                    /* half a post and half a ball */
#define FT_AIM 24                        /* degrees either way */
#define FT_FULL 1.35f                    /* seconds to full power */
#define FT_RED 0.86f                     /* harder than this goes wild */
#define FT_LIMIT 12.0f                   /* seconds to kick */
enum { FTK_AIM, FTK_SHOW, FTK_OVER };
enum { FTP_AIM, FTP_FLY, FTP_DONE };
enum { FTR_NONE, FTR_GOAL, FTR_BEHIND, FTR_POST, FTR_WIDE, FTR_SHORT, FTR_LATE };
enum { FTV_NEW = 1, FTV_KICK = 2, FTV_GOAL = 4, FTV_BEHIND = 8, FTV_POST = 16, FTV_MISS = 32, FTV_WILD = 64, FTV_END = 128 };

typedef struct {
    float a, hold, power, dir, len, v, t, cross, wait, err, press, shake, wind;  /* dir, len, v: the kick; cross: how far out the line is there; shake: of the aim, now; wind: when it was kicked; err, press, wait: a computer's */
    int points, goals, behinds;
    uint8_t cpu, key, was, st, how, wild, said;
} boot_t;
typedef struct {
    boot_t p[2];
    float t, far, wind, from, base, slant, clock;                /* slant: from how far round the side, degrees, + from the right; base: the wind without its gusts; far: to the goal; wind: km/h; from: where it blows to, 0 at the goal, 90 to the right */
    int n, of;
    uint8_t st, level;
    uint32_t rnd;
} foot_t;

static float ft_len(float power) { return 18.0f + 42.0f * power; }
static float ft_speed(float power) { return 16.0f + 10.0f * power; }
static float ft_help(const foot_t *g) { return 0.2f * g->wind * dr_cos(g->from); }          /* metres farther */
static float ft_need(const foot_t *g) { return u_clamp((g->far + 0.8f + 3.2f * u_abs(dr_sin(g->slant)) - ft_help(g) - 18.0f) / 42.0f, 0.0f, 1.0f); }
static float ft_side(const foot_t *g, float wind, float dir, float v, float at)  /* how far to the side, so far out */
{
    float t = at / v;
    return at * dr_sin(dir) / dr_cos(dir) + 0.5f * 0.2f * wind * dr_sin(g->from) * t * t;
}
static float ft_against(const foot_t *g, float v) { return -ft_side(g, g->wind, 0.0f, v, g->far) / g->far * 57.3f; }        /* where to aim, about */
/* a place at the goal, as the kicker sees it: so far along the line to the right of its middle, so far in front of it */
static void ft_place(const foot_t *g, float along, float front, float *x, float *out)
{
    float c = dr_cos(g->slant), n = dr_sin(g->slant);
    *x = along * c + front * n;
    *out = g->far + along * n - front * c;
}
static float ft_limit(const foot_t *g) { return g->level == 2 ? 8.0f : FT_LIMIT; }

static void ft_air(foot_t *g)            /* the gusts, the shaking hands */
{
    static const float SHAKE[3] = {0.0f, 4.4f, 5.6f};
    g->clock += STEP;
    if (g->clock > 720.0f) g->clock = 0.0f;
    if (g->level == 2) g->wind = g->base * (1.0f + 0.5f * dr_sin(g->clock * 80.0f) + 0.15f * dr_sin(g->clock * 190.0f));
    for (int s = 0; s < 2; s++) {
        boot_t *p = &g->p[s];
        float c = g->clock * 1.0f + 1.7f * (float)s;
        p->shake = SHAKE[g->level] * g->far / 38.0f * (1.0f + 0.8f * u_clamp(p->hold / FT_FULL, 0.0f, 1.0f)) * (dr_sin(c * 170.0f) + 0.6f * dr_sin(c * 290.0f)) * 0.75f;
    }
}

static void ft_spot(foot_t *g)
{
    static const float MOST[3] = {12.0f, 23.0f, 25.0f}, SLANT[3] = {0.0f, 42.0f, 56.0f};
    float most = MOST[g->level];
    g->base = (float)(int)(most * (0.6f + 0.4f * u_rand(&g->rnd)) + 0.5f);
    g->wind = g->level == 2 ? g->base * 1.65f : g->base;         /* (at its worst, for the distance) */
    g->from = u_rand(&g->rnd) > 0.0f ? 90.0f : 270.0f;           /* across; on HARD from anywhere */
    if (g->level == 2) g->from += 65.0f * u_rand(&g->rnd);
    if (g->from >= 360.0f) g->from -= 360.0f;
    g->far = (float)(int)(39.0f + 10.0f * u_rand(&g->rnd));
    g->slant = 0.0f;
    if (g->n == 1) g->far = 28.0f;                               /* the first one is easy */
    else if (g->level && u_rand(&g->rnd) > -0.3f) {              /* from the side, and then not from so far */
        g->slant = SLANT[g->level] * (0.7f + 0.3f * u_rand(&g->rnd)) * (u_rand(&g->rnd) > 0.0f ? 1.0f : -1.0f);
        g->far -= 0.12f * u_abs(g->slant);
        if (g->far < 26.0f) g->far = 26.0f;
        g->far = (float)(int)g->far;
    }
    while (ft_need(g) > 0.74f) g->far -= 1.0f;
    g->wind = g->base;
    g->st = FTK_AIM;
    g->t = ft_limit(g);
    for (int s = 0; s < 2; s++) {
        boot_t *p = &g->p[s];
        p->a = p->hold = p->t = p->cross = p->power = p->shake = p->wind = 0.0f;
        p->st = FTP_AIM;
        p->how = FTR_NONE;
        p->wild = p->said = 0;
        p->was = 1;
        if (p->cpu) {                    /* it knows the wind, about, and lets go about when it should */
            static const float OFF[3] = {17.0f, 8.5f, 4.5f}, LATE[3] = {0.13f, 0.09f, 0.06f};
            p->press = u_clamp(ft_need(g) + 0.10f, 0.0f, FT_RED - 0.05f) + LATE[g->level] * 0.5f * (u_rand(&g->rnd) + u_rand(&g->rnd));
            p->err = OFF[g->level] * 0.5f * (u_rand(&g->rnd) + u_rand(&g->rnd));
            p->wait = 1.6f + 0.8f * u_rand(&g->rnd);
        }
    }
}

static void ft_new(foot_t *g, int cpu0, int cpu1, int level, int of, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->level = (uint8_t)level;
    g->of = of;
    g->n = 1;
    g->clock = 4.0f + 4.0f * u_rand(&g->rnd);
    for (int s = 0; s < 2; s++) {
        boot_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->points = p->goals = p->behinds = 0;
        p->key = 0;
    }
    ft_spot(g);
}

static void ft_turn(foot_t *g, int s, int d)     /* a degree a click */
{
    boot_t *p = &g->p[s];
    if (g->st == FTK_AIM && p->st == FTP_AIM) p->a = u_clamp(p->a + (float)d, -(float)FT_AIM, (float)FT_AIM);
}

static uint32_t ft_kick(foot_t *g, boot_t *p)
{
    float x, out, rel[4], line;
    p->power = u_clamp(p->hold / FT_FULL, 0.0f, 1.0f);
    p->dir = p->a + p->shake;
    p->wind = g->wind;
    p->wild = p->power > FT_RED;
    if (p->wild) {
        float q = (p->power - FT_RED) / (1.0f - FT_RED), r = u_rand(&g->rnd);
        p->dir += (r < 0.0f ? -1.0f : 1.0f) * (3.0f + 13.0f * q * u_abs(r));
    }
    p->len = ft_len(p->power) + ft_help(g);
    if (p->len < 8.0f) p->len = 8.0f;
    p->v = ft_speed(p->power);
    line = g->far;                                               /* where it meets the goal line */
    for (int i = 0; i < 4; i++) line = u_clamp(g->far + ft_side(g, p->wind, p->dir, p->v, line) * dr_sin(g->slant) / dr_cos(g->slant), 10.0f, 90.0f);
    p->cross = line;
    p->how = FTR_NONE;
    for (int i = 0; i < 4; i++) {                                /* past which side of each post? */
        ft_place(g, ((float)i - 1.5f) * FT_GAP, 0.0f, &x, &out);
        rel[i] = ft_side(g, p->wind, p->dir, p->v, out) - x;
        if ((i == 1 || i == 2) && u_abs(rel[i]) < FT_POST) p->how = FTR_POST;
        if ((i == 0 || i == 3) && u_abs(rel[i]) < FT_POST) p->how = FTR_WIDE;
    }
    if (p->how == FTR_NONE) p->how = rel[0] < 0.0f || rel[3] > 0.0f ? FTR_WIDE : rel[1] > 0.0f && rel[2] < 0.0f ? FTR_GOAL : FTR_BEHIND;
    if (p->len < line) p->how = FTR_SHORT;
    p->st = FTP_FLY;
    p->t = 0.0f;
    return FTV_KICK | (p->wild ? FTV_WILD : 0u);
}

static uint32_t ft_step(foot_t *g, uint32_t by[2])
{
    int done = 0;
    by[0] = by[1] = 0;
    if (g->st == FTK_OVER) return 0;
    if (g->st == FTK_SHOW) {
        if ((g->t -= STEP) > 0.0f) return 0;
        if (g->n >= g->of) { g->st = FTK_OVER; return FTV_END; }
        g->n++;
        ft_spot(g);
        return FTV_NEW;
    }
    g->t -= STEP;
    ft_air(g);
    for (int s = 0; s < 2; s++) {
        boot_t *p = &g->p[s];
        if (p->st == FTP_AIM) {
            if (p->cpu) {
                p->key = 0;
                if (p->wait > 0.0f) {
                    const boot_t *o = &g->p[!s];
                    if (o->cpu || o->st != FTP_AIM || p->wait > 1.0f || g->t < 3.4f) p->wait -= STEP;        /* a person kicks first: its kick would tell of the wind */
                    if (p->wait < 1.0f) p->a += u_clamp(ft_against(g, ft_speed(p->press)) * (g->level ? 1.0f : 0.7f) + p->err - p->a, -30.0f * STEP, 30.0f * STEP);
                } else if (p->hold < p->press * FT_FULL) p->key = 1;
                if (p->wait <= 0.0f) p->was = 0;
            }
            if (p->key && !p->was) p->hold += STEP;              /* (a key still held from the last kick doesn't count) */
            else if (!p->key) {
                p->was = 0;
                if (p->hold > 0.04f) by[s] |= ft_kick(g, p);
                else p->hold = 0.0f;
            }
            if (p->st == FTP_AIM && p->hold > FT_FULL * 1.12f) by[s] |= ft_kick(g, p);
            if (p->st == FTP_AIM && g->t <= 0.0f) {
                if (p->hold > 0.0f) by[s] |= ft_kick(g, p);
                else { p->st = FTP_DONE; p->how = FTR_LATE; p->t = 0.0f; by[s] |= FTV_MISS; }
            }
        } else {
            p->t += STEP;
            if (p->st == FTP_FLY && !p->said && p->t * p->v >= (p->how == FTR_SHORT ? p->len : p->cross)) {
                p->said = 1;
                if (p->how == FTR_GOAL) { p->goals++; p->points += 6; by[s] |= FTV_GOAL; }
                else if (p->how == FTR_BEHIND || p->how == FTR_POST) { p->behinds++; p->points++; by[s] |= p->how == FTR_POST ? FTV_POST : FTV_BEHIND; }
                else by[s] |= FTV_MISS;
            }
            if (p->st == FTP_FLY && p->said && p->t * p->v >= p->len) p->st = FTP_DONE;
        }
        done += p->st == FTP_DONE;
    }
    if (done == 2) { g->st = FTK_SHOW; g->t = 1.7f; }
    return 0;
}
