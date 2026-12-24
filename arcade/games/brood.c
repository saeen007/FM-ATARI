/* SPDX-License-Identifier: GPL-3.0-or-later
 * BROOD: the controls, the drawing and the sound; the rules are in brood_rules.h.
 * Most of the view moves, so it is drawn whole, 30 times a second. */
#include "brood_rules.h"

enum { BR_LEVEL, BR_HENS };
static brood_t bg;
static uint8_t b_demo, b_force;
static float b_owed, b_think;
static uint32_t b_drawn, b_keys, b_puff;
static float b_px, b_py;                 /* where the feathers fly */

static void brood_start(int demo)
{
    b_demo = (uint8_t)demo;
    b_owed = b_think = 0.0f;
    b_force = 1;
    b_puff = 0;
    b_keys = keys_down();
    br_new(&bg, demo ? 9 : BR_ROWS, demo ? 1 : opt(BR_LEVEL), demo ? 1 : 3 + 2 * opt(BR_HENS), seed());
}

static void brood_event(uint32_t ev)
{
    if (ev & BEV_END) {
        static char line[16], under[28];
        char t[8];
        uint32_t was = best(0), top = best(bg.points);
        line[0] = under[0] = 0;
        num(t, bg.points);
        put(line, sizeof line, t);
        put(line, sizeof line, " POINTS");
        put(under, sizeof under, bg.points > was ? "A NEW BEST" : "BEST ");
        num(t, top);
        if (bg.points <= was) put(under, sizeof under, t);
        beep(92, 380);
        game_over(line, under, bg.points > was);
    } else if (ev & BEV_HIT) { beep(92, 380); say("SQUASHED", ""); }
    else if (ev & BEV_CROSS) { beep(784, 320); say("STAGE CROSSED", ""); }
    else if (ev & BEV_LOST) beep(277, 160);
    else if (ev & BEV_CHICK) beep(1397, 80);
    else if (ev & BEV_HOP) beep(330, 18);
    else if (ev & BEV_BELL) beep(1109, 60);
    else if (ev & BEV_STAGE) {
        char t[8];
        num(t, bg.stage + 1u);
        say("STAGE", t);
    }
}

static void brood_step(float dt)
{
    uint32_t k = keys_down(), hit = k & ~b_keys;
    b_keys = k;
    if (b_demo) {
        if ((b_think -= dt) <= 0.0f) { b_think += 0.34f; br_pilot(&bg, 0.34f); }
    } else {                             /* the low pair hops left and right, the high pair back and on */
        if (hit & KEY_L1) br_ask(&bg, 3);
        if (hit & KEY_L2) br_ask(&bg, 4);
        if (hit & KEY_R1) br_ask(&bg, 2);
        if (hit & KEY_R2) br_ask(&bg, 1);
    }
    for (b_owed += dt; b_owed >= STEP; b_owed -= STEP) {
        uint32_t ev;
        float x = bg.x, y = bg.y;
        ev = br_step(&bg);
        if (ev & BEV_HIT) { b_px = x; b_py = y; b_puff = plat_ms() | 1u; }
        if (!b_demo) brood_event(ev);
        else if (bg.st == BS_OVER) brood_start(1);
    }
}

static void brood_knob(int k, int32_t d, int fast)       /* SELECT and K3: on and back; K1 and K4: across */
{
    int on = k == KNOB_SEL || k == 2;
    (void)fast;
    if (k == 1) return;
    for (int i = 0; i < (d < 0 ? -d : d) && i < 2; i++) br_ask(&bg, on ? d > 0 ? 1 : 2 : d > 0 ? 4 : 3);
}

static void brood_changes(void)
{
    uint32_t now = plat_ms();
    if (!b_force && now - b_drawn < 33u) return;
    b_force = 0;
    b_drawn = now;
    dirty(0, 0, 240, b_demo ? DEMO_H : 240);
}

static void brood_car(int32_t x, int32_t y, int kind, int ink, int right)   /* its left end, its middle line */
{
    static const uint16_t C[5] = {RGB(196, 72, 60), RGB(74, 128, 176), RGB(226, 178, 74), RGB(112, 150, 96), RGB(214, 206, 192)};
    static const uint16_t GLASS = RGB(34, 44, 60), TYRE = RGB(22, 20, 24);
    int32_t w = (int32_t)br_len(kind), f = right ? w : 0;        /* f: the front end */
    uint16_t c = C[ink];
#define FROM_FRONT(at, len) (x + (right ? f - (at) - (len) : (at)))
    bar(x + 5, y - 7, 5, 14, TYRE);
    bar(x + w - 10, y - 7, 5, 14, TYRE);
    if (kind == BV_CAR) {
        bar(x, y - 5, w, 10, c);
        bar(FROM_FRONT(8, 4), y - 4, 4, 8, GLASS);
        bar(FROM_FRONT(21, 3), y - 4, 3, 8, GLASS);
    } else if (kind == BV_VAN) {
        bar(x, y - 6, w, 12, c);
        bar(FROM_FRONT(5, 4), y - 5, 4, 10, GLASS);
        bar(FROM_FRONT(14, 16), y - 1, 16, 2, RGB(240, 236, 226));
    } else if (kind == BV_TRUCK) {
        bar(FROM_FRONT(0, 13), y - 6, 13, 12, c);
        bar(FROM_FRONT(3, 4), y - 5, 4, 10, GLASS);
        bar(FROM_FRONT(15, w - 15), y - 7, w - 15, 14, RGB(150, 118, 86));   /* a load of logs */
        for (int32_t q = -5; q < 7; q += 4) bar(FROM_FRONT(16, w - 17), y + q, w - 17, 1, RGB(98, 74, 54));
    } else {
        bar(x, y - 7, w, 14, RGB(232, 128, 52));
        bar(x + 2, y - 7, w - 4, 2, GLASS);
        bar(x + 2, y + 5, w - 4, 2, GLASS);
        bar(FROM_FRONT(2, 4), y - 5, 4, 10, GLASS);
        for (int32_t q = 14; q < w - 8; q += 14) bar(x + q, y - 2, 6, 4, RGB(250, 214, 160));
    }
    bar(FROM_FRONT(0, 2), y - 5, 2, 3, RGB(255, 244, 190));
    bar(FROM_FRONT(0, 2), y + 2, 2, 3, RGB(255, 244, 190));
#undef FROM_FRONT
}

static void brood_bird(int32_t x, int32_t y, int dx, int dy, int hen, int up)   /* seen from above; up: hopping */
{
    if (!hen) {                          /* a chick */
        bar(x - 3, y - 3, 7, 7, RGB(255, 222, 92));
        bar(x + dx * 4 - 1, y + dy * 4 - 1, 3, 3, RGB(240, 140, 50));
        bar(x - 1, y - 1, 2, 2, RGB(255, 244, 180));
        return;
    }
    if (up) y -= 2;
    bar(x - 6, y - 5, 13, 11, RGB(134, 74, 48));         /* a russet hen in a teal scarf */
    bar(x - 5, y - 6, 11, 13, RGB(134, 74, 48));
    bar(x - 3, y - 3, 2, 2, RGB(222, 184, 140));
    bar(x + 2, y + 1, 2, 2, RGB(222, 184, 140));
    bar(x - 2, y + 3, 2, 2, RGB(222, 184, 140));
    if (up) { bar(x - 9 + 3 * (dx != 0), y - 2 - 6 * (dx != 0), 4, 4, RGB(170, 100, 64)); bar(x + 6 - 3 * (dx != 0), y - 2 + 8 * (dx != 0), 4, 4, RGB(170, 100, 64)); }
    bar(x + dx * 5 - 3, y + dy * 5 - 3, 7, 7, RGB(60, 190, 180));
    bar(x + dx * 7 - 2, y + dy * 7 - 2, 5, 5, RGB(170, 100, 64));
    bar(x + dx * 7, y + dy * 7, 1, 1, C_BLACK);
    bar(x + dx * 5 - 1, y + dy * 5 - 1, 3, 3, RGB(226, 50, 50));
    bar(x + dx * 10 - 1, y + dy * 10 - 1, 2, 2, RGB(250, 190, 60));
}

static void brood_scene(void)
{
    int32_t y0 = b_demo ? 10 : 24, i, x, y, r;
    char t[8];
    bar(0, 0, 240, 240, RGB(58, 66, 40));
    for (r = 0; r < bg.rows; r++) {
        const lane_t *l = &bg.l[r];
        int32_t top = y0 + r * BR_CH;
        if (top + BR_CH <= oy || top >= oy + (int32_t)cv_h) continue;
        if (l->kind == BL_HOME) {                        /* the henhouse, and its fence */
            bar(0, top, 240, BR_CH, RGB(124, 96, 60));
            for (x = 4; x < 240; x += 12) bar(x, top + 2, 4, 11, RGB(206, 186, 150));
            bar(0, top + 5, 240, 2, RGB(206, 186, 150));
            bar(84, top - 2, 72, 17, RGB(150, 52, 44));
            bar(80, top - 4, 80, 5, RGB(90, 36, 36));
            for (x = 96; x < 150; x += 18) bar(x, top + 5, 10, 10, RGB(48, 26, 26));
        } else if (l->kind == BL_GRASS) {
            bar(0, top, 240, BR_CH, r & 1 ? RGB(92, 104, 52) : RGB(100, 110, 56));
            for (i = 0; i < 9; i++) bar((i * 53 + r * 37) % 238, top + (i * 7 + r * 5) % 15, 2, 3, RGB(128, 132, 66));
            for (i = 0; i < BR_COLS; i++)
                if (l->bales >> i & 1) {                 /* a hay bale */
                    bar(i * BR_CW + 2, top + 2, 16, 14, RGB(214, 172, 82));
                    bar(i * BR_CW + 2, top + 13, 16, 3, RGB(156, 118, 54));
                    bar(i * BR_CW + 6, top + 2, 2, 14, RGB(170, 90, 60));
                    bar(i * BR_CW + 12, top + 2, 2, 14, RGB(170, 90, 60));
                }
        } else if (l->kind == BL_ROAD) {
            bar(0, top, 240, BR_CH, RGB(54, 52, 60));
            if (bg.l[r - 1].kind == BL_ROAD)
                for (x = 6; x < 240; x += 30) bar(x, top - 1, 14, 2, RGB(150, 146, 140));
            else bar(0, top, 240, 1, RGB(170, 164, 150));
            for (i = 0; i < l->n; i++) {
                x = (int32_t)(br_car(l, i, bg.clock) + 64.0f) - 64;
                if (x < 240 && x > -64) brood_car(x, top + BR_CH / 2, l->car[i], l->ink[i], l->v > 0.0f);
            }
        } else {
            float a = br_train(l, bg.clock);
            int on = br_warn(l, bg.clock);
            bar(0, top, 240, BR_CH, RGB(92, 80, 72));
            for (x = 2; x < 240; x += 12) bar(x, top + 2, 5, 14, RGB(66, 48, 40));
            bar(0, top + 4, 240, 2, RGB(176, 176, 184));
            bar(0, top + 12, 240, 2, RGB(176, 176, 184));
            for (x = 2; x < 240; x += 230) {             /* the lights at each side */
                int lit = on && ((b_drawn / 170u) & 1u) == (uint32_t)(x > 100);
                bar(x - 1, top + 4, 8, 10, C_BLACK);
                bar(x + 1, top + 6, 4, 6, lit ? RGB(255, 60, 50) : RGB(80, 26, 28));
            }
            if (a < 9000.0f) {                           /* the engine, and its wagons */
                int32_t at = (int32_t)(a + 320.0f) - 320;
                for (i = 0; i < 6; i++) {
                    int engine = l->v > 0.0f ? i == 5 : i == 0;
                    x = at + i * 50;
                    if (x > 240 || x < -50) continue;
                    bar(x + 1, top + 1, 48, 16, engine ? RGB(38, 92, 84) : RGB(112, 60, 88));
                    bar(x + 4, top + 4, 42, 4, engine ? RGB(82, 160, 140) : RGB(158, 98, 130));
                    if (engine) {
                        bar(l->v > 0.0f ? x + 41 : x + 4, top + 3, 5, 12, RGB(250, 226, 140));
                        bar(x + 20, top + 6, 10, 6, RGB(24, 40, 44));
                    } else for (int32_t q = 8; q < 44; q += 12) bar(x + q, top + 11, 6, 3, RGB(250, 214, 160));
                }
            }
        }
    }
    for (i = 0; i < bg.nk; i++) {
        const chick_t *k = &bg.k[i];
        int peep = !k->with && (b_drawn / 300u + (uint32_t)i) % 3u == 0u;
        brood_bird((int32_t)k->x, y0 + (int32_t)k->y - peep, k->with ? bg.dx : 1, k->with ? bg.dy : 0, 0, 0);
    }
    if (bg.st == BS_GO || bg.st == BS_HOME) brood_bird((int32_t)bg.x, y0 + (int32_t)bg.y, bg.dx, bg.dy, 1, bg.hop > 0.0f);
    if (b_puff && b_drawn - b_puff < 900u) {             /* feathers */
        float q = (float)(b_drawn - b_puff) * 0.03f;
        for (i = 0; i < 9; i++) {
            float d = (float)i * 40.0f + 15.0f;
            x = (int32_t)(b_px + dr_sin(d) * q);
            y = y0 + (int32_t)(b_py - dr_cos(d) * q + q * q * 0.02f);
            bar(x - 1, y - 2, 3, 5, i % 3 ? RGB(170, 100, 64) : RGB(240, 226, 200));
        }
    }
    if (b_demo) { bar(0, 0, 240, 10, RGB(58, 66, 40)); return; }
    bar(0, 0, 240, 20, C_BLACK);
    num(t, bg.points);
    blocks(8, 3, 3, t, C_WHITE);
    for (i = 0; i < bg.nk; i++) {                        /* the chicks: with her, or still to find */
        bar(96 + i * 13, 6, 8, 8, bg.k[i].with ? RGB(255, 222, 92) : RGB(70, 62, 34));
        bar(104 + i * 13, 9, 2, 2, bg.k[i].with ? RGB(240, 140, 50) : RGB(70, 62, 34));
    }
    for (i = 0; i < bg.hens; i++) {
        bar(226 - i * 13, 6, 8, 9, RGB(170, 100, 64));
        bar(228 - i * 13, 3, 4, 3, RGB(226, 50, 50));
    }
    if (bg.st == BS_GO && bg.clock < 2.6f && !bg.stage && !bg.points) {
        bar(20, 92, 200, 56, C_BLACK);
        centred(120, 98, 2, "SELECT HOPS ON AND BACK", C_WHITE);
        centred(120, 114, 2, "K1 HOPS ACROSS", C_WHITE);
        centred(120, 130, 2, "FETCH THE CHICKS", RGB(255, 222, 92));
    } else if (bg.st == BS_HOME || (bg.st == BS_GO && bg.clock < 1.2f)) {
        char line[24] = "STAGE ";
        num(t, bg.stage + 1u);
        put(line, sizeof line, t);
        if (bg.st == BS_HOME) put(line, sizeof line, " CROSSED");
        bar(20, 104, 200, 32, C_BLACK);
        centred(120, 113, 3, line, bg.st == BS_HOME ? RGB(255, 222, 92) : C_WHITE);
    }
}

#ifdef PLAT_HOST
static int brood_expect(const char *what, int *got)
{
    if (!strcmp(what, "score")) *got = (int)bg.points;
    else if (!strcmp(what, "hens")) *got = bg.hens;
    else if (!strcmp(what, "hrow")) *got = bg.r;
    else if (!strcmp(what, "hcol")) *got = bg.c;
    else if (!strcmp(what, "stage")) *got = bg.stage + 1;
    else return 0;
    return 1;
}
#endif

static const cart_t BROOD_CART = {
    "BROOD", RGB(255, 206, 84),
    {{"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"HENS", 2, 0, {"3", "5"}}},
    brood_start, brood_step, brood_knob, brood_changes, brood_scene, CART_EXPECT(brood_expect), 0};
