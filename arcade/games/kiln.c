/* SPDX-License-Identifier: GPL-3.0-or-later
 * KILN: the controls, the drawing and the sound; the rules are in kiln_rules.h. */
#include "kiln_rules.h"

enum { KI_LEVEL, KI_COLOURS };
static kiln_t kg;
static uint8_t k_demo, k_flash;          /* k_flash: the melting glass, light or dark */
static float k_owed, k_think;
static uint32_t k_shown, k_keys;

static void kiln_start(int demo)
{
    k_demo = (uint8_t)demo;
    k_owed = 0.0f;
    k_think = 0.5f;
    k_keys = keys_down();
    ki_new(&kg, demo ? 1 : opt(KI_LEVEL), demo ? 4 : 3 + opt(KI_COLOURS), seed());
}

static void kiln_event(uint32_t ev)
{
    static const uint16_t NOTE[9] = {294, 349, 440, 523, 587, 698, 880, 1047, 1175};   /* a chain climbs */
    if (ev & KEV_END) {
        static char line[16], under[28];
        char t[8];
        uint32_t was = best(0), top = best(kg.points);
        line[0] = under[0] = 0;
        num(t, kg.points);
        put(line, sizeof line, t);
        put(line, sizeof line, " POINTS");
        put(under, sizeof under, kg.points > was ? "A NEW BEST" : "BEST ");
        num(t, top);
        if (kg.points <= was) put(under, sizeof under, t);
        beep(73, 400);
        game_over(line, under, kg.points > was);
    } else if (ev & KEV_MELT) {
        beep(NOTE[kg.chain - 1u], ev & KEV_LEVEL ? 260 : 140);
        if (kg.chain > 1u) {
            char t[8];
            num(t, kg.chain);
            say("CHAIN", t);
        }
    } else if (ev & KEV_LAND) beep(110, 30);
}

static void kiln_step(float dt)
{
    uint32_t k = keys_down(), hit = k & ~k_keys;
    k_keys = k;
    if (k_demo) {                        /* a move now and then, as a person would */
        if ((k_think -= dt) <= 0.0f && kg.st == KS_FALL) {
            int c = kg.p.c, t = kg.p.turn;
            k_think = 0.13f;
            ki_plan(&kg, &c, &t);
            if (t != kg.p.turn) ki_turn(&kg, 1);
            else if (c != kg.p.c) ki_spin(&kg, ki_wrap(c - kg.p.c) <= KI_W / 2 ? 1 : -1);
        }
    } else {                             /* the low pair turns the piece, the high pair sends it down */
        if (hit & KEY_L1) ki_turn(&kg, -1);
        if (hit & KEY_L2) ki_turn(&kg, 1);
        kg.fast = (k & KEY_R1) != 0u;
        if ((hit & KEY_R2) && kg.st == KS_FALL) kiln_event(ki_land(&kg));
    }
    for (k_owed += dt; k_owed >= STEP; k_owed -= STEP) {
        uint32_t ev = ki_step(&kg);
        if (!k_demo) kiln_event(ev);
        else if (kg.st == KS_OVER) kiln_start(1);
    }
}

static void kiln_knob(int k, int32_t d, int fast)        /* SELECT and K1 the drum, K2 and K3 the piece, K4 down */
{
    int s = d > 0 ? 1 : -1;
    (void)fast;
    if (k == 3 && d < 0) return;
    for (; d; d -= s) {
        if (k == KNOB_SEL || k == 0) ki_spin(&kg, s);
        else if (k == 1 || k == 2) ki_turn(&kg, s);
        else {
            uint32_t ev = ki_down(&kg);
            kiln_event(ev);
            if (ev) return;              /* landed: what is left of the turn isn't the next piece's */
        }
    }
}

static void kiln_changes(void)
{
    uint8_t flash = kg.st == KS_MELT && (plat_ms() / 70u & 1u);
    if (kg.rev == k_shown && flash == k_flash) return;
    k_shown = kg.rev;
    k_flash = flash;
    if (k_demo) dirty(44, 18, 152, DEMO_H - 18);
    else { dirty(24, 14, 152, 226); dirty(180, 14, 60, 226); }
}

/* a colour of the glass, darker towards the drum's sides: shade 0 (the middle) .. 3 */
static uint16_t kiln_ink(uint8_t v, int32_t shade)
{
    static const uint8_t C[7][3] = {{0, 0, 0}, {240, 84, 60}, {52, 196, 178}, {250, 200, 70}, {150, 112, 240}, {225, 232, 240}, {255, 150, 40}};
    int32_t m = 256 - shade * 46;
    return RGB(C[v][0] * m >> 8, C[v][1] * m >> 8, C[v][2] * m >> 8);
}

static void kiln_cell(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t v, int32_t shade, int hot)
{
    static const uint16_t MARK[7][3] = {{0, 0, 0}, {2, 2, 2}, {0, 7, 0}, {2, 7, 2}, {5, 0, 5}, {5, 2, 5}, {7, 7, 7}};   /* told apart by shape too */
    bar(x + 1, y + 1, w - 2, h - 2, hot ? RGB(255, 250, 225) : kiln_ink(v, shade));
    if (hot) return;
    bar(x + 1, y + 1, w - 2, 2, kiln_ink(v, shade > 0 ? shade - 1 : 0));
    bar(x + 1, y + h - 3, w - 2, 2, kiln_ink(v, shade + 2));
    if (w >= 18)
        sprite(x + w / 2 - 3, y + h / 2 - 3, 2, MARK[v], 3, 3, 0, v == KI_EMBER ? C_WHITE : RGB(30, 20, 30));
}

static void kiln_scene(void)
{
    static const int16_t AT[7] = {0, 14, 34, 58, 84, 108, 128}, W[7] = {14, 20, 24, 26, 24, 20, 14};   /* the columns in view */
    int32_t X[7], x0 = k_demo ? 49 : 29, ch = k_demo ? 12 : 17, y0 = (k_demo ? 24 : 32), floor = y0 + (KI_H - KI_LIP) * ch, i, r;
    int c[3], q[3];
    char t[8];
    for (i = 0; i < 7; i++) X[i] = x0 + AT[i];
    bar(0, 0, 240, 240, RGB(38, 22, 22));                /* the kiln's bricks */
    for (r = 0; r < 20; r++)
        for (i = 0; i < 9; i++)
            bar(i * 30 - (r & 1) * 15, r * 12, 28, 10, RGB(54, 30, 28));
    bar(x0 - 4, y0 - 8, 150, floor - y0 + 16, RGB(20, 12, 18));
    for (i = 0; i < 7; i++) {
        int32_t shade = i < 3 ? 3 - i : i - 3;
        bar(X[i], y0, W[i], floor - y0, RGB(46 - shade * 7, 32 - shade * 5, 42 - shade * 6));
        bar(X[i], y0, 1, floor - y0, RGB(20, 12, 18));
    }
    bar(x0, floor, 142, 5, RGB(255, 120, 40));           /* the fire under it, the drum's edge above */
    bar(x0 + 14, floor, 114, 3, RGB(255, 200, 90));
    bar(x0, y0 - 4, 142, 3, RGB(120, 84, 70));
    for (i = 0; i < 7; i++) {
        int col = ki_wrap(kg.p.c + i - 3);
        for (r = KI_LIP; r < KI_H; r++)
            if (kg.g[r][col])
                kiln_cell(X[i], y0 + (r - KI_LIP) * ch, W[i], ch, kg.g[r][col], i < 3 ? 3 - i : i - 3, kg.hot[r][col] && k_flash);
    }
    if (kg.st == KS_FALL) {
        ki_rest(&kg, &kg.p, c, q);
        for (i = 0; i < kg.p.n; i++) {                   /* where it will come to rest, then the piece */
            int v = ki_wrap(c[i] - kg.p.c + 3);
            int32_t y = y0 + (q[i] - KI_LIP) * ch;
            uint16_t ink = kiln_ink(kg.p.col[i], 2);
            if (v > 6 || q[i] < KI_LIP) continue;
            bar(X[v] + 2, y + 2, W[v] - 4, 1, ink);
            bar(X[v] + 2, y + ch - 3, W[v] - 4, 1, ink);
            bar(X[v] + 2, y + 2, 1, ch - 4, ink);
            bar(X[v] + W[v] - 3, y + 2, 1, ch - 4, ink);
        }
        for (i = 0; i < kg.p.n; i++) {
            int cc, rr, v;
            ki_cell(&kg.p, i, &cc, &rr);
            v = ki_wrap(cc - kg.p.c + 3);
            if (v <= 6 && rr >= KI_LIP) kiln_cell(X[v], y0 + (rr - KI_LIP) * ch, W[v], ch, kg.p.col[i], 0, 0);
        }
    }
    if (k_demo) return;
    bar(180, 14, 60, 226, RGB(20, 12, 18));              /* the points, the level, the next piece, the whole drum */
    centred(210, 20, 2, "POINTS", GREY);
    num(t, kg.points);
    centred(210, 34, 2, t, C_WHITE);
    centred(210, 58, 2, "HEAT", GREY);
    num(t, kg.level + 1u);
    centred(210, 72, 3, t, RGB(255, 150, 60));
    centred(210, 100, 2, "NEXT", GREY);
    for (i = 0; i < kg.next.n; i++) {
        int cc, rr;
        ki_cell(&kg.next, i, &cc, &rr);
        if (cc > 6) cc -= KI_W;
        kiln_cell(200 + cc * 20 - (kg.next.shape == 1 ? 10 : 0), 132 + (rr - 1) * 17, 20, 17, kg.next.col[i], 0, 0);
    }
    if (kg.st == KS_MELT && kg.chain > 1u) {
        num(t, kg.chain);
        blocks(192, 176, 2, "CHAIN", RGB(255, 225, 120));
        centred(210, 188, 2, t, RGB(255, 225, 120));
    }
    for (i = 0; i < KI_W; i++) {                         /* every column's height, the one in front lit */
        int32_t n = 0;
        for (r = 0; r < KI_H; r++) n += kg.g[r][ki_wrap(kg.p.c + i - 6)] != 0;
        bar(186 + i * 4, 234 - n * 2, 3, n * 2 + 1, i == 6 ? C_WHITE : n >= 10 ? RGB(255, 80, 60) : RGB(130, 100, 110));
    }
}

#ifdef PLAT_HOST
static int kiln_expect(const char *what, int *got)
{
    if (!strcmp(what, "score")) *got = (int)kg.points;
    else if (!strcmp(what, "col")) *got = kg.p.c;
    else if (!strcmp(what, "turn")) *got = kg.p.turn;
    else if (!strcmp(what, "row")) *got = kg.p.r;
    else if (!strcmp(what, "cells")) {
        *got = 0;
        for (int r = 0; r < KI_H; r++) for (int c = 0; c < KI_W; c++) *got += kg.g[r][c] != 0;
    } else return 0;
    return 1;
}
#endif

static const cart_t KILN_CART = {
    "KILN", RGB(255, 130, 60),
    {{"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"COLOURS", 3, 1, {"3", "4", "5"}}},
    kiln_start, kiln_step, kiln_knob, kiln_changes, kiln_scene, CART_EXPECT(kiln_expect), 0};
