/* SPDX-License-Identifier: GPL-3.0-or-later
 * VROOM: the rules. A toy car loose in a house at night, lost coins to collect, and robot vacuum cleaners after it. The knob
 * swings an arrow round the car, and the car takes the way nearest to it; the key drops a sock, and the vacuum cleaner that finds it is jammed for a while.
 * Alone: a big house, room after room, three cars. Two cars: a small one, and the most coins when the time is up.
 * The ways lie on a grid of crossings, VR_STEP tiles apart; everything that moves is on its way from one to the next.
 * Units: tiles, seconds; the directions are 0 up, 1 right, 2 down, 3 left. */
#pragma once
#include "../util.h"

#define VR_MAX 11                        /* crossings to a side, at most */
#define VR_STEP 3.0f
#define VR_VACS 6
#define VR_COINS 10
#define VR_SOCKS 6
#define VR_CATS 5
#define VR_JAM 4.5f                      /* seconds a sock stops one */
#define VR_TANK 80.0f                    /* seconds a battery lasts, alone */
enum { VRK_READY, VRK_DRIVE, VRK_CAUGHT, VRK_CLEAR, VRK_OVER };
enum { VRV_GO = 1, VRV_COIN = 2, VRV_SOCK = 4, VRV_JAM = 8, VRV_CAUGHT = 16, VRV_CLEAR = 32, VRV_END = 64, VRV_CAT = 128, VRV_FLAT = 256, VRV_LAST = 512, VRV_NEW = 1024 };

typedef struct {
    float go, power, stun, safe, aim;    /* aim: where the arrow points, degrees; go: so far from the crossing at, 0 .. VR_STEP; power: of its battery, 0 .. 1 */
    int at, coins;
    uint8_t dir, fresh, key, was, cpu, flat;                     /* fresh: the arrow has just moved */
} toy_t;
typedef struct { float go, jam; int at; uint8_t dir, mind, alarm; } vac_t;
typedef struct { float go, left; int at; uint8_t dir, on, by; } spot_t;          /* a coin, a sock, a cat: on the way from a crossing */
typedef struct {
    toy_t c[2];
    vac_t v[VR_VACS];
    spot_t coin[VR_COINS], sock[VR_SOCKS], cat[VR_CATS];
    uint8_t way[VR_MAX * VR_MAX];        /* the open directions of a crossing, a bit each */
    float t, time;
    int n, vacs, coins, cats, left, room, lives, score;
    uint8_t st, two, level;
    uint32_t rnd;
} rush_t;

static int vr_go(const rush_t *g, int at, int d) { return d == 0 ? at - g->n : d == 1 ? at + 1 : d == 2 ? at + g->n : at - 1; }
static float vr_u(rush_t *g) { return 0.5f + 0.5f * u_rand(&g->rnd); }
static int vr_pick(rush_t *g, int n) { return (int)(u_next(&g->rnd) % (uint32_t)n); }

static void vr_place(const rush_t *g, int at, int d, float go, float *x, float *y)       /* in tiles */
{
    *x = 1.5f + VR_STEP * (float)(at % g->n) + (d == 1 ? go : d == 3 ? -go : 0.0f);
    *y = 1.5f + VR_STEP * (float)(at / g->n) + (d == 2 ? go : d == 0 ? -go : 0.0f);
}

static void vr_flood(const rush_t *g, int from, uint8_t far[VR_MAX * VR_MAX])    /* how many crossings to everywhere */
{
    static uint8_t list[VR_MAX * VR_MAX];
    int at = 0, have = 0;
    for (int i = 0; i < g->n * g->n; i++) far[i] = 255;
    far[from] = 0;
    list[have++] = (uint8_t)from;
    while (at < have) {
        int i = list[at++];
        for (int d = 0; d < 4; d++) {
            int m;
            if (!(g->way[i] >> d & 1)) continue;
            m = vr_go(g, i, d);
            if (far[m] != 255) continue;
            far[m] = (uint8_t)(far[i] + 1);
            list[have++] = (uint8_t)m;
        }
    }
}

static int vr_ways(uint8_t w) { return (w & 1) + (w >> 1 & 1) + (w >> 2 & 1) + (w >> 3 & 1); }

static void vr_build(rush_t *g)          /* all ways open, then some closed: never a dead end, never a part cut off */
{
    static uint8_t far[VR_MAX * VR_MAX];
    int n = g->n, all = n * n, shut = n * n * (g->two ? 38 : 50) / 100;
    for (int i = 0; i < all; i++) g->way[i] = (uint8_t)((i >= n) | (i % n < n - 1) << 1 | (i < all - n) << 2 | (i % n > 0) << 3);
    for (int k = 0; k < 900 && shut > 0; k++) {
        int i = vr_pick(g, all), d = vr_pick(g, 4), m, ok = 1;
        if (!(g->way[i] >> d & 1)) continue;
        m = vr_go(g, i, d);
        if (vr_ways(g->way[i]) < 3 || vr_ways(g->way[m]) < 3) continue;
        g->way[i] ^= (uint8_t)(1 << d);
        g->way[m] ^= (uint8_t)(1 << ((d + 2) & 3));
        vr_flood(g, i, far);
        for (int j = 0; j < all; j++) if (far[j] == 255) ok = 0;
        if (ok) { shut--; continue; }
        g->way[i] ^= (uint8_t)(1 << d);
        g->way[m] ^= (uint8_t)(1 << ((d + 2) & 3));
    }
}

static float vr_apart(const rush_t *g, const spot_t *a, const spot_t *b)
{
    float ax, ay, bx, by;
    vr_place(g, a->at, a->dir, a->go, &ax, &ay);
    vr_place(g, b->at, b->dir, b->go, &bx, &by);
    return u_abs(ax - bx) + u_abs(ay - by);
}

static void vr_spot(rush_t *g, spot_t *p, int mid)       /* somewhere, not on top of anything or anybody */
{
    for (int k = 0; k < 80; k++) {
        int ok = 1;
        p->at = vr_pick(g, g->n * g->n);
        do p->dir = (uint8_t)vr_pick(g, 4); while (!(g->way[p->at] >> p->dir & 1));
        p->go = mid || vr_u(g) > 0.4f ? VR_STEP * 0.5f : 0.0f;
        p->on = 0;
        for (int i = 0; i < g->coins; i++) if (g->coin[i].on && vr_apart(g, p, &g->coin[i]) < (k < 40 ? 0.6f * (float)g->n : 1.0f)) ok = 0;
        for (int i = 0; i < g->cats; i++) if (g->cat[i].on && vr_apart(g, p, &g->cat[i]) < 3.0f) ok = 0;
        for (int s = 0; s <= g->two; s++) {
            float x, y, a, b;
            vr_place(g, g->c[s].at, g->c[s].dir, g->c[s].go, &x, &y);
            vr_place(g, p->at, p->dir, p->go, &a, &b);
            if (u_abs(x - a) + u_abs(y - b) < 4.0f) ok = 0;
        }
        if (ok) break;
    }
    p->on = 1;
}

static int vr_open(const rush_t *g, int at, int d)       /* that way, or the next one that is open */
{
    for (int i = 0; i < 4; i++) if (g->way[at] >> ((d + i) & 3) & 1) return (d + i) & 3;
    return 0;
}

static void vr_line_up(rush_t *g)        /* the cars below, the vacuum cleaners above; between the two, for two cars */
{
    int n = g->n;
    for (int s = 0; s < 2; s++) {
        toy_t *c = &g->c[s];
        c->at = g->two ? (s ? n * n - 1 : 0) : n * (n - 1) + n / 2;
        c->dir = (uint8_t)vr_open(g, c->at, g->two ? (s ? 0 : 2) : 0);
        c->go = c->stun = 0.0f;
        c->aim = 90.0f * (float)c->dir;
        c->fresh = 0;
        c->safe = 1.0f;
        c->power = 1.0f;
        c->was = 1;
        c->flat = 0;
    }
    for (int i = 0; i < g->vacs; i++) {
        vac_t *v = &g->v[i];
        v->at = g->two ? (i & 1 ? n - 1 : n * (n - 1)) : (i % 3) * (n / 2) + (i / 3) * n * 3;
        v->dir = (uint8_t)vr_open(g, v->at, 2);
        v->go = v->jam = 0.0f;
        v->mind = (uint8_t)(i % 3);
        v->alarm = 0;
    }
    for (int i = 0; i < VR_SOCKS; i++) g->sock[i].on = 0;
    g->st = VRK_READY;
    g->t = 2.0f;
}

static void vr_room(rush_t *g)
{
    vr_build(g);
    g->vacs = g->two ? 2 + (g->level > 0) : 2 + (g->room + g->level - 1) / 2;
    if (g->vacs > VR_VACS) g->vacs = VR_VACS;
    g->coins = g->two ? 5 : VR_COINS;
    g->cats = g->two ? 1 : 3 + (g->room > 3) + (g->room > 6);
    for (int i = 0; i < VR_COINS; i++) g->coin[i].on = 0;
    for (int i = 0; i < VR_CATS; i++) g->cat[i].on = 0;
    vr_line_up(g);
    for (int i = 0; i < g->coins; i++) vr_spot(g, &g->coin[i], 0);
    for (int i = 0; i < g->cats; i++) vr_spot(g, &g->cat[i], 1);
    g->left = g->coins;
}

static void vr_new(rush_t *g, int two, int cpu0, int cpu1, int level, float secs, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->two = (uint8_t)two;
    g->level = (uint8_t)level;
    g->n = two ? 6 : 9;
    g->time = secs;
    g->room = 1;
    g->lives = 3;
    g->score = 0;
    for (int s = 0; s < 2; s++) {
        g->c[s].cpu = (uint8_t)(s ? cpu1 : cpu0);
        g->c[s].coins = 0;
        g->c[s].key = 0;
    }
    vr_room(g);
}

static float vr_off(float aim, int d)    /* how far the arrow is from a direction: 0 .. 180 */
{
    float v = aim - 90.0f * (float)d;
    while (v > 180.0f) v -= 360.0f;
    while (v < -180.0f) v += 360.0f;
    return v < 0.0f ? -v : v;
}

static int vr_way(const rush_t *g, int at, float aim, int back)  /* the open way nearest to the arrow, but not straight back */
{
    int best = back;
    float top = 999.0f;
    for (int d = 0; d < 4; d++) {
        if (!(g->way[at] >> d & 1) || d == back) continue;
        if (vr_off(aim, d) < top) { top = vr_off(aim, d); best = d; }
    }
    return best;
}

static void vr_turn(rush_t *g, int s, float d)   /* the knob swings the arrow; nothing else ever does */
{
    toy_t *c = &g->c[s];
    if (g->st != VRK_DRIVE && g->st != VRK_READY) return;
    c->aim += d;
    while (c->aim >= 360.0f) c->aim -= 360.0f;
    while (c->aim < 0.0f) c->aim += 360.0f;
    c->fresh = 1;
}

static float vr_speed(const rush_t *g) { return g->two ? 4.3f : 4.5f; }

static uint32_t vr_drive(rush_t *g, toy_t *c)
{
    float v = vr_speed(g) * (c->flat ? 0.5f : 1.0f) * STEP;
    if (c->fresh && g->st == VRK_DRIVE) {                        /* the arrow has moved: */
        int back = (c->dir + 2) & 3, d = 0;
        for (int i = 1; i < 4; i++) if (vr_off(c->aim, i) < vr_off(c->aim, d)) d = i;
        if (d == back && vr_off(c->aim, back) < 44.0f) {         /* it points behind: straight back, anywhere */
            if (c->go > 0.0f) { c->at = vr_go(g, c->at, c->dir); c->go = VR_STEP - c->go; c->dir = (uint8_t)back; }
            else if (g->way[c->at] >> back & 1) c->dir = (uint8_t)back;
        } else if (d != c->dir && d != back && c->go < 0.5f && (g->way[c->at] >> d & 1)) c->dir = (uint8_t)d;    /* a little late for a turn: it still counts */
        c->fresh = 0;
    }
    c->go += v;
    if (c->go < VR_STEP) return 0;
    c->go -= VR_STEP;
    c->at = vr_go(g, c->at, c->dir);
    c->dir = (uint8_t)vr_way(g, c->at, c->aim, (c->dir + 2) & 3);
    return 1;
}

static void vr_hunt(rush_t *g, vac_t *v)         /* at a crossing: which way */
{
    static const float KEEN[3] = {0.62f, 0.80f, 0.93f};
    static uint8_t far[VR_MAX * VR_MAX];
    const toy_t *c = &g->c[0];
    int back = (v->dir + 2) & 3, best = -1, goal, top = 999;
    if (g->two) {                        /* the nearer car */
        float x, y, a, b, e, f;
        vr_place(g, v->at, 0, 0.0f, &x, &y);
        vr_place(g, g->c[0].at, g->c[0].dir, g->c[0].go, &a, &b);
        vr_place(g, g->c[1].at, g->c[1].dir, g->c[1].go, &e, &f);
        if (g->c[0].stun > 0.0f || (g->c[1].stun <= 0.0f && u_abs(x - e) + u_abs(y - f) < u_abs(x - a) + u_abs(y - b))) c = &g->c[1];
    }
    goal = vr_go(g, c->at, c->dir);
    if (v->mind == 1) for (int i = 0; i < 2; i++) { int d = vr_open(g, goal, c->dir); goal = vr_go(g, goal, d); }        /* one cuts it off */
    v->alarm = vr_u(g) < KEEN[g->level] * (v->mind == 2 ? 0.7f : 1.0f);
    if (v->alarm) {
        vr_flood(g, goal, far);
        for (int d = 0; d < 4; d++) {
            if (!(g->way[v->at] >> d & 1) || (d == back && vr_ways(g->way[v->at]) > 1)) continue;
            if (far[vr_go(g, v->at, d)] < top) { top = far[vr_go(g, v->at, d)]; best = d; }
        }
    }
    if (best < 0) { do best = vr_pick(g, 4); while (!(g->way[v->at] >> best & 1) || best == back); }
    v->dir = (uint8_t)best;
}

static float vr_near(const rush_t *g, const toy_t *c, int at, int d, float go)
{
    float x, y, a, b;
    vr_place(g, c->at, c->dir, c->go, &x, &y);
    vr_place(g, at, d, go, &a, &b);
    return u_abs(x - a) + u_abs(y - b);
}

static void vr_think(rush_t *g, int s)   /* the FM-1 drives: at a crossing it looks at each way: coins near, vacuum cleaners not */
{
    static uint8_t far[VR_MAX * VR_MAX];
    toy_t *c = &g->c[s];
    const toy_t *o = &g->c[!s];
    int next = vr_go(g, c->at, c->dir);
    float top = -1e9f;
    for (int d = 0; d < 4; d++) {
        int m;
        float v = 0.0f, best = -99.0f;
        if (!(g->way[next] >> d & 1)) continue;
        m = vr_go(g, next, d);
        vr_flood(g, m, far);
        for (int i = 0; i < g->coins; i++) {
            const spot_t *p = &g->coin[i];
            float q;
            if (!p->on) continue;
            q = (float)far[p->at];
            if (p->go > 0.0f && (float)far[vr_go(g, p->at, p->dir)] < q) q = (float)far[vr_go(g, p->at, p->dir)];
            if ((p->at == next && p->dir == d) || (p->go > 0.0f && vr_go(g, p->at, p->dir) == next && p->at == m)) q = -1.0f;
            if (g->two && vr_near(g, o, p->at, p->dir, p->go) < 3.0f * q - 2.0f) q += 2.0f;
            if (-q > best) best = -q;
        }
        v = best * 1.6f;
        for (int i = 0; i < g->vacs; i++) {
            const vac_t *w = &g->v[i];
            int to = vr_go(g, w->at, w->dir), q = far[to];
            if (w->jam > 1.2f) continue;
            if ((to == next && w->at == m) || (w->at == next && to == m) || to == m) v -= 40.0f;
            else if (q < 3) v -= 9.0f * (float)(3 - q);
        }
        if (((d - c->dir) & 3) == 2) v -= 1.5f;
        v += (g->level == 2 ? 0.4f : g->level ? 2.2f : 5.0f) * u_rand(&g->rnd);
        if (v > top) { top = v; c->aim = 90.0f * (float)d; c->fresh = ((d - c->dir) & 3) == 2; }
    }
    c->was = 0;
    c->key = 0;
    for (int i = 0; i < g->vacs; i++) {                          /* one close behind: a sock */
        const vac_t *w = &g->v[i];
        if (w->jam <= 0.0f && vr_near(g, c, w->at, w->dir, w->go) < 4.2f && w->dir == c->dir && c->power > 0.35f && vr_u(g) < (g->level ? 0.7f : 0.35f)) c->key = 1;
    }
}

static uint32_t vr_step(rush_t *g, uint32_t by[2])
{
    static const float QUICK[3] = {0.70f, 0.80f, 0.90f};
    uint32_t ev = 0;
    by[0] = by[1] = 0;
    if (g->st == VRK_OVER) return 0;
    if (g->st != VRK_DRIVE) {
        if ((g->t -= STEP) > 0.0f) return 0;
        if (g->st == VRK_READY) { g->st = VRK_DRIVE; return VRV_GO; }
        if (g->st == VRK_CLEAR) { g->room++; vr_room(g); return VRV_NEW; }
        if (g->lives <= 0) { g->st = VRK_OVER; return VRV_END; }
        vr_line_up(g);
        return VRV_NEW;
    }
    if (g->two) {
        if (g->time > 10.0f && g->time - STEP <= 10.0f) ev |= VRV_LAST;
        if ((g->time -= STEP) <= 0.0f) { g->time = 0.0f; g->st = VRK_OVER; return VRV_END; }
    }
    for (int s = 0; s <= g->two; s++) {
        toy_t *c = &g->c[s];
        if (c->safe > 0.0f) c->safe -= STEP;
        if (c->stun > 0.0f) { c->stun -= STEP; c->was = c->key; continue; }
        if (vr_drive(g, c) && c->cpu) vr_think(g, s);
        if (g->two) c->power = u_clamp(c->power + STEP * 0.045f, 0.0f, 1.0f);
        else {
            c->power -= STEP / VR_TANK;
            if (c->power <= 0.0f) { c->power = 0.0f; if (!c->flat) { c->flat = 1; by[s] |= VRV_FLAT; } }
        }
        if (c->key && !c->was && c->power > (g->two ? 0.25f : 0.05f)) {          /* a sock */
            int k = 0;
            for (int i = 0; i < VR_SOCKS; i++) if (!g->sock[i].on) k = i;
            g->sock[k] = (spot_t){c->go, 9.0f, c->at, c->dir, 1, (uint8_t)s};
            c->power -= g->two ? 0.25f : 0.05f;
            by[s] |= VRV_SOCK;
        }
        c->was = c->key;
        for (int i = 0; i < g->coins; i++) {
            spot_t *p = &g->coin[i];
            if (!p->on || vr_near(g, c, p->at, p->dir, p->go) > 0.6f) continue;
            p->on = 0;
            c->coins++;
            by[s] |= VRV_COIN;
            if (g->two) { vr_spot(g, p, 0); continue; }
            g->left--;
            g->score += 100;
            c->power = u_clamp(c->power + 0.05f, 0.0f, 1.0f);
            c->flat = 0;
            if (!g->left) {
                g->score += (int)(c->power * 10.0f) * 50;        /* what is left in the battery */
                g->st = VRK_CLEAR;
                g->t = 2.2f;
                return ev | VRV_CLEAR;
            }
        }
        for (int i = 0; i < g->cats; i++) {                      /* a cat asleep on the way: it wakes, and goes */
            spot_t *p = &g->cat[i];
            if (!p->on || vr_near(g, c, p->at, p->dir, p->go) > 0.7f) continue;
            p->on = 0;
            c->stun = 0.9f;
            by[s] |= VRV_CAT;
        }
        if (g->two) for (int i = 0; i < VR_SOCKS; i++) {         /* the other one's sock is a nuisance too */
            spot_t *p = &g->sock[i];
            if (p->on && p->by != s && vr_near(g, c, p->at, p->dir, p->go) < 0.6f) { p->on = 0; c->stun = 1.0f; by[s] |= VRV_CAT; }
        }
    }
    for (int i = 0; i < VR_SOCKS; i++) if (g->sock[i].on && (g->sock[i].left -= STEP) <= 0.0f) g->sock[i].on = 0;
    for (int i = 0; i < g->vacs; i++) {
        vac_t *v = &g->v[i];
        float q = QUICK[g->level] + (g->two ? 0.0f : 0.012f * (float)(g->room - 1));
        if (v->jam > 0.0f) { v->jam -= STEP; continue; }
        if (q > 0.98f) q = 0.98f;
        v->go += vr_speed(g) * q * STEP;
        if (v->go >= VR_STEP) { v->go -= VR_STEP; v->at = vr_go(g, v->at, v->dir); vr_hunt(g, v); }
        for (int k = 0; k < VR_SOCKS; k++) {
            spot_t *p = &g->sock[k];
            float x, y, a, b;
            if (!p->on) continue;
            vr_place(g, v->at, v->dir, v->go, &x, &y);
            vr_place(g, p->at, p->dir, p->go, &a, &b);
            if (u_abs(x - a) + u_abs(y - b) < 0.5f) { p->on = 0; v->jam = VR_JAM; ev |= VRV_JAM; }
        }
        for (int s = 0; s <= g->two; s++) {
            toy_t *c = &g->c[s];
            if (v->jam > 0.0f || c->safe > 0.0f || vr_near(g, c, v->at, v->dir, v->go) > 0.85f) continue;
            by[s] |= VRV_CAUGHT;
            if (!g->two) { g->lives--; g->st = VRK_CAUGHT; g->t = 1.8f; return ev; }
            c->coins -= c->coins > 0;
            c->stun = 1.6f;
            c->safe = 3.6f;
        }
    }
    return ev;
}
