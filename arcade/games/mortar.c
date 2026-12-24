/* SPDX-License-Identifier: GPL-3.0-or-later
 * MORTAR: the controls, the drawing and the sound; the rules are in mortar_rules.h. */
#include "mortar_rules.h"

enum { MR_VERSUS, MR_LEVEL, MR_ROUNDS, MR_WIND };
#define NDOT 24
static mortar_t rg;
static uint8_t r_demo, r_force, r_nd;
static uint8_t r_dx[NDOT], r_dy[NDOT];   /* the last shot's way */
static float r_owed, r_dot;
static uint32_t r_drawn;

static void mortar_start(int demo)
{
    r_demo = (uint8_t)demo;
    r_owed = r_dot = 0.0f;
    r_force = 1;
    r_nd = 0;
    if (demo) mr_new(&rg, 1, 1, 1, 9, 1, seed());
    else mr_new(&rg, 0, !opt(MR_VERSUS), opt(MR_LEVEL), 1 + opt(MR_ROUNDS), opt(MR_WIND), seed());
}

static void mortar_event(uint32_t ev)
{
    int two = opt(MR_VERSUS);
    if (ev & MREV_FIRE) { r_nd = 0; r_dot = 0.0f; }
    if (r_demo) return;
    if (ev & MREV_END) {
        static char line[28];
        char t[8];
        int left = rg.win == 1;
        num(line, rg.score[0]);
        put(line, sizeof line, " TO ");
        num(t, rg.score[1]);
        put(line, sizeof line, t);
        game_over(two ? left ? "LEFT WINS" : "RIGHT WINS" : left ? "YOU WIN" : "FM-1 WINS", line, two || left);
    } else if (ev & MREV_ROUND) beep(523, 300);
    else if (ev & MREV_HURT) beep(70, 420);
    else if (ev & MREV_BOOM) beep(98, 220);
    else if (ev & MREV_LOST) beep(147, 120);
    else if (ev & MREV_FIRE) beep(392, 60);
    else if (ev & MREV_TURN) { beep(rg.who ? 587 : 440, 70); say(rg.who ? two ? "RIGHT AIMS" : "FM-1 AIMS" : two ? "LEFT AIMS" : "YOU AIM", ""); }
}

static void mortar_step(float dt)
{
    uint32_t k = keys_down();
    int two = opt(MR_VERSUS);
    if (!r_demo) {
        rg.p[0].trig = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) rg.p[1].trig = (k & (KEY_R1 | KEY_R2)) != 0u;
    }
    for (r_owed += dt; r_owed >= STEP; r_owed -= STEP) {
        uint32_t ev = mr_step(&rg);
        if (ev) mortar_event(ev);
        if (rg.st == MK_FLY && (r_dot -= STEP) <= 0.0f && r_nd < NDOT && rg.y > 0.0f) {
            r_dot = 0.12f;
            r_dx[r_nd] = (uint8_t)rg.x;
            r_dy[r_nd++] = (uint8_t)rg.y;
        }
        if (r_demo && rg.st == MK_OVER) mortar_start(1);
    }
}

static void mortar_knob(int k, int32_t d, int fast)      /* clockwise is steeper; both may aim at any time */
{
    if (opt(MR_VERSUS) && k != KNOB_SEL && k != 0) return;
    mr_aim(&rg, opt(MR_VERSUS) && k == 0, (fast ? 4.0f : 2.0f) * (float)d);
}

static void mortar_changes(void)
{
    uint32_t now = plat_ms();
    if (!r_force && now - r_drawn < 33u) return;
    r_force = 0;
    r_drawn = now;
    dirty(0, 0, 240, r_demo ? DEMO_H : 240);
}

static void mortar_snail(int s, int32_t up)
{
    const snail_t *p = &rg.p[s];
    int32_t x = (int32_t)p->x, y = (int32_t)p->y - up, f = s ? -1 : 1;
    uint16_t shell = s ? RGB(232, 116, 44) : RGB(36, 158, 178), swirl = s ? RGB(255, 206, 150) : RGB(170, 238, 244), skin = RGB(214, 196, 140);
    if (!p->hp) { sumo_disc(x, y - 6, 8, shell); bar(x - 5, y - 8, 10, 2, C_BLACK); return; }      /* gone into its shell */
    bar(x - 11, y - 4, 22, 4, skin);
    bar(x + (f > 0 ? 7 : -11), y - 12, 4, 10, skin);
    bar(x + (f > 0 ? 6 : -8), y - 16, 2, 6, skin);
    bar(x + (f > 0 ? 10 : -12), y - 16, 2, 6, skin);
    bar(x + (f > 0 ? 6 : -8), y - 17, 2, 2, C_BLACK);
    bar(x + (f > 0 ? 10 : -12), y - 17, 2, 2, C_BLACK);
    sumo_disc(x - 2 * f, y - 10, 8, shell);
    sumo_disc(x - 2 * f, y - 10, 5, swirl);
    sumo_disc(x - 2 * f, y - 10, 3, shell);
    if (rg.st == MK_AIM || rg.st == MK_READY) {          /* the way it aims; longer as it winds up */
        float c = dr_cos(p->a) * (float)f, n = dr_sin(p->a);
        int live = rg.st == MK_AIM && rg.who == s;
        for (int i = 0; i < 5; i++) {
            float q = 17.0f + (6.0f + 5.0f * p->pow) * (float)i;
            int32_t dx = x + (int32_t)(c * q), dy = y - 9 - (int32_t)(n * q);
            bar(dx - 1, dy - 1, 3, 3, live ? C_WHITE : RGB(150, 130, 130));
        }
    }
}

static void mortar_scene(void)
{
    static const uint16_t SKY[5] = {RGB(60, 96, 132), RGB(98, 132, 152), RGB(150, 160, 160), RGB(204, 180, 152), RGB(238, 194, 140)};
    int32_t up = r_demo ? 62 : 0, h = r_demo ? DEMO_H : 240, i, x;       /* the title page shows the lower part */
    char t[8];
    for (i = 0; i < 5; i++) bar(0, i * 48 - up, 240, 48, SKY[i]);
    sumo_disc(196, 62 - up / 2, 14, RGB(255, 236, 180));
    for (i = 0; i < 3; i++) {                            /* clouds go with the wind */
        x = 40 + i * 84 + (int32_t)(rg.wind * 0.6f);
        bar(x, 44 + i * 17 - up / 3, 34, 6, RGB(236, 232, 224));
        bar(x + 7, 39 + i * 17 - up / 3, 18, 6, RGB(236, 232, 224));
    }
    for (x = 0; x < MR_W; ) {                            /* the ground, in runs of one height */
        int32_t from = x, y = rg.h[x];
        while (x < MR_W && rg.h[x] == y) x++;
        bar(from, y - up, x - from, 4, RGB(112, 142, 66));
        bar(from, y + 4 - up, x - from, 10, RGB(122, 82, 56));
        bar(from, y + 14 - up, x - from, 240, RGB(88, 58, 48));
    }
    for (i = 0; i < r_nd; i++) bar(r_dx[i], r_dy[i] - up, 2, 2, RGB(250, 246, 226));
    mortar_snail(0, up);
    mortar_snail(1, up);
    if (rg.st == MK_FLY) {
        if (rg.y < 26.0f) bar((int32_t)rg.x - 2, 26, 5, 3, C_WHITE);     /* over the top of the screen */
        sumo_disc((int32_t)rg.x, (int32_t)rg.y - up, 4, RGB(40, 60, 30));
        sumo_disc((int32_t)rg.x, (int32_t)rg.y - up, 3, RGB(170, 226, 90));
    }
    if (rg.st == MK_BOOM && rg.t > 0.6f && rg.y > -50.0f) {
        int32_t r = (int32_t)((1.1f - rg.t) * 52.0f);
        sumo_disc((int32_t)rg.x, (int32_t)rg.y - up, r, RGB(120, 190, 70));
        sumo_disc((int32_t)rg.x, (int32_t)rg.y - up, r * 2 / 3, RGB(216, 250, 140));
    }
    if (r_demo) return;
    if (rg.st == MK_BOOM)
        for (int s = 0; s < 2; s++)
            if (rg.hurt[s]) {
                t[0] = '-'; t[1] = 0;
                num(t + 1, (uint32_t)rg.hurt[s]);
                centred((int32_t)rg.p[s].x, (int32_t)(rg.p[s].y - 44.0f - (1.1f - rg.t) * 12.0f), 3, t, RGB(200, 30, 40));
            }
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {
        int32_t w = rg.p[s].hp * 66 / 100;
        bar(s ? 170 : 4, 4, 66, 8, RGB(60, 54, 58));
        bar(s ? 236 - w : 4, 4, w, 8, rg.p[s].hp < 35 ? RGB(255, 80, 70) : s ? C_OR : C_CY);
        for (i = 0; i < rg.to; i++) bar(s ? 230 - i * 9 : 4 + i * 9, 15, 6, 5, i < rg.score[s] ? s ? C_OR : C_CY : RGB(60, 54, 58));
    }
    if (rg.st == MK_AIM && rg.p[rg.who].pow > 0.0f) {
        bar(78, 5, 84, 12, C_WHITE);
        bar(80, 7, 80, 8, C_BLACK);
        bar(80, 7, (int32_t)(rg.p[rg.who].pow * 80.0f), 8, RGB(255, 210, 70));
    } else if (rg.gale) {                                /* the wind: longer is stronger */
        int32_t w = (int32_t)(rg.wind * 1.1f), n = w < 0 ? -w : w;
        blocks(80, 2, 2, "WIND", GREY);
        if (n > 1) {
            bar(w < 0 ? 138 - n : 138, 6, n, 3, C_WHITE);
            for (i = 0; i < 4; i++) bar(w < 0 ? 138 - n + i : 138 + n - i - 1, 7 - i, 1, 1 + 2 * i, C_WHITE);
        } else bar(135, 5, 5, 5, C_WHITE);
    }
    if (rg.st == MK_AIM) {
        num(t, (uint32_t)(rg.p[rg.who].a + 0.5f));
        if (rg.p[rg.who].pow <= 0.0f) centred(120, 14, 1, t, C_WHITE);
        if (rg.t < 8.0f) { num(t, (uint32_t)(rg.t + 0.99f)); centred(120, 30, 3, t, RGB(255, 80, 70)); }
    }
    if (rg.st == MK_READY && rg.round == 1) {
        bar(16, 30, 208, 42, C_BLACK);
        centred(120, 37, 2, opt(MR_VERSUS) ? "SELECT AND K1 AIM" : "ANY KNOB AIMS", C_WHITE);
        centred(120, 55, 2, "HOLD A KEY - LET GO", RGB(255, 225, 110));
    }
    if (h < 240) return;
}

#ifdef PLAT_HOST
static int mortar_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = rg.st;
    else if (!strcmp(what, "who")) *got = rg.who;
    else if (!strcmp(what, "aim0")) *got = (int)(rg.p[0].want + 0.5f);
    else if (!strcmp(what, "aim1")) *got = (int)(rg.p[1].want + 0.5f);
    else if (!strcmp(what, "pow")) *got = (int)(rg.p[rg.who].pow * 100.0f);
    else return 0;
    return 1;
}
#endif

static const cart_t MORTAR_CART = {
    "MORTAR", RGB(180, 226, 100),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"WINS", 3, 1, {"1", "2", "3"}}, {"WIND", 3, 1, {"CALM", "BREEZE", "GALE"}}},
    mortar_start, mortar_step, mortar_knob, mortar_changes, mortar_scene, CART_EXPECT(mortar_expect), 0};
