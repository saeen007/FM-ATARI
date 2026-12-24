/* SPDX-License-Identifier: GPL-3.0-or-later
 * ORBIT: the controls, the drawing and the sound; the rules are in orbit_rules.h.
 * Three keys a player, the same way round on both sides: thrust, fire, shield. */
#include "orbit_rules.h"

enum { OB_VERSUS, OB_LEVEL, OB_LIVES, OB_SKY };
#define OB_DOTS 16
static space_t og;
static uint8_t o_demo, o_force;
static float o_owed, o_dx[2][OB_DOTS], o_dy[2][OB_DOTS];         /* where the ships are drifting */
static uint8_t o_n[2];
static uint32_t o_drawn, o_bang, o_hum;

static void orbit_start(int demo)
{
    static const uint8_t LIVES[3] = {3, 5, 7};
    o_demo = (uint8_t)demo;
    o_owed = 0.0f;
    o_force = 1;
    o_bang = o_hum = 0;
    o_n[0] = o_n[1] = 0;
    if (demo) ob_new(&og, 1, 1, 1, 5, (int)(plat_ms() / 9u % 3u), seed());
    else ob_new(&og, 0, !opt(OB_VERSUS), opt(OB_LEVEL), LIVES[opt(OB_LIVES)], opt(OB_SKY), seed());
}

static void orbit_event(uint32_t ev)
{
    int two = opt(OB_VERSUS);
    if (ev & (OBV_BOOM | OBV_CRASH)) o_bang = plat_ms() | 1u;
    if (o_demo) return;
    if (ev & OBV_END) {
        static char line[28];
        char t[8];
        int left = og.win == 1;
        if (og.win == 3) { game_over("BOTH LOST", "NOBODY WINS", 0); return; }
        num(line, og.p[!left].lives);
        put(line, sizeof line, og.p[!left].lives == 1 ? " SHIP LEFT IN " : " SHIPS LEFT IN ");
        num(t, (uint32_t)og.clock);
        put(line, sizeof line, t);
        put(line, sizeof line, " S");
        game_over(two ? left ? "LEFT WINS" : "RIGHT WINS" : left ? "YOU WIN" : "FM-1 WINS", line, two || left);
    } else if (ev & (OBV_BOOM | OBV_CRASH)) {
        if (ev & OBV_OWN) say("YOUR OWN SHOT", "");
        beep(55, 420);
    } else if (ev & OBV_BACK) beep(1319, 70);
    else if (ev & OBV_SHIELD) beep(784, 90);
    else if (ev & OBV_GO) beep(587, 180);
    else if (ev & OBV_FIRE) beep(370, 35);
}

static void orbit_step(float dt)
{
    uint32_t k = keys_down(), now = plat_ms();
    if (!o_demo) {                       /* alone, either three (the tanks' keys) */
        int two = opt(OB_VERSUS), l = !two;
        dart_t *a = &og.p[0], *b = &og.p[1];
        a->thrust = (k & TF_KL0) || (l && (k & TF_KR0));
        a->fire = (k & TF_KL1) || (l && (k & TF_KR1));
        a->shield = (k & TF_KL2) || (l && (k & TF_KR2));
        if (two) {
            b->thrust = (k & TF_KR0) != 0u;
            b->fire = (k & TF_KR1) != 0u;
            b->shield = (k & TF_KR2) != 0u;
        }
        if (og.st == OK_FLY && ((a->thrust && a->gone <= 0.0f) || (two && b->thrust && b->gone <= 0.0f)) && now - o_hum > 70u && now - o_bang > 420u) {
            o_hum = now;
            beep(62u + now % 9u, 45);
        }
    }
    for (o_owed += dt; o_owed >= STEP; o_owed -= STEP) {
        uint32_t ev = ob_step(&og);
        if (ev) orbit_event(ev);
        if (o_demo && og.st == OK_OVER) orbit_start(1);
    }
}

static void orbit_knob(int k, int32_t d, int fast)       /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(OB_VERSUS) && k != KNOB_SEL && k != 0) return;
    ob_turn(&og, opt(OB_VERSUS) && k == 0, (fast ? 22.0f : 12.0f) * (float)d);
}

static void orbit_changes(void)
{
    uint32_t now = plat_ms();
    if (!o_force && now - o_drawn < 33u) return;
    o_force = 0;
    o_drawn = now;
    for (int s = 0; s < 2; s++) {
        dart_t p = og.p[s];
        o_n[s] = 0;
        if (p.gone > 0.0f) continue;
        for (int i = 0; i < OB_DOTS * 2; i++) {
            if (ob_fall(&og, &p.x, &p.y, &p.vx, &p.vy, 0.05f, 4.0f)) break;
            if (i & 1) { o_dx[s][o_n[s]] = p.x; o_dy[s][o_n[s]++] = p.y; }
        }
    }
    dirty(0, 0, 240, o_demo ? DEMO_H : 240);
}

static void orbit_ship(int32_t x, int32_t y, const dart_t *p, int s)
{
    static const uint16_t INK[2] = {RGB(80, 230, 245), RGB(255, 156, 60)}, DARK[2] = {RGB(30, 120, 150), RGB(160, 80, 30)};
    float hs = dr_sin(p->a), hc = -dr_cos(p->a);
    if (p->safe > 0.0f && o_drawn / 90u & 1u) return;
    if (p->thrust)                       /* the flame */
        for (int32_t u = 7, n = 11 + (int32_t)(o_drawn / 33u % 3u) * 2; u <= n; u += 2)
            bar(x - (int32_t)(hs * (float)u) - (u < 10 ? 2 : 1), y - (int32_t)(hc * (float)u) - (u < 10 ? 2 : 1), u < 10 ? 4 : 3, u < 10 ? 4 : 3, u < 10 ? RGB(255, 236, 140) : RGB(255, 120, 50));
    for (int32_t u = -6; u <= 8; u += 2) {               /* a dart, wide at the back */
        int32_t w = u < -3 ? 5 : u < 1 ? 4 : u < 5 ? 2 : 0;
        for (int32_t v = -w; v <= w; v += 2) {
            if (u < -5 && v > -2 && v < 2) continue;
            bar(x + (int32_t)(hs * (float)u - hc * (float)v) - 1, y + (int32_t)(hc * (float)u + hs * (float)v) - 1, 3, 3, v <= -w + 1 || v >= w - 1 ? INK[s] : DARK[s]);
        }
    }
    bar(x + (int32_t)(hs * 2.0f) - 1, y + (int32_t)(hc * 2.0f) - 1, 3, 3, C_WHITE);
    if (p->bubble > 0.0f)
        for (int i = 0; i < 24; i++) bar(x + (int32_t)(dr_sin(15.0f * (float)i) * 12.0f) - 1, y - (int32_t)(dr_cos(15.0f * (float)i) * 12.0f) - 1, 3, 3, (i + (int)(o_drawn / 50u)) & 2 ? C_WHITE : INK[s]);
}

static void orbit_scene(void)
{
    static const uint16_t INK[2] = {RGB(80, 230, 245), RGB(255, 156, 60)}, DIM[2] = {RGB(28, 84, 100), RGB(104, 62, 26)};
    static const uint16_t LAND[3][3] = {{RGB(66, 126, 188), RGB(98, 176, 122), RGB(34, 72, 120)}, {RGB(196, 108, 76), RGB(228, 152, 106), RGB(120, 58, 44)}, {RGB(170, 170, 178), RGB(130, 130, 142), RGB(90, 90, 100)}};
    int32_t y0 = o_demo ? -22 : 24, i, x, y;
    bar(0, 0, 240, 240, RGB(8, 6, 20));
    for (i = 0; i < 54; i++) {
        uint16_t c = i % 7 ? RGB(70, 72, 104) : (o_drawn / 400u + (uint32_t)i) & 3u ? RGB(190, 194, 224) : RGB(110, 112, 144);
        bar(i * 89 % 239, y0 + i * 61 % 215, i % 7 ? 1 : 2, i % 7 ? 1 : 2, c);
    }
    for (i = 0; i < og.bodies; i++) {
        const body_t *b = &og.b[i];
        int32_t r = (int32_t)b->r, k = r < 8 ? 2 : og.sky == OSKY_TWINS && i ? 1 : 0;
        x = (int32_t)b->x;
        y = y0 + (int32_t)b->y;
        if (r > 8) sumo_disc(x, y, r + 3, RGB(22, 24, 56));      /* its air */
        sumo_disc(x, y, r, LAND[k][2]);                  /* night, day, and some land */
        sumo_disc(x - r / 6 - 1, y - r / 6 - 1, r * 5 / 6, LAND[k][0]);
        if (r < 8) { bar(x - 2, y - 3, 2, 2, LAND[k][1]); continue; }
        bar(x - r / 2, y - r / 2, r * 3 / 4, r / 4, LAND[k][1]);
        bar(x - r / 2 + 2, y - r / 4, r / 2, r / 4, LAND[k][1]);
        bar(x + 1, y + r / 5, r / 2, r / 4, LAND[k][1]);
        bar(x - r / 3, y + r / 2 - 1, r / 3, r / 6, LAND[k][1]);
    }
    for (int s = 0; s < 2; s++)
        for (i = 0; i < o_n[s]; i++) if (((uint32_t)i & 1u) == 0u || i < 8) bar((int32_t)o_dx[s][i], y0 + (int32_t)o_dy[s][i], 2, 2, DIM[s]);
    for (i = 0; i < OB_SHOTS; i++) {
        const orb_t *b = &og.s[i];
        if (!b->on) continue;
        for (int32_t q = 3; q >= 0; q--) {
            int32_t z = q ? 2 : 4;
            bar((int32_t)(b->x - b->vx * 0.03f * (float)q) - z / 2, y0 + (int32_t)(b->y - b->vy * 0.03f * (float)q) - z / 2, z, z, q ? q > 1 ? DIM[b->by] : INK[b->by] : C_WHITE);
        }
    }
    for (int s = 0; s < 2; s++) if (og.p[s].gone <= 0.0f) orbit_ship((int32_t)(og.p[s].x + 0.5f), y0 + (int32_t)(og.p[s].y + 0.5f), &og.p[s], s);
    if (o_bang && o_drawn - o_bang < 520u) {
        int32_t r = (int32_t)(o_drawn - o_bang) / 24;
        x = (int32_t)og.bx;
        y = y0 + (int32_t)og.by;
        if (r < 12) sumo_disc(x, y, 5 + r, RGB(236, 92, 40));
        if (r < 9) sumo_disc(x, y, 3 + r / 2, RGB(255, 236, 160));
        for (i = 0; i < 10; i++) bar(x + (int32_t)(dr_sin(36.0f * (float)i + 11.0f) * (float)(r + 6)) - 1, y - (int32_t)(dr_cos(36.0f * (float)i + 11.0f) * (float)(r + 6)) - 1, 3, 3, i & 1 ? RGB(255, 190, 80) : C_WHITE);
    }
    if (o_demo) return;
    bar(0, 0, 240, 24, C_BLACK);
    for (int s = 0; s < 2; s++) {
        const dart_t *p = &og.p[s];
        int32_t w = 100 - (int32_t)(u_clamp(p->rest / OB_REST, 0.0f, 1.0f) * 100.0f), l = s ? 136 : 4;
        for (i = 0; i < p->lives; i++) {                 /* the ships left, then the shield */
            x = s ? 229 - i * 14 : 4 + i * 14;
            bar(x + 2, 2, 3, 3, INK[s]);
            bar(x + 1, 5, 5, 3, INK[s]);
            bar(x, 8, 7, 3, INK[s]);
        }
        bar(l, 15, 100, 5, RGB(44, 44, 62));
        bar(s ? l + 100 - w : l, 15, w, 5, p->bubble > 0.0f ? C_WHITE : w >= 100 ? INK[s] : DIM[s]);
    }
    if (og.st == OK_READY) {
        bar(12, 176, 216, 58, C_BLACK);
        centred(120, 183, 2, opt(OB_VERSUS) ? "SELECT AND K1 TURN" : "ANY KNOB TURNS", C_WHITE);
        centred(120, 199, 2, "THRUST - FIRE - SHIELD", RGB(255, 225, 110));
        centred(120, 215, 2, "LET GO AND YOU FALL ROUND", RGB(150, 160, 200));
    }
}

#ifdef PLAT_HOST
static int orbit_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = og.st;
    else if (!strcmp(what, "x0")) *got = (int)og.p[0].x;
    else if (!strcmp(what, "x1")) *got = (int)og.p[1].x;
    else if (!strcmp(what, "lives0")) *got = og.p[0].lives;
    else if (!strcmp(what, "lives1")) *got = og.p[1].lives;
    else if (!strcmp(what, "head0")) *got = (int)(og.p[0].want + 0.5f);
    else if (!strcmp(what, "head1")) *got = (int)(og.p[1].want + 0.5f);
    else if (!strcmp(what, "rest1")) *got = (int)(og.p[1].rest * 10.0f);
    else if (!strcmp(what, "shots")) { *got = 0; for (int i = 0; i < OB_SHOTS; i++) *got += og.s[i].on; }
    else return 0;
    return 1;
}
#endif

static const cart_t ORBIT_CART = {
    "ORBIT", RGB(170, 160, 255),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"SHIPS", 3, 1, {"3", "5", "7"}}, {"SKY", 3, 0, {"ONE", "MOON", "TWINS"}}},
    orbit_start, orbit_step, orbit_knob, orbit_changes, orbit_scene, CART_EXPECT(orbit_expect),
    TF_KL0 | TF_KL1 | TF_KL2 | TF_KR0 | TF_KR1 | TF_KR2};
