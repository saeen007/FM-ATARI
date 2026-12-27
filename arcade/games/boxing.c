/* SPDX-License-Identifier: GPL-3.0-or-later
 * BOXING: the controls, the drawing and the sound; the rules are in boxing_rules.h. (sumo_disc is SUMO's.) */
#include "boxing_rules.h"

enum { BXO_VERSUS, BXO_LEVEL, BXO_ROUNDS };
static bout_t bx;
static uint8_t bx_demo, bx_force;
static float bx_owed;
static uint32_t bx_drawn, bx_when;                       /* bx_when: the last good hit */
static uint8_t bx_kind;                                  /* 0 blocked, 1 clean, 2 a counter */
static int32_t bx_up;                                    /* the title page shows the ring higher up */
static const uint16_t BX_INK[2] = {C_CY, C_OR};

static void boxing_start(int demo)
{
    static const uint8_t N[3] = {1, 3, 5};
    bx_demo = (uint8_t)demo;
    bx_owed = 0.0f;
    bx_force = 1;
    bx_when = 0;
    bx_up = demo ? 34 : 0;
    if (demo) bx_new(&bx, 1, 1, 1, 3, seed());
    else bx_new(&bx, 0, !opt(BXO_VERSUS), opt(BXO_LEVEL), N[opt(BXO_ROUNDS)], seed());
}

static void boxing_over(void)
{
    static char under[28];
    char t[8];
    int two = opt(BXO_VERSUS), a = bx.p[0].points + 10 * bx.p[1].downs, b = bx.p[1].points + 10 * bx.p[0].downs;
    under[0] = 0;
    if (bx.how) {
        put(under, sizeof under, "KNOCKOUT IN ROUND ");
        num(t, (uint32_t)bx.round);
        put(under, sizeof under, t);
    } else {
        put(under, sizeof under, "ON POINTS ");
        num(t, (uint32_t)a);
        put(under, sizeof under, t);
        put(under, sizeof under, " TO ");
        num(t, (uint32_t)b);
        put(under, sizeof under, t);
    }
    game_over(!bx.win ? "A DRAW" : two ? bx.win == 1 ? "LEFT WINS" : "RIGHT WINS" : bx.win == 1 ? "YOU WIN" : "FM-1 WINS", under, two || bx.win == 1);
}

static void boxing_step(float dt)
{
    uint32_t k = keys_down(), by[2];
    if (!bx_demo) {                      /* a pair: the left fist, the right one; alone, either pair */
        int two = opt(BXO_VERSUS);
        bx.p[0].key[0] = (k & (KEY_L1 | (two ? 0u : KEY_R1))) != 0u;
        bx.p[0].key[1] = (k & (KEY_L2 | (two ? 0u : KEY_R2))) != 0u;
        if (two) { bx.p[1].key[0] = (k & KEY_R1) != 0u; bx.p[1].key[1] = (k & KEY_R2) != 0u; }
    }
    for (bx_owed += dt; bx_owed >= STEP; bx_owed -= STEP) {
        uint32_t ev = bx_step(&bx, by), all = by[0] | by[1];
        if (all & (BXV_CLEAN | BXV_COUNTER | BXV_BLOCK)) { bx_when = plat_ms() | 1u; bx_kind = all & BXV_COUNTER ? 2 : all & BXV_CLEAN ? 1 : 0; }
        if (bx_demo) { if (ev & BXV_END) { boxing_start(1); return; } continue; }
        if (all & BXV_DOWN) { beep(65, 500); say(opt(BXO_VERSUS) ? bx.down ? "RIGHT DOWN" : "LEFT DOWN" : bx.down ? "FM-1 DOWN" : "YOU ARE DOWN", ""); }
        else if (all & BXV_COUNTER) beep(110, 130);
        else if (all & BXV_CLEAN) beep(147, 100);
        else if (all & BXV_BLOCK) beep(294, 35);
        else if (all & BXV_TIRED) beep(82, 40);
        else if (all & BXV_PUNCH) beep(440, 16);
        else if (all & BXV_UP) { beep(659, 140); say("UP", ""); }
        if (ev & BXV_COUNT) beep(523, 70);
        if (ev & (BXV_BELL | BXV_KO | BXV_GO)) note(15680u, 2);
        if (ev & BXV_GO) say("BOX", "");
        if (ev & BXV_END) boxing_over();
        else if (ev & BXV_BELL) say("END OF THE ROUND", "");
    }
}

static void boxing_knob(int k, int32_t d, int fast)      /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(BXO_VERSUS) && k != KNOB_SEL && k != 0) return;
    bx_turn(&bx, opt(BXO_VERSUS) && k == 0, (int)(fast ? d * 2 : d));
}

static void boxing_changes(void)
{
    uint32_t now = plat_ms();
    if (!bx_force && now - bx_drawn < 33u) return;
    bx_force = 0;
    bx_drawn = now;
    dirty(0, 0, 240, bx_demo ? DEMO_H : 240);
}

static void bx_ring(void)
{
    static const uint16_t HAT[6] = {RGB(150, 60, 70), RGB(60, 100, 150), RGB(160, 130, 60), RGB(80, 130, 80), RGB(150, 150, 160), RGB(120, 70, 130)};
    int32_t y0 = 38 - bx_up, y1 = 222 - bx_up;
    int wild = bx.st == BXK_DOWN || (bx_when && bx_drawn - bx_when < 350u && bx_kind);
    bar(0, 0, 240, 240, RGB(22, 18, 34));
    for (int i = 0; i < 76; i++) {                       /* the crowd, round the ring */
        int32_t x, y, hop = wild && ((bx_drawn / 90u + (uint32_t)i) & 1u) ? 2 : 0;
        if (i < 26) { x = i * 9 + 4; y = 27; }
        else if (i < 52) { x = (i - 26) * 9 + 4; y = 233; }
        else { x = i & 1 ? 232 : 5; y = 40 + (i - 52) / 2 * 16; }
        y -= bx_up + hop;
        bar(x - 3, y, 7, 5, HAT[(i * 7) % 6]);
        bar(x - 2, y - 4, 5, 5, i % 3 ? RGB(180, 140, 110) : RGB(110, 74, 54));
    }
    bar(16, y0 - 4, 208, y1 - y0 + 10, RGB(40, 44, 70)); /* the apron, the canvas */
    bar(20, y0, 200, y1 - y0, RGB(206, 208, 200));
    for (int i = 0; i < 40; i++) bar(24 + (i * 53) % 190, y0 + 4 + (i * 37) % 172, 3, 1, RGB(190, 192, 184));
    sumo_disc(120, 130 - bx_up, 34, RGB(190, 196, 206));
    sumo_disc(120, 130 - bx_up, 31, RGB(214, 218, 222));
    blocks(120 - blocks_w("FM-1", 3) / 2, 123 - bx_up, 3, "FM-1", RGB(186, 192, 204));
    for (int i = 0; i < 3; i++) {                        /* the ropes, their shadow */
        uint16_t c = i == 0 ? RGB(226, 60, 66) : i == 1 ? C_WHITE : RGB(60, 110, 214);
        int32_t o = 2 + i * 4;
        bar(20 - o + 6, y0 - o + 6, 188 + 2 * o, 2, c);
        bar(20 - o + 6, y1 + o - 8, 188 + 2 * o, 2, c);
        bar(20 - o + 6, y0 - o + 6, 2, y1 - y0 - 12 + 2 * o, c);
        bar(212 + o, y0 - o + 6, 2, y1 - y0 - 12 + 2 * o, c);
    }
    for (int i = 0; i < 4; i++) {                        /* the posts: theirs, and two white ones */
        int32_t x = i & 1 ? 212 : 16, y = i & 2 ? y1 - 10 : y0 - 2;
        bar(x, y, 12, 12, RGB(30, 30, 40));
        bar(x + 2, y + 2, 8, 8, i == 2 ? BX_INK[0] : i == 1 ? BX_INK[1] : C_WHITE);
    }
}

static void bx_boxer(int s)              /* from above: a kangaroo on the left, a bear on the right */
{
    const boxer_t *p = &bx.p[s];
    uint16_t fur = s ? RGB(112, 72, 48) : RGB(200, 140, 90), dark = s ? RGB(72, 44, 32) : RGB(150, 98, 60), ink = BX_INK[s], deep = s ? RGB(160, 76, 20) : RGB(18, 104, 128);
    int down = bx.st == BXK_DOWN && bx.down == s, ko = bx.st == BXK_OVER && bx.how && bx.win == (s ? 1 : 2);
    float hs = dr_sin(p->a), hc = -dr_cos(p->a), back = p->hurt > 0.0f ? 5.0f : 0.0f;
    int32_t x = (int32_t)p->x, y = (int32_t)p->y - bx_up, bob = (int32_t)(bx_drawn / 170u + (uint32_t)s) & 1;
#define BX_AT(f, o) x + (int32_t)((hs * (f) - hc * (o)) * 1.4f + 100.5f) - 100, y + (int32_t)((hc * (f) + hs * (o)) * 1.4f + 100.5f) - 100        /* so far ahead, so far to the right */
    if (down || ko) {                                    /* flat on the back */
        sumo_disc(x + 3, y + 5, 21, RGB(150, 152, 148));
        sumo_disc(x, y + 10, 15, ink);
        sumo_disc(x - 21, y + 7, 8, C_BLACK); sumo_disc(x + 21, y + 7, 8, C_BLACK);
        sumo_disc(x - 21, y + 7, 7, RGB(240, 70, 70)); sumo_disc(x + 21, y + 7, 7, RGB(214, 44, 50));
        sumo_disc(x, y - 11, 13, dark);
        sumo_disc(x, y - 11, 12, fur);
        bar(x - 7, y - 15, 5, 2, C_BLACK); bar(x + 3, y - 15, 5, 2, C_BLACK);
        sumo_disc(x, y - 7, 5, s ? RGB(190, 146, 104) : RGB(226, 176, 126));
        sumo_disc(x, y - 9, 2, C_BLACK);
        for (int i = 0; i < 3; i++) { float a = (float)((bx_drawn / 4u + (uint32_t)i * 120u) % 360u); bar(x + (int32_t)(dr_sin(a) * 20.0f + 30.5f) - 31, y - 18 + (int32_t)(dr_cos(a) * 6.0f + 30.5f) - 31, 4, 4, RGB(255, 226, 90)); }
        return;
    }
    sumo_disc(x + 3, y + 6, 21, RGB(160, 162, 158));
    if (!s) { sumo_disc(BX_AT(-15.0f, 0.0f), 7, dark); sumo_disc(BX_AT(-21.0f, bob ? 2.0f : -2.0f), 6, dark); sumo_disc(BX_AT(-26.0f, bob ? 4.0f : -4.0f), 4, dark); }      /* a tail */
    sumo_disc(BX_AT(bob ? -2.0f : 3.0f, -8.0f), 7, dark);        /* the feet */
    sumo_disc(BX_AT(bob ? 3.0f : -2.0f, 8.0f), 7, dark);
    sumo_disc(BX_AT(-2.0f, -7.0f), 13, deep);             /* the shoulders */
    sumo_disc(BX_AT(-2.0f, 7.0f), 13, deep);
    sumo_disc(BX_AT(-2.0f, -7.0f), 11, ink);
    sumo_disc(BX_AT(-2.0f, 7.0f), 11, ink);
    for (int i = 0; i < 2; i++) {                        /* the arms and the gloves: up in front, or out */
        float f = 14.0f, o = i ? 7.0f : -7.0f, t = p->arm[i];
        if (t >= 0.0f) {
            float q = t < BX_HIT ? t / BX_HIT : 1.0f - (t - BX_HIT) / (BX_HOME - BX_HIT);
            f = 12.0f + 24.0f * q;
            o *= 1.35f - 1.1f * q;
        } else if (p->breath < 0.25f) f = 9.0f;          /* they drop when it is out of breath */
        for (int j = 1; j < 4; j++) sumo_disc(BX_AT(f * (float)j * 0.25f, (i ? 12.0f : -12.0f) + (o - (i ? 12.0f : -12.0f)) * (float)j * 0.25f), 4, fur);
        sumo_disc(BX_AT(f, o), 10, C_BLACK);
        sumo_disc(BX_AT(f, o), 8, i ? RGB(214, 44, 50) : RGB(240, 70, 70));
        sumo_disc(BX_AT(f + 1.0f, o - 2.0f), 3, RGB(255, 170, 160));
    }
    if (!s) { sumo_disc(BX_AT(-6.0f - back, -6.0f), 6, fur); sumo_disc(BX_AT(-10.0f - back, -7.0f), 4, dark); sumo_disc(BX_AT(-6.0f - back, 6.0f), 6, fur); sumo_disc(BX_AT(-10.0f - back, 7.0f), 4, dark); }     /* its ears: long, or round */
    else { sumo_disc(BX_AT(-3.0f - back, -8.0f), 6, dark); sumo_disc(BX_AT(-3.0f - back, 8.0f), 6, dark); }
    sumo_disc(BX_AT(1.0f - back, 0.0f), 13, dark);
    sumo_disc(BX_AT(1.0f - back, 0.0f), 11, p->hurt > 0.15f ? C_WHITE : fur);
    sumo_disc(BX_AT(7.0f - back, 0.0f), 6, s ? RGB(190, 146, 104) : RGB(226, 176, 126));
    sumo_disc(BX_AT(10.0f - back, 0.0f), 3, C_BLACK);
    { int32_t q[2] = {BX_AT(4.0f - back, -4.0f)}, r[2] = {BX_AT(4.0f - back, 4.0f)}; bar(q[0] - 2, q[1] - 2, 4, 4, C_BLACK); bar(r[0] - 2, r[1] - 2, 4, 4, C_BLACK); }
#undef BX_AT
}

static void boxing_scene(void)
{
    char t[16], q[8];
    int two = opt(BXO_VERSUS);
    bx_ring();
    {                                                    /* the lower one in front; who lies there, under */
        int first = bx.p[0].y > bx.p[1].y;
        if (bx.st == BXK_DOWN) first = bx.down;
        bx_boxer(first);
        bx_boxer(!first);
    }
    if (bx_when && bx_drawn - bx_when < 260u) {          /* a hit */
        float r = 5.0f + (float)(bx_drawn - bx_when) * (bx_kind ? 0.07f : 0.03f);
        int32_t x = (int32_t)bx.hx, y = (int32_t)bx.hy - bx_up;
        for (int i = 0; i < 8; i++) {
            float a = 45.0f * (float)i + 15.0f;
            int32_t w = bx_kind == 2 ? 6 : bx_kind ? 5 : 3;
            bar(x + (int32_t)(dr_sin(a) * r + 100.5f) - 100 - w / 2, y + (int32_t)(dr_cos(a) * r + 100.5f) - 100 - w / 2, w, w, !bx_kind ? RGB(120, 126, 140) : i & 1 ? RGB(255, 226, 90) : bx_kind == 2 ? RGB(255, 90, 60) : C_WHITE);
        }
    }
    if (bx_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {                        /* health, breath, the times down */
        const boxer_t *p = &bx.p[s];
        int32_t w = (int32_t)(p->health * 0.88f + 0.5f), b = (int32_t)(p->breath * 88.0f);
        bar(s ? 148 : 4, 3, 88, 9, RGB(70, 24, 28));
        bar(s ? 236 - w : 4, 3, w, 9, p->hurt > 0.0f ? C_WHITE : BX_INK[s]);
        bar(s ? 148 : 4, 14, 88, 4, RGB(40, 40, 50));
        bar(s ? 236 - b : 4, 14, b, 4, p->breath < 0.25f ? RGB(255, 90, 70) : RGB(130, 230, 140));
        for (int i = 0; i < p->downs && i < 3; i++) bar(s ? 141 - i * 7 : 94 + i * 7, 14, 5, 4, RGB(255, 70, 60));
    }
    num(t, (uint32_t)(bx.time + 0.99f));
    centred(120, 2, 2, t, bx.time <= 10.0f && bx_drawn / 250u & 1u ? RGB(255, 90, 90) : C_WHITE);
    if (bx.st == BXK_READY && bx.p[0].downs + bx.p[1].downs == 0) {
        int full = bx.round == 1;
        bar(26, full ? 150 : 162, 188, full ? 74 : 26, C_BLACK);
        t[0] = 0;
        put(t, sizeof t, "ROUND ");
        num(q, (uint32_t)bx.round);
        put(t, sizeof t, q);
        centred(120, full ? 156 : 167, 3, t, C_WHITE);
        if (full) {
            centred(120, 177, 2, two ? "SELECT - K1: DANCE" : "KNOB: DANCE ROUND", RGB(255, 226, 110));
            centred(120, 192, 2, "KEY 1: LEFT - 2: RIGHT", RGB(255, 120, 110));
            centred(120, 207, 2, "HIT WHERE NO GLOVE IS", GREY);
        }
    } else if (bx.st == BXK_READY && bx.time >= BX_ROUND) {
        t[0] = 0;
        put(t, sizeof t, "ROUND ");
        num(q, (uint32_t)bx.round);
        put(t, sizeof t, q);
        bar(60, 162, 120, 26, C_BLACK);
        centred(120, 167, 3, t, C_WHITE);
    } else if (bx.st == BXK_BELL) {
        bar(60, 162, 120, 26, C_BLACK);
        centred(120, 167, 3, "BELL", RGB(255, 226, 90));
    } else if (bx.st == BXK_DOWN) {
        const boxer_t *p = &bx.p[bx.down];
        int32_t w = p->up * 120 / (p->need ? p->need : 1), y = p->y > 130.0f ? 44 : 158;
        if (w > 120) w = 120;
        num(t, (uint32_t)bx.count + (bx.count < 10.0f));
        bar(50, y, 140, 56, C_BLACK);
        centred(120, y + 5, 5, t, C_WHITE);
        if (!p->cpu) centred(120, y + 34, 2, "BOTH KEYS - FAST", bx_drawn / 120u & 1u ? RGB(255, 226, 90) : BX_INK[bx.down]);
        bar(60, y + 47, 120, 5, RGB(50, 50, 60));
        bar(60, y + 47, w, 5, BX_INK[bx.down]);
    }
}

#ifdef PLAT_HOST
static int boxing_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = bx.st;
    else if (!strcmp(what, "health0")) *got = (int)bx.p[0].health;
    else if (!strcmp(what, "health1")) *got = (int)bx.p[1].health;
    else if (!strcmp(what, "breath0")) *got = (int)(bx.p[0].breath * 100.0f);
    else if (!strcmp(what, "breath1")) *got = (int)(bx.p[1].breath * 100.0f);
    else if (!strcmp(what, "x0")) *got = (int)bx.p[0].x;
    else if (!strcmp(what, "y0")) *got = (int)bx.p[0].y;
    else if (!strcmp(what, "y1")) *got = (int)bx.p[1].y;
    else if (!strcmp(what, "win")) *got = bx.win;
    else return 0;
    return 1;
}
#endif

static const cart_t BOXING_CART = {
    "BOXING", RGB(255, 84, 76),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"ROUNDS", 3, 1, {"1", "3", "5"}}},
    boxing_start, boxing_step, boxing_knob, boxing_changes, boxing_scene, CART_EXPECT(boxing_expect), 0};
