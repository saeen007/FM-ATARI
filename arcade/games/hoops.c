/* SPDX-License-Identifier: GPL-3.0-or-later
 * HOOPS: the controls, the drawing and the sound; the rules are in hoops_rules.h.
 * A knob aims; a key is held for power and let go to shoot. */
#include "hoops_rules.h"

enum { HB_VERSUS, HB_LEVEL, HB_SECS, HB_CLOCK };
static court_t hc;
static uint8_t hb_demo, hb_force;
static float hb_owed, hb_pop[2];
static const char *hb_word[2];
static uint32_t hb_drawn, hb_hum;

static void hoops_start(int demo)
{
    static const uint8_t SECS[3] = {60, 90, 120};
    hb_demo = (uint8_t)demo;
    hb_owed = hb_pop[0] = hb_pop[1] = 0.0f;
    hb_force = 1;
    hb_hum = 0;
    if (demo) hb_new(&hc, 1, 1, 1, 60.0f, 3.0f, seed());
    else hb_new(&hc, 0, !opt(HB_VERSUS), opt(HB_LEVEL), (float)SECS[opt(HB_SECS)], 2.0f + (float)opt(HB_CLOCK), seed());
}

static void hoops_event(uint32_t ev, const uint32_t by[2])
{
    int two = opt(HB_VERSUS);
    for (int s = 0; s < 2; s++) {
        const char *w = by[s] & HBV_IN ? by[s] & HBV_BANK ? "BANK" : by[s] & HBV_THREE ? "THREE" : "NICE" : by[s] & HBV_RIM ? "RIM" : by[s] & HBV_LATE ? "TOO LATE" : by[s] & HBV_MISS ? "MISS" : 0;
        if (w) { hb_word[s] = w; hb_pop[s] = 0.9f; }
    }
    if (hb_demo) return;
    if (ev & HBV_END) {
        static char line[28];
        char t[8];
        int l = hc.p[0].points, r = hc.p[1].points;
        num(line, (uint32_t)l);
        put(line, sizeof line, " TO ");
        num(t, (uint32_t)r);
        put(line, sizeof line, t);
        game_over(l == r ? "A DRAW" : two ? l > r ? "LEFT WINS" : "RIGHT WINS" : l > r ? "YOU WIN" : "FM-1 WINS", line, two || l >= r);
    } else if (ev & HBV_BUZZ) beep(147, 700);
    else if (ev & HBV_IN) note(by[0] & HBV_IN ? 10465u : 13184u, 2);
    else if (ev & HBV_LAST) beep(880, 300);
    else if (ev & HBV_RIM) beep(294, 70);
    else if (ev & HBV_MISS) beep(110, 90);
    else if (ev & HBV_LATE) beep(165, 160);
    else if (ev & HBV_SHOOT) beep(587, 35);
}

static void hoops_step(float dt)
{
    uint32_t k = keys_down(), now = plat_ms(), by[2];
    if (!hb_demo) {                      /* alone, any of the four */
        int two = opt(HB_VERSUS);
        hc.p[0].key = (k & (KEY_L1 | KEY_L2)) || (!two && (k & (KEY_R1 | KEY_R2)));
        if (two) hc.p[1].key = (k & (KEY_R1 | KEY_R2)) != 0u;
        for (int s = 0; s <= two; s++) {
            const shooter_t *p = &hc.p[s];
            if (p->hold > 0.0f && p->pose >= 0.45f && now - hb_hum > 60u) {      /* the power, rising */
                hb_hum = now;
                beep((s ? 260u : 200u) + (uint32_t)(u_clamp(p->hold / HB_FULL, 0.0f, 1.0f) * 420.0f), 22);
            }
        }
    }
    for (int s = 0; s < 2; s++) if (hb_pop[s] > 0.0f) hb_pop[s] -= dt;
    for (hb_owed += dt; hb_owed >= STEP; hb_owed -= STEP) {
        uint32_t ev = hb_step(&hc, by);
        if (ev) hoops_event(ev, by);
        if (hb_demo && hc.over) hoops_start(1);
    }
}

static void hoops_knob(int k, int32_t d, int fast)       /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(HB_VERSUS) && k != KNOB_SEL && k != 0) return;
    hb_turn(&hc, opt(HB_VERSUS) && k == 0, (float)(fast ? d * 2 : d));
}

static void hoops_changes(void)
{
    uint32_t now = plat_ms();
    if (!hb_force && now - hb_drawn < 33u) return;
    hb_force = 0;
    hb_drawn = now;
    dirty(0, 0, 240, hb_demo ? DEMO_H : 240);
}

static const uint16_t HB_INK[2] = {RGB(70, 220, 235), RGB(255, 150, 50)};

static void hb_player(int s, int32_t y0)         /* a kangaroo and an emu, from behind */
{
    static const uint16_t FUR[2] = {RGB(196, 132, 84), RGB(104, 82, 66)}, DARK[2] = {RGB(146, 92, 56), RGB(68, 52, 44)};
    const shooter_t *p = &hc.p[s];
    int up = p->pose < 0.45f, held = !up && p->hold > 0.0f;
    int32_t x = (int32_t)(p->x + 0.5f), y = y0 + (int32_t)(p->y + 0.5f), jump = up ? (int32_t)(dr_sin(p->pose / 0.45f * 180.0f) * 9.0f) : 0, low = held ? 3 : 0;
    bar(x - 9, y - 1, 18, 3, RGB(120, 78, 44));          /* the shadow */
    y -= jump;
    if (s) {                                             /* the emu */
        bar(x - 5, y - 7 + low, 2, 7 - low, RGB(150, 140, 130));
        bar(x + 3, y - 7 + low, 2, 7 - low, RGB(150, 140, 130));
        bar(x - 6, y - 1, 4, 2, RGB(150, 140, 130));
        bar(x + 2, y - 1, 4, 2, RGB(150, 140, 130));
        bar(x - 9, y - 18 + low, 18, 11, FUR[1]);
        bar(x - 7, y - 20 + low, 14, 3, FUR[1]);
        for (int32_t i = 0; i < 6; i++) bar(x - 9 + i * 3, y - 8 + low + i % 2, 2, 3, DARK[1]);
        bar(x - 7, y - 18 + low, 14, 9, HB_INK[1]);
        bar(x - 2, y - 30 + low, 4, 11, RGB(96, 116, 150));
        bar(x - 4, y - 34 + low, 8, 5, DARK[1]);
        bar(x - 1, y - 36 + low, 2, 2, DARK[1]);
    } else {                                             /* the kangaroo */
        bar(x - 2, y - 7, 5, 6, DARK[0]);
        bar(x - 1, y - 2, 10, 3, DARK[0]);
        bar(x - 8, y - 9 + low, 5, 9 - low, FUR[0]);
        bar(x + 3, y - 9 + low, 5, 9 - low, FUR[0]);
        bar(x - 7, y - 20 + low, 14, 13, FUR[0]);
        bar(x - 6, y - 20 + low, 12, 9, HB_INK[0]);
        bar(x - 5, y - 28 + low, 10, 8, FUR[0]);
        bar(x - 6, y - 35 + low, 4, 8, FUR[0]);
        bar(x + 2, y - 35 + low, 4, 8, FUR[0]);
        bar(x - 5, y - 34 + low, 2, 5, DARK[0]);
        bar(x + 3, y - 34 + low, 2, 5, DARK[0]);
    }
    blocks(x - 2, y - 16 + low, 1, s ? "1" : "7", C_BLACK);
    if (up) { bar(x - 9, y - 31, 3, 13, FUR[s]); bar(x + 6, y - 31, 3, 13, FUR[s]); }
    else { bar(x + 7, y - 22 + low, 3, 8, FUR[s]); }
}

static void hb_ball(int32_t x, int32_t y, int32_t r, int hot)
{
    if (hot) { sumo_disc(x, y + 1, r + 2, RGB(255, 90, 30)); bar(x - 2, y - r - 4 - (int32_t)(hb_drawn / 50u % 3u), 4, 5, RGB(255, 210, 80)); }
    sumo_disc(x, y, r, RGB(156, 72, 22));
    sumo_disc(x, y, r - 1, RGB(238, 126, 44));
    bar(x - r + 1, y, r * 2 - 1, 1, RGB(110, 48, 16));
    bar(x, y - r + 1, 1, r * 2 - 1, RGB(110, 48, 16));
}

static void hoops_scene(void)
{
    int32_t y0 = hb_demo ? 8 : 38, hx = (int32_t)HB_X, hy = y0 + (int32_t)HB_Y, i, x, y, r, wag;
    char t[8];
    int cheer = hc.swish < 0.7f;
    bar(0, 0, 240, 240, RGB(206, 146, 88));              /* the boards */
    for (i = 0; i < 12; i++) {
        bar(i * 20, 0, 1, 240, RGB(182, 122, 70));
        for (y = 0; y < 3; y++) bar(i * 20, i * 37 % 60 + y * 84, 20, 1, RGB(182, 122, 70));
    }
    bar(0, 0, 240, y0 + 8, RGB(34, 30, 52));             /* the crowd */
    for (i = 0; i < 34; i++) {
        static const uint16_t HAT[6] = {RGB(214, 90, 90), RGB(90, 160, 214), RGB(232, 196, 90), RGB(130, 190, 110), RGB(180, 120, 200), RGB(220, 220, 226)};
        x = i % 17 * 15 - (i / 17) * 7;
        y = y0 - 15 + i / 17 * 11 - (cheer && (hb_drawn / 90u + (uint32_t)i) & 1u ? 4 : 0);
        bar(x, y, 8, 7, i % 4 ? RGB(226, 182, 144) : RGB(142, 98, 70));
        bar(x, y - 2, 8, 3, HAT[i % 6]);
        bar(x - 2, y + 7, 12, 6, HAT[(i + 2) % 6]);
    }
    bar(0, y0 + 6, 240, 4, RGB(240, 232, 214));          /* the back line, the paint, the three-point line */
    bar(hx - 32, y0 + 10, 64, 78, RGB(180, 74, 58));
    for (i = 0; i < 2; i++) bar(hx - 33 + i * 64, y0 + 10, 2, 78, RGB(240, 232, 214));
    bar(hx - 33, y0 + 87, 66, 2, RGB(240, 232, 214));
    for (i = -20; i <= 20; i++) bar(hx + (int32_t)(dr_sin(4.5f * (float)i) * 24.0f) - 1, y0 + 88 + (int32_t)(dr_cos(4.5f * (float)i) * 20.0f) - 1, 2, 2, RGB(240, 232, 214));
    for (i = -57; i <= 57; i++) bar(hx + (int32_t)(dr_sin((float)i) * HB_LINE) - 1, hy + (int32_t)(dr_cos((float)i) * HB_LINE) - 1, 3, 3, RGB(240, 232, 214));
    for (i = 0; i < 2; i++) bar(i ? hx + 103 : hx - 105, y0 + 10, 3, 92, RGB(240, 232, 214));
    for (int s = 0; s < 2; s++) {                        /* the spot, the aim */
        const shooter_t *p = &hc.p[s];
        float ux = dr_sin(p->a), uy = -dr_cos(p->a);
        x = (int32_t)(p->x + 0.5f);
        y = y0 + (int32_t)(p->y + 0.5f);
        sumo_disc(x, y, 12, HB_INK[s]);
        sumo_disc(x, y, 10, p->three ? RGB(250, 210, 80) : RGB(206, 146, 88));
        if (p->pose < 0.45f || hc.buzzed) continue;
        if (p->three) blocks(x - 3, y + 14, 2, "3", C_BLACK);
        for (i = 3; i < 11; i++) bar(x + (int32_t)(ux * (float)(i * 5)) - 1, y + (int32_t)(uy * (float)(i * 5)) - 1, i > 8 ? 4 : 3, i > 8 ? 4 : 3, i & 1 ? C_WHITE : C_BLACK);
        if (p->hold > 0.0f && (hb_demo || !opt(HB_LEVEL))) {     /* EASY: where it will come down */
            float d = hb_reach(p->hold);
            for (i = 0; i < 12; i++) bar(x + (int32_t)(ux * d + dr_sin(30.0f * (float)i) * 7.0f) - 1, y + (int32_t)(uy * d - dr_cos(30.0f * (float)i) * 7.0f) - 1, 3, 3, HB_INK[s]);
        }
    }
    bar(hx - 27, hy - 27, 54, 23, RGB(120, 124, 140));   /* the board, the ring behind, the net */
    bar(hx - 25, hy - 25, 50, 19, RGB(244, 246, 250));
    bar(hx - 10, hy - 19, 20, 12, RGB(220, 70, 54));
    bar(hx - 8, hy - 17, 16, 10, RGB(244, 246, 250));
    bar(hx - 11, hy - 3, 22, 3, RGB(196, 74, 24));
    for (int s = 0; s < 2; s++) if (hc.p[s].y < hc.p[!s].y) hb_player(s, y0);
    for (int s = 1; s >= 0; s--) if (hc.p[s].y >= hc.p[!s].y) hb_player(s, y0);
    for (int s = 0; s < 2; s++)                          /* the balls */
        for (i = 0; i < HB_BALLS; i++) {
            const hball_t *b = &hc.p[s].b[i];
            float u = b->t / (b->len > 0.0f ? b->len : 1.0f), rise;
            if (!b->on) continue;
            if (b->how == HB_FLY) {
                rise = (1.0f - u) * 32.0f + u * (1.0f - u) * 4.0f * (34.0f + 120.0f * (b->len - 0.5f));
                x = (int32_t)(b->x0 + (b->x1 - b->x0) * u);
                y = y0 + (int32_t)(b->y0 + (b->y1 - b->y0) * u);
                if (b->end == 4 || u < 0.7f) bar(x - 4, y, 8, 2, RGB(150, 98, 54));
                hb_ball(x, y - (int32_t)rise, 6 - (int32_t)(u * 1.5f), hc.p[s].streak >= 3);
            } else if (b->how == HB_IN) hb_ball(hx, hy + (int32_t)(b->t * b->t * 220.0f) + 2, 5, 0);
            else hb_ball((int32_t)(b->x1 + b->dx * b->t), y0 + (int32_t)(b->y1 + b->dy * b->t - (b->end == 3 ? 60.0f * b->t * (0.6f - b->t) * 3.0f : 0.0f)), 5, 0);
        }
    wag = hc.swish < 0.45f ? (int32_t)(dr_sin(hc.swish * 1600.0f) * 3.0f) : 0;
    for (i = 0; i < 5; i++) {
        for (r = 0; r < 5; r++) bar(hx - 9 + i * 4 + (2 - i) * r / 2 + wag * r / 4, hy + 2 + r * 3 + (hc.swish < 0.3f ? r / 2 : 0), 2, 2, (r + i) & 1 ? C_WHITE : RGB(206, 206, 214));
    }
    bar(hx - 11, hy, 22, 3, RGB(250, 106, 38));          /* the ring in front */
    if (!hb_demo && !hc.buzzed)
        for (int s = 0; s < 2; s++) {                    /* the shot clock over a head, the power beside it */
            const shooter_t *p = &hc.p[s];
            int32_t w = (int32_t)(u_clamp(p->clock / hc.limit, 0.0f, 1.0f) * 26.0f), h = (int32_t)(u_clamp(p->hold / HB_FULL, 0.0f, 1.0f) * 36.0f);
            if (p->pose < 0.45f) continue;
            x = (int32_t)p->x;
            y = y0 + (int32_t)p->y;
            bar(x - 14, y - 44, 28, 5, C_BLACK);
            bar(x - 13, y - 43, w, 3, p->clock < 1.0f && hb_drawn / 90u & 1u ? RGB(255, 60, 50) : C_WHITE);
            r = x < 120 ? x - 23 : x + 15;
            bar(r, y - 38, 8, 40, C_BLACK);
            bar(r + 1, y + 1 - h, 6, h, h > 30 ? RGB(255, 80, 60) : h > 17 ? RGB(255, 206, 70) : RGB(110, 230, 130));
            for (i = 1; i < 4; i++) bar(r + 1, y + 1 - i * 9, 6, 1, RGB(120, 120, 134));
        }
    if (hb_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {
        num(t, hc.p[s].points);
        blocks(s ? 236 - blocks_w(t, 3) : 4, 4, 3, t, HB_INK[s]);
        if (hc.p[s].streak >= 3) blocks(s ? 170 : 48, 6, 2, "HOT", hb_drawn / 120u & 1u ? RGB(255, 90, 40) : RGB(255, 206, 70));
        if (hb_pop[s] > 0.0f) {
            r = blocks_w(hb_word[s], 2);
            x = s ? 236 - r : 4;
            bar(x - 3, 24, r + 6, 14, C_BLACK);
            blocks(x, 26, 2, hb_word[s], C_WHITE);
        }
    }
    num(t, (uint32_t)(hc.time + 0.99f));
    centred(120, 6, 2, t, hc.time < 10.0f && hb_drawn / 200u & 1u ? RGB(255, 90, 70) : C_WHITE);
    if (hc.p[0].spot < 3 && hc.p[0].shots < 2 && hc.time > 4.0f) {
        bar(12, 206, 216, 32, C_BLACK);
        centred(120, 210, 2, opt(HB_VERSUS) ? "SELECT AND K1 AIM" : "ANY KNOB AIMS", C_WHITE);
        centred(120, 224, 2, "HOLD A KEY - LET GO", RGB(255, 225, 110));
    }
}

#ifdef PLAT_HOST
static int hoops_expect(const char *what, int *got)
{
    if (!strcmp(what, "shots0")) *got = hc.p[0].shots;
    else if (!strcmp(what, "shots1")) *got = hc.p[1].shots;
    else if (!strcmp(what, "spot0")) *got = hc.p[0].spot;
    else if (!strcmp(what, "hold0")) *got = (int)(hc.p[0].hold * 100.0f);
    else if (!strcmp(what, "points1")) *got = hc.p[1].points;
    else if (!strcmp(what, "aim0")) *got = (int)(hc.p[0].a + (hc.p[0].a < 0.0f ? -0.5f : 0.5f));
    else return 0;
    return 1;
}
#endif

static const cart_t HOOPS_CART = {
    "HOOPS", RGB(255, 150, 70),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"SECONDS", 3, 0, {"60", "90", "120"}}, {"CLOCK", 3, 1, {"2", "3", "4"}}},
    hoops_start, hoops_step, hoops_knob, hoops_changes, hoops_scene, CART_EXPECT(hoops_expect), 0};
