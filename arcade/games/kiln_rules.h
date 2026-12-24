/* SPDX-License-Identifier: GPL-3.0-or-later
 * KILN: the rules. A round drum of 12 columns turns in front of the player, and pieces of glass fall in the middle of
 * the view. Every cell drops as far as it can; four or more of a colour that touch (round the drum too) melt, what is
 * above falls, and that may melt more: a chain. An ember melts every cell of the colour it lands on. */
#pragma once
#include "../util.h"

#define KI_W 12
#define KI_H 14                          /* rows; the top KI_LIP are over the drum's edge: glass left there ends it */
#define KI_LIP 2
#define KI_EMBER 6                       /* cells: 0 none, 1..5 the colours */
enum { KS_FALL, KS_MELT, KS_OVER };
enum { KEV_LAND = 1, KEV_MELT = 2, KEV_LEVEL = 4, KEV_END = 8 };

typedef struct { int8_t c, r; uint8_t shape, turn, n, col[3]; } glass_t;   /* its middle's column and row */
typedef struct {
    uint8_t g[KI_H][KI_W], hot[KI_H][KI_W];   /* the drum; hot: melting now */
    glass_t p, next;
    float t, land;                       /* until the next row down, or the melt's end; resting for */
    uint32_t points, melted, rev, rnd;   /* rev: counts what changed, for the drawing */
    uint8_t st, chain, level, start, ncol, fast;
} kiln_t;

static int ki_wrap(int c) { return (c % KI_W + KI_W) % KI_W; }

static void ki_cell(const glass_t *p, int i, int *c, int *r)
{
    static const int8_t AT[4][3][2] = {{{0, 0}, {0, -1}, {0, 0}}, {{0, 0}, {0, -1}, {1, 0}}, {{0, 0}, {0, -1}, {0, 1}}, {{0, 0}, {0, 0}, {0, 0}}};
    int x = AT[p->shape][i][0], y = AT[p->shape][i][1];
    for (int t = 0; t < p->turn; t++) { int q = x; x = -y; y = q; }
    *c = ki_wrap(p->c + x);
    *r = p->r + y;
}

static int ki_free(const kiln_t *k, const glass_t *p)
{
    for (int i = 0; i < p->n; i++) {
        int c, r;
        ki_cell(p, i, &c, &r);
        if (r >= KI_H || (r >= 0 && k->g[r][c])) return 0;
    }
    return 1;
}

static void ki_make(kiln_t *k)           /* the piece after this one */
{
    static const uint8_t N[4] = {2, 3, 3, 1};
    glass_t *p = &k->next;
    uint32_t r = u_next(&k->rnd) >> 9;
    p->shape = (uint8_t)(r % 15u == 0u ? 3u : (r >> 5) % 3u);
    p->n = N[p->shape];
    p->turn = 0;
    p->r = 1;
    p->c = 0;
    for (int i = 0; i < 3; i++)
        p->col[i] = (uint8_t)(p->shape == 3 ? KI_EMBER : 1u + (u_next(&k->rnd) >> 9) % k->ncol);
}

static float ki_pace(const kiln_t *k)    /* seconds a row */
{
    static const float P[3] = {0.95f, 0.7f, 0.48f};
    float s = P[k->start];
    for (int i = 0; i < k->level; i++) s *= 0.9f;
    return s < 0.07f ? 0.07f : s;
}

static void ki_serve(kiln_t *k)          /* the next piece, in front, or in the nearest column with room */
{
    int8_t at = k->p.c;
    k->p = k->next;
    ki_make(k);
    k->st = KS_FALL;
    k->t = ki_pace(k);
    k->land = 0.0f;
    k->chain = 0;
    k->rev++;
    for (int d = 0; d <= KI_W / 2; d++)
        for (int s = -1; s <= 1; s += 2) {
            k->p.c = (int8_t)ki_wrap(at + s * d);
            if (ki_free(k, &k->p)) return;
        }
    k->st = KS_OVER;
}

static void ki_new(kiln_t *k, int start, int ncol, uint32_t rnd)
{
    for (int r = 0; r < KI_H; r++)
        for (int c = 0; c < KI_W; c++) k->g[r][c] = k->hot[r][c] = 0;
    k->rnd = rnd ? rnd : 1u;
    k->start = (uint8_t)start;
    k->ncol = (uint8_t)ncol;
    k->points = k->melted = 0;
    k->rev++;
    k->level = k->fast = 0;
    k->p.c = 0;
    ki_make(k);
    ki_serve(k);
}

static int ki_spin(kiln_t *k, int d)     /* the drum turned a column: the piece is over the next one */
{
    glass_t p = k->p;
    if (k->st != KS_FALL) return 0;
    p.c = (int8_t)ki_wrap(p.c + d);
    if (!ki_free(k, &p)) return 0;
    k->p = p;
    k->rev++;
    return 1;
}

static int ki_turn(kiln_t *k, int d)     /* the piece turned a quarter; it steps aside or up if it must */
{
    static const int8_t TRY[4][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, -1}};
    if (k->st != KS_FALL) return 0;
    for (int i = 0; i < 4; i++) {
        glass_t p = k->p;
        p.turn = (uint8_t)((p.turn + (d > 0 ? 1 : 3)) & 3);
        p.c = (int8_t)ki_wrap(p.c + TRY[i][0]);
        p.r = (int8_t)(p.r + TRY[i][1]);
        if (!ki_free(k, &p)) continue;
        k->p = p;
        k->rev++;
        return 1;
    }
    return 0;
}

/* where each cell of a piece would come to rest: the lowest cells first */
static void ki_rest(const kiln_t *k, const glass_t *p, int c[3], int r[3])
{
    int at[3], done = 0;
    for (int i = 0; i < p->n; i++) ki_cell(p, i, &c[i], &at[i]);
    for (int i = 0; i < p->n; i++) {
        int low = -1, y;
        for (int j = 0; j < p->n; j++)
            if (!(done >> j & 1) && (low < 0 || at[j] > at[low])) low = j;
        for (y = at[low]; y + 1 < KI_H; y++) {
            int full = y + 1 >= 0 && k->g[y + 1][c[low]];
            for (int j = 0; j < p->n; j++)
                if ((done >> j & 1) && c[j] == c[low] && r[j] == y + 1) full = 1;
            if (full) break;
        }
        r[low] = y;
        done |= 1 << low;
    }
}

static void ki_drop(kiln_t *k)           /* everything falls as far as it can */
{
    for (int c = 0; c < KI_W; c++) {
        int to = KI_H - 1;
        for (int r = KI_H - 1; r >= 0; r--)
            if (k->g[r][c]) {
                uint8_t v = k->g[r][c];
                k->g[r][c] = 0;
                k->g[to--][c] = v;
            }
    }
}

static int ki_heat(kiln_t *k)            /* marks what melts; how many cells */
{
    uint8_t seen[KI_H][KI_W], list[KI_H * KI_W][2];      /* seen: each cell is looked at once */
    int n = 0;
    for (int r = 0; r < KI_H; r++)
        for (int c = 0; c < KI_W; c++) k->hot[r][c] = seen[r][c] = 0;
    for (int r = 0; r < KI_H; r++)
        for (int c = 0; c < KI_W; c++) {
            uint8_t v = k->g[r][c];
            int have = 0, at = 0;
            if (!v || seen[r][c]) continue;
            if (v == KI_EMBER) {
                uint8_t under = r + 1 < KI_H ? k->g[r + 1][c] : 0;
                k->hot[r][c] = 1;
                for (int y = 0; under && y < KI_H; y++)
                    for (int x = 0; x < KI_W; x++)
                        if (k->g[y][x] == under) k->hot[y][x] = 1;
                continue;
            }
            seen[r][c] = 1;
            list[have][0] = (uint8_t)r;
            list[have++][1] = (uint8_t)c;
            while (at < have) {
                static const int8_t D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                int y = list[at][0], x = list[at++][1];
                for (int d = 0; d < 4; d++) {
                    int yy = y + D[d][0], xx = ki_wrap(x + D[d][1]);
                    if (yy < 0 || yy >= KI_H || seen[yy][xx] || k->g[yy][xx] != v) continue;
                    seen[yy][xx] = 1;
                    list[have][0] = (uint8_t)yy;
                    list[have++][1] = (uint8_t)xx;
                }
            }
            if (have >= 4)
                for (int i = 0; i < have; i++) k->hot[list[i][0]][list[i][1]] = 1;
        }
    for (int r = 0; r < KI_H; r++)
        for (int c = 0; c < KI_W; c++) n += k->hot[r][c];
    return n;
}

static uint32_t ki_settle(kiln_t *k)     /* after glass has come to rest: melt, or the end, or the next piece */
{
    int n = ki_heat(k);
    k->rev++;
    if (n) {
        if (k->chain < 9u) k->chain++;
        k->points += (uint32_t)n * 10u * k->chain;
        k->melted += (uint32_t)n;
        k->st = KS_MELT;
        k->t = 0.4f;
        if (k->melted / 30u > k->level && k->level < 25u) {
            k->level++;
            return KEV_MELT | KEV_LEVEL;
        }
        return KEV_MELT;
    }
    for (int r = 0; r < KI_LIP; r++)
        for (int c = 0; c < KI_W; c++)
            if (k->g[r][c]) k->st = KS_OVER;
    if (k->st != KS_OVER) ki_serve(k);
    return k->st == KS_OVER ? KEV_END : 0;
}

static uint32_t ki_land(kiln_t *k)
{
    int c[3], r[3];
    ki_rest(k, &k->p, c, r);
    for (int i = 0; i < k->p.n; i++)
        if (r[i] >= 0) k->g[r[i]][c[i]] = k->p.col[i];
    return KEV_LAND | ki_settle(k);
}

static uint32_t ki_down(kiln_t *k)       /* a row down by hand */
{
    glass_t p = k->p;
    if (k->st != KS_FALL) return 0;
    p.r++;
    if (!ki_free(k, &p)) return ki_land(k);
    k->p = p;
    k->t = ki_pace(k);
    k->points++;
    k->rev++;
    return 0;
}

static uint32_t ki_step(kiln_t *k)
{
    glass_t p;
    if (k->st == KS_OVER) return 0;
    k->t -= STEP;
    if (k->st == KS_MELT) {
        if (k->t > 0.0f) return 0;
        for (int r = 0; r < KI_H; r++)
            for (int c = 0; c < KI_W; c++)
                if (k->hot[r][c]) k->g[r][c] = k->hot[r][c] = 0;
        ki_drop(k);
        return ki_settle(k);
    }
    p = k->p;
    p.r++;
    if (!ki_free(k, &p)) {                               /* resting: a moment to turn it or the drum yet */
        k->t = ki_pace(k);
        return (k->land += STEP * (k->fast ? 4.0f : 1.0f)) >= 0.45f ? ki_land(k) : 0;
    }
    if (k->fast && k->t > 0.05f) k->t = 0.05f;
    if (k->t <= 0.0f) {
        k->p = p;
        k->t = ki_pace(k);
        k->rev++;
    }
    return 0;
}

/* the title page's player, and the tests': the column and turn that touch the most of the same colour, low down */
static void ki_plan(const kiln_t *k, int *col, int *turn)
{
    int top = -100000;
    for (int t = 0; t < 4; t++)
        for (int x = 0; x < KI_W; x++) {
            glass_t p = k->p;
            int c[3], r[3], v = 0;
            p.turn = (uint8_t)t;
            p.c = (int8_t)x;
            if (!ki_free(k, &p)) continue;
            ki_rest(k, &p, c, r);
            for (int i = 0; i < p.n; i++) {
                v += r[i] * 3 - (r[i] < 5 ? 40 : 0);
                for (int d = 0; d < 4; d++) {
                    int y = r[i] + (d == 0) - (d == 1), xx = ki_wrap(c[i] + (d == 2) - (d == 3));
                    if (y >= 0 && y < KI_H && k->g[y][xx] == p.col[i]) v += 14;
                }
                if (r[i] + 1 < KI_H && k->g[r[i] + 1][c[i]] && k->g[r[i] + 1][c[i]] != p.col[i]) v -= 3;
            }
            if (v > top) { top = v; *col = x; *turn = t; }
        }
}
