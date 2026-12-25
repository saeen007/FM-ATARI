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
            if (p->hold > 0.0f && hb_ready(p) && now - hb_hum > 60u) {      /* the power, rising */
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

static void hb_part(int32_t x, int32_t y, float a, float u, float v, int32_t r, uint16_t c)      /* a round piece, so far ahead and to the right */
{
    float hs = dr_sin(a), hc = -dr_cos(a);
    sumo_disc(x + (int32_t)(hs * u - hc * v + 100.5f) - 100, y + (int32_t)(hc * u + hs * v + 100.5f) - 100, r, c);
}

static void hb_player(int s, int32_t y0)         /* a kangaroo and an emu, from above, facing where they aim */
{
    typedef struct { int8_t u, v, r, c; } part_t;
    static const part_t ROO[12] = {{-17, 0, 2, 1}, {-14, 0, 2, 1}, {-10, 0, 3, 1}, {-3, 0, 8, 0}, {6, 7, 3, 0}, {6, -7, 3, 0}, {0, 0, 7, 2}, {4, 5, 2, 1}, {4, -5, 2, 1}, {9, 0, 5, 0}, {13, 0, 3, 0}, {15, 0, 1, 3}};
    static const part_t EMU[12] = {{-11, 3, 3, 1}, {-11, -3, 3, 1}, {-9, 0, 4, 1}, {-3, 0, 9, 0}, {1, 8, 3, 1}, {1, -8, 3, 1}, {0, 0, 7, 2}, {7, 0, 3, 4}, {10, 0, 2, 4}, {13, 0, 3, 1}, {16, 0, 1, 5}, {13, 0, 1, 3}};
    static const uint16_t FUR[2] = {RGB(236, 184, 124), RGB(176, 140, 112)}, DARK[2] = {RGB(190, 134, 82), RGB(120, 92, 74)};
    const shooter_t *p = &hc.p[s];
    const part_t *q = s ? EMU : ROO;
    int up = p->pose < HB_DOWN, run = !up && p->run < HB_RUN;
    float k = run ? p->run / HB_RUN : 1.0f, a = p->a, px, py;
    int32_t x, y, big = up ? (int32_t)(dr_sin(p->pose / HB_DOWN * 180.0f) * 2.4f) : 0;
    k = k * k * (3.0f - 2.0f * k);
    px = p->fx + (p->x - p->fx) * k;
    py = p->fy + (p->y - p->fy) * k;
    if (run) a = dr_face(p->x - p->fx, p->y - p->fy) + dr_sin(p->run * 1400.0f) * 8.0f;          /* off to the next spot */
    x = (int32_t)(px + 0.5f);
    y = y0 + (int32_t)(py + 0.5f);
    sumo_disc(x + 2 + big * 2, y + 3 + big * 3, 9, RGB(20, 34, 62));
    for (int i = 0; i < 12; i++) hb_part(x, y, a, q[i].u, q[i].v, q[i].r + 1 + big / 2, C_BLACK);
    for (int i = 0; i < 12; i++) hb_part(x, y, a, q[i].u, q[i].v, q[i].r + big / 2, q[i].c == 0 ? FUR[s] : q[i].c == 1 ? DARK[s] : q[i].c == 2 ? HB_INK[s] : q[i].c == 3 ? C_BLACK : q[i].c == 4 ? RGB(110, 150, 200) : RGB(250, 210, 90));
    blocks(x - 1, y - 2, 1, s ? "1" : "7", C_BLACK);
    if (!up) hb_part(x, y, a, 11.0f, 7.0f, 4, RGB(110, 48, 16));                                 /* the ball, at its side */
    if (!up) hb_part(x, y, a, 11.0f, 7.0f, 3, RGB(248, 136, 48));
}

static void hb_ball(int32_t x, int32_t y, int32_t r, int hot)
{
    if (hot) sumo_disc(x, y, r + 2 + (int32_t)(hb_drawn / 60u & 1u), RGB(255, 210, 70));
    sumo_disc(x, y, r, RGB(120, 52, 16));
    sumo_disc(x, y, r - 1, RGB(248, 136, 48));
    bar(x - r + 1, y, r * 2 - 1, 1, RGB(120, 52, 16));
    bar(x, y - r + 1, 1, r * 2 - 1, RGB(120, 52, 16));
}

static void hoops_scene(void)
{
    int32_t y0 = hb_demo ? 8 : 38, hx = (int32_t)HB_X, hy = y0 + (int32_t)HB_Y, i, x, y, r, wag;
    char t[8];
    int cheer = hc.swish < 0.7f;
    bar(0, 0, 240, 240, RGB(38, 62, 108));               /* the court */
    for (i = 0; i < 12; i++) bar(i * 20, 0, 1, 240, RGB(46, 72, 122));
    bar(0, 0, 240, y0 + 8, RGB(24, 22, 38));             /* the crowd, from above: shoulders and heads */
    for (i = 0; i < 34; i++) {
        static const uint16_t HAT[6] = {RGB(214, 90, 90), RGB(90, 160, 214), RGB(232, 196, 90), RGB(130, 190, 110), RGB(180, 120, 200), RGB(220, 220, 226)};
        x = i % 17 * 15 - (i / 17) * 7 + 3;
        y = y0 - 13 + i / 17 * 11 - (cheer && (hb_drawn / 90u + (uint32_t)i) & 1u ? 3 : 0);
        bar(x - 5, y - 1, 11, 5, HAT[(i + 2) % 6]);
        sumo_disc(x, y, 3, i % 4 ? i % 3 ? RGB(92, 62, 44) : RGB(222, 180, 90) : HAT[i % 6]);
    }
    bar(0, y0 + 6, 240, 4, RGB(240, 232, 214));          /* the back line, the paint, the three-point line */
    bar(hx - 32, y0 + 10, 64, 78, RGB(30, 104, 128));
    for (i = 0; i < 2; i++) bar(hx - 33 + i * 64, y0 + 10, 2, 78, RGB(240, 232, 214));
    bar(hx - 33, y0 + 87, 66, 2, RGB(240, 232, 214));
    for (i = -20; i <= 20; i++) bar(hx + (int32_t)(dr_sin(4.5f * (float)i) * 24.0f) - 1, y0 + 88 + (int32_t)(dr_cos(4.5f * (float)i) * 20.0f) - 1, 2, 2, RGB(240, 232, 214));
    for (i = -57; i <= 57; i++) bar(hx + (int32_t)(dr_sin((float)i) * HB_LINE) - 1, hy + (int32_t)(dr_cos((float)i) * HB_LINE) - 1, 3, 3, RGB(240, 232, 214));
    for (i = 0; i < 2; i++) bar(i ? hx + 103 : hx - 105, y0 + 10, 3, 92, RGB(240, 232, 214));
    for (int s = 0; s < 2; s++) {                        /* the spot, the aim */
        const shooter_t *p = &hc.p[s];
        float ux = dr_sin(p->a), uy = -dr_cos(p->a);
        int run = p->pose >= HB_DOWN && p->run < HB_RUN;
        if (p->pose < HB_DOWN || hc.buzzed) continue;
        x = (int32_t)(p->x + 0.5f);
        y = y0 + (int32_t)(p->y + 0.5f);
        if (run) {                                       /* this is where: a ring closing in, and a flash */
            r = 14 + (int32_t)((1.0f - p->run / HB_RUN) * 26.0f);
            for (i = 0; i < 36; i++) bar(x + (int32_t)(dr_sin(10.0f * (float)i) * (float)r) - 1, y - (int32_t)(dr_cos(10.0f * (float)i) * (float)r) - 1, 3, 3, hb_drawn / 70u & 1u ? C_WHITE : HB_INK[s]);
        }
        sumo_disc(x, y, 16, HB_INK[s]);
        sumo_disc(x, y, 14, p->three ? RGB(150, 116, 30) : RGB(38, 62, 108));
        if (p->three) blocks(x < 120 ? x + 20 : x - 26, y - 5, 2, "3", RGB(255, 214, 80));
        for (i = 4; i < 12; i++) bar(x + (int32_t)(ux * (float)(i * 5)) - 1, y + (int32_t)(uy * (float)(i * 5)) - 1, i > 9 ? 4 : 3, i > 9 ? 4 : 3, i & 1 ? C_WHITE : HB_INK[s]);
        if (p->hold > 0.0f && (hb_demo || !opt(HB_LEVEL))) {     /* EASY: where it will come down */
            float d = hb_reach(p->hold);
            for (i = 0; i < 12; i++) bar(x + (int32_t)(ux * d + dr_sin(30.0f * (float)i) * 7.0f) - 1, y + (int32_t)(uy * d - dr_cos(30.0f * (float)i) * 7.0f) - 1, 3, 3, HB_INK[s]);
        }
    }
    bar(hx - 28, hy - 20, 56, 6, C_BLACK);               /* the board, edge on; the arm; the ring and its net, from above */
    bar(hx - 27, hy - 19, 54, 4, RGB(244, 246, 250));
    bar(hx - 9, hy - 16, 18, 2, RGB(220, 70, 54));
    bar(hx - 3, hy - 14, 6, 4, RGB(250, 106, 38));
    wag = hc.swish < 0.45f ? (int32_t)(dr_sin(hc.swish * 1600.0f) * 2.0f) : 0;
    sumo_disc(hx, hy, 11, RGB(18, 34, 62));
    for (i = 0; i < 12; i++) {
        float in = 6.0f + (hc.swish < 0.3f ? 2.0f : 0.0f);
        for (r = 0; r < 4; r++) {
            float at = 10.0f + (in - 10.0f) * (float)r / 3.0f, turn = 30.0f * (float)i + (float)(r * (i & 1 ? 9 : -9));
            bar(hx + (int32_t)(dr_sin(turn) * at) + wag * r / 3, hy - (int32_t)(dr_cos(turn) * at), 1, 1, RGB(214, 220, 232));
        }
        bar(hx + (int32_t)(dr_sin(30.0f * (float)i) * in) + wag, hy - (int32_t)(dr_cos(30.0f * (float)i) * in), 2, 2, C_WHITE);
    }
    for (int s = 0; s < 2; s++)                          /* a ball in the net is under the ring */
        for (i = 0; i < HB_BALLS; i++) if (hc.p[s].b[i].on && hc.p[s].b[i].how == HB_IN) hb_ball(hx, hy, 6 - (int32_t)(hc.p[s].b[i].t * 9.0f), 0);
    for (i = 0; i < 48; i++) bar(hx + (int32_t)(dr_sin(7.5f * (float)i) * 11.0f) - 1, hy - (int32_t)(dr_cos(7.5f * (float)i) * 11.0f) - 1, 3, 3, RGB(255, 112, 40));
    for (int s = 0; s < 2; s++) if (hc.p[s].y < hc.p[!s].y) hb_player(s, y0);
    for (int s = 1; s >= 0; s--) if (hc.p[s].y >= hc.p[!s].y) hb_player(s, y0);
    for (int s = 0; s < 2; s++)                          /* the balls: nearer the eye the higher they are, their shadows farther off */
        for (i = 0; i < HB_BALLS; i++) {
            const hball_t *b = &hc.p[s].b[i];
            float u = b->t / (b->len > 0.0f ? b->len : 1.0f), rise;
            if (!b->on || b->how == HB_IN) continue;
            if (b->how == HB_FLY) {
                rise = u * (1.0f - u) * 4.0f * (3.0f + 6.0f * (b->len - 0.5f));
                x = (int32_t)(b->x0 + (b->x1 - b->x0) * u);
                y = y0 + (int32_t)(b->y0 + (b->y1 - b->y0) * u);
                sumo_disc(x + (int32_t)(rise * 2.0f) + 1, y + (int32_t)(rise * 3.0f) + 1, 5, RGB(20, 34, 62));
                hb_ball(x, y, 5 + (int32_t)(rise + 0.5f), hc.p[s].streak >= 3);
            } else hb_ball((int32_t)(b->x1 + b->dx * b->t), y0 + (int32_t)(b->y1 + b->dy * b->t), 6 - (int32_t)(b->t * 3.0f), 0);
        }
    if (!hb_demo && !hc.buzzed)
        for (int s = 0; s < 2; s++) {                    /* the shot clock under a player, the power beside it */
            const shooter_t *p = &hc.p[s];
            int32_t w = (int32_t)(u_clamp(p->clock / hc.limit, 0.0f, 1.0f) * 26.0f), h = (int32_t)(u_clamp(p->hold / HB_FULL, 0.0f, 1.0f) * 36.0f);
            if (!hb_ready(p)) continue;
            x = (int32_t)p->x;
            y = y0 + (int32_t)p->y;
            bar(x - 14, y + 19, 28, 6, C_BLACK);
            bar(x - 13, y + 20, w, 4, p->clock < 1.0f && hb_drawn / 90u & 1u ? RGB(255, 60, 50) : C_WHITE);
            r = x < 120 ? x - 29 : x + 21;
            bar(r, y - 19, 8, 40, C_BLACK);
            bar(r + 1, y + 20 - h, 6, h, h > 30 ? RGB(255, 80, 60) : h > 17 ? RGB(255, 206, 70) : RGB(110, 230, 130));
            for (i = 1; i < 4; i++) bar(r + 1, y + 20 - i * 9, 6, 1, RGB(120, 120, 134));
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
