/* SPDX-License-Identifier: GPL-3.0-or-later
 * TANDEM: the controls, the drawing and the sound; the rules are in tandem_rules.h.
 * The whole view moves, so it is drawn whole, 30 times a second. */
#include "tandem_rules.h"

enum { TN_CREW, TN_LEVEL };
static tandem_t ng;
static uint8_t n_demo, n_force;
static float n_owed, n_age;
static uint32_t n_drawn, n_splat, n_leg;

static void tandem_start(int demo)
{
    n_demo = (uint8_t)demo;
    n_owed = n_age = 0.0f;
    n_force = 1;
    n_splat = n_leg = 0;
    if (demo) tn_new(&ng, 22.0f, (float)DEMO_H - 4.0f, 3, 1, seed());
    else tn_new(&ng, 28.0f, 236.0f, opt(TN_CREW) ? 0 : 2, opt(TN_LEVEL), seed());
}

static void tandem_event(uint32_t ev)
{
    if (ev & (NEV_ROLL | NEV_HIT)) n_splat = plat_ms() | 1u;
    if (ev & NEV_LEG) n_leg = plat_ms() | 1u;
    if (n_demo) return;
    if (ev & NEV_END) {
        static char line[16], under[28];
        char t[8];
        uint32_t was = best(0), top = best(ng.points);
        line[0] = under[0] = 0;
        num(t, ng.points);
        put(line, sizeof line, t);
        put(line, sizeof line, " POINTS");
        put(under, sizeof under, ng.points > was ? "A NEW BEST" : "BEST ");
        num(t, top);
        if (ng.points <= was) put(under, sizeof under, t);
        beep(78, 420);
        game_over(line, under, ng.points > was);
    } else if (ev & NEV_HIT) { beep(78, 320); say("ROCK", ""); }
    else if (ev & NEV_ROLL) { beep(156, 220); say("EGG LOST", ""); }
    else if (ev & NEV_LEG) { beep(880, 280); say("BURROW", ""); }
    else if (ev & NEV_EGG) beep(1319, 110);
    else if (ev & NEV_GRUB) beep(740, 45);
}

static void tandem_step(float dt)
{
    n_age += dt;
    if (!n_demo) {                       /* the keys carry too: of a pair, the lower one down */
        uint32_t k = keys_down();
        int l = !!(k & KEY_L1) - !!(k & KEY_L2), r = !!(k & KEY_R1) - !!(k & KEY_R2);
        if (!opt(TN_CREW)) { l = l ? l : r; r = 0; }
        if (l) tn_move(&ng, 0, (float)l * 110.0f * dt);
        if (r) tn_move(&ng, 1, (float)r * 110.0f * dt);
    }
    for (n_owed += dt; n_owed >= STEP; n_owed -= STEP) {
        uint32_t ev = tn_step(&ng);
        if (ev) tandem_event(ev);
        if (n_demo && ng.over) tandem_start(1);
    }
}

static void tandem_knob(int k, int32_t d, int fast)      /* a crew of two: SELECT and K1; with the FM-1: any knob. Clockwise is up */
{
    if (opt(TN_CREW) && k != KNOB_SEL && k != 0) return;
    tn_move(&ng, opt(TN_CREW) && k == 0, -6.0f * (float)d * (fast ? 1.6f : 1.0f));
}

static void tandem_changes(void)
{
    uint32_t now = plat_ms();
    if (!n_force && now - n_drawn < 33u) return;
    n_force = 0;
    n_drawn = now;
    dirty(0, 0, 240, n_demo ? DEMO_H : 240);
}

static void tandem_egg(int32_t x, int32_t y, int roll)   /* its foot at y */
{
    bar(x - 3, y - 11, 6, 11, RGB(250, 240, 214));
    bar(x - 5, y - 8, 10, 6, RGB(250, 240, 214));
    bar(x - 4, y - 2, 8, 2, RGB(206, 190, 160));
    bar(x - 3 + (roll & 3) * 2, y - 8, 2, 2, RGB(120, 190, 170));
    bar(x + 1 - (roll >> 1 & 1) * 3, y - 5, 2, 2, RGB(120, 190, 170));
}

static void tandem_mole(int32_t x, int32_t y, int s)     /* it holds the plank's end, at y, in its paws */
{
    uint16_t fur = RGB(92, 74, 88), dark = RGB(60, 46, 60), hat = s ? C_OR : C_CY;
    int32_t f = s ? -1 : 1, spin = (int32_t)(n_drawn / 45u % 3u);
    if (ng.safe > 0.0f && n_age > 2.0f && n_drawn / 90u & 1u) return;    /* it blinks while it is safe */
    bar(x - 6, y - 11, 12, 15, fur);
    bar(x - 4, y + 4, 3, 2, RGB(250, 170, 160));
    bar(x + 1, y + 4, 3, 2, RGB(250, 170, 160));
    bar(x + (f > 0 ? 5 : -9), y - 9, 4, 4, RGB(250, 170, 160));  /* the snout, to its friend */
    bar(x + f * 2 - 1, y - 10, 2, 2, C_WHITE);
    bar(x - 4 * f - 1, y - 4, 3, 6, dark);
    bar(x + f * 3 - 2, y - 2, 5, 3, RGB(250, 170, 160));
    bar(x - 6, y - 15, 12, 4, hat);
    bar(x - 4, y - 17, 8, 2, hat);
    bar(x - 1, y - 20, 2, 3, RGB(200, 200, 210));
    bar(x - (spin == 0 ? 10 : spin == 1 ? 6 : 2), y - 22, spin == 0 ? 20 : spin == 1 ? 12 : 4, 2, RGB(225, 230, 240));
}

static void tandem_scene(void)
{
    static const uint16_t GRUB[5] = {0x0E, 0x1F, 0x3B, 0x71, 0x60};
    int32_t h = n_demo ? DEMO_H : 240, top = (int32_t)ng.top, c, i, x, y;
    int leg = ng.legs % 4;
    static const uint16_t ROCK[4] = {RGB(64, 50, 92), RGB(48, 72, 92), RGB(92, 58, 58), RGB(56, 78, 58)};
    static const uint16_t RIM[4] = {RGB(140, 112, 184), RGB(104, 156, 184), RGB(196, 126, 104), RGB(132, 172, 112)};
    static const uint16_t AIR[4] = {RGB(24, 18, 40), RGB(16, 28, 40), RGB(38, 22, 28), RGB(20, 32, 26)};
    char t[8];
    bar(0, 0, 240, h, AIR[leg]);
    for (i = 0; i < 9; i++) {                            /* crystals in the far wall, slower than the rock */
        x = 250 - (top / 3 + i * 61) % 270;
        y = 40 + i * 47 % (h - 60);
        bar(x, y, 3, 8, ROCK[leg]);
        bar(x + 3, y + 3, 3, 5, ROCK[leg]);
    }
    for (c = top / TN_COL; c * TN_COL < top + 240; c++) {
        int32_t r = ng.ct[c % TN_NCOL], b = ng.cb[c % TN_NCOL];
        x = c * TN_COL - top;
        bar(x, 0, TN_COL, r - 3, ROCK[leg]);
        bar(x, r - 3, TN_COL, 3, RIM[leg]);
        bar(x, b, TN_COL, 3, RIM[leg]);
        bar(x, b + 3, TN_COL, h - b - 3, ROCK[leg]);
        if (c && c % TN_LEG == 13) {                     /* a burrow's sign on the floor (it counts at the screen's left) */
            bar(x + 3, b - 18, 3, 18, RGB(150, 110, 70));
            bar(x - 5, b - 24, 19, 10, RGB(206, 160, 98));
        }
    }
    for (i = 0; i < TN_NOBJ; i++) {
        const item_t *o = &ng.o[i];
        x = (int32_t)(o->x - ng.top);
        y = (int32_t)o->y;
        if (o->kind == TO_NONE || x > 250) continue;
        if (o->kind == TO_GRUB) sprite(x - 7, y - 5 + (int32_t)((n_drawn / 200u + (uint32_t)i) & 1u), 2, GRUB, 7, 5, 0, RGB(170, 230, 120));
        else {                                           /* an egg on a little leaf */
            bar(x - 8, y, 16, 3, RGB(110, 180, 90));
            tandem_egg(x, y, 0);
        }
    }
    for (i = -8; i < 8; i++) {                           /* the plank */
        float s = TN_HALF * ((float)i + 0.5f) / 8.0f;
        x = 110 + (int32_t)(s - 3.2f);
        y = (int32_t)(tn_at(&ng, s) + 0.5f);
        bar(x, y, 7, 4, RGB(204, 150, 88));
        bar(x, y + 3, 7, 2, RGB(140, 94, 58));
    }
    for (i = 0; i < ng.ne; i++)
        tandem_egg(110 + (int32_t)ng.e[i].s, (int32_t)(tn_at(&ng, u_clamp(ng.e[i].s, -TN_HALF, TN_HALF)) + 0.5f), (int)(ng.e[i].s + 100.0f) / 5);
    tandem_mole((int32_t)TN_XL, (int32_t)(ng.y[0] + 0.5f), 0);
    tandem_mole((int32_t)TN_XR, (int32_t)(ng.y[1] + 0.5f), 1);
    if (n_splat && n_drawn - n_splat < 800u) {           /* a lost egg, on its way down */
        float q = (float)(n_drawn - n_splat) * 0.001f;
        x = (int32_t)(ng.lost_x - q * 50.0f);
        y = (int32_t)(ng.lost_y - 30.0f * q + 260.0f * q * q);
        for (i = 0; i < 5; i++) bar(x + (int32_t)((float)(i - 2) * q * 40.0f), y + (i & 1) * 5, 4, 4, i == 2 ? RGB(255, 196, 60) : RGB(250, 240, 214));
    }
    if (n_demo) { bar(0, 0, 240, 4, ROCK[leg]); return; }
    bar(0, 0, 240, 22, C_BLACK);
    num(t, ng.points);
    blocks(8, 4, 3, t, C_WHITE);
    for (i = 0; i < TN_EGGS; i++) {
        uint16_t e = i < ng.ne ? RGB(250, 240, 214) : RGB(54, 50, 60);
        bar(222 - i * 14, 5, 6, 12, e);
        bar(220 - i * 14, 8, 10, 7, e);
    }
    if (n_age < 3.5f) {
        bar(12, 196, 216, 40, C_BLACK);
        centred(120, 202, 2, opt(TN_CREW) ? "SELECT AND K1 LIFT AN END" : "ANY KNOB LIFTS YOUR END", C_WHITE);
        centred(120, 218, 2, "KEEP THE EGGS LEVEL", RGB(250, 240, 214));
    } else if (n_leg && n_drawn - n_leg < 1500u) {
        char line[12] = "BURROW ";
        num(t, ng.legs);
        put(line, sizeof line, t);
        centred(120, 6, 2, line, RGB(255, 225, 110));
    }
}

#ifdef PLAT_HOST
static int tandem_expect(const char *what, int *got)
{
    if (!strcmp(what, "score")) *got = (int)ng.points;
    else if (!strcmp(what, "eggs")) *got = ng.ne;
    else if (!strcmp(what, "want0")) *got = (int)(ng.want[0] + 0.5f);
    else if (!strcmp(what, "want1")) *got = (int)(ng.want[1] + 0.5f);
    else return 0;
    return 1;
}
#endif

static const cart_t TANDEM_CART = {
    "TANDEM", RGB(178, 150, 235),
    {{"CREW", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}},
    tandem_start, tandem_step, tandem_knob, tandem_changes, tandem_scene, CART_EXPECT(tandem_expect), 0};
