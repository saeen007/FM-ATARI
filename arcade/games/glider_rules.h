/* SPDX-License-Identifier: GPL-3.0-or-later
 * GLIDER: the rules. A paper plane over a city at night, without an engine: down is speed, speed is height, and the warm air
 * over the chimneys is the rest. The knob sets the nose. A key blows at it from behind; the breath for that comes back by
 * itself, or at once from a lantern. Where it comes down the next plane is thrown. The farthest wins.
 * Units: pixels, seconds, degrees; h is up from the street; an angle of 0 is level, + is up. The city has no end: a house
 * for every GL_CELL pixels, always the same one for the same seed. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos */

#define GL_CELL 72
#define GL_TOP 300.0f                    /* no higher */
#define GL_G 120.0f
#define GL_DRAG 0.0036f                  /* fast costs, */
#define GL_SLOW 43000.0f                 /* and slow costs: best at 58 pixels a second, about 5 forward for 1 down */
#define GL_STALL 30.0f
#define GL_UP 7                          /* clicks of the knob, 7.5 degrees each: so many up, */
#define GL_DIVE (-5)                     /* so many down, */
#define GL_REST 14.0f                    /* and at 0 it glides, this far down: speed stays, height goes */
#define GL_BREATH 7.0f                   /* seconds for a breath */
#define GL_WARM 18.0f                    /* half the width of the warm air */
#define GL_RISE 170.0f                   /* and how high it goes above its roof */
enum { GLK_READY, GLK_FLY, GLK_OVER };
enum { GLV_GO = 1, GLV_DOWN = 2, GLV_THROW = 4, GLV_BLOW = 8, GLV_LAMP = 16, GLV_STALL = 32, GLV_END = 64, GLV_WARM = 128 };

typedef struct { int32_t x0, x1, h, cx, lamp; uint8_t fire, look; } house_t;       /* cx: the chimney; fire: it is warm; lamp: a lantern so high over the middle, 0: none */
typedef struct {
    float x, h, v, a;                    /* a: the way it flies */
    float breath, down, think, warm, blow, far;                  /* down: the plane has landed, for so long yet; blow: just blown, for the picture */
    int nose, planes, lamp;              /* planes: with this one; lamp: the last house whose lantern it has taken */
    uint8_t cpu, key, was, stall, slip;
} plane_t;
typedef struct {
    plane_t p[2];
    float t;
    uint32_t city, rnd;
    uint8_t st, two, level, win;         /* win: 1 left, 2 right, 0 nobody */
} glide_t;

static uint32_t gl_hash(uint32_t a, int32_t k)
{
    a ^= (uint32_t)k * 2654435761u;
    a ^= a >> 15; a *= 2246822519u;
    a ^= a >> 13; a *= 3266489917u;
    return a ^ a >> 16;
}

static int gl_fire(const glide_t *g, int32_t k)  /* fewer and fewer */
{
    int often = 50 - (k / 5 < 26 ? k / 5 : 26) - 4 * g->level;
    return k > 0 && (int)(gl_hash(g->city + 7u, k) % 100u) < often;
}

static house_t gl_house(const glide_t *g, int32_t k)
{
    uint32_t r = gl_hash(g->city, k);
    int32_t w = 44 + (int32_t)(r % 22u), grow = k < 0 ? 0 : k < 120 ? k : 120;
    house_t o;
    o.x0 = k * GL_CELL + 4;
    o.x1 = o.x0 + w;
    o.h = 24 + (int32_t)((r >> 6) % (uint32_t)(36 + grow / 3));
    if (k > 4 && (r >> 12) % 7u == 0u) o.h += 34 + grow / 3;     /* a tower */
    o.cx = o.x0 + 10 + (int32_t)((r >> 16) % (uint32_t)(w - 20));
    o.fire = (uint8_t)(gl_fire(g, k) || (k > 2 && !gl_fire(g, k - 1) && !gl_fire(g, k - 2) && !gl_fire(g, k - 3) && k % 2));
    o.lamp = k > 3 && (r >> 21) % 6u == 0u ? o.h + 40 + (int32_t)((r >> 24) % 70u) : 0;
    o.look = (uint8_t)((r >> 9) & 3u);
    return o;
}

static int32_t gl_cell(float x) { int32_t i = (int32_t)x; return i < 0 ? -1 : i / GL_CELL; }

static float gl_roof(const glide_t *g, float x)  /* what is under x */
{
    house_t o = gl_house(g, gl_cell(x));
    float h = x >= (float)o.x0 && x < (float)o.x1 ? (float)o.h : 0.0f;
    if (u_abs(x - (float)o.cx) < 5.0f) h += 12.0f;
    return h;
}

static float gl_warm(const glide_t *g, float x, float h)         /* how fast the air rises */
{
    static const float LIFT[3] = {74.0f, 66.0f, 60.0f};
    float best = 0.0f;
    int32_t k = gl_cell(x);
    for (int32_t i = k - 1; i <= k + 1; i++) {
        house_t o = gl_house(g, i);
        float d = u_abs(x - (float)o.cx), up = h - (float)o.h, s;
        if (!o.fire || d > GL_WARM || up < 0.0f || up > GL_RISE) continue;
        s = LIFT[g->level] * (1.0f - 0.5f * d / GL_WARM) * (up < GL_RISE - 60.0f ? 1.0f : (GL_RISE - up) / 60.0f);
        if (s > best) best = s;
    }
    return best;
}

static void gl_throw(const glide_t *g, plane_t *p)
{
    float top = 0.0f;
    for (int i = 0; i < 8; i++) { float h = gl_roof(g, p->x + 18.0f * (float)i); if (h > top) top = h; }
    p->h = top + 92.0f;
    p->v = 84.0f;
    p->a = -5.0f;
    p->nose = 0;
    p->breath = 1.0f;
    p->stall = 0;
    p->was = 1;
    p->warm = p->blow = p->down = 0.0f;
}

static void gl_new(glide_t *g, int two, int cpu0, int cpu1, int level, int planes, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->city = u_next(&g->rnd);
    g->st = GLK_READY;
    g->t = 2.4f;
    g->two = (uint8_t)two;
    g->level = (uint8_t)level;
    g->win = 0;
    for (int s = 0; s < 2; s++) {
        plane_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->x = 20.0f;
        p->far = 0.0f;
        p->planes = planes;
        p->lamp = -1;
        p->think = 0.0f;
        p->key = p->slip = 0;
        gl_throw(g, p);
    }
}

static void gl_tilt(glide_t *g, int s, int d)
{
    plane_t *p = &g->p[s];
    if (g->st != GLK_FLY || p->down > 0.0f) return;
    p->nose += d;
    if (p->nose > GL_UP) p->nose = GL_UP;
    if (p->nose < GL_DIVE) p->nose = GL_DIVE;
}

static float gl_sin(float a) { return a < 0.0f ? -dr_sin(-a) : dr_sin(a); }

static void gl_fly(const glide_t *g, plane_t *p, float dt)       /* the flying itself */
{
    float want = (float)p->nose * 7.5f - GL_REST, turn, air = p->stall ? 0.0f : gl_warm(g, p->x, p->h);
    if (p->v < GL_STALL) p->stall = 1;
    if (p->stall) { want = -40.0f; if (p->v > GL_STALL + 16.0f) p->stall = 0; }          /* too slow: the nose drops until there is speed again */
    turn = u_clamp(want - p->a, -1.0f, 1.0f) * (p->stall ? 110.0f : 40.0f + p->v) * dt;
    if (u_abs(turn) > u_abs(want - p->a)) turn = want - p->a;
    p->a += turn;
    p->v += (-GL_G * gl_sin(p->a) - GL_DRAG * p->v * p->v - GL_SLOW / (p->v * p->v + 200.0f)) * dt;
    if (p->v < 12.0f) p->v = 12.0f;
    p->warm += (air - p->warm) * u_clamp(9.0f * dt, 0.0f, 1.0f);
    p->x += p->v * dr_cos(p->a < 0.0f ? -p->a : p->a) * dt;
    p->h += (p->v * gl_sin(p->a) + p->warm) * dt;
    if (p->h > GL_TOP) p->h = GL_TOP;
}

static int gl_hit(const glide_t *g, const plane_t *p) { return p->h - 3.0f < gl_roof(g, p->x + 5.0f) || p->h - 2.0f < gl_roof(g, p->x - 5.0f); }

static void gl_pilot(glide_t *g, plane_t *p)     /* the FM-1 tries a few ways to hold the nose, and takes the one that ends best */
{
    static const float SEE[3] = {1.0f, 1.8f, 3.4f}, EVERY[3] = {0.34f, 0.22f, 0.16f};
    static const int8_t TRY[5] = {-4, -1, 0, 2, 6};
    float top = -1e9f;
    int best = p->nose, crash = 1;
    p->key = 0;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = EVERY[g->level];
    for (int i = 0; i < 25; i++) {                       /* first so, then so */
        plane_t q = *p;
        float t = 0.0f, v;
        int dead = 0;
        for (; t < SEE[g->level]; t += 0.08f) {
            q.nose = TRY[t < SEE[g->level] * 0.4f ? i % 5 : i / 5];
            gl_fly(g, &q, 0.08f);
            if (gl_hit(g, &q)) { dead = 1; break; }
        }
        v = dead ? -5000.0f + 1000.0f * t : q.h + q.v * q.v / (2.0f * GL_G) + 0.12f * (q.x - p->x) - (q.stall ? 30.0f : 0.0f);
        if (g->level < 2) v += (g->level ? 14.0f : 34.0f) * u_rand(&g->rnd);
        if (v > top) { top = v; best = TRY[i % 5]; crash = dead; }
    }
    p->nose = best;
    p->key = p->breath >= 1.0f && !p->was && (crash || p->v < 44.0f);
}

static uint32_t gl_move(glide_t *g, plane_t *p)
{
    uint32_t ev = 0;
    uint8_t was = p->stall;
    int32_t k;
    float air = p->warm;
    house_t o;
    if (p->planes <= 0) return 0;
    if (p->down > 0.0f) {
        if ((p->down -= STEP) > 0.0f) return 0;
        gl_throw(g, p);
        return GLV_THROW;
    }
    if (p->cpu) gl_pilot(g, p);
    p->breath = u_clamp(p->breath + STEP / GL_BREATH, 0.0f, 1.0f);
    if (p->blow > 0.0f) p->blow -= STEP;
    if (p->key && !p->was && p->breath >= 1.0f) {
        p->breath = 0.0f;
        p->blow = 0.4f;
        p->v += 40.0f;
        p->stall = 0;
        ev |= GLV_BLOW;
    }
    p->was = p->key;
    gl_fly(g, p, STEP);
    if (p->stall && !was) ev |= GLV_STALL;
    if (p->warm > 30.0f && air <= 30.0f) ev |= GLV_WARM;
    if (p->x > p->far) p->far = p->x;
    k = gl_cell(p->x);
    o = gl_house(g, k);
    if (o.lamp && p->lamp < k && u_abs(p->x - (float)(k * GL_CELL + 36)) < 12.0f && u_abs(p->h - (float)o.lamp) < 15.0f) {
        p->lamp = k;
        p->breath = 1.0f;
        ev |= GLV_LAMP;
    }
    if (gl_hit(g, p)) {
        p->planes--;
        p->down = 1.6f;
        ev |= GLV_DOWN;
    }
    return ev;
}

static int gl_metres(const plane_t *p) { return (int)((p->far - 20.0f) * 0.1f); }

static uint32_t gl_step(glide_t *g, uint32_t by[2])
{
    int a, b;
    by[0] = by[1] = 0;
    if (g->st == GLK_OVER) return 0;
    if (g->st == GLK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = GLK_FLY;
        return GLV_GO;
    }
    by[0] = gl_move(g, &g->p[0]);
    if (g->two) by[1] = gl_move(g, &g->p[1]);
    a = g->p[0].planes > 0 || g->p[0].down > 0.0f;       /* (the last one is seen to land) */
    b = g->two && (g->p[1].planes > 0 || g->p[1].down > 0.0f);
    if (g->p[0].planes <= 0 && g->p[0].down > 0.0f) g->p[0].down -= STEP;
    if (g->p[1].planes <= 0 && g->p[1].down > 0.0f) g->p[1].down -= STEP;
    if (g->two && a != b && gl_metres(&g->p[!a]) > gl_metres(&g->p[a]) && g->p[!a].planes > 0) a = b = 0;     /* the other is out, and passed: it is won */
    if (a || b) return 0;
    g->st = GLK_OVER;
    a = gl_metres(&g->p[0]);
    b = gl_metres(&g->p[1]);
    if (g->two) g->win = a > b ? 1 : a < b ? 2 : 0;
    return GLV_END;
}
