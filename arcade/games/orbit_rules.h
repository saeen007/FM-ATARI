/* SPDX-License-Identifier: GPL-3.0-or-later
 * ORBIT: the rules. Two ships about a planet that pulls on everything: with the engine off a ship falls round it, and a shot
 * bends, and may come all the way round to whoever fired it. The sky is one planet, a planet with a moon, or twins.
 * Units: pixels, seconds, degrees; heading 0 is up, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define OB_W 240.0f
#define OB_H 216.0f
#define OB_CX 120.0f
#define OB_CY 108.0f
#define OB_PULL 172800.0f                /* at 75 pixels, 48 a second goes round */
#define OB_START 82.0f
#define OB_SHOTS 10
#define OB_FAST 72.0f                    /* a shot, beside its ship's own speed */
#define OB_LIFE 7.0f
#define OB_GUN 0.42f
#define OB_BUBBLE 0.95f                  /* the shield, and until the next */
#define OB_REST 7.0f
enum { OK_READY, OK_FLY, OK_OVER };
enum { OSKY_ONE, OSKY_MOON, OSKY_TWINS };
enum { OBV_GO = 1, OBV_FIRE = 2, OBV_BOOM = 4, OBV_SHIELD = 8, OBV_BACK = 16, OBV_CRASH = 32, OBV_OWN = 64, OBV_END = 128, OBV_DUST = 256 };

typedef struct { float x, y, r, pull; } body_t;
typedef struct {
    float x, y, vx, vy, a, want, gap, bubble, rest, safe, gone;  /* bubble: the shield's time left; rest: until the next; gone: until it is back */
    float think, aim, miss, burn;                                /* a computer pilot's: the best shot found, by how much it misses */
    uint8_t cpu, lives, thrust, fire, shield, swas, wary;
} dart_t;
typedef struct { float x, y, vx, vy, t; uint8_t on, by; } orb_t;        /* t: how old */
typedef struct {
    dart_t p[2];
    orb_t s[OB_SHOTS];
    body_t b[2];
    float t, clock, moon, bx, by;                                /* bx, by: the last bang */
    uint8_t st, level, sky, bodies, win;
    uint32_t rnd;
} space_t;

static float ob_root(float v)            /* 1 / the square root */
{
    union { float f; uint32_t u; } k;
    k.f = v < 1.0f ? 1.0f : v;
    k.u = 0x5F3759DFu - (k.u >> 1);
    k.f *= 1.5f - 0.5f * v * k.f * k.f;
    return k.f * (1.5f - 0.5f * v * k.f * k.f);
}

static int ob_fall(const space_t *g, float *x, float *y, float *vx, float *vy, float dt, float r)    /* on for dt; 1: into a planet (r: how big it is itself) */
{
    float ax = 0.0f, ay = 0.0f;
    for (int i = 0; i < g->bodies; i++) {
        float dx = g->b[i].x - *x, dy = g->b[i].y - *y, d2 = dx * dx + dy * dy, e = ob_root(d2), k = g->b[i].pull * e * e * e;
        if (d2 < (g->b[i].r + r) * (g->b[i].r + r)) return 1;
        ax += dx * k;
        ay += dy * k;
    }
    *vx += ax * dt;
    *vy += ay * dt;
    *x += *vx * dt;
    *y += *vy * dt;
    return 0;
}

static void ob_sky(space_t *g)
{
    if (g->sky == OSKY_TWINS) {
        for (int i = 0; i < 2; i++) { body_t *b = &g->b[i]; b->x = OB_CX + (i ? 30.0f : -30.0f); b->y = OB_CY; b->r = 11.0f; b->pull = OB_PULL * 0.5f; }
        g->bodies = 2;
        return;
    }
    g->b[0].x = OB_CX; g->b[0].y = OB_CY; g->b[0].r = 16.0f; g->b[0].pull = OB_PULL;
    g->bodies = 1;
    if (g->sky != OSKY_MOON) return;
    g->b[1].x = OB_CX + dr_sin(g->moon) * 48.0f;
    g->b[1].y = OB_CY - dr_cos(g->moon) * 48.0f;
    g->b[1].r = 6.0f;
    g->b[1].pull = OB_PULL * 0.05f;
    g->bodies = 2;
}

static void ob_place(space_t *g, int s)  /* in orbit, on its own side (above or below the twins); the two go round opposite ways, and so meet */
{
    dart_t *p = &g->p[s];
    float at = (g->sky == OSKY_TWINS ? 0.0f : 270.0f) + (s ? 180.0f : 0.0f), v = 45.9f, way = s ? -90.0f : 90.0f;
    p->x = OB_CX + dr_sin(at) * OB_START;
    p->y = OB_CY - dr_cos(at) * OB_START;
    p->vx = dr_sin(at + way) * v;
    p->vy = -dr_cos(at + way) * v;
    p->a = p->want = at + way;
    p->gap = 0.3f;
    p->bubble = p->rest = p->gone = p->burn = 0.0f;
    p->safe = 2.0f;
    p->miss = 1e6f;
    p->aim = p->a;
    p->swas = 1;
    p->shield = p->fire = p->thrust = 0;
}

static void ob_new(space_t *g, int cpu0, int cpu1, int level, int lives, int sky, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->sky = (uint8_t)sky;
    g->st = OK_READY;
    g->t = 2.2f;
    g->clock = g->bx = g->by = 0.0f;
    g->moon = 0.0f;
    g->win = 0;
    ob_sky(g);
    for (int i = 0; i < OB_SHOTS; i++) g->s[i].on = 0;
    for (int s = 0; s < 2; s++) {
        g->p[s].cpu = (uint8_t)(s ? cpu1 : cpu0);
        g->p[s].lives = (uint8_t)lives;
        g->p[s].think = 0.1f + 0.05f * (float)s;
        g->p[s].wary = 0;
        ob_place(g, s);
    }
}

static void ob_turn(space_t *g, int s, float d) { if (g->st == OK_FLY && g->p[s].gone <= 0.0f) g->p[s].want += d; }

/* a shot fired now at a: how near it comes to the other ship, if that one only falls. (The moon is taken as standing still) */
static float ob_try(const space_t *g, int s, float a)
{
    const dart_t *p = &g->p[s], *o = &g->p[!s];
    float x = p->x + dr_sin(a) * 9.0f, y = p->y - dr_cos(a) * 9.0f, vx = p->vx + dr_sin(a) * OB_FAST, vy = p->vy - dr_cos(a) * OB_FAST;
    float ox = o->x, oy = o->y, ovx = o->vx, ovy = o->vy, best = 1e6f;
    for (int i = 0; i < 80; i++) {
        float dx, dy, d;
        if (ob_fall(g, &x, &y, &vx, &vy, 0.042f, 1.0f)) break;
        if (ob_fall(g, &ox, &oy, &ovx, &ovy, 0.042f, 5.0f)) break;
        dx = x - ox;
        dy = y - oy;
        d = dx * dx + dy * dy + (float)i * 0.6f;         /* (sooner is surer) */
        if (d < best) best = d;
    }
    return best;
}

/* where ship s is going with its engine off, its speed changed by dvx, dvy: 0 safe, 1 into a planet, 2 off the sky */
static int ob_ahead(const space_t *g, int s, float dvx, float dvy, int steps)
{
    space_t k = *g;
    dart_t *p = &k.p[s];
    p->vx += dvx;
    p->vy += dvy;
    for (int i = 0; i < steps; i++) {
        if (k.sky == OSKY_MOON) { k.moon -= 2.4f; if (k.moon < 0.0f) k.moon += 360.0f; ob_sky(&k); }
        if (ob_fall(&k, &p->x, &p->y, &p->vx, &p->vy, 0.06f, 9.0f)) return 1;
        if (p->x < 4.0f || p->y < 4.0f || p->x > OB_W - 4.0f || p->y > OB_H - 4.0f) return 2;
    }
    return 0;
}

static void ob_think(space_t *g, int s)  /* a computer pilot */
{
    static const float LOOK[3] = {0.1f, 0.1f, 0.1f}, NEAR[3] = {400.0f, 240.0f, 130.0f}, SHAKE[3] = {17.0f, 6.0f, 2.0f}, DARE[3] = {0.08f, 0.35f, 0.9f}, WARY[3] = {0.12f, 0.4f, 0.75f};
    dart_t *p = &g->p[s];
    const dart_t *o = &g->p[!s];
    float dx, dy, to, off;
    int danger;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = LOOK[g->level] * (1.0f + 0.3f * u_rand(&g->rnd));
    p->fire = p->thrust = p->shield = 0;
    danger = ob_ahead(g, s, 0.0f, 0.0f, 44);
    for (int i = 0; i < OB_SHOTS; i++) {                 /* a shot on its way here */
        const orb_t *b = &g->s[i];
        float ex = b->x - p->x, ey = b->y - p->y, ux = b->vx - p->vx, uy = b->vy - p->vy, near = ex * ux + ey * uy;
        if (!b->on || ex * ex + ey * ey > 1100.0f || near > 0.0f) continue;
        if (p->rest <= 0.0f && p->wary != i + 1) {
            p->wary = (uint8_t)(i + 1);
            if (0.5f + 0.5f * u_rand(&g->rnd) < WARY[g->level]) { p->shield = 1; p->swas = 0; }
        }
    }
    dx = p->x - OB_CX;
    dy = p->y - OB_CY;
    if (danger) {                                        /* falling in, or flying off: whatever makes the orbit round again */
        float side = dx * p->vy - dy * p->vx > 0.0f ? 1.0f : -1.0f, e = ob_root(dx * dx + dy * dy), v = side * e / ob_root(OB_PULL * e);
        float ex = -dy * v - p->vx, ey = dx * v - p->vy, near = 40.0f * e;
        ex += dx * e * near * 14.0f;                     /* (close in, outward first) */
        ey += dy * e * near * 14.0f;
        to = dr_face(ex, ey);
        p->miss = 1e6f;
    } else if (o->gone > 0.0f || o->safe > 0.8f) {
        to = p->want;
    } else {                                             /* the best shot known, tried again, and some others */
        float best = ob_try(g, s, p->aim), a = p->aim;
        for (int i = 0; i < 4; i++) {
            float c = i == 0 ? p->aim + 9.0f * u_rand(&g->rnd) : i == 1 ? p->aim + 3.0f * u_rand(&g->rnd) : i == 2 ? dr_face(o->x - p->x, o->y - p->y) + 50.0f * u_rand(&g->rnd) : 180.0f * u_rand(&g->rnd);
            float m = ob_try(g, s, c);
            if (m < best) { best = m; a = c; }
        }
        p->aim = a;
        p->miss = best;
        to = a + SHAKE[g->level] * u_rand(&g->rnd);
        if ((p->burn -= p->think) <= 0.0f) {             /* every so often another orbit, faster or slower */
            p->burn = 1.8f + 0.2f * u_rand(&g->rnd);
            for (int i = 0; i < 5; i++) {
                float c = 180.0f * u_rand(&g->rnd);
                if (ob_ahead(g, s, dr_sin(c) * 11.0f, -dr_cos(c) * 11.0f, 70)) continue;
                off = c - p->a;
                while (off > 180.0f) off -= 360.0f;
                while (off < -180.0f) off += 360.0f;
                p->want = p->a + off;
                p->burn += 1.0f;                         /* (over 2.4: burning) */
                break;
            }
        }
        if (p->burn > 2.55f) {
            to = p->want;
            p->thrust = u_abs(p->want - p->a) < 25.0f;
            if (!p->thrust) p->burn += p->think;         /* (turns first) */
        }
        off = a - p->a;
        while (off > 180.0f) off -= 360.0f;
        while (off < -180.0f) off += 360.0f;
        if (best < NEAR[g->level] && u_abs(off) < 5.0f + SHAKE[g->level] && 0.5f + 0.5f * u_rand(&g->rnd) < DARE[g->level]) p->fire = 1;
    }
    off = to - p->a;
    while (off > 180.0f) off -= 360.0f;
    while (off < -180.0f) off += 360.0f;
    p->want = p->a + off;
    if (danger && u_abs(off) < 40.0f) p->thrust = 1;
}

static void ob_lose(space_t *g, int s)
{
    dart_t *p = &g->p[s];
    g->bx = p->x;
    g->by = p->y;
    p->lives--;
    p->gone = 1.4f;
}

static uint32_t ob_step(space_t *g)
{
    uint32_t ev = 0;
    if (g->st == OK_OVER) return 0;
    if (g->st == OK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = OK_FLY;
        return OBV_GO;
    }
    g->clock += STEP;
    if (g->sky == OSKY_MOON) {                           /* it goes round the other way: 9 seconds a turn */
        g->moon -= 40.0f * STEP;
        if (g->moon < 0.0f) g->moon += 360.0f;
        ob_sky(g);
    }
    for (int s = 0; s < 2; s++) {
        dart_t *p = &g->p[s];
        float v2;
        if (p->gone > 0.0f) {
            if ((p->gone -= STEP) <= 0.0f && p->lives) ob_place(g, s);
            continue;
        }
        if (p->cpu) ob_think(g, s);
        p->a += u_clamp(p->want - p->a, -1.4f, 1.4f);    /* 350 degrees a second at most */
        if (p->a == p->want) {
            while (p->a >= 360.0f) p->a -= 360.0f;
            while (p->a < 0.0f) p->a += 360.0f;
            p->want = p->a;
        }
        if (p->gap > 0.0f) p->gap -= STEP;
        if (p->safe > 0.0f) p->safe -= STEP;
        if (p->bubble > 0.0f) p->bubble -= STEP;
        else if (p->rest > 0.0f) p->rest -= STEP;
        if (p->shield && !p->swas && p->rest <= 0.0f) { p->bubble = OB_BUBBLE; p->rest = OB_REST; ev |= OBV_SHIELD; }
        p->swas = p->shield;
        if (p->thrust) {
            p->vx += dr_sin(p->a) * 46.0f * STEP;
            p->vy -= dr_cos(p->a) * 46.0f * STEP;
        }
        v2 = p->vx * p->vx + p->vy * p->vy;
        if (v2 > 16900.0f) { p->vx *= 0.99f; p->vy *= 0.99f; }
        if (ob_fall(g, &p->x, &p->y, &p->vx, &p->vy, STEP, 4.0f)) { ob_lose(g, s); ev |= OBV_CRASH; continue; }
        if ((p->x < 5.0f && p->vx < 0.0f) || (p->x > OB_W - 5.0f && p->vx > 0.0f)) p->vx *= -0.45f;      /* the edge of the sky pushes back */
        if ((p->y < 5.0f && p->vy < 0.0f) || (p->y > OB_H - 5.0f && p->vy > 0.0f)) p->vy *= -0.45f;
        if (p->fire && p->gap <= 0.0f && p->bubble <= 0.0f) {
            int mine = 0, at = -1;
            for (int i = 0; i < OB_SHOTS; i++) { if (!g->s[i].on) at = i; else if (g->s[i].by == s) mine++; }
            if (mine < 4 && at >= 0) {
                orb_t *b = &g->s[at];
                b->on = 1;
                b->by = (uint8_t)s;
                b->t = 0.0f;
                b->x = p->x + dr_sin(p->a) * 9.0f;
                b->y = p->y - dr_cos(p->a) * 9.0f;
                b->vx = p->vx + dr_sin(p->a) * OB_FAST;
                b->vy = p->vy - dr_cos(p->a) * OB_FAST;
                p->gap = OB_GUN;
                ev |= OBV_FIRE;
            }
        }
    }
    for (int i = 0; i < OB_SHOTS; i++) {
        orb_t *b = &g->s[i];
        if (!b->on) continue;
        if ((b->t += STEP) > OB_LIFE || b->x < -60.0f || b->y < -60.0f || b->x > OB_W + 60.0f || b->y > OB_H + 60.0f) { b->on = 0; continue; }
        if (ob_fall(g, &b->x, &b->y, &b->vx, &b->vy, STEP, 0.0f)) { b->on = 0; ev |= OBV_DUST; continue; }
        for (int s = 0; s < 2 && b->on; s++) {
            dart_t *p = &g->p[s];
            float dx = b->x - p->x, dy = b->y - p->y, r = p->bubble > 0.0f ? 11.0f : 6.0f;
            if (p->gone > 0.0f || (b->by == s && b->t < 0.7f) || dx * dx + dy * dy > r * r) continue;
            if (p->bubble > 0.0f) {                      /* back the way it came, and now it is this ship's */
                float ux = b->vx - p->vx, uy = b->vy - p->vy;
                if (ux * dx + uy * dy > 0.0f) continue;  /* (going away already) */
                b->vx = p->vx - ux;
                b->vy = p->vy - uy;
                b->x = p->x + dx * 1.2f;
                b->y = p->y + dy * 1.2f;
                b->by = (uint8_t)s;
                b->t = 0.0f;
                ev |= OBV_BACK;
            } else if (p->safe <= 0.0f) {
                b->on = 0;
                ob_lose(g, s);
                ev |= OBV_BOOM | (b->by == s ? OBV_OWN : 0u);
            }
        }
    }
    if (!g->p[0].lives || !g->p[1].lives) {
        g->win = (uint8_t)(!g->p[0].lives && !g->p[1].lives ? 3 : g->p[0].lives ? 1 : 2);
        g->st = OK_OVER;
        ev |= OBV_END;
    }
    return ev;
}
