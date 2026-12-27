/* SPDX-License-Identifier: GPL-3.0-or-later
 * BOXING: the rules. Two in a ring, seen from above, always face to face. The knob takes a boxer round the other one,
 * clockwise or against; one key is the left fist, the other the right. Who isn't punching has the gloves up, and they stop
 * what comes from the front: so get round them, or hit while the other one swings. Punches cost breath. Down means a count
 * to ten, and the keys, fast, to get up. Units: pixels, seconds, degrees; heading 0 is up, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define BX_X0 42.0f                      /* where a boxer's middle can be */
#define BX_X1 198.0f
#define BX_Y0 62.0f
#define BX_Y1 200.0f
#define BX_NEAR 59.0f                    /* they stand so far apart */
#define BX_REACH 78.0f
#define BX_CLICK 12.5f                    /* pixels round for a click of the knob */
#define BX_DANCE 245.0f                  /* a second at most */
#define BX_FACE 95.0f                   /* degrees a second: it takes a moment to face who has moved */
#define BX_HIT 0.12f                     /* a punch lands after so long, */
#define BX_HOME 0.34f                    /* and the glove is back after so long */
#define BX_GUARD 42.0f                   /* the gloves cover so far to each side */
#define BX_SWING 22.0f                   /* a punch comes from so far to its side */
#define BX_ROUND 45.0f
enum { BXK_READY, BXK_BOX, BXK_DOWN, BXK_BELL, BXK_OVER };
enum { BXV_GO = 1, BXV_PUNCH = 2, BXV_BLOCK = 4, BXV_CLEAN = 8, BXV_COUNTER = 16, BXV_MISS = 32, BXV_DOWN = 64, BXV_UP = 128, BXV_KO = 256, BXV_BELL = 512, BXV_END = 1024, BXV_COUNT = 2048, BXV_TIRED = 4096 };

typedef struct {
    float x, y, vx, vy, a, side;         /* a: facing; side: pixels still to go round, + clockwise */
    float arm[2], health, breath, hurt, think, plan;             /* arm: seconds since that punch began, < 0: home; hurt: just hit */
    int points, downs, up, need;         /* up, need: presses to get up */
    uint8_t cpu, key[2], was[2], weak[2], hitby, clean;
} boxer_t;
typedef struct {
    boxer_t p[2];
    float t, time, count, hx, hy;
    int round, rounds, win, how;         /* win: 1 left, 2 right, 0 nobody; how: 1 knocked out, 0 on points */
    uint8_t st, level, down;
    uint32_t rnd;
} bout_t;

static float bx_off(float to, float from)
{
    float d = to - from;
    while (d > 180.0f) d -= 360.0f;
    while (d < -180.0f) d += 360.0f;
    return d;
}

static float bx_len(float x, float y)
{
    float s = x * x + y * y, a = u_abs(x), b = u_abs(y), v = a > b ? a + 0.4f * b : b + 0.4f * a;
    if (v < 0.01f) return 0.01f;
    v = 0.5f * (v + s / v);
    return 0.5f * (v + s / v);
}

static void bx_corners(bout_t *g)
{
    for (int s = 0; s < 2; s++) {
        boxer_t *p = &g->p[s];
        p->x = s ? 172.0f : 68.0f;
        p->y = 130.0f;
        p->vx = p->vy = p->side = p->hurt = 0.0f;
        p->a = s ? 270.0f : 90.0f;
        p->arm[0] = p->arm[1] = -1.0f;
        p->was[0] = p->was[1] = 1;
        p->breath = 1.0f;
        p->think = 0.2f;
        p->plan = 0.0f;
    }
}

static void bx_new(bout_t *g, int cpu0, int cpu1, int level, int rounds, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->level = (uint8_t)level;
    g->rounds = rounds;
    g->round = 1;
    g->st = BXK_READY;
    g->t = 2.4f;
    g->time = BX_ROUND;
    g->win = g->how = 0;
    g->hx = g->hy = g->count = 0.0f;
    g->down = 0;
    for (int s = 0; s < 2; s++) {
        boxer_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->health = 100.0f;
        p->points = p->downs = p->up = p->need = 0;
        p->key[0] = p->key[1] = p->weak[0] = p->weak[1] = p->hitby = p->clean = 0;
    }
    bx_corners(g);
}

static void bx_turn(bout_t *g, int s, int d)
{
    boxer_t *p = &g->p[s];
    if (g->st != BXK_BOX) return;
    if ((d > 0) != (p->side > 0.0f)) p->side = 0.0f;             /* the other way: at once */
    p->side = u_clamp(p->side + BX_CLICK * (float)d, -95.0f, 95.0f);
}

static int bx_open(const boxer_t *p) { return p->arm[0] >= 0.0f || p->arm[1] >= 0.0f; }  /* no guard while it punches */

/* how a punch with that fist would arrive now: how far round the other one's front, 0 .. 180 */
static float bx_angle(const boxer_t *p, const boxer_t *o, int fist)
{
    float q = bx_off(dr_face(p->x - o->x, p->y - o->y), o->a) + (fist ? -BX_SWING : BX_SWING);
    return u_abs(q);
}

static void bx_pilot(bout_t *g, int s)
{
    static const float LOOK[3] = {0.34f, 0.20f, 0.11f}, KEEN[3] = {0.40f, 0.62f, 0.86f};
    boxer_t *p = &g->p[s];
    const boxer_t *o = &g->p[!s];
    float r = u_rand(&g->rnd), d;
    int fist, open;
    p->key[0] = p->key[1] = 0;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = LOOK[g->level] * (1.0f + 0.4f * r);
    d = bx_len(o->x - p->x, o->y - p->y);
    fist = bx_angle(p, o, 1) > bx_angle(p, o, 0);
    open = bx_open(o) || bx_angle(p, o, fist) > BX_GUARD + 4.0f;
    if (p->plan <= 0.0f || u_rand(&g->rnd) > 0.86f) {            /* round, for a while, one way or the other; sometimes it stands */
        p->plan = 0.5f + 0.6f * (0.5f + 0.5f * u_rand(&g->rnd));
        r = u_rand(&g->rnd);
        if (r > -0.55f + 0.2f * (float)(2 - g->level)) bx_turn(g, s, (u_rand(&g->rnd) > 0.0f ? 1 : -1) * (3 + (int)(u_next(&g->rnd) % (uint32_t)(3 + 2 * g->level))));
    }
    p->plan -= p->think;
    if (d > BX_REACH - 3.0f || p->breath < 0.22f) return;
    r = 0.5f + 0.5f * u_rand(&g->rnd);
    if (open ? r < KEEN[g->level] : r < 0.13f - 0.03f * (float)g->level) { p->key[fist] = 1; p->was[fist] = 0; }
}

static uint32_t bx_land(bout_t *g, int s, int fist)      /* the fist is there */
{
    boxer_t *p = &g->p[s], *o = &g->p[!s];
    float dx = o->x - p->x, dy = o->y - p->y, d = bx_len(dx, dy), push, hit;
    int open = bx_open(o);
    if (d > BX_REACH || u_abs(bx_off(dr_face(dx, dy), p->a)) > 42.0f) return BXV_MISS;
    g->hx = o->x - dx / d * 17.0f;
    g->hy = o->y - dy / d * 17.0f;
    if (!open && bx_angle(p, o, fist) < BX_GUARD) {              /* on the gloves */
        o->health -= p->weak[fist] ? 0.0f : 0.8f;
        o->vx += dx / d * 60.0f; o->vy += dy / d * 60.0f;
        p->breath = u_clamp(p->breath - 0.09f, 0.0f, 1.0f);
        if (o->health < 1.0f) o->health = 1.0f;
        return BXV_BLOCK;
    }
    hit = open ? 9.0f : 9.0f;
    push = open ? 200.0f : 145.0f;
    if (p->weak[fist]) { hit *= 0.4f; push *= 0.5f; }
    o->health -= hit;
    o->hurt = 0.28f;
    o->hitby = (uint8_t)fist;
    o->vx += dx / d * push; o->vy += dy / d * push;
    o->side = 0.0f;
    p->points += open ? 2 : 1;
    if (open) o->arm[0] = o->arm[1] = -1.0f;                     /* its own punch comes to nothing */
    return open ? BXV_COUNTER : BXV_CLEAN;
}

static uint32_t bx_step(bout_t *g, uint32_t by[2])
{
    uint32_t ev = 0;
    by[0] = by[1] = 0;
    if (g->st == BXK_OVER) return 0;
    if (g->st == BXK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = BXK_BOX;
        return BXV_GO;
    }
    if (g->st == BXK_BELL) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->round++;
        g->time = BX_ROUND;
        for (int s = 0; s < 2; s++) g->p[s].health = u_clamp(g->p[s].health + 25.0f, 0.0f, 100.0f);
        bx_corners(g);
        g->st = BXK_READY;
        g->t = 1.8f;
        return 0;
    }
    if (g->st == BXK_DOWN) {                                     /* the count */
        boxer_t *p = &g->p[g->down];
        float was = g->count;
        g->count += STEP;
        if (g->t > 0.0f) g->t -= STEP;
        if (p->cpu) {                                            /* a computer's presses, by its level */
            static const float FAST[3] = {2.6f, 3.4f, 4.2f};
            if (g->count > 1.0f && 0.5f + 0.5f * u_rand(&g->rnd) < FAST[g->level] * STEP) p->up++;
        } else for (int i = 0; i < 2; i++) { if (p->key[i] && !p->was[i]) p->up++; p->was[i] = p->key[i]; }
        if (p->up >= p->need && g->count > 2.0f) {
            p->health = p->downs == 1 ? 60.0f : 42.0f;
            for (int s = 0; s < 2; s++) { boxer_t *q = &g->p[s]; q->arm[0] = q->arm[1] = -1.0f; q->was[0] = q->was[1] = 1; q->vx = q->vy = q->side = 0.0f; q->breath = 1.0f; }
            g->st = BXK_READY;
            g->t = 0.9f;
            by[g->down] |= BXV_UP;
            return ev;
        }
        if (g->count >= 10.0f || p->downs > 2) {
            if (p->downs > 2 && g->count < 1.6f) return ev;
            g->st = BXK_OVER;
            g->win = g->down ? 1 : 2;
            g->how = 1;
            return BXV_KO | BXV_END;
        }
        return (int)g->count != (int)was ? BXV_COUNT : ev;
    }
    if ((g->time -= STEP) <= 0.0f) {
        g->time = 0.0f;
        if (g->round >= g->rounds) {
            int a = g->p[0].points + 10 * g->p[1].downs, b = g->p[1].points + 10 * g->p[0].downs;
            g->st = BXK_OVER;
            g->win = a > b ? 1 : a < b ? 2 : 0;
            return BXV_BELL | BXV_END;
        }
        g->st = BXK_BELL;
        g->t = 2.4f;
        return BXV_BELL;
    }
    for (int s = 0; s < 2; s++) {
        boxer_t *p = &g->p[s], *o = &g->p[!s];
        float dx = o->x - p->x, dy = o->y - p->y, d = bx_len(dx, dy), go, q, damp = 1.0f - 7.0f * STEP;
        if (p->cpu) bx_pilot(g, s);
        for (int i = 0; i < 2; i++) {                            /* the fists: one after the other, never both at once */
            int now = p->key[i] && !p->was[i];
            p->was[i] = p->key[i];
            if (now && p->arm[i] < 0.0f && (p->arm[!i] < 0.0f || p->arm[!i] > BX_HIT + 0.03f) && p->hurt <= 0.1f) {
                p->arm[i] = 0.0f;
                p->weak[i] = p->breath < 0.14f;
                p->breath = u_clamp(p->breath - 0.13f, 0.0f, 1.0f);
                by[s] |= p->weak[i] ? BXV_TIRED : BXV_PUNCH;
            }
        }
        p->breath = u_clamp(p->breath + (bx_open(p) ? 0.05f : 0.30f) * STEP, 0.0f, 1.0f);
        if (p->hurt > 0.0f) p->hurt -= STEP;
        /* round the other one, and to arm's length */
        go = u_clamp(p->side, -BX_DANCE * STEP, BX_DANCE * STEP);
        if (p->hurt > 0.0f) go = 0.0f;
        p->side -= go;
        p->x += dy / d * go;                                     /* (clockwise on the screen) */
        p->y -= dx / d * go;
        q = u_clamp(d - BX_NEAR, -80.0f * STEP, 52.0f * STEP);
        if (p->hurt > 0.0f && q > 0.0f) q = 0.0f;
        p->x += dx / d * q + p->vx * STEP;
        p->y += dy / d * q + p->vy * STEP;
        p->vx *= damp;
        p->vy *= damp;
        if (p->x < BX_X0 || p->x > BX_X1) { p->x = u_clamp(p->x, BX_X0, BX_X1); p->vx *= -0.5f; }        /* the ropes */
        if (p->y < BX_Y0 || p->y > BX_Y1) { p->y = u_clamp(p->y, BX_Y0, BX_Y1); p->vy *= -0.5f; }
        q = bx_off(dr_face(o->x - p->x, o->y - p->y), p->a);
        p->a += u_clamp(q, -BX_FACE * STEP, BX_FACE * STEP);
        while (p->a >= 360.0f) p->a -= 360.0f;
        while (p->a < 0.0f) p->a += 360.0f;
    }
    for (int s = 0; s < 2; s++) for (int i = 0; i < 2; i++) {
        boxer_t *p = &g->p[s];
        float was = p->arm[i];
        if (was < 0.0f) continue;
        p->arm[i] += STEP;
        if (was < BX_HIT && p->arm[i] >= BX_HIT) by[s] |= bx_land(g, s, i);
        if (p->arm[i] >= BX_HOME) p->arm[i] = -1.0f;
    }
    for (int s = 0; s < 2; s++) if (g->p[s].health <= 0.0f && g->st == BXK_BOX) {
        boxer_t *p = &g->p[s];
        p->health = 0.0f;
        p->downs++;
        p->up = 0;
        p->need = 8 + 8 * p->downs;
        p->arm[0] = p->arm[1] = g->p[!s].arm[0] = g->p[!s].arm[1] = -1.0f;
        p->was[0] = p->was[1] = 1;
        g->down = (uint8_t)s;
        g->st = BXK_DOWN;
        g->count = 0.0f;
        by[s] |= BXV_DOWN;
    }
    return ev;
}
