/* SPDX-License-Identifier: GPL-3.0-or-later
 * BROOD: the rules. A hen crosses roads and railway lines, a hop at a time, from the bottom verge to her henhouse at the
 * top: that wins the stage. Her lost chicks wait on the verges; one she reaches follows in her steps, and is worth more
 * brought home. Everything on the road is a function of the stage's clock, so the pilot can look ahead.
 * Units: pixels and seconds; rows count from the top (0: the henhouse), columns from the left. */
#pragma once
#include "../util.h"

#define BR_COLS 12
#define BR_ROWS 12
#define BR_CW 20                         /* a cell */
#define BR_CH 18
#define BR_NCAR 7
#define BR_NCHICK 4
#define BR_TRAIN 300.0f                  /* its length, its speed, and the warning before it */
#define BR_TSPEED 320.0f
#define BR_WARN 1.5f
#define BR_HOP 0.11f                     /* seconds a hop takes */
enum { BL_GRASS, BL_ROAD, BL_RAIL, BL_HOME };
enum { BV_CAR, BV_VAN, BV_TRUCK, BV_BUS };
enum { BS_GO, BS_HIT, BS_HOME, BS_OVER };
enum { BEV_HOP = 1, BEV_HIT = 2, BEV_CROSS = 4, BEV_CHICK = 8, BEV_LOST = 16, BEV_BELL = 32, BEV_STAGE = 64, BEV_END = 128 };

typedef struct {
    uint8_t kind, n, car[BR_NCAR], ink[BR_NCAR];
    uint16_t bales;                      /* a verge's hay bales: a bit a column */
    float at[BR_NCAR], loop, v;          /* vehicles: their place in the loop; its length; pixels a second, + to the right */
    float off, every;                    /* a railway's timetable */
} lane_t;
typedef struct { float x, y; int8_t c, r, hc, hr; uint8_t with; } chick_t;   /* where it is, its cell, its first cell; following */
typedef struct {
    lane_t l[BR_ROWS];
    chick_t k[BR_NCHICK];
    int8_t wasc[BR_NCHICK + 1], wasr[BR_NCHICK + 1];   /* the hen's last cells, the newest first */
    float x, y, fx, fy, hop, clock, t;   /* the hen; the hop's start and what is left of it */
    int8_t c, r, dx, dy, far;            /* her cell, the way she faces, the furthest row yet */
    int8_t pend[2], np;                  /* hops asked for while in one */
    uint8_t rows, nk, st, level, hens, stage, bell;
    uint32_t points, rnd;
} brood_t;

static float br_len(int kind) { static const float L[4] = {28.0f, 34.0f, 50.0f, 58.0f}; return L[kind]; }
static float br_mod(float v, float m)
{
    v -= m * (float)(int32_t)(v / m);
    return v < 0.0f ? v + m : v;
}
static uint32_t br_pick(brood_t *g, uint32_t n) { return (u_next(&g->rnd) >> 9) % n; }

/* a vehicle's left end at a time; a train's (away from the screen when there is none), and its warning lights */
static float br_car(const lane_t *l, int i, float t) { return br_mod(l->at[i] + l->v * t, l->loop) - 64.0f; }
static float br_train(const lane_t *l, float t)
{
    float p = (br_mod(t + l->off, l->every) - BR_WARN) * BR_TSPEED;
    if (p < 0.0f || p > 240.0f + BR_TRAIN) return 9999.0f;
    return l->v > 0.0f ? p - BR_TRAIN : 240.0f - p;
}
static int br_warn(const lane_t *l, float t)
{
    return br_mod(t + l->off, l->every) < BR_WARN + (240.0f + BR_TRAIN) / BR_TSPEED;
}

static int br_struck(const brood_t *g, int r, float x, float half, float t)   /* something at that place, then */
{
    const lane_t *l = &g->l[r];
    if (l->kind == BL_ROAD)
        for (int i = 0; i < l->n; i++) {
            float a = br_car(l, i, t);
            if (x + half > a && x - half < a + br_len(l->car[i])) return 1;
        }
    if (l->kind == BL_RAIL) {
        float a = br_train(l, t);
        if (x + half > a && x - half < a + BR_TRAIN) return 1;
    }
    return 0;
}

static float br_x(int c) { return (float)(c * BR_CW + BR_CW / 2); }
static float br_y(int r) { return (float)(r * BR_CH + BR_CH / 2); }

static void br_start(brood_t *g)         /* the hen on the bottom verge, the chicks where they were lost */
{
    g->c = BR_COLS / 2;
    g->r = (int8_t)(g->rows - 1);
    g->x = br_x(g->c);
    g->y = br_y(g->r);
    g->dx = 0;
    g->dy = -1;
    g->hop = 0.0f;
    g->np = 0;
    g->st = BS_GO;
    for (int i = 0; i <= BR_NCHICK; i++) { g->wasc[i] = g->c; g->wasr[i] = g->r; }
    for (int i = 0; i < g->nk; i++) {
        chick_t *k = &g->k[i];
        k->with = 0;
        k->c = k->hc;
        k->r = k->hr;
        k->x = br_x(k->c);
        k->y = br_y(k->r);
    }
}

static void br_road(brood_t *g, lane_t *l, int dir)
{
    static const float QUICK[3] = {0.75f, 1.0f, 1.25f};
    float up = 1.0f + 0.07f * (float)(g->stage > 10u ? 10u : g->stage), end = 0.0f, gap = 66.0f - 2.0f * (float)(g->stage > 8u ? 8u : g->stage);
    l->kind = BL_ROAD;
    l->v = (float)dir * (28.0f + (float)br_pick(g, 34)) * QUICK[g->level] * up;
    l->n = 0;
    while (l->n < BR_NCAR && (end < 310.0f || l->n < 3)) {   /* (a loop longer than the screen and a bus) */
        static const uint8_t MIX[8] = {BV_CAR, BV_CAR, BV_CAR, BV_VAN, BV_VAN, BV_TRUCK, BV_TRUCK, BV_BUS};
        int i = l->n++;
        l->car[i] = MIX[br_pick(g, 8)];
        l->ink[i] = (uint8_t)br_pick(g, 5);
        l->at[i] = end;
        end += br_len(l->car[i]) + gap + (float)br_pick(g, 50);
    }
    l->loop = end;
}

static void br_make(brood_t *g)          /* a stage: roads in runs, a verge after each, and railways */
{
    int r = g->rows - 2, tracks = 1 + g->stage / 2, most = 2 + g->stage / 2;
    if (tracks > 3) tracks = 3;
    if (most > 4) most = 4;
    for (int i = 0; i < BR_ROWS; i++) { g->l[i].kind = BL_GRASS; g->l[i].bales = 0; g->l[i].n = 0; }
    g->l[0].kind = BL_HOME;
    while (r >= 1) {
        int run = 1 + (int)br_pick(g, (uint32_t)most), dir = br_pick(g, 2) ? 1 : -1;
        if (g->rows - 2 == r && run < 2) run = 2;
        for (; run && r >= 1; run--, r--, dir = -dir) br_road(g, &g->l[r], dir);
        if (r >= 2 && tracks) {
            lane_t *l = &g->l[r--];
            l->kind = BL_RAIL;
            l->v = br_pick(g, 2) ? 1.0f : -1.0f;
            l->every = 6.0f + (float)br_pick(g, 40) * 0.1f;
            l->off = (float)br_pick(g, 60) * 0.1f;
            tracks--;
        }
        if (r >= 1) {
            for (int n = 0; n < 3; n++) g->l[r].bales |= (uint16_t)(1u << br_pick(g, BR_COLS));
            r--;
        }
    }
    g->nk = 0;
    for (int tries = 0; tries < 60 && g->nk < 2 + (g->stage > 1u) + (g->stage > 3u); tries++) {
        int rr = 1 + (int)br_pick(g, (uint32_t)g->rows - 1u), c = (int)br_pick(g, BR_COLS), had = 0;
        if (g->l[rr].kind != BL_GRASS || g->l[rr].bales >> c & 1 || (rr == g->rows - 1 && u_abs((float)(c - BR_COLS / 2)) < 3.0f)) continue;
        for (int i = 0; i < g->nk; i++) had |= g->k[i].hr == rr && u_abs((float)(g->k[i].hc - c)) < 3.0f;
        if (had) continue;
        g->k[g->nk].hc = (int8_t)c;
        g->k[g->nk++].hr = (int8_t)rr;
    }
    g->clock = 0.0f;
    g->bell = 0;
    g->far = (int8_t)(g->rows - 1);
    br_start(g);
}

static void br_new(brood_t *g, int rows, int level, int hens, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->rows = (uint8_t)rows;
    g->level = (uint8_t)level;
    g->hens = (uint8_t)hens;
    g->stage = 0;
    g->points = 0;
    br_make(g);
}

static int br_open(const brood_t *g, int c, int r)
{
    return c >= 0 && c < BR_COLS && r >= 0 && r < g->rows && !(g->l[r].kind == BL_GRASS && g->l[r].bales >> c & 1);
}

static void br_ask(brood_t *g, int way)  /* 1 up, 2 down, 3 left, 4 right */
{
    if (g->st == BS_GO && g->np < 2) g->pend[g->np++] = (int8_t)way;
}

static uint32_t br_hop(brood_t *g, int way)
{
    int dx = (way == 4) - (way == 3), dy = (way == 2) - (way == 1);
    g->dx = (int8_t)dx;
    g->dy = (int8_t)dy;
    if (!br_open(g, g->c + dx, g->r + dy)) return 0;
    for (int i = BR_NCHICK; i > 0; i--) { g->wasc[i] = g->wasc[i - 1]; g->wasr[i] = g->wasr[i - 1]; }
    g->wasc[0] = g->c;
    g->wasr[0] = g->r;
    g->c = (int8_t)(g->c + dx);
    g->r = (int8_t)(g->r + dy);
    g->fx = g->x;
    g->fy = g->y;
    g->hop = BR_HOP;
    if (g->r < g->far) { g->far = g->r; g->points += 5u; }
    return BEV_HOP;
}

static uint32_t br_step(brood_t *g)
{
    uint32_t ev = 0;
    int near = 0, n = 0;
    if (g->st == BS_OVER) return 0;
    g->clock += STEP;
    for (int r = 0; r < g->rows; r++)
        if (g->l[r].kind == BL_RAIL && br_mod(g->clock + g->l[r].off, g->l[r].every) < BR_WARN) near = 1 + (int)(g->clock * 4.0f) % 2;
    if (near == 1 && g->bell != 1) ev |= BEV_BELL;
    g->bell = (uint8_t)near;
    if (g->st != BS_GO) {
        if ((g->t -= STEP) > 0.0f) return ev;
        if (g->st == BS_HIT) { br_start(g); return ev; }
        if (g->stage < 60u) g->stage++;
        br_make(g);
        return ev | BEV_STAGE;
    }
    if (g->hop <= 0.0f && g->np) {
        ev |= br_hop(g, g->pend[0]);
        g->pend[0] = g->pend[1];
        g->np--;
    }
    if (g->hop > 0.0f) {
        float q;
        g->hop -= STEP;
        q = g->hop > 0.0f ? g->hop / BR_HOP : 0.0f;
        g->x = br_x(g->c) + (g->fx - br_x(g->c)) * q;
        g->y = br_y(g->r) + (g->fy - br_y(g->r)) * q;
    }
    for (int i = 0; i < g->nk; i++) {                    /* the chicks: one waits, or follows a cell behind the last */
        chick_t *k = &g->k[i];
        float dx, dy;
        if (!k->with) {
            dx = k->x - g->x;
            dy = k->y - g->y;
            if (dx * dx + dy * dy > 144.0f) continue;
            for (int j = 0; j < g->nk; j++) k->with = (uint8_t)(k->with + (g->k[j].with != 0));
            k->with++;                                   /* its place in the line, from 1 */
            ev |= BEV_CHICK;
        }
        n = k->with - 1;
        k->c = g->wasc[n];
        k->r = g->wasr[n];
        dx = br_x(k->c) - k->x;
        dy = br_y(k->r) - k->y;
        k->x += u_clamp(dx, -0.8f, 0.8f);
        k->y += u_clamp(dy, -0.8f, 0.8f);
        for (int r = 0; r < g->rows; r++)
            if (u_abs(k->y - br_y(r)) < 9.0f && br_struck(g, r, k->x, 3.0f, g->clock)) {   /* it flutters back to where it was */
                for (int j = 0; j < g->nk; j++) if (g->k[j].with > k->with) g->k[j].with--;
                k->with = 0;
                k->c = k->hc;
                k->r = k->hr;
                k->x = br_x(k->c);
                k->y = br_y(k->r);
                ev |= BEV_LOST;
                break;
            }
    }
    for (int r = 0; r < g->rows; r++)
        if (u_abs(g->y - br_y(r)) < 9.0f && br_struck(g, r, g->x, 5.0f, g->clock)) {
            g->st = BS_HIT;
            g->t = 1.3f;
            if (--g->hens == 0) { g->st = BS_OVER; return ev | BEV_HIT | BEV_END; }
            return ev | BEV_HIT;
        }
    if (g->r == 0 && g->hop <= 0.0f) {                   /* home: the stage, and each chick more than the one before */
        n = 0;
        for (int i = 0; i < g->nk; i++) n += g->k[i].with != 0;
        g->points += 100u + 25u * (uint32_t)(n * (n + 1));
        if (n == g->nk) g->points += 100u;
        g->st = BS_HOME;
        g->t = 2.2f;
        ev |= BEV_CROSS;
    }
    return ev;
}

/* the title page's hen, and the tests': of all the ways to spend the next 14 hops' time unhurt, the one soonest at the top */
static void br_pilot(brood_t *g, float T)    /* T: seconds between her hops */
{
    enum { DEEP = 14 };
    static const int8_t DX[5] = {0, 0, 0, -1, 1}, DY[5] = {0, -1, 1, 0, 0};
    uint16_t cost[2][BR_ROWS][BR_COLS], top = 0xFFFF;
    uint8_t first[2][BR_ROWS][BR_COLS];
    int way = 0;
    if (g->st != BS_GO || g->hop > 0.0f || g->np) return;
    for (int r = 0; r < g->rows; r++) for (int c = 0; c < BR_COLS; c++) cost[0][r][c] = 0xFFFF;
    cost[0][g->r][g->c] = 0;
    first[0][g->r][g->c] = 0;
    for (int d = 0; d < DEEP; d++) {
        int a = d & 1, b = !a;
        float t = g->clock + T * (float)d;
        for (int r = 0; r < g->rows; r++) for (int c = 0; c < BR_COLS; c++) cost[b][r][c] = 0xFFFF;
        for (int r = 0; r < g->rows; r++)
            for (int c = 0; c < BR_COLS; c++) {
                if (cost[a][r][c] == 0xFFFF) continue;
                for (int m = 0; m < 5; m++) {
                    int rr = r + DY[m], cc = c + DX[m];
                    uint16_t v;
                    if (!br_open(g, cc, rr) || (r == 0 && m)) continue;
                    v = (uint16_t)(cost[a][r][c] + rr * 4 + (m > 1));
                    if (v >= cost[b][rr][cc]) continue;
                    if (br_struck(g, rr, br_x(cc), 10.0f, t) || br_struck(g, rr, br_x(cc), 10.0f, t + T * 0.5f) || br_struck(g, rr, br_x(cc), 10.0f, t + T)
                        || (m && br_struck(g, r, br_x(c), 8.0f, t + 0.06f))) continue;
                    cost[b][rr][cc] = v;
                    first[b][rr][cc] = d ? first[a][r][c] : (uint8_t)m;
                }
            }
    }
    for (int r = 0; r < g->rows; r++)
        for (int c = 0; c < BR_COLS; c++)
            if (cost[DEEP & 1][r][c] < top) { top = cost[DEEP & 1][r][c]; way = first[DEEP & 1][r][c]; }
    if (way) br_ask(g, way);
}
