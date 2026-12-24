/* SPDX-License-Identifier: GPL-3.0-or-later
 * TRENCH: the rules. A submarine sinks down a trench that narrows; the view goes down with it. Mines and jellyfish
 * are in the way, stone doors close the trench until torpedoes break them, and air comes from bubbles. Pearls lie in
 * trails, each worth more than the last until one is missed. Islands of rock part it into two channels. */
#pragma once
#include "../util.h"

#define TR_ROW 8                         /* the walls are 8 pixels a row */
#define TR_NROW 64                       /* rows kept, a ring */
#define TR_NOBJ 26
#define TR_NSHOT 3
#define TR_SY 48.0f                      /* the submarine's middle on the screen */
#define TR_AIR 24.0f                     /* seconds of air; a bubble fills it up */
#define TR_LOW 8.0f                      /* so little is left that it warns */
#define TR_DOOR 110                      /* a door every so many rows */
enum { OB_NONE, OB_MINE, OB_JELLY, OB_AIR, OB_DOOR, OB_PEARL };
enum { TEV_SHOT = 1, TEV_BOOM = 2, TEV_AIR = 4, TEV_CRASH = 8, TEV_KNOCK = 16, TEV_DOOR = 32, TEV_END = 64, TEV_PEARL = 128, TEV_LOW = 256 };

typedef struct { float x, y, vx; uint8_t kind, hp; } ob_t;   /* y: in the trench, not on the screen */
typedef struct { float x, y; uint8_t on; } shot_t;
typedef struct {
    float x, want, top, v, air, safe, cool;   /* top: how deep the screen's top is; safe: unhurt for */
    uint8_t wl[TR_NROW], wr[TR_NROW];    /* the walls' edges */
    uint8_t il[TR_NROW], ir[TR_NROW];    /* an island's; 0: none in this row */
    float w, isle_off;                   /* the trench's width now */
    int32_t isle_top, isle_end, next_isle;
    ob_t o[TR_NOBJ];
    shot_t s[TR_NSHOT];
    float mid, lean;                     /* the trench being made */
    int32_t made, next_ob, next_air;     /* rows made; the rows the next things come at */
    uint32_t points, rnd;
    float trail_x;
    uint8_t level, hulls, gear, fire, over, trail, streak;   /* trail: pearls still to lay; streak: pearls in a row */
} trench_t;

static int32_t tr_row(float y) { return (int32_t)y / TR_ROW; }

static void tr_add(trench_t *g, int kind, float x, int32_t row)
{
    for (int i = 0; i < TR_NOBJ; i++)
        if (g->o[i].kind == OB_NONE) {
            ob_t *o = &g->o[i];
            o->kind = (uint8_t)kind;
            o->x = x;
            o->y = (float)(row * TR_ROW + TR_ROW / 2);
            o->vx = kind == OB_JELLY ? (u_next(&g->rnd) & 1024u ? 26.0f : -26.0f) : 0.0f;
            o->hp = kind == OB_DOOR ? 3 : 1;
            return;
        }
}

static float tr_spot(trench_t *g, int32_t r, float half, float edge)   /* a place across the row: beside an island, in one channel */
{
    float l = (float)g->il[r % TR_NROW], h = (float)g->ir[r % TR_NROW], u = u_rand(&g->rnd);
    if (h <= 0.0f) return g->mid + u * (half - edge);
    return (u > 0.0f ? g->mid + half + h : g->mid - half + l) * 0.5f;
}

static void tr_make(trench_t *g)         /* the next row of the trench */
{
    static const float WIDE[3] = {176.0f, 158.0f, 142.0f}, CHAN[3] = {46.0f, 40.0f, 36.0f};   /* an island's channels */
    int32_t r = g->made++, door = r % TR_DOOR, i = r % TR_NROW;
    float w = WIDE[g->level] - (float)(r > 1200 ? 1200 : r) * 0.045f, half;
    int near_door = r >= TR_DOOR - 12 && (door >= TR_DOOR - 12 || door < 6), isle;
    if (r >= g->next_isle && r >= g->isle_end) {         /* an island, clear of the doors */
        int32_t len = 16 + (int32_t)((u_next(&g->rnd) >> 9) % 14u);
        if (door >= 12 && door + len < TR_DOOR - 16) {
            g->isle_top = r;
            g->isle_end = r + len;
            g->isle_off = 9.0f * u_rand(&g->rnd);
            g->next_isle = g->isle_end + 20 + (int32_t)((u_next(&g->rnd) >> 9) % 16u);
        }
    }
    isle = r < g->isle_end;
    if (near_door) w = 84.0f;
    else if (r >= g->isle_top - 1 && r < g->isle_end + 1 && w < 2.0f * CHAN[g->level] + 40.0f)
        w = 2.0f * CHAN[g->level] + 40.0f;               /* deep down it widens to let an island in */
    g->w += u_clamp(w - g->w, -9.0f, 9.0f);
    half = g->w * 0.5f;
    if (r > 14 && r % 6 == 0)
        g->lean = u_rand(&g->rnd) * (isle ? 2.0f : 4.5f);
    if (near_door) g->lean = 0.0f;
    g->mid += g->lean;
    if (g->mid < half + 8.0f) { g->mid = half + 8.0f; g->lean = u_abs(g->lean); }
    if (g->mid > 232.0f - half) { g->mid = 232.0f - half; g->lean = -u_abs(g->lean); }
    g->wl[i] = (uint8_t)(g->mid - half + 3.0f * u_rand(&g->rnd));
    g->wr[i] = (uint8_t)(g->mid + half + 3.0f * u_rand(&g->rnd));
    g->il[i] = g->ir[i] = 0;
    if (isle) {                                          /* pointed at both ends */
        int32_t in = r - g->isle_top, out = g->isle_end - 1 - r;
        float wide = 4.0f + 5.0f * (float)(in < out ? in : out), most = 0.5f * g->w - CHAN[g->level], c = g->mid + g->isle_off * 0.5f;
        wide = u_clamp(wide, 3.0f, u_clamp(most, 5.0f, 30.0f));      /* (half its width) */
        c = u_clamp(c, g->mid - half + CHAN[g->level] + wide - 4.0f, g->mid + half - CHAN[g->level] - wide + 4.0f);
        g->il[i] = (uint8_t)(c - wide + 1.5f * u_rand(&g->rnd));
        g->ir[i] = (uint8_t)(c + wide + 1.5f * u_rand(&g->rnd));
    }
    if (g->trail && !(r & 1)) {
        float x;
        g->trail--;
        g->trail_x = u_clamp(g->trail_x + 9.0f * u_rand(&g->rnd), 12.0f - half, half - 12.0f);
        x = g->mid + g->trail_x * 0.8f;
        if (isle) x = (g->trail_x > 0.0f ? g->mid + half + (float)g->ir[i] : g->mid - half + (float)g->il[i]) * 0.5f;
        tr_add(g, OB_PEARL, x, r);
    }
    if (r >= TR_DOOR && door == 0)
        tr_add(g, OB_DOOR, g->mid, r);
    else if (!near_door && r >= g->next_air) {
        tr_add(g, OB_AIR, tr_spot(g, r, half, 22.0f), r);
        g->next_air = r + 84;
        g->next_ob = r + 5;
    } else if (!near_door && r >= g->next_ob) {
        g->next_ob = r + 10 - g->level * 2 + (int32_t)(3.0f * u_rand(&g->rnd));
        if (!g->trail && u_rand(&g->rnd) > 0.4f) {
            g->trail = 6;
            g->trail_x = u_rand(&g->rnd) * (half - 14.0f);
            g->next_ob = r + 16;
        } else if (!isle || r - g->isle_top > 5)         /* never where an island begins; beside one, only mines */
            tr_add(g, !isle && u_rand(&g->rnd) > 0.2f ? OB_JELLY : OB_MINE, tr_spot(g, r, half, 18.0f), r);
    }
}

static void tr_new(trench_t *g, int level, int hulls, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->level = (uint8_t)level;
    g->hulls = (uint8_t)hulls;
    g->x = g->want = g->mid = 120.0f;
    g->top = g->v = g->lean = g->cool = 0.0f;
    g->air = TR_AIR;
    g->safe = 1.0f;
    g->made = 0;
    g->w = 176.0f;
    g->isle_top = g->isle_end = 0;
    g->isle_off = 0.0f;
    g->next_isle = 34;
    g->next_ob = 24;
    g->next_air = 50;
    g->points = 0;
    g->gear = 1;
    g->fire = g->over = g->trail = g->streak = 0;
    g->trail_x = 0.0f;
    for (int i = 0; i < TR_NOBJ; i++) g->o[i].kind = OB_NONE;
    for (int i = 0; i < TR_NSHOT; i++) g->s[i].on = 0;
    while (g->made < 32) tr_make(g);
}

static void tr_steer(trench_t *g, float dx) { g->want = u_clamp(g->want + dx, 8.0f, 232.0f); }

static uint32_t tr_crash(trench_t *g)
{
    int32_t r;
    if (g->safe > 0.0f)
        return 0;
    if (--g->hulls == 0) {
        g->over = 1;
        return TEV_CRASH | TEV_END;
    }
    g->safe = 2.0f;                      /* back to the middle of the trench, with air, and what is close is gone */
    g->air = TR_AIR;
    g->streak = 0;
    r = tr_row(g->top + TR_SY + 24.0f) % TR_NROW;
    g->x = g->want = (float)(g->wl[r] + (g->ir[r] ? g->il[r] : g->wr[r])) * 0.5f;
    for (int i = 0; i < TR_NOBJ; i++)
        if (g->o[i].kind != OB_DOOR && g->o[i].y < g->top + 150.0f) g->o[i].kind = OB_NONE;
    return TEV_CRASH;
}

static uint32_t tr_step(trench_t *g)
{
    static const float GEAR[3] = {40.0f, 62.0f, 92.0f}, MUL[3] = {0.85f, 1.0f, 1.2f};
    uint32_t ev = 0;
    float sy, x0 = g->top;
    int32_t r;
    if (g->over)
        return 0;
    g->v += (GEAR[g->gear] * MUL[g->level] - g->v) * 0.01f;
    g->top += g->v * STEP;
    if (tr_row(g->top) != tr_row(x0)) g->points++;       /* a point a row */
    sy = g->top + TR_SY;
    g->x += u_clamp((g->want - g->x) * 0.08f, -1.2f, 1.2f);
    while (g->made < tr_row(g->top) + 34) tr_make(g);
    if (g->safe > 0.0f) g->safe -= STEP;
    if (g->cool > 0.0f) g->cool -= STEP;
    if (g->fire && g->cool <= 0.0f)
        for (int i = 0; i < TR_NSHOT; i++)
            if (!g->s[i].on) {
                g->s[i].on = 1;
                g->s[i].x = g->x;
                g->s[i].y = sy + 12.0f;
                g->cool = 0.28f;
                ev |= TEV_SHOT;
                break;
            }
    for (int i = 0; i < TR_NSHOT; i++) {
        shot_t *s = &g->s[i];
        if (!s->on) continue;
        s->y += (g->v + 190.0f) * STEP;
        r = tr_row(s->y) % TR_NROW;
        if (s->y > g->top + 244.0f || s->x < (float)g->wl[r] || s->x > (float)g->wr[r]
            || (g->ir[r] && s->x > (float)g->il[r] && s->x < (float)g->ir[r])) s->on = 0;
    }
    r = tr_row(sy) % TR_NROW;
    if (g->x - 7.0f < (float)g->wl[r] || g->x + 7.0f > (float)g->wr[r]
        || (g->ir[r] && g->x + 6.0f > (float)g->il[r] && g->x - 6.0f < (float)g->ir[r])) ev |= tr_crash(g);
    for (int i = 0; i < TR_NOBJ && !g->over; i++) {
        ob_t *o = &g->o[i];
        float w = o->kind == OB_DOOR ? 200.0f : 8.0f, dy = o->y - sy;
        if (o->kind == OB_NONE) continue;
        if (o->y < g->top - 12.0f) {
            if (o->kind == OB_PEARL) g->streak = 0;
            o->kind = OB_NONE;
            continue;
        }
        if (o->vx != 0.0f && o->y < g->top + 236.0f) {   /* a jellyfish goes from wall to wall */
            r = tr_row(o->y) % TR_NROW;
            o->x += o->vx * STEP;
            if (o->x < (float)g->wl[r] + 9.0f) o->vx = u_abs(o->vx);
            if (o->x > (float)g->wr[r] - 9.0f) o->vx = -u_abs(o->vx);
            if (g->ir[r] && o->x > (float)g->il[r] - 9.0f && o->x < (float)g->ir[r] + 9.0f)
                o->vx = o->x * 2.0f < (float)(g->il[r] + g->ir[r]) ? -u_abs(o->vx) : u_abs(o->vx);
        }
        if (o->kind != OB_AIR && o->kind != OB_PEARL)
            for (int k = 0; k < TR_NSHOT; k++)
                if (g->s[k].on && u_abs(g->s[k].y - o->y) < 9.0f && u_abs(g->s[k].x - o->x) < w + 2.0f) {
                    g->s[k].on = 0;
                    if (--o->hp) { ev |= TEV_KNOCK; break; }
                    g->points += o->kind == OB_DOOR ? 50u : o->kind == OB_JELLY ? 15u : 10u;
                    ev |= o->kind == OB_DOOR ? TEV_DOOR : TEV_BOOM;
                    o->kind = OB_NONE;
                    break;
                }
        if (o->kind == OB_NONE || u_abs(dy) > 14.0f || u_abs(o->x - g->x) > w + 5.0f) continue;
        if (o->kind == OB_AIR) {
            o->kind = OB_NONE;
            g->air = TR_AIR;
            g->points += 5u;
            ev |= TEV_AIR;
        } else if (o->kind == OB_PEARL) {
            o->kind = OB_NONE;
            if (g->streak < 10u) g->streak++;
            g->points += 2u * g->streak;
            ev |= TEV_PEARL;
        } else {
            if (o->kind == OB_DOOR) { g->safe = 0.0f; o->kind = OB_NONE; }   /* a door is not slipped through unhurt */
            ev |= tr_crash(g);
        }
    }
    if (!g->over && g->air < TR_LOW && (int32_t)(g->air + STEP) != (int32_t)g->air) ev |= TEV_LOW;   /* each second */
    if (!g->over && (g->air -= STEP) <= 0.0f) {
        g->safe = 0.0f;
        ev |= tr_crash(g);
    }
    return ev;
}

/* the title page's pilot, and the tests': it makes for the middle of the trench ahead, around things and to the air */
static void tr_pilot(trench_t *g)
{
    int32_t r = tr_row(g->top + TR_SY + 20.0f) % TR_NROW;
    float sy = g->top + TR_SY, l = (float)g->wl[r] + 14.0f, h = (float)g->wr[r] - 14.0f, to = (l + h) * 0.5f, near = 1e9f;
    float il = 999.0f, ir = 0.0f, first = 999.0f, by = g->x;
    for (int32_t q = tr_row(sy - 8.0f); q < tr_row(sy + 130.0f); q++)
        if (g->ir[q % TR_NROW]) {                        /* an island ahead: its widest */
            if (first > 998.0f) first = (float)(q * TR_ROW) - sy;
            if ((float)g->il[q % TR_NROW] < il) il = (float)g->il[q % TR_NROW];
            if ((float)g->ir[q % TR_NROW] > ir) ir = (float)g->ir[q % TR_NROW];
        }
    if (ir > 0.0f) {
        for (int i = 0; i < TR_NOBJ; i++)                /* the side the air is on, while there is time to choose */
            if (g->o[i].kind == OB_AIR && g->o[i].y > sy && first > 50.0f) by = g->o[i].x;
        if (by * 2.0f < il + ir) { if (h > il - 11.0f) h = il - 11.0f; }
        else if (l < ir + 11.0f) l = ir + 11.0f;
        to = (l + h) * 0.5f;
    }
    g->fire = 0;
    for (int i = 0; i < TR_NOBJ; i++) {
        const ob_t *o = &g->o[i];
        float dy = o->y - sy, dx = o->x - g->x;
        if (o->kind == OB_NONE || dy < -14.0f || dy > 120.0f) continue;
        if (o->kind == OB_DOOR || (o->kind != OB_AIR && o->kind != OB_PEARL && u_abs(dx) < 12.0f)) g->fire = 1;
        if (o->kind == OB_DOOR || dy > near) continue;
        if (o->kind == OB_AIR || o->kind == OB_PEARL) { if (o->kind == OB_AIR || dy > -4.0f) { to = o->x; near = dy; } }
        else if (dy < 60.0f && u_abs(dx) < 26.0f) { to = o->x - l > h - o->x ? o->x - 28.0f : o->x + 28.0f; near = dy; }
    }
    g->want = u_clamp(to, l, h);
}
