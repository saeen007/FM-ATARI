/* SPDX-License-Identifier: GPL-3.0-or-later
 * MOTHS: the rules. A gecko on a post at each side climbs up and down and shoots its tongue across, as far as its
 * trigger is held; what it catches counts once it is reeled in. Gold moths are worth 3; a wasp stings. */
#pragma once
#include "../util.h"

#define MO_NBUG 7
#define MO_X0 24.0f                      /* the left gecko's mouth; the right one's is 240 less it */
#define MO_REACH 150.0f
enum { BUG_MOTH, BUG_GOLD, BUG_WASP };
enum { MEV_FLICK = 1, MEV_CATCH = 2, MEV_POINT = 4, MEV_STING = 8, MEV_END = 16 };

typedef struct { float x, y, vx, vy, turn, away; uint8_t kind; int8_t by; } bug_t;   /* away: until it comes; by: the tongue it is stuck to, or -1 */
typedef struct {
    float y, want, len, stun, think, miss;     /* the mouth's height; the tongue's length; dazed for; a computer player's next look, and its misjudgement */
    uint8_t out, trig, was, cpu;         /* out: 1 growing, 2 coming back */
    int8_t goal;
    uint16_t score;
} gecko_t;
typedef struct {
    gecko_t k[2];
    bug_t b[MO_NBUG];
    float h, left;                       /* the field's height; seconds to go */
    uint8_t level, wasps, over;
    uint32_t rnd;
} moths_t;

static float mo_tip(const moths_t *g, int s) { return s ? 240.0f - MO_X0 - g->k[1].len : MO_X0 + g->k[0].len; }

static void mo_bug(moths_t *g, int i, float away)
{
    bug_t *b = &g->b[i];
    uint32_t r = u_next(&g->rnd) >> 8;
    b->kind = (uint8_t)(i < g->wasps ? BUG_WASP : r % 6u == 0u ? BUG_GOLD : BUG_MOTH);
    b->x = 120.0f + 60.0f * u_rand(&g->rnd);
    b->y = -8.0f;
    b->vx = b->vy = b->turn = 0.0f;
    b->away = away;
    b->by = -1;
}

static void mo_new(moths_t *g, float h, int cpu0, int cpu1, int level, float secs, int wasps, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->h = h;
    g->left = secs;
    g->level = (uint8_t)level;
    g->wasps = (uint8_t)wasps;
    g->over = 0;
    for (int s = 0; s < 2; s++) {
        gecko_t *k = &g->k[s];
        k->y = k->want = h * 0.5f;
        k->len = k->stun = k->miss = 0.0f;
        k->think = 1.0f;
        k->out = k->trig = k->was = 0;
        k->cpu = (uint8_t)(s ? cpu1 : cpu0);
        k->goal = -1;
        k->score = 0;
    }
    for (int i = 0; i < MO_NBUG; i++)
        mo_bug(g, i, 0.4f * (float)i);
}

static void mo_move(moths_t *g, int s, float dy) { g->k[s].want = u_clamp(g->k[s].want + dy, 18.0f, g->h - 22.0f); }

static void mo_think(moths_t *g, int s)  /* a computer player: pick a bug, climb to it, shoot when level with it */
{
    static const float LOOK[3] = {0.7f, 0.45f, 0.25f}, SPEED[3] = {45.0f, 65.0f, 95.0f}, MISS[3] = {17.0f, 13.0f, 10.0f};
    gecko_t *k = &g->k[s];
    float m = SPEED[g->level] * STEP;
    if ((k->think -= STEP) <= 0.0f && !k->out) {
        float bestd = 1e9f;
        k->think = LOOK[g->level];
        k->goal = -1;
        k->miss = u_rand(&g->rnd) * MISS[g->level];
        for (int i = 0; i < MO_NBUG; i++) {
            const bug_t *b = &g->b[i];
            float dx = s ? 240.0f - MO_X0 - b->x : b->x - MO_X0, d = u_abs(b->y - k->y) + dx * 0.3f;
            if (b->kind == BUG_GOLD) d *= 0.5f;
            if (b->away <= 0.0f && b->by < 0 && b->kind != BUG_WASP && dx < MO_REACH && b->y > 14.0f && d < bestd) {
                bestd = d;
                k->goal = (int8_t)i;
            }
        }
    }
    k->trig = 0;
    if (k->goal >= 0) {
        const bug_t *b = &g->b[k->goal];
        float dx = s ? 240.0f - MO_X0 - b->x : b->x - MO_X0, to = b->y + b->vy * dx / 330.0f + k->miss;
        k->y += u_clamp(u_clamp(to, 18.0f, g->h - 22.0f) - k->y, -m, m);
        k->want = k->y;
        k->trig = (uint8_t)(k->out ? k->len < dx + 8.0f : u_abs(to - k->y) < 4.0f);
        if (b->by >= 0 || b->away > 0.0f)
            k->goal = -1;
    }
}

static uint32_t mo_step(moths_t *g)
{
    uint32_t ev = 0;
    if (g->over)
        return 0;
    for (int i = 0; i < MO_NBUG; i++) {
        static const float FAST[3] = {38.0f, 52.0f, 70.0f};
        bug_t *b = &g->b[i];
        if (b->away > 0.0f) { b->away -= STEP; continue; }
        if (b->by >= 0) continue;                        /* on a tongue: moved with it, below */
        if ((b->turn -= STEP) <= 0.0f) {                 /* it flutters: a new way now and then, always a bit to the lantern */
            float v = FAST[g->level] * (b->kind == BUG_MOTH ? 1.0f : 1.35f);
            b->turn = 0.35f + 0.25f * u_rand(&g->rnd);
            b->vx = v * u_rand(&g->rnd) + (120.0f - b->x) * 0.25f;
            b->vy = v * u_rand(&g->rnd) + (g->h * 0.5f - b->y) * 0.2f;
        }
        b->x = u_clamp(b->x + b->vx * STEP, 46.0f, 194.0f);
        b->y = u_clamp(b->y + b->vy * STEP, -8.0f, g->h - 24.0f);
    }
    for (int s = 0; s < 2; s++) {
        gecko_t *k = &g->k[s];
        if (k->stun > 0.0f) {
            k->stun -= STEP;
            k->trig = 0;
            k->want = k->y;
        } else if (k->cpu)
            mo_think(g, s);
        else if (!k->out)
            k->y += (k->want - k->y) * 0.14f;
        else
            k->want = k->y;                              /* it holds still while its tongue is out */
        if (k->trig && !k->was && !k->out) { k->out = 1; ev |= MEV_FLICK; }
        k->was = k->trig;
        if (k->out == 1) {
            k->len += 330.0f * STEP;
            if (!k->trig || k->len >= MO_REACH) k->out = 2;
            for (int i = 0; i < MO_NBUG; i++) {
                bug_t *b = &g->b[i];
                if (b->away > 0.0f || b->by >= 0 || u_abs(b->x - mo_tip(g, s)) > 7.0f || u_abs(b->y - k->y) > 8.0f)
                    continue;
                k->out = 2;
                if (b->kind == BUG_WASP) { k->stun = 1.5f; ev |= MEV_STING; mo_bug(g, i, 2.0f); }
                else { b->by = (int8_t)s; ev |= MEV_CATCH; }
                break;
            }
        } else if (k->out == 2) {
            k->len -= 260.0f * STEP;
            if (k->len <= 0.0f) k->len = 0.0f;
        }
        for (int i = 0; i < MO_NBUG; i++) {
            bug_t *b = &g->b[i];
            if (b->by != s) continue;
            b->x = mo_tip(g, s);
            b->y = k->y;
            if (k->len <= 0.0f) {
                k->score = (uint16_t)(k->score + (b->kind == BUG_GOLD ? 3 : 1));
                ev |= MEV_POINT;
                mo_bug(g, i, 1.0f + 0.6f * u_rand(&g->rnd));
            }
        }
        if (k->out == 2 && k->len <= 0.0f) {
            static const float REST[3] = {2.0f, 1.0f, 0.4f};
            k->out = 0;
            k->think = REST[g->level];                   /* (a computer player takes a breath) */
            k->goal = -1;
        }
    }
    if ((g->left -= STEP) <= 0.0f) { g->left = 0.0f; g->over = 1; ev |= MEV_END; }
    return ev;
}
