/* SPDX-License-Identifier: GPL-3.0-or-later
 * HARPOON: the rules. Two submarines hunt each other in the dark. Neither is seen until something gives it away: a ping
 * (its ring shows who sent it, and whoever it touches), a shot, a bump on a rock, a hit, or the bubbles of its engine.
 * Without the engine a sub glides on, slowly and silently. The computer's captain knows only what the screen has shown.
 * Units: pixels, seconds, degrees; heading 0 is up, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define HP_W 240.0f
#define HP_H 208.0f
#define HP_R 6.0f                        /* a sub, for the rocks */
#define HP_ROCKS 9
#define HP_BUB 24
#define HP_SHOW 1.3f                     /* how long a sub given away is seen */
#define HP_PING 4.0f                     /* until the next ping */
#define HP_LOAD 2.6f                     /* until the next harpoon */
#define HP_REACH 135.0f                  /* a ping's ring, at most */
enum { HK_READY, HK_HUNT, HK_OVER };
enum { HUV_GO = 1, HUV_PING = 2, HUV_FOUND = 4, HUV_FIRE = 8, HUV_HIT = 16, HUV_BUMP = 32, HUV_ROCK = 64, HUV_LOADED = 128, HUV_END = 256, HUV_BLIP = 512 };

typedef struct {
    float x, y, a, want, show, ping, load, safe, puff, bump;     /* show: seen for so long yet; ping, load: until they are ready */
    float ring, rx, ry;                                         /* its ping's ring: how wide (0: none), from where */
    float hx, hy, hdx, hdy;                                     /* its harpoon in the water */
    float kx, ky, kdx, kdy, age, think, slip, roam;             /* a computer captain's: the other sub as last seen, how long ago */
    uint8_t cpu, hull, engine, trig, trigwas, call, callwas, shot, found, dash;
} sub_t;
typedef struct { float x, y, t; uint8_t by; } puff_t;
typedef struct {
    sub_t p[2];
    float rx[HP_ROCKS], ry[HP_ROCKS], rr[HP_ROCKS], t, clock, blip;
    puff_t b[HP_BUB];
    uint8_t rocks, st, level, dusk, win, nb;
    uint32_t rnd;
} hunt_t;

static float hp_far(float x, float y) { x = u_abs(x); y = u_abs(y); return x > y ? x + 0.4f * y : y + 0.4f * x; }

static int hp_in(const hunt_t *g, float x, float y, float r)     /* in a rock, or off the chart */
{
    if (x < r || y < r || x > HP_W - r || y > HP_H - r) return 1;
    for (int i = 0; i < g->rocks; i++) {
        float dx = x - g->rx[i], dy = y - g->ry[i], d = g->rr[i] + r;
        if (dx * dx + dy * dy < d * d) return 1;
    }
    return 0;
}

static float hp_u(hunt_t *g) { return 0.5f + 0.5f * u_rand(&g->rnd); }      /* 0 .. 1 */

static void hp_new(hunt_t *g, int cpu0, int cpu1, int level, int hulls, int dusk, uint32_t rnd)
{
    float y;
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->dusk = (uint8_t)dusk;
    g->st = HK_READY;
    g->t = 2.0f;
    g->clock = g->blip = 0.0f;
    g->win = g->nb = 0;
    for (int i = 0; i < HP_BUB; i++) g->b[i].t = 0.0f;
    y = 40.0f + 128.0f * hp_u(g);
    g->rocks = 1;                                        /* one in the middle, the others in pairs, turned half round: a fair chart */
    g->rx[0] = HP_W * 0.5f;
    g->ry[0] = HP_H * 0.5f;
    g->rr[0] = 9.0f + 8.0f * hp_u(g);
    for (int tries = 0; tries < 200 && g->rocks < HP_ROCKS; tries++) {
        float r = 7.0f + 11.0f * hp_u(g), x = 20.0f + 100.0f * hp_u(g), v = 18.0f + 172.0f * hp_u(g);
        int ok = hp_far(x - 24.0f, v - y) > r + 26.0f && hp_far(x - (HP_W - 24.0f), v - (HP_H - y)) > r + 26.0f && hp_far(2.0f * x - HP_W, 2.0f * v - HP_H) > 2.0f * r + 18.0f;
        for (int i = 0; i < g->rocks && ok; i++) ok = hp_far(x - g->rx[i], v - g->ry[i]) > r + g->rr[i] + 18.0f;
        if (!ok) continue;
        g->rx[g->rocks] = x; g->ry[g->rocks] = v; g->rr[g->rocks++] = r;
        g->rx[g->rocks] = HP_W - x; g->ry[g->rocks] = HP_H - v; g->rr[g->rocks++] = r;
    }
    for (int s = 0; s < 2; s++) {
        sub_t *p = &g->p[s];
        p->x = s ? HP_W - 24.0f : 24.0f;
        p->y = s ? HP_H - y : y;
        p->a = p->want = s ? 270.0f : 90.0f;
        p->show = 3.2f;
        p->ping = 1.0f;
        p->load = p->safe = p->puff = p->bump = p->ring = p->slip = p->roam = 0.0f;
        p->think = 0.1f + 0.1f * (float)s;
        p->kx = HP_W - p->x;
        p->ky = HP_H - p->y;
        p->kdx = p->kdy = 0.0f;
        p->age = 0.0f;
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->hull = (uint8_t)hulls;
        p->engine = p->trig = p->call = p->shot = p->found = p->dash = 0;
        p->trigwas = p->callwas = 1;
    }
}

static void hp_turn(hunt_t *g, int s, float d) { if (g->st == HK_HUNT) g->p[s].want += d; }

static void hp_seen(hunt_t *g, int s, float how)         /* sub s is given away: everybody sees where it is */
{
    sub_t *p = &g->p[s], *o = &g->p[!s];
    float v = p->engine ? 36.0f : 11.0f;
    if (p->show < how) p->show = how;
    o->kx = p->x;
    o->ky = p->y;
    o->kdx = dr_sin(p->a) * v;
    o->kdy = -dr_cos(p->a) * v;
    o->age = 0.0f;
}

static int hp_clear(const hunt_t *g, float x, float y, float tx, float ty, float r)
{
    float dx = tx - x, dy = ty - y;
    int n = (int)(hp_far(dx, dy) / 5.0f) + 1;
    for (int i = 1; i < n; i++) if (hp_in(g, x + dx * (float)i / (float)n, y + dy * (float)i / (float)n, r)) return 0;
    return 1;
}

static void hp_think(hunt_t *g, int s)   /* a computer captain: from what the screen has shown (k.., age), never the other sub itself */
{
    static const float LOOK[3] = {0.55f, 0.32f, 0.18f}, OFF[3] = {26.0f, 13.0f, 5.0f}, OLD[3] = {1.3f, 1.4f, 2.0f}, WAIT[3] = {4.2f, 3.2f, 2.0f};
    static const float SIDE[7] = {0.0f, 30.0f, -30.0f, 65.0f, -65.0f, 110.0f, -110.0f};
    sub_t *p = &g->p[s];
    float ex, ey, to, off, lead;
    p->call = p->trig = 0;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = LOOK[g->level] * (1.0f + 0.4f * u_rand(&g->rnd));
    p->slip = OFF[g->level] * u_rand(&g->rnd);
    lead = p->age + hp_far(p->kx - p->x, p->ky - p->y) / 130.0f;
    if (lead > 2.5f) lead = 2.5f;
    ex = p->kx;
    ey = p->ky;
    for (float q = 0.0f; q < lead && !hp_in(g, ex + p->kdx * 0.25f, ey + p->kdy * 0.25f, HP_R); q += 0.25f) {     /* on it went, but not through a rock */
        ex += p->kdx * 0.25f;
        ey += p->kdy * 0.25f;
    }
    p->engine = 0;
    if (p->load <= 0.0f && p->age < OLD[g->level] && hp_clear(g, p->x, p->y, ex, ey, 1.0f)) {     /* seen just now: a shot */
        to = dr_face(ex - p->x, ey - p->y) + p->slip;
        off = to - p->a;
        while (off > 180.0f) off -= 360.0f;
        while (off < -180.0f) off += 360.0f;
        p->want = p->a + off;
        if (u_abs(off) < 7.0f) { p->trig = 1; p->trigwas = 0; p->dash = 4; }
        return;
    }
    if (p->ping <= 0.0f && p->load <= 0.4f && p->age > WAIT[g->level]) {
        p->call = 1;
        p->callwas = 0;
        return;
    }
    if (p->show > 0.0f && g->level) p->dash = 3;         /* given away: off, somewhere else */
    if ((p->roam -= p->think) <= 0.0f || p->dash == 3) {
        p->roam = 2.2f + 0.8f * u_rand(&g->rnd);
        p->slip = p->dash ? 90.0f * (u_rand(&g->rnd) > 0.0f ? 1.0f : -1.0f) : 40.0f * u_rand(&g->rnd);
        to = dr_face(ex - p->x, ey - p->y) + p->slip;
        if (!hp_clear(g, p->x, p->y, ex, ey, 1.0f)) { to += u_rand(&g->rnd) > 0.0f ? 60.0f : -60.0f; p->dash = p->dash ? p->dash : 5; }   /* a rock between: round it */
        else if (hp_far(ex - p->x, ey - p->y) < 50.0f) to += 100.0f;
    } else to = p->want;
    if (p->dash) { p->dash--; p->engine = 1; }
    else if (hp_far(ex - p->x, ey - p->y) > (g->level ? 120.0f : 90.0f)) p->engine = 1;
    for (int i = 0; i < 7; i++) {                        /* round the rocks */
        float a = to + SIDE[i];
        if (i == 6 || (!hp_in(g, p->x + dr_sin(a) * 14.0f, p->y - dr_cos(a) * 14.0f, HP_R) && !hp_in(g, p->x + dr_sin(a) * 27.0f, p->y - dr_cos(a) * 27.0f, HP_R))) { to = a; break; }
    }
    off = to - p->a;
    while (off > 180.0f) off -= 360.0f;
    while (off < -180.0f) off += 360.0f;
    p->want = p->a + off;
}

static uint32_t hp_step(hunt_t *g)
{
    uint32_t ev = 0;
    if (g->st == HK_OVER) return 0;
    if (g->st == HK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = HK_HUNT;
        return HUV_GO;
    }
    g->clock += STEP;
    if (g->dusk || g->clock > 90.0f) {                   /* DUSK, and anywhere a hunt that goes on: a glimpse of both now and then */
        g->blip += STEP;
        if (g->blip > (g->clock > 90.0f ? 2.5f : 5.0f)) {
            g->blip = 0.0f;
            hp_seen(g, 0, 0.5f);
            hp_seen(g, 1, 0.5f);
            ev |= HUV_BLIP;
        }
    }
    for (int i = 0; i < HP_BUB; i++) if (g->b[i].t > 0.0f) g->b[i].t -= STEP;
    for (int s = 0; s < 2; s++) {
        sub_t *p = &g->p[s], *o = &g->p[!s];
        float v, nx, ny;
        p->age += STEP;
        if (p->cpu) hp_think(g, s);
        p->a += u_clamp(p->want - p->a, -0.9f, 0.9f);    /* 225 degrees a second at most */
        if (p->a == p->want) {
            while (p->a >= 360.0f) p->a -= 360.0f;
            while (p->a < 0.0f) p->a += 360.0f;
            p->want = p->a;
        }
        if (p->show > 0.0f) p->show -= STEP;
        if (p->safe > 0.0f) p->safe -= STEP;
        if (p->bump > 0.0f) p->bump -= STEP;
        if (p->ping > 0.0f) p->ping -= STEP;
        if (p->load > 0.0f && !p->shot && (p->load -= STEP) <= 0.0f) ev |= HUV_LOADED;
        v = p->engine ? 36.0f : 11.0f;
        nx = p->x + dr_sin(p->a) * v * STEP;
        ny = p->y - dr_cos(p->a) * v * STEP;
        if (hp_in(g, nx, ny, HP_R)) {                    /* along a rock it slides; with the engine on, it is heard */
            if (p->engine && p->bump <= 0.0f) { p->bump = 1.0f; hp_seen(g, s, 0.6f); ev |= HUV_BUMP; }
            if (!hp_in(g, nx, p->y, HP_R)) p->x = nx;
            else if (!hp_in(g, p->x, ny, HP_R)) p->y = ny;
            else {                                       /* a round one: a little to the side */
                float k = 0.7f * v * STEP, a = p->a + 80.0f, b = p->a - 80.0f;
                if (!hp_in(g, p->x + dr_sin(a) * k, p->y - dr_cos(a) * k, HP_R)) { p->x += dr_sin(a) * k; p->y -= dr_cos(a) * k; }
                else if (!hp_in(g, p->x + dr_sin(b) * k, p->y - dr_cos(b) * k, HP_R)) { p->x += dr_sin(b) * k; p->y -= dr_cos(b) * k; }
            }
        } else { p->x = nx; p->y = ny; }
        if (p->engine && (p->puff -= STEP) <= 0.0f) {    /* its bubbles */
            puff_t *b = &g->b[g->nb++ % HP_BUB];
            p->puff = 0.35f;
            b->x = p->x - dr_sin(p->a) * 8.0f;
            b->y = p->y + dr_cos(p->a) * 8.0f;
            b->t = 1.0f;
            b->by = (uint8_t)s;
            o->kx = b->x; o->ky = b->y; o->kdx = dr_sin(p->a) * 36.0f; o->kdy = -dr_cos(p->a) * 36.0f;
            o->age = o->age < 0.6f ? o->age : 0.6f;
        }
        if (p->call && !p->callwas && p->ping <= 0.0f) {
            p->ping = HP_PING;
            p->ring = 1.0f;
            p->rx = p->x;
            p->ry = p->y;
            p->found = 0;
            hp_seen(g, s, HP_SHOW);
            ev |= HUV_PING;
        }
        p->callwas = p->call;
        if (p->ring > 0.0f) {
            float dx = o->x - p->rx, dy = o->y - p->ry;
            p->ring += 150.0f * STEP;
            if (!p->found && dx * dx + dy * dy < p->ring * p->ring) { p->found = 1; hp_seen(g, !s, HP_SHOW); ev |= HUV_FOUND; }
            if (p->ring > HP_REACH) p->ring = 0.0f;
        }
        if (p->trig && !p->trigwas && p->load <= 0.0f && !p->shot) {
            p->shot = 1;
            p->load = HP_LOAD;
            p->hdx = dr_sin(p->a);
            p->hdy = -dr_cos(p->a);
            p->hx = p->x + p->hdx * 7.0f;
            p->hy = p->y + p->hdy * 7.0f;
            hp_seen(g, s, 0.6f);
            ev |= HUV_FIRE;
        }
        p->trigwas = p->trig;
    }
    for (int s = 0; s < 2; s++) {
        sub_t *p = &g->p[s], *o = &g->p[!s];
        if (!p->shot) continue;
        p->hx += p->hdx * 130.0f * STEP;
        p->hy += p->hdy * 130.0f * STEP;
        if (o->safe <= 0.0f && hp_far(o->x - p->hx, o->y - p->hy) < 9.0f) {
            p->shot = 0;
            o->hull--;
            o->safe = 2.0f;
            hp_seen(g, !s, HP_SHOW);
            ev |= HUV_HIT;
        } else if (hp_in(g, p->hx, p->hy, 0.0f)) { p->shot = 0; ev |= HUV_ROCK; }
    }
    if (!g->p[0].hull || !g->p[1].hull) {
        g->win = (uint8_t)(!g->p[0].hull && !g->p[1].hull ? 3 : g->p[0].hull ? 1 : 2);   /* 3: both at once */
        g->st = HK_OVER;
        ev |= HUV_END;
    }
    return ev;
}
