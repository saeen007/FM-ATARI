/* SPDX-License-Identifier: GPL-3.0-or-later
 * TAG: the rules (an idea of Junaid Syed's). Two animals in a house, a park, a school or a shop; one of them, by chance, is
 * it. Both always run on, at an easy pace, and steer; a sprint lasts as long as the breath does. Whoever is caught is it,
 * and stands still for a moment while the other gets away. Every tenth of a second of not being it is a point.
 * Units: pixels, seconds, degrees; heading 0 is up, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define TG_T 12                          /* a tile */
#define TG_COLS 20
#define TG_ROWS 17
#define TG_W 240.0f
#define TG_H 204.0f
#define TG_R 5.0f
#define TG_PACE 50.0f
#define TG_SPRINT 92.0f
#define TG_BREATH 1.5f                   /* seconds of sprinting */
#define TG_REST 4.5f                     /* and to get all of it back */
#define TG_STILL 1.6f                    /* caught: still for so long */
#define TG_TAP 0.35f                     /* a tap sprints for so long */
#define TG_TOUCH 12.5f
enum { TK2_READY, TK2_RUN, TK2_OVER };
enum { TGV_GO = 1, TGV_CAUGHT = 2, TGV_DASH = 4, TGV_PUFFED = 8, TGV_LOOSE = 16, TGV_LAST = 32, TGV_END = 64 };

typedef struct {
    float x, y, vx, vy, a, want, breath, still, free;            /* breath: 0 .. 1; still: for so long yet; free: tenths of a second not it */
    float think, slip, dash;                                     /* dash: a tap's burst, for so long yet */
    uint8_t cpu, lv, key, was, run, puffed;                      /* run: sprinting; puffed: out of breath, until some is back */
} kid_t;
typedef struct {
    kid_t p[2];
    char map[TG_ROWS][TG_COLS + 1];
    float t, time, hx, hy;                                       /* hx, hy: where the last one was caught */
    uint8_t st, stage, it, tags;
    uint32_t rnd;
} tag_t;

/* solid: # wall, K kitchen, T table, S sofa, B bed, W bath, P plant, t tree, h hedge, b bench, f fountain, d desk, L lockers, g climbing frame,
 * H shelves, C tills. Slow: w pond, s sand, o wet floor */
static const char *const TG_MAP[4][TG_ROWS] = {
    {"KKKKK.....#........P", "..........#..BBB....", "..........#..BBB....", "...TTT.......BBB....", "...TTT..............", "..........#.........",
     "..........#....SS...", "###..#####...#####..", "....................", "....................", "..####...####..#####", "..#.........#.......",
     "..#..SSSS...#..WW...", ".....S......#..WW...", ".....S.TT...........", "..#....TT...#.......", "P.#.........#......P"},
    {"....................", "..t......hh......t..", "......t..hh..t......", ".hhh............hhh.", ".h................h.", "......bb....bb......",
     "..t..............t..", "........wwww........", "..hh...wwffww...hh..", "..hh...wwffww...hh..", "........wwww........", "..t..............t..",
     "......bb....bb......", ".h................h.", ".hhh............hhh.", "......t..hh..t......", "..t......hh......t.."},
    {"LLLLLLLL....LLLLLLLL", "....................", "..d..d..d..d..d..d..", "....................", "..d..d..d..d..d..d..", "....................",
     "####...######...####", "....................", "....ss........ss....", "....ss..gggg..ss....", "........gggg........", "....................",
     "####...######...####", "....................", "..d..d..d..d..d..d..", "....................", "LLLLLLLL....LLLLLLLL"},
    {"....................", "..HHHHH..HH..HHHHH..", "....................", "....................", "..HH..HHHHHHHH..HH..", "..HH............HH..",
     "..HH..HH....HH..HH..", "......HH....HH......", "......HH.oo.HH......", "......HH....HH......", "..HH..HH....HH..HH..", "..HH............HH..",
     "..HH..HHHHHHHH..HH..", "....................", "....................", "..CC..CC..CC..CC....", "...................."}};

static float tg_u(tag_t *g) { return 0.5f + 0.5f * u_rand(&g->rnd); }

static char tg_at(const tag_t *g, float x, float y)
{
    if (x < 0.0f || y < 0.0f || x >= TG_W || y >= TG_H) return '#';
    return g->map[(int)y / TG_T][(int)x / TG_T];
}

static int tg_slow(char c) { return c == 'w' || c == 's' || c == 'o'; }
static int tg_solid(char c) { return c != '.' && !tg_slow(c); }

static int tg_room(const tag_t *g, float x, float y)
{
    static const float D[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {.7f, .7f}, {-.7f, .7f}, {.7f, -.7f}, {-.7f, -.7f}};
    for (int i = 0; i < 8; i++) if (tg_solid(tg_at(g, x + D[i][0] * TG_R, y + D[i][1] * TG_R))) return 0;
    return 1;
}

static void tg_new(tag_t *g, int cpu0, int cpu1, int level, float secs, int stage, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    for (int i = 0; i < 3; i++) (void)u_next(&g->rnd);
    g->stage = (uint8_t)stage;
    g->time = secs;
    g->st = TK2_READY;
    g->t = 2.4f;
    g->tags = 0;
    g->hx = g->hy = 0.0f;
    g->it = u_rand(&g->rnd) > 0.0f;
    for (int r = 0; r < TG_ROWS; r++) for (int c = 0; c <= TG_COLS; c++) g->map[r][c] = TG_MAP[stage][r][c];
    for (int s = 0; s < 2; s++) {
        kid_t *p = &g->p[s];
        p->cpu = (uint8_t)(s ? cpu1 : cpu0);
        p->lv = (uint8_t)level;
        p->x = s ? 222.0f : 18.0f;
        p->y = 102.0f;
        p->vx = p->vy = p->free = p->slip = p->dash = 0.0f;
        p->a = p->want = s ? 270.0f : 90.0f;
        p->breath = 1.0f;
        p->still = 0.0f;
        p->think = 0.05f * (float)s;
        p->key = p->run = p->puffed = 0;
        p->was = 1;
    }
    g->p[g->it].still = TG_STILL;                        /* the other has a start */
}

static void tg_turn(tag_t *g, int s, float d) { if (g->st == TK2_RUN) g->p[s].want += d; }

static float tg_off(float to, float from)
{
    float d = to - from;
    while (d > 180.0f) d -= 360.0f;
    while (d < -180.0f) d += 360.0f;
    return d;
}

static float tg_far(float x, float y) { x = u_abs(x); y = u_abs(y); return x > y ? x + 0.4f * y : y + 0.4f * x; }

static int tg_clear(const tag_t *g, float x, float y, float tx, float ty)        /* a straight run */
{
    float dx = tx - x, dy = ty - y;
    int n = (int)(tg_far(dx, dy) / 4.0f) + 1;
    for (int i = 1; i < n; i++) if (!tg_room(g, x + dx * (float)i / (float)n, y + dy * (float)i / (float)n)) return 0;
    return 1;
}

static void tg_flood(const tag_t *g, int from, int16_t far[TG_ROWS * TG_COLS])  /* how many tiles to everywhere; sand and water count double */
{
    static int16_t list[TG_ROWS * TG_COLS * 4];
    int at = 0, have = 0;
    for (int i = 0; i < TG_ROWS * TG_COLS; i++) far[i] = 999;
    far[from] = 0;
    list[have++] = (int16_t)from;
    while (at < have) {
        int n = list[at++], c = n % TG_COLS, r = n / TG_COLS;
        for (int d = 0; d < 4; d++) {
            int cc = c + (d == 1) - (d == 3), rr = r + (d == 2) - (d == 0), m = rr * TG_COLS + cc, w;
            if (cc < 0 || rr < 0 || cc >= TG_COLS || rr >= TG_ROWS || tg_solid(g->map[rr][cc])) continue;
            w = far[n] + (tg_slow(g->map[rr][cc]) ? 2 : 1);
            if (w >= far[m] || have >= TG_ROWS * TG_COLS * 4) continue;
            far[m] = (int16_t)w;
            list[have++] = (int16_t)m;
        }
    }
}

static int tg_tile(const kid_t *p) { return (int)u_clamp(p->y, 0.0f, TG_H - 1.0f) / TG_T * TG_COLS + (int)u_clamp(p->x, 0.0f, TG_W - 1.0f) / TG_T; }

static void tg_think(tag_t *g, int s)    /* a computer runner */
{
    static int16_t mine[TG_ROWS * TG_COLS], its[TG_ROWS * TG_COLS];
    static const float LOOK[3] = {0.42f, 0.24f, 0.13f}, SLOP[3] = {24.0f, 11.0f, 4.0f};
    kid_t *p = &g->p[s];
    const kid_t *o = &g->p[!s];
    float dx = o->x - p->x, dy = o->y - p->y, near = tg_far(dx, dy), tx, ty;
    int end, here, chase = g->it == s;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = LOOK[p->lv] * (0.8f + 0.4f * tg_u(g));
    p->slip = SLOP[p->lv] * u_rand(&g->rnd);
    here = tg_tile(p);
    if (chase && tg_clear(g, p->x, p->y, o->x, o->y)) {  /* in sight: at where it will be */
        float t = near / (p->run ? TG_SPRINT : TG_PACE);
        if (t > 0.5f) t = 0.5f;
        if (p->lv == 0) t = 0.0f;
        p->want = p->a + tg_off(dr_face(dx + o->vx * t, dy + o->vy * t) + p->slip, p->a);
        p->key = near < 62.0f && u_abs(tg_off(p->want, p->a)) < 60.0f && (p->lv || near < 34.0f);
        return;
    }
    tg_flood(g, tg_tile(o), its);                        /* (from the other: also the way back along it) */
    if (chase) end = tg_tile(o);
    else {                                               /* the best place that can be reached first */
        float top = -1e9f;
        tg_flood(g, here, mine);
        end = here;
        for (int i = 0; i < TG_ROWS * TG_COLS; i++) {
            float v;
            if (mine[i] > 14 || its[i] > 900) continue;
            v = (float)its[i] - 0.45f * (float)mine[i] - (mine[i] + 1 >= its[i] ? 40.0f : 0.0f) + 1.5f * tg_u(g);
            {                                            /* not into a corner: ways on from there */
                int c = i % TG_COLS, r = i / TG_COLS, ways = 0;
                for (int d = 0; d < 4; d++) { int cc = c + (d == 1) - (d == 3), rr = r + (d == 2) - (d == 0); ways += cc >= 0 && rr >= 0 && cc < TG_COLS && rr < TG_ROWS && !tg_solid(g->map[rr][cc]); }
                if (ways < 3) v -= 3.0f;
            }
            if (v > top) { top = v; end = i; }
        }
        p->key = near < (p->lv ? 46.0f : 30.0f) && o->still <= 0.0f;
    }
    tg_flood(g, end, mine);                              /* along the shortest way: the farthest tile of it that can be run to straight */
    tx = ((float)(here % TG_COLS) + 0.5f) * TG_T;
    ty = ((float)(here / TG_COLS) + 0.5f) * TG_T;
    for (int n = here, k = 0; k < 6 && mine[n] > 0; k++) {
        int best = n, c = n % TG_COLS, r = n / TG_COLS;
        for (int d = 0; d < 4; d++) {
            int cc = c + (d == 1) - (d == 3), rr = r + (d == 2) - (d == 0), m = rr * TG_COLS + cc;
            if (cc >= 0 && rr >= 0 && cc < TG_COLS && rr < TG_ROWS && mine[m] < mine[best]) best = m;
        }
        if (best == n) break;
        n = best;
        dx = ((float)(n % TG_COLS) + 0.5f) * TG_T;
        dy = ((float)(n / TG_COLS) + 0.5f) * TG_T;
        if (k && !tg_clear(g, p->x, p->y, dx, dy)) break;
        tx = dx;
        ty = dy;
    }
    if (tg_far(tx - p->x, ty - p->y) > 2.0f) p->want = p->a + tg_off(dr_face(tx - p->x, ty - p->y) + p->slip * 0.6f, p->a);
}

static uint32_t tg_step(tag_t *g)
{
    static const float QUICK[3] = {0.92f, 1.0f, 1.03f};
    uint32_t ev = 0;
    if (g->st == TK2_OVER) return 0;
    if (g->st == TK2_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = TK2_RUN;
        return TGV_GO;
    }
    if (g->time > 10.0f && g->time - STEP <= 10.0f) ev |= TGV_LAST;
    if ((g->time -= STEP) <= 0.0f) { g->time = 0.0f; g->st = TK2_OVER; return TGV_END; }
    for (int s = 0; s < 2; s++) {
        kid_t *p = &g->p[s];
        float v, nx, ny, grip = 7.0f * STEP;
        if (p->cpu) tg_think(g, s);
        p->a += u_clamp(p->want - p->a, -1.4f, 1.4f);    /* 350 degrees a second at most */
        if (p->a == p->want) { while (p->a >= 360.0f) p->a -= 360.0f; while (p->a < 0.0f) p->a += 360.0f; p->want = p->a; }
        if (p->still > 0.0f) {
            p->vx = p->vy = 0.0f;
            p->run = 0;
            p->dash = 0.0f;
            if ((p->still -= STEP) <= 0.0f) ev |= TGV_LOOSE;
            p->breath = u_clamp(p->breath + STEP / TG_REST, 0.0f, 1.0f);
            p->was = p->key;
        } else {
            if (p->puffed && p->breath > 0.25f && (p->cpu || !p->key)) p->puffed = 0;      /* (held on: not until it is let go) */
            if (p->key && !p->was && !p->puffed) p->dash = TG_TAP;
            if (p->dash > 0.0f) p->dash -= STEP;
            p->was = p->key;
            v = (float)p->run;
            p->run = (p->key || p->dash > 0.0f) && !p->puffed && p->breath > 0.0f;
            if (p->run && v == 0.0f) ev |= TGV_DASH;
            if (p->run) {
                p->breath -= STEP / TG_BREATH;
                if (p->breath <= 0.0f) { p->breath = 0.0f; p->puffed = 1; p->run = 0; ev |= TGV_PUFFED; }
            } else p->breath = u_clamp(p->breath + STEP / TG_REST, 0.0f, 1.0f);
            v = (p->run ? TG_SPRINT : TG_PACE) * (g->it == s ? 1.07f : 1.0f) * (p->cpu ? QUICK[p->lv] : 1.0f);         /* it is a little quicker, or it would never end */
            if (tg_slow(tg_at(g, p->x, p->y))) v *= 0.55f;
            p->vx += (dr_sin(p->a) * v - p->vx) * grip;
            p->vy += (-dr_cos(p->a) * v - p->vy) * grip;
            nx = p->x + p->vx * STEP;
            ny = p->y + p->vy * STEP;
            if (tg_room(g, nx, p->y)) p->x = nx;         /* along a wall it slides, round a corner it slips */
            else {
                p->vx = 0.0f;
                if (u_abs(p->vy) < 14.0f) { float d = ((float)((int)p->y / TG_T) + 0.5f) * TG_T > p->y ? 20.0f * STEP : -20.0f * STEP; if (tg_room(g, p->x, p->y + d) && tg_room(g, nx + (nx - p->x) * 8.0f, ((float)((int)p->y / TG_T) + 0.5f) * TG_T)) p->y += d; }
            }
            if (tg_room(g, p->x, ny)) p->y = ny;
            else {
                p->vy = 0.0f;
                if (u_abs(p->vx) < 14.0f) { float d = ((float)((int)p->x / TG_T) + 0.5f) * TG_T > p->x ? 20.0f * STEP : -20.0f * STEP; if (tg_room(g, p->x + d, p->y) && tg_room(g, ((float)((int)p->x / TG_T) + 0.5f) * TG_T, ny + (ny - p->y) * 8.0f)) p->x += d; }
            }
        }
        if (g->it != s) p->free += 10.0f * STEP;
    }
    {
        kid_t *p = &g->p[g->it], *o = &g->p[!g->it];
        float dx = o->x - p->x, dy = o->y - p->y;
        if (p->still <= 0.0f && dx * dx + dy * dy < TG_TOUCH * TG_TOUCH) {       /* caught */
            g->hx = (p->x + o->x) * 0.5f;
            g->hy = (p->y + o->y) * 0.5f;
            g->it = !g->it;
            g->tags++;
            o->still = TG_STILL;
            o->breath = 1.0f;                            /* and with a fresh breath each */
            p->breath = 1.0f;
            o->puffed = p->puffed = 0;
            ev |= TGV_CAUGHT;
        }
    }
    return ev;
}
