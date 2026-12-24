/* SPDX-License-Identifier: GPL-3.0-or-later
 * FORGE: the controls, the drawing and the sound; the rules are in forge_rules.h.
 * Three keys a player, the same way round on both sides: fire (hold), hammer (hold, let go), sparks. */
#include "forge_rules.h"

enum { FG_VERSUS, FG_LEVEL, FG_SECS, FG_COAL };
static shop_t fo;
static uint8_t fo_demo, fo_force;
static float fo_owed, fo_age;
static uint32_t fo_drawn, fo_roar;

static void forge_start(int demo)
{
    static const uint8_t SECS[3] = {60, 90, 120};
    fo_demo = (uint8_t)demo;
    fo_owed = fo_age = 0.0f;
    fo_force = 1;
    fo_roar = 0;
    if (demo) fg_new(&fo, 1, 1, 1, 90.0f, 0, seed());
    else fg_new(&fo, 0, !opt(FG_VERSUS), opt(FG_LEVEL), (float)SECS[opt(FG_SECS)], opt(FG_COAL), seed());
}

static void forge_event(uint32_t ev)
{
    int two = opt(FG_VERSUS);
    if (fo_demo) return;
    if (ev & FGV_END) {
        static char line[28];
        char t[8];
        int l = fo.p[0].points, r = fo.p[1].points;
        num(line, (uint32_t)l);
        put(line, sizeof line, " TO ");
        num(t, (uint32_t)r);
        put(line, sizeof line, t);
        put(line, sizeof line, " STARS");
        game_over(l == r ? "A DRAW" : two ? l > r ? "LEFT WINS" : "RIGHT WINS" : l > r ? "YOU WIN" : "FM-1 WINS", line, two || l >= r);
    } else if (ev & FGV_DONE) note(10465u, 2);
    else if (ev & FGV_SPARK) beep(1760, 160);
    else if (ev & FGV_BURN) beep(73, 260);
    else if (ev & FGV_FLAW) beep(104, 160);
    else if (ev & FGV_READY) beep(1319, 120);
    else if (ev & FGV_LAST) beep(880, 300);
    else if (ev & FGV_GOOD) beep(784, 60);
    else if (ev & FGV_DULL) beep(196, 40);
    else if (ev & FGV_HIT) beep(523, 40);
}

static void forge_step(float dt)
{
    uint32_t k = keys_down(), now = plat_ms(), by[2];
    fo_age += dt;
    if (!fo_demo) {                      /* alone, either three (the tanks' keys) */
        int two = opt(FG_VERSUS), l = !two;
        smith_t *a = &fo.p[0], *b = &fo.p[1];
        a->fire = (k & TF_KL0) || (l && (k & TF_KR0));
        a->hammer = (k & TF_KL1) || (l && (k & TF_KR1));
        a->toss = (k & TF_KL2) || (l && (k & TF_KR2));
        if (two) {
            b->fire = (k & TF_KR0) != 0u;
            b->hammer = (k & TF_KR1) != 0u;
            b->toss = (k & TF_KR2) != 0u;
        }
        if (!fo.over && (a->fire || (two && b->fire)) && now - fo_roar > 180u) {         /* the bellows */
            fo_roar = now;
            beep(48u + now % 11u, 60);
        }
    }
    for (fo_owed += dt; fo_owed >= STEP; fo_owed -= STEP) {
        uint32_t ev = fg_step(&fo, by);
        if (ev) forge_event(ev);
        if (fo_demo && fo.over) forge_start(1);
    }
}

static void forge_knob(int k, int32_t d, int fast)       /* two players: SELECT left, K1 right; one: any knob */
{
    (void)fast;
    if (opt(FG_VERSUS) && k != KNOB_SEL && k != 0) return;
    for (int32_t i = 0; i < (d < 0 ? -d : d); i++) fg_move(&fo, opt(FG_VERSUS) && k == 0, d > 0 ? 1 : -1);
}

static void forge_changes(void)
{
    uint32_t now = plat_ms();
    if (!fo_force && now - fo_drawn < 33u) return;
    fo_force = 0;
    fo_drawn = now;
    dirty(0, 0, 240, fo_demo ? DEMO_H : 240);
}

static uint16_t fo_iron(float heat)      /* black, red, orange, yellow, white */
{
    static const uint8_t C[6][3] = {{92, 96, 108}, {112, 62, 62}, {196, 52, 34}, {244, 124, 36}, {255, 208, 84}, {255, 250, 226}};
    float h = u_clamp(heat, 0.0f, 0.999f) * 5.0f;
    int32_t i = (int32_t)h, f = (int32_t)((h - (float)i) * 16.0f), r = C[i][0] + (C[i + 1][0] - C[i][0]) * f / 16, g = C[i][1] + (C[i + 1][1] - C[i][1]) * f / 16, b = C[i][2] + (C[i + 1][2] - C[i][2]) * f / 16;
    return RGB(r, g, b);
}

static void fo_smith(int32_t x, int32_t y, int s)       /* a badger and a fox, in aprons */
{
    static const uint16_t FUR[2] = {RGB(120, 120, 130), RGB(226, 116, 44)}, APRON[2] = {RGB(48, 150, 170), RGB(150, 72, 30)};
    bar(x - 19, y + 17, 38, 30, FUR[s]);
    bar(x - 13, y + 19, 26, 28, APRON[s]);
    bar(x - 11, y - 3, 6, 6, FUR[s]);
    bar(x + 5, y - 3, 6, 6, FUR[s]);
    bar(x - 11, y, 22, 17, s ? FUR[1] : RGB(236, 236, 232));
    if (s) { bar(x - 11, y + 10, 7, 7, RGB(250, 238, 222)); bar(x + 4, y + 10, 7, 7, RGB(250, 238, 222)); }
    else { bar(x - 8, y, 4, 14, RGB(36, 36, 44)); bar(x + 4, y, 4, 14, RGB(36, 36, 44)); }
    bar(x - 7, y + 6, 3, 3, s ? C_BLACK : C_WHITE);
    bar(x + 4, y + 6, 3, 3, s ? C_BLACK : C_WHITE);
    bar(x - 2, y + 12, 4, 3, C_BLACK);
}

static void fo_star(int32_t x, int32_t y, uint16_t c)
{
    bar(x - 1, y - 5, 3, 11, c);
    bar(x - 5, y - 2, 11, 3, c);
    bar(x - 3, y - 3, 7, 6, c);
    bar(x - 4, y + 3, 3, 3, c);
    bar(x + 2, y + 3, 3, 3, c);
}

static void fo_half(int s, int32_t off)
{
    static const uint16_t INK[2] = {RGB(90, 226, 240), RGB(255, 156, 60)};
    const smith_t *p = &fo.p[s];
    const uint8_t *goal = fg_goal(&fo, s);
    int32_t x0 = s * 120, base = off + (p->fire && p->done <= 0.0f ? 206 : 138), i, x, y, hx = x0 + 8 + p->at * 13 + 6, hy;
    uint32_t tick = fo_drawn / 70u;
    int show = p->done > 0.0f, pw = fg_power(p);
    for (i = 0; i < 11; i++)                             /* the wall, on its own side only */
        for (x = 0; x < 6; x++) {
            int32_t l = x * 26 - (i & 1) * 13 + 1, r = l + 24;
            if (l < 0) l = 0;
            if (r > 120) r = 120;
            if (r > l) bar(x0 + l, off + 24 + i * 15, r - l, 13, (i * 3 + x) % 4 ? RGB(58, 44, 46) : RGB(66, 50, 50));
        }
    if (s) bar(119, 22, 2, 218, RGB(20, 14, 18));
    fo_smith(x0 + 60, off + 44, s);
    bar(x0 + 4, off + 138, 112, 8, RGB(98, 104, 120));   /* the anvil */
    bar(x0 + 4, off + 138, 112, 2, RGB(156, 164, 182));
    bar(x0 + 34, off + 146, 52, 12, RGB(74, 80, 94));
    bar(x0 + 22, off + 158, 76, 8, RGB(60, 64, 78));
    bar(x0 + 2, off + 168, 116, 72, RGB(74, 66, 66));    /* the hearth, its coals, its flames */
    bar(x0 + 6, off + 172, 108, 40, RGB(40, 18, 18));
    for (i = 0; i < 27; i++) {
        uint32_t k = (uint32_t)(i * 7) + tick;
        bar(x0 + 7 + i * 4, off + 200 + i * 5 % 9, 5, 5, k % 5u ? RGB(150, 46, 26) : RGB(255, 150, 50));
        y = (p->fire ? 14 : 5) + (int32_t)((k * 13u) % (p->fire ? 17u : 7u));
        if (y > 26) y = 26;
        if (i & 1) bar(x0 + 7 + i * 4, off + 204 - y, 4, y, p->fire ? RGB(255, 170, 60) : RGB(180, 70, 30));
    }
    for (i = 0; i < FG_N; i++) {                         /* the bar, and the pattern over it */
        int32_t h = p->t[i] * 7, g = goal[i] * 7;
        uint16_t c = show ? RGB(186, 196, 214) : fo_iron(p->heat);
        x = x0 + 8 + i * 13;
        bar(x, base - h, 13, h, c);
        bar(x, base - h, 13, 2, show ? C_WHITE : p->heat > 0.5f ? RGB(255, 250, 220) : RGB(150, 154, 166));
        if (!show && i) bar(x, base - h, 1, h, RGB(60, 40, 40));
        if (show || p->fire || p->blind > 0.0f) continue;
        if (p->t[i] < goal[i]) bar(x + 1, base - g - 1, 11, 3, RGB(255, 60, 60));
        else {
            bar(x, base - g - 2, 13, 4, C_BLACK);
            bar(x + 1, base - g - 1, 11, 2, p->t[i] == goal[i] ? RGB(110, 236, 130) : C_WHITE);
        }
        if (i && goal[i] != goal[i - 1]) {
            int32_t a = goal[i - 1] * 7 > g ? goal[i - 1] * 7 : g, b = goal[i - 1] * 7 > g ? g : goal[i - 1] * 7;
            bar(x - 1, base - a, 3, a - b, C_BLACK);
            bar(x, base - a, 1, a - b, C_WHITE);
        }
    }
    if (!show && !p->fire) {                             /* the hammer */
        hy = p->flash < 0.09f ? base - p->t[p->at] * 7 - 13 : base - 62 - (p->up > 0.0f ? 4 + pw * 5 : 0);
        bar(hx - 9, hy, 19, 13, RGB(40, 42, 52));
        bar(hx - 8, hy + 1, 17, 10, RGB(150, 158, 176));
        bar(hx - 8, hy + 1, 17, 3, RGB(210, 216, 230));
        bar(hx - 2, hy - 17, 5, 17, RGB(150, 98, 54));
        for (i = 0; i < 3; i++) if (p->up > 0.0f) bar(hx - 9 + i * 7, hy - 25, 5, 5, i < pw ? pw == 3 ? RGB(255, 90, 60) : RGB(255, 220, 90) : RGB(70, 60, 64));
        bar(hx - 1, base - 1, 3, 3, INK[s]);
    }
    if (p->flash < 0.28f) {                              /* what flies off: gold for a perfect blow, red for a flaw */
        int32_t r = (int32_t)(p->flash * 100.0f);
        y = base - p->t[p->at] * 7;
        for (i = 0; i < (p->blow == 2 ? 12 : p->blow ? 7 : 3); i++)
            bar(hx + (int32_t)(dr_sin(200.0f + 29.0f * (float)i) * (float)(r + 5)) * 3 / 2 - 1, y - (int32_t)(u_abs(dr_cos(29.0f * (float)i)) * (float)(r + 3)) + r * r / 60, 3, 3,
                p->blow == 2 ? RGB(255, 226, 110) : p->blow == 3 ? RGB(255, 60, 60) : p->blow ? RGB(255, 160, 70) : RGB(130, 130, 140));
    }
    if (p->blind > 0.0f && !show) {                      /* the other's sparks, and their smoke over the pattern */
        for (i = 0; i < 9; i++) {
            x = x0 + 12 + i * 12;
            y = base - 20 - i * 17 % 26 + (int32_t)(dr_sin((float)(tick * 24u) + 70.0f * (float)i) * 3.0f);
            sumo_disc(x, y, 12, i & 1 ? RGB(84, 78, 80) : RGB(104, 98, 98));
            if ((tick + (uint32_t)i) % 3u == 0u) bar(x + i * 5 % 9 - 4, y - 4, 3, 3, RGB(255, 200, 80));
        }
        if (p->blind > FG_BLIND - 0.45f)
            for (i = 0; i < 16; i++) {
                float k = (FG_BLIND - p->blind) / 0.45f + 0.03f * (float)(i % 5);
                bar((s ? 60 : 180) + (int32_t)((s ? 120.0f : -120.0f) * k) + i * 7 % 17 - 8, off + 96 - (int32_t)(k * (1.0f - k) * 150.0f) + i * 5 % 15, 4, 4, i & 1 ? RGB(255, 220, 100) : C_WHITE);
            }
    }
    if (show) {
        bar(x0 + 14, off + 62, 92, 40, C_BLACK);
        centred(x0 + 60, off + 67, 2, FG_NAME[fo.row[p->piece % FG_ROW]], C_WHITE);
        for (i = 0; i < 3; i++) fo_star(x0 + 40 + i * 20, off + 89, i < p->stars ? RGB(255, 214, 70) : RGB(70, 62, 60));
    }
    if (fo_demo) return;
    centred(x0 + 60, 214, 2, FG_NAME[fo.row[p->piece % FG_ROW]], RGB(236, 226, 206));
    bar(x0 + 8, 228, 104, 9, C_BLACK);                   /* how hot: too cool to give, good, about to burn */
    bar(x0 + 9, 229, (int32_t)(p->heat * 102.0f), 7, p->heat >= 0.99f && tick & 1u ? RGB(255, 60, 60) : fo_iron(p->heat));
    bar(x0 + 9 + (int32_t)(FG_WARM * 102.0f), 227, 2, 11, C_WHITE);
    for (i = 0; i < FG_SPARKS; i++) bar(s ? 229 - i * 9 : 4 + i * 9, 25, 7, 5, i < p->sparks ? p->sparks == FG_SPARKS && tick & 2u ? C_WHITE : RGB(255, 214, 70) : RGB(38, 30, 32));
}

static void forge_scene(void)
{
    static const uint16_t INK[2] = {RGB(90, 226, 240), RGB(255, 156, 60)};
    char t[8];
    bar(0, 0, 240, 240, RGB(44, 32, 36));
    fo_half(0, fo_demo ? -34 : 0);
    fo_half(1, fo_demo ? -34 : 0);
    if (fo_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {
        num(t, (uint32_t)fo.p[s].points);
        blocks(s ? 220 - blocks_w(t, 3) : 20, 4, 3, t, INK[s]);
        fo_star(s ? 230 : 9, 11, RGB(255, 214, 70));
    }
    num(t, (uint32_t)(fo.time + 0.99f));
    centred(120, 6, 2, t, fo.time < 10.0f && fo_drawn / 200u & 1u ? RGB(255, 90, 70) : C_WHITE);
    if (fo_age < 4.5f) {
        bar(8, 170, 224, 40, C_BLACK);
        centred(120, 175, 2, opt(FG_VERSUS) ? "SELECT AND K1 MOVE" : "ANY KNOB MOVES", C_WHITE);
        centred(120, 192, 2, "HOLD FIRE - HAMMER - SPARKS", RGB(255, 225, 110));
    }
}

#ifdef PLAT_HOST
static int forge_expect(const char *what, int *got)
{
    if (!strcmp(what, "at0")) *got = fo.p[0].at;
    else if (!strcmp(what, "at1")) *got = fo.p[1].at;
    else if (!strcmp(what, "heat0")) *got = (int)(fo.p[0].heat * 100.0f);
    else if (!strcmp(what, "heat1")) *got = (int)(fo.p[1].heat * 100.0f);
    else if (!strcmp(what, "iron0")) *got = fo.p[0].t[fo.p[0].at];
    else if (!strcmp(what, "iron1")) *got = fo.p[1].t[fo.p[1].at];
    else if (!strcmp(what, "stars1")) *got = fo.p[1].points;
    else return 0;
    return 1;
}
#endif

static const cart_t FORGE_CART = {
    "FORGE", RGB(255, 130, 64),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"SECONDS", 3, 1, {"60", "90", "120"}}, {"COAL", 2, 0, {"GOOD", "POOR"}}},
    forge_start, forge_step, forge_knob, forge_changes, forge_scene, CART_EXPECT(forge_expect),
    TF_KL0 | TF_KL1 | TF_KL2 | TF_KR0 | TF_KR1 | TF_KR2};
