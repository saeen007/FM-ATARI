/* SPDX-License-Identifier: GPL-3.0-or-later
 * DRONE (an idea of Junaid Syed's): the rules. A drone flies on by itself through forking tunnels seen from above. A
 * knob turns it, a key flies it backwards out of a dead end, another fires. Gold lies in every tunnel; all of it taken
 * ends the round, and the next tunnels are bigger. Touching a wall wrecks the drone, and so do the enemy drones on
 * patrol: they fly from node to node, and the nearer a way brings them, the likelier they take it.
 * Units: pixels, seconds, degrees; heading 0 is up the screen, clockwise. */
#pragma once
#include "../util.h"

#define DR_GAP 80                        /* between the grid's nodes */
#define DR_SIDE 7                        /* nodes a side at most */
#define DR_NODES (DR_SIDE * DR_SIDE)
#define DR_EDGES (DR_NODES + 6)
#define DR_GOLD (DR_EDGES + DR_NODES)
#define DR_TILE 4                        /* the map's cells, in pixels */
#define DR_MAP 160                       /* cells a side */
#define DR_R 5.0f                        /* the drone's radius, a little less than it looks */
enum { DS_HOVER, DS_FLY, DS_CLEAR, DS_OVER };
enum { DEV_GOLD = 1, DEV_CRASH = 2, DEV_CLEAR = 4, DEV_ROUND = 8, DEV_END = 16, DEV_FIRE = 32, DEV_KILL = 64 };
#define DR_FOES 6
#define DR_SHOTS 3
enum { DT_ROCK, DT_RIM, DT_FLOOR };

typedef struct { float x, y, dx, dy, away; uint8_t from, to; } foe_t;   /* away: until it comes back; dx, dy: its way */
typedef struct { float x, y, dx, dy; uint8_t on; } bolt_t;
typedef struct {
    foe_t foe[DR_FOES];
    bolt_t bolt[DR_SHOTS];
    float nx[DR_NODES], ny[DR_NODES];    /* the nodes, and the tunnels between them */
    uint8_t ea[DR_EDGES], eb[DR_EDGES], seen[DR_EDGES];
    float gx[DR_GOLD], gy[DR_GOLD];      /* the gold, and the tunnel it is in */
    uint8_t gon[DR_GOLD], ge[DR_GOLD];
    uint8_t map[DR_MAP * DR_MAP / 4];    /* DT_*, two bits a cell */
    float x, y, a, want, v, cool, t;     /* heading, and where it is turning to; the speed; until the next shot */
    float wide;                          /* half a tunnel's width */
    int nn, ne, ng, left, cols, rows, nfoe;
    uint32_t points, rnd;
    uint8_t st, back, level, drones, round, fire;
    int8_t at, to;                       /* the pilot's */
} drone_t;

static float dr_sin(float d)             /* degrees */
{
    float s = 1.0f, y;
    while (d < 0.0f) d += 360.0f;
    while (d >= 360.0f) d -= 360.0f;
    if (d >= 180.0f) { d -= 180.0f; s = -1.0f; }
    y = d * (180.0f - d);
    return s * 4.0f * y / (40500.0f - y);
}
static float dr_cos(float d) { return dr_sin(d + 90.0f); }

static int dr_tile(const drone_t *g, int cx, int cy)
{
    uint32_t i = (uint32_t)(cy * DR_MAP + cx);
    if (cx < 0 || cy < 0 || cx >= DR_MAP || cy >= DR_MAP) return DT_ROCK;
    return g->map[i >> 2] >> ((i & 3u) * 2u) & 3;
}
static void dr_put(drone_t *g, int cx, int cy, int v)
{
    uint32_t i = (uint32_t)(cy * DR_MAP + cx), s = (i & 3u) * 2u;
    if (cx < 0 || cy < 0 || cx >= DR_MAP || cy >= DR_MAP) return;
    g->map[i >> 2] = (uint8_t)((g->map[i >> 2] & ~(3u << s)) | (uint32_t)v << s);
}

static float dr_far2(const drone_t *g, int e, float x, float y)     /* squared, from a tunnel's middle line */
{
    float ax = g->nx[g->ea[e]], ay = g->ny[g->ea[e]], bx = g->nx[g->eb[e]] - ax, by = g->ny[g->eb[e]] - ay;
    float t = u_clamp(((x - ax) * bx + (y - ay) * by) / (bx * bx + by * by), 0.0f, 1.0f);
    float dx = x - ax - t * bx, dy = y - ay - t * by;
    return dx * dx + dy * dy;
}

static int dr_clear(const drone_t *g, float x, float y)  /* nothing within the drone's radius */
{
    float in = g->wide - DR_R, hub = in + 4.0f;
    for (int e = 0; e < g->ne; e++)
        if (dr_far2(g, e, x, y) <= in * in) return 1;
    for (int n = 0; n < g->nn; n++) {                    /* the nodes are a little wider */
        float dx = x - g->nx[n], dy = y - g->ny[n];
        if (dx * dx + dy * dy <= hub * hub) return 1;
    }
    return 0;
}

static int dr_ends(const drone_t *g, int n)              /* the tunnels that meet at a node */
{
    int c = 0;
    for (int e = 0; e < g->ne; e++) c += (g->ea[e] == n) + (g->eb[e] == n);
    return c;
}

static int dr_rich(const drone_t *g, int e)              /* gold left in a tunnel */
{
    int c = 0;
    for (int i = 0; i < g->ng; i++) c += g->gon[i] && g->ge[i] == e;
    return c;
}

static float dr_face(float dx, float dy)                 /* the heading that way, to 5 degrees */
{
    float top = -1e9f, best = 0.0f;
    for (float d = 0.0f; d < 360.0f; d += 5.0f) {
        float v = dr_sin(d) * dx - dr_cos(d) * dy;
        if (v > top) { top = v; best = d; }
    }
    return best;
}

static void dr_place(drone_t *g, int n)  /* a drone at a node, facing a tunnel with gold if there is one */
{
    int pick = -1;
    for (int e = 0; e < g->ne; e++)
        if ((g->ea[e] == n || g->eb[e] == n) && (pick < 0 || (dr_rich(g, e) && !dr_rich(g, pick)))) pick = e;
    g->x = g->nx[n];
    g->y = g->ny[n];
    if (pick >= 0) {
        int o = g->ea[pick] == n ? g->eb[pick] : g->ea[pick];
        g->a = dr_face(g->nx[o] - g->x, g->ny[o] - g->y);
    }
    g->want = g->a;
    g->v = g->cool = 0.0f;
    g->back = 0;
    g->st = DS_HOVER;
    g->t = 1.6f;
    g->at = (int8_t)n;
    g->to = -1;
    for (int i = 0; i < DR_SHOTS; i++) g->bolt[i].on = 0;
    for (int i = 0; i < g->nfoe; i++) {                  /* no enemy waits on top of it */
        float dx = g->foe[i].x - g->x, dy = g->foe[i].y - g->y;
        if (g->foe[i].away <= 0.0f && dx * dx + dy * dy < 130.0f * 130.0f) g->foe[i].away = 2.0f;
    }
}

static int dr_next(const drone_t *g, int n, int e)       /* the node at a tunnel's other end, or -1: it isn't here */
{
    return g->ea[e] == n ? g->eb[e] : g->eb[e] == n ? g->ea[e] : -1;
}

static void dr_foe_way(drone_t *g, foe_t *f)             /* at a node: which tunnel next. Back only from a dead end */
{
    static const float KEEN[3] = {-0.6f, -0.2f, 0.1f};    /* how often it takes the way nearest the player: 1 in 5, 2 in 5, about half */
    int ways[8], n = 0, pick, at = f->to;
    float top = 1e9f;
    for (int e = 0; e < g->ne && n < 8; e++) {
        int o = dr_next(g, at, e);
        if (o >= 0 && o != f->from) ways[n++] = o;
    }
    pick = n ? ways[(u_next(&g->rnd) >> 9) % (uint32_t)n] : f->from;
    if (n > 1 && u_rand(&g->rnd) < KEEN[g->level])
        for (int i = 0; i < n; i++) {
            float dx = g->nx[ways[i]] - g->x, dy = g->ny[ways[i]] - g->y;
            if (dx * dx + dy * dy < top) { top = dx * dx + dy * dy; pick = ways[i]; }
        }
    f->from = (uint8_t)at;
    f->to = (uint8_t)pick;
}

static int dr_foe_come(drone_t *g, foe_t *f)             /* an enemy enters at a node out of the player's sight */
{
    for (int tries = 0; tries < 12; tries++) {
        int n = (int)((u_next(&g->rnd) >> 9) % (uint32_t)g->nn);
        float dx = g->nx[n] - g->x, dy = g->ny[n] - g->y;
        if (dx * dx + dy * dy < 165.0f * 165.0f) continue;
        f->x = g->nx[n];
        f->y = g->ny[n];
        f->from = f->to = (uint8_t)n;
        f->dx = f->dy = 0.0f;
        f->away = 0.0f;
        return 1;
    }
    f->away = 1.0f;                                      /* (none: a little later) */
    return 0;
}

static uint32_t dr_fight(drone_t *g)     /* the shots and the enemies, one step; DEV_CRASH: one has hit the drone */
{
    static const float FAST[3] = {20.0f, 26.0f, 31.0f};
    uint32_t ev = 0;
    float m = FAST[g->level] * STEP;
    if (g->cool > 0.0f) g->cool -= STEP;
    if (g->fire && g->cool <= 0.0f)
        for (int i = 0; i < DR_SHOTS; i++) {
            bolt_t *b = &g->bolt[i];
            if (b->on) continue;
            b->on = 1;                                   /* always from the nose, whichever way it flies */
            b->dx = dr_sin(g->a);
            b->dy = -dr_cos(g->a);
            b->x = g->x + b->dx * 9.0f;
            b->y = g->y + b->dy * 9.0f;
            g->cool = 0.3f;
            ev |= DEV_FIRE;
            break;
        }
    for (int i = 0; i < DR_SHOTS; i++) {
        bolt_t *b = &g->bolt[i];
        if (!b->on) continue;
        b->x += b->dx * 220.0f * STEP;
        b->y += b->dy * 220.0f * STEP;
        if (dr_tile(g, (int)b->x / DR_TILE, (int)b->y / DR_TILE) != DT_FLOOR) b->on = 0;
    }
    for (int i = 0; i < g->nfoe; i++) {
        foe_t *f = &g->foe[i];
        float dx, dy, far;
        if (f->away > 0.0f) {
            if ((f->away -= STEP) <= 0.0f) dr_foe_come(g, f);
            continue;
        }
        dx = g->nx[f->to] - f->x;
        dy = g->ny[f->to] - f->y;
        far = dx * dx + dy * dy;
        if (far < 4.0f) {
            dr_foe_way(g, f);
            dx = g->nx[f->to] - f->x;
            dy = g->ny[f->to] - f->y;
            far = dr_face(dx, dy);
            f->dx = dr_sin(far);
            f->dy = -dr_cos(far);
        }
        far = u_abs(dx) > u_abs(dy) ? u_abs(dx) + 0.4f * u_abs(dy) : u_abs(dy) + 0.4f * u_abs(dx);   /* near enough its length */
        if (far > 0.01f) { f->x += dx / far * m; f->y += dy / far * m; }
        for (int k = 0; k < DR_SHOTS; k++) {
            bolt_t *b = &g->bolt[k];
            dx = b->x - f->x;
            dy = b->y - f->y;
            if (!b->on || dx * dx + dy * dy > 81.0f) continue;
            b->on = 0;
            f->away = 9.0f;                              /* another comes in its place, in time */
            g->points += 25u;
            ev |= DEV_KILL;
            break;
        }
        dx = g->x - f->x;
        dy = g->y - f->y;
        if (f->away <= 0.0f && dx * dx + dy * dy < 144.0f) { f->away = 9.0f; ev |= DEV_CRASH; }
    }
    return ev;
}

static void dr_dig(drone_t *g, float x0, float y0, float x1, float y1, int e, int n)   /* a tunnel's or a node's cells */
{
    for (int cy = (int)y0 / DR_TILE; cy <= (int)y1 / DR_TILE; cy++)
        for (int cx = (int)x0 / DR_TILE; cx <= (int)x1 / DR_TILE; cx++) {
            float x = ((float)cx + 0.5f) * DR_TILE, y = ((float)cy + 0.5f) * DR_TILE, d, w;
            uint32_t h = (uint32_t)(cx * 73 + cy * 179) * 2654435761u;
            if (e >= 0) { d = dr_far2(g, e, x, y); w = g->wide; }
            else { d = (x - g->nx[n]) * (x - g->nx[n]) + (y - g->ny[n]) * (y - g->ny[n]); w = g->wide + 4.0f; }
            w += (float)(h >> 29) * 0.4f;                /* rough walls: outwards only, so what looks clear is */
            if (d <= w * w) dr_put(g, cx, cy, DT_FLOOR);
        }
}

static void dr_make(drone_t *g)          /* a round's tunnels */
{
    static const float WIDE[3] = {24.0f, 21.0f, 18.5f};
    uint8_t in[DR_NODES], open[DR_NODES];
    int no = 0, extra;
    g->cols = 3 + g->round / 2;
    g->rows = 3 + (g->round + 1) / 2;
    if (g->cols > DR_SIDE) g->cols = DR_SIDE;
    if (g->rows > DR_SIDE) g->rows = DR_SIDE;
    g->nn = g->cols * g->rows;
    g->ne = g->ng = 0;
    g->wide = WIDE[g->level];
    for (int n = 0; n < g->nn; n++) {
        in[n] = 0;
        g->nx[n] = 60.0f + (float)(n % g->cols * DR_GAP) + 10.0f * u_rand(&g->rnd);
        g->ny[n] = 60.0f + (float)(n / g->cols * DR_GAP) + 10.0f * u_rand(&g->rnd);
    }
    open[no++] = 0;
    in[0] = 1;
    while (no) {                         /* a tree over the grid: from the newest node mostly, else any, so it forks */
        int k = u_rand(&g->rnd) > -0.1f ? no - 1 : (int)((u_next(&g->rnd) >> 9) % (uint32_t)no), n = open[k], way[4], nw = 0, m;
        if (n % g->cols > 0 && !in[n - 1]) way[nw++] = n - 1;
        if (n % g->cols < g->cols - 1 && !in[n + 1]) way[nw++] = n + 1;
        if (n >= g->cols && !in[n - g->cols]) way[nw++] = n - g->cols;
        if (n + g->cols < g->nn && !in[n + g->cols]) way[nw++] = n + g->cols;
        if (!nw) { open[k] = open[--no]; continue; }
        m = way[(u_next(&g->rnd) >> 9) % (uint32_t)nw];
        in[m] = 1;
        open[no++] = (uint8_t)m;
        g->ea[g->ne] = (uint8_t)n;
        g->eb[g->ne++] = (uint8_t)m;
    }
    extra = g->nn / 9;                   /* and a few ways round */
    for (int tries = 0; extra && tries < 60; tries++) {
        int n = (int)((u_next(&g->rnd) >> 9) % (uint32_t)g->nn), m = u_rand(&g->rnd) > 0.0f ? n + 1 : n + g->cols, had = 0;
        if (m >= g->nn || (m == n + 1 && m % g->cols == 0)) continue;
        for (int e = 0; e < g->ne; e++) had |= (g->ea[e] == n && g->eb[e] == m) || (g->ea[e] == m && g->eb[e] == n);
        if (had || g->ne >= DR_EDGES) continue;
        g->ea[g->ne] = (uint8_t)n;
        g->eb[g->ne++] = (uint8_t)m;
        extra--;
    }
    for (uint32_t i = 0; i < sizeof g->map; i++) g->map[i] = 0;
    for (int e = 0; e < g->ne; e++) {
        float ax = g->nx[g->ea[e]], ay = g->ny[g->ea[e]], bx = g->nx[g->eb[e]], by = g->ny[g->eb[e]], w = g->wide + 4.0f;
        dr_dig(g, (ax < bx ? ax : bx) - w, (ay < by ? ay : by) - w, (ax > bx ? ax : bx) + w, (ay > by ? ay : by) + w, e, 0);
        g->seen[e] = 0;
        g->gx[g->ng] = (ax + bx) * 0.5f + 4.0f * u_rand(&g->rnd);
        g->gy[g->ng] = (ay + by) * 0.5f + 4.0f * u_rand(&g->rnd);
        g->gon[g->ng] = 1;
        g->ge[g->ng++] = (uint8_t)e;
    }
    for (int n = 0; n < g->nn; n++) {
        float w = g->wide + 8.0f;
        dr_dig(g, g->nx[n] - w, g->ny[n] - w, g->nx[n] + w, g->ny[n] + w, -1, n);
        if (n && dr_ends(g, n) == 1)     /* a dead end is worth the way back */
            for (int e = 0; e < g->ne; e++)
                if (g->ea[e] == n || g->eb[e] == n) {
                    g->gx[g->ng] = g->nx[n];
                    g->gy[g->ng] = g->ny[n];
                    g->gon[g->ng] = 1;
                    g->ge[g->ng++] = (uint8_t)e;
                }
    }
    for (int cy = 0; cy < DR_MAP; cy++)
        for (int cx = 0; cx < DR_MAP; cx++)
            if (dr_tile(g, cx, cy) == DT_ROCK && (dr_tile(g, cx - 1, cy) == DT_FLOOR || dr_tile(g, cx + 1, cy) == DT_FLOOR
                || dr_tile(g, cx, cy - 1) == DT_FLOOR || dr_tile(g, cx, cy + 1) == DT_FLOOR)) dr_put(g, cx, cy, DT_RIM);
    g->left = g->ng;
    g->nfoe = 0;
    dr_place(g, 0);
    g->nfoe = 1 + (g->round + 1) / 2 + (g->level == 2);
    if (g->nfoe > DR_FOES) g->nfoe = DR_FOES;
    for (int i = 0; i < g->nfoe; i++) dr_foe_come(g, &g->foe[i]);
}

static void dr_new(drone_t *g, int level, int drones, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->drones = (uint8_t)drones;
    g->round = g->fire = 0;
    g->points = 0;
    g->a = 0.0f;
    dr_make(g);
}

static void dr_turn(drone_t *g, float d) { g->want += d; }
static int dr_back(drone_t *g)
{
    if (g->st != DS_FLY) return 0;
    g->back ^= 1u;
    return 1;
}

static uint32_t dr_step(drone_t *g)
{
    static const float SPEED[3] = {34.0f, 46.0f, 60.0f};
    uint32_t ev = 0;
    float s, c;
    if (g->st == DS_OVER) return 0;
    if (g->st == DS_CLEAR) {
        if ((g->t -= STEP) > 0.0f) return 0;
        if (g->round < 40u) g->round++;
        dr_make(g);
        return DEV_ROUND;
    }
    g->a += u_clamp(g->want - g->a, -1.7f, 1.7f);        /* 425 degrees a second at most */
    if (g->a == g->want) {                               /* (kept small, so it stays exact) */
        while (g->a >= 360.0f) g->a -= 360.0f;
        while (g->a < 0.0f) g->a += 360.0f;
        g->want = g->a;
    }
    if (g->st == DS_HOVER) {
        if ((g->t -= STEP) <= 0.0f) g->st = DS_FLY;
        return 0;
    }
    g->v += ((g->back ? -SPEED[g->level] : SPEED[g->level]) - g->v) * 0.025f;
    s = dr_sin(g->a);
    c = dr_cos(g->a);
    g->x += s * g->v * STEP;
    g->y += -c * g->v * STEP;
    ev |= dr_fight(g);
    for (int i = 0; i < g->ng; i++) {
        float dx = g->gx[i] - g->x, dy = g->gy[i] - g->y;
        if (!g->gon[i] || dx * dx + dy * dy > 13.0f * 13.0f) continue;
        g->gon[i] = 0;
        g->left--;
        g->points += 10u;
        ev |= DEV_GOLD;
    }
    if (!g->left && !(ev & DEV_CRASH)) {
        g->points += 50u * (g->round + 1u);
        g->st = DS_CLEAR;
        g->t = 2.2f;
        return ev | DEV_CLEAR;
    }
    for (int e = 0; e < g->ne; e++)                      /* a tunnel counts as seen from its middle third */
        if (!g->seen[e]) {
            float ax = g->nx[g->ea[e]], ay = g->ny[g->ea[e]], bx = g->nx[g->eb[e]], by = g->ny[g->eb[e]];
            float dx = (ax + bx) * 0.5f - g->x, dy = (ay + by) * 0.5f - g->y;
            if (dx * dx + dy * dy < 24.0f * 24.0f) g->seen[e] = 1;
        }
    if ((ev & DEV_CRASH) || !dr_clear(g, g->x, g->y)) {
        float top = 1e9f;
        int n = 0;
        if (--g->drones == 0) {
            g->st = DS_OVER;
            return ev | DEV_CRASH | DEV_END;
        }
        for (int i = 0; i < g->nn; i++) {                /* the next drone starts from the nearest node */
            float dx = g->nx[i] - g->x, dy = g->ny[i] - g->y;
            if (dx * dx + dy * dy < top) { top = dx * dx + dy * dy; n = i; }
        }
        dr_place(g, n);
        ev |= DEV_CRASH;
    }
    return ev;
}

/* the title page's pilot, and the tests': from node to node, always for the nearest tunnel with gold left */
static int dr_way(const drone_t *g, int from)
{
    int8_t first[DR_NODES];
    uint8_t list[DR_NODES];
    int have = 0, at = 0;
    for (int n = 0; n < g->nn; n++) first[n] = -1;
    first[from] = (int8_t)from;
    list[have++] = (uint8_t)from;
    while (at < have) {
        int n = list[at++];
        for (int e = 0; e < g->ne; e++) {
            int o = g->ea[e] == n ? g->eb[e] : g->eb[e] == n ? g->ea[e] : -1;
            if (o < 0) continue;
            if (dr_rich(g, e)) return n == from ? o : first[n];
            if (first[o] < 0) {
                first[o] = (int8_t)(n == from ? o : first[n]);
                list[have++] = (uint8_t)o;
            }
        }
    }
    return from;
}

static void dr_pilot(drone_t *g)
{
    float dx, dy, s, f;
    int foe = 0;
    g->fire = 0;
    if (g->st != DS_FLY) return;
    if (g->to >= 0) {
        dx = g->nx[g->to] - g->x;
        dy = g->ny[g->to] - g->y;
        if (dx * dx + dy * dy < 81.0f) { g->at = g->to; g->to = -1; }
    }
    if (g->to < 0) g->to = (int8_t)dr_way(g, g->at);
    dx = g->nx[g->to] - g->x;
    dy = g->ny[g->to] - g->y;
    s = g->back ? -1.0f : 1.0f;
    f = (dr_sin(g->a) * dx - dr_cos(g->a) * dy) * s;     /* how far ahead it is */
    for (int i = 0; i < g->nfoe; i++) {                  /* an enemy that way: go nose first, and fire once it is ahead */
        float ex = g->foe[i].x - g->x, ey = g->foe[i].y - g->y, e2 = ex * ex + ey * ey, q = ex * dx + ey * dy;
        if (g->foe[i].away > 0.0f || e2 > 130.0f * 130.0f) continue;
        if (q > 0.0f && q * q > 0.6f * e2 * (dx * dx + dy * dy)) foe = 1;
        q = dr_sin(g->a) * ex - dr_cos(g->a) * ey;
        if (q > 0.0f && q * q > 0.93f * e2) g->fire = 1;
    }
    if (foe) { g->back = 0; s = 1.0f; }
    else if (f < 0.0f && f * f > 0.4f * (dx * dx + dy * dy)) { g->back ^= 1u; s = -s; }
    f = dr_face(dx * s, dy * s) - g->a;
    while (f > 180.0f) f -= 360.0f;
    while (f < -180.0f) f += 360.0f;
    g->want = g->a + f;
}
