/* SPDX-License-Identifier: GPL-3.0-or-later
 * TANK FIGHT: the rules (an idea of Junaid Syed's). Two tanks among walls. Each has 100 health, seven rounds before the gun
 * has to cool for 5 seconds, and one special round every 10. Steel stops everything; brick breaks; bushes hide; water
 * stops a tank but not a shot. The maps are the same for both: turned half round.
 * Units: pixels on the field, seconds, degrees; heading 0 is up, clockwise. */
#pragma once
#include "../util.h"
#include "drone_rules.h"                 /* dr_sin, dr_cos, dr_face */

#define TF_T 12                          /* a tile */
#define TF_COLS 20
#define TF_ROWS 17
#define TF_W 240.0f
#define TF_H 204.0f
#define TF_R 5.4f                        /* a tank, for the walls */
#define TF_SHOTS 14
#define TF_MAG 7
#define TF_COOL 5.0f
#define TF_SPECIAL 10.0f
#define TF_HURT 5
#define TF_BIG 20
#define TF_BLAST 30.0f
enum { TT_GROUND, TT_STEEL, TT_BRICK, TT_BUSH, TT_WATER };
enum { FK_READY, FK_FIGHT, FK_WON, FK_OVER };
enum { FEV_FIRE = 1, FEV_BIG = 2, FEV_HIT = 4, FEV_BLAST = 8, FEV_WALL = 16, FEV_HOT = 32, FEV_COOL = 64, FEV_LOADED = 128, FEV_GO = 256, FEV_ROUND = 512, FEV_END = 1024 };

typedef struct {
    float x, y, a, want, gap, cool, special, think, slip, stuck;   /* gap: to the next shot; cool: the gun is too hot for; special: until it is loaded */
    int16_t hp;
    uint8_t drive, fire, big, bigwas, cpu, rounds;
} tank_t;
typedef struct { float x, y, dx, dy; uint8_t on, by, big; } round_t;
typedef struct {
    tank_t p[2];
    round_t s[TF_SHOTS];
    uint8_t map[TF_ROWS][TF_COLS], hp[TF_ROWS][TF_COLS];
    float t, clock, bx, by, hx, hy;      /* the last blast, and the last hit, for the drawing */
    int16_t hurt[2];
    uint8_t st, level, to, land, score[2], round, win;
    uint32_t rnd;
} fight_t;

static const char *const TF_MAP[4][9] = {   /* the upper half and the middle row; the lower half is it turned round */
    {"....................", "....................", "...BB......SS....b..", "...B........S..bb...", "......BB....S.......",
     "...S..B.............", "...S......BB....b...", "...S....S........b..", ".....B..SSSS..B....."},
    {"........b.....b.....", "..BB..........BB....", "..B......WW....B....", ".........WW.........", "....S....WW....S....",
     "....S....WW....S....", "..b......WW......b..", "..bb...B....B...bb..", ".......B.SS.B......."},
    {".....bb......bbb....", "..b..bb..S...bbb....", "..bb.....S......B...", "..bb..BB......b.B...", "......B...bb..bb....",
     "...S......bb........", "...S..b......S..bb..", "......bb.....S..bb..", "....b...bSSb...b...."},
    {"......B......B......", "..SB..B..SS..B..BS..", "..S.....B..B.....S..", "....BB........BB....", "....B...S..S...B....",
     "..........S.........", "..BBS...B....B..S...", "....S...B....B..S...", "......B..SS..B......"}};

static int tf_tile(const fight_t *g, float x, float y)   /* off the field is steel */
{
    if (x < 0.0f || y < 0.0f || x >= TF_W || y >= TF_H) return TT_STEEL;
    return g->map[(int)y / TF_T][(int)x / TF_T];
}

static int tf_wall(int t) { return t == TT_STEEL || t == TT_BRICK || t == TT_WATER; }

static int tf_room(const fight_t *g, float x, float y)   /* a tank fits here */
{
    static const float D[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {.7f, .7f}, {-.7f, .7f}, {.7f, -.7f}, {-.7f, -.7f}};
    for (int i = 0; i < 8; i++) if (tf_wall(tf_tile(g, x + D[i][0] * TF_R, y + D[i][1] * TF_R))) return 0;
    return 1;
}

static void tf_ready(fight_t *g)
{
    for (int r = 0; r < TF_ROWS; r++)
        for (int c = 0; c < TF_COLS; c++) {
            char ch = r <= 8 ? TF_MAP[g->land][r][c] : TF_MAP[g->land][TF_ROWS - 1 - r][TF_COLS - 1 - c];
            g->map[r][c] = ch == 'S' ? TT_STEEL : ch == 'B' ? TT_BRICK : ch == 'b' ? TT_BUSH : ch == 'W' ? TT_WATER : TT_GROUND;
            g->hp[r][c] = 3;
        }
    for (int s = 0; s < 2; s++) {
        tank_t *p = &g->p[s];
        p->x = s ? TF_W - 18.0f : 18.0f;
        p->y = TF_H * 0.5f;
        p->a = p->want = s ? 270.0f : 90.0f;
        p->gap = p->cool = p->stuck = p->slip = 0.0f;
        p->special = TF_SPECIAL;
        p->think = 0.1f + 0.1f * (float)s;
        p->hp = 100;
        p->rounds = TF_MAG;
        p->drive = p->fire = p->big = 0;
        p->bigwas = 1;
        g->hurt[s] = 0;
    }
    for (int i = 0; i < TF_SHOTS; i++) g->s[i].on = 0;
    g->clock = 0.0f;
    g->st = FK_READY;
    g->t = 1.8f;
}

static void tf_new(fight_t *g, int cpu0, int cpu1, int level, int to, int land, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->to = (uint8_t)to;
    g->land = (uint8_t)land;
    g->score[0] = g->score[1] = g->win = 0;
    g->round = 1;
    g->bx = g->by = g->hx = g->hy = 0.0f;
    g->p[0].cpu = (uint8_t)cpu0;
    g->p[1].cpu = (uint8_t)cpu1;
    tf_ready(g);
}

static void tf_turn(fight_t *g, int s, float d) { if (g->st == FK_FIGHT) g->p[s].want += d; }

static float tf_far(float x, float y) { x = u_abs(x); y = u_abs(y); return x > y ? x + 0.4f * y : y + 0.4f * x; }

static int tf_sees(const fight_t *g, float x, float y, float tx, float ty)       /* a clear shot from one place to another */
{
    float dx = tx - x, dy = ty - y;
    int n = (int)(tf_far(dx, dy) / 4.0f) + 1;
    for (int i = 1; i < n; i++) {
        int t = tf_tile(g, x + dx * (float)i / (float)n, y + dy * (float)i / (float)n);
        if (t == TT_STEEL || t == TT_BRICK) return 0;
    }
    return 1;
}

/* the first step of the shortest way, over tiles, to where a tank wants to be: at the other one, or out of its sight */
static int tf_route(const fight_t *g, int s, int hide, float *x, float *y)
{
    static const int8_t D[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    const tank_t *p = &g->p[s], *o = &g->p[!s];
    int16_t from[TF_ROWS * TF_COLS], list[TF_ROWS * TF_COLS];
    int at = 0, have = 0, start = (int)p->y / TF_T * TF_COLS + (int)p->x / TF_T, goal = (int)o->y / TF_T * TF_COLS + (int)o->x / TF_T, end = -1;
    for (int i = 0; i < TF_ROWS * TF_COLS; i++) from[i] = -1;
    from[start] = (int16_t)start;
    list[have++] = (int16_t)start;
    while (at < have && end < 0) {
        int n = list[at++], c = n % TF_COLS, r = n / TF_COLS;
        if (hide ? n != start && !tf_sees(g, ((float)c + 0.5f) * TF_T, ((float)r + 0.5f) * TF_T, o->x, o->y) : n == goal) { end = n; break; }
        for (int d = 0; d < 4; d++) {
            int cc = c + D[(d + s) & 3][0], rr = r + D[(d + s) & 3][1], m = rr * TF_COLS + cc;
            if (cc < 0 || rr < 0 || cc >= TF_COLS || rr >= TF_ROWS || from[m] >= 0 || tf_wall(g->map[rr][cc])) continue;
            from[m] = (int16_t)n;
            list[have++] = (int16_t)m;
        }
    }
    if (end < 0 || end == start) return 0;
    while (from[end] != start) end = from[end];
    *x = ((float)(end % TF_COLS) + 0.5f) * TF_T;
    *y = ((float)(end / TF_COLS) + 0.5f) * TF_T;
    return 1;
}

static void tf_think(fight_t *g, int s)  /* a computer driver */
{
    static const float LOOK[3] = {0.45f, 0.28f, 0.16f}, OFF[3] = {34.0f, 21.0f, 11.0f}, KEEN[3] = {-0.1f, 0.4f, 0.8f};
    tank_t *p = &g->p[s], *o = &g->p[!s];
    float dx = o->x - p->x, dy = o->y - p->y, far = tf_far(dx, dy), to = p->want, off, x, y;
    int sees;
    p->big = 0;
    if ((p->think -= STEP) > 0.0f) return;
    p->think = LOOK[g->level] * (1.0f + 0.3f * u_rand(&g->rnd));
    p->slip = OFF[g->level] * u_rand(&g->rnd);
    p->drive = p->fire = 0;
    sees = tf_sees(g, p->x, p->y, o->x, o->y);
    if (p->cool > 0.8f && g->level && tf_route(g, s, 1, &x, &y)) {       /* a hot gun: out of the way (EASY stands there) */
        to = dr_face(x - p->x, y - p->y);
        p->drive = 1;
    } else if (sees && far < 170.0f) {
        if (o->drive) {                                  /* where it will be */
            dx += dr_sin(o->a) * 40.0f * far / 150.0f * (g->level ? 1.0f : 0.3f);
            dy -= dr_cos(o->a) * 40.0f * far / 150.0f * (g->level ? 1.0f : 0.3f);
        }
        to = dr_face(dx, dy) + p->slip;
        off = to - p->a;
        while (off > 180.0f) off -= 360.0f;
        while (off < -180.0f) off += 360.0f;
        if (u_abs(off) < 9.0f + 400.0f / (far + 10.0f) && u_rand(&g->rnd) < KEEN[g->level]) {     /* it doesn't always dare */
            p->fire = 1;
            if (p->special <= 0.0f && far > 34.0f) { p->big = 1; p->bigwas = 0; }
        }
        p->drive = far > 70.0f || (g->level && u_rand(&g->rnd) > 0.3f && far > 40.0f);
    } else if (tf_route(g, s, 0, &x, &y)) {
        to = dr_face(x - p->x, y - p->y);
        p->drive = 1;
    } else {                                             /* walled in: through the brick */
        to = dr_face(dx, dy);
        p->fire = p->drive = 1;
    }
    off = to - p->a;
    while (off > 180.0f) off -= 360.0f;
    while (off < -180.0f) off += 360.0f;
    if (p->drive && u_abs(off) > 50.0f) p->drive = 0;    /* turns first */
    p->want = p->a + off;
}

static uint32_t tf_hurt(fight_t *g, int s, int by)
{
    tank_t *p = &g->p[s];
    p->hp = (int16_t)(p->hp - by);
    if (p->hp < 0) p->hp = 0;
    g->hurt[s] = (int16_t)(g->hurt[s] + by);
    g->hx = p->x;
    g->hy = p->y;
    return FEV_HIT;
}

static uint32_t tf_burst(fight_t *g, round_t *b, int hit)        /* a round lands; hit: 1 + the tank it struck, or 0 */
{
    int c = (int)b->x / TF_T, r = (int)b->y / TF_T;
    b->on = 0;
    if (!b->big) {
        if (hit) return tf_hurt(g, hit - 1, TF_HURT);
        if (b->x >= 0.0f && b->y >= 0.0f && c < TF_COLS && r < TF_ROWS && g->map[r][c] == TT_BRICK && --g->hp[r][c] == 0) { g->map[r][c] = TT_GROUND; return FEV_WALL; }
        return 0;
    }
    g->bx = b->x;
    g->by = b->y;
    for (int j = 0; j < TF_ROWS; j++)
        for (int i = 0; i < TF_COLS; i++)
            if ((g->map[j][i] == TT_BRICK || g->map[j][i] == TT_BUSH) && tf_far(((float)i + 0.5f) * TF_T - b->x, ((float)j + 0.5f) * TF_T - b->y) < 22.0f) g->map[j][i] = TT_GROUND;
    for (int s = 0; s < 2; s++) {                        /* its own tank too, if it is too close */
        float d = tf_far(g->p[s].x - b->x, g->p[s].y - b->y);
        if (hit == s + 1) tf_hurt(g, s, TF_BIG);
        else if (d < TF_BLAST) tf_hurt(g, s, (int)((float)TF_BIG * (1.0f - 0.7f * d / TF_BLAST)));
    }
    return FEV_BLAST;
}

static uint32_t tf_shoot(fight_t *g, int s, int big)
{
    tank_t *p = &g->p[s];
    for (int i = 0; i < TF_SHOTS; i++) {
        round_t *b = &g->s[i];
        if (b->on) continue;
        b->on = 1;
        b->by = (uint8_t)s;
        b->big = (uint8_t)big;
        b->dx = dr_sin(p->a);
        b->dy = -dr_cos(p->a);
        b->x = p->x + b->dx * 6.0f;                      /* (from inside the tank, so a wall it touches is hit) */
        b->y = p->y + b->dy * 6.0f;
        p->gap = 0.3f;
        if (big) { p->special = TF_SPECIAL; return FEV_BIG; }
        if (--p->rounds == 0) { p->cool = TF_COOL; return FEV_FIRE | FEV_HOT; }
        return FEV_FIRE;
    }
    return 0;
}

static uint32_t tf_step(fight_t *g)
{
    uint32_t ev = 0;
    if (g->st == FK_OVER) return 0;
    if (g->st == FK_READY) {
        if ((g->t -= STEP) > 0.0f) return 0;
        g->st = FK_FIGHT;
        return FEV_GO;
    }
    g->clock += STEP;
    for (int s = 0; s < 2; s++) {
        tank_t *p = &g->p[s];
        float nx, ny;
        if (!p->hp || g->st != FK_FIGHT) continue;
        if (p->cpu) tf_think(g, s);
        p->a += u_clamp(p->want - p->a, -1.1f, 1.1f);    /* 275 degrees a second at most */
        if (p->a == p->want) {
            while (p->a >= 360.0f) p->a -= 360.0f;
            while (p->a < 0.0f) p->a += 360.0f;
            p->want = p->a;
        }
        if (p->gap > 0.0f) p->gap -= STEP;
        if (p->cool > 0.0f && (p->cool -= STEP) <= 0.0f) { p->cool = 0.0f; p->rounds = TF_MAG; ev |= FEV_COOL; }
        if (p->special > 0.0f && (p->special -= STEP) <= 0.0f) { p->special = 0.0f; ev |= FEV_LOADED; }
        if (p->big && !p->bigwas && p->special <= 0.0f) ev |= tf_shoot(g, s, 1);
        p->bigwas = p->big;
        if (p->fire && p->gap <= 0.0f && p->cool <= 0.0f) ev |= tf_shoot(g, s, 0);
        if (!p->drive) continue;
        nx = p->x + dr_sin(p->a) * 40.0f * STEP;         /* along a wall it slides */
        ny = p->y - dr_cos(p->a) * 40.0f * STEP;
        if (tf_room(g, nx, p->y) && tf_far(nx - g->p[!s].x, p->y - g->p[!s].y) > 13.0f) p->x = nx;
        else if (p->cpu) p->y += (((float)((int)p->y / TF_T) + 0.5f) * TF_T > p->y ? 0.06f : -0.06f) * (float)tf_room(g, p->x, p->y + (((float)((int)p->y / TF_T) + 0.5f) * TF_T > p->y ? 0.06f : -0.06f));
        if (tf_room(g, p->x, ny) && tf_far(p->x - g->p[!s].x, ny - g->p[!s].y) > 13.0f) p->y = ny;
        else if (p->cpu) p->x += (((float)((int)p->x / TF_T) + 0.5f) * TF_T > p->x ? 0.06f : -0.06f) * (float)tf_room(g, p->x + (((float)((int)p->x / TF_T) + 0.5f) * TF_T > p->x ? 0.06f : -0.06f), p->y);
    }
    for (int i = 0; i < TF_SHOTS; i++) {
        round_t *b = &g->s[i];
        tank_t *o;
        int t;
        if (!b->on) continue;
        b->x += b->dx * (b->big ? 120.0f : 155.0f) * STEP;
        b->y += b->dy * (b->big ? 120.0f : 155.0f) * STEP;
        o = &g->p[!b->by];
        t = tf_tile(g, b->x, b->y);
        if (o->hp && tf_far(o->x - b->x, o->y - b->y) < 8.5f) ev |= tf_burst(g, b, 1 + !b->by);
        else if (t == TT_STEEL || t == TT_BRICK) ev |= tf_burst(g, b, 0);
    }
    if (g->st == FK_FIGHT) {
        if (g->p[0].hp && g->p[1].hp) return ev;
        if (g->p[0].hp || g->p[1].hp) g->score[!g->p[0].hp]++;   /* (both at once: nobody's) */
        g->st = FK_WON;
        g->t = 2.2f;
        return ev | FEV_ROUND;
    }
    if ((g->t -= STEP) > 0.0f) return ev;
    for (int s = 0; s < 2; s++) if (g->score[s] >= g->to) { g->win = (uint8_t)(1 + s); g->st = FK_OVER; return ev | FEV_END; }
    g->round++;
    tf_ready(g);
    return ev;
}
