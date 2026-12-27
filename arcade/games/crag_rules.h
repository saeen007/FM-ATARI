/* SPDX-License-Identifier: GPL-3.0-or-later
 * CRAG: the rules (an idea of Junaid Syed's). A hill on each side, a climber on each, with a pick. The knob swings the pick:
 * into the rock it holds; turned on, it pulls the climber up past it. A key jumps, the pick comes loose, and it has to be
 * swung in again before the climber falls. Ice throws it back, loose rock crumbles. The highest when the time is up wins.
 * Units: pixels, seconds, degrees. h is up from the ground, d is away from the hill's side of the screen; both hills are the
 * same one. The arm's angle: 0 up, + towards the hill, 90 straight at it, more is down. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos */

#define CG_ARM 27.0f                     /* from the shoulder to the point of the pick */
#define CG_COCK (-38.0f)                 /* after a jump the arm is back here */
#define CG_LOW 138.0f                    /* no further down */
#define CG_CLICK 13.0f
#define CG_JUMP 178.0f
#define CG_FALL 350.0f
#define CG_BODY 16.0f                    /* it keeps so far from the rock */
#define CG_BAND 72                       /* the hill, in pieces of so much height */
enum { CGK_READY, CGK_CLIMB, CGK_OVER };
enum { CGS_STAND, CGS_HANG, CGS_AIR };
enum { CGR_ROCK, CGR_ICE, CGR_LOOSE };
enum { CGV_GO = 1, CGV_HOLD = 2, CGV_JUMP = 4, CGV_ICE = 8, CGV_CRUMBLE = 16, CGV_LAND = 32, CGV_LAST = 64, CGV_END = 128, CGV_TEN = 256 };

typedef struct {
    float h, d, vh, a, th, td, held, top, air, think, aim;       /* th, td: where the pick holds; held: for so long; top: the highest so far; air: since the jump; think, aim: a computer's */
    int tens;
    uint8_t st, on, cpu, key, was;       /* on: the kind of rock it holds in */
} climb_t;
typedef struct {
    climb_t p[2];
    float t, time;
    uint32_t hill, rnd;
    uint8_t st, level;
} crag_t;

static uint32_t cg_hash(uint32_t a, int32_t k)
{
    a ^= (uint32_t)k * 2654435761u;
    a ^= a >> 15; a *= 2246822519u;
    a ^= a >> 13; a *= 3266489917u;
    return a ^ a >> 16;
}

static float cg_wall(const crag_t *g, float h)           /* how far the hill stands out, there */
{
    int32_t k;
    float a, b, q;
    if (h < 0.0f) h = 0.0f;
    k = (int32_t)h / 26;
    q = (h - (float)k * 26.0f) / 26.0f;
    a = (float)(cg_hash(g->hill, k) % 17u);
    b = (float)(cg_hash(g->hill, k + 1) % 17u);
    return 26.0f + a + (b - a) * q * q * (3.0f - 2.0f * q);
}

static void cg_band(const crag_t *g, int32_t k, float *from, float *to, int *kind)       /* what is odd in that piece; to <= from: nothing */
{
    static const int ICY[3] = {34, 52, 66};
    uint32_t r = cg_hash(g->hill + 5u, k);
    int often = ICY[g->level] + (k < 30 ? k : 30), len = 14 + (int)((r >> 8) % (uint32_t)(10 + 5 * g->level + (k < 20 ? k / 2 : 10)));
    *from = *to = 0.0f;
    *kind = CGR_ROCK;                                    /* (good rock for 28 at the top of it, always) */
    if (k < 1 || (int)(r % 100u) >= often) return;
    *kind = (r >> 16) % 5u < 2u ? CGR_LOOSE : CGR_ICE;
    *from = (float)(k * CG_BAND) + (float)((r >> 20) % (uint32_t)(CG_BAND - 28 - len));
    *to = *from + (float)len;
}

static int cg_kind(const crag_t *g, float h)
{
    float a, b;
    int kind;
    if (h < 0.0f) return CGR_ROCK;
    cg_band(g, (int32_t)h / CG_BAND, &a, &b, &kind);
    return h >= a && h < b ? kind : CGR_ROCK;
}

static void cg_new(crag_t *g, int cpu0, int cpu1, int level, float secs, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->hill = u_next(&g->rnd);
    g->level = (uint8_t)level;
    g->time = secs;
    g->t = 2.4f;
    g->st = CGK_READY;
    for (int s = 0; s < 2; s++) {
        climb_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->h = 0.0f;
        p->d = cg_wall(g, 0.0f) + CG_BODY;
        p->vh = p->th = p->td = p->held = p->top = p->air = p->aim = 0.0f;
        p->a = CG_COCK;
        p->think = 0.1f;
        p->tens = 0;
        p->st = CGS_STAND;
        p->on = p->key = 0;
        p->was = 1;
    }
}

static void cg_swing(crag_t *g, int s, float d)  /* the arm, + towards the hill */
{
    climb_t *p = &g->p[s];
    if (g->st != CGK_CLIMB) return;
    p->a = u_clamp(p->a + d, p->st == CGS_HANG ? 20.0f : CG_COCK, CG_LOW);
}

static void cg_pilot(crag_t *g, climb_t *p, int s)
{
    static const float RATE[3] = {95.0f, 205.0f, 380.0f}, WAIT[3] = {0.52f, 0.28f, 0.11f}, OFF[3] = {38.0f, 24.0f, 12.0f};
    p->key = 0;
    if (p->st != CGS_AIR) {                              /* pull up, then jump */
        float to = p->on == CGR_LOOSE ? 95.0f : 128.0f;
        if (p->st == CGS_HANG && p->a < to) { cg_swing(g, s, RATE[g->level] * STEP); p->think = WAIT[g->level] * (0.7f + 0.3f * u_rand(&g->rnd)); return; }
        if ((p->think -= STEP) > 0.0f) return;
        p->key = 1;
        p->was = 0;
        p->aim = 45.0f + OFF[g->level] * u_rand(&g->rnd);        /* the speed at which it will swing: near the top */
        p->think = WAIT[g->level];
        return;
    }
    if (p->a > CG_COCK + 1.0f || p->vh < p->aim) {       /* swing, if there is something to hold on to */
        if (p->a < -4.0f || g->level == 0 || cg_kind(g, p->h + 20.0f + p->vh * 0.05f) != CGR_ICE) cg_swing(g, s, (140.0f + RATE[g->level]) * STEP);
    }
}

static float cg_crumble(const crag_t *g) { return g->level == 0 ? 1.5f : g->level == 1 ? 1.0f : 0.8f; }

static uint32_t cg_move(crag_t *g, int s)
{
    climb_t *p = &g->p[s];
    uint32_t ev = 0;
    int jump;
    float r = p->a;
    if (p->cpu) cg_pilot(g, p, s);
    jump = p->key && !p->was;
    p->was = p->key;
    if (p->st == CGS_HANG) {
        p->d = p->td + CG_ARM * (r < 0.0f ? -dr_sin(-r) : dr_sin(r));
        p->h += u_clamp(p->th - CG_ARM * dr_cos(r < 0.0f ? -r : r) - p->h, -420.0f * STEP, 420.0f * STEP);
        if (p->h < 0.0f) p->h = 0.0f;
        p->held += STEP;
        if (p->on == CGR_LOOSE && p->held > cg_crumble(g)) { p->st = CGS_AIR; p->vh = 0.0f; p->air = 1.0f; p->a = CG_COCK; ev |= CGV_CRUMBLE; }
    }
    if (jump && p->st != CGS_AIR) {
        p->st = CGS_AIR;
        p->vh = CG_JUMP;
        p->air = 0.0f;
        p->a = CG_COCK;
        ev |= CGV_JUMP;
    }
    if (p->st == CGS_AIR) {
        float th, td;
        p->air += STEP;
        p->vh -= CG_FALL * STEP;
        if (p->vh < -330.0f) p->vh = -330.0f;
        p->h += p->vh * STEP;
        p->d += (cg_wall(g, p->h) + CG_BODY - p->d) * u_clamp(8.0f * STEP, 0.0f, 1.0f);
        r = p->a;
        th = p->h + CG_ARM * dr_cos(r < 0.0f ? -r : r);
        td = p->d - CG_ARM * (r < 0.0f ? -dr_sin(-r) : dr_sin(r));
        if (r > 0.0f && td <= cg_wall(g, th) && th > 4.0f) {     /* the pick meets the hill */
            int kind = cg_kind(g, th);
            if (kind == CGR_ICE) { p->a = -22.0f; ev |= CGV_ICE; }
            else {
                p->st = CGS_HANG;
                p->on = (uint8_t)kind;
                p->held = 0.0f;
                p->th = th - (p->vh < -90.0f ? (-90.0f - p->vh) * 0.1f : 0.0f);         /* falling fast, it slips a little first */
                p->td = cg_wall(g, p->th);
                p->vh = 0.0f;
                ev |= CGV_HOLD;
            }
        } else if (p->h <= 0.0f && p->vh < 0.0f) {
            p->h = p->vh = 0.0f;
            p->st = CGS_STAND;
            p->on = CGR_ROCK;
            p->a = CG_COCK;
            ev |= CGV_LAND;
        }
    }
    { float w = cg_wall(g, p->h) + 9.0f; if (p->d < w) p->d = w; }
    if (p->h > p->top) p->top = p->h;
    if ((int)p->top / 500 > p->tens) { p->tens = (int)p->top / 500; ev |= CGV_TEN; }     /* another 50 metres */
    return ev;
}

static int cg_metres(const climb_t *p) { return (int)(p->top * 0.1f); }

static uint32_t cg_step(crag_t *g, uint32_t by[2])
{
    uint32_t ev = 0;
    by[0] = by[1] = 0;
    if (g->st == CGK_OVER) return 0;
    if (g->st == CGK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = CGK_CLIMB;
        return CGV_GO;
    }
    if (g->time > 10.0f && g->time - STEP <= 10.0f) ev |= CGV_LAST;
    if ((g->time -= STEP) <= 0.0f) { g->time = 0.0f; g->st = CGK_OVER; return CGV_END; }
    for (int s = 0; s < 2; s++) by[s] = cg_move(g, s);
    return ev;
}
