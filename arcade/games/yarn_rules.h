/* SPDX-License-Identifier: GPL-3.0-or-later
 * YARN: the rules. Balls of wool bounce about a room, and one or two cats throw knitting needles up at them. A ball that
 * is hit comes apart into two of the next size down. The smallest are not for needles: a cat catches them, and one left
 * alone for seven seconds winds itself up a size again. A bigger ball that lands on a cat costs one of the lives they share.
 * Units: pixels in the room, seconds. */
#pragma once
#include "../util.h"

#define YN_W 240.0f
#define YN_FLOOR 194.0f
#define YN_BALLS 28
#define YN_NEEDLES 4
#define YN_FALL 260.0f
#define YN_WIND 7.0f                     /* a smallest ball, until it is a size bigger */
#define YN_SHELVES 3
enum { YK_READY, YK_PLAY, YK_CLEAR, YK_OVER };
enum { YNV_THROW = 1, YNV_SPLIT = 2, YNV_CATCH = 4, YNV_OUCH = 8, YNV_WOUND = 16, YNV_CLEAR = 32, YNV_STAGE = 64, YNV_END = 128, YNV_MOUSE = 256, YNV_SQUEAK = 512, YNV_JUMP = 1024, YNV_LIFE = 2048, YNV_HURRY = 4096 };

static const float YN_R[5] = {0.0f, 6.0f, 10.0f, 15.0f, 21.0f};          /* by size 1..4: how big, how fast off the floor, how fast along */
static const float YN_UP[5] = {0.0f, 144.0f, 201.0f, 237.0f, 258.0f};
static const float YN_ALONG[5] = {0.0f, 36.0f, 32.0f, 28.0f, 24.0f};

typedef struct { float x, y, vx, vy, t; uint8_t size, ink; } wool_t;     /* size 0: none; t: how old */
typedef struct { float x, y; uint8_t on, by; } needle_t;
typedef struct { float x, y, w; } shelf_t;
typedef struct {
    float x, want, y, vy, safe, gap, think, lean;                        /* y: over the floor; lean: which way it runs */
    uint32_t points;
    uint8_t cpu, in, toss, tosswas, jump, jumpwas, caught;
} puss_t;
typedef struct {
    puss_t p[2];
    wool_t b[YN_BALLS];
    needle_t n[YN_NEEDLES];
    shelf_t shelf[YN_SHELVES];
    float t, clock, mouse, mx, mv, px, py;       /* mouse: until the next; mx, mv: where one runs, 0: none; px, py: the last thing worth points */
    uint32_t points;
    uint16_t stage;
    uint8_t st, level, lives, shelves, worth, hurry;      /* hurry: after a minute the balls get faster, every 15 seconds */
    uint32_t rnd;
} room_t;

static float yn_u(room_t *g) { return 0.5f + 0.5f * u_rand(&g->rnd); }

static wool_t *yn_ball(room_t *g, int size, float x, float y, float dir, int ink)
{
    float quick = (0.85f + 0.15f * (float)g->level) * (1.0f + 0.03f * (float)(g->stage > 20 ? 19 : g->stage - 1)) * (1.0f + 0.15f * (float)g->hurry);
    for (int i = 0; i < YN_BALLS; i++) {
        wool_t *b = &g->b[i];
        if (b->size) continue;
        b->size = (uint8_t)size;
        b->ink = (uint8_t)ink;
        b->x = u_clamp(x, YN_R[size], YN_W - YN_R[size]);
        b->y = y;
        b->vx = dir * YN_ALONG[size] * quick;
        b->vy = 0.0f;
        b->t = 0.0f;
        return b;
    }
    return 0;
}

static void yn_stage(room_t *g)
{
    static const uint8_t SET[10][4] = {{3}, {2, 2}, {3, 2}, {3, 3}, {4}, {3, 2, 2}, {4, 2}, {3, 3, 2}, {4, 3}, {3, 3, 3}};       /* the balls of each stage */
    static const shelf_t SH[6][YN_SHELVES] = {{{0, 0, 0}}, {{84, 122, 72}}, {{0, 112, 54}, {186, 112, 54}}, {{34, 138, 48}, {158, 106, 48}}, {{66, 106, 108}}, {{0, 132, 44}, {98, 106, 44}, {196, 132, 44}}};
    static const uint8_t ROOM[10] = {0, 1, 0, 2, 0, 3, 4, 1, 2, 5};
    int k = g->stage <= 10 ? g->stage - 1 : 5 + (g->stage - 11) % 5, side = g->stage & 1;
    g->shelves = g->hurry = 0;
    for (int i = 0; i < YN_SHELVES; i++) if (SH[ROOM[k]][i].w > 0.0f) g->shelf[g->shelves++] = SH[ROOM[k]][i];
    for (int i = 0; i < YN_BALLS; i++) g->b[i].size = 0;
    for (int i = 0; i < YN_NEEDLES; i++) g->n[i].on = 0;
    for (int i = 0; i < 4 && SET[k][i]; i++) {           /* from the sides, by turns, away from the cats */
        int left = (i + side) & 1;
        yn_ball(g, SET[k][i], left ? 30.0f + 10.0f * (float)i : 210.0f - 10.0f * (float)i, 46.0f + 8.0f * (float)i, left ? 1.0f : -1.0f, (g->stage + i * 2) % 6);
    }
    for (int s = 0; s < 2; s++) {
        puss_t *p = &g->p[s];
        p->x = p->want = !g->p[1].in ? 120.0f : s ? 142.0f : 98.0f;
        p->y = p->vy = p->gap = p->lean = 0.0f;
        p->safe = 1.0f;
        p->tosswas = p->jumpwas = 1;
    }
    g->clock = 0.0f;
    g->hurry = 0;
    g->mouse = 9.0f + 5.0f * yn_u(g);
    g->mv = 0.0f;
    g->st = YK_READY;
    g->t = 1.7f;
}

static void yn_new(room_t *g, int cpu, int two, int level, int stage, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->lives = 5;
    g->stage = (uint16_t)stage;
    g->points = 0;
    g->worth = 0;
    g->px = g->py = 0.0f;
    for (int s = 0; s < 2; s++) {
        puss_t *p = &g->p[s];
        p->cpu = (uint8_t)cpu;
        p->in = (uint8_t)(!s || two);
        p->points = 0;
        p->toss = p->jump = p->caught = 0;
        p->think = 0.05f * (float)s;
    }
    yn_stage(g);
}

static void yn_run(room_t *g, int s, float d)
{
    puss_t *p = &g->p[s];
    if (g->st != YK_PLAY) return;
    p->want = u_clamp(u_clamp(p->want + d, p->x - 60.0f, p->x + 60.0f), 9.0f, YN_W - 9.0f);
}

static void yn_fly(const room_t *g, wool_t *b, float dt) /* a ball goes on: walls, floor, shelves */
{
    float r = YN_R[b->size], was = b->y;
    b->vy += YN_FALL * dt;
    b->x += b->vx * dt;
    b->y += b->vy * dt;
    if (b->x < r && b->vx < 0.0f) { b->x = r; b->vx = -b->vx; }
    if (b->x > YN_W - r && b->vx > 0.0f) { b->x = YN_W - r; b->vx = -b->vx; }
    if (b->y > YN_FLOOR - r) { b->y = YN_FLOOR - r; b->vy = -YN_UP[b->size]; }
    if (b->y < r && b->vy < 0.0f) { b->y = r; b->vy = 0.0f; }
    for (int i = 0; i < g->shelves; i++) {
        const shelf_t *h = &g->shelf[i];
        if (b->x < h->x - r * 0.7f || b->x > h->x + h->w + r * 0.7f || b->y < h->y - r || b->y > h->y + 7.0f + r) continue;
        if (was <= h->y - r + 1.0f && b->vy > 0.0f) { b->y = h->y - r; b->vy = -YN_UP[b->size] * 0.72f; }        /* on top */
        else if (was >= h->y + 6.0f + r && b->vy < 0.0f) { b->y = h->y + 7.0f + r; b->vy = -b->vy * 0.5f; }     /* from under */
        else if (b->y > h->y - r * 0.6f && b->y < h->y + 7.0f + r * 0.6f) {                                     /* its end */
            int left = b->x < h->x + h->w * 0.5f;
            if (left ? b->vx > 0.0f : b->vx < 0.0f) b->vx = -b->vx;
        }
    }
}

static void yn_think(room_t *g, int s)   /* a cat that plays itself: where the balls will be, and from there where to run and when to throw */
{
    enum { AHEAD = 18 };
    static float wx[AHEAD][YN_BALLS], wy[AHEAD][YN_BALLS];
    puss_t *p = &g->p[s];
    const puss_t *o = &g->p[!s];
    float top = -1e9f, to = p->x;
    p->toss = p->jump = 0;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = 0.08f;
    for (int i = 0; i < YN_BALLS; i++) {
        wool_t b = g->b[i];
        for (int k = 0; b.size && k < AHEAD; k++) { yn_fly(g, &b, 0.03f); yn_fly(g, &b, 0.03f); wx[k][i] = b.x; wy[k][i] = b.y; }
    }
    for (int c = -6; c <= 6; c++) {
        float x = u_clamp(p->x + 14.0f * (float)c, 9.0f, YN_W - 9.0f), good = -0.02f * u_abs(x - p->x), pull = 0.0f;
        for (int i = 0; i < YN_BALLS; i++) {
            const wool_t *b = &g->b[i];
            float r = YN_R[b->size], d;
            int k;
            if (!b->size) continue;
            if (b->size > 1) {
                for (k = 0; k < AHEAD; k++) {            /* does it land on the cat on the way there, or there? */
                    float way = 8.4f * (float)(k + 1), cx = u_abs(x - p->x) < way ? x : p->x + (x > p->x ? way : -way), dx = wx[k][i] - cx, dy = wy[k][i] - (YN_FLOOR - 9.0f);
                    if (dx * dx + dy * dy < (r + 12.0f) * (r + 12.0f)) { good -= 60.0f - 2.0f * (float)k; break; }
                }
                k = (int)((YN_FLOOR - 18.0f - b->y) / 210.0f / 0.06f + u_abs(x - p->x) / 8.4f);
                if (k < 0) k = 0;
                if (k >= AHEAD) k = AHEAD - 1;
                d = 9.0f - 0.11f * u_abs(wx[k][i] - x);
            } else d = 12.0f + b->t - 0.14f * u_abs(wx[AHEAD / 2][i] - x);
            if (d > pull) pull = d;
        }
        if (g->mv != 0.0f && 7.0f - 0.1f * u_abs(g->mx - x) > pull) pull = 7.0f - 0.1f * u_abs(g->mx - x);
        good += pull;
        if (o->in) good -= u_abs(o->x - x) < 26.0f ? 3.0f : 0.0f;
        if (good > top) { top = good; to = x; }
    }
    p->want = to;
    for (int i = 0; i < YN_BALLS; i++) {                 /* a throw that will meet something */
        const wool_t *b = &g->b[i];
        int k = (int)((YN_FLOOR - 18.0f - b->y) / 210.0f / 0.06f);
        if (b->size < 2 || k < 0 || k >= AHEAD) continue;
        if (u_abs(wx[k][i] - p->x) < YN_R[b->size] * 0.8f) { p->toss = 1; p->tosswas = 0; }
    }
}

static void yn_worth(room_t *g, int s, int n, float x, float y)
{
    g->p[s].points += (uint32_t)n;
    g->points += (uint32_t)n;
    g->worth = (uint8_t)n;
    g->px = x;
    g->py = y;
}

static uint32_t yn_step(room_t *g)
{
    uint32_t ev = 0;
    int left = 0;
    if (g->st == YK_OVER) return 0;
    if (g->st == YK_READY) {
        if ((g->t -= STEP) <= 0.0f) g->st = YK_PLAY;
        return 0;
    }
    if (g->st == YK_CLEAR) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->stage++;
        yn_stage(g);
        return YNV_STAGE;
    }
    g->clock += STEP;
    if (g->hurry < 6 && g->clock > 60.0f + 15.0f * (float)g->hurry) {
        for (int i = 0; i < YN_BALLS; i++) g->b[i].vx *= (1.15f + 0.15f * (float)g->hurry) / (1.0f + 0.15f * (float)g->hurry);
        g->hurry++;
        ev |= YNV_HURRY;
    }
    for (int s = 0; s < 2; s++) {
        puss_t *p = &g->p[s];
        float d;
        if (!p->in) continue;
        if (p->cpu) yn_think(g, s);
        if (p->safe > 0.0f) p->safe -= STEP;
        if (p->gap > 0.0f) p->gap -= STEP;
        d = u_clamp(p->want - p->x, -140.0f * STEP, 140.0f * STEP);
        p->x += d;
        p->lean += ((d > 0.05f ? 1.0f : d < -0.05f ? -1.0f : 0.0f) - p->lean) * 0.08f;
        if (p->jump && !p->jumpwas && p->y <= 0.0f) { p->vy = 134.0f; ev |= YNV_JUMP; }
        p->jumpwas = p->jump;
        if (p->vy > 0.0f || p->y > 0.0f) {
            p->vy -= 330.0f * STEP;
            p->y += p->vy * STEP;
            if (p->y <= 0.0f) p->y = p->vy = 0.0f;
        }
        if (p->toss && !p->tosswas && p->gap <= 0.0f) {
            int mine = 0, at = -1;
            for (int i = 0; i < YN_NEEDLES; i++) { if (!g->n[i].on) at = i; else if (g->n[i].by == s) mine++; }
            if (mine < 2 && at >= 0) {
                g->n[at].on = 1;
                g->n[at].by = (uint8_t)s;
                g->n[at].x = p->x;
                g->n[at].y = YN_FLOOR - 18.0f - p->y;
                p->gap = 0.25f;
                ev |= YNV_THROW;
            }
        }
        p->tosswas = p->toss;
    }
    if (g->mv != 0.0f) {                                 /* a mouse, now and then, along the floor */
        g->mx += g->mv * STEP;
        if (g->mx < -10.0f || g->mx > YN_W + 10.0f) g->mv = 0.0f;
    } else if ((g->mouse -= STEP) <= 0.0f) {
        g->mv = yn_u(g) < 0.5f ? 66.0f : -66.0f;
        g->mx = g->mv > 0.0f ? -8.0f : YN_W + 8.0f;
        g->mouse = 13.0f + 6.0f * yn_u(g);
        ev |= YNV_MOUSE;
    }
    for (int s = 0; s < 2; s++)
        if (g->p[s].in && g->mv != 0.0f && g->p[s].y < 8.0f && u_abs(g->mx - g->p[s].x) < 11.0f) { yn_worth(g, s, 10, g->mx, YN_FLOOR - 16.0f); g->mv = 0.0f; ev |= YNV_SQUEAK; }
    for (int i = 0; i < YN_BALLS; i++) {
        wool_t *b = &g->b[i];
        float r = YN_R[b->size];
        if (!b->size) continue;
        yn_fly(g, b, STEP);
        b->t += STEP;
        if (b->size == 1 && b->t > YN_WIND) {            /* it winds itself up again */
            b->size = 2;
            b->t = 0.0f;
            b->vx *= YN_ALONG[2] / YN_ALONG[1];
            if (b->y > YN_FLOOR - YN_R[2]) b->y = YN_FLOOR - YN_R[2];
            ev |= YNV_WOUND;
            continue;
        }
        for (int s = 0; s < 2 && b->size; s++) {
            puss_t *p = &g->p[s];
            float dx = b->x - p->x, dy = b->y - (YN_FLOOR - 9.0f - p->y), k = b->size == 1 ? r + 10.0f : r + 6.0f;
            if (!p->in || dx * dx + dy * dy > k * k) continue;
            if (b->size == 1) {
                if (b->t < 0.25f) continue;
                b->size = 0;
                p->caught++;
                yn_worth(g, s, 5, b->x, b->y);
                ev |= YNV_CATCH;
            } else if (p->safe <= 0.0f) {
                p->safe = 2.6f;
                b->vx = (dx > 0.0f ? 1.0f : -1.0f) * u_abs(b->vx);
                ev |= YNV_OUCH;
                if (--g->lives == 0) { g->st = YK_OVER; return ev | YNV_END; }
            }
        }
    }
    for (int i = 0; i < YN_NEEDLES; i++) {
        needle_t *n = &g->n[i];
        if (!n->on) continue;
        n->y -= 210.0f * STEP;
        if (n->y < 4.0f) { n->on = 0; continue; }
        for (int k = 0; k < g->shelves; k++) if (n->x > g->shelf[k].x - 1.0f && n->x < g->shelf[k].x + g->shelf[k].w + 1.0f && n->y < g->shelf[k].y + 7.0f && n->y > g->shelf[k].y - 2.0f) n->on = 0;
        for (int k = 0; k < YN_BALLS && n->on; k++) {
            wool_t *b = &g->b[k], was;
            float dx = b->x - n->x, dy = b->y - n->y - 4.0f, r = YN_R[b->size] + 2.0f;
            if (b->size < 2 || dx * dx + dy * dy > r * r) continue;
            was = *b;
            b->size = 0;
            n->on = 0;
            yn_worth(g, n->by, 6 - was.size, was.x, was.y);      /* smaller is harder: 2, 3, 4 */
            for (int d = -1; d <= 1; d += 2) {
                wool_t *q = yn_ball(g, was.size - 1, was.x + 4.0f * (float)d, was.y, (float)d, was.ink);
                if (q) q->vy = -118.0f;
            }
            ev |= YNV_SPLIT;
        }
    }
    for (int i = 0; i < YN_BALLS; i++) left += g->b[i].size != 0;
    if (!left) {
        int more = g->clock < 50.0f ? (int)(50.0f - g->clock) : 0;       /* the quicker, the better */
        g->points += (uint32_t)more;
        g->worth = (uint8_t)more;
        if (g->stage % 5u == 0u && g->lives < 7) { g->lives++; ev |= YNV_LIFE; }
        g->st = YK_CLEAR;
        g->t = 2.0f;
        ev |= YNV_CLEAR;
    }
    return ev;
}
