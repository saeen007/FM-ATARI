/* SPDX-License-Identifier: GPL-3.0-or-later
 * YARN: the controls, the drawing and the sound; the rules are in yarn_rules.h.
 * Two keys a player, the same way round on both sides: throw, jump. */
#include "yarn_rules.h"

enum { YN_PLAYERS, YN_LEVEL };
static room_t yr;
static uint8_t y_demo, y_force;
static float y_owed, y_pop;              /* y_pop: how long the last points still show */
static uint32_t y_drawn, y_note;
static const char *y_word;

static void yarn_start(int demo)
{
    y_demo = (uint8_t)demo;
    y_owed = y_pop = 0.0f;
    y_force = 1;
    y_note = 0;
    if (demo) yn_new(&yr, 1, 1, 1, 1 + (int)(plat_ms() / 7u % 7u), seed());
    else yn_new(&yr, 0, opt(YN_PLAYERS), opt(YN_LEVEL), 1, seed());
}

static void yarn_event(uint32_t ev)
{
    if (ev & (YNV_SPLIT | YNV_CATCH | YNV_SQUEAK)) y_pop = 0.6f;
    if (ev & YNV_CLEAR) y_pop = 0.0f;    /* (the bonus has its own place) */
    if (y_demo) return;
    if (ev & YNV_END) {
        static char line[16], under[28];
        char t[8];
        uint32_t was = best(0), top = best(yr.points);
        line[0] = under[0] = 0;
        num(t, yr.points);
        put(line, sizeof line, t);
        put(line, sizeof line, " POINTS");
        if (yr.p[1].in) {                /* who took how many */
            put(under, sizeof under, "LEFT ");
            num(t, yr.p[0].points);
            put(under, sizeof under, t);
            put(under, sizeof under, "  RIGHT ");
            num(t, yr.p[1].points);
            put(under, sizeof under, t);
        } else {
            put(under, sizeof under, yr.points > was ? "A NEW BEST" : "BEST ");
            num(t, top);
            if (yr.points <= was) put(under, sizeof under, t);
        }
        beep(65, 420);
        game_over(line, under, yr.points > was);
        return;
    }
    if (ev & (YNV_CLEAR | YNV_HURRY)) { y_note = plat_ms() | 1u; y_word = ev & YNV_CLEAR ? "STAGE CLEAR" : "HURRY"; say(y_word, ""); }
    if (ev & YNV_CLEAR) beep(1047, 380);
    else if (ev & YNV_OUCH) beep(82, 320);
    else if (ev & YNV_HURRY) beep(880, 260);
    else if (ev & YNV_SQUEAK) beep(1976, 120);
    else if (ev & YNV_CATCH) note(10465u, 2);
    else if (ev & YNV_SPLIT) beep(330, 70);
    else if (ev & YNV_WOUND) beep(208, 150);
    else if (ev & YNV_MOUSE) beep(1568, 60);
    else if (ev & YNV_JUMP) beep(440, 40);
    else if (ev & YNV_THROW) beep(698, 25);
}

static void yarn_step(float dt)
{
    uint32_t k = keys_down();
    if (!y_demo) {                       /* alone, either pair */
        int two = yr.p[1].in, l = !two;
        yr.p[0].toss = (k & KEY_L1) || (l && (k & KEY_R1));
        yr.p[0].jump = (k & KEY_L2) || (l && (k & KEY_R2));
        if (two) {
            yr.p[1].toss = (k & KEY_R1) != 0u;
            yr.p[1].jump = (k & KEY_R2) != 0u;
        }
    }
    if (y_pop > 0.0f) y_pop -= dt;
    for (y_owed += dt; y_owed >= STEP; y_owed -= STEP) {
        uint32_t ev = yn_step(&yr);
        if (ev) yarn_event(ev);
        if (y_demo && yr.st == YK_OVER) yarn_start(1);
    }
}

static void yarn_knob(int k, int32_t d, int fast)        /* two players: SELECT left, K1 right; one: any knob */
{
    if (yr.p[1].in && k != KNOB_SEL && k != 0) return;
    yn_run(&yr, yr.p[1].in && k == 0, (fast ? 15.0f : 9.0f) * (float)d);
}

static void yarn_changes(void)
{
    uint32_t now = plat_ms();
    if (!y_force && now - y_drawn < 33u) return;
    y_force = 0;
    y_drawn = now;
    dirty(0, 0, 240, y_demo ? DEMO_H : 240);
}

static const uint16_t Y_WOOL[6][3] = {   /* the shade, the wool, its light threads */
    {RGB(140, 30, 50), RGB(222, 62, 78), RGB(255, 142, 142)}, {RGB(24, 86, 120), RGB(52, 150, 200), RGB(142, 214, 244)}, {RGB(150, 98, 10), RGB(240, 178, 44), RGB(255, 226, 130)},
    {RGB(40, 104, 50), RGB(86, 176, 84), RGB(170, 228, 146)}, {RGB(92, 50, 130), RGB(160, 98, 210), RGB(214, 172, 246)}, {RGB(150, 62, 104), RGB(238, 124, 172), RGB(255, 196, 218)}};

static void y_ball(const wool_t *b, int32_t y0)
{
    const uint16_t *c = Y_WOOL[b->ink];
    int32_t r = (int32_t)YN_R[b->size], x = (int32_t)(b->x + 0.5f), y = y0 + (int32_t)(b->y + 0.5f), s = r > 12 ? 3 : 2;
    float a = b->x * 3.4f;               /* it rolls as it goes */
    float hs = dr_sin(a), hc = dr_cos(a), d = b->vx > 0.0f ? -1.0f : 1.0f;
    if (b->size == 1 && b->t > YN_WIND - 1.8f && y_drawn / 110u & 1u) r += 2;     /* about to wind itself up */
    for (int32_t i = 0; i < 5; i++)      /* the loose end */
        bar(x + (int32_t)(d * (float)(r + i * 3)), y + r / 2 + (int32_t)(dr_sin(a * 2.0f + 70.0f * (float)i) * 2.0f), 3, 2, c[1]);
    sumo_disc(x, y, r, c[0]);
    sumo_disc(x - (r > 8), y - (r > 8), r - 1 - (r > 8), c[1]);
    for (int32_t k = -1; k <= 1; k++) {  /* two ways of winding, across each other */
        float o = (float)(k * r) * 0.45f, h = (float)r * (k ? 0.72f : 0.86f);
        for (float u = -h; u <= h; u += (float)s) {
            float v = o + (float)r * 0.16f * (1.0f - u * u / (h * h));
            bar(x + (int32_t)(hs * u - hc * v) - 1, y + (int32_t)(hc * u + hs * v) - 1, s - 1, s - 1, c[2]);
            if (b->size > 1 && u < 0.0f) bar(x + (int32_t)(hc * u + hs * v) - 1, y + (int32_t)(-hs * u + hc * v) - 1, s - 1, s - 1, c[0]);
        }
    }
}

static void y_cat(int s, int32_t y0)
{
    static const uint16_t FUR[2] = {RGB(128, 146, 172), RGB(238, 146, 62)}, DARK[2] = {RGB(84, 100, 126), RGB(184, 92, 30)}, COLLAR[2] = {RGB(70, 230, 245), RGB(255, 90, 60)};
    const puss_t *p = &yr.p[s];
    int32_t x = (int32_t)(p->x + 0.5f), y = y0 + (int32_t)(YN_FLOOR - p->y), tail = (int32_t)(dr_sin((float)(y_drawn % 1440u) * 0.5f + 90.0f * (float)s) * 4.0f), look = p->lean > 0.3f ? 2 : p->lean < -0.3f ? -2 : 0;
    int run = u_abs(p->lean) > 0.3f, up = p->gap > 0.1f, leg = run ? (int)(y_drawn / 70u & 1u) : 0;
    if (!p->in || (p->safe > 0.0f && yr.st == YK_PLAY && y_drawn / 80u & 1u)) return;
    for (int32_t i = 0; i < 5; i++) bar(x + (look > 0 ? -1 : 1) * (7 + i) - 1, y - 5 - i * 2 + (i > 2 ? tail / 2 : 0), 3, 3, DARK[s]);
    bar(x - 7, y - 11, 14, 9, FUR[s]);
    bar(x - 3, y - 9, 6, 7, RGB(250, 242, 228));
    bar(x - 7, y - 3 - leg, 4, 3 + leg, DARK[s]);
    bar(x + 3, y - 3 - !leg * run, 4, 3 + !leg * run, DARK[s]);
    bar(x - 6, y - 12, 12, 2, COLLAR[s]);
    bar(x - 8 + look, y - 21, 16, 10, FUR[s]);
    bar(x - 8 + look, y - 24, 4, 4, FUR[s]);
    bar(x + 4 + look, y - 24, 4, 4, FUR[s]);
    bar(x - 7 + look, y - 22, 2, 2, RGB(250, 180, 180));
    bar(x + 5 + look, y - 22, 2, 2, RGB(250, 180, 180));
    bar(x - 1 + look, y - 21, 2, 3, DARK[s]);
    bar(x - 5 + look, y - 18, 3, 3, C_BLACK);
    bar(x + 2 + look, y - 18, 3, 3, C_BLACK);
    bar(x - 1 + look, y - 14, 2, 2, RGB(240, 120, 130));
    if (up) { bar(x - 10, y - 18, 3, 8, FUR[s]); bar(x + 7, y - 18, 3, 8, FUR[s]); }     /* paws up: thrown */
}

static void yarn_scene(void)
{
    static const uint16_t WALL[5][2] = {{RGB(62, 74, 98), RGB(70, 84, 110)}, {RGB(92, 70, 88), RGB(102, 80, 98)}, {RGB(66, 88, 80), RGB(76, 100, 90)}, {RGB(96, 82, 64), RGB(108, 92, 72)}, {RGB(74, 66, 104), RGB(84, 76, 118)}};
    const uint16_t *w = WALL[(yr.stage - 1) / 2 % 5];
    int32_t y0 = y_demo ? -34 : 24, i, x, y;
    char t[24], q[8];
    bar(0, 0, 240, 240, w[0]);
    for (i = 0; i < 10; i++) bar(i * 24 + 6, 0, 10, 240, w[1]);
    for (i = 0; i < 40; i++) bar(i % 8 * 30 + (i / 8 & 1) * 15 + 3, y0 + 12 + i / 8 * 34, 4, 4, w[0]);
    x = 104;                             /* the window: night, a moon, sill */
    y = y0 + 26;
    bar(x - 34, y - 4, 100, 72, RGB(196, 176, 146));
    bar(x - 30, y, 92, 64, RGB(28, 38, 78));
    sumo_disc(x + 36, y + 20, 10, RGB(250, 240, 200));
    sumo_disc(x + 32, y + 17, 8, RGB(28, 38, 78));
    for (i = 0; i < 9; i++) bar(x - 26 + i * 37 % 86, y + 5 + i * 23 % 52, 2, 2, RGB(190, 200, 236));
    bar(x + 14, y, 4, 64, RGB(196, 176, 146));
    bar(x - 30, y + 30, 92, 4, RGB(196, 176, 146));
    bar(x - 38, y + 66, 108, 5, RGB(222, 204, 172));
    y = y0 + (int32_t)YN_FLOOR;
    bar(0, y - 12, 240, 12, RGB(214, 196, 166));         /* the skirting, the boards */
    bar(0, y - 12, 240, 2, RGB(240, 226, 198));
    bar(0, y, 240, 60, RGB(142, 92, 58));
    bar(0, y, 240, 2, RGB(184, 128, 84));
    for (i = 0; i < 9; i++) bar(i * 29 + 10, y + 5, 20, 1, RGB(108, 66, 40));
    for (i = 0; i < yr.shelves; i++) {
        const shelf_t *h = &yr.shelf[i];
        x = (int32_t)h->x;
        y = y0 + (int32_t)h->y;
        bar(x, y, (int32_t)h->w, 7, RGB(168, 108, 64));
        bar(x, y, (int32_t)h->w, 2, RGB(222, 162, 106));
        bar(x + 6, y + 7, 3, 6, RGB(98, 60, 38));
        bar(x + (int32_t)h->w - 9, y + 7, 3, 6, RGB(98, 60, 38));
    }
    if (yr.mv != 0.0f) {                                 /* the mouse */
        int32_t d = yr.mv > 0.0f ? 1 : -1;
        x = (int32_t)yr.mx;
        y = y0 + (int32_t)YN_FLOOR;
        for (i = 0; i < 4; i++) bar(x - d * (6 + i * 2), y - 3 - (int32_t)((y_drawn / 60u + (uint32_t)i) & 1u), 2, 2, RGB(236, 170, 176));
        bar(x - 5, y - 6, 10, 5, RGB(206, 206, 214));
        bar(x + d * 5 - 2, y - 5, 4, 4, RGB(206, 206, 214));
        bar(x + d * 2 - 1, y - 9, 4, 4, RGB(236, 170, 176));
        bar(x + d * 6 - 1, y - 5, 2, 2, C_BLACK);
        bar(x - 4 + (int32_t)(y_drawn / 60u & 1u) * 5, y - 1, 3, 1, RGB(236, 170, 176));
    }
    for (i = 0; i < YN_NEEDLES; i++) {                   /* a needle, and the thread behind it */
        const needle_t *n = &yr.n[i];
        if (!n->on) continue;
        x = (int32_t)n->x;
        y = y0 + (int32_t)n->y;
        bar(x - 1, y, 3, 17, RGB(228, 234, 244));
        bar(x, y - 3, 1, 3, C_WHITE);
        bar(x - 2, y + 17, 5, 4, n->by ? C_OR : C_CY);
        for (int32_t k = 0; k < 4; k++) bar(x + (int32_t)(dr_sin((float)(y_drawn % 720u) + 80.0f * (float)k) * 2.0f), y + 23 + k * 4, 1, 3, n->by ? C_OR : C_CY);
    }
    y_cat(0, y0);
    y_cat(1, y0);
    for (i = 0; i < YN_BALLS; i++) if (yr.b[i].size) y_ball(&yr.b[i], y0);
    if (y_demo) return;
    if (y_pop > 0.0f) {
        num(q, yr.worth);
        x = (int32_t)u_clamp(yr.px, 14.0f, 226.0f);
        y = y0 + (int32_t)yr.py - 8 - (int32_t)((0.6f - y_pop) * 20.0f);
        if (y < y0) y = y0;
        centred(x + 1, y + 1, 2, q, C_BLACK);
        centred(x, y, 2, q, C_WHITE);
    }
    bar(0, 0, 240, 24, C_BLACK);
    num(t, yr.points);
    blocks(6, 5, 3, t, C_WHITE);
    for (i = 0; i < yr.lives; i++) {                     /* the lives: cats' faces */
        x = 224 - i * 15;
        bar(x, 8, 11, 8, RGB(240, 176, 110));
        bar(x, 5, 3, 3, RGB(240, 176, 110));
        bar(x + 8, 5, 3, 3, RGB(240, 176, 110));
        bar(x + 2, 10, 2, 2, C_BLACK);
        bar(x + 7, 10, 2, 2, C_BLACK);
    }
    if (yr.st == YK_READY) {
        int first = yr.stage == 1;
        t[0] = 0;
        put(t, sizeof t, "STAGE ");
        num(q, yr.stage);
        put(t, sizeof t, q);
        bar(14, 126, 212, first ? 66 : 30, C_BLACK);
        centred(120, 134, 3, t, C_WHITE);
        if (first) {
            centred(120, 157, 2, yr.p[1].in ? "SELECT AND K1 RUN" : "ANY KNOB RUNS", C_WHITE);
            centred(120, 174, 2, "THROW - JUMP", RGB(255, 225, 110));
        }
    } else if (y_note && y_drawn - y_note < 1500u) {
        bar(30, 112, 180, yr.st == YK_CLEAR ? 44 : 28, C_BLACK);
        centred(120, 119, 3, y_word, RGB(255, 225, 110));
        if (yr.st == YK_CLEAR) {
            t[0] = 0;
            put(t, sizeof t, "TIME BONUS ");
            num(q, yr.worth);
            put(t, sizeof t, q);
            centred(120, 140, 2, t, C_WHITE);
        }
    } else if (yr.stage == 1 && yr.clock < 9.0f && yr.clock > 1.0f) {
        bar(18, 30, 204, 16, C_BLACK);
        centred(120, 33, 2, "CATCH THE SMALLEST", RGB(255, 225, 110));
    }
}

#ifdef PLAT_HOST
static int yarn_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = yr.st;
    else if (!strcmp(what, "x0")) *got = (int)(yr.p[0].want + 0.5f);
    else if (!strcmp(what, "x1")) *got = (int)(yr.p[1].want + 0.5f);
    else if (!strcmp(what, "lives")) *got = yr.lives;
    else if (!strcmp(what, "up1")) *got = (int)yr.p[1].y;
    else if (!strcmp(what, "needles")) { *got = 0; for (int i = 0; i < YN_NEEDLES; i++) *got += yr.n[i].on; }
    else return 0;
    return 1;
}
#endif

static const cart_t YARN_CART = {
    "YARN", RGB(255, 130, 150),
    {{"PLAYERS", 2, 0, {"1", "2"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}},
    yarn_start, yarn_step, yarn_knob, yarn_changes, yarn_scene, CART_EXPECT(yarn_expect), 0};
