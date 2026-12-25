/* SPDX-License-Identifier: GPL-3.0-or-later
 * HOOPS: the rules (an idea of Junaid Syed's). One hoop. A player turns up somewhere on the court, no farther out than the
 * three-point line, and has a few seconds: aim, hold for power, let go. Out of time, the ball goes as it is. Then the next
 * spot. Both have the same spots, mirrored, each at its own pace. The most points when the time is up; a ball already in
 * the air still counts. Units: pixels of the court, seconds; an angle of 0 is straight up the screen, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos */

#define HB_X 120.0f                      /* the hoop */
#define HB_Y 34.0f
#define HB_LINE 124.0f                   /* the three-point line */
#define HB_NEAR 36.0f                    /* the nearest spot */
#define HB_LEAST 12.0f                   /* how far a ball goes with no power, and with all of it */
#define HB_MOST 172.0f
#define HB_FULL 1.15f                    /* seconds of holding, for all of it */
#define HB_CLICK 3.0f                    /* degrees */
#define HB_DEEP 7.5f                     /* in: this far short or long, and to a side */
#define HB_WIDE 6.5f
#define HB_DOWN 0.5f                     /* after a shot, until the arms are down; then the run to the next spot, and only then the clock */
#define HB_RUN 0.75f
#define HB_BALLS 3                       /* a player's, in the air at once */
enum { HB_FLY, HB_IN, HB_OUT };
enum { HBV_SHOOT = 1, HBV_IN = 2, HBV_THREE = 4, HBV_RIM = 8, HBV_MISS = 16, HBV_LATE = 32, HBV_BUZZ = 64, HBV_END = 128, HBV_LAST = 256, HBV_BANK = 512 };

typedef struct {
    float x0, y0, x1, y1, t, len, dx, dy;        /* from, to, how long flown, for how long; dx, dy: which way it bounces off */
    uint8_t on, how, end, three;                 /* how: HB_*; end: what will happen: the HBV_* bits / 2 */
} hball_t;
typedef struct {
    float x, y, fx, fy, run, a, hold, clock, pose, think, need, miss, face;   /* fx, fy: the last spot; run: since it left that; hold: how long the key has been held; pose: since the shot; face: straight at the hoop; need, miss: a computer's */
    uint16_t points, shots, made;
    uint8_t cpu, key, was, three, streak, spot;
    hball_t b[HB_BALLS];
} shooter_t;
typedef struct {
    shooter_t p[2];
    float time, limit, swish;                    /* swish: since the last ball through the net */
    uint32_t rnd, row;
    uint8_t level, over, buzzed;
} court_t;

static float hb_u(uint32_t *r) { return 0.5f + 0.5f * u_rand(r); }

static void hb_spot(court_t *g, int s)   /* on to the next spot: the same for both, mirrored */
{
    shooter_t *p = &g->p[s];
    uint32_t r = (g->row ^ ((uint32_t)p->spot * 2654435761u)) | 1u;
    float d, a, most, off, way;
    for (int i = 0; i < 4; i++) (void)u_next(&r);
    p->three = hb_u(&r) < 0.3f;
    d = p->three ? HB_LINE + 2.0f : HB_NEAR + (HB_LINE - 16.0f - HB_NEAR) * hb_u(&r);
    most = d > 104.0f ? 52.0f : 72.0f;
    a = 1100.0f / d;                             /* (room for both, side by side) */
    a += (most - a) * hb_u(&r);
    way = u_rand(&r) > 0.0f ? -1.0f : 1.0f;      /* which side of the hoop */
    off = HB_CLICK * (float)(int)(5.0f + 9.0f * hb_u(&r));       /* turned away from the hoop by whole clicks: it can be hit dead on */
    if (u_rand(&r) > 0.0f) off = -off;
    if (s) { way = -way; off = -off; }
    p->fx = p->x;
    p->fy = p->y;
    p->run = 0.0f;
    p->x = HB_X + way * dr_sin(a) * d;
    p->y = HB_Y + dr_cos(a) * d;
    p->face = -way * a;
    p->a = p->face + off;
    p->spot++;
    p->hold = 0.0f;
    p->clock = g->limit;
    p->was = 1;                                  /* a key still down from the last shot doesn't count */
    p->need = d;
    p->think = 0.0f;
    p->miss = 999.0f;
}

static void hb_new(court_t *g, int cpu0, int cpu1, int level, float secs, float limit, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->row = u_next(&g->rnd);
    g->level = (uint8_t)level;
    g->time = secs;
    g->limit = limit;
    g->swish = 9.0f;
    g->over = g->buzzed = 0;
    for (int s = 0; s < 2; s++) {
        shooter_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->points = p->shots = p->made = 0;
        p->key = p->streak = p->spot = 0;
        p->pose = 9.0f;
        p->x = s ? 252.0f : -12.0f;              /* on from the sides */
        p->y = 120.0f;
        for (int i = 0; i < HB_BALLS; i++) p->b[i].on = 0;
        hb_spot(g, s);
    }
}

static int hb_ready(const shooter_t *p) { return p->pose >= HB_DOWN && p->run >= HB_RUN; }

static void hb_turn(court_t *g, int s, float clicks)
{
    shooter_t *p = &g->p[s];
    if (!g->buzzed && p->pose >= HB_DOWN) p->a += clicks * HB_CLICK;
}

static float hb_reach(float hold)        /* how far the ball goes */
{
    return HB_LEAST + (HB_MOST - HB_LEAST) * u_clamp(hold / HB_FULL, 0.0f, 1.0f);
}

static float hb_root(float v)
{
    float r = v > 1.0f ? v * 0.5f : 1.0f;
    for (int i = 0; i < 12; i++) r = 0.5f * (r + v / r);
    return r;
}

static void hb_shoot(court_t *g, int s)
{
    shooter_t *p = &g->p[s];
    hball_t *b = 0;
    float d = hb_reach(p->hold), ux = dr_sin(p->a), uy = -dr_cos(p->a), hx = HB_X - p->x, hy = HB_Y - p->y;
    float along = hx * ux + hy * uy, side = u_abs(hx * uy - hy * ux), deep = d - along;  /* the hoop, from the ball's own line */
    for (int i = 0; i < HB_BALLS; i++) if (!p->b[i].on) b = &p->b[i];
    p->shots++;
    p->pose = 0.0f;
    if (!b) return;                              /* (never: a ball is down again before the third) */
    b->on = 1;
    b->how = HB_FLY;
    b->three = p->three;
    b->x0 = p->x;
    b->y0 = p->y;
    b->x1 = p->x + ux * d;
    b->y1 = p->y + uy * d;
    b->t = 0.0f;
    b->len = 0.5f + 0.0036f * d;
    b->dx = 40.0f * u_rand(&g->rnd);
    b->dy = 20.0f + 25.0f * hb_u(&g->rnd);
    if (side < HB_WIDE && u_abs(deep) < HB_DEEP) b->end = 1;
    else if (side < HB_WIDE * 0.8f && deep > 0.0f && deep < 17.0f && u_abs(ux) < 0.72f) b->end = 2;      /* off the board, and in */
    else b->end = side < 14.0f && u_abs(deep) < 16.0f ? 3 : 4;                                           /* the rim, or nothing at all */
    if (b->end < 4) { b->x1 = b->end == 3 ? HB_X + u_clamp(b->x1 - HB_X, -8.0f, 8.0f) : HB_X; b->y1 = b->end == 2 ? HB_Y - 14.0f : HB_Y; }
}

static void hb_think(court_t *g, int s)  /* a computer player: turns a click at a time, and is off by a little */
{
    static const float WIDE[3] = {9.5f, 5.4f, 3.7f}, DEEP[3] = {15.0f, 9.6f, 7.4f}, CLICK[3] = {0.1f, 0.085f, 0.055f}, WAIT[3] = {0.42f, 0.32f, 0.15f};
    shooter_t *p = &g->p[s];
    float to, off;
    if (p->miss > 900.0f) {                      /* a new spot: how well this one will go */
        p->miss = WIDE[g->level] * 0.6f * (u_rand(&g->rnd) + u_rand(&g->rnd));
        p->need = u_clamp(p->need + DEEP[g->level] * 0.75f * (u_rand(&g->rnd) + u_rand(&g->rnd)), HB_LEAST, HB_MOST - 2.0f);
        p->think = WAIT[g->level] * (0.8f + 0.4f * hb_u(&g->rnd));
        p->key = 0;
    }
    if (p->key) { if (hb_reach(p->hold) >= p->need) p->key = 0; return; }
    if ((p->think -= STEP) > 0.0f) return;
    to = p->face + p->miss;
    off = to - p->a;
    while (off > 180.0f) off -= 360.0f;
    while (off < -180.0f) off += 360.0f;
    if (u_abs(off) > HB_CLICK * 0.55f) { hb_turn(g, s, off > 0.0f ? 1.0f : -1.0f); p->think = CLICK[g->level]; return; }
    p->key = 1;
}

static uint32_t hb_step(court_t *g, uint32_t by[2])
{
    uint32_t ev = 0;
    int flying = 0;
    by[0] = by[1] = 0;
    if (g->over) return 0;
    g->swish += STEP;
    if (!g->buzzed) {
        if (g->time > 10.0f && g->time - STEP <= 10.0f) ev |= HBV_LAST;
        if ((g->time -= STEP) <= 0.0f) { g->time = 0.0f; g->buzzed = 1; ev |= HBV_BUZZ; }
    }
    for (int s = 0; s < 2; s++) {
        shooter_t *p = &g->p[s];
        if (p->pose < 9.0f) {
            float was = p->pose;
            p->pose += STEP;
            if (was < HB_DOWN && p->pose >= HB_DOWN && !g->buzzed) hb_spot(g, s);     /* the arms come down, and off to the next spot */
        }
        if (!g->buzzed && p->pose >= HB_DOWN && p->run < HB_RUN) {
            p->run += STEP;
            if (!p->key) p->was = 0;             /* (a key pressed on the way counts from the spot) */
        } else if (!g->buzzed && hb_ready(p)) {
            int go = 0;
            if (p->cpu) hb_think(g, s);
            if (p->key && !p->was) p->hold += STEP;
            else if (!p->key) { go = p->hold > 0.0f; p->was = 0; }
            if ((p->clock -= STEP) <= 0.0f && !go) { go = 1; by[s] |= HBV_LATE; }
            if (go) { hb_shoot(g, s); by[s] |= HBV_SHOOT; }
        }
        for (int i = 0; i < HB_BALLS; i++) {
            hball_t *b = &p->b[i];
            if (!b->on) continue;
            b->t += STEP;
            if (b->how != HB_FLY) { if (b->t > (b->how == HB_IN ? 0.4f : 0.6f)) b->on = 0; continue; }
            flying++;
            if (b->t < b->len) continue;
            b->t = 0.0f;
            if (b->end <= 2) {
                b->how = HB_IN;
                p->points = (uint16_t)(p->points + (b->three ? 3 : 2));
                p->made++;
                if (p->streak < 99) p->streak++;
                g->swish = 0.0f;
                by[s] |= HBV_IN | (b->three ? HBV_THREE : 0u) | (b->end == 2 ? HBV_BANK : 0u);
            } else {
                b->how = HB_OUT;
                p->streak = 0;
                by[s] |= b->end == 3 ? HBV_RIM : HBV_MISS;
            }
        }
    }
    if (g->buzzed && !flying && g->swish > 0.5f) { g->over = 1; ev |= HBV_END; }
    return ev | by[0] | by[1];
}
