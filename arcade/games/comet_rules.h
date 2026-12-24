/* SPDX-License-Identifier: GPL-3.0-or-later
 * COMET: the rules. Two shields bat a comet between them; the sun in the middle pulls it off its line.
 * Units: pixels and seconds, on a field 240 wide; y grows downwards; side 0 is left, 1 right. */
#pragma once
#include "../util.h"

#define CO_W 240.0f
#define CO_SH 40.0f                      /* a shield's height */
#define CO_X0 18.0f                      /* where the comet's middle meets the left shield, and the right */
#define CO_X1 222.0f
#define CO_R 4.0f                        /* the comet's radius */

enum { EV_WALL = 1, EV_HIT = 2, EV_POINT = 4, EV_WIN = 8 };
enum { SUN_STILL, SUN_DRIFT, SUN_OFF };

typedef struct {
    float x, y, vx, vy;                  /* the comet's middle, and its speed */
    float sun, sunv;                     /* the sun's height, and its drift */
    float pad[2], want[2], aim[2];       /* the shields' middles, where they glide to; where a computer player waits */
    float wait, h;                       /* until the comet starts; the field's height */
    uint8_t score[2], cpu[2], level, to, over, mode;   /* over: 1 + the winner */
    int8_t to_side;
    uint16_t hits;
    uint32_t rnd;
} comet_t;

static float co_speed(const comet_t *g)  /* across: quicker with every third hit */
{
    static const float V[3] = {95.0f, 115.0f, 140.0f};
    uint32_t n = g->hits / 3u;
    return V[g->level] + 15.0f * (float)(n > 7u ? 7u : n);
}

static void co_fly(comet_t *g)           /* the comet and the sun, one step; the walls turn it back */
{
    if (g->mode == SUN_DRIFT) {
        g->sun += g->sunv * STEP;
        if (g->sun < g->h * 0.28f || g->sun > g->h * 0.72f) {
            g->sun = u_clamp(g->sun, g->h * 0.28f, g->h * 0.72f);
            g->sunv = -g->sunv;
        }
    }
    if (g->mode != SUN_OFF) {            /* the pull is only up and down, so it always gets across */
        float dx = g->x - CO_W * 0.5f, dy = g->sun - g->y, d2 = dx * dx + dy * dy;
        g->vy += dy * 14.0f / (1.0f + d2 * 0.0008f) * STEP;
        g->vy = u_clamp(g->vy, -260.0f, 260.0f);
    }
    g->x += g->vx * STEP;
    g->y += g->vy * STEP;
}

static int co_wall(comet_t *g)
{
    if (g->y >= CO_R && g->y <= g->h - CO_R)
        return 0;
    g->y = u_clamp(g->y, CO_R, g->h - CO_R);
    g->vy = -g->vy;
    return 1;
}

/* a computer player looks ahead once a hit, and misjudges it, more as a rally goes on (a shield reaches 24 either way) */
static void co_aim(comet_t *g, int side)
{
    static const float ERR[3] = {36.0f, 30.0f, 26.5f};
    comet_t f = *g;
    for (int i = 0; i < 1000 && (side ? f.x < CO_X1 : f.x > CO_X0); i++) {
        co_fly(&f);
        co_wall(&f);
    }
    g->aim[side] = f.y + u_rand(&g->rnd) * ERR[g->level] * (1.0f + 0.03f * (float)g->hits);
}

static void co_soon(comet_t *g)
{
    g->hits = 0;
    g->wait = 1.0f;
}

static void co_new(comet_t *g, float h, int cpu0, int cpu1, int level, int to, int mode, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->h = h;
    g->cpu[0] = (uint8_t)cpu0;
    g->cpu[1] = (uint8_t)cpu1;
    g->level = (uint8_t)level;
    g->to = (uint8_t)to;
    g->mode = (uint8_t)mode;
    g->score[0] = g->score[1] = g->over = 0;
    g->pad[0] = g->pad[1] = g->want[0] = g->want[1] = g->aim[0] = g->aim[1] = h * 0.5f;
    g->sun = h * 0.5f;
    g->sunv = 18.0f;
    g->x = 120.0f;
    g->y = 0.0f;
    g->vx = g->vy = 0.0f;
    g->to_side = (int8_t)(u_rand(&g->rnd) > 0.0f);
    co_soon(g);
}

static void co_move(comet_t *g, int side, float dy)
{
    g->want[side] = u_clamp(g->want[side] + dy, CO_SH * 0.5f, g->h - CO_SH * 0.5f);
}

static uint32_t co_step(comet_t *g)
{
    static const float QUICK[3] = {90.0f, 130.0f, 175.0f};
    uint32_t ev = 0;
    int side, s;
    float x0;
    if (g->over)
        return 0;
    side = g->vx > 0.0f;
    for (s = 0; s < 2; s++) {
        if (g->cpu[s]) {
            float m = QUICK[g->level] * STEP, to = g->wait <= 0.0f && s == side ? g->aim[s] : g->h * 0.5f;
            to = u_clamp(to, CO_SH * 0.5f, g->h - CO_SH * 0.5f);
            g->pad[s] = g->want[s] = g->pad[s] + u_clamp(to - g->pad[s], -m, m);
        } else
            g->pad[s] += (g->want[s] - g->pad[s]) * 0.14f;   /* a detent's jump glides, ~30 ms */
    }
    if (g->wait > 0.0f) {
        if ((g->wait -= STEP) <= 0.0f) {                     /* it falls in from the top or the bottom, past the sun */
            g->x = 120.0f;
            g->y = u_rand(&g->rnd) > 0.0f ? 12.0f : g->h - 12.0f;
            g->vx = g->to_side ? co_speed(g) : -co_speed(g);
            g->vy = u_rand(&g->rnd) * 40.0f;
            co_aim(g, g->to_side);
        }
        return 0;
    }
    x0 = g->x;
    co_fly(g);
    if (co_wall(g))
        ev |= EV_WALL;
    {
        float face = side ? CO_X1 : CO_X0, off = g->y - g->pad[side];
        if ((side ? x0 <= face && g->x > face : x0 >= face && g->x < face) && u_abs(off) < CO_SH * 0.5f + CO_R) {
            float v;
            g->hits++;                                       /* a round shield: the further from its middle, the steeper */
            v = co_speed(g);
            g->x = face;
            g->vx = side ? -v : v;
            g->vy = g->vy * 0.25f + off / (CO_SH * 0.5f) * v * 0.9f;
            co_aim(g, !side);
            ev |= EV_HIT;
        }
    }
    if (g->x < -CO_R || g->x > CO_W + CO_R) {
        int won = g->x < 0.0f;
        ev |= EV_POINT;
        g->to_side = (int8_t)!won;
        if (++g->score[won] >= g->to) {
            g->over = (uint8_t)(1 + won);
            ev |= EV_WIN;
        }
        co_soon(g);
    }
    return ev;
}
