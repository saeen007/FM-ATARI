/* SPDX-License-Identifier: GPL-3.0-or-later
 * SLUGGER: the rules (an idea of Junaid Syed's). Two batters, each on its own half of the screen, get the same pitches at
 * the same time. Before each a ring lies somewhere on the field. Aim at it, hold for power, and let go as the ball comes:
 * the metres it flies are points, twice as many if it comes down in the ring. Early or late pulls it to a side; too much
 * power and it is a wild one. The aim starts from the middle each time. Units: metres, seconds; an angle of 0 is straight out. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos */

#define SG_FULL 0.9f                     /* seconds of holding, for all the power */
#define SG_BEST 0.86f                    /* of it: as far as it goes. Over that it is wild */
#define SG_SWEET 0.74f                   /* from here to there the sweet spot */
#define SG_RING 13.0f                    /* the ring, from its middle */
#define SG_WIDE 22.0f                    /* the aim, to a side */
#define SG_CLICK 2.0f
#define SG_FENCE 128.0f
#define SG_LOOK 2.3f                     /* to look for the ring and aim, before the pitch */
enum { BSP_FAST, BSP_PLAIN, BSP_SLOW, BSP_CURVE, BSP_CHANGE, BSP_SNAKE, BSP_HEAVY, BSP_KINDS };
enum { BSK_AIM, BSK_PITCH, BSK_FLY, BSK_OVER };
enum { BSR_NONE, BSR_HIT, BSR_MISS };
enum { SGV_NEW = 1, SGV_PITCH = 2, SGV_HIT = 4, SGV_MISS = 8, SGV_LAND = 16, SGV_RING = 32, SGV_HOMER = 64, SGV_END = 128, SGV_SWEET = 256, SGV_WILD = 512 };

typedef struct {
    float a, hold, swing;                        /* the aim; how long the key has been held; since the swing */
    float dir, far, t, len;                      /* where the ball goes: which way, how far, how long it has flown, for how long */
    float think, errd, errp, errt;               /* a computer's */
    uint16_t points, last;
    uint8_t cpu, key, was, how, down, ring, homers, rings;
} bat_t;
typedef struct {
    bat_t p[2];
    float t, len, rd, ra, bend;                  /* t: since the phase began; len: how long the pitch takes; rd, ra: the ring, how far and which way */
    uint8_t st, kind, n, of, level;
    uint32_t rnd;
} park_t;

static float sg_u(park_t *g) { return 0.5f + 0.5f * u_rand(&g->rnd); }

static void sg_next(park_t *g)           /* the next pitch */
{
    static const float LEN[BSP_KINDS] = {0.84f, 1.05f, 1.5f, 1.2f, 1.35f, 1.3f, 1.1f}, EASE[3] = {1.25f, 1.0f, 0.86f};
    int k = g->n < 1 ? BSP_PLAIN : (int)(sg_u(g) * ((float)BSP_KINDS - 0.01f));            /* the first is a plain one */
    if (k == g->kind && g->n) k = (k + 1 + (int)(sg_u(g) * 4.9f)) % BSP_KINDS;
    g->kind = (uint8_t)k;
    g->n++;
    g->len = LEN[k] * EASE[g->level] * (1.0f - 0.012f * (float)(g->n > 15 ? 15 : g->n));
    g->bend = u_rand(&g->rnd) > 0.0f ? 1.0f : -1.0f;
    g->rd = 62.0f + 66.0f * sg_u(g);
    g->ra = SG_CLICK * (float)(int)(1.6f + 7.3f * sg_u(g)) * (u_rand(&g->rnd) > 0.0f ? 1.0f : -1.0f);     /* never where the aim starts */
    g->st = BSK_AIM;
    g->t = 0.0f;
    for (int s = 0; s < 2; s++) {
        bat_t *p = &g->p[s];
        p->a = p->hold = 0.0f;
        p->swing = 9.0f;
        p->how = BSR_NONE;
        p->down = p->ring = 0;
        p->was = 1;
        p->last = 0;
        p->think = 0.0f;
        p->errt = 99.0f;
        if (p->cpu) p->key = 0;
    }
}

static void sg_new(park_t *g, int cpu0, int cpu1, int level, int of, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->of = (uint8_t)of;
    g->n = 0;
    g->kind = BSP_PLAIN;
    for (int s = 0; s < 2; s++) {
        bat_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->points = 0;
        p->key = p->homers = p->rings = 0;
    }
    sg_next(g);
}

static void sg_turn(park_t *g, int s, int clicks)
{
    bat_t *p = &g->p[s];
    if (g->st <= BSK_PITCH && p->how == BSR_NONE) p->a = u_clamp(p->a + SG_CLICK * (float)clicks, -SG_WIDE, SG_WIDE);
}

static void sg_ball(const park_t *g, float *u, float *x)         /* the pitch: how much of its way it has come, and how far off the straight line (-1 .. 1) */
{
    float t = g->t / g->len;
    if (t > 1.3f) t = 1.3f;
    *u = t;
    *x = 0.0f;
    if (g->kind == BSP_CURVE) *x = g->bend * 4.0f * t * (1.0f - t);
    else if (g->kind == BSP_SNAKE) *x = 0.6f * g->bend * dr_sin(540.0f * (t < 1.0f ? t : 1.0f));
    else if (g->kind == BSP_CHANGE && t < 1.0f) *u = 0.4f * t + 0.6f * (1.0f - (1.0f - t) * (1.0f - t));
    else if (g->kind == BSP_HEAVY) *u = 0.4f * t + 0.6f * t * t;
}

static float sg_window(const park_t *g) { return g->level == 0 ? 0.2f : g->level == 1 ? 0.17f : 0.14f; }

static float sg_metres(float power)      /* a clean hit's */
{
    return 20.0f + 150.0f * (power < SG_BEST ? power : SG_BEST);
}

static uint32_t sg_swing(park_t *g, int s)
{
    bat_t *p = &g->p[s];
    float late = g->t - g->len, w = sg_window(g), power = u_clamp(p->hold / SG_FULL, 0.0f, 1.0f), q = late / w;
    uint32_t ev = SGV_HIT;
    p->swing = 0.0f;
    p->hold = 0.0f;
    if (g->st != BSK_PITCH || u_abs(q) > 1.0f) { p->how = BSR_MISS; p->down = 1; return SGV_MISS; }
    p->how = BSR_HIT;
    p->dir = p->a + q * 13.0f;                           /* early to the left, late to the right */
    p->far = sg_metres(power) * (1.0f - 0.45f * q * q);
    if (power > SG_BEST) {                               /* too much: high, short and anywhere */
        p->dir += (6.0f + 12.0f * sg_u(g)) * (u_rand(&g->rnd) > 0.0f ? 1.0f : -1.0f);
        p->far *= 0.55f;
        ev |= SGV_WILD;
    } else if (power > SG_SWEET && u_abs(q) < 0.4f) ev |= SGV_SWEET;
    p->dir = u_clamp(p->dir, -SG_WIDE - 4.0f, SG_WIDE + 4.0f);
    p->t = 0.0f;
    p->len = 0.7f + 0.0075f * p->far;
    return ev;
}

static void sg_think(park_t *g, int s)   /* a computer batter: it knows when to swing about as well as a person of that level */
{
    static const float LATE[3] = {0.23f, 0.15f, 0.08f}, FORCE[3] = {0.26f, 0.17f, 0.09f}, SIDE[3] = {10.0f, 6.0f, 3.0f}, CLICK[3] = {0.16f, 0.11f, 0.07f};
    bat_t *p = &g->p[s];
    float to, power;
    if (p->errt > 9.0f) {
        p->errt = LATE[g->level] * 0.8f * (u_rand(&g->rnd) + u_rand(&g->rnd));
        p->errp = FORCE[g->level] * 0.8f * (u_rand(&g->rnd) + u_rand(&g->rnd));
        p->errd = SIDE[g->level] * u_rand(&g->rnd);
        p->think = 0.45f;
    }
    power = u_clamp((g->rd - 20.0f) / 150.0f + p->errp, 0.1f, 1.0f);
    if (p->key) { if (p->hold >= power * SG_FULL) p->key = 0; }
    else if (p->how == BSR_NONE && g->st == BSK_PITCH && g->t > g->len + p->errt - power * SG_FULL && !p->was) p->key = 1;
    if ((p->think -= STEP) > 0.0f) return;
    to = g->ra + p->errd - p->a;
    if (u_abs(to) > SG_CLICK * 0.6f) sg_turn(g, s, to > 0.0f ? 1 : -1);
    p->think = CLICK[g->level];
}

static uint32_t sg_step(park_t *g, uint32_t by[2])
{
    uint32_t ev = 0;
    by[0] = by[1] = 0;
    if (g->st == BSK_OVER) return 0;
    g->t += STEP;
    if (g->st == BSK_AIM && g->t >= SG_LOOK) { g->st = BSK_PITCH; g->t = 0.0f; ev |= SGV_PITCH; }
    for (int s = 0; s < 2; s++) {
        bat_t *p = &g->p[s];
        if (p->swing < 9.0f) p->swing += STEP;
        if (g->st <= BSK_PITCH && p->how == BSR_NONE) {
            if (p->cpu) sg_think(g, s);
            if (!p->key) p->was = 0;
            if (p->key && !p->was) p->hold += STEP;
            else if (p->hold > 0.0f) {
                if (g->st == BSK_AIM) p->hold = 0.0f;     /* let go before the ball is on its way: nothing happened */
                else by[s] |= sg_swing(g, s);
            }
            if (g->st == BSK_PITCH && p->how == BSR_NONE && g->t > g->len + sg_window(g)) { p->how = BSR_MISS; p->down = 1; p->hold = 0.0f; by[s] |= SGV_MISS; }
        }
        if (p->how == BSR_HIT && !p->down && (p->t += STEP) >= p->len) {
            float a = p->dir - g->ra, dx = p->far * dr_sin(a < 0.0f ? -a : a), dy = p->far * dr_cos(a < 0.0f ? -a : a) - g->rd;
            p->down = 1;
            p->last = (uint16_t)(p->far + 0.5f);
            by[s] |= SGV_LAND;
            if (dx * dx + dy * dy < SG_RING * SG_RING) { p->ring = 1; p->rings++; p->last = (uint16_t)(p->last * 2u); by[s] |= SGV_RING; }
            if (p->far > SG_FENCE) { p->homers++; by[s] |= SGV_HOMER; }
            p->points = (uint16_t)(p->points + p->last);
        }
    }
    if (g->st == BSK_PITCH && g->p[0].down && g->p[1].down && g->t > g->len) { g->st = BSK_FLY; g->t = 0.0f; }
    else if (g->st == BSK_FLY && g->t > 1.5f) {
        if (g->n >= g->of) { g->st = BSK_OVER; ev |= SGV_END; }
        else { sg_next(g); ev |= SGV_NEW; }
    }
    return ev | by[0] | by[1];
}
