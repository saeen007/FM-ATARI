/* SPDX-License-Identifier: GPL-3.0-or-later
 * SAUCER: the rules (an idea of Junaid Syed's). A flying saucer among mountains, with weight: the engine takes a moment
 * to build up, and what moves goes on moving. Rubies lie about; with all of them aboard it has to land where it began,
 * gently, before the fuel is gone. In the harder stages a tank waits by the far rubies. The stages are always the same.
 * Units: pixels, seconds, degrees; y grows downwards; tilt 0 is upright, + to the right. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define SC_COL 8                         /* the ground is given every 8 pixels, straight lines between */
#define SC_NCOL 141
#define SC_H 360                         /* the world's height */
#define SC_NRUBY 9
#define SC_NTANK 2
#define SC_PUSH 64.0f                    /* the engine, and the ground's pull */
#define SC_FOOT 8.0f                     /* from the saucer's middle to its feet */
#define SC_PAD 24.0f                     /* half the platform */
enum { CK_READY, CK_FLY, CK_WRECK, CK_DONE, CK_OVER };
enum { CEV_RUBY = 1, CEV_TANK = 2, CEV_WRECK = 4, CEV_DONE = 8, CEV_STAGE = 16, CEV_END = 32, CEV_ALL = 64, CEV_LOW = 128, CEV_DRY = 256, CEV_LAND = 512 };

typedef struct { float x, y; uint8_t on; } thing_t;
typedef struct {
    uint16_t g[SC_NCOL], c[SC_NCOL];     /* the ground, and the roof of the caves (0: open sky) */
    thing_t ruby[SC_NRUBY], tank[SC_NTANK];
    float x, y, vx, vy, a, want, power;  /* power: the engine, 0..1, on its way to where the trigger wants it */
    float fuel, burn, t, padx, pady, w;  /* fuel: 0..1; burn: a second at full power; w: the world's width */
    float wx, wy;                        /* where the last one was wrecked */
    uint8_t st, trig, level, left, nruby, ntank, ships, stage, rest;
    uint32_t points, rnd;
} saucer_t;

static const float SC_PULL[3] = {22.0f, 27.0f, 32.0f};

static float sc_at(const uint16_t *h, float x)
{
    int i = (int)(x / SC_COL);
    float f;
    if (i < 0) i = 0;
    if (i > SC_NCOL - 2) i = SC_NCOL - 2;
    f = u_clamp(x / SC_COL - (float)i, 0.0f, 1.0f);
    return (float)h[i] + ((float)h[i + 1] - (float)h[i]) * f;
}

static float sc_soft(float x, float y) { x = u_abs(x); y = u_abs(y); return x > y ? x + 0.4f * y : y + 0.4f * x; }

static void sc_place(saucer_t *g)        /* a saucer on the platform, full; the tanks are back, the rubies aboard stay aboard */
{
    g->x = g->padx;
    g->y = g->pady - SC_FOOT;
    g->vx = g->vy = g->a = g->want = g->power = 0.0f;
    g->fuel = 1.0f;
    g->rest = 1;
    g->st = CK_READY;
    g->t = 0.8f;
    for (int i = 0; i < g->ntank; i++) g->tank[i].on = 1;
}

static void sc_make(saucer_t *g)         /* a stage, from its number alone */
{
    static const float LAX[3] = {2.7f, 2.3f, 2.25f};
    int s = g->stage, cols = 61 + (s > 8 ? 8 : s) * 10, pad = 8, want = 3 + s / 2, k = 0;
    uint32_t r = (uint32_t)(s + 3) * 2654435761u ^ 0x5bd1e995u;
    float p1, p2, p3, tall = 36.0f + 9.0f * (float)(s > 7 ? 7 : s), far = 0.0f, path = 0.0f;
    for (int i = 0; i < 8; i++) u_next(&r);
    p1 = 180.0f * (u_rand(&r) + 1.0f);
    p2 = 180.0f * (u_rand(&r) + 1.0f);
    p3 = 180.0f * (u_rand(&r) + 1.0f);
    if (want > SC_NRUBY) want = SC_NRUBY;
    g->w = (float)((cols - 1) * SC_COL);
    for (int i = 0; i < SC_NCOL; i++) {
        float x = (float)i, y = 262.0f - tall * dr_sin(p1 + x * 9.5f) - 0.5f * tall * dr_sin(p2 + x * 20.0f) - 6.0f * dr_sin(p3 + x * 61.0f);
        g->g[i] = (uint16_t)u_clamp(y + 4.0f * u_rand(&r), 120.0f, 336.0f);
        g->c[i] = 0;
    }
    for (int i = pad - 4; i <= pad + 4; i++) g->g[i] = g->g[pad] < 180 ? 180 : g->g[pad];
    g->padx = (float)(pad * SC_COL);
    g->pady = (float)g->g[pad];
    if (s >= 3)                          /* caves: a roof over part of it, never closer than a saucer needs */
        for (int i = 24; i < cols; i++) {
            int in = (i - 24) % 46, low = 999;
            float y = 60.0f + 90.0f * (dr_sin(p2 + 40.0f + (float)i * 9.0f) + 1.0f);
            if (in > 30) continue;
            for (int j = i - 10; j <= i + 10; j++) if (j >= 0 && j < SC_NCOL && g->g[j] < low) low = g->g[j];
            low -= s > 7 ? 96 : 108;
            y = u_clamp(y, 0.0f, low > 0 ? (float)low : 0.0f);
            if (in < 11) y *= (float)in / 11.0f;         /* its mouths slope */
            if (in > 19) y *= (float)(30 - in) / 11.0f;
            g->c[i] = (uint16_t)y;
        }
    for (int tries = 0; k < want && tries < 600; tries++) {      /* the rubies: spread out, mostly down in the valleys */
        float x = 0.0f, y = 0.0f, lo = (float)(pad + 9) * SC_COL + (g->w - (float)(pad + 11) * SC_COL) * (float)k / (float)want, span = (g->w - (float)(pad + 11) * SC_COL) / (float)want;
        int ok = 1;
        for (int j = 0; j < 4; j++) {
            float q = lo + span * 0.5f * (u_rand(&r) + 1.0f), low = sc_at(g->g, q);
            for (float d = -16.0f; d <= 16.0f; d += 8.0f) if (sc_at(g->g, q + d) < low) low = sc_at(g->g, q + d);
            if (low > y) { y = low; x = q; }
        }
        y -= 17.0f + 14.0f * (u_rand(&r) + 1.0f) * (k % 3 == 2 ? 2.2f : 0.5f);
        for (float d = -24.0f; d <= 24.0f; d += 8.0f) if (y - 24.0f < sc_at(g->c, x + d)) ok = 0;
        for (int j = 0; j < k; j++) if (u_abs(g->ruby[j].x - x) < 44.0f) ok = 0;
        if (x < 40.0f || x > g->w - 24.0f || (!ok && tries < 500)) continue;
        g->ruby[k].x = x;
        g->ruby[k].y = y;
        g->ruby[k++].on = 1;
        if (x > far) far = x;
    }
    g->nruby = g->left = (uint8_t)k;
    g->ntank = 0;
    if (s >= 2) {                        /* a tank by the furthest ruby; later one half way too */
        for (int j = 0; j < (s >= 6 ? 2 : 1); j++) {
            float x = j ? g->padx + (far - g->padx) * 0.5f : far - 34.0f, low = 999.0f;
            for (float d = -16.0f; d <= 16.0f; d += 8.0f) if (sc_at(g->g, x + d) < low) low = sc_at(g->g, x + d);
            g->tank[j].x = x;
            g->tank[j].y = low - 20.0f;
            g->ntank++;
        }
    }
    path = 2.0f * (far - g->padx) + 60.0f * (float)k;    /* there and back, and down to each */
    g->burn = 1.0f / (LAX[g->level] * 0.5f * (path / 34.0f + 7.0f) * (g->ntank == 2 ? 0.58f : g->ntank ? 0.68f : 1.0f));
    sc_place(g);
}

static void sc_new(saucer_t *g, int level, int ships, int stage, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->ships = (uint8_t)ships;
    g->stage = (uint8_t)stage;
    g->points = 0;
    g->trig = 0;
    sc_make(g);
}

static void sc_turn(saucer_t *g, float d) { g->want = u_clamp(g->want + d, -90.0f, 90.0f); }

static int sc_gentle(const saucer_t *g)  /* slow and upright enough to land */
{
    static const float DOWN[3] = {36.0f, 30.0f, 25.0f};
    return g->vy < DOWN[g->level] && u_abs(g->vx) < DOWN[g->level] * 0.6f && u_abs(g->a) < 16.0f;
}

static uint32_t sc_wreck(saucer_t *g)
{
    g->wx = g->x;
    g->wy = g->y;
    if (--g->ships == 0) { g->st = CK_OVER; return CEV_WRECK | CEV_END; }
    g->st = CK_WRECK;
    g->t = 1.6f;
    return CEV_WRECK;
}

static uint32_t sc_step(saucer_t *g)
{
    uint32_t ev = 0;
    float s, c, was = g->fuel, floor;
    if (g->st == CK_OVER) return 0;
    if (g->st == CK_WRECK || g->st == CK_DONE) {
        if ((g->t -= STEP) > 0.0f) return 0;
        if (g->st == CK_WRECK) { sc_place(g); return 0; }
        if (g->stage < 60u) g->stage++;
        sc_make(g);
        return CEV_STAGE;
    }
    if (g->st == CK_READY) {
        if (g->t > 0.0f) { g->t -= STEP; return 0; }
        if (!g->trig) return 0;
        g->st = CK_FLY;
    }
    g->a += u_clamp(g->want - g->a, -0.9f, 0.9f);        /* 225 degrees a second at most */
    g->power += ((g->trig && g->fuel > 0.0f ? 1.0f : 0.0f) - g->power) * (g->trig ? 0.0075f : 0.012f);   /* half power after 0.4 s */
    if (g->power < 0.003f) g->power = 0.0f;
    if (g->trig && g->fuel > 0.0f) {
        g->fuel -= g->burn * STEP;
        if (g->fuel <= 0.0f) { g->fuel = 0.0f; ev |= CEV_DRY; }
        else if (was > 0.25f && g->fuel <= 0.25f) ev |= CEV_LOW;
    }
    s = dr_sin(g->a + 360.0f);
    c = dr_cos(g->a + 360.0f);
    if (g->rest) {                       /* on the platform until the engine lifts more than its weight */
        g->a = g->want = u_clamp(g->a, -10.0f, 10.0f);
        if (g->power * SC_PUSH * c <= SC_PULL[g->level]) {
            if (!g->left) {
                if ((g->t -= STEP) <= 0.0f) {
                    g->points += 100u + 25u * g->stage + (uint32_t)(g->fuel * 100.0f);
                    g->st = CK_DONE;
                    g->t = 2.6f;
                    return ev | CEV_DONE;
                }
            } else if (g->fuel <= 0.0f && g->power == 0.0f)
                return ev | sc_wreck(g);                 /* nothing to fly with */
            return ev;
        }
        g->rest = 0;
    }
    g->vx += s * g->power * SC_PUSH * STEP;
    g->vy += (SC_PULL[g->level] - c * g->power * SC_PUSH) * STEP;
    g->vx -= g->vx * 0.10f * STEP;                       /* a breath of air, no more */
    g->vy -= g->vy * 0.06f * STEP;
    g->x += g->vx * STEP;
    g->y += g->vy * STEP;
    if (g->x < 12.0f) { g->x = 12.0f; g->vx = u_abs(g->vx) * 0.3f; }
    if (g->x > g->w - 12.0f) { g->x = g->w - 12.0f; g->vx = -u_abs(g->vx) * 0.3f; }
    if (g->y < 12.0f) { g->y = 12.0f; if (g->vy < 0.0f) g->vy = 0.0f; }
    for (int i = 0; i < g->nruby; i++)
        if (g->ruby[i].on && sc_soft(g->ruby[i].x - g->x, g->ruby[i].y - g->y) < 19.0f) {
            g->ruby[i].on = 0;
            g->left--;
            g->points += 25u;
            ev |= CEV_RUBY;
            if (!g->left) ev |= CEV_ALL;
        }
    for (int i = 0; i < g->ntank; i++)
        if (g->tank[i].on && sc_soft(g->tank[i].x - g->x, g->tank[i].y - g->y) < 19.0f) {
            g->tank[i].on = 0;
            g->fuel = u_clamp(g->fuel + 0.6f, 0.0f, 1.0f);
            ev |= CEV_TANK;
        }
    floor = sc_at(g->g, g->x);
    if (u_abs(g->x - g->padx) < SC_PAD && g->y + SC_FOOT >= g->pady) {
        if (g->vy < 0.0f) return ev;
        if (!sc_gentle(g)) return ev | sc_wreck(g);
        g->y = g->pady - SC_FOOT;
        g->vx = g->vy = 0.0f;
        g->rest = 1;
        g->t = 0.5f;
        return ev | CEV_LAND;
    }
    for (int i = -2; i <= 2; i++) {      /* the hull: flat and wide, it leans */
        float hx = g->x + c * 5.0f * (float)i, hy = g->y + s * 5.0f * (float)i, r = i == -2 || i == 2 ? 2.0f : 5.0f;
        if (hy + r > sc_at(g->g, hx) || hy - r < sc_at(g->c, hx)) return ev | sc_wreck(g);
    }
    (void)floor;
    return ev;
}

/* the title page's pilot, and the tests': over the hills to the nearest ruby, and home */
static void sc_pilot(saucer_t *g)
{
    float tx = g->padx, ty = g->pady - SC_FOOT + 6.0f, top = 1e9f, roof = 0.0f, low = 999.0f, vx, vy, ax, ay, need, dir, home = 1.0f;
    int i0, i1, duck = 0;
    g->trig = 0;
    if (g->st == CK_READY) { g->trig = g->t <= 0.0f; return; }
    if (g->st != CK_FLY) return;
    if (g->rest && !g->left) return;
    if (g->rest) { g->trig = 1; return; }
    for (int i = 0; i < g->nruby; i++) {
        float d = u_abs(g->ruby[i].x - g->x);
        if (g->ruby[i].on && d < top) { top = d; tx = g->ruby[i].x; ty = g->ruby[i].y; home = 0.0f; }
    }
    if (g->fuel < 0.55f)
        for (int i = 0; i < g->ntank; i++)
            if (g->tank[i].on && u_abs(g->tank[i].x - g->x) < 130.0f) { tx = g->tank[i].x; ty = g->tank[i].y; home = 0.0f; }
    dir = tx > g->x ? 1.0f : -1.0f;
    i0 = (int)((g->x - (dir > 0.0f ? 16.0f : 92.0f)) / SC_COL);
    i1 = (int)((g->x + (dir > 0.0f ? 92.0f : 16.0f)) / SC_COL) + 1;
    if (u_abs(tx - g->x) < 48.0f) {                      /* near: only what is between here and there */
        i0 = (int)(((dir > 0.0f ? g->x : tx) - 13.0f) / SC_COL);
        i1 = (int)(((dir > 0.0f ? tx : g->x) + 13.0f) / SC_COL) + 1;
    }
    for (int i = i0; i <= i1; i++) {
        if (i < 0 || i >= SC_NCOL) continue;
        if ((float)g->g[i] < low) low = (float)g->g[i];
        if ((float)g->c[i] > roof) roof = (float)g->c[i];
    }
    if (u_abs(tx - g->x) > 13.0f || u_abs(g->vx) > 13.0f) {      /* across first, then down */
        float over = low - 26.0f;
        if (ty > over) ty = over;
        if (u_abs(tx - g->x) > 60.0f && ty > low - 40.0f) ty = low - 40.0f;
    }
    if (ty < roof + 26.0f) ty = roof + 26.0f;
    duck = g->y < roof + 24.0f;
    vx = u_clamp((tx - g->x) * 0.55f, -40.0f, 40.0f);
    if (g->y > low - 20.0f && u_abs(tx - g->x) > 14.0f) vx *= 0.25f;     /* up before it goes on */
    vy = u_clamp((ty - g->y) * 0.8f, -36.0f, home > 0.5f && g->pady - g->y < 40.0f ? 13.0f : duck ? 32.0f : u_abs(tx - g->x) > 48.0f ? 15.0f : 22.0f);
    if (duck) vx *= roof + 24.0f - g->y > 22.0f ? 0.15f : 0.5f;           /* down before it goes in */
    ax = (vx - g->vx) * 1.5f;
    ay = (vy - g->vy) * 2.4f - SC_PULL[g->level];
    if (ay > -6.0f) ay = -6.0f;
    need = dr_face(u_clamp(ax, -26.0f, 26.0f), ay - 8.0f);
    if (need > 180.0f) need -= 360.0f;
    if (home > 0.5f && u_abs(tx - g->x) < 12.0f && g->pady - g->y < 34.0f) need = u_clamp(need, -12.0f, 12.0f);
    g->want = u_clamp(need, -55.0f, 55.0f);
    g->trig = -ay > g->power * SC_PUSH * dr_cos(g->a + 360.0f);
}
