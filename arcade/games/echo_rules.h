/* SPDX-License-Identifier: GPL-3.0-or-later
 * ECHO: the rules. Two owls on facing cliffs. One calls a tune, the other sings it back; a wrong note, or none, costs
 * a heart. Two players: they call in turn, and once both have, the tunes get a note longer. One player: the FM-1 calls
 * the same tune over and over, a note longer each time. Pitches are 0..11 from F; side 0 is left, 1 right. */
#pragma once
#include "../util.h"

#define EC_MAX 32                        /* a tune's notes at most */
#define EC_PATIENCE 6.0f                 /* seconds to find the next note */
enum { EK_READY, EK_CALL, EK_ANSWER, EK_GOOD, EK_MISS, EK_OVER };
enum { HEV_NOTE = 1, HEV_TURN = 2, HEV_GOOD = 4, HEV_MISS = 8, HEV_END = 16, HEV_FILL = 32 };
#define EC_WHITE 0xAD5u                  /* the white keys among F .. E: F G A B C D E */

typedef struct {
    float t, gap;                        /* until the state moves on, or patience ends; between the FM-1's notes */
    uint8_t tune[EC_MAX], n, at;         /* the tune, its length, the next note */
    uint8_t st, caller, two, level, whites, win;   /* win: 1 + the winner, when it is over */
    uint8_t hearts[2], last, side;       /* the note just sung, and who sang it */
    uint16_t turn;
    uint32_t points, rnd;
} echo_t;

static int ec_ok(const echo_t *g, int p) { return p >= 0 && p < 12 && (!g->whites || EC_WHITE >> p & 1); }

static uint8_t ec_think(echo_t *g, int i)                /* a next note near the last, so that it is a tune */
{
    int p = i ? g->tune[i - 1] : 7, q, tries = 0;
    do {
        int d = 1 + (int)((u_next(&g->rnd) >> 9) % 5u);
        q = u_rand(&g->rnd) > 0.0f ? p + d : p - d;
        if (!i || (++tries > 30)) q = (int)((u_next(&g->rnd) >> 9) % 12u);
    } while (!ec_ok(g, q) || (i > 1 && q == g->tune[i - 2] && tries < 6));
    return (uint8_t)q;
}

static int ec_human(const echo_t *g, int side) { return g->two || side == 0; }

static void ec_ready(echo_t *g, float t) { g->st = EK_READY; g->at = 0; g->t = t; }

static void ec_new(echo_t *g, int two, int level, int hearts, int whites, uint32_t rnd)
{
    g->rnd = rnd ? rnd : 1u;
    g->two = (uint8_t)two;
    g->level = (uint8_t)level;
    g->whites = (uint8_t)whites;
    g->hearts[0] = g->hearts[1] = (uint8_t)hearts;
    g->n = 2;
    g->turn = 0;
    g->points = 0;
    g->win = g->last = g->side = 0;
    g->caller = two ? (uint8_t)(u_rand(&g->rnd) > 0.0f) : 1u;
    g->gap = 0.5f;
    for (int i = 0; i < g->n; i++) g->tune[i] = ec_think(g, i);
    ec_ready(g, 2.2f);
}

static uint32_t ec_sung(echo_t *g, int side, int p) { g->last = (uint8_t)p; g->side = (uint8_t)side; return HEV_NOTE; }

static void ec_answer(echo_t *g)
{
    g->st = EK_ANSWER;
    g->at = 0;
    g->t = EC_PATIENCE + 1.5f;
}

static uint32_t ec_miss(echo_t *g)
{
    int who = !g->caller;
    g->st = EK_MISS;
    g->t = 1.8f;
    if (g->hearts[who]) g->hearts[who]--;
    if (g->hearts[who]) return HEV_MISS;
    g->st = EK_OVER;
    g->win = (uint8_t)(1 + g->caller);
    return HEV_MISS | HEV_END;
}

static uint32_t ec_press(echo_t *g, int side, int p)     /* a key: only the owl whose turn it is sings */
{
    if (!ec_ok(g, p)) return 0;
    if (g->st == EK_CALL && side == g->caller && ec_human(g, side)) {
        g->tune[g->at++] = (uint8_t)p;
        g->t = EC_PATIENCE + 2.0f;
        if (g->at < g->n) return ec_sung(g, side, p);
        ec_answer(g);
        return ec_sung(g, side, p) | HEV_TURN;
    }
    if (g->st == EK_ANSWER && side != g->caller) {
        if (p != g->tune[g->at]) return ec_sung(g, side, p) | ec_miss(g);
        g->t = EC_PATIENCE;
        if (++g->at < g->n) return ec_sung(g, side, p);
        g->points += 10u * g->n;
        g->st = EK_GOOD;
        g->t = 1.4f;
        return ec_sung(g, side, p) | HEV_GOOD;
    }
    return 0;
}

static uint32_t ec_step(echo_t *g)
{
    if (g->st == EK_OVER || (g->t -= STEP) > 0.0f) return 0;
    switch (g->st) {
    case EK_READY:
        g->st = EK_CALL;
        g->at = 0;
        g->t = ec_human(g, g->caller) ? EC_PATIENCE + 2.0f : 0.02f;
        return HEV_TURN;
    case EK_CALL:
        if (ec_human(g, g->caller)) {                    /* nobody calls: the FM-1 thinks of the rest */
            g->tune[g->at] = ec_think(g, g->at);
            g->t = 0.45f;
            if (++g->at < g->n) return ec_sung(g, g->caller, g->tune[g->at - 1]) | HEV_FILL;
            ec_answer(g);
            return ec_sung(g, g->caller, g->tune[g->n - 1]) | HEV_FILL | HEV_TURN;
        }
        if (g->at == g->n) { ec_answer(g); return HEV_TURN; }
        g->t = g->gap;                                   /* (after the last note too, before the answer) */
        g->at++;
        return ec_sung(g, g->caller, g->tune[g->at - 1]);
    case EK_ANSWER:
        return ec_miss(g);
    case EK_GOOD:
    default:
        if (g->two) {
            g->turn++;
            g->caller ^= 1u;
            if (!(g->turn & 1u) && g->n < EC_MAX) g->n++;
        } else if (g->st == EK_GOOD) {                   /* (after a miss: the same tune again) */
            g->turn++;
            if (g->n == EC_MAX) { g->st = EK_OVER; g->win = 1; return HEV_END; }
            g->tune[g->n] = ec_think(g, g->n);
            g->n++;
            g->gap = 0.5f - 0.012f * (float)g->n - 0.04f * (float)g->level;
            if (g->gap < 0.2f) g->gap = 0.2f;
        }
        ec_ready(g, 0.9f);
        return 0;
    }
}
