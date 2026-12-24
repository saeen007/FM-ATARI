/* SPDX-License-Identifier: GPL-3.0-or-later
 * INK: the rules. Two beetles dipped in ink run over a sheet of paper and leave it their colour. A blot, thrown ahead,
 * covers more at once, also what the other has inked, and dazes a beetle it lands on. The most paper at the end wins.
 * Units: pixels on the paper, seconds, degrees; heading 0 is up, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define IK_CELL 4
#define IK_COLS 58
#define IK_ROWS 52
#define IK_W 232.0f
#define IK_THROW 60.0f                   /* how far ahead a blot lands, and its radius */
#define IK_BLOT 20.0f
#define IK_POT 12.0f                     /* an ink pot's radius */
enum { IEV_THROW = 1, IEV_BLOT = 2, IEV_DAZE = 4, IEV_END = 8 };

typedef struct {
    float x, y, a, want, daze, load, think, fly, bx, by;     /* load: blots ready; fly: the thrown one lands in; and where */
    uint8_t trig, was, cpu, out;
} beetle_t;
typedef struct {
    beetle_t p[2];
    uint8_t c[IK_ROWS][IK_COLS];         /* 0 paper, 1 and 2 inked, 3 a pot */
    float px[4], py[4], left;
    int32_t n[2], all;                   /* cells inked; cells there are */
    uint8_t rows, npot, level, over;
    uint32_t rnd;
} ink_t;

static void ik_paint(ink_t *g, int s, float x, float y, float r)
{
    int c0 = (int)(x - r) / IK_CELL, c1 = (int)(x + r) / IK_CELL, r0 = (int)(y - r) / IK_CELL, r1 = (int)(y + r) / IK_CELL;
    for (int j = r0 < 0 ? 0 : r0; j <= r1 && j < g->rows; j++)
        for (int i = c0 < 0 ? 0 : c0; i <= c1 && i < IK_COLS; i++) {
            float dx = ((float)i + 0.5f) * IK_CELL - x, dy = ((float)j + 0.5f) * IK_CELL - y;
            uint8_t was = g->c[j][i];
            if (dx * dx + dy * dy > r * r || was == 3 || was == s + 1) continue;
            if (was) g->n[was - 1]--;
            g->c[j][i] = (uint8_t)(s + 1);
            g->n[s]++;
        }
}

static int ik_look(const ink_t *g, float x, float y)     /* what is there; -1 off the paper */
{
    if (x < 0.0f || y < 0.0f || x >= IK_W || y >= (float)(g->rows * IK_CELL)) return -1;
    return g->c[(int)y / IK_CELL][(int)x / IK_CELL];
}

static void ik_new(ink_t *g, int rows, int cpu0, int cpu1, int level, float secs, int pots, uint32_t rnd)
{
    float h = (float)(rows * IK_CELL);
    g->rnd = rnd ? rnd : 1u;
    g->rows = (uint8_t)rows;
    g->level = (uint8_t)level;
    g->left = secs;
    g->over = 0;
    g->npot = (uint8_t)(pots ? 4 : 0);
    g->n[0] = g->n[1] = 0;
    g->all = rows * IK_COLS;
    for (int j = 0; j < IK_ROWS; j++) for (int i = 0; i < IK_COLS; i++) g->c[j][i] = 0;
    for (int k = 0; k < g->npot; k++) {                  /* the same for both: turned half round */
        g->px[k] = k & 1 ? IK_W - g->px[k - 1] : 66.0f + 34.0f * u_rand(&g->rnd);
        g->py[k] = k & 1 ? h - g->py[k - 1] : h * (k ? 0.76f : 0.30f) + 14.0f * u_rand(&g->rnd);
        for (int j = 0; j < rows; j++)
            for (int i = 0; i < IK_COLS; i++) {
                float dx = ((float)i + 0.5f) * IK_CELL - g->px[k], dy = ((float)j + 0.5f) * IK_CELL - g->py[k];
                if (dx * dx + dy * dy < IK_POT * IK_POT && g->c[j][i] != 3) { g->c[j][i] = 3; g->all--; }
            }
    }
    for (int s = 0; s < 2; s++) {
        beetle_t *p = &g->p[s];
        p->x = s ? IK_W - 16.0f : 16.0f;
        p->y = h * 0.5f;
        p->a = p->want = s ? 270.0f : 90.0f;
        p->daze = p->fly = p->bx = p->by = 0.0f;
        p->load = 1.0f;
        p->think = 0.1f + 0.1f * (float)s;
        p->trig = p->was = p->out = 0;
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        ik_paint(g, s, p->x, p->y, 10.0f);
    }
}

static void ik_turn(ink_t *g, int s, float d) { g->p[s].want += d; }

static void ik_think(ink_t *g, int s)    /* a computer player: the way with the most to ink; a blot where it pays */
{
    static const float LOOK[3] = {0.55f, 0.32f, 0.18f}, FUZZ[3] = {5.0f, 2.2f, 0.6f};
    beetle_t *p = &g->p[s];
    float top = -1e9f, best = p->a, gain = 0.0f;
    p->trig = 0;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = LOOK[g->level] * (1.0f + 0.3f * u_rand(&g->rnd));
    for (int k = 0; k < 16; k++) {
        float a = p->a + 22.5f * (float)k, dx = dr_sin(a), dy = -dr_cos(a), v = FUZZ[g->level] * u_rand(&g->rnd);
        v -= (k > 8 ? (float)(16 - k) : (float)k) * 0.22f;   /* turning costs */
        for (int i = 1; i < 9; i++) {
            int at = ik_look(g, p->x + dx * 10.0f * (float)i, p->y + dy * 10.0f * (float)i);
            float near = 1.4f - 0.1f * (float)i;
            if (at < 0 || at == 3) { v -= 2.0f * near; break; }
            v += at == 0 ? near : at == s + 1 ? 0.0f : 1.5f * near;
        }
        if (v > top) { top = v; best = a; }
    }
    while (best - p->a > 180.0f) best -= 360.0f;
    p->want = best;
    for (int k = 0; k < 9; k++) {
        float dx = dr_sin(p->a) * IK_THROW + (float)(k % 3 - 1) * 11.0f, dy = -dr_cos(p->a) * IK_THROW + (float)(k / 3 - 1) * 11.0f;
        int at = ik_look(g, p->x + dx, p->y + dy);
        gain += at == 0 ? 1.0f : at > 0 && at != 3 && at != s + 1 ? 1.6f : 0.0f;
    }
    if (p->load >= 1.0f && gain > (g->level == 0u ? 9.0f : 7.5f)) p->trig = 1;
}

static uint32_t ik_step(ink_t *g)
{
    uint32_t ev = 0;
    float h = (float)(g->rows * IK_CELL), dx, dy, d;
    if (g->over) return 0;
    for (int s = 0; s < 2; s++) {
        beetle_t *p = &g->p[s];
        int at;
        float v;
        if (p->cpu) ik_think(g, s);
        if (p->load < 2.0f) p->load += STEP * 0.36f;
        if (p->fly > 0.0f && (p->fly -= STEP) <= 0.0f) {
            beetle_t *o = &g->p[!s];
            ik_paint(g, s, p->bx, p->by, IK_BLOT);
            ev |= IEV_BLOT;
            p->out = 1;                                  /* (for the drawing: it has landed) */
            dx = o->x - p->bx;
            dy = o->y - p->by;
            if (dx * dx + dy * dy < 22.0f * 22.0f) { o->daze = 1.1f; ev |= IEV_DAZE; }
        }
        if (p->daze > 0.0f) { p->daze -= STEP; p->want = p->a; p->was = p->trig; continue; }
        if (p->trig && !p->was && p->load >= 1.0f && p->fly <= 0.0f) {
            p->load -= 1.0f;
            p->fly = 0.28f;
            p->bx = u_clamp(p->x + dr_sin(p->a) * IK_THROW, 6.0f, IK_W - 6.0f);
            p->by = u_clamp(p->y - dr_cos(p->a) * IK_THROW, 6.0f, h - 6.0f);
            ev |= IEV_THROW;
        }
        p->was = p->trig;
        p->a += u_clamp(p->want - p->a, -1.7f, 1.7f);
        if (p->a == p->want) {
            while (p->a >= 360.0f) p->a -= 360.0f;
            while (p->a < 0.0f) p->a += 360.0f;
            p->want = p->a;
        }
        at = ik_look(g, p->x, p->y);
        v = 62.0f * (at == s + 1 ? 1.0f : at == 2 - s ? 0.62f : 0.9f);   /* slow in the other's ink */
        p->x += dr_sin(p->a) * v * STEP;
        p->y -= dr_cos(p->a) * v * STEP;
        for (int k = 0; k < g->npot; k++) {
            dx = p->x - g->px[k];
            dy = p->y - g->py[k];
            d = dx * dx + dy * dy;
            if (d < 361.0f && d > 0.01f) {               /* round a pot: out to 19 */
                float q = 0.5f * (1.0f + 361.0f / d);
                q = 0.5f * (q + 361.0f / d / q);
                p->x = g->px[k] + dx * q;
                p->y = g->py[k] + dy * q;
            }
        }
        p->x = u_clamp(p->x, 7.0f, IK_W - 7.0f);
        p->y = u_clamp(p->y, 7.0f, h - 7.0f);
        ik_paint(g, s, p->x, p->y, 8.5f);
    }
    dx = g->p[1].x - g->p[0].x;
    dy = g->p[1].y - g->p[0].y;
    d = u_abs(dx) + u_abs(dy);
    if (dx * dx + dy * dy < 196.0f)                      /* they push each other along */
        for (int s = 0; s < 2; s++) {
            float k = (s ? 0.3f : -0.3f) / (d > 1.0f ? d : 1.0f);
            g->p[s].x = u_clamp(g->p[s].x + (d > 1.0f ? dx : 1.0f) * k, 7.0f, IK_W - 7.0f);
            g->p[s].y = u_clamp(g->p[s].y + dy * k, 7.0f, h - 7.0f);
        }
    if ((g->left -= STEP) <= 0.0f) { g->left = 0.0f; g->over = 1; ev |= IEV_END; }
    return ev;
}
