/* SPDX-License-Identifier: GPL-3.0-or-later
 * COMET: the controls, the drawing and the sound; the rules are in comet_rules.h. */
#include "comet_rules.h"

enum { CO_PLAYERS, CO_LEVEL, CO_POINTS, CO_SUN };
#define NTAIL 4
static comet_t cg;
static struct { int32_t x[NTAIL], y[NTAIL], pad[2], sun; uint8_t on, s[2], hint; uint32_t tail_at; } cv;
static uint8_t c_demo;
static float c_owed;

static void comet_start(int demo)
{
    static const uint8_t TO[4] = {3, 7, 11, 15};
    c_demo = (uint8_t)demo;
    c_owed = 0.0f;
    cv.on = 0;
    if (demo) co_new(&cg, (float)DEMO_H, 1, 1, 1, 99, SUN_DRIFT, seed());
    else co_new(&cg, 240.0f, 0, !opt(CO_PLAYERS), opt(CO_LEVEL), TO[opt(CO_POINTS)], opt(CO_SUN), seed());
}

static void comet_event(uint32_t ev)
{
    static const uint16_t NOTE[8] = {262, 311, 349, 392, 466, 523, 622, 698};   /* a rally climbs a scale */
    if (ev & EV_POINT) {
        char a[16], t[8];
        beep(98, 320);
        num(a, cg.score[0]);
        put(a, sizeof a, " TO ");
        num(t, cg.score[1]);
        put(a, sizeof a, t);
        say(a, "");
        if (ev & EV_WIN) {
            int two = opt(CO_PLAYERS), left = cg.over == 1;
            game_over(two ? left ? "LEFT WINS" : "RIGHT WINS" : left ? "YOU WIN" : "FM-1 WINS", "PLAY OR HOME", two || left);
        }
    } else if (ev & EV_HIT)
        beep(NOTE[cg.hits < 8u ? cg.hits - 1u : 7u], 70);
    else if (ev & EV_WALL)
        beep(147, 25);
}

static void comet_step(float dt)
{
    if (!c_demo) {                       /* the keys move a shield too: of a pair, the lower one down */
        uint32_t k = keys_down();
        int l = !!(k & KEY_L1) - !!(k & KEY_L2), r = !!(k & KEY_R1) - !!(k & KEY_R2);
        if (!opt(CO_PLAYERS)) { l = l ? l : r; r = 0; }
        if (l) co_move(&cg, 0, (float)l * 260.0f * dt);
        if (r) co_move(&cg, 1, (float)r * 260.0f * dt);
    }
    for (c_owed += dt; c_owed >= STEP; c_owed -= STEP) {
        uint32_t ev = co_step(&cg);
        if (!c_demo) comet_event(ev);
    }
}

static void comet_knob(int k, int32_t d, int fast)
{
    if (opt(CO_PLAYERS) && k != KNOB_SEL && k != 0)
        return;                          /* two players: SELECT left, K1 right; one: any of the five. Clockwise is up */
    co_move(&cg, opt(CO_PLAYERS) && k == 0, -9.0f * (float)d * (fast ? 1.6f : 1.0f));
}

static void comet_changes(void)
{
    uint8_t on = cg.wait <= 0.0f && !cg.over;
    int32_t i, x = (int32_t)(cg.x + 16.5f) - 16, y = (int32_t)(cg.y + 0.5f), s = (int32_t)(cg.sun + 0.5f);
    uint32_t now = plat_ms();
    if (cv.s[0] != cg.score[0] || cv.s[1] != cg.score[1]) {
        cv.s[0] = cg.score[0];
        cv.s[1] = cg.score[1];
        if (!c_demo) dirty(36, 8, 168, 20);
    }
    {   /* two players: whose knob is whose, until the first comet flies */
        uint8_t hint = !c_demo && opt(CO_PLAYERS) && cg.wait > 0.0f && !cg.score[0] && !cg.score[1];
        if (hint != cv.hint) dirty(30, 180, 180, 10);
        cv.hint = hint;
    }
    if (s != cv.sun) {
        dirty(104, (s < cv.sun ? s : cv.sun) - 16, 32, 32 + (s < cv.sun ? cv.sun - s : s - cv.sun));
        cv.sun = s;
    }
    for (i = 0; i < 2; i++) {
        int32_t p = (int32_t)(cg.pad[i] + 0.5f), was = cv.pad[i], top = p < was ? p : was;
        if (p != was) dirty(i ? 222 : 8, top - 20, 10, p + was - 2 * top + 40);
        cv.pad[i] = p;
    }
    if (on && (!cv.on || x != cv.x[0] || y != cv.y[0])) {
        int32_t lx, ly, hx, hy;
        if (!cv.on) for (i = 0; i < NTAIL; i++) { cv.x[i] = x; cv.y[i] = y; }
        lx = hx = x; ly = hy = y;
        for (i = 0; i < NTAIL; i++) {    /* the comet and its tail, before and after: one piece */
            if (cv.x[i] < lx) lx = cv.x[i];
            if (cv.x[i] > hx) hx = cv.x[i];
            if (cv.y[i] < ly) ly = cv.y[i];
            if (cv.y[i] > hy) hy = cv.y[i];
        }
        if (now - cv.tail_at >= 30u) {
            cv.tail_at = now;
            for (i = NTAIL - 1; i > 0; i--) { cv.x[i] = cv.x[i - 1]; cv.y[i] = cv.y[i - 1]; }
        }
        cv.x[0] = x;
        cv.y[0] = y;
        dirty(lx - 4, ly - 4, hx - lx + 8, hy - ly + 8);
    } else if (!on && cv.on)
        for (i = 0; i < NTAIL; i++) dirty(cv.x[i] - 4, cv.y[i] - 4, 8, 8);
    cv.on = on;
}

static void comet_scene(void)
{
    static const uint8_t STAR[18][2] = {{31, 20}, {58, 71}, {84, 33}, {99, 140}, {47, 118}, {70, 190}, {36, 215}, {90, 228},
        {150, 18}, {171, 60}, {204, 38}, {190, 101}, {158, 132}, {209, 150}, {177, 184}, {146, 214}, {205, 222}, {66, 158}};
    static const uint16_t TAIL[NTAIL] = {RGB(255, 255, 255), RGB(150, 190, 255), RGB(80, 110, 210), RGB(40, 50, 120)};
    int32_t i;
    char t[8];
    bar(0, 0, 240, 240, RGB(6, 8, 26));
    for (i = 0; i < 18; i++)
        bar(STAR[i][0], STAR[i][1], 1 + i % 2, 1 + i % 2, RGB(90, 95, 140));
    if (c_demo || opt(CO_SUN) != SUN_OFF) {              /* the sun: an octagon in two tones */
        bar(110, cv.sun - 15, 20, 30, RGB(200, 70, 20));
        bar(105, cv.sun - 10, 30, 20, RGB(200, 70, 20));
        bar(114, cv.sun - 10, 12, 20, RGB(255, 200, 60));
        bar(110, cv.sun - 6, 20, 12, RGB(255, 200, 60));
    }
    if (!c_demo) {
        num(t, cv.s[0]);
        blocks(40, 8, 4, t, C_CY);
        num(t, cv.s[1]);
        blocks(200 - blocks_w(t, 4), 8, 4, t, C_OR);
    }
    if (cv.hint) {
        blocks(34, 180, 2, "SELECT", C_CY);
        blocks(206 - blocks_w("K1", 2), 180, 2, "K1", C_OR);
    }
    if (cv.on)
        for (i = NTAIL - 1; i >= 0; i--) {
            int32_t r = 4 - i;
            bar(cv.x[i] - r, cv.y[i] - r, 2 * r, 2 * r, TAIL[i]);
        }
    for (i = 0; i < 2; i++) {            /* the shields bulge towards the sun */
        int32_t x = i ? 222 : 8, y = cv.pad[i], in = i ? 0 : 5, out = i ? 5 : 0;
        uint16_t c = i ? C_OR : C_CY;
        bar(x + out, y - 20, 5, 8, c);
        bar(x + 3, y - 14, 5, 28, c);
        bar(x + out, y + 12, 5, 8, c);
        bar(x + in, y - 8, 5, 16, c);
    }
}

#ifdef PLAT_HOST
static int comet_expect(const char *what, int *got)
{
    if (!strcmp(what, "left")) *got = cg.score[0];
    else if (!strcmp(what, "right")) *got = cg.score[1];
    else if (!strcmp(what, "pad0")) *got = (int)(cg.pad[0] + 0.5f);
    else if (!strcmp(what, "pad1")) *got = (int)(cg.pad[1] + 0.5f);
    else return 0;
    return 1;
}
#endif

static const cart_t COMET_CART = {
    "COMET", RGB(255, 200, 60),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"POINTS", 4, 1, {"3", "7", "11", "15"}}, {"SUN", 3, SUN_STILL, {"STILL", "DRIFT", "OFF"}}},
    comet_start, comet_step, comet_knob, comet_changes, comet_scene, CART_EXPECT(comet_expect), 0};
