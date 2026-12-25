/* SPDX-License-Identifier: GPL-3.0-or-later
 * DOORS: the rules (a game Junaid Syed played as a child). A house with three doors, a line across the yard, and one who
 * guards what lies between. The others run from the line to a door, where they are safe, and back again. One goes half way
 * to draw the guard off, turns round, and another one makes a run for it.
 * A player has the guard, the other has three children: one of them is marked. The key sends it; pressed again, that one
 * goes back to where it is safe by itself and the next one runs. A point for every crossing. One is caught: they change places.
 * Units: pixels, seconds, degrees; heading 0 is up, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define DO_FRONT 62.0f                   /* the front of the house */
#define DO_LINE 206.0f                   /* the line */
#define DO_HALF 13.0f                    /* half a door */
#define DO_RUN 70.0f                     /* a child */
#define DO_WALK 60.0f                    /* the guard */
#define DO_DASH 100.0f
#define DO_BREATH 0.7f                   /* seconds of sprinting, and to get them back */
#define DO_REST 3.0f
#define DO_TOUCH 11.5f
#define DO_WAIT 7.0f                     /* nobody runs for so long: they change places */
#define DO_TURN 20.0f                    /* and after so long in any case */
#define DO_KIDS 3
enum { DOK_READY, DOK_RUN, DOK_CAUGHT, DOK_OVER };
enum { DOS_HOME, DOS_OUT, DOS_IN };
enum { DOV_GO = 1, DOV_CAUGHT = 2, DOV_POINT = 4, DOV_START = 8, DOV_DASH = 16, DOV_SLOW = 32, DOV_LAST = 64, DOV_END = 128, DOV_BACK = 256 };

typedef struct { float x, y, vx, vy, a, want; uint8_t st, from, alone; } child_t;       /* from: the side it set out from; alone: on its own, to where it is safe */
typedef struct {
    child_t k[DO_KIDS], w;               /* the children; the guard */
    float t, time, idle, turn, breath, hx, hy; /* hx, hy: where the last thing happened */
    float think[2], slip[2];
    int score[2], goal;                  /* goal: whom a computer guard is after */
    uint8_t st, guard, mark, first, level, cpu[2], run[2], pick[2], was[2], wasp[2], dash, puffed, slow;     /* guard: which player; run, pick: their keys */
    uint32_t rnd;
} yard_t;

static float do_door(int i) { return 44.0f + 76.0f * (float)i; }

static float do_off(float to, float from)
{
    float d = to - from;
    while (d > 180.0f) d -= 360.0f;
    while (d < -180.0f) d += 360.0f;
    return d;
}

static float do_far(float x, float y) { x = u_abs(x); y = u_abs(y); return x > y ? x + 0.4f * y : y + 0.4f * x; }

static void do_places(yard_t *g)         /* everybody to where they begin */
{
    for (int i = 0; i < DO_KIDS; i++) {
        child_t *k = &g->k[i];
        k->x = do_door(i);
        k->y = DO_LINE + 11.0f;
        k->vx = k->vy = 0.0f;
        k->a = k->want = 0.0f;
        k->st = k->from = DOS_HOME;
        k->alone = 0;
    }
    g->w.x = 120.0f;
    g->w.y = 128.0f;
    g->w.vx = g->w.vy = 0.0f;
    g->w.a = g->w.want = 180.0f;
    g->mark = 1;
    g->breath = 1.0f;
    g->puffed = g->dash = 0;
    g->idle = 0.0f;
    g->turn = DO_TURN;
    g->goal = -1;
    for (int s = 0; s < 2; s++) { g->was[s] = g->wasp[s] = 1; g->think[s] = 0.3f; }
}

static void do_new(yard_t *g, int cpu0, int cpu1, int level, float secs, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->cpu[0] = (uint8_t)cpu0;
    g->cpu[1] = (uint8_t)cpu1;
    g->level = (uint8_t)level;
    g->time = secs;
    g->t = 2.6f;
    g->st = DOK_READY;
    g->first = g->guard = u_rand(&g->rnd) > 0.0f;
    g->score[0] = g->score[1] = 0;
    g->hx = g->hy = 0.0f;
    g->slow = 0;
    for (int s = 0; s < 2; s++) { g->run[s] = g->pick[s] = 0; g->slip[s] = 0.0f; }
    do_places(g);
}

static int do_near(float x)              /* the nearest door */
{
    int i = x < 82.0f ? 0 : x < 158.0f ? 1 : 2;
    return i;
}

static void do_turn(yard_t *g, int s, float d)   /* the knob: 1 is a click. The guard, or a running child, turns; one at the line walks along it; one in the house goes to another door */
{
    child_t *k = s == g->guard ? &g->w : &g->k[g->mark];
    if (g->st == DOK_CAUGHT || g->st == DOK_OVER) return;
    if (s == g->guard) { if (g->st == DOK_RUN) k->want += 15.0f * d; return; }
    if (k->st == DOS_OUT) { if (!k->alone) k->want += 15.0f * d; }
    else if (k->st == DOS_HOME) k->x = u_clamp(k->x + 9.0f * d, 12.0f, 228.0f);
    else {
        k->want += d;                    /* (two clicks a door) */
        if (k->want >= 2.0f || k->want <= -2.0f) {
            int i = do_near(k->x) + (k->want > 0.0f ? 1 : -1);
            k->want = 0.0f;
            if (i >= 0 && i < 3) k->x = do_door(i);
        }
    }
}

static void do_send(child_t *k)
{
    if (k->st == DOS_OUT) { k->alone = 0; k->want = k->a; return; }      /* take it over again */
    k->from = k->st;
    k->a = k->want = k->st == DOS_HOME ? 0.0f : 180.0f;
    k->y = k->st == DOS_HOME ? DO_LINE - 1.0f : DO_FRONT + 1.0f;
    k->vx = 0.0f;
    k->vy = k->st == DOS_HOME ? -DO_RUN * 0.5f : DO_RUN * 0.5f;
    k->st = DOS_OUT;
    k->alone = 0;
}

static int do_next(const yard_t *g)      /* the next one that is safe, else just the next */
{
    for (int i = 1; i < DO_KIDS; i++) if (g->k[(g->mark + i) % DO_KIDS].st != DOS_OUT) return (g->mark + i) % DO_KIDS;
    return (g->mark + 1) % DO_KIDS;
}

static uint32_t do_keys(yard_t *g, int s)
{
    uint32_t ev = 0;
    int go = g->run[s] && !g->was[s], next = g->pick[s] && !g->wasp[s];
    child_t *k = &g->k[g->mark];
    g->was[s] = g->run[s];
    g->wasp[s] = g->pick[s];
    if (go || next) {
        if (next || k->st == DOS_OUT) {
            if (k->st == DOS_OUT) { k->alone = 1; ev |= DOV_BACK; }
            g->mark = (uint8_t)do_next(g);
            k = &g->k[g->mark];
            if (k->st == DOS_IN) k->want = 0.0f;
        }
        if (go) { do_send(k); ev |= DOV_START; }
    }
    return ev;
}

static void do_guard_cpu(yard_t *g, int s)
{
    static const float LOOK[3] = {0.50f, 0.31f, 0.14f}, SLOP[3] = {24.0f, 13.0f, 3.0f};
    child_t *w = &g->w;
    float tx = 120.0f, ty = 134.0f, best = 1e9f, d;
    int goal = -1;
    if ((g->think[s] -= STEP) > 0.0f) return;
    g->think[s] = LOOK[g->level] * (1.0f + 0.3f * u_rand(&g->rnd));
    for (int i = 0; i < DO_KIDS; i++) {
        const child_t *k = &g->k[i];
        float left, v;
        if (k->st != DOS_OUT) continue;
        d = do_far(k->x - w->x, k->y - w->y);
        left = k->from == DOS_HOME ? k->y - DO_FRONT : DO_LINE - k->y;           /* how far it still has to go */
        if (k->alone && ((k->from == DOS_HOME && k->vy > 0.0f) || (k->from == DOS_IN && k->vy < 0.0f))) left = 200.0f;      /* it goes back */
        v = d + 0.55f * left - (i == g->goal ? 14.0f : 0.0f);
        if (left < d * 0.6f) v += 80.0f;                         /* that one is gone */
        if (v < best) { best = v; goal = i; }
    }
    g->goal = goal;
    if (goal >= 0) {
        const child_t *k = &g->k[goal];
        float q;
        d = do_far(k->x - w->x, k->y - w->y);
        q = u_clamp(d / (DO_WALK + DO_RUN * 0.4f), 0.0f, g->level ? 0.9f : 0.3f);
        tx = k->x + k->vx * q;
        ty = u_clamp(k->y + k->vy * q, DO_FRONT + 14.0f, DO_LINE - 14.0f);
        g->run[s] = d < 58.0f && g->breath > 0.2f && u_abs(do_off(dr_face(tx - w->x, ty - w->y), w->a)) < 50.0f;
        g->pick[s] = 0;
    } else {
        float x = 0.0f;
        for (int i = 0; i < DO_KIDS; i++) x += g->k[i].x;
        tx = 0.5f * (120.0f + x / 3.0f);
        g->run[s] = 0;
        g->pick[s] = do_far(tx - w->x, ty - w->y) < 12.0f;       /* stands there */
    }
    w->want = w->a + do_off(dr_face(tx - w->x, ty - w->y) + SLOP[g->level] * u_rand(&g->rnd), w->a);
}

static void do_run_cpu(yard_t *g, int s)
{
    static const float LOOK[3] = {0.40f, 0.22f, 0.13f}, WAIT[3] = {1.6f, 0.9f, 0.6f};
    child_t *k = &g->k[g->mark];
    const child_t *w = &g->w;
    float dx = w->x - k->x, dy = w->y - k->y, d = do_far(dx, dy), gy, left, way;
    int up;
    g->run[s] = g->pick[s] = 0;
    if ((g->think[s] -= STEP) > 0.0f) return;
    g->think[s] = LOOK[g->level] * (1.0f + 0.4f * u_rand(&g->rnd));
    if (k->st != DOS_OUT) {
        int out = 0;
        for (int i = 0; i < DO_KIDS; i++) out += g->k[i].st == DOS_OUT;
        if (k->st == DOS_HOME && u_abs(dx) < 60.0f) do_turn(g, s, dx > 0.0f ? -1.0f : 1.0f);    /* away from the guard */
        if (g->idle > 3.5f || (g->idle > WAIT[g->level] * 0.5f && (u_abs(dx) > 66.0f || u_abs(dy) > 96.0f)) || (g->idle > WAIT[g->level] && u_rand(&g->rnd) > 0.55f) || (out && g->level && u_rand(&g->rnd) > 0.2f)) g->run[s] = 1;
        else if (u_rand(&g->rnd) > 0.8f) g->pick[s] = 1;
        return;
    }
    up = k->from == DOS_HOME;
    left = up ? k->y - DO_FRONT : DO_LINE - k->y;
    gy = up ? DO_FRONT - 4.0f : DO_LINE + 8.0f;
    if (left > d * 0.55f && d < (g->level ? 66.0f : 44.0f) && (up ? w->y < k->y + 16.0f : w->y > k->y - 16.0f)) {     /* the guard is in the way */
        if (u_rand(&g->rnd) > (g->level == 2 ? -0.6f : g->level ? -0.2f : 0.2f)) { g->run[s] = 1; return; }      /* this one goes back, another one runs */
    }
    {                                                            /* the best door, or straight to the line; round the guard */
        float to = k->x, top = 1e9f;
        if (up) for (int i = 0; i < 3; i++) {
            float x = do_door(i), v = u_abs(x - k->x) - 0.8f * u_abs(x - w->x);
            if (v < top) { top = v; to = x; }
        } else to = u_clamp(k->x + (dx > 0.0f ? -40.0f : 40.0f), 14.0f, 226.0f);
        way = dr_face(to - k->x, gy - k->y);
        if (d < 50.0f) way += do_off(dr_face(dx, dy), way) > 0.0f ? -35.0f : 35.0f;
    }
    if (up && left < 26.0f) way = dr_face(do_door(do_near(k->x)) - k->x, gy - k->y);
    k->want = k->a + do_off(way, k->a);
}

static void do_go(child_t *k, float v, float quick)      /* turn, and run that way */
{
    float grip = 9.0f * STEP;
    k->a += u_clamp(k->want - k->a, -quick * STEP, quick * STEP);
    if (k->a == k->want) { while (k->a >= 360.0f) k->a -= 360.0f; while (k->a < 0.0f) k->a += 360.0f; k->want = k->a; }
    k->vx += (dr_sin(k->a) * v - k->vx) * grip;
    k->vy += (-dr_cos(k->a) * v - k->vy) * grip;
    k->x += k->vx * STEP;
    k->y += k->vy * STEP;
    k->x = u_clamp(k->x, 12.0f, 228.0f);
}

static uint32_t do_change(yard_t *g, int slow)
{
    g->st = DOK_CAUGHT;
    g->t = 1.7f;
    g->slow = (uint8_t)slow;
    return slow ? DOV_SLOW : DOV_CAUGHT;
}

static uint32_t do_step(yard_t *g)
{
    uint32_t ev = 0;
    int r = !g->guard, out = 0;
    child_t *w = &g->w;
    if (g->st == DOK_OVER) return 0;
    if (g->st == DOK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = DOK_RUN;
        return DOV_GO;
    }
    if (g->st == DOK_CAUGHT) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->guard = !g->guard;
        do_places(g);
        g->st = DOK_READY;
        g->t = 1.5f;
        return 0;
    }
    if (g->time > 10.0f && g->time - STEP <= 10.0f) ev |= DOV_LAST;
    if ((g->time -= STEP) <= 0.0f) { g->time = 0.0f; g->st = DOK_OVER; return DOV_END; }
    if (g->cpu[r]) do_run_cpu(g, r);
    if (g->cpu[g->guard]) do_guard_cpu(g, g->guard);
    ev |= do_keys(g, r);
    {                                                            /* the guard: the first key sprints, the second stands still */
        int was = g->dash;
        if (g->puffed && g->breath > 0.3f && (g->cpu[g->guard] || !g->run[g->guard])) g->puffed = 0;
        g->dash = g->run[g->guard] && !g->puffed && g->breath > 0.0f;
        if (g->dash && !was) ev |= DOV_DASH;
        if (g->dash) { g->breath -= STEP / DO_BREATH; if (g->breath <= 0.0f) { g->breath = 0.0f; g->puffed = 1; } }
        else g->breath = u_clamp(g->breath + STEP / DO_REST, 0.0f, 1.0f);
        do_go(w, g->dash ? DO_DASH : g->pick[g->guard] ? 0.0f : DO_WALK, 420.0f);
        w->y = u_clamp(w->y, DO_FRONT + 14.0f, DO_LINE - 14.0f);
    }
    for (int i = 0; i < DO_KIDS; i++) {
        child_t *k = &g->k[i];
        float dx, dy;
        if (k->st != DOS_OUT) {                                  /* safe */
            float y = k->st == DOS_HOME ? DO_LINE + 11.0f : DO_FRONT - 8.0f;
            k->y += u_clamp(y - k->y, -40.0f * STEP, 40.0f * STEP);
            k->vx = k->vy = 0.0f;
            continue;
        }
        out++;
        if (k->alone) {                                          /* to the nearer side */
            float mid = 0.5f * (DO_FRONT + DO_LINE), x = k->x, y = DO_LINE + 6.0f;
            if (k->y < mid - 14.0f || (k->y < mid && k->from == DOS_IN)) { x = do_door(do_near(k->x)); y = DO_FRONT - 4.0f; }
            k->want = k->a + do_off(dr_face(x - k->x, y - k->y), k->a);
        }
        do_go(k, DO_RUN, 420.0f);
        if (k->y < DO_FRONT) {
            float q = do_door(do_near(k->x));
            if (u_abs(k->x - q) < DO_HALF) {                     /* in */
                k->st = DOS_IN;
                k->x = q;
                k->want = 0.0f;
                if (k->from == DOS_HOME) { g->score[r]++; g->hx = k->x; g->hy = DO_FRONT; ev |= DOV_POINT; }
            } else { k->y = DO_FRONT; if (k->vy < 0.0f) k->vy = 0.0f; }          /* the wall */
        } else if (k->y > DO_LINE) {
            k->st = DOS_HOME;
            if (k->from == DOS_IN) { g->score[r]++; g->hx = k->x; g->hy = DO_LINE; ev |= DOV_POINT; }
        }
        if (k->st != DOS_OUT) {
            k->alone = 0;
            continue;
        }
        dx = k->x - w->x;
        dy = k->y - w->y;
        if (dx * dx + dy * dy < DO_TOUCH * DO_TOUCH) {
            g->hx = k->x;
            g->hy = k->y;
            return ev | do_change(g, 0);
        }
    }
    g->idle = out ? 0.0f : g->idle + STEP;
    if (g->idle > DO_WAIT) return ev | do_change(g, 1);
    if ((g->turn -= STEP) <= 0.0f && !out) return ev | do_change(g, 2);         /* (whoever is out may finish) */
    if (g->turn < -4.0f) return ev | do_change(g, 2);
    return ev;
}
