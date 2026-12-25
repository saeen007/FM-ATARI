/* SPDX-License-Identifier: GPL-3.0-or-later
 * TOW: the rules. A helicopter with a rope: fetch the load, fly it over sea, town, canyon and railway, and set it down
 * where it is wanted - on a roof, a ship, a moving train. The knob tilts the helicopter, one key lifts it (it sinks by
 * itself), the other lets go of the load. Hit hard, a load breaks. The most money when the time is up wins.
 * Units: pixels, seconds, degrees; y down. The land is a height for every column; the ship and the train are parts of it that move. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos */

#define TW_T 12                          /* a column of the land, and the step of its height */
#define TW_COLS 92
#define TW_W 1104.0f
#define TW_H 288.0f
#define TW_SEA 264.0f                    /* the water */
#define TW_G 160.0f
#define TW_FAST 84.0f                    /* full tilt */
#define TW_LEAN 6                        /* clicks of the knob to full tilt */
#define TW_BANG 46.0f                    /* the helicopter: faster than this into something and it is over */
#define TW_SOFT 27.0f                    /* set down softer than this: a tip */
#define TW_PADS 9
enum { TWK_READY, TWK_FLY, TWK_OVER };
enum { TWL_CRATE, TWL_CAKE, TWL_PIANO };
enum { TWV_GO = 1, TWV_HOOK = 2, TWV_DROP = 4, TWV_PAID = 8, TWV_TIP = 16, TWV_BREAK = 32, TWV_CRASH = 64, TWV_END = 128, TWV_LAST = 256, TWV_SPLASH = 512, TWV_THUD = 1024 };

typedef struct { int16_t x0, x1; const char *name; } pad_t;        /* columns' edges, in pixels; 7: the ship, 8: the train */
typedef struct {
    float x, y, vx, vy;                                          /* the helicopter */
    float lx, ly, lvx, lvy;                                      /* the end of the rope: the hook, or the middle of the load on it */
    float cx, cy, cvx, cvy;                                      /* the load when it is not on the rope */
    float down, wait, off, bump, slow;                           /* down: crashed, for so long yet; wait: until the next load; off: the hook won't catch yet; bump: how hard it last touched */
    float bx, by;                                                /* where the last thing happened (for the picture) */
    int lean, money, jobs, broken, last;
    uint8_t cpu, lift, drop, was, hooked, out, rest, face, load, from, to, n;     /* out: there is a load */
    uint32_t rnd;
} heli_t;
typedef struct {
    heli_t p[2];
    float t, time, clock, rope, wind, sx, sy, svx, tx, tvx, stop;   /* the ship's middle and deck, the train's left end */
    uint8_t st, two, level;
    uint32_t rnd;
} tow_t;

/* heights in steps, a letter each (a: 0). Kinds are the drawing's business, by column. */
static const char TW_LAND[TW_COLS + 1] =
    "gecccccccccccceeeecchhhhcllllcffffccjjjjceghnnnddddddooohhhhhmmjfdccccccccccccccccccccffffkk";
static const pad_t TW_PAD[TW_PADS] = {
    {168, 216, "THE PIER"}, {240, 288, "A ROOF"}, {360, 408, "A ROOF"}, {432, 480, "A ROOF"}, {564, 636, "THE CANYON"}, {672, 732, "THE LEDGE"}, {1032, 1080, "THE STATION"},
    {0, 0, "THE SHIP"}, {0, 0, "THE TRAIN"}};
static const float TW_HEAVY[3] = {0.14f, 0.07f, 0.28f}, TW_WEAK[3] = {92.0f, 64.0f, 76.0f};    /* breaks when it hits harder */

static int tw_sea(float x) { return x >= 24.0f && x < 168.0f; }

static float tw_land(float x)
{
    int c = (int)u_clamp(x, 0.0f, TW_W - 1.0f) / TW_T;
    return TW_H - (float)((TW_LAND[c] - 'a') * TW_T);
}

/* what is under x: how high, how fast it goes sideways; kind: 0 land, 1 water, 2 ship, 3 train */
static float tw_top(const tow_t *g, float x, float *v, int *kind)
{
    float y = tw_land(x), s = x - g->sx;
    *v = 0.0f;
    *kind = tw_sea(x);
    if (s > -46.0f && s < 46.0f) { *v = g->svx; *kind = 2; return s < -26.0f ? g->sy - 20.0f : g->sy; }         /* the bridge is at its left */
    s = x - g->tx;
    if (s >= 0.0f && s < 88.0f) { *v = g->tvx; *kind = 3; return s < 28.0f ? y - 24.0f : y - 12.0f; }           /* the engine, then the wagon */
    return y;
}

static void tw_pad(const tow_t *g, int i, float *x0, float *x1)
{
    if (i == 7) { *x0 = g->sx - 24.0f; *x1 = g->sx + 44.0f; }
    else if (i == 8) { *x0 = g->tx + 30.0f; *x1 = g->tx + 88.0f; }
    else { *x0 = TW_PAD[i].x0; *x1 = TW_PAD[i].x1; }
}

static float tw_len(float x, float y)
{
    float a = u_abs(x), b = u_abs(y), v = a > b ? a + 0.4f * b : b + 0.4f * a, s = x * x + y * y;
    if (v < 0.01f) return 0.01f;
    v = 0.5f * (v + s / v);
    return 0.5f * (v + s / v);
}

static void tw_job(tow_t *g, heli_t *p)  /* the next load: not far off, and to somewhere else. Both get the same ones */
{
    float x0, x1, a, b;
    int best = 0;
    for (int i = 0; i < 60; i++) {
        best = (int)(u_next(&p->rnd) % 7u);
        tw_pad(g, best, &x0, &x1);
        a = u_abs((x0 + x1) * 0.5f - (float)p->last);
        if (a > 40.0f && a < 330.0f) break;
    }
    p->from = (uint8_t)best;
    tw_pad(g, best, &x0, &x1);
    p->cx = a = (x0 + x1) * 0.5f;
    for (int i = 0; i < 60; i++) {
        p->to = (uint8_t)(u_next(&p->rnd) % TW_PADS);
        b = p->to == 7 ? 100.0f : p->to == 8 ? 910.0f : (float)(TW_PAD[p->to].x0 + TW_PAD[p->to].x1) * 0.5f;
        if (p->to != p->from && u_abs(a - b) > 90.0f && u_abs(a - b) < 480.0f && (p->n || p->to < 4)) break;       /* the first one is easy */
    }
    p->last = p->to == 7 ? 100 : p->to == 8 ? 910 : (TW_PAD[p->to].x0 + TW_PAD[p->to].x1) / 2;
    p->load = (uint8_t)(p->n ? u_next(&p->rnd) % 3u : TWL_CRATE);
    p->n++;
    p->cy = tw_land(p->cx) - 6.0f;
    p->cvx = p->cvy = p->bump = 0.0f;
    p->out = p->rest = 1;
    p->hooked = 0;
}

static void tw_new(tow_t *g, int two, int cpu0, int cpu1, int level, float secs, float rope, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->st = TWK_READY;
    g->t = 2.4f;
    g->time = secs;
    g->clock = 0.0f;
    g->rope = rope;
    g->two = (uint8_t)two;
    g->level = (uint8_t)level;
    g->wind = 0.0f;
    g->sx = 90.0f; g->sy = TW_SEA - 14.0f; g->svx = 6.0f;
    g->tx = 830.0f; g->tvx = 20.0f; g->stop = 0.0f;
    for (int s = 0; s < 2; s++) {
        heli_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->x = 324.0f + 30.0f * (float)s;
        p->y = 90.0f;
        p->vx = p->vy = p->lvx = p->lvy = 0.0f;
        p->lx = p->x;
        p->ly = p->y + rope;
        p->down = p->wait = p->off = p->bump = p->slow = 0.0f;
        p->bx = p->by = 0.0f;
        p->lean = p->money = p->jobs = p->broken = 0;
        p->last = 300;
        p->lift = p->drop = p->was = p->n = 0;
        p->face = (uint8_t)!s;
        p->rnd = g->rnd;
        tw_job(g, p);
    }
}

static void tw_tilt(tow_t *g, int s, int d)
{
    heli_t *p = &g->p[s];
    if (g->st != TWK_FLY || p->down > 0.0f) return;
    p->lean += d;
    if (p->lean > TW_LEAN) p->lean = TW_LEAN;
    if (p->lean < -TW_LEAN) p->lean = -TW_LEAN;
}

static uint32_t tw_gone(heli_t *p, float x, float y, int sea)   /* the load is lost */
{
    p->hooked = p->out = p->rest = 0;
    p->broken++;
    p->wait = 1.4f;
    p->off = 0.5f;
    p->bx = x;
    p->by = y;
    return TWV_BREAK | (sea ? TWV_SPLASH : 0u);
}

/* a box (half: its half size) against the land: moves it out, stops it, and gives how hard it hit; *on: it stands on something */
static float tw_hit(const tow_t *g, float ox_, float *x, float *y, float *vx, float *vy, float half, int *on, int *sea)
{
    float hard = 0.0f, v, vb, a, b;
    int k, kb;
    *on = *sea = 0;
    if (*x < 14.0f) { *x = 14.0f; if (*vx < 0.0f) *vx = 0.0f; }
    if (*x > TW_W - 14.0f) { *x = TW_W - 14.0f; if (*vx > 0.0f) *vx = 0.0f; }
    a = tw_top(g, *x - half + 1.0f, &v, &k);
    b = tw_top(g, *x + half - 1.0f, &vb, &kb);
    if (*y + half > a + 6.0f || *y + half > b + 6.0f) {          /* deep in it: from the side */
        float w = *y + half > a + 6.0f && !(*y + half > b + 6.0f && *vx > 0.0f) ? v : vb;
        hard = u_abs(*vx - w);
        *x = ox_ + w * STEP + (*y + half > a + 6.0f && *y + half > b + 6.0f ? 0.0f : *y + half > a + 6.0f ? 0.3f : -0.3f);
        *vx = w - 0.25f * (*vx - w);
        a = tw_top(g, *x - half + 1.0f, &v, &k);
        b = tw_top(g, *x + half - 1.0f, &vb, &kb);
        if (*y + half > a + 9.0f && *y + half > b + 9.0f) *y -= 1.0f;          /* (never shut in) */
    }
    if (b < a) { a = b; v = vb; k = kb; }
    if (*y + half >= a && *y + half <= a + 6.0f) {
        if (*vy > hard) hard = *vy;
        *y = a - half;
        *on = 1;
        *sea = k == 1;
        if (*vy > 0.0f) *vy = *vy > 60.0f ? -0.2f * *vy : 0.0f;
        *vx += (v - *vx) * u_clamp(9.0f * STEP, 0.0f, 1.0f);
    }
    return hard;
}

static void tw_pilot(tow_t *g, heli_t *p)        /* the FM-1 flies: high enough for what is ahead, over the place, then down */
{
    static const float QUICK[3] = {30.0f, 56.0f, 84.0f}, SINK[3] = {13.0f, 20.0f, 24.0f};
    float hang = g->rope + (p->hooked ? 6.0f : 0.0f), x0, x1, gx, gy, gv = 0.0f, v, want, dx, tol = 9.0f, vmax = QUICK[g->level], safe = 400.0f, dir, yto, vy;
    int k, lean;
    p->drop = 0;
    if (p->hooked) { tw_pad(g, p->to, &x0, &x1); gx = (x0 + x1) * 0.5f; gy = tw_top(g, gx, &gv, &k) + 1.0f; tol = 16.0f; }
    else if (p->out) { gx = p->cx; gy = p->cy - 6.0f; gv = p->cvx; }
    else { gx = p->x; gy = 150.0f; }
    safe = gy - hang - 14.0f;
    dx = gx - p->x;
    dir = dx < 0.0f ? -1.0f : 1.0f;
    for (float d = -14.0f; d < 130.0f && d < u_abs(dx) + 12.0f; d += 6.0f) {     /* the land on the way */
        float need = tw_top(g, p->x + dir * d, &v, &k) - hang - 14.0f;
        if (u_abs(dx) < 16.0f && u_abs(p->x + dir * d - gx) < 24.0f) continue;
        if (need < safe) safe = need;
        if (d > 6.0f && p->y > need + 4.0f) { v = u_clamp((d - 20.0f) / ((p->y - need) / 38.0f + 0.3f), 0.0f, 90.0f); if (v < vmax) vmax = v; }
    }
    want = gv + u_clamp(dx * (gv != 0.0f ? 1.5f : 1.0f), -vmax, vmax);
    want += 0.9f * (p->lx - p->x) * (u_abs(dx) < 70.0f ? 1.0f : 0.4f);           /* after the load: that stills its swing */
    want -= g->wind * 0.6f;
    lean = (int)(want / TW_FAST * (float)TW_LEAN + (want > 0.0f ? 0.5f : -0.5f));
    if (lean > TW_LEAN) lean = TW_LEAN;
    if (lean < -TW_LEAN) lean = -TW_LEAN;
    p->slow -= STEP;
    if (lean != p->lean && p->slow <= 0.0f) { p->lean += lean > p->lean ? 1 : -1; p->slow = 0.05f; }
    yto = safe - 3.0f;
    if (p->out && u_abs(dx) < tol && u_abs(p->lx - gx) < tol && u_abs(p->vx - gv) < 16.0f) yto = gy - hang + 3.0f;
    else if (p->out && u_abs(dx) < tol + 4.0f && p->y > safe && p->y < gy - hang + 6.0f) yto = p->y;             /* on its way down: wait a moment */
    if (yto < 24.0f) yto = 24.0f;
    vy = u_clamp((yto - p->y) * 1.6f, g->level ? -60.0f : -26.0f, g->level == 2 && gy - hang - p->y > 24.0f ? 60.0f : SINK[g->level]);
    p->lift = p->vy > vy;
    if (p->hooked && p->rest && u_abs(p->lx - gx) < 24.0f) p->drop = 1;
}

static uint32_t tw_move(tow_t *g, int s)
{
    heli_t *p = &g->p[s];
    uint32_t ev = 0;
    float heavy = p->hooked ? TW_HEAVY[p->load] : 0.0f, ox_, dx, dy, d, hard, half;
    int on, sea;
    if (p->wait > 0.0f && (p->wait -= STEP) <= 0.0f) tw_job(g, p);
    if (p->off > 0.0f) p->off -= STEP;
    if (p->out && !p->hooked) {                                  /* the load by itself */
        ox_ = p->cx;
        p->cvy += TW_G * STEP;
        p->cx += p->cvx * STEP;
        p->cy += p->cvy * STEP;
        hard = tw_hit(g, ox_, &p->cx, &p->cy, &p->cvx, &p->cvy, 6.0f, &on, &sea);
        if (hard > 12.0f) p->bump = hard;
        if (hard > TW_WEAK[p->load] || (on && sea)) return ev | tw_gone(p, p->cx, p->cy, sea);
        if (hard > 25.0f) ev |= TWV_THUD;
        p->rest = (uint8_t)on;
        if (on && p->cvy == 0.0f) {
            float x0, x1;
            tw_pad(g, p->to, &x0, &x1);
            if (p->cx > x0 && p->cx < x1 && p->cy < TW_SEA) {     /* there it is wanted */
                p->money += 100 + (p->to > 6 ? 50 : 0);
                ev |= TWV_PAID;
                if (p->bump < TW_SOFT) { p->money += 50; ev |= TWV_TIP; }
                p->jobs++;
                p->out = 0;
                p->wait = 0.9f;
                p->bx = p->cx;
                p->by = p->cy;
            }
        }
    }
    if (p->down > 0.0f) {                                        /* crashed: a new one comes, from above */
        if ((p->down -= STEP) > 0.0f) return ev;
        p->y = 26.0f;
        p->vx = p->vy = p->lvx = p->lvy = 0.0f;
        p->lx = p->x;
        p->ly = p->y + g->rope;
        p->lean = 0;
        p->was = 1;
    }
    if (p->cpu) tw_pilot(g, p);
    if (p->drop && !p->was && p->hooked) {                       /* let go */
        p->hooked = 0;
        p->off = 0.7f;
        p->cx = p->lx; p->cy = p->ly; p->cvx = p->lvx; p->cvy = p->lvy;
        if (!p->rest) p->bump = 0.0f;
        p->ly -= 6.0f;
        ev |= TWV_DROP;
    }
    p->was = p->drop;
    if (p->lean) p->face = p->lean > 0;
    ox_ = p->x;                                                  /* the helicopter */
    p->vx += (((float)p->lean / (float)TW_LEAN) * TW_FAST + g->wind * 0.6f - p->vx) * 1.7f * STEP;
    p->vy += ((p->lift ? -58.0f * (1.0f - heavy) : 40.0f * (1.0f + heavy)) - p->vy) * 2.6f * STEP;
    dx = p->lx - p->x;
    p->vx += heavy * TW_G * u_clamp(dx / g->rope, -1.0f, 1.0f) * STEP;
    p->x += p->vx * STEP;
    p->y += p->vy * STEP;
    if (p->y < 14.0f) { p->y = 14.0f; if (p->vy < 0.0f) p->vy = 0.0f; }
    hard = tw_hit(g, ox_, &p->x, &p->y, &p->vx, &p->vy, 8.0f, &on, &sea);
    if (hard > TW_BANG || (on && sea)) {
        p->down = 2.2f;
        p->bx = p->x;
        p->by = p->y;
        if (p->hooked) { p->hooked = 0; p->cx = p->lx; p->cy = p->ly; p->cvx = p->lvx; p->cvy = p->lvy; p->bump = 0.0f; }
        return ev | TWV_CRASH;
    }
    half = p->hooked ? 6.0f : 2.0f;                              /* the end of the rope */
    ox_ = p->lx;
    p->lvy += TW_G * STEP;
    p->lvx += (g->wind * 1.4f - p->lvx * 0.55f) * STEP;
    p->lvy -= p->lvy * 0.55f * STEP;
    p->lx += p->lvx * STEP;
    p->ly += p->lvy * STEP;
    dx = p->lx - p->x;
    dy = p->ly - p->y;
    d = tw_len(dx, dy);
    if (d > g->rope) {
        float out;
        dx /= d; dy /= d;
        p->lx = p->x + dx * g->rope;
        p->ly = p->y + dy * g->rope;
        out = (p->lvx - p->vx) * dx + (p->lvy - p->vy) * dy;
        if (out > 0.0f) { p->lvx -= out * dx; p->lvy -= out * dy; }
    }
    hard = tw_hit(g, ox_, &p->lx, &p->ly, &p->lvx, &p->lvy, half, &on, &sea);
    if (p->hooked) {
        if (hard > 12.0f) p->bump = hard;
        if (hard > TW_WEAK[p->load] || (on && sea)) return ev | tw_gone(p, p->lx, p->ly, sea);
        if (hard > 25.0f) ev |= TWV_THUD;
        if (!on && p->rest) p->bump = 0.0f;                      /* up again */
        p->rest = (uint8_t)on;
    }
    dx = p->lx - p->x;                                           /* its end is caught on something: the helicopter is held */
    dy = p->ly - p->y;
    d = tw_len(dx, dy);
    if (d > g->rope + 0.5f) {
        float pull = (d - g->rope) * 0.15f, out;              /* (gently: a load just caught may be a little far) */
        dx /= d; dy /= d;
        out = p->vx * dx + p->vy * dy;
        if (out < 0.0f) { p->vx -= out * dx; p->vy -= out * dy; }
        p->x += dx * pull;
        p->y += dy * pull;
    }
    if (!p->hooked && p->out && p->off <= 0.0f) {                /* the hook finds it */
        dx = p->cx - p->lx;
        dy = p->ly - p->cy;
        if (u_abs(dx) < 10.0f && dy > -15.0f && dy < 8.0f) {     /* (kindly) */
            p->hooked = 1;
            p->rest = 1;
            p->bump = 0.0f;
            p->lx = p->cx; p->ly = p->cy; p->lvx = p->cvx; p->lvy = 0.0f;
            ev |= TWV_HOOK;
        }
    }
    return ev;
}

static uint32_t tw_step(tow_t *g, uint32_t by[2])
{
    float a;
    by[0] = by[1] = 0;
    if (g->st == TWK_OVER) return 0;
    g->clock += STEP;                                            /* the ship goes to and fro, up and down; the train waits at each end */
    if (g->sx > 118.0f) g->svx = -6.0f;
    if (g->sx < 76.0f) g->svx = 6.0f;
    g->sx += g->svx * STEP;
    a = g->clock * 80.0f;
    while (a >= 360.0f) a -= 360.0f;
    g->sy = TW_SEA - 14.0f + 2.5f * dr_sin(a);
    if (g->stop > 0.0f) { if ((g->stop -= STEP) <= 0.0f) g->tvx = g->tx > 850.0f ? -20.0f - 4.0f * (float)g->level : 20.0f + 4.0f * (float)g->level; }
    else if ((g->tvx > 0.0f && g->tx > 938.0f) || (g->tvx < 0.0f && g->tx < 800.0f)) { g->tvx = 0.0f; g->stop = 3.0f; }
    g->tx += g->tvx * STEP;
    if (g->level == 2) {                                         /* hard: gusts */
        a = g->clock * 23.0f;
        while (a >= 360.0f) a -= 360.0f;
        g->wind = 13.0f * dr_sin(a);
    }
    if (g->st == TWK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = TWK_FLY;
        return TWV_GO;
    }
    if ((g->time -= STEP) <= 0.0f) { g->time = 0.0f; g->st = TWK_OVER; return TWV_END; }
    by[0] = tw_move(g, 0);
    if (g->two) by[1] = tw_move(g, 1);
    return g->time <= 10.0f && g->time + STEP > 10.0f ? TWV_LAST : 0u;
}
