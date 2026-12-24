/* SPDX-License-Identifier: GPL-3.0-or-later
 * BEACON: the rules. Two lighthouses on a dark coast, a keeper each. A ship in the light sails for the harbour and
 * round the rocks it sees; one in the dark only drifts. A rock is hidden until both beams cross on it: then it gets a
 * buoy, and every ship keeps clear of it. A held trigger opens a beam wide while its oil lasts. Three wrecks: the end.
 * Units: pixels and seconds; y grows downwards; a beam's angle is from straight up, + to the right. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define BE_SHIPS 6
#define BE_ROCKS 8
#define BE_LX 14.0f                      /* the lamps: the left one's x, and their height */
#define BE_PORT 120.0f
enum { LK_DUSK, LK_NIGHT, LK_DAWN, LK_OVER };
enum { LEV_HOME = 1, LEV_WRECK = 2, LEV_BUOY = 4, LEV_DAWN = 8, LEV_DUSK = 16, LEV_END = 32 };

typedef struct { float x, y, vx, vy, sway; uint8_t on, lit; } ship_t;
typedef struct { float x, y, seen; uint8_t buoy; } rock_t;
typedef struct { float a, want, oil; uint8_t trig, wide, cpu; } lamp_t;
typedef struct {
    lamp_t l[2];
    ship_t s[BE_SHIPS];
    rock_t r[BE_ROCKS];
    float t, next, h, wx, wy;            /* h: the lamps' height; the last wreck's place */
    uint8_t st, level, nrock, tocome, night, left;
    uint32_t points, rnd;
} beacon_t;

static float be_half(const beacon_t *g, int s)           /* half a beam's angle */
{
    static const float HALF[3] = {10.0f, 8.0f, 6.5f};
    return HALF[g->level] * (g->l[s].wide ? 2.1f : 1.0f);
}

/* the beam's edges on a row dy over the lamps */
static void be_edges(const beacon_t *g, int s, float dy, float *x0, float *x1)
{
    float half = be_half(g, s), a = u_clamp(g->l[s].a - half, -88.5f, 88.5f), b = u_clamp(g->l[s].a + half, -88.5f, 88.5f), x = s ? 240.0f - BE_LX : BE_LX;
    *x0 = x + dy * dr_sin(a) / dr_cos(a);
    *x1 = x + dy * dr_sin(b) / dr_cos(b);
}

static int be_lit(const beacon_t *g, int s, float x, float y)
{
    float a, b;
    if (y > g->h - 1.0f) return 0;
    be_edges(g, s, g->h - y, &a, &b);
    return x > a - 3.0f && x < b + 3.0f;
}

static void be_night(beacon_t *g)        /* the next night: rocks laid anew */
{
    int want = 3 + g->night / 2, k = 0;
    if (want > BE_ROCKS) want = BE_ROCKS;
    for (int tries = 0; k < want && tries < 400; tries++) {
        float x = 120.0f + 88.0f * u_rand(&g->rnd), y = g->h * (0.5f + 0.26f * u_rand(&g->rnd));
        int ok = 1;
        for (int i = 0; i < k; i++) if (u_abs(x - g->r[i].x) < 44.0f && u_abs(y - g->r[i].y) < 34.0f) ok = 0;
        if (!ok) continue;
        g->r[k].x = x;
        g->r[k].y = y;
        g->r[k].seen = 0.0f;
        g->r[k++].buoy = 0;
    }
    g->nrock = (uint8_t)k;
    for (int i = 0; i < BE_SHIPS; i++) g->s[i].on = 0;
    g->tocome = (uint8_t)(4 + g->night > 14 ? 14 : 4 + g->night);
    g->next = 0.2f;
    g->st = LK_DUSK;
    g->t = 2.0f;
}

static void be_new(beacon_t *g, float h, int cpu, int level, uint32_t rnd)    /* cpu: a bit for each lamp the computer keeps */
{
    g->rnd = rnd ? rnd : 1u;
    g->h = h;
    g->level = (uint8_t)level;
    g->night = 0;
    g->left = 3;
    g->points = 0;
    for (int s = 0; s < 2; s++) {
        g->l[s].a = g->l[s].want = s ? -35.0f : 35.0f;
        g->l[s].oil = 1.0f;
        g->l[s].trig = g->l[s].wide = 0;
        g->l[s].cpu = (uint8_t)(cpu >> s & 1);
    }
    be_night(g);
}

static void be_turn(beacon_t *g, int s, float d) { g->l[s].want = u_clamp(g->l[s].want + d, s ? -86.0f : -20.0f, s ? 20.0f : 86.0f); }

static float be_way(const beacon_t *g, int s, float x, float y)
{
    float a = dr_face(x - (s ? 240.0f - BE_LX : BE_LX), y - g->h);
    return a > 180.0f ? a - 360.0f : a;
}

static void be_keep(beacon_t *g, int s)  /* a computer keeper: the ship that needs it most, else a rock without a buoy */
{
    float top = -1e9f, x = 120.0f, y = 60.0f;
    g->l[s].trig = 0;
    for (int i = 0; i < BE_SHIPS; i++) {
        const ship_t *p = &g->s[i];
        float v;
        if (!p->on || p->y < 4.0f || p->y > g->h - 14.0f) continue;
        v = p->y + 0.5f * u_abs(p->x - BE_PORT) - (be_lit(g, !s, p->x, p->y) ? 130.0f : 0.0f) - 0.12f * u_abs(p->x - (s ? 200.0f : 40.0f)) + (be_lit(g, s, p->x, p->y) ? 12.0f : 0.0f);
        for (int k = 0; k < g->nrock; k++) if (!g->r[k].buoy && u_abs(g->r[k].x - p->x) < 24.0f && g->r[k].y > p->y && g->r[k].y < p->y + 40.0f) v += 40.0f;
        if (v > top) { top = v; x = p->x + p->vx * 0.4f; y = p->y + p->vy * 0.4f; }
    }
    if (top < 0.0f)
        for (int k = 0; k < g->nrock; k++) if (!g->r[k].buoy) { x = g->r[k].x; y = g->r[k].y; break; }
    g->l[s].want = be_way(g, s, x, y);
}

static uint32_t be_step(beacon_t *g)
{
    static const float SAIL[3] = {20.0f, 23.0f, 27.0f}, DRIFT[3] = {8.0f, 10.0f, 13.0f}, EVERY[3] = {7.5f, 6.0f, 4.8f};
    uint32_t ev = 0;
    int out = 0;
    if (g->st == LK_OVER) return 0;
    for (int s = 0; s < 2; s++) {
        lamp_t *l = &g->l[s];
        if (l->cpu) be_keep(g, s);
        be_turn(g, s, 0.0f);
        l->a += u_clamp(l->want - l->a, -0.5f, 0.5f);    /* 125 degrees a second: it is a heavy lamp */
        l->wide = l->trig && l->oil > 0.0f;
        l->oil = u_clamp(l->oil + (l->wide ? -STEP / 2.5f : l->trig ? 0.0f : STEP / 9.0f), 0.0f, 1.0f);
    }
    if (g->st != LK_NIGHT) {
        if ((g->t -= STEP) > 0.0f) return 0;
        if (g->st == LK_DUSK) { g->st = LK_NIGHT; return LEV_DUSK; }
        if (g->night < 60u) g->night++;
        be_night(g);
        return 0;
    }
    if (g->tocome && (g->next -= STEP) <= 0.0f)
        for (int i = 0; i < BE_SHIPS; i++) {
            ship_t *p = &g->s[i];
            if (p->on) continue;
            p->on = 1;
            p->lit = 0;
            p->x = 120.0f + 92.0f * u_rand(&g->rnd);
            p->y = -8.0f;
            p->vx = 0.0f;
            p->vy = DRIFT[g->level];
            p->sway = 4.0f * u_rand(&g->rnd);
            g->tocome--;
            g->next = EVERY[g->level] * (1.0f - 0.04f * (float)(g->night > 10u ? 10u : g->night)) * (1.0f + 0.25f * u_rand(&g->rnd));
            break;
        }
    for (int k = 0; k < g->nrock; k++) {
        rock_t *r = &g->r[k];
        if (r->buoy) continue;
        if (be_lit(g, 0, r->x, r->y) && be_lit(g, 1, r->x, r->y)) r->seen += STEP;
        else if (r->seen > 0.0f) r->seen -= STEP;
        if (r->seen > 0.4f) { r->buoy = 1; g->points += 15u; ev |= LEV_BUOY; }
    }
    for (int i = 0; i < BE_SHIPS && g->st == LK_NIGHT; i++) {
        ship_t *p = &g->s[i];
        float tx, ty, port = g->h - 4.0f;
        int bad = 0;
        if (!p->on) continue;
        out = 1;
        p->lit = (uint8_t)(be_lit(g, 0, p->x, p->y) || be_lit(g, 1, p->x, p->y) || (p->y > g->h - 34.0f && u_abs(p->x - BE_PORT) < 40.0f));      /* (the harbour's own lights) */
        if (p->lit) {
            float a = dr_face(BE_PORT - p->x, port - p->y);
            tx = dr_sin(a) * SAIL[g->level];
            ty = -dr_cos(a) * SAIL[g->level];
        } else { tx = p->sway; ty = DRIFT[g->level]; }
        for (int k = 0; k < g->nrock; k++) {             /* round what it can see */
            const rock_t *r = &g->r[k];
            float dx = p->x - r->x, dy = p->y - r->y, d2 = dx * dx + dy * dy, q;
            if ((!p->lit && !r->buoy) || d2 > 36.0f * 36.0f || dy > 14.0f) continue;
            q = (1.0f - d2 / 1296.0f);
            tx += (dx < 0.0f || (dx < 2.0f && r->x > BE_PORT) ? -1.0f : 1.0f) * q * 46.0f;
            if (dy < 0.0f) ty *= 1.0f - 0.75f * q;       /* it slows, and edges by */
        }
        p->vx += (tx - p->vx) * 0.012f;
        p->vy += (ty - p->vy) * 0.012f;
        p->x = u_clamp(p->x + p->vx * STEP, 10.0f, 230.0f);
        p->y += p->vy * STEP;
        for (int k = 0; k < g->nrock; k++) {
            float dx = p->x - g->r[k].x, dy = p->y - g->r[k].y;
            if (dx * dx + dy * dy < 100.0f) bad = 1;
        }
        if (p->y > port - 6.0f) {
            if (u_abs(p->x - BE_PORT) < 30.0f) { p->on = 0; g->points += 25u; ev |= LEV_HOME; continue; }
            if (p->y > port) bad = 1;
        }
        if (bad) {
            p->on = 0;
            g->wx = p->x;
            g->wy = p->y;
            ev |= LEV_WRECK;
            if (--g->left == 0) { g->st = LK_OVER; return ev | LEV_END; }
        }
    }
    if (!out && !g->tocome) {                            /* all in: a new day, and one more wreck allowed */
        g->st = LK_DAWN;
        g->t = 2.4f;
        g->points += 50u * (g->night + 1u);
        if (g->left < 5) g->left++;
        ev |= LEV_DAWN;
    }
    return ev;
}
