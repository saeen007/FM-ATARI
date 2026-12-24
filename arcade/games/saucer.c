/* SPDX-License-Identifier: GPL-3.0-or-later
 * SAUCER: the controls, the drawing and the sound; the rules are in saucer_rules.h.
 * The whole view moves, so it is drawn whole, 30 times a second. */
#include "saucer_rules.h"

enum { SC_LEVEL, SC_SHIPS };
static saucer_t cg2;
static uint8_t c2_demo, c2_force;
static float c2_owed, c2_cx, c2_cy;      /* the view's top left corner */
static uint32_t c2_drawn, c2_boom, c2_hum, c2_quiet, c2_note;

static void saucer_look(float k)         /* the view: a little ahead of where it is going */
{
    int32_t h = c2_demo ? DEMO_H : 216, top = c2_demo ? 0 : 22;
    float x = u_clamp(cg2.x + u_clamp(cg2.vx * 0.8f, -46.0f, 46.0f) - 120.0f, 0.0f, cg2.w - 240.0f);
    float y = u_clamp(cg2.y + u_clamp(cg2.vy * 0.6f, -30.0f, 40.0f) - (float)(top + (h - top) / 2), (float)-top, (float)(SC_H - h));
    c2_cx += (x - c2_cx) * k;
    c2_cy += (y - c2_cy) * k;
}

static void saucer_start(int demo)
{
    static const uint8_t N[3] = {1, 3, 5};
    c2_demo = (uint8_t)demo;
    c2_owed = 0.0f;
    c2_force = 1;
    c2_boom = c2_hum = c2_quiet = c2_note = 0;
    if (demo) sc_new(&cg2, 1, 1, (int)(plat_ms() / 7u % 4u), seed());
    else sc_new(&cg2, opt(SC_LEVEL), N[opt(SC_SHIPS)], 0, seed());
    saucer_look(1.0f);
}

static void saucer_event(uint32_t ev)
{
    uint32_t now = plat_ms();
    if (ev & CEV_WRECK) c2_boom = now | 1u;
    if (ev & CEV_STAGE) saucer_look(1.0f);
    if (c2_demo) return;
    if (ev & CEV_END) {
        static char line[16], under[28];
        char t[8];
        uint32_t was = best(0), top = best(cg2.points);
        line[0] = under[0] = 0;
        num(t, cg2.points);
        put(line, sizeof line, t);
        put(line, sizeof line, " POINTS");
        put(under, sizeof under, cg2.points > was ? "A NEW BEST" : "BEST ");
        num(t, top);
        if (cg2.points <= was) put(under, sizeof under, t);
        beep(55, 450);
        game_over(line, under, cg2.points > was);
        return;
    }
    if (ev & ~(uint32_t)CEV_STAGE) c2_quiet = now + 260u;        /* the engine's hum makes way */
    if (ev & CEV_WRECK) { beep(55, 450); say("CRASH", ""); }
    else if (ev & CEV_DONE) { beep(1047, 380); say("STAGE CLEAR", ""); }
    else if (ev & CEV_ALL) { beep(1319, 240); say("ALL RUBIES. LAND", ""); c2_note = now | 1u; }
    else if (ev & CEV_RUBY) beep(1175, 130);
    else if (ev & CEV_TANK) { beep(523, 220); say("FUEL", ""); }
    else if (ev & CEV_DRY) { beep(131, 260); say("NO FUEL", ""); }
    else if (ev & CEV_LOW) { beep(440, 200); say("LOW FUEL", ""); }
    else if (ev & CEV_LAND) beep(196, 60);
}

static void saucer_step(float dt)
{
    uint32_t now = plat_ms();
    if (!c2_demo) cg2.trig = (keys_down() & (KEY_L1 | KEY_L2 | KEY_R1 | KEY_R2)) != 0u;
    for (c2_owed += dt; c2_owed >= STEP; c2_owed -= STEP) {
        uint32_t ev;
        if (c2_demo) sc_pilot(&cg2);
        ev = sc_step(&cg2);
        if (ev) saucer_event(ev);
        if (c2_demo && cg2.st == CK_OVER) { saucer_start(1); return; }
    }
    if (!c2_demo && cg2.st == CK_FLY && cg2.power > 0.12f && (int32_t)(now - c2_hum) >= 0 && (int32_t)(now - c2_quiet) >= 0) {
        beep(38u + (uint32_t)(cg2.power * 26.0f) + now % 7u, 60);        /* the engine: deeper while it builds up */
        c2_hum = now + 62u;
    }
    saucer_look(u_clamp(dt * 4.0f, 0.0f, 1.0f));
}

static void saucer_knob(int k, int32_t d, int fast)      /* any knob leans it */
{
    (void)k;
    if (cg2.st == CK_FLY) sc_turn(&cg2, (fast ? 14.0f : 9.0f) * (float)d);
}

static void saucer_changes(void)
{
    uint32_t now = plat_ms();
    if (!c2_force && now - c2_drawn < 33u) return;
    c2_force = 0;
    c2_drawn = now;
    dirty(0, 0, 240, c2_demo ? DEMO_H : 240);
}

static void saucer_gem(int32_t x, int32_t y)
{
    static const uint16_t RIM[7] = {0x07C, 0x0FE, 0x1FF, 0x1FF, 0x0FE, 0x07C, 0x038};
    static const uint16_t RED[5] = {0x1F, 0x3F, 0x3E, 0x1C, 0x08};
    sprite(x - 9, y - 7, 2, RIM, 9, 7, 0, RGB(250, 196, 60));
    sprite(x - 5, y - 5, 2, RED, 6, 5, 1, RGB(226, 30, 66));
    bar(x - 3, y - 4, 3, 2, (c2_drawn / 160u + (uint32_t)x) % 6u ? RGB(255, 140, 160) : C_WHITE);
}

static void saucer_ship(int32_t x, int32_t y)
{
    float s = dr_sin(cg2.a + 360.0f), c = dr_cos(cg2.a + 360.0f);
    int32_t len = (int32_t)(cg2.power * 13.0f);
    for (int i = 0; i < len; i += 2) {                   /* the flame grows with the engine */
        float q = 7.0f + (float)i, w = (float)((int32_t)(c2_drawn / 30u + (uint32_t)i * 5u) % 5 - 2);
        int32_t r = i < len / 2 ? 2 : 1;
        bar(x - (int32_t)(s * q - c * w) - r, y + (int32_t)(c * q + s * w) - r, 2 * r + 1, 2 * r + 1, i < len / 3 ? RGB(255, 250, 200) : i < len * 2 / 3 ? RGB(255, 190, 70) : RGB(240, 90, 50));
    }
    for (int e = -1; e < 2; e += 2)                      /* its feet */
        bar(x + (int32_t)(c * 6.0f * (float)e - s * 6.0f) - 1, y + (int32_t)(s * 6.0f * (float)e + c * 6.0f) - 1, 3, 3, RGB(150, 160, 176));
    sumo_disc(x + (int32_t)(s * 4.0f), y - (int32_t)(c * 4.0f), 5, RGB(120, 226, 236));
    sumo_disc(x + (int32_t)(s * 5.0f) - 1, y - (int32_t)(c * 5.0f) - 1, 2, RGB(222, 252, 255));
    for (int i = -5; i <= 5; i++) {
        int32_t hx = x + (int32_t)(c * 2.2f * (float)i), hy = y + (int32_t)(s * 2.2f * (float)i), r = i < -3 || i > 3 ? 1 : 3;
        bar(hx - 1, hy - r + 1, 3, 2 * r, RGB(196, 204, 218));
    }
    for (int i = -2; i <= 2; i++)
        bar(x + (int32_t)(c * 4.4f * (float)i) - 1, y + (int32_t)(s * 4.4f * (float)i), 2, 2, (c2_drawn / 120u + (uint32_t)(i + 2)) % 3u ? RGB(110, 90, 150) : RGB(255, 226, 90));
}

static void saucer_mark(float wx, float wy, uint16_t c)  /* something out of view: a mark at the edge, the way to it */
{
    int32_t top = c2_demo ? 14 : 34, foot = c2_demo ? DEMO_H - 8 : 206, x = (int32_t)(wx - c2_cx), y = (int32_t)(wy - c2_cy), mx, my;
    if (x > -4 && x < 244 && y > top - 14 && y < foot + 12) return;
    mx = x < 8 ? 8 : x > 232 ? 232 : x;
    my = y < top ? top : y > foot ? foot : y;
    bar(mx - 4, my - 4, 8, 8, C_BLACK);
    bar(mx - 3, my - 3, 6, 6, c);
    if (x < 0) bar(mx - 6, my - 1, 3, 2, c);
    if (x > 240) bar(mx + 3, my - 1, 3, 2, c);
}

static void saucer_scene(void)
{
    static const uint16_t SKY[4] = {RGB(12, 12, 32), RGB(30, 14, 26), RGB(8, 22, 34), RGB(14, 24, 22)};
    static const uint16_t FAR[4] = {RGB(26, 26, 56), RGB(54, 26, 38), RGB(16, 42, 58), RGB(26, 44, 38)};
    static const uint16_t ROCK[4] = {RGB(72, 68, 98), RGB(118, 62, 52), RGB(58, 92, 116), RGB(70, 92, 66)};
    static const uint16_t RIM[4] = {RGB(168, 162, 204), RGB(226, 138, 96), RGB(168, 214, 232), RGB(168, 200, 132)};
    int32_t vx = (int32_t)c2_cx, vy = (int32_t)(c2_cy + 100.0f) - 100, h = c2_demo ? DEMO_H : 240, i, x, y;
    int th = cg2.stage % 4;
    char t[8];
    bar(0, 0, 240, h, SKY[th]);
    for (i = 0; i < 22; i++) {
        x = (i * 73 + 400 - vx / 6) % 246;
        y = (i * 47 + 300 - vy / 6) % 210;
        bar(x, y, 1 + (i % 4 == 0), 1 + (i % 4 == 0), RGB(170, 170, 200));
    }
    sumo_disc(188 - vx / 10, 66 - vy / 8, 20, FAR[th]);  /* a planet, and far mountains */
    sumo_disc(182 - vx / 10, 61 - vy / 8, 13, RIM[th] >> 1 & 0x7BEF);
    for (i = 0; i < 31; i++) {
        int32_t k = i + vx / 24;
        y = 214 - vy / 3 - (k * 37 % 29) - (k * 13 % 17);
        bar(i * 8 - vx / 3 % 8, y, 8, 240, FAR[th]);
    }
    for (x = -(vx & 3); x < 240; x += 4) {               /* the ground, and the caves' roofs */
        float wx = (float)(vx + x + 2);
        int32_t g = (int32_t)sc_at(cg2.g, wx) - vy, r = (int32_t)sc_at(cg2.c, wx) - vy;
        bar(x, g, 4, 3, RIM[th]);
        bar(x, g + 3, 4, 400, ROCK[th]);
        if (r + vy > 0) {
            bar(x, 0, 4, r - 3, ROCK[th]);
            bar(x, r - 3, 4, 3, RIM[th]);
        }
    }
    x = (int32_t)cg2.padx - vx;                          /* the platform: green when it may land, red when it is too fast */
    y = (int32_t)cg2.pady - vy;
    {
        int near = sc_soft(cg2.x - cg2.padx, cg2.y - cg2.pady) < 90.0f, blink = !cg2.left && c2_drawn / 200u & 1u;
        uint16_t c = near && cg2.st == CK_FLY && !cg2.rest ? sc_gentle(&cg2) ? RGB(90, 240, 120) : RGB(255, 70, 60) : blink ? C_WHITE : RGB(90, 200, 230);
        bar(x - 26, y, 52, 5, RGB(200, 206, 216));
        bar(x - 20, y + 5, 4, 12, RGB(120, 124, 140));
        bar(x + 16, y + 5, 4, 12, RGB(120, 124, 140));
        for (i = -24; i <= 24; i += 12) bar(x + i - 2, y + 1, 4, 3, c);
        bar(x - 26, y - 6, 2, 6, RGB(200, 206, 216));
        bar(x + 24, y - 6, 2, 6, RGB(200, 206, 216));
        bar(x - 27, y - 9, 4, 4, c);
        bar(x + 23, y - 9, 4, 4, c);
    }
    for (i = 0; i < cg2.nruby; i++)
        if (cg2.ruby[i].on) saucer_gem((int32_t)cg2.ruby[i].x - vx, (int32_t)cg2.ruby[i].y - vy);
    for (i = 0; i < cg2.ntank; i++)
        if (cg2.tank[i].on) {
            x = (int32_t)cg2.tank[i].x - vx;
            y = (int32_t)cg2.tank[i].y - vy;
            bar(x - 6, y - 8, 12, 16, RGB(70, 180, 100));
            bar(x - 3, y - 11, 6, 3, RGB(200, 206, 216));
            bar(x - 4, y - 5, 8, 3, RGB(190, 246, 200));
            bar(x - 2, y - 1, 4, 5, C_WHITE);
        }
    if (cg2.st != CK_WRECK && cg2.st != CK_OVER) saucer_ship((int32_t)cg2.x - vx, (int32_t)cg2.y - vy);
    if (c2_boom && c2_drawn - c2_boom < 1300u) {
        float q = (float)(c2_drawn - c2_boom) * 0.001f;
        for (i = 0; i < 12; i++) {
            float a = 30.0f * (float)i + 10.0f, v = 26.0f + (float)(i * 7 % 5) * 9.0f;
            x = (int32_t)(cg2.wx + dr_sin(a) * v * q * 1.6f) - vx;
            y = (int32_t)(cg2.wy - dr_cos(a) * v * q * 1.6f + 34.0f * q * q) - vy;
            bar(x - 2, y - 2, 4, 4, i % 3 == 0 ? RGB(196, 204, 218) : i % 3 == 1 ? RGB(255, 200, 80) : RGB(240, 90, 50));
        }
    }
    if (c2_demo) return;
    for (i = 0; i < cg2.nruby; i++) if (cg2.ruby[i].on) saucer_mark(cg2.ruby[i].x, cg2.ruby[i].y, RGB(240, 50, 84));
    if (cg2.fuel < 0.5f) for (i = 0; i < cg2.ntank; i++) if (cg2.tank[i].on) saucer_mark(cg2.tank[i].x, cg2.tank[i].y, RGB(80, 210, 110));
    if (!cg2.left) saucer_mark(cg2.padx, cg2.pady - 8.0f, C_WHITE);
    bar(0, 0, 240, 22, C_BLACK);
    num(t, cg2.points);
    blocks(8, 4, 3, t, C_WHITE);
    bar(112, 6, 9, 9, RGB(250, 196, 60));
    bar(114, 8, 5, 5, RGB(226, 30, 66));
    num(t, cg2.left);
    blocks(126, 4, 3, t, RGB(255, 140, 160));
    for (i = 0; i < cg2.ships; i++) {
        bar(222 - i * 17, 10, 13, 4, RGB(196, 204, 218));
        bar(225 - i * 17, 6, 7, 4, RGB(120, 226, 236));
    }
    {
        int32_t w = (int32_t)(cg2.fuel * 160.0f);
        int low = cg2.fuel < 0.25f, lit = !low || c2_drawn / 200u & 1u;
        uint16_t ink = low ? RGB(255, 70, 60) : cg2.fuel < 0.5f ? RGB(250, 205, 70) : RGB(90, 210, 120);
        bar(0, 216, 240, 24, C_BLACK);
        blocks(6, 221, 3, "FUEL", lit ? ink : GREY);
        bar(64, 219, 170, 18, lit ? ink : GREY);
        bar(66, 221, 166, 14, C_BLACK);
        bar(69, 223, 160, 10, RGB(34, 38, 48));
        bar(69, 223, w, 10, ink);
    }
    if (cg2.st == CK_READY) {
        char line[12] = "STAGE ";
        num(t, cg2.stage + 1u);
        put(line, sizeof line, t);
        bar(16, 34, 208, cg2.stage ? 30 : 64, C_BLACK);
        centred(120, 42, 3, line, C_WHITE);
        if (!cg2.stage) {
            centred(120, 66, 2, "HOLD A LIT KEY TO THRUST", RGB(255, 210, 100));
            centred(120, 82, 2, "ANY KNOB LEANS", RGB(255, 210, 100));
        }
    } else if (cg2.st == CK_DONE) {
        bar(20, 34, 200, 30, C_BLACK);
        centred(120, 42, 3, "STAGE CLEAR", RGB(90, 240, 120));
    } else if (c2_note && c2_drawn - c2_note < 2600u && !cg2.left)
        centred(120, 30, 2, "NOW LAND ON THE PLATFORM", C_WHITE);
}

#ifdef PLAT_HOST
static int saucer_expect(const char *what, int *got)
{
    if (!strcmp(what, "score")) *got = (int)cg2.points;
    else if (!strcmp(what, "phase")) *got = cg2.st;
    else if (!strcmp(what, "tilt")) *got = (int)(cg2.want + (cg2.want < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "vy")) *got = (int)cg2.vy;
    else if (!strcmp(what, "height")) *got = (int)(cg2.pady - SC_FOOT - cg2.y);
    else if (!strcmp(what, "fuel")) *got = (int)(cg2.fuel * 100.0f);
    else if (!strcmp(what, "ships")) *got = cg2.ships;
    else return 0;
    return 1;
}
#endif

static const cart_t SAUCER_CART = {
    "SAUCER", RGB(150, 226, 240),
    {{"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"SAUCERS", 3, 1, {"1", "3", "5"}}},
    saucer_start, saucer_step, saucer_knob, saucer_changes, saucer_scene, CART_EXPECT(saucer_expect), 0};
