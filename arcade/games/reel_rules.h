/* SPDX-License-Identifier: GPL-3.0-or-later
 * REEL: the rules. Two anglers on one lake; the knob is the reel. A fish that finds the hook nibbles: strike in time and
 * it is on. Then it fights: winding tightens the line, a run tightens it more; too tight and it snaps, slack for too long
 * and the fish is off. A fish on the other's line can be struck too, and stolen. The most points when the time is up.
 * Units: pixels (y is the depth under the surface), seconds. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin */

#define RL_FISH 11
#define RL_DEEP 150.0f                   /* the longest line */
#define RL_TOP 6.0f
#define RL_TIP 17.0f                     /* the rod's tip, ahead of the boat's middle */
enum { RF_MINNOW, RF_PERCH, RF_CARP, RF_CAT, RF_GOLD, RF_BOOT, RF_KINDS };
enum { RA_IDLE, RA_BITE, RA_ON, RA_BROKEN };
enum { RLV_BITE = 1, RLV_STRIKE = 2, RLV_RUN = 4, RLV_SNAP = 8, RLV_LOST = 16, RLV_LAND = 32, RLV_STEAL = 64, RLV_BOOT = 128, RLV_END = 256, RLV_LAST = 512 };

static const uint8_t RL_PTS[RF_KINDS] = {1, 2, 4, 8, 10, 0};
static const float RL_W[RF_KINDS] = {0.1f, 0.3f, 0.6f, 1.0f, 0.75f, 0.35f};      /* how hard it pulls */

typedef struct { float x, y, home, v, t; uint8_t kind, on; } fish_t;   /* on: 0 free, 1 + the angler whose line it is on */
typedef struct {
    float x, hx, hy, tight, slack, t, run, held, got_t;                 /* hx, hy: the hook; tight: 1 snaps; run: > 0 it pulls so long yet, < 0 it rests; held: how long on */
    float think, clicks, aim;                                           /* a computer angler's */
    int16_t points;
    uint8_t cpu, st, fish, left, right, strike, was, got, see_run;      /* got: 1 + the kind just landed */
    int8_t to;
} angler_t;
typedef struct {
    angler_t p[2];
    fish_t f[RL_FISH];
    float time;
    uint8_t level, wild, over;
    uint32_t rnd;
} lake_t;

static float rl_u(lake_t *g) { return 0.5f + 0.5f * u_rand(&g->rnd); }   /* 0 .. 1 */
static float rl_tip(const lake_t *g, int s) { return g->p[s].x + (s ? -RL_TIP : RL_TIP); }

static void rl_spawn(lake_t *g, int i, int anywhere)
{
    static const uint8_t WANT[RF_KINDS] = {40, 30, 16, 8, 3, 3};
    static const float Y0[RF_KINDS] = {14, 34, 66, 112, 60, 120}, Y1[RF_KINDS] = {54, 90, 120, 142, 135, 146}, V[RF_KINDS] = {30, 25, 19, 15, 44, 5};
    fish_t *f = &g->f[i];
    int r = (int)(rl_u(g) * 99.9f), k = 0, dir = u_rand(&g->rnd) > 0.0f;
    while (r >= WANT[k]) r -= WANT[k++];
    f->kind = (uint8_t)k;
    f->on = 0;
    f->home = f->y = Y0[k] + (Y1[k] - Y0[k]) * rl_u(g);
    f->v = V[k] * (0.8f + 0.4f * rl_u(g)) * (dir ? 1.0f : -1.0f);
    f->x = anywhere ? 240.0f * rl_u(g) : dir ? -12.0f : 252.0f;
    f->t = 6.0f * rl_u(g);
}

static void rl_new(lake_t *g, int cpu0, int cpu1, int level, float secs, int wild, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->wild = (uint8_t)wild;
    g->time = secs;
    g->over = 0;
    for (int i = 0; i < RL_FISH; i++) rl_spawn(g, i, 1);
    for (int s = 0; s < 2; s++) {
        angler_t *p = &g->p[s];
        p->x = s ? 190.0f : 50.0f;
        p->hx = rl_tip(g, s);
        p->hy = 20.0f;
        p->tight = p->slack = p->t = p->run = p->held = p->got_t = p->clicks = p->aim = 0.0f;
        p->think = 0.2f + 0.1f * (float)s;
        p->points = 0;
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->st = RA_IDLE;
        p->fish = p->left = p->right = p->strike = p->got = p->see_run = 0;
        p->was = 1;
        p->to = -1;
    }
}

static void rl_wind(lake_t *g, int s, int d, int fast)   /* a click of the reel: d > 0 winds in */
{
    angler_t *p = &g->p[s];
    if (g->over || p->st == RA_BROKEN) return;
    if (p->st == RA_ON) {
        float w = RL_W[g->f[p->fish].kind];
        if (d > 0) {
            p->tight += (0.026f + 0.034f * w) * (p->run > 0.0f ? 2.0f : 1.0f);
            if (p->run <= 0.0f) p->hy -= 5.0f - 1.2f * w;
        } else {
            p->tight -= 0.07f;
            p->hy += 3.0f;
        }
    } else p->hy -= (float)d * (fast ? 8.0f : 5.0f);
    p->hy = u_clamp(p->hy, RL_TOP, RL_DEEP);
}

static void rl_off(lake_t *g, int s, int away)           /* the fish is off the line, and swims away */
{
    angler_t *p = &g->p[s];
    fish_t *f = &g->f[p->fish];
    f->on = 0;
    f->t = 0.0f;
    if (away) { f->v = (f->x > 120.0f ? 1.0f : -1.0f) * 80.0f; }
    p->st = RA_IDLE;
    p->tight = p->slack = 0.0f;
}

static void rl_hook(lake_t *g, int s, int i)
{
    angler_t *p = &g->p[s];
    p->st = RA_ON;
    p->fish = (uint8_t)i;
    p->tight = 0.35f;
    p->slack = p->held = 0.0f;
    p->run = -0.5f - 0.5f * rl_u(g);
    g->f[i].on = (uint8_t)(1 + s);
}

static void rl_think(lake_t *g, int s)   /* a computer angler: hands of its own, no faster than a person's */
{
    static const float LOOK[3] = {0.42f, 0.27f, 0.17f}, RATE[3] = {4.5f, 6.5f, 9.0f}, NERVE[3] = {0.6f, 0.68f, 0.78f}, MISS[3] = {0.42f, 0.2f, 0.07f};
    angler_t *p = &g->p[s], *o = &g->p[!s];
    int look = (p->think -= STEP) <= 0.0f;
    if (look) p->think = LOOK[g->level] * (1.0f + 0.3f * u_rand(&g->rnd));
    if (p->clicks < 1.0f) p->clicks += RATE[g->level] * (p->st == RA_ON ? 1.0f : 1.6f) * STEP;
    if (p->st == RA_ON) {
        p->left = p->right = 0;
        if (look) { p->see_run = p->run > 0.0f; p->strike = p->see_run && p->tight > 0.8f; }
        if (!p->see_run && p->tight < NERVE[g->level] && p->clicks >= 1.0f) { p->clicks = 0.0f; rl_wind(g, s, 1, 0); }
        return;
    }
    if (!look) return;
    p->strike = 0;
    if (p->st == RA_BITE) {
        if (rl_u(g) > MISS[g->level]) { p->strike = 1; p->was = 0; }
        return;
    }
    {                                                    /* the fish worth the most for the way to it */
        float top = -1e9f, fx = 120.0f, fy = 60.0f;
        for (int i = 0; i < RL_FISH; i++) {
            const fish_t *f = &g->f[i];
            float x = f->x + f->v * 0.9f, way = u_abs(x - p->hx) / 45.0f + u_abs(f->y - p->hy) / 45.0f, v;
            if (f->kind == RF_BOOT || (f->on && (f->on == 1 + s || !g->level || o->held < 1.0f)) || x < 14.0f || x > 226.0f) continue;
            v = ((float)RL_PTS[f->kind] + 1.5f) / (way + 2.0f) * (i == p->to ? 1.5f : 1.0f);
            if (v > top) { top = v; p->to = (int8_t)i; fx = x; fy = f->y; }
        }
        p->aim = fy;
        p->left = fx < p->hx - 6.0f;
        p->right = fx > p->hx + 6.0f;
        if (p->to >= 0 && g->f[p->to].on && u_abs(g->f[p->to].x - p->hx) < 9.0f && u_abs(g->f[p->to].y - p->hy) < 9.0f) { p->strike = 1; p->was = 0; }
    }
}

static uint32_t rl_step(lake_t *g)
{
    uint32_t ev = 0;
    if (g->over) return 0;
    if (g->time > 10.0f && g->time - STEP <= 10.0f) ev |= RLV_LAST;
    g->time -= STEP;
    if (g->time <= 0.0f) { g->time = 0.0f; g->over = 1; return ev | RLV_END; }
    for (int i = 0; i < RL_FISH; i++) {                  /* the free ones */
        fish_t *f = &g->f[i];
        if (f->on) continue;
        f->t += STEP;
        f->x += f->v * STEP;
        f->y += (f->home - f->y) * 0.8f * STEP + dr_sin(f->t * 90.0f) * 4.0f * STEP;
        if (f->x < -14.0f || f->x > 254.0f) rl_spawn(g, i, 0);
    }
    for (int s = 0; s < 2; s++) {
        angler_t *p = &g->p[s], *o = &g->p[!s];
        float tip;
        int hit;
        if (p->cpu) rl_think(g, s);
        if (p->cpu && p->st == RA_IDLE && p->clicks >= 1.0f && u_abs(p->aim - p->hy) > 3.0f) { p->clicks = 0.0f; rl_wind(g, s, p->aim < p->hy ? 1 : -1, 0); }
        p->x = u_clamp(p->x + ((float)p->right - (float)p->left) * 45.0f * STEP * (p->st == RA_ON ? 0.6f : 1.0f), s ? 26.0f : 8.0f, s ? 232.0f : 214.0f);
        tip = rl_tip(g, s);
        p->hx += (tip - p->hx) * 4.0f * STEP;
        if (p->got_t > 0.0f) p->got_t -= STEP;
        hit = p->strike && !p->was;
        p->was = p->strike;
        if (p->st == RA_BROKEN) {
            if ((p->t -= STEP) <= 0.0f) { p->st = RA_IDLE; p->hy = RL_TOP; }
            continue;
        }
        if (p->st == RA_IDLE) {
            if (hit && o->st == RA_ON && o->held > 1.0f && g->f[o->fish].kind != RF_BOOT && u_abs(o->hx - p->hx) < 12.0f && u_abs(o->hy - p->hy) < 12.0f) {
                int i = o->fish;                         /* stolen */
                rl_off(g, !s, 0);
                rl_hook(g, s, i);
                ev |= RLV_STEAL;
                continue;
            }
            for (int i = 0; i < RL_FISH && p->st == RA_IDLE; i++) {
                fish_t *f = &g->f[i];
                if (f->on || u_abs(f->v) > 60.0f || u_abs(f->x - p->hx) > 6.0f || u_abs(f->y - p->hy) > 7.0f) continue;
                p->fish = (uint8_t)i;
                f->on = (uint8_t)(1 + s);
                if (f->kind == RF_BOOT) { rl_hook(g, s, i); ev |= RLV_STRIKE; }          /* a boot doesn't nibble */
                else { p->st = RA_BITE; p->t = 0.75f; ev |= RLV_BITE; }
            }
            continue;
        }
        if (p->st == RA_BITE) {
            fish_t *f = &g->f[p->fish];
            f->x = p->hx + dr_sin(p->t * 900.0f) * 1.5f;
            f->y = p->hy;
            if (hit) { rl_hook(g, s, p->fish); ev |= RLV_STRIKE; }
            else if ((p->t -= STEP) <= 0.0f) { rl_off(g, s, 1); ev |= RLV_LOST; }
            continue;
        }
        {                                                /* on the line */
            fish_t *f = &g->f[p->fish];
            float w = RL_W[f->kind], mean, quick;
            int boot = f->kind == RF_BOOT;
            p->held += STEP;
            if (boot) p->run = -1.0f;
            else if (p->run > 0.0f) { if ((p->run -= STEP) <= 0.0f) p->run = -(2.3f - 0.8f * w) * (0.7f + 0.6f * rl_u(g)) * (g->wild ? 0.85f : 1.0f); }
            else if ((p->run += STEP) >= 0.0f) { p->run = (0.35f + 0.5f * w) * (0.7f + 0.6f * rl_u(g)); ev |= RLV_RUN; }
            mean = p->run > 0.0f ? 0.6f + 0.2f * w + (g->wild ? 0.07f : 0.0f) + (p->hy >= RL_DEEP ? 0.25f : 0.0f) : 0.2f + 0.08f * w;
            quick = p->run > 0.0f ? 2.2f : 1.3f;
            if (p->run > 0.0f) p->hy = u_clamp(p->hy + (10.0f + 14.0f * w) * STEP, RL_TOP, RL_DEEP);
            if (p->strike && p->held > 0.35f) { mean = 0.02f; quick = 3.0f; p->hy = u_clamp(p->hy + 24.0f * STEP, RL_TOP, RL_DEEP); }     /* giving line */
            p->tight = p->tight + (mean - p->tight) * quick * STEP;
            if (p->tight < 0.0f) p->tight = 0.0f;
            f->x = p->hx;
            f->y = p->hy;
            if (p->run > 0.0f) p->hx += dr_sin(p->held * 260.0f) * 34.0f * w * STEP;
            if (p->tight >= 1.0f) {
                rl_off(g, s, 1);
                p->st = RA_BROKEN;
                p->t = 1.6f;
                ev |= RLV_SNAP;
            } else if (!boot && p->tight < 0.12f && (p->slack += STEP) > 0.9f) { rl_off(g, s, 1); ev |= RLV_LOST; }
            else {
                if (p->tight >= 0.12f) p->slack = 0.0f;
                if (p->hy <= RL_TOP + 0.5f) {
                    p->points = (int16_t)(p->points + RL_PTS[f->kind]);
                    p->got = (uint8_t)(1 + f->kind);
                    p->got_t = 1.0f;
                    ev |= boot ? RLV_BOOT : RLV_LAND;
                    p->st = RA_IDLE;
                    p->tight = p->slack = 0.0f;
                    rl_spawn(g, p->fish, 0);
                }
            }
        }
    }
    return ev;
}
