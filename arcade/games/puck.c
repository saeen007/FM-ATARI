/* SPDX-License-Identifier: GPL-3.0-or-later
 * PUCK: the controls, the drawing and the sound; the rules are in puck_rules.h.
 * Three keys a player, the same way round on both sides: shoot (hold), pass (or another skater), tackle. */
#include "puck_rules.h"

enum { IH_VERSUS, IH_LEVEL, IH_SECS, IH_SKATERS };
#define IH_CUTS 40
static rink_t ir;
static uint8_t ih_demo, ih_force, ih_cut;
static float ih_owed, ih_red;            /* ih_red: the goal lamp */
static uint32_t ih_drawn, ih_note, ih_hum;
static const char *ih_word;
static struct { uint8_t x, y; } ih_mark[IH_CUTS];        /* what the skates have cut into the ice */

static void puck_start(int demo)
{
    static const uint8_t SECS[3] = {60, 90, 120};
    ih_demo = (uint8_t)demo;
    ih_owed = ih_red = 0.0f;
    ih_force = 1;
    ih_note = ih_hum = 0;
    ih_cut = 0;
    for (int i = 0; i < IH_CUTS; i++) ih_mark[i].x = 0;
    if (demo) ih_new(&ir, 1, 1, 1, 90.0f, 2, seed());
    else ih_new(&ir, 0, !opt(IH_VERSUS), opt(IH_LEVEL), (float)SECS[opt(IH_SECS)], 2 + opt(IH_SKATERS), seed());
}

static void puck_event(uint32_t ev)
{
    int two = opt(IH_VERSUS);
    if (ev & IHV_GOAL) { ih_red = 1.8f; ih_note = plat_ms() | 1u; ih_word = "GOAL"; }
    if (ev & IHV_EXTRA) { ih_note = plat_ms() | 1u; ih_word = "NEXT GOAL WINS"; }
    if (ih_demo) return;
    if (ev & IHV_END) {
        static char line[28];
        char t[8];
        int l = ir.goals[0], r = ir.goals[1];
        num(line, (uint32_t)l);
        put(line, sizeof line, " TO ");
        num(t, (uint32_t)r);
        put(line, sizeof line, t);
        game_over(l == r ? "A DRAW" : two ? l > r ? "LEFT WINS" : "RIGHT WINS" : l > r ? "YOU WIN" : "FM-1 WINS", line, two || l >= r);
    } else if (ev & IHV_GOAL) { beep(233, 900); say(two ? ir.by ? "RIGHT SCORES" : "LEFT SCORES" : ir.by ? "FM-1 SCORES" : "YOU SCORE", ""); }
    else if (ev & IHV_EXTRA) { beep(147, 600); say("NEXT GOAL WINS", ""); }
    else if (ev & IHV_FACE) beep(2093, 160);
    else if (ev & IHV_LAST) beep(880, 300);
    else if (ev & IHV_SAVE) beep(196, 130);
    else if (ev & IHV_HIT) beep(73, 170);
    else if (ev & IHV_SHOT) beep(392, 60);
    else if (ev & IHV_PASS) beep(587, 40);
    else if (ev & IHV_BOARD) beep(131, 40);
    else if (ev & IHV_DASH) beep(110, 50);
    else if (ev & IHV_TAKE) beep(784, 20);
}

static void puck_step(float dt)
{
    uint32_t k = keys_down(), now = plat_ms();
    if (!ih_demo) {                      /* alone, either three (the tanks' keys) */
        int two = opt(IH_VERSUS), l = !two;
        ir.shoot[0] = (k & TF_KL0) || (l && (k & TF_KR0));
        ir.pass[0] = (k & TF_KL1) || (l && (k & TF_KR1));
        ir.tackle[0] = (k & TF_KL2) || (l && (k & TF_KR2));
        if (two) {
            ir.shoot[1] = (k & TF_KR0) != 0u;
            ir.pass[1] = (k & TF_KR1) != 0u;
            ir.tackle[1] = (k & TF_KR2) != 0u;
        }
        for (int s = 0; s <= two; s++)
            if (ir.has == ir.me[s] && ir.s[ir.me[s]].hold > 0.0f && now - ih_hum > 60u) {        /* winding up */
                ih_hum = now;
                beep(200u + (uint32_t)(u_clamp(ir.s[ir.me[s]].hold / IH_FULL, 0.0f, 1.0f) * 300.0f), 22);
            }
    }
    if (ih_red > 0.0f) ih_red -= dt;
    for (ih_owed += dt; ih_owed >= STEP; ih_owed -= STEP) {
        uint32_t ev = ih_step(&ir);
        if (ev) puck_event(ev);
        if (ih_demo && ir.st == IK2_OVER) puck_start(1);
    }
}

static void puck_knob(int k, int32_t d, int fast)        /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(IH_VERSUS) && k != KNOB_SEL && k != 0) return;
    ih_turn(&ir, opt(IH_VERSUS) && k == 0, (fast ? 24.0f : 14.0f) * (float)d);
}

static void puck_changes(void)
{
    uint32_t now = plat_ms();
    if (!ih_force && now - ih_drawn < 33u) return;
    ih_force = 0;
    ih_drawn = now;
    if (ir.st == IK2_PLAY) {
        const skate_t *p = &ir.s[now / 33u % IH_MAX];
        if (p->on) { ih_mark[ih_cut].x = (uint8_t)p->x; ih_mark[ih_cut].y = (uint8_t)p->y; ih_cut = (uint8_t)((ih_cut + 1u) % IH_CUTS); }
    }
    dirty(0, 0, 240, ih_demo ? DEMO_H : 240);
}

static const uint16_t IH_INK[2] = {RGB(40, 190, 215), RGB(250, 130, 40)};

static void ih_skater(int i, int32_t y0)         /* a penguin, or a polar bear */
{
    const skate_t *p = &ir.s[i];
    int s = ih_side(i), bob = p->down <= 0.0f && (int)(ih_drawn / 130u + (uint32_t)i) & 1;
    int32_t x = (int32_t)(p->x + 0.5f), y = y0 + (int32_t)(p->y + 0.5f), dx = (int32_t)(dr_sin(p->a) * 3.0f), dy = (int32_t)(-dr_cos(p->a) * 2.0f);
    uint16_t body = s ? RGB(246, 244, 236) : RGB(40, 44, 62), edge = s ? RGB(170, 176, 190) : RGB(18, 20, 32);
    if (p->down > 0.0f) {                                /* on its back, legs up */
        bar(x - 10, y - 5, 20, 9, edge);
        bar(x - 9, y - 4, 18, 7, body);
        bar(x - 4, y - 4, 8, 7, IH_INK[s]);
        for (int32_t k = 0; k < 3; k++) bar(x + (int32_t)(dr_sin((float)(ih_drawn % 1440u) * 0.5f + 120.0f * (float)k) * 9.0f) - 1, y - 12 + (int32_t)(dr_cos((float)(ih_drawn % 1440u) * 0.5f + 120.0f * (float)k) * 3.0f), 3, 3, RGB(255, 210, 60));
        return;
    }
    bar(x - 6, y + 4, 12, 3, RGB(176, 206, 224));        /* the shadow, the skates */
    bar(x - 5, y + 2 + bob, 4, 3, edge);
    bar(x + 1, y + 3 - bob, 4, 3, edge);
    bar(x - 7, y - 8, 14, 12, edge);
    bar(x - 6, y - 7, 12, 10, IH_INK[s]);
    bar(x - 7, y - 6, 2, 7, body);
    bar(x + 5, y - 6, 2, 7, body);
    if (!s) bar(x - 2 + dx / 2, y - 3, 4, 5, C_WHITE);
    x += dx;                                             /* the head looks where it goes */
    y += dy;
    if (s) { bar(x - 6, y - 17, 3, 3, body); bar(x + 3, y - 17, 3, 3, body); }
    bar(x - 6, y - 15, 12, 9, edge);
    bar(x - 5, y - 15, 10, 8, body);
    if (dy <= 1) {                                       /* a face, unless it goes up the screen */
        if (-dr_cos(p->a) > -0.5f) {
            bar(x - 3 + dx / 2, y - 12, 2, 2, s ? C_BLACK : C_WHITE);
            bar(x + 1 + dx / 2, y - 12, 2, 2, s ? C_BLACK : C_WHITE);
            bar(x - 1 + dx, y - 10, 3, 2, s ? C_BLACK : RGB(255, 170, 40));
        }
    }
    if (p->dash > 0.0f) for (int32_t k = 1; k < 4; k++) bar((int32_t)(p->x - dr_sin(p->a) * (float)(k * 6)) - 2, y0 + (int32_t)(p->y + dr_cos(p->a) * (float)(k * 6)) - 1, 4, 2, IH_INK[s]);
}

static void puck_scene(void)
{
    static const uint16_t ICE = RGB(222, 238, 246), RED = RGB(214, 70, 74), BLUE = RGB(70, 116, 200);
    int32_t y0 = ih_demo ? -10 : 46, i, x, y, w;
    char t[8];
    bar(0, 0, 240, 240, RGB(30, 34, 58));                /* the stands */
    for (i = 0; i < 40; i++) {
        x = i % 20 * 12 + (i / 20) * 6;
        y = (i / 20 ? y0 - 8 : y0 - 16) - (ih_red > 0.0f && (ih_drawn / 90u + (uint32_t)i) & 1u ? 3 : 0);
        bar(x, y, 8, 7, i * 7 % 5 ? i & 1 ? RGB(90, 170, 200) : RGB(220, 140, 80) : RGB(200, 200, 210));
        bar(x + 2, y - 4, 4, 5, RGB(226, 184, 148));
    }
    for (i = 0; i < 188; i++) {                          /* the ice, its round corners, the boards */
        int32_t in = 0, v = i < 34 ? 34 - i : i > 154 ? i - 154 : 0;
        if (y0 + i < oy - 1 || y0 + i > oy + (int32_t)cv_h) continue;
        while (v && (30 - in) * (30 - in) + v * v > 34 * 34 && in < 30) in++;
        if (v > 30) in = in < 8 ? 8 : in;
        bar(8 + in, y0 + i, 224 - in * 2, 1, RGB(250, 206, 70));
        if (i > 1 && i < 186) bar(11 + in, y0 + i, 218 - in * 2, 1, ICE);
    }
    bar(118, y0 + 4, 4, 180, RED);
    bar(82, y0 + 4, 3, 180, BLUE);
    bar(155, y0 + 4, 3, 180, BLUE);
    for (i = 0; i < 40; i++) bar(120 + (int32_t)(dr_sin(9.0f * (float)i) * 24.0f) - 1, y0 + 94 - (int32_t)(dr_cos(9.0f * (float)i) * 24.0f) - 1, 2, 2, BLUE);
    for (i = 0; i < 4; i++) {
        x = i & 1 ? 184 : 56;
        y = y0 + (i & 2 ? 142 : 46);
        for (w = 0; w < 24; w++) bar(x + (int32_t)(dr_sin(15.0f * (float)w) * 14.0f) - 1, y - (int32_t)(dr_cos(15.0f * (float)w) * 14.0f) - 1, 2, 2, RGB(236, 150, 156));
        bar(x - 2, y - 2, 4, 4, RED);
    }
    for (i = 0; i < IH_CUTS; i++) if (ih_mark[i].x) bar(ih_mark[i].x - 3, y0 + ih_mark[i].y + 5, 6, 1, RGB(196, 218, 232));
    for (int s = 0; s < 2; s++) {                        /* the goals, the creases, the keepers */
        int lit = ih_red > 0.0f && ir.by != s && ih_drawn / 100u & 1u;
        x = s ? 228 : 3;
        for (i = 0; i <= 18; i++) { w = 14 - i * i * 14 / 340; bar(s ? 228 - w : 12, y0 + 94 - i, w, 1, RGB(150, 204, 236)); bar(s ? 228 - w : 12, y0 + 94 + i, w, 1, RGB(150, 204, 236)); }
        bar(x, y0 + 94 - 21, 9, 42, lit ? RGB(255, 90, 80) : RGB(196, 204, 216));
        for (i = 0; i < 10; i++) bar(x, y0 + 75 + i * 4, 9, 1, RGB(120, 130, 150));
        for (i = 0; i < 2; i++) bar(x + 1 + i * 4, y0 + 74, 1, 40, RGB(120, 130, 150));
        bar(x, y0 + 72, 11, 3, RED);
        bar(x - (s ? 2 : 0), y0 + 113, 11, 3, RED);
        x = s ? 219 : 21;
        y = y0 + (int32_t)(ir.ky[s] + 0.5f);
        bar(x - 5, y - 8, 10, 16, s ? RGB(170, 176, 190) : RGB(18, 20, 32));
        bar(x - 4, y - 7, 8, 14, IH_INK[s]);
        bar(x - 5, y - 14, 10, 8, s ? RGB(246, 244, 236) : RGB(40, 44, 62));
        bar(x - 4, y - 11, 8, 1, RGB(200, 206, 220));
        bar(x + (s ? -7 : 4), y - 7, 3, 14, RGB(238, 226, 190));
    }
    for (int s = 0; s < 2; s++) {                        /* whom each player is */
        const skate_t *p = &ir.s[ir.me[s]];
        if (ih_demo || ir.cpu[s]) continue;
        x = (int32_t)p->x;
        y = y0 + (int32_t)p->y + 3;
        for (i = 0; i < 18; i++) bar(x + (int32_t)(dr_sin(20.0f * (float)i) * 11.0f) - 1, y - (int32_t)(dr_cos(20.0f * (float)i) * 7.0f) - 1, 3, 2, IH_INK[s]);
        for (i = 0; i < 3; i++) bar(x + (int32_t)(dr_sin(p->a) * (float)(16 + i * 5)) - 1, y - (int32_t)(dr_cos(p->a) * (float)(16 + i * 5)) - 1, 4 - i, 4 - i, IH_INK[s]);
    }
    for (y = 0; y < 188; y += 8)                         /* the nearer over the farther */
        for (i = 0; i < IH_MAX; i++) if (ir.s[i].on && (int32_t)ir.s[i].y >= y && (int32_t)ir.s[i].y < y + 8) ih_skater(i, y0);
    if (ir.has >= 0) {                                   /* the stick */
        const skate_t *p = &ir.s[ir.has];
        for (i = 2; i < 10; i += 2) bar((int32_t)(p->x + dr_sin(p->a + 30.0f) * (float)i), y0 + (int32_t)(p->y - dr_cos(p->a + 30.0f) * (float)i), 2, 2, RGB(150, 96, 50));
    }
    x = (int32_t)(ir.px + 0.5f);
    y = y0 + (int32_t)(ir.py + 0.5f);
    if (ir.has < 0 && ir.pvx * ir.pvx + ir.pvy * ir.pvy > 12000.0f)
        for (i = 1; i < 5; i++) bar(x - (int32_t)(ir.pvx * 0.012f * (float)i) - 1, y - (int32_t)(ir.pvy * 0.012f * (float)i) - 1, 3, 2, RGB(150, 160, 180));
    bar(x - 3, y - 2, 6, 5, C_BLACK);
    bar(x - 2, y - 2, 4, 1, RGB(110, 110, 124));
    for (int s = 0; s < 2; s++) {                        /* a shot's power */
        const skate_t *p = &ir.s[ir.me[s]];
        if (ih_demo || ir.has != ir.me[s] || p->hold <= 0.0f) continue;
        w = (int32_t)(u_clamp(p->hold / IH_FULL, 0.0f, 1.0f) * 24.0f);
        bar((int32_t)p->x - 13, y0 + (int32_t)p->y - 26, 26, 5, C_BLACK);
        bar((int32_t)p->x - 12, y0 + (int32_t)p->y - 25, w, 3, w > 20 ? RGB(255, 70, 60) : RGB(255, 206, 70));
    }
    if (ih_demo) return;
    bar(0, 0, 240, 24, C_BLACK);
    for (int s = 0; s < 2; s++) {
        const skate_t *p = &ir.s[ir.me[s]];
        num(t, ir.goals[s]);
        blocks(s ? 236 - blocks_w(t, 4) : 4, 2, 4, t, IH_INK[s]);
        w = 44 - (int32_t)(u_clamp(p->rest / 2.6f, 0.0f, 1.0f) * 44.0f);
        bar(s ? 158 : 38, 10, 44, 5, RGB(44, 46, 62));   /* the tackle */
        bar(s ? 202 - w : 38, 10, w, 5, w >= 44 ? IH_INK[s] : RGB(110, 112, 130));
    }
    if (ir.time > 0.0f || ir.st == IK2_FACE) num(t, (uint32_t)(ir.time + 0.99f));
    else { t[0] = 0; put(t, sizeof t, "OT"); }
    centred(120, 7, 2, t, ir.time < 10.0f && ih_drawn / 200u & 1u ? RGB(255, 90, 70) : C_WHITE);
    if (ih_note && ih_drawn - ih_note < 1700u) {
        w = blocks_w(ih_word, 3);
        bar(114 - w / 2, 118, w + 12, 28, C_BLACK);
        centred(120, 124, 3, ih_word, ih_word[0] == 'G' ? IH_INK[ir.by] : C_WHITE);
    }
    if (ir.st == IK2_FACE && !ir.goals[0] && !ir.goals[1]) {
        bar(12, 182, 216, 50, C_BLACK);
        centred(120, 188, 2, opt(IH_VERSUS) ? "SELECT AND K1 STEER" : "ANY KNOB STEERS", C_WHITE);
        centred(120, 203, 2, "SHOOT - PASS - TACKLE", RGB(255, 225, 110));
        centred(120, 218, 2, "HOLD SHOOT FOR POWER", RGB(150, 180, 220));
    }
}

#ifdef PLAT_HOST
static int puck_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = ir.st;
    else if (!strcmp(what, "me0")) *got = ir.me[0];
    else if (!strcmp(what, "head0")) *got = (int)(ir.s[ir.me[0]].want + 0.5f);
    else if (!strcmp(what, "head1")) *got = (int)(ir.s[ir.me[1]].want + 0.5f);
    else if (!strcmp(what, "rest0")) *got = (int)(ir.s[ir.me[0]].rest * 10.0f);
    else if (!strcmp(what, "rest1")) *got = (int)(ir.s[ir.me[1]].rest * 10.0f);
    else if (!strcmp(what, "goals")) *got = ir.goals[0] + ir.goals[1];
    else return 0;
    return 1;
}
#endif

static const cart_t PUCK_CART = {
    "PUCK", RGB(130, 214, 255),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"SECONDS", 3, 1, {"60", "90", "120"}}, {"SKATERS", 2, 0, {"2", "3"}}},
    puck_start, puck_step, puck_knob, puck_changes, puck_scene, CART_EXPECT(puck_expect),
    TF_KL0 | TF_KL1 | TF_KL2 | TF_KR0 | TF_KR1 | TF_KR2};
