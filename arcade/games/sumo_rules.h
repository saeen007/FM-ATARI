/* SPDX-License-Identifier: GPL-3.0-or-later
 * SUMO: the rules. Two spinning tops on a round table that shrinks. A top always drifts the way it points; a held
 * trigger slows it and winds up a shove, let go it darts. The one that leaves the table loses the round.
 * Units: pixels and seconds from the table's middle; heading 0 is up, clockwise, in degrees. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define SU_R 11.0f                       /* a top's radius */
#define SU_SMALL 0.38f                   /* what the table shrinks to, of its first size; to nothing after 45 s */
enum { SK_READY, SK_FIGHT, SK_FALL, SK_OVER };
enum { SEV_BUMP = 1, SEV_DART = 2, SEV_FALL = 4, SEV_FULL = 8, SEV_GO = 16, SEV_END = 32 };

typedef struct {
    float x, y, vx, vy, a, want, wind, dart, think, slip;   /* wind: the shove, 0..1; dart: still darting; slip: the pilot's error */
    uint8_t trig, cpu, off;
} top_t;
typedef struct {
    top_t p[2];
    float r0, r, t, clock, hit, hx, hy;  /* the table's first size, and now; hit: how hard the last bump was, and where */
    uint8_t st, level, ice, to, score[2], round, win;
    uint32_t rnd;
} sumo_t;

static float su_len(float x, float y)
{
    float a = u_abs(x), b = u_abs(y), v = a > b ? a + 0.4f * b : b + 0.4f * a, s = x * x + y * y;
    if (v < 0.001f) return 0.0f;
    v = 0.5f * (v + s / v);
    return 0.5f * (v + s / v);
}

static void su_ready(sumo_t *g)
{
    for (int i = 0; i < 2; i++) {
        top_t *p = &g->p[i];
        p->x = i ? g->r0 * 0.55f : -g->r0 * 0.55f;
        p->y = p->vx = p->vy = p->wind = p->dart = 0.0f;
        p->a = p->want = i ? 270.0f : 90.0f;
        p->think = 0.2f + 0.15f * u_rand(&g->rnd);
        p->slip = 0.0f;
        p->trig = p->off = 0;
    }
    g->r = g->r0;
    g->clock = 0.0f;
    g->st = SK_READY;
    g->t = 1.4f;
}

static void su_new(sumo_t *g, float r, int cpu0, int cpu1, int level, int to, int ice, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->r0 = r;
    g->level = (uint8_t)level;
    g->to = (uint8_t)to;
    g->ice = (uint8_t)ice;
    g->score[0] = g->score[1] = g->win = 0;
    g->round = 1;
    g->hit = 0.0f;
    g->p[0].cpu = (uint8_t)cpu0;
    g->p[1].cpu = (uint8_t)cpu1;
    su_ready(g);
}

static void su_turn(sumo_t *g, int s, float d) { if (g->st == SK_FIGHT) g->p[s].want += d; }

static void su_think(sumo_t *g, int s)   /* a computer player: away from the edge first, else at the other one */
{
    static const float LOOK[3] = {0.30f, 0.17f, 0.09f}, OFF[3] = {26.0f, 15.0f, 7.0f}, BOLD[3] = {26.0f, 31.0f, 35.0f};
    top_t *p = &g->p[s], *o = &g->p[!s];
    float ox, oy, far, d = su_len(p->x, p->y), out = d > 1.0f ? (p->x * p->vx + p->y * p->vy) / d : 0.0f, to;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = LOOK[g->level] * (1.0f + 0.35f * u_rand(&g->rnd));
    p->slip = OFF[g->level] * u_rand(&g->rnd);
    if (d + out * 0.45f > g->r - (g->level == 2u ? 14.0f : 11.0f)) {
        to = dr_face(-p->x - p->vx * 0.3f, -p->y - p->vy * 0.3f);
        p->trig = 0;                                     /* (a wound shove takes it there) */
    } else {
        ox = o->x + o->vx * 0.15f - p->x;
        oy = o->y + o->vy * 0.15f - p->y;
        far = su_len(ox, oy);
        to = dr_face(ox, oy) + p->slip;
        p->trig = far < 95.0f && !(p->wind > 0.35f + 0.3f * (u_rand(&g->rnd) + 1.0f) && far < BOLD[g->level] * 2.0f);
    }
    while (to - p->a > 180.0f) to -= 360.0f;
    while (to - p->a < -180.0f) to += 360.0f;
    p->want = to;
}

static uint32_t su_step(sumo_t *g)
{
    uint32_t ev = 0;
    float push = g->ice ? 34.0f : 76.0f, drag = g->ice ? 0.65f : 1.6f, dx, dy, d;
    if (g->st == SK_OVER) return 0;
    if (g->st == SK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = SK_FIGHT;
        return SEV_GO;
    }
    g->clock += STEP;
    if (g->st == SK_FIGHT) {
        g->r = g->r0 * u_clamp(1.0f - (g->clock - 5.0f) * 0.02f, SU_SMALL, 1.0f);
        if (g->clock > 45.0f) g->r = g->r0 * u_clamp(SU_SMALL - (g->clock - 45.0f) * 0.02f, 0.0f, 1.0f);     /* no one holds the middle for ever */
    }
    for (int i = 0; i < 2; i++) {
        top_t *p = &g->p[i];
        float s, c;
        if (!p->off && g->st == SK_FIGHT) {
            if (p->cpu) su_think(g, i);
            p->a += u_clamp(p->want - p->a, -2.0f, 2.0f);        /* 500 degrees a second at most */
            if (p->a == p->want) {
                while (p->a >= 360.0f) p->a -= 360.0f;
                while (p->a < 0.0f) p->a += 360.0f;
                p->want = p->a;
            }
            s = dr_sin(p->a);
            c = -dr_cos(p->a);
            if (p->trig) {
                if (p->wind < 1.0f && (p->wind += STEP / 0.9f) >= 1.0f) { p->wind = 1.0f; ev |= SEV_FULL; }
            } else if (p->wind > 0.0f) {
                float v = (40.0f + 115.0f * p->wind) * (g->ice ? 0.55f : 1.0f);
                p->vx = p->vx * 0.4f + s * v;
                p->vy = p->vy * 0.4f + c * v;
                p->dart = 0.12f + 0.2f * p->wind;
                p->wind = 0.0f;
                ev |= SEV_DART;
            }
            p->vx += s * push * (p->trig ? 0.2f : 1.0f) * STEP;
            p->vy += c * push * (p->trig ? 0.2f : 1.0f) * STEP;
        }
        if (p->dart > 0.0f) p->dart -= STEP;
        p->vx -= p->vx * drag * STEP;
        p->vy -= p->vy * drag * STEP;
        p->x += p->vx * STEP;
        p->y += p->vy * STEP;
    }
    dx = g->p[1].x - g->p[0].x;
    dy = g->p[1].y - g->p[0].y;
    d = su_len(dx, dy);
    if (!g->p[0].off && !g->p[1].off && d < 2.0f * SU_R) {
        float nx = d > 0.01f ? dx / d : 1.0f, ny = d > 0.01f ? dy / d : 0.0f, over = SU_R - d * 0.5f, near;
        for (int i = 0; i < 2; i++) {                    /* apart */
            g->p[i].x += (i ? over : -over) * nx;
            g->p[i].y += (i ? over : -over) * ny;
        }
        near = (g->p[0].vx - g->p[1].vx) * nx + (g->p[0].vy - g->p[1].vy) * ny;
        if (near > 0.0f) {                               /* they swap their speeds along the line, and spin gives a kick more */
            float kick = near * 0.9f + 14.0f;
            for (int i = 0; i < 2; i++) {
                float k = (g->p[!i].dart > 0.0f && g->p[i].dart <= 0.0f ? 1.3f : g->p[i].dart > 0.0f && g->p[!i].dart <= 0.0f ? 0.6f : 1.0f) * kick;
                if (g->p[i].wind > 0.0f) { k *= 1.15f; g->p[i].wind *= 0.5f; }       /* caught winding up */
                g->p[i].vx += (i ? k : -k) * nx;
                g->p[i].vy += (i ? k : -k) * ny;
            }
            g->hit = near;
            g->hx = (g->p[0].x + g->p[1].x) * 0.5f;
            g->hy = (g->p[0].y + g->p[1].y) * 0.5f;
            ev |= SEV_BUMP;
        }
    }
    if (g->st == SK_FIGHT) {
        for (int i = 0; i < 2; i++) g->p[i].off = su_len(g->p[i].x, g->p[i].y) > g->r + 1.0f;
        if (g->p[0].off || g->p[1].off) {
            if (!(g->p[0].off && g->p[1].off)) g->score[g->p[0].off]++;     /* (both at once: nobody's) */
            g->st = SK_FALL;
            g->t = 1.5f;
            ev |= SEV_FALL;
        }
    } else if ((g->t -= STEP) <= 0.0f) {
        for (int i = 0; i < 2; i++)
            if (g->score[i] >= g->to) { g->win = (uint8_t)(1 + i); g->st = SK_OVER; return ev | SEV_END; }
        g->round++;
        su_ready(g);
    }
    return ev;
}
