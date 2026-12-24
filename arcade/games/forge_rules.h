/* SPDX-License-Identifier: GPL-3.0-or-later
 * FORGE: the rules. Two smiths copy the same row of patterns in iron. A bar is eight pieces, six thick; each has to come
 * down to its pattern's height. A blow takes off one, two or three, by how long the hammer was held up; cool iron gives
 * less, cold iron nothing. Too much taken off is a flaw. Eight perfect blows are a shower of sparks for the other smith:
 * it hides the pattern and cools the iron. The most stars when the time is up. */
#pragma once
#include "../util.h"

#define FG_N 8
#define FG_ROW 24
#define FG_SHAPES 9
#define FG_SPARKS 8
#define FG_WARM 0.52f                    /* under it a blow is one less */
#define FG_COLD 0.25f                    /* under it nothing */
#define FG_UP2 0.24f                     /* the hammer held this long: a blow of two, of three */
#define FG_UP3 0.52f
#define FG_BLIND 3.0f
enum { FGV_HIT = 1, FGV_GOOD = 2, FGV_FLAW = 4, FGV_DULL = 8, FGV_DONE = 16, FGV_BURN = 32, FGV_SPARK = 64, FGV_READY = 128, FGV_END = 256, FGV_LAST = 512 };

static const uint8_t FG_GOAL[FG_SHAPES][FG_N] = {
    {6, 6, 3, 4, 4, 3, 2, 1}, {2, 2, 5, 3, 3, 3, 3, 1}, {5, 6, 5, 2, 2, 2, 4, 3}, {2, 2, 2, 2, 3, 5, 5, 3}, {3, 5, 4, 4, 3, 3, 2, 1},
    {2, 2, 2, 2, 5, 4, 3, 1}, {2, 2, 2, 2, 3, 6, 6, 5}, {4, 2, 4, 2, 4, 2, 4, 2}, {5, 5, 2, 2, 2, 2, 5, 5}};
static const char *const FG_NAME[FG_SHAPES] = {"DAGGER", "SWORD", "KEY", "SPOON", "SABRE", "SPEAR", "AXE", "SAW", "SPANNER"};

typedef struct {
    float heat, up, burn, blind, done, flash;    /* up: how long the hammer has been held; done: the finished piece is shown so long yet; flash: since a blow */
    float think, step;                           /* a computer smith's */
    int16_t points;
    uint8_t cpu, at, t[FG_N], flaws, stars, sparks, piece, made, fire, hammer, was, toss, tosswas, hold, blow;    /* at: the hammer is over this piece; hold: a computer's: how hard next */
} smith_t;
typedef struct {
    smith_t p[2];
    uint8_t row[FG_ROW], level, poor, over;
    float time;
    uint32_t rnd;
} shop_t;

static float fg_u(shop_t *g) { return 0.5f + 0.5f * u_rand(&g->rnd); }

static void fg_bar(smith_t *p)           /* a new bar, out of the fire */
{
    for (int i = 0; i < FG_N; i++) p->t[i] = 6;
    p->flaws = 0;
    p->heat = 0.9f;
    p->up = p->burn = 0.0f;
    p->hold = 0;
}

static const uint8_t *fg_goal(const shop_t *g, int s) { return FG_GOAL[g->row[g->p[s].piece % FG_ROW]]; }

static void fg_new(shop_t *g, int cpu0, int cpu1, int level, float secs, int poor, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->poor = (uint8_t)poor;
    g->time = secs;
    g->over = 0;
    for (int i = 0; i < FG_ROW; i++) {                   /* the same patterns for both, none twice running */
        int k;
        do k = (int)(fg_u(g) * ((float)FG_SHAPES - 0.01f)); while (i && k == g->row[i - 1]);
        g->row[i] = (uint8_t)k;
    }
    for (int s = 0; s < 2; s++) {
        smith_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->points = 0;
        p->at = 0;
        p->sparks = p->piece = p->made = p->fire = p->hammer = p->was = p->toss = p->stars = p->blow = 0;
        p->tosswas = 1;
        p->blind = p->done = p->step = 0.0f;
        p->flash = 9.0f;
        p->think = 0.4f + 0.1f * (float)s;
        fg_bar(p);
    }
}

static void fg_move(shop_t *g, int s, int d)     /* a click: the hammer along the bar */
{
    smith_t *p = &g->p[s];
    int k = (int)p->at + (d > 0 ? 1 : -1);
    if (!g->over && k >= 0 && k < FG_N) p->at = (uint8_t)k;
}

static int fg_power(const smith_t *p) { return p->up <= 0.0f ? 0 : p->up < FG_UP2 ? 1 : p->up < FG_UP3 ? 2 : 3; }

static uint32_t fg_blow(shop_t *g, int s, int power)
{
    smith_t *p = &g->p[s];
    const uint8_t *goal = fg_goal(g, s);
    int was = p->t[p->at], want = goal[p->at], now, left = 0;
    uint32_t ev = FGV_HIT;
    p->flash = 0.0f;
    p->blow = 0;
    if (p->heat < FG_WARM) power--;
    if (p->heat < FG_COLD) power = 0;
    p->heat -= 0.03f;
    if (power <= 0) return FGV_DULL;
    now = was - power < 1 ? 1 : was - power;
    p->t[p->at] = (uint8_t)now;
    p->blow = 1;
    if (now < want && was >= want) { p->flaws++; p->blow = 3; ev |= FGV_FLAW; }
    else if (now == want && was > want) {
        p->blow = 2;
        ev |= FGV_GOOD;
        if (p->sparks < FG_SPARKS && ++p->sparks == FG_SPARKS) ev |= FGV_READY;
    }
    for (int i = 0; i < FG_N; i++) left += p->t[i] > goal[i];
    if (!left) {
        p->stars = p->flaws == 0 ? 3 : p->flaws < 3 ? 2 : 1;
        p->points = (int16_t)(p->points + p->stars);
        p->made++;
        p->done = 1.1f;
        ev |= FGV_DONE;
    }
    return ev;
}

static void fg_think(shop_t *g, int s)   /* a computer smith */
{
    static const float STEP_T[3] = {0.3f, 0.17f, 0.1f}, REST[3] = {0.5f, 0.24f, 0.1f}, SLIP[3] = {0.3f, 0.13f, 0.04f}, HOT[3] = {0.8f, 0.88f, 0.95f};
    smith_t *p = &g->p[s];
    const uint8_t *goal = fg_goal(g, s);
    int best = -1, far = 99;
    p->toss = p->sparks >= FG_SPARKS && (g->level || p->think < -0.5f);
    if (p->toss) p->tosswas = 0;
    if (p->hammer) {                                     /* up: down again when it is time */
        if (p->up >= (p->hold == 1 ? 0.07f : p->hold == 2 ? FG_UP2 + 0.08f : FG_UP3 + 0.05f)) { p->hammer = 0; p->think = REST[g->level] * (0.8f + 0.4f * fg_u(g)); }
        return;
    }
    if (p->fire) { if (p->heat > HOT[g->level]) p->fire = 0; return; }
    if ((p->think -= STEP) > 0.0f) return;
    if (p->heat < FG_WARM + 0.04f) { p->fire = 1; return; }
    for (int i = 0; i < FG_N; i++) {
        int d = i > p->at ? i - p->at : p->at - i;
        if (p->t[i] > goal[i] && d < far) { far = d; best = i; }
    }
    if (best < 0) return;
    if (best != p->at) { fg_move(g, s, best > p->at ? 1 : -1); p->think = STEP_T[g->level] * (0.8f + 0.4f * fg_u(g)); return; }
    far = p->t[best] - goal[best];
    if (far > 3) far = 3;
    if (fg_u(g) < SLIP[g->level] + (p->blind > 0.0f ? 0.35f : 0.0f)) far += far > 1 && fg_u(g) < 0.5f ? -1 : 1;
    p->hold = (uint8_t)(far > 3 ? 3 : far);
    p->hammer = 1;
}

static uint32_t fg_step(shop_t *g, uint32_t by[2])       /* by: each smith's own part of what happened */
{
    uint32_t ev = 0;
    by[0] = by[1] = 0;
    if (g->over) return 0;
    if (g->time > 10.0f && g->time - STEP <= 10.0f) ev |= FGV_LAST;
    if ((g->time -= STEP) <= 0.0f) { g->time = 0.0f; g->over = 1; return FGV_END; }
    for (int s = 0; s < 2; s++) {
        smith_t *p = &g->p[s], *o = &g->p[!s];
        p->flash += STEP;
        if (p->blind > 0.0f) p->blind -= STEP;
        if (p->done > 0.0f) {
            p->was = p->hammer;                          /* (a hammer up now strikes nothing) */
            p->up = 0.0f;
            if ((p->done -= STEP) <= 0.0f) { p->piece++; fg_bar(p); if (p->cpu) { p->fire = p->hammer = 0; p->think = 0.3f; } }
            continue;
        }
        if (p->cpu) fg_think(g, s);
        if (p->toss && !p->tosswas && p->sparks >= FG_SPARKS) {
            p->sparks = 0;
            o->blind = FG_BLIND;
            o->heat = o->heat > 0.35f ? o->heat - 0.35f : 0.0f;
            by[s] |= FGV_SPARK;
        }
        p->tosswas = p->toss;
        if (p->fire) {                                   /* in the fire: hot fast, and burnt if it stays */
            p->up = 0.0f;
            p->was = 0;
            p->heat += 0.6f * STEP;
            if (p->heat > 1.0f) {
                p->heat = 1.0f;
                if ((p->burn += STEP) > 0.45f) { p->burn = -0.6f; p->flaws++; p->blow = 3; p->flash = 0.0f; by[s] |= FGV_BURN; }
            }
            continue;
        }
        if (p->burn > 0.0f) p->burn -= STEP;
        p->heat -= (g->poor ? 0.15f : 0.1f) * STEP;
        if (p->heat < 0.0f) p->heat = 0.0f;
        if (p->hammer) p->up += STEP;
        else {
            if (p->was && p->up > 0.0f) by[s] |= fg_blow(g, s, fg_power(p));
            p->up = 0.0f;
        }
        p->was = p->hammer;
    }
    return ev | by[0] | by[1];
}
