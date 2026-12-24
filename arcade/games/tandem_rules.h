/* SPDX-License-Identifier: GPL-3.0-or-later
 * TANDEM: the rules. Two moles in propeller hats carry a plank of eggs through a winding cave, one at each end. Each
 * end goes up and down by itself; on a sloping plank the eggs roll. An egg over the end is lost, and so is one when
 * plank or mole touches rock. No eggs left: the end. The cave comes from the right; y grows downwards. */
#pragma once
#include "../util.h"

#define TN_COL 8                         /* the cave is 8 pixels a column */
#define TN_NCOL 64                       /* columns kept, a ring */
#define TN_XL 60.0f                      /* where the ends are on the screen */
#define TN_XR 160.0f
#define TN_HALF 50.0f                    /* half the plank */
#define TN_EGGS 5
#define TN_NOBJ 8
#define TN_UP 22.0f                      /* a mole over the plank's end, and under it */
#define TN_DOWN 6.0f
#define TN_LEG 100                       /* columns from one burrow to the next */
enum { TO_NONE, TO_GRUB, TO_EGG };
enum { NEV_GRUB = 1, NEV_EGG = 2, NEV_ROLL = 4, NEV_HIT = 8, NEV_LEG = 16, NEV_END = 32 };

typedef struct { float s, v; } egg_t;    /* along the plank from its middle; its speed */
typedef struct { float x, y; uint8_t kind; } item_t;     /* x: in the cave, not on the screen */
typedef struct {
    float y[2], want[2], top, safe, lo, hi;              /* the ends; how far the screen's left is; unhurt for; the cave's bounds */
    egg_t e[TN_EGGS];
    uint8_t ne, level, cpu, over, legs;
    uint8_t ct[TN_NCOL], cb[TN_NCOL];    /* the roof and the floor */
    item_t o[TN_NOBJ];
    float mid, lean, gap;                /* the cave being made */
    int32_t made, next, pin_at, pin_end; /* columns made; the next thing's; a pinch */
    float pin_deep, lost_x, lost_y;      /* lost: where the last egg fell */
    int8_t pin_side;
    uint32_t points, rnd;
} tandem_t;

static int32_t tn_col(float x) { return (int32_t)x / TN_COL; }

static void tn_make(tandem_t *g)         /* the next column */
{
    static const float GAP[3] = {112.0f, 98.0f, 88.0f};
    int32_t c = g->made++, i = c % TN_NCOL;
    float room = g->hi - g->lo, want = c < 26 ? 150.0f : GAP[g->level] - (float)(c > 900 ? 900 : c) * 0.013f, half, t, b, deep = 0.0f;
    if (want > room - 6.0f) want = room - 6.0f;
    if (room < 180.0f && want > 92.0f) want = 92.0f;     /* (the title page's low cave) */
    g->gap += u_clamp(want - g->gap, -2.5f, 2.5f);
    half = g->gap * 0.5f;
    if (c > 20 && c % 9 == 0) g->lean = u_rand(&g->rnd) * (2.0f + 0.4f * (float)g->level);
    g->mid += g->lean;
    if (g->mid < g->lo + half) { g->mid = g->lo + half; g->lean = u_abs(g->lean); }
    if (g->mid > g->hi - half) { g->mid = g->hi - half; g->lean = -u_abs(g->lean); }
    if (c > 34 && c >= g->pin_end + 9) {                 /* a tooth from the roof, then likely one from the floor */
        g->pin_at = c;
        g->pin_end = c + 7 + (int32_t)((u_next(&g->rnd) >> 9) % 4u);
        g->pin_deep = 8.0f + 9.0f * (u_rand(&g->rnd) + 1.0f);
        g->pin_side = (int8_t)(u_rand(&g->rnd) > (g->pin_side > 0 ? 0.4f : -0.4f) ? 1 : -1);
        if (g->pin_deep > (g->gap - 58.0f) * 0.55f) g->pin_deep = (g->gap - 58.0f) * 0.55f;      /* a level plank always fits */
    }
    if (c < g->pin_end) {
        int32_t in = c - g->pin_at + 1, out = g->pin_end - c;
        deep = 6.0f * (float)(in < out ? in : out);
        if (deep > g->pin_deep) deep = g->pin_deep;
        if (deep < 0.0f) deep = 0.0f;
    }
    t = g->mid - half - 2.0f * u_abs(u_rand(&g->rnd));   /* rough outwards only */
    b = g->mid + half + 2.0f * u_abs(u_rand(&g->rnd));
    if (g->pin_side > 0) t += deep;
    else b -= deep;
    g->ct[i] = (uint8_t)u_clamp(t, 0.0f, 255.0f);
    g->cb[i] = (uint8_t)u_clamp(b, 0.0f, 255.0f);
    if (c >= g->next) {
        g->next = c + 7 + (int32_t)((u_next(&g->rnd) >> 9) % 6u);
        for (int k = 0; k < TN_NOBJ; k++)
            if (g->o[k].kind == TO_NONE) {
                g->o[k].kind = c % 5 == 0 && c > 60 ? TO_EGG : TO_GRUB;
                g->o[k].x = (float)(c * TN_COL + TN_COL / 2);
                g->o[k].y = ((float)g->ct[i] + (float)g->cb[i]) * 0.5f + u_rand(&g->rnd) * ((float)(g->cb[i] - g->ct[i]) * 0.5f - 26.0f);
                break;
            }
    }
}

static void tn_new(tandem_t *g, float lo, float hi, int cpu, int level, uint32_t rnd)    /* cpu: a bit for each end the computer carries */
{
    g->rnd = rnd ? rnd : 1u;
    g->lo = lo;
    g->hi = hi;
    g->cpu = (uint8_t)cpu;
    g->level = (uint8_t)level;
    g->mid = (lo + hi) * 0.5f;
    g->y[0] = g->y[1] = g->want[0] = g->want[1] = g->mid + 6.0f;
    g->top = g->lean = 0.0f;
    g->safe = 1.5f;
    g->gap = hi - lo - 6.0f > 150.0f ? 150.0f : hi - lo - 6.0f;
    g->ne = 3;
    for (int i = 0; i < TN_EGGS; i++) { g->e[i].s = 18.0f * (float)(i - 1); g->e[i].v = 0.0f; }
    for (int i = 0; i < TN_NOBJ; i++) g->o[i].kind = TO_NONE;
    g->made = g->pin_at = 0;
    g->pin_end = 26;
    g->pin_deep = 0.0f;
    g->pin_side = 1;
    g->next = 26;
    g->points = 0;
    g->over = g->legs = 0;
    while (g->made < 34) tn_make(g);
}

static void tn_move(tandem_t *g, int s, float dy) { g->want[s] = u_clamp(g->want[s] + dy, g->lo + 10.0f, g->hi - 4.0f); }

static float tn_at(const tandem_t *g, float s) { return g->y[0] + (g->y[1] - g->y[0]) * (s + TN_HALF) / (2.0f * TN_HALF); }

static void tn_lose(tandem_t *g, int i)
{
    float s = u_clamp(g->e[i].s, -TN_HALF, TN_HALF);
    g->lost_x = (TN_XL + TN_XR) * 0.5f + s;
    g->lost_y = tn_at(g, s);
    for (int k = i; k + 1 < g->ne; k++) g->e[k] = g->e[k + 1];
    g->ne--;
}

/* a computer carrier: its end where the cave lets it, and level, or a little up on the side the eggs roll to */
static void tn_carry(tandem_t *g, int s, int lead)
{
    float x = g->top + (s ? TN_XR : TN_XL), t = 0.0f, b = 999.0f, to, pull = 0.0f;
    for (int32_t c = tn_col(x - 8.0f); c <= tn_col(x + 34.0f); c++) {
        if ((float)g->ct[c % TN_NCOL] > t) t = (float)g->ct[c % TN_NCOL];
        if ((float)g->cb[c % TN_NCOL] < b) b = (float)g->cb[c % TN_NCOL];
    }
    t += TN_UP + 5.0f;
    b -= TN_DOWN + 4.0f;
    for (int i = 0; i < g->ne; i++) pull += g->e[i].s * 0.35f + g->e[i].v * 0.55f;
    if (g->ne) pull /= (float)g->ne;
    to = lead ? (t + b) * 0.5f : g->y[!s];
    to += (s ? -pull : pull) * (lead ? 0.4f : 1.0f);
    g->want[s] = b > t ? u_clamp(to, t, b) : (t + b) * 0.5f;
}

static uint32_t tn_step(tandem_t *g)
{
    static const float FAST[3] = {44.0f, 54.0f, 64.0f};
    uint32_t ev = 0;
    float was = g->top, slope;
    int hit = -1;
    if (g->over) return 0;
    g->top += FAST[g->level] * (1.0f + 0.04f * (float)(g->legs > 12u ? 12u : g->legs)) * STEP;
    if (tn_col(g->top) != tn_col(was)) {
        g->points++;
        if (tn_col(g->top) % TN_LEG == 0) {              /* a burrow: every egg still there counts */
            g->legs++;
            g->points += 20u * g->ne;
            ev |= NEV_LEG;
        }
    }
    while (g->made < tn_col(g->top) + 34) tn_make(g);
    if (g->cpu & 1u) tn_carry(g, 0, 1);
    if (g->cpu & 2u) tn_carry(g, 1, 0);
    for (int s = 0; s < 2; s++) g->y[s] += u_clamp((g->want[s] - g->y[s]) * 0.07f, -0.55f, 0.55f);       /* 138 pixels a second at most */
    slope = (g->y[1] - g->y[0]) / (2.0f * TN_HALF);
    for (int i = 0; i < g->ne; i++) {                    /* the eggs: held on a nearly level plank, else they roll */
        egg_t *e = &g->e[i];
        float a = slope * 95.0f;
        if (u_abs(slope) < 0.05f) a = 0.0f;
        e->v += a * STEP;
        e->v -= e->v * (u_abs(slope) < 0.05f ? 3.0f : 0.7f) * STEP;
        e->s += e->v * STEP;
    }
    for (int i = 0; i < g->ne; i++)
        for (int k = i + 1; k < g->ne; k++) {            /* they push one another along */
            float d = g->e[k].s - g->e[i].s, side = d < 0.0f ? -1.0f : 1.0f, m;
            if (u_abs(d) >= 11.0f) continue;
            m = (11.0f - u_abs(d)) * 0.5f * side;
            g->e[i].s -= m;
            g->e[k].s += m;
            g->e[i].v = g->e[k].v = (g->e[i].v + g->e[k].v) * 0.5f;
        }
    for (int i = 0; i < g->ne; i++)
        if (u_abs(g->e[i].s) > TN_HALF + 1.0f) { tn_lose(g, i--); ev |= NEV_ROLL; }
    if (g->safe > 0.0f) g->safe -= STEP;
    else
        for (int k = 0; k < 9 && hit < 0; k++) {         /* the moles, then the plank between them */
            float s = k < 4 ? (k & 2 ? 1.0f : -1.0f) * TN_HALF + (k & 1 ? 6.0f : -6.0f) : -30.0f + 15.0f * (float)(k - 4);
            float up = k < 4 ? TN_UP - 2.0f : 4.0f, down = k < 4 ? TN_DOWN - 1.0f : 3.0f, y = tn_at(g, u_clamp(s, -TN_HALF, TN_HALF));
            int32_t c = tn_col(g->top + (TN_XL + TN_XR) * 0.5f + s) % TN_NCOL;
            if (y - up < (float)g->ct[c] || y + down > (float)g->cb[c]) hit = s > 0.0f;
        }
    if (hit >= 0) {                                      /* the jolt costs the egg nearest that end; both ends back to the middle */
        int near = 0;
        for (int i = 1; i < g->ne; i++)
            if (hit ? g->e[i].s > g->e[near].s : g->e[i].s < g->e[near].s) near = i;
        if (g->ne) tn_lose(g, near);
        g->safe = 2.0f;
        for (int s = 0; s < 2; s++) {
            int32_t c = tn_col(g->top + (s ? TN_XR : TN_XL) + 12.0f) % TN_NCOL;
            g->want[s] = ((float)g->ct[c] + (float)g->cb[c]) * 0.5f + 8.0f;
        }
        for (int i = 0; i < g->ne; i++) g->e[i].v *= 0.3f;
        ev |= NEV_HIT;
    }
    for (int i = 0; i < TN_NOBJ; i++) {
        item_t *o = &g->o[i];
        float x = o->x - g->top;
        if (o->kind == TO_NONE) continue;
        if (x < -10.0f) { o->kind = TO_NONE; continue; }
        if (o->kind == TO_GRUB) {                        /* a grub: for either mole */
            for (int s = 0; s < 2 && o->kind; s++)
                if (u_abs(x - (s ? TN_XR : TN_XL)) < 13.0f && o->y > g->y[s] - TN_UP - 5.0f && o->y < g->y[s] + TN_DOWN + 5.0f) {
                    o->kind = TO_NONE;
                    g->points += 10u;
                    ev |= NEV_GRUB;
                }
        } else if (u_abs(x - (TN_XL + TN_XR) * 0.5f) < 40.0f) {  /* an egg: it has to meet the plank */
            float s = x - (TN_XL + TN_XR) * 0.5f, d = o->y - tn_at(g, s);
            if (d < 10.0f && d > -20.0f) {
                o->kind = TO_NONE;
                if (g->ne < TN_EGGS) { g->e[g->ne].s = s; g->e[g->ne++].v = 0.0f; }
                g->points += 15u;
                ev |= NEV_EGG;
            }
        }
    }
    if (!g->ne) { g->over = 1; ev |= NEV_END; }
    return ev;
}
