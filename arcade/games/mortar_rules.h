/* SPDX-License-Identifier: GPL-3.0-or-later
 * MORTAR: the rules. Two snails on either side of a mountain take turns to lob slime over it. The knob sets how steep,
 * the time a trigger is held sets how hard; the wind changes every turn, and every hit digs a hole.
 * Units: pixels and seconds; y grows downwards; the ground is the height of each of 240 columns. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos */

#define MR_W 240
#define MR_FLOOR 232
#define MR_G 110.0f
#define MR_HOLE 17
#define MR_TURN 25.0f                    /* seconds to shoot */
enum { MK_READY, MK_AIM, MK_FLY, MK_BOOM, MK_WON, MK_OVER };
enum { MREV_FIRE = 1, MREV_BOOM = 2, MREV_HURT = 4, MREV_TURN = 8, MREV_ROUND = 16, MREV_END = 32, MREV_LOST = 64 };

typedef struct { float x, y, a, want, pow; int16_t hp; uint8_t trig, was, cpu; float ca, cp, miss, wait; } snail_t;    /* a: 5 flat .. 85 steep */
typedef struct {
    snail_t p[2];
    uint8_t h[MR_W];
    float x, y, vx, vy, t, wind;         /* the slime in the air */
    uint8_t st, who, level, gale, to, score[2], round, win, first;
    int16_t hurt[2];
    uint32_t rnd;
} mortar_t;

static float mr_ground(const mortar_t *g, float x)
{
    int i = (int)x;
    return (float)g->h[i < 0 ? 0 : i >= MR_W ? MR_W - 1 : i];
}

static void mr_land(mortar_t *g, float base, float tall)
{
    float a = 360.0f * (u_rand(&g->rnd) + 1.0f), b = 360.0f * (u_rand(&g->rnd) + 1.0f), mid = 120.0f + 22.0f * u_rand(&g->rnd), wide = 46.0f + 14.0f * u_rand(&g->rnd);
    for (int i = 0; i < MR_W; i++) {
        float d = u_abs((float)i - mid) / wide, m = d < 1.0f ? (1.0f - d * d) * (1.0f - d * d) : 0.0f;
        float y = base - tall * m - 7.0f * dr_sin(a + 2.6f * (float)i) - 3.5f * dr_sin(b + 7.1f * (float)i);
        g->h[i] = (uint8_t)u_clamp(y, 60.0f, (float)MR_FLOOR);
    }
    for (int s = 0; s < 2; s++) {                        /* a level spot for each snail */
        int c = s ? 212 : 28;
        g->p[s].x = (float)c;
        for (int i = c - 9; i <= c + 9; i++) g->h[i] = g->h[c];
        g->p[s].y = (float)g->h[c];
        g->p[s].hp = 100;
    }
}

static void mr_turn(mortar_t *g, int who)
{
    static const float GALE[3] = {0.0f, 16.0f, 34.0f};
    g->who = (uint8_t)who;
    g->st = MK_AIM;
    g->t = MR_TURN;
    g->wind = GALE[g->gale] * u_rand(&g->rnd);
    g->p[who].pow = 0.0f;
    g->p[who].was = 1;                                   /* (a key still held from before doesn't count) */
    g->p[who].wait = 0.9f;
    g->p[who].cp = 0.0f;
}

static void mr_round(mortar_t *g)
{
    mr_land(g, 196.0f, 62.0f + 26.0f * u_rand(&g->rnd));
    for (int s = 0; s < 2; s++) { g->p[s].a = g->p[s].want = 55.0f; g->p[s].pow = 0.0f; g->p[s].miss = 1.0f; }
    g->st = MK_READY;
    g->t = 1.6f;
    g->wind = 0.0f;
    g->who = g->first;
}

static void mr_new(mortar_t *g, int cpu0, int cpu1, int level, int to, int gale, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->to = (uint8_t)to;
    g->gale = (uint8_t)gale;
    g->score[0] = g->score[1] = g->win = 0;
    g->round = 1;
    g->first = (uint8_t)(u_rand(&g->rnd) > 0.0f);
    g->p[0].cpu = (uint8_t)cpu0;
    g->p[1].cpu = (uint8_t)cpu1;
    g->p[0].trig = g->p[1].trig = 0;
    mr_round(g);
}

static void mr_aim(mortar_t *g, int s, float d) { g->p[s].want = u_clamp(g->p[s].want + d, 5.0f, 88.0f); }

static void mr_shot(const mortar_t *g, int s, float a, float pow, float *x, float *y, float *vx, float *vy)
{
    float dir = s ? -1.0f : 1.0f, v = 55.0f + 135.0f * pow, c = dr_cos(a), n = dr_sin(a);
    *x = g->p[s].x + dir * c * 13.0f;
    *y = g->p[s].y - 9.0f - n * 13.0f;
    *vx = dir * c * v;
    *vy = -n * v;
}

/* where a shot comes down; 0: off the world */
static int mr_fly(const mortar_t *g, float *x, float *y, float vx, float vy, float dt)
{
    for (int i = 0; i < 600; i++) {
        vx += g->wind * dt;
        vy += MR_G * dt;
        *x += vx * dt;
        *y += vy * dt;
        if (*x < 0.0f || *x >= (float)MR_W) return 0;
        for (int s = 0; s < 2; s++) if (u_abs(*x - g->p[s].x) < 8.0f && *y > g->p[s].y - 14.0f && *y < g->p[s].y) return 1;
        if (*y >= mr_ground(g, *x)) return 1;
    }
    return 0;
}

static void mr_find(mortar_t *g, int s)                  /* a computer player tries shots in its head, then its hand shakes */
{
    static const float SHAKE[3] = {2.6f, 1.4f, 0.6f};
    const snail_t *o = &g->p[!s];
    float top = 1e9f, k = SHAKE[g->level] * g->p[s].miss;
    for (float a = 35.0f; a <= 80.0f; a += 5.0f)
        for (float pw = 0.2f; pw <= 1.0f; pw += 0.04f) {
            float x, y, vx, vy, d;
            mr_shot(g, s, a, pw, &x, &y, &vx, &vy);
            if (!mr_fly(g, &x, &y, vx, vy, 0.03f)) continue;
            d = u_abs(x - o->x) + 0.4f * u_abs(y - o->y + 6.0f);
            if (d < top) { top = d; g->p[s].ca = a; g->p[s].cp = pw; }
        }
    if (top > 1e8f) { g->p[s].ca = 60.0f; g->p[s].cp = 0.6f; }
    g->p[s].ca = u_clamp(g->p[s].ca + 7.0f * k * u_rand(&g->rnd), 10.0f, 86.0f);
    g->p[s].cp = u_clamp(g->p[s].cp + 0.10f * k * u_rand(&g->rnd), 0.08f, 0.98f);
    g->p[s].miss *= 0.85f;                                /* it gets its eye in */
}

static uint32_t mr_boom(mortar_t *g)
{
    uint32_t ev = MREV_BOOM;
    int32_t cx = (int32_t)g->x, r2 = MR_HOLE * MR_HOLE, w = 0;
    for (int32_t i = -MR_HOLE; i <= MR_HOLE; i++) {
        float deep;
        if (cx + i < 0 || cx + i >= MR_W) continue;
        while ((w + 1) * (w + 1) + i * i <= r2) w++;
        while (w > 0 && w * w + i * i > r2) w--;
        deep = u_clamp(g->y + (float)w, 0.0f, (float)MR_FLOOR);
        if ((float)g->h[cx + i] < deep) g->h[cx + i] = (uint8_t)deep;    /* what was over the hole falls in */
    }
    for (int s = 0; s < 2; s++) {
        float dx = g->x - g->p[s].x, dy = g->y - (g->p[s].y - 6.0f), d2 = dx * dx + dy * dy, d = u_abs(dx) > u_abs(dy) ? u_abs(dx) + 0.4f * u_abs(dy) : u_abs(dy) + 0.4f * u_abs(dx);
        int hurt = 0;
        if (d2 < 30.0f * 30.0f) hurt = d < 11.0f ? 45 : (int)(45.0f * u_clamp((32.0f - d) / 21.0f, 0.1f, 1.0f));
        g->hurt[s] = (int16_t)hurt;
        g->p[s].hp = (int16_t)(g->p[s].hp - hurt);
        if (g->p[s].hp < 0) g->p[s].hp = 0;
        if (hurt) ev |= MREV_HURT;
    }
    g->st = MK_BOOM;
    g->t = 1.1f;
    return ev;
}

static uint32_t mr_step(mortar_t *g)
{
    snail_t *p = &g->p[g->who];
    for (int s = 0; s < 2; s++) {
        float to = mr_ground(g, g->p[s].x);
        g->p[s].a += u_clamp(g->p[s].want - g->p[s].a, -0.6f, 0.6f);
        if (g->p[s].y < to) { g->p[s].y += 90.0f * STEP; if (g->p[s].y > to) g->p[s].y = to; }   /* down into the hole */
    }
    switch (g->st) {
    case MK_READY:
        if ((g->t -= STEP) > 0.0f) return 0;
        mr_turn(g, g->who);
        return MREV_TURN;
    case MK_AIM:
        if (p->cpu) {
            p->trig = 0;
            if (p->wait > 0.0f) { p->wait -= STEP; if (p->wait <= 0.0f) { mr_find(g, g->who); p->want = p->ca; } }
            else if (p->a == p->want) p->trig = p->pow < p->cp;
        }
        if (p->trig && !p->was) {
            p->pow += STEP / 1.5f;
            if (p->pow >= 1.0f) p->pow = 1.0f;
        }
        if ((!p->trig && p->pow > 0.0f) || p->pow >= 1.0f) {     /* let go, or as hard as it goes */
            mr_shot(g, g->who, p->a, p->pow, &g->x, &g->y, &g->vx, &g->vy);
            g->st = MK_FLY;
            return MREV_FIRE;
        }
        if (!p->trig) p->was = 0;
        if ((g->t -= STEP) <= 0.0f) { mr_turn(g, !g->who); return MREV_TURN; }
        return 0;
    case MK_FLY:
        g->vx += g->wind * STEP;
        g->vy += MR_G * STEP;
        g->x += g->vx * STEP;
        g->y += g->vy * STEP;
        for (int s = 0; s < 2; s++)
            if (u_abs(g->x - g->p[s].x) < 8.0f && g->y > g->p[s].y - 14.0f && g->y < g->p[s].y) return mr_boom(g);
        if (g->x < 0.0f || g->x >= (float)MR_W) {
            g->hurt[0] = g->hurt[1] = 0;
            g->st = MK_BOOM;
            g->t = 0.7f;
            g->y = -99.0f;
            return MREV_LOST;
        }
        return g->y >= mr_ground(g, g->x) ? mr_boom(g) : 0;
    case MK_BOOM:
        if ((g->t -= STEP) > 0.0f) return 0;
        p->pow = 0.0f;
        if (g->p[0].hp && g->p[1].hp) { mr_turn(g, !g->who); return MREV_TURN; }
        if (g->p[0].hp || g->p[1].hp) g->score[!g->p[0].hp]++;   /* (both at once: nobody's) */
        g->st = MK_WON;
        g->t = 1.8f;
        return MREV_ROUND;
    case MK_WON:
        if ((g->t -= STEP) > 0.0f) return 0;
        for (int s = 0; s < 2; s++) if (g->score[s] >= g->to) { g->win = (uint8_t)(1 + s); g->st = MK_OVER; return MREV_END; }
        g->round++;
        g->first ^= 1u;
        mr_round(g);
        return 0;
    default:
        return 0;
    }
}
