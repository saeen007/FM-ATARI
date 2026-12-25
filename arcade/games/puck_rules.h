/* SPDX-License-Identifier: GPL-3.0-or-later
 * PUCK: the rules. Ice hockey, two or three skaters a side and a goalkeeper. A skater glides where it points, and ice keeps
 * what speed it has. The player of a side is one of its skaters: the one with the puck, or the nearest to it; the others play
 * by themselves. So does a goalkeeper, until it holds the puck: then it is the player. One key sends the puck where the skater points: a mate in that
 * direction gets it, or else it is a shot (longer held, harder). The other is a tackle. The most goals; a draw goes to the next goal.
 * Units: pixels of the rink, seconds, degrees; heading 0 is up, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */
#include "orbit_rules.h"                 /* ob_root: 1 / the square root */

#define IH_L 12.0f                       /* the boards */
#define IH_R 388.0f
#define IH_T 4.0f
#define IH_B 240.0f
#define IH_MID 122.0f
#define IH_CX 200.0f
#define IH_BEND 44.0f                    /* the corners' */
#define IH_MOUTH 23.0f                   /* a goal's, to each side of the middle */
#define IH_MAX 6                         /* skaters: 0..2 the left side's, 3..5 the right's */
#define IH_KEEP 4.0f                     /* seconds a player's keeper may hold the puck */
#define IH_REACH 36.0f                   /* how far to a side it goes with it */
#define IH_FULL 0.7f                     /* seconds of holding, for the hardest shot */
enum { IK2_FACE, IK2_PLAY, IK2_GOAL, IK2_OVER };
enum { IHV_SHOT = 1, IHV_PASS = 2, IHV_HIT = 4, IHV_TAKE = 8, IHV_SAVE = 16, IHV_GOAL = 32, IHV_FACE = 64, IHV_BOARD = 128, IHV_DASH = 256, IHV_END = 512, IHV_LAST = 1024, IHV_EXTRA = 2048 };

typedef struct { float x, y, vx, vy, a, want, down, dash, rest, hold, no, think, aim; uint8_t on, go; } skate_t;     /* down: lying on the ice; dash: tackling; rest: until the next tackle; hold: a shot's power; no: can't take the puck yet; go: a computer's shot */
typedef struct {
    skate_t s[IH_MAX];
    float px, py, pvx, pvy, ky[2], kh, time, t, kw, extra, own[2];   /* the puck; the keepers; kh: how long yet a keeper holds it; own: how long yet a player keeps the skater it has chosen */
    int8_t has, keeps, last;                                     /* the skater with the puck, the keeper with it: -1 none; last: the side that touched it last */
    uint8_t me[2], cpu[2], send[2], tackle[2], twas[2], swas[2], goals[2], st, level, n, by, turn;      /* turn: who goes first this step: they take turns */
    uint32_t rnd;
} rink_t;

static float ih_u(rink_t *g) { return 0.5f + 0.5f * u_rand(&g->rnd); }
static float ih_far(float x, float y) { float d = x * x + y * y; return d < 1.0f ? 1.0f : d * ob_root(d); }
static int ih_side(int i) { return i >= 3; }

static float ih_off(float to, float from)        /* the shorter way round */
{
    float d = to - from;
    while (d > 180.0f) d -= 360.0f;
    while (d < -180.0f) d += 360.0f;
    return d;
}

static int ih_boards(float *x, float *y, float *vx, float *vy, float r, float keep)      /* inside the boards again, off them with so much of its speed */
{
    float cx = u_clamp(*x, IH_L + IH_BEND, IH_R - IH_BEND), cy = u_clamp(*y, IH_T + IH_BEND, IH_B - IH_BEND), dx = *x - cx, dy = *y - cy, d2 = dx * dx + dy * dy, m = IH_BEND - r, e, v;
    if (d2 <= m * m) return 0;
    e = ob_root(d2);
    dx *= e;
    dy *= e;
    *x = cx + dx * m;
    *y = cy + dy * m;
    v = *vx * dx + *vy * dy;
    if (v <= 0.0f) return 0;
    *vx -= dx * v * (1.0f + keep);
    *vy -= dy * v * (1.0f + keep);
    return v > 50.0f;
}

static void ih_face(rink_t *g)           /* everybody to their places, the puck in the middle */
{
    static const float X[3] = {-22.0f, -80.0f, -64.0f}, Y[3] = {0.0f, 44.0f, -48.0f};
    for (int i = 0; i < IH_MAX; i++) {
        skate_t *p = &g->s[i];
        float d = ih_side(i) ? -1.0f : 1.0f;
        p->on = (uint8_t)(i % 3 < g->n);
        p->x = IH_CX + d * X[i % 3];
        p->y = IH_MID + d * Y[i % 3];
        p->vx = p->vy = p->down = p->dash = p->rest = p->hold = p->no = p->aim = 0.0f;
        p->a = p->want = d > 0.0f ? 90.0f : 270.0f;
        p->think = 0.2f * ih_u(g);
        p->go = 0;
    }
    g->px = IH_CX;
    g->py = IH_MID;
    g->pvx = 0.0f;
    g->pvy = 50.0f * u_rand(&g->rnd);
    g->ky[0] = g->ky[1] = IH_MID;
    g->kh = 0.0f;
    g->has = g->keeps = g->last = -1;
    g->me[0] = 0;
    g->me[1] = 3;
    for (int s = 0; s < 2; s++) g->twas[s] = g->swas[s] = 1, g->own[s] = 0.0f;
    g->st = IK2_FACE;
    g->t = 1.2f;
}

static void ih_new(rink_t *g, int cpu0, int cpu1, int level, float secs, int n, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->n = (uint8_t)n;
    g->time = secs;
    g->extra = 0.0f;
    g->by = g->turn = 0;
    g->cpu[0] = (uint8_t)cpu0;
    g->cpu[1] = (uint8_t)cpu1;
    for (int s = 0; s < 2; s++) g->goals[s] = g->send[s] = g->tackle[s] = 0;
    ih_face(g);
    g->t = 2.4f;
}

static void ih_turn(rink_t *g, int s, float d)   /* the skater turns; a keeper with the puck slides, clockwise to its right as it looks out */
{
    if (g->st != IK2_PLAY) return;
    if (g->keeps == s) g->kw += (s ? -0.35f : 0.35f) * d;
    else g->s[g->me[s]].want += d;
}

static int ih_near(const rink_t *g, int s, float x, float y, int but)    /* the side's skater nearest to there, on its feet if it can be */
{
    int best = s * 3;
    float top = 1e9f;
    for (int i = s * 3; i < s * 3 + g->n; i++) {
        float d = ih_far(g->s[i].x - x, g->s[i].y - y) + (g->s[i].down > 0.0f ? 200.0f : 0.0f);
        if (i != but && d < top) { top = d; best = i; }
    }
    return best;
}

static void ih_take(rink_t *g, int i)
{
    g->has = (int8_t)i;
    g->last = (int8_t)ih_side(i);
    g->me[ih_side(i)] = (uint8_t)i;
    g->s[i].hold = 0.0f;
}

static void ih_loose(rink_t *g, float a, float v)        /* off the stick, that way, that fast */
{
    skate_t *p = &g->s[g->has];
    g->pvx = dr_sin(a) * v;
    g->pvy = -dr_cos(a) * v;
    p->no = 0.35f;
    p->hold = 0.0f;
    g->has = -1;
}

static void ih_at(rink_t *g, float x, float y, float v)  /* the same, at a place */
{
    skate_t *p = &g->s[g->has];
    float dx = x - g->px, dy = y - g->py, e = ob_root(dx * dx + dy * dy);
    g->pvx = dx * e * v;
    g->pvy = dy * e * v;
    p->no = 0.35f;
    p->hold = 0.0f;
    g->has = -1;
}

static uint32_t ih_shoot(rink_t *g, int i, float hold)
{
    skate_t *p = &g->s[i];
    int s = ih_side(i);
    float gx = s ? IH_L : IH_R, v = 165.0f + 165.0f * u_clamp(hold / IH_FULL, 0.0f, 1.0f), c = dr_sin(p->a), way = gx - g->px, y;
    if (c * way > 0.0f && u_abs(c) > 0.25f) {            /* towards the goal: where the skater points, helped in between the posts if it is near */
        y = g->py - dr_cos(p->a) * way / c;
        if (u_abs(y - IH_MID) < IH_MOUTH + 6.0f + u_abs(way) * 0.3f) { ih_at(g, gx, u_clamp(y, IH_MID - IH_MOUTH + 3.0f, IH_MID + IH_MOUTH - 3.0f), v); return IHV_SHOT; }
    }
    ih_loose(g, p->a, v);
    return IHV_SHOT;
}

static void ih_meet(const rink_t *g, int k, float v, float *x, float *y)     /* where a puck sent now at v meets skater k, if that goes on as it does; the ice slows the puck */
{
    const skate_t *m = &g->s[k];
    float t = 0.0f, d;
    for (int i = 0; i < 5; i++) {
        *x = u_clamp(m->x + m->vx * t, IH_L + 14.0f, IH_R - 14.0f);
        *y = u_clamp(m->y + m->vy * t, IH_T + 12.0f, IH_B - 12.0f);
        d = ih_far(*x - g->px, *y - g->py) / v;
        t = u_clamp(d * (1.0f + 0.25f * d), 0.0f, 1.8f);
    }
}

static uint32_t ih_pass(rink_t *g, int i)        /* to the mate it points at most, a little ahead of it */
{
    int s = ih_side(i), to = -1;
    float top = -1e9f;
    for (int k = s * 3; k < s * 3 + g->n; k++) {
        const skate_t *m = &g->s[k];
        float dx = m->x - g->px, dy = m->y - g->py, d = ih_far(dx, dy), v = (dx * dr_sin(g->s[i].a) - dy * dr_cos(g->s[i].a)) / d * 60.0f - d * 0.1f - (m->down > 0.0f ? 100.0f : 0.0f);
        if (k != i && v > top) { top = v; to = k; }
    }
    if (to < 0) return 0;
    {
        float x, y;
        ih_meet(g, to, 215.0f, &x, &y);
        ih_at(g, x, y, 215.0f);
    }
    g->me[s] = (uint8_t)to;
    return IHV_PASS;
}

static int ih_will(const rink_t *g, int i)       /* what the key does now for the skater with the puck: -1 a shot at the goal, -2 just that way, or the mate it goes to */
{
    const skate_t *p = &g->s[i];
    int s = ih_side(i), to = -2;
    float way = (s ? IH_L : IH_R) - g->px, c = dr_sin(p->a), top;
    int goal = c * way > 0.0f && u_abs(c) > 0.25f && u_abs(g->py - dr_cos(p->a) * way / c - IH_MID) < IH_MOUTH + 6.0f + u_abs(way) * 0.3f;
    top = goal && u_abs(way) < 180.0f ? 0.93f : 0.64f;   /* a mate within 50 degrees; close to the goal and pointing at it, only one straight ahead (20) */
    for (int k = s * 3; k < s * 3 + g->n; k++) {
        float dx = g->s[k].x - p->x, dy = g->s[k].y - p->y, v = (dx * dr_sin(p->a) - dy * dr_cos(p->a)) / ih_far(dx, dy);
        if (k != i && g->s[k].down <= 0.0f && v > top) { top = v; to = k; }
    }
    return to == -2 && goal ? -1 : to;
}

static int ih_open(const rink_t *g, int s)       /* whom a keeper would throw to: near its own height, nobody close by, not too far */
{
    int to = s * 3;
    float top = -1e9f;
    for (int k = s * 3; k < s * 3 + g->n; k++) {
        const skate_t *m = &g->s[k];
        int foe = ih_near(g, !s, m->x, m->y, -1);
        float free = ih_far(g->s[foe].x - m->x, g->s[foe].y - m->y), v = (free > 60.0f ? 60.0f : free) - u_abs(m->y - g->ky[s]) * 0.8f - u_abs(m->x - (s ? IH_R : IH_L)) * 0.12f - (m->down > 0.0f ? 200.0f : 0.0f);
        if (v > top) { top = v; to = k; }
    }
    return to;
}

static uint32_t ih_throw(rink_t *g, int s, int hard)     /* a keeper lets the puck go */
{
    int to = ih_open(g, s);
    float dx, dy, v = 195.0f, e;
    if (hard) { dx = s ? -100.0f : 100.0f; dy = (g->ky[s] - IH_MID) * 1.6f; v = 300.0f; }        /* up the ice, to the side it stands on */
    else { ih_meet(g, to, v, &dx, &dy); dx -= g->px; dy -= g->py; }
    e = ob_root(dx * dx + dy * dy);
    g->px += s ? -4.0f : 4.0f;
    g->pvx = dx * e * v;
    g->pvy = dy * e * v;
    g->keeps = -1;
    g->last = (int8_t)s;
    if (!hard) { g->me[s] = (uint8_t)to; g->own[s] = 1.0f; }
    return hard ? IHV_SHOT : IHV_PASS;
}

static uint32_t ih_dash(rink_t *g, int i)
{
    skate_t *p = &g->s[i];
    if (p->rest > 0.0f || p->down > 0.0f) return 0;
    p->dash = 0.3f;
    p->rest = 2.6f;
    p->vx = dr_sin(p->a) * 160.0f;
    p->vy = -dr_cos(p->a) * 160.0f;
    return IHV_DASH;
}

static uint32_t ih_think(rink_t *g, int i, int level)    /* a skater by itself */
{
    static const float LOOK[3] = {0.3f, 0.17f, 0.1f}, DARE[3] = {0.25f, 0.5f, 0.85f}, SLOP[3] = {22.0f, 11.0f, 4.0f}, FROM[3] = {90.0f, 96.0f, 94.0f}, GIVE[3] = {0.1f, 0.18f, 0.18f};
    skate_t *p = &g->s[i];
    int s = ih_side(i), foe = ih_near(g, !s, p->x, p->y, -1), mate;
    float d = s ? -1.0f : 1.0f, gx = s ? IH_L : IH_R, home = s ? IH_R : IH_L, tx, ty, fx = g->s[foe].x - p->x, fy = g->s[foe].y - p->y, near = ih_far(fx, fy);
    uint32_t ev = 0;
    if (p->go) {                                         /* winding up a shot */
        p->hold += STEP;
        if (g->has != i) p->go = 0;
        else if (p->hold > p->aim) { p->go = 0; return ih_shoot(g, i, p->hold); }
    }
    if ((p->think -= STEP) > 0.0f) return 0;
    p->think = LOOK[level] * (0.8f + 0.4f * ih_u(g));
    if (g->has == i) {
        float way = ih_far(gx - p->x, IH_MID - p->y), left = (gx - p->x) * d;
        mate = ih_near(g, s, p->x + d * 60.0f, p->y, i);
        if (!p->go && way < FROM[level] && left > 16.0f && ih_u(g) < DARE[level]) {
            float y = IH_MID + (g->ky[!s] > IH_MID ? -14.0f : 14.0f) + SLOP[level] * 0.7f * u_rand(&g->rnd);
            p->want = p->a + ih_off(dr_face(gx - p->x, y - p->y), p->a);
            if (u_abs(p->want - p->a) < 45.0f) { p->go = 1; p->hold = 0.0f; p->aim = 0.12f + 0.4f * ih_u(g); }
            return 0;
        }
        if (g->n > 1 && near < 26.0f && fx * d > -4.0f && mate != i && ih_u(g) < GIVE[level]) return ih_pass(g, i);
        tx = gx - d * 30.0f;
        ty = IH_MID + (p->y > IH_MID ? 16.0f : -16.0f);
        if (near < 42.0f && fx * d > 0.0f) ty = p->y + (fy > 0.0f ? -50.0f : 50.0f);      /* round whoever is in the way */
        if (ty < 24.0f || ty > 220.0f) ty = IH_MID;
    } else {
        int first = ih_near(g, s, g->px, g->py, g->cpu[s] ? -1 : g->me[s]) == i;
        float t = ih_far(g->px - p->x, g->py - p->y) / 105.0f;
        if (g->has >= 0 && ih_side(g->has) == s) {       /* a mate has it: up the ice, on the other side */
            const skate_t *c = &g->s[g->has];
            tx = u_clamp(c->x + d * (i % 3 == 2 ? 24.0f : 76.0f), 44.0f, 356.0f);
            ty = c->y > IH_MID ? 66.0f : 178.0f;
            if (i % 3 == 2) ty = 244.0f - ty;
        } else if (first && g->keeps < 0) {              /* after it: to where it will be */
            if (t > 0.8f) t = 0.8f;
            tx = g->px + (g->has >= 0 ? g->s[g->has].vx : g->pvx) * t;
            ty = g->py + (g->has >= 0 ? g->s[g->has].vy : g->pvy) * t;
            if (g->has >= 0 && near < 30.0f && foe == g->has && p->rest <= 0.0f && u_abs(ih_off(dr_face(fx, fy), p->a)) < 28.0f && ih_u(g) < DARE[level]) ev = ih_dash(g, i);
        } else {                                         /* in between it and the goal */
            tx = home + (g->px - home) * 0.45f;
            ty = IH_MID + (g->py - IH_MID) * 0.6f + (i % 3 == 2 ? 34.0f : -6.0f);
            if (g->keeps == s) { tx = home + d * (90.0f + 34.0f * (float)(i % 3)); ty = i % 3 == 1 ? 60.0f : i % 3 == 2 ? 186.0f : 122.0f; }
            else if (g->keeps >= 0) tx = home + d * (150.0f + 30.0f * (float)(i % 3));    /* their keeper has it: back a little */
        }
    }
    if (ih_far(tx - p->x, ty - p->y) > 7.0f) p->want = p->a + ih_off(dr_face(tx - p->x, ty - p->y) + SLOP[level] * 0.5f * u_rand(&g->rnd), p->a);
    return ev;
}

static uint32_t ih_step(rink_t *g)
{
    static const float QUICK[3] = {0.82f, 1.0f, 1.14f};
    uint32_t ev = 0;
    if (g->st == IK2_OVER) return 0;
    if (g->st == IK2_FACE) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = IK2_PLAY;
        return IHV_FACE;
    }
    if (g->st == IK2_GOAL) {
        if ((g->t -= STEP) > 0.0f) return 0;
        if (g->time <= 0.0f) { g->st = IK2_OVER; return IHV_END; }
        ih_face(g);
        return 0;
    }
    if (g->time > 0.0f) {
        if (g->time > 10.0f && g->time - STEP <= 10.0f) ev |= IHV_LAST;
        if ((g->time -= STEP) <= 0.0f) {
            g->time = 0.0f;
            if (g->goals[0] != g->goals[1]) { g->st = IK2_OVER; return IHV_END; }
            g->extra = 45.0f;                            /* the next goal wins; a while of it, and it is a draw */
            ev |= IHV_EXTRA;
        }
    } else if ((g->extra -= STEP) <= 0.0f) { g->st = IK2_OVER; return IHV_END; }
    for (int s = 0; s < 2; s++) {                        /* the players' keys */
        int i = g->me[s];
        skate_t *p = &g->s[i];
        if (g->cpu[s]) continue;
        if (g->own[s] > 0.0f) g->own[s] -= STEP;
        if (g->keeps == s) {                             /* the keeper's: to a mate, or hard up the ice */
            if (g->send[s] && !g->swas[s]) { ev |= ih_throw(g, s, 0); g->swas[s] = 1; }
            else if (g->tackle[s] && !g->twas[s]) ev |= ih_throw(g, s, 1);
        } else if (g->has != i && p->dash <= 0.0f && g->own[s] <= 0.0f && (g->has < 0 || ih_side(g->has) != s)) {        /* whoever is the nearest to the puck, by some way */
            int k = ih_near(g, s, g->px, g->py, -1);
            if (k != i && (p->down > 0.0f || ih_far(p->x - g->px, p->y - g->py) > ih_far(g->s[k].x - g->px, g->s[k].y - g->py) + 10.0f)) {
                g->me[s] = (uint8_t)k;
                g->s[k].want = g->s[k].a;
                g->own[s] = 0.35f;
                i = k;
                p = &g->s[i];
            }
        }
        if (p->down <= 0.0f && g->keeps != s) {
            if (g->has == i) {
                if (g->send[s] && !g->swas[s]) p->hold += STEP;
                else if (p->hold > 0.0f) ev |= ih_will(g, i) >= 0 ? ih_pass(g, i) : ih_shoot(g, i, p->hold);
            }
            if (g->tackle[s] && !g->twas[s]) ev |= ih_dash(g, g->me[s]);
        }
        if (!g->send[s]) g->swas[s] = 0;
        g->twas[s] = g->tackle[s];
    }
    g->turn ^= 1u;
    for (int q = 0; q < IH_MAX; q++) {
        int i = g->turn ? IH_MAX - 1 - q : q;
        skate_t *p = &g->s[i];
        int s = ih_side(i), mine = !g->cpu[s] && g->me[s] == i && g->keeps != s;
        float v, grip;
        if (!p->on) continue;
        if (p->no > 0.0f) p->no -= STEP;
        if (p->rest > 0.0f) p->rest -= STEP;
        if (p->down > 0.0f) {
            p->vx -= p->vx * 1.8f * STEP;
            p->vy -= p->vy * 1.8f * STEP;
            if ((p->down -= STEP) <= 0.0f) p->want = p->a;
        } else {
            if (!mine) ev |= ih_think(g, i, g->cpu[s] ? g->level : 1);
            p->a += u_clamp(p->want - p->a, -1.3f, 1.3f);        /* 325 degrees a second at most */
            if (p->a == p->want) { while (p->a >= 360.0f) p->a -= 360.0f; while (p->a < 0.0f) p->a += 360.0f; p->want = p->a; }
            if (p->dash > 0.0f) p->dash -= STEP;
            else {
                v = (g->has == i ? p->hold > 0.0f ? 54.0f : 78.0f : 88.0f) * (g->cpu[s] ? QUICK[g->level] : 1.0f);
                grip = 3.6f * STEP;
                p->vx += (dr_sin(p->a) * v - p->vx) * grip;
                p->vy += (-dr_cos(p->a) * v - p->vy) * grip;
            }
        }
        p->x += p->vx * STEP;
        p->y += p->vy * STEP;
        (void)ih_boards(&p->x, &p->y, &p->vx, &p->vy, 6.0f, 0.0f);
    }
    for (int i = 0; i < IH_MAX; i++)                     /* skaters into each other */
        for (int k = i + 1; k < IH_MAX; k++) {
            skate_t *p = &g->s[i], *o = &g->s[k];
            float dx = o->x - p->x, dy = o->y - p->y, d2 = dx * dx + dy * dy, e, push;
            if (!p->on || !o->on || d2 > 144.0f) continue;
            if (d2 < 0.01f) { dx = 0.1f; d2 = 0.01f; }
            e = ob_root(d2 < 1.0f ? 1.0f : d2);
            if (ih_side(i) != ih_side(k) && (p->dash > 0.0f) != (o->dash > 0.0f) && (p->dash > 0.0f ? o : p)->down <= 0.0f) {
                int hit = p->dash > 0.0f ? k : i;        /* a tackle: down it goes, and the puck with it */
                skate_t *h = &g->s[hit], *t = &g->s[hit == k ? i : k];
                h->down = 1.0f;
                h->go = 0;
                h->vx = t->vx * 0.7f;
                h->vy = t->vy * 0.7f;
                t->dash = 0.0f;
                t->vx *= 0.4f;
                t->vy *= 0.4f;
                if (g->has == hit) { ih_loose(g, t->a + 40.0f * u_rand(&g->rnd), 70.0f); h->no = 1.1f; }
                h->hold = 0.0f;
                if (!g->cpu[ih_side(hit)] && g->me[ih_side(hit)] == hit && g->n > 1) g->me[ih_side(hit)] = (uint8_t)ih_near(g, ih_side(hit), g->px, g->py, hit);
                ev |= IHV_HIT;
            }
            push = (12.0f - d2 * e) * 0.5f;
            if (push > 0.0f) { p->x -= dx * e * push; p->y -= dy * e * push; o->x += dx * e * push; o->y += dy * e * push; }
        }
    for (int s = 0; s < 2; s++) {                        /* the keepers slide across, towards where it is, or is going */
        float line = s ? IH_R - 9.0f : IH_L + 9.0f, y = g->py, t = (line - g->px) / (u_abs(g->pvx) < 1.0f ? 1.0f : g->pvx);
        if (g->has < 0 && t > 0.0f && t < 0.24f) y = g->py + g->pvy * t;      /* (they read a shot late) */
        if (g->keeps == s && !g->cpu[s]) {               /* a player's, with the puck: where the knob says */
            g->kw = u_clamp(g->kw, IH_MID - IH_REACH, IH_MID + IH_REACH);
            g->ky[s] += u_clamp(g->kw - g->ky[s], -80.0f * STEP, 80.0f * STEP);
            continue;
        }
        y = IH_MID + u_clamp((y - IH_MID) * (u_abs(g->px - line) < 110.0f ? 1.0f : 0.4f), -13.0f, 13.0f);
        y = u_clamp(y - g->ky[s], -18.0f * STEP, 18.0f * STEP);
        g->ky[s] += u_abs(g->ky[s] - IH_MID) > 14.0f ? y * 3.0f : y;     /* (home quickly, from out there) */
    }
    if (g->keeps >= 0) {                                 /* held by a keeper: then out to a skater of its side */
        int s = g->keeps;
        g->px = s ? IH_R - 12.0f : IH_L + 12.0f;
        g->py = g->ky[s];
        g->pvx = g->pvy = 0.0f;
        if ((g->kh -= STEP) <= 0.0f) ev |= ih_throw(g, s, 0);
        return ev;
    }
    if (g->has >= 0) {                                   /* on a stick, ahead of its skater; another's stick may have it */
        skate_t *p = &g->s[g->has];
        float zx = 0.0f, zy = 0.0f;
        g->px = p->x + dr_sin(p->a) * 9.0f;
        g->py = p->y - dr_cos(p->a) * 9.0f;
        g->pvx = p->vx;
        g->pvy = p->vy;
        (void)ih_boards(&g->px, &g->py, &zx, &zy, 2.0f, 0.0f);
        for (int i = !ih_side(g->has) * 3, end = i + g->n; i < end; i++) {
            skate_t *o = &g->s[i];
            float dx = g->px - o->x, dy = g->py - o->y;
            if (o->down > 0.0f || o->no > 0.0f || dx * dx + dy * dy > 72.0f || ih_u(g) > 2.4f * STEP) continue;
            p->no = 0.5f;
            p->hold = 0.0f;
            ih_take(g, i);
            ev |= IHV_TAKE;
            break;
        }
        return ev;
    }
    {                                                    /* loose */
        float v2 = g->pvx * g->pvx + g->pvy * g->pvy, was = g->px;
        g->pvx -= g->pvx * 0.45f * STEP;
        g->pvy -= g->pvy * 0.45f * STEP;
        g->px += g->pvx * STEP;
        g->py += g->pvy * STEP;
        for (int s = 0; s < 2; s++) {                    /* at a goal: the keeper, then the line */
            float line = s ? IH_R - 9.0f : IH_L + 9.0f, end = s ? IH_R - 3.0f : IH_L + 3.0f, out = s ? -1.0f : 1.0f;
            if ((s ? g->pvx > 0.0f && was < line && g->px >= line : g->pvx < 0.0f && was > line && g->px <= line) && u_abs(g->py - g->ky[s]) < 7.5f) {
                ev |= IHV_SAVE;
                g->last = (int8_t)s;
                if (v2 < 24000.0f || ih_u(g) < 0.4f) { g->keeps = (int8_t)s; g->kh = g->cpu[s] ? 0.9f : IH_KEEP; g->kw = g->ky[s]; return ev; }          /* caught */
                g->px = line;
                g->pvx = out * u_abs(g->pvx) * 0.45f;
                g->pvy = g->pvy * 0.3f + (g->py > g->ky[s] ? 60.0f : -60.0f) * ih_u(g);
            }
            if ((s ? g->px >= end : g->px <= end) && u_abs(g->py - IH_MID) < IH_MOUTH) {
                g->goals[!s]++;
                g->by = (uint8_t)!s;
                g->st = IK2_GOAL;
                g->t = 1.9f;
                return ev | IHV_GOAL;
            }
        }
        if (ih_boards(&g->px, &g->py, &g->pvx, &g->pvy, 2.0f, 0.75f)) ev |= IHV_BOARD;
        for (int q = 0; q < IH_MAX; q++) {
            int i = g->turn ? IH_MAX - 1 - q : q;
            skate_t *p = &g->s[i];
            float dx = g->px - p->x, dy = g->py - p->y, r = v2 > 47000.0f ? 7.0f : 10.5f;
            if (!p->on || p->down > 0.0f || p->no > 0.0f || dx * dx + dy * dy > r * r) continue;
            if (v2 > 47000.0f) {                         /* too fast to take: off the skates */
                if (ih_side(i) == g->last) continue;
                g->pvx = g->pvx * -0.3f + 40.0f * u_rand(&g->rnd);
                g->pvy = g->pvy * -0.3f + 40.0f * u_rand(&g->rnd);
                p->no = 0.2f;
                ev |= IHV_BOARD;
                break;
            }
            ih_take(g, i);
            ev |= IHV_TAKE;
            break;
        }
    }
    return ev;
}
