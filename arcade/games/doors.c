/* SPDX-License-Identifier: GPL-3.0-or-later
 * DOORS: the controls, the drawing and the sound; the rules are in doors_rules.h. (sumo_disc is SUMO's.) */
#include "doors_rules.h"

enum { DOO_VERSUS, DOO_LEVEL, DOO_SECS };
static yard_t yd;
static uint8_t yd_demo, yd_force, yd_told;               /* yd_told: how often the start has said what the keys do */
static float yd_owed;
static uint32_t yd_drawn, yd_hit, yd_point;
static int32_t yd_off;                                   /* the title page shows it higher up */
static const uint16_t YD_INK[2] = {C_CY, C_OR};

static void doors_start(int demo)
{
    static const float SECS[3] = {60.0f, 120.0f, 180.0f};
    yd_demo = (uint8_t)demo;
    yd_owed = 0.0f;
    yd_force = 1;
    yd_hit = yd_point = 0;
    yd_told = 0;
    yd_off = demo ? -56 : 0;
    if (demo) do_new(&yd, 1, 1, 1, 60.0f, seed());
    else do_new(&yd, 0, !opt(DOO_VERSUS), opt(DOO_LEVEL), SECS[opt(DOO_SECS)], seed());
    if (!demo && !opt(DOO_VERSUS)) yd.guard = yd.first = 1;      /* alone you run first */
}

static const char *doors_who(void)       /* who guards */
{
    int two = opt(DOO_VERSUS);
    return yd.guard ? two ? "RIGHT GUARDS" : "YOU RUN" : two ? "LEFT GUARDS" : "YOU GUARD";
}

static void doors_event(uint32_t ev)
{
    if (ev & DOV_CAUGHT) yd_hit = plat_ms() | 1u;
    if (ev & DOV_POINT) yd_point = plat_ms() | 1u;
    if (yd_demo) return;
    if (ev & DOV_END) {
        static char under[28];
        char t[8];
        int a = yd.score[0], b = yd.score[1], two = opt(DOO_VERSUS);
        under[0] = 0;
        num(under, (uint32_t)a);
        put(under, sizeof under, " TO ");
        num(t, (uint32_t)b);
        put(under, sizeof under, t);
        game_over(a == b ? "A DRAW" : two ? a > b ? "LEFT WINS" : "RIGHT WINS" : a > b ? "YOU WIN" : "FM-1 WINS", under, two || a > b);
    } else if (ev & DOV_CAUGHT) { beep(131, 420); say("CAUGHT", ""); }
    else if (ev & DOV_SLOW) { beep(196, 300); say("CHANGE", ""); }
    else if (ev & DOV_GO) { beep(784, 160); say(doors_who(), ""); yd_told++; }
    else if (ev & DOV_POINT) note(yd.hy < 100.0f ? 10465u : 7840u, 1);
    else if (ev & DOV_LAST) { beep(988, 220); say("TEN SECONDS", ""); }
    else if (ev & DOV_START) beep(ev & DOV_BACK ? 494 : 587, 45);
    else if (ev & DOV_DASH) beep(330, 45);
}

static void doors_step(float dt)
{
    uint32_t k = keys_down();
    if (!yd_demo) {                      /* a pair: run or sprint, and the other child or stand still; alone, either pair */
        int two = opt(DOO_VERSUS);
        yd.run[0] = (k & (KEY_L1 | (two ? 0u : KEY_R1))) != 0u;
        yd.pick[0] = (k & (KEY_L2 | (two ? 0u : KEY_R2))) != 0u;
        if (two) {
            yd.run[1] = (k & KEY_R1) != 0u;
            yd.pick[1] = (k & KEY_R2) != 0u;
        }
    }
    for (yd_owed += dt; yd_owed >= STEP; yd_owed -= STEP) {
        int was = (int)yd.time;
        uint32_t ev = do_step(&yd);
        if (ev) doors_event(ev);
        else if (!yd_demo && yd.st == DOK_RUN && yd.time < 5.0f && (int)yd.time != was) beep(988, 40);
        if (yd_demo && yd.st == DOK_OVER) { doors_start(1); return; }
    }
}

static void doors_knob(int k, int32_t d, int fast)
{
    if (opt(DOO_VERSUS) && k != KNOB_SEL && k != 0) return;      /* two players: SELECT left, K1 right; one: any knob */
    do_turn(&yd, opt(DOO_VERSUS) && k == 0, (fast ? 1.6f : 1.0f) * (float)d);
}

static void doors_changes(void)
{
    uint32_t now = plat_ms();
    if (!yd_force && now - yd_drawn < 33u) return;
    yd_force = 0;
    yd_drawn = now;
    dirty(0, 0, 240, yd_demo ? DEMO_H : 240);
}

static void yd_child(const child_t *k, int team, int look, int guard)    /* a child from the front, or from behind when it runs up */
{
    static const uint16_t HAIR[4] = {RGB(60, 36, 26), RGB(232, 190, 90), RGB(28, 26, 34), RGB(176, 74, 34)}, SKIN[4] = {RGB(238, 190, 150), RGB(250, 212, 180), RGB(150, 98, 66), RGB(244, 200, 164)};
    uint16_t shirt = YD_INK[team], dark = team ? RGB(160, 76, 20) : RGB(20, 104, 124);
    int32_t x = (int32_t)k->x, y = (int32_t)k->y + yd_off, hop;
    int moves = k->vx * k->vx + k->vy * k->vy > 100.0f, up = k->vy < -8.0f || (!moves && k->y > DO_LINE), step = moves ? (int)(yd_drawn / 90u + (uint32_t)look) & 3 : 1;
    hop = moves && step & 1 ? 1 : 0;
    bar(x - 6, y + 5, 12, 3, RGB(70, 60, 62));           /* its shadow */
    bar(x - 4, y + 1 - (step == 0 ? 2 : 0), 3, 6, RGB(52, 56, 90));      /* legs */
    bar(x + 1, y + 1 - (step == 2 ? 2 : 0), 3, 6, RGB(52, 56, 90));
    y -= hop;
    bar(x - 5, y - 5, 10, 8, dark);
    bar(x - 4, y - 5, 8, 7, shirt);
    if (guard) { bar(x - 8, y - 5, 3, 3, SKIN[look]); bar(x + 5, y - 5, 3, 3, SKIN[look]); bar(x - 4, y - 2, 8, 2, C_WHITE); }        /* arms out, a sash */
    else { bar(x - 6, y - 3 + (step == 0), 2, 4, SKIN[look]); bar(x + 4, y - 3 + (step == 2), 2, 4, SKIN[look]); }
    bar(x - 5, y - 14, 10, 9, HAIR[look]);
    if (!up) {
        int32_t f = k->vx > 20.0f ? 1 : k->vx < -20.0f ? -1 : 0;
        bar(x - 4 + f, y - 11, 8, 6, SKIN[look]);
        bar(x - 2 + f, y - 9, 1, 2, C_BLACK);
        bar(x + 1 + f, y - 9, 1, 2, C_BLACK);
    }
    if (guard) { bar(x - 5, y - 15, 10, 4, shirt); bar(x - 6, y - 12, 12, 1, dark); }      /* a cap */
}

static void yd_ring(int32_t x, int32_t y, int32_t r, uint16_t c)         /* on the ground: flat */
{
    for (int i = 0; i < 16; i++) {
        float a = 22.5f * (float)i;
        bar(x + (int32_t)(dr_sin(a) * (float)r + 50.5f) - 51, y + (int32_t)(dr_cos(a) * (float)r * 0.6f + 50.5f) - 51, 3, 3, c);
    }
}

static void yd_way(const child_t *k, uint16_t c)         /* where it is heading */
{
    float a = k->a + 720.0f - 360.0f * (float)(int)(k->a / 360.0f);
    for (int i = 0; i < 3; i++) {
        float q = 17.0f + 7.0f * (float)i;
        bar((int32_t)(k->x + dr_sin(a) * q) - 1, (int32_t)(k->y - dr_cos(a) * q) - 1 + yd_off, 3, 3, c);
    }
}

static void yd_yard(void)
{
    int32_t f = (int32_t)DO_FRONT + yd_off, l = (int32_t)DO_LINE + yd_off;
    bar(0, f, 240, l - f, RGB(176, 146, 122));           /* the yard, swept earth */
    for (int i = 0; i < 40; i++) bar((i * 67) % 236, f + 8 + (i * 41) % 132, 2 + i % 3, 2, i & 1 ? RGB(160, 130, 108) : RGB(190, 162, 136));
    for (int i = 0; i < 6; i++) {                        /* a game somebody chalked there */
        int32_t x = 100 + (i == 1 || i == 4 ? 0 : 7), y = l - 26 - i * 14;
        for (int j = 0; j <= (i == 1 || i == 4); j++) { bar(x + j * 15, y, 14, 1, RGB(206, 184, 164)); bar(x + j * 15, y, 1, 14, RGB(206, 184, 164)); bar(x + 14 + j * 15, y, 1, 14, RGB(206, 184, 164)); }
    }
    bar(0, l, 240, 240 - l, RGB(92, 144, 84));           /* safe: the grass behind the line */
    for (int i = 0; i < 24; i++) bar((i * 53) % 238, l + 6 + (i * 17) % 26, 2, 3, RGB(74, 122, 70));
    bar(0, l - 1, 240, 4, C_WHITE);
    bar(0, 0, 240, f, RGB(168, 84, 68));                 /* the house */
    for (int32_t y = f - 8; y > -8; y -= 8) for (int i = 0; i < 13; i++) bar(i * 20 - ((f - y) / 8 & 1) * 10, y, 1, 7, RGB(140, 66, 56));
    for (int32_t y = f - 8; y > -8; y -= 8) bar(0, y + 7, 240, 1, RGB(140, 66, 56));
    for (int i = 0; i < 4; i++) {                        /* its windows */
        int32_t x = i * 76 + 6;
        bar(x - 11, f - 32, 22, 20, RGB(240, 232, 214));
        bar(x - 9, f - 30, 8, 16, RGB(104, 160, 190));
        bar(x + 1, f - 30, 8, 16, RGB(104, 160, 190));
        bar(x - 12, f - 12, 24, 3, RGB(214, 200, 180));
    }
    for (int i = 0; i < 3; i++) {                        /* the doors, open: safe there too */
        int32_t x = (int32_t)do_door(i);
        bar(x - 17, f - 38, 34, 38, RGB(240, 232, 214));
        bar(x - 13, f - 34, 26, 34, RGB(70, 44, 48));
        bar(x - 13, f - 6, 26, 6, RGB(96, 62, 58));
        bar(x - 22, f - 34, 7, 35, RGB(52, 120, 108));
        bar(x + 15, f - 34, 7, 35, RGB(52, 120, 108));
        bar(x - 17, f - 1, 34, 3, RGB(206, 196, 186));
    }
}

static void doors_scene(void)
{
    int r = !yd.guard, two = opt(DOO_VERSUS);
    const child_t *m = &yd.k[yd.mark];
    int32_t my = (int32_t)m->y + yd_off, bob = (int32_t)(yd_drawn / 130u % 3u);
    char t[8];
    yd_yard();
    yd_ring((int32_t)yd.w.x, (int32_t)yd.w.y + 4 + yd_off, 12, yd.dash ? RGB(255, 236, 120) : C_WHITE);
    yd_way(&yd.w, YD_INK[yd.guard]);
    yd_ring((int32_t)m->x, my + 4, 11, YD_INK[r]);
    if (m->st == DOS_OUT) yd_way(m, C_WHITE);
    for (int y = 0; y < 240; y += 24)                    /* the lower ones in front */
        for (int i = 0; i <= DO_KIDS; i++) {
            const child_t *k = i < DO_KIDS ? &yd.k[i] : &yd.w;
            if ((int)k->y / 24 == y / 24) yd_child(k, i < DO_KIDS ? r : yd.guard, i, i == DO_KIDS);
        }
    if (m->st != DOS_OUT && yd.st != DOK_CAUGHT)         /* who runs next */
        for (int i = 0; i < 4; i++) bar((int32_t)m->x - 4 + i, my - 25 + bob + i * 2, 8 - 2 * i, 2, C_WHITE);
    if (yd.breath < 1.0f) {
        bar((int32_t)yd.w.x - 10, (int32_t)yd.w.y + 11 + yd_off, 20, 4, C_BLACK);
        bar((int32_t)yd.w.x - 9, (int32_t)yd.w.y + 12 + yd_off, (int32_t)(yd.breath * 18.0f), 2, yd.puffed ? RGB(255, 80, 80) : RGB(255, 236, 120));
    }
    if (yd_point && yd_drawn - yd_point < 700u) {        /* a point */
        float q = 6.0f + (float)(yd_drawn - yd_point) * 0.03f;
        for (int i = 0; i < 8; i++) bar((int32_t)(yd.hx + dr_sin(45.0f * (float)i) * q) - 1, (int32_t)(yd.hy - dr_cos(45.0f * (float)i) * q) - 1 + yd_off, 3, 3, i & 1 ? C_WHITE : RGB(255, 226, 90));
    }
    if (yd_hit && yd.st == DOK_CAUGHT && !yd.slow && yd_drawn - yd_hit < 450u) {
        float q = 8.0f + (float)(yd_drawn - yd_hit) * 0.06f;
        for (int i = 0; i < 8; i++) bar((int32_t)(yd.hx + dr_sin(45.0f * (float)i + 20.0f) * q) - 2, (int32_t)(yd.hy - dr_cos(45.0f * (float)i + 20.0f) * q) - 2 + yd_off, 4, 4, i & 1 ? C_WHITE : RGB(255, 90, 80));
    }
    if (yd_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {
        num(t, (uint32_t)yd.score[s]);
        blocks(s ? 234 - blocks_w(t, 3) : 6, 4, 3, t, YD_INK[s]);
    }
    t[0] = 0;
    num(t, (uint32_t)(yd.time + 0.99f));
    centred(120, 4, 3, t, yd.time <= 10.0f && yd_drawn / 250u & 1u ? RGB(255, 90, 90) : C_WHITE);
    if (yd.st == DOK_CAUGHT) {
        bar(36, 112, 168, 44, C_BLACK);
        centred(120, 118, 3, yd.slow == 1 ? "TOO SLOW" : yd.slow ? "TIME" : "CAUGHT", yd.slow ? C_WHITE : RGB(255, 110, 90));
        centred(120, 140, 2, "CHANGE PLACES", GREY);
    } else if (yd.st == DOK_READY) {
        int full = yd_told < 2;                          /* the first two times: how */
        bar(16, 96, 208, full ? 76 : 28, C_BLACK);
        centred(120, 102, 3, doors_who(), YD_INK[two ? yd.guard : 0]);
        if (full && two) {
            centred(120, 124, 2, "GUARD: STEER - SPRINT", C_WHITE);
            centred(120, 140, 2, "OTHERS: KEY 1 RUNS", RGB(255, 236, 130));
            centred(120, 156, 2, "AGAIN: THE NEXT ONE", RGB(255, 236, 130));
        } else if (full && yd.guard) {
            centred(120, 124, 2, "KEY 1: RUN TO A DOOR", C_WHITE);
            centred(120, 140, 2, "AGAIN: HE TURNS BACK", RGB(255, 236, 130));
            centred(120, 156, 2, "AND THE NEXT RUNS", RGB(255, 236, 130));
        } else if (full) {
            centred(120, 124, 2, "CATCH ONE OF THEM", C_WHITE);
            centred(120, 140, 2, "KEY 1: SPRINT", RGB(255, 236, 130));
            centred(120, 156, 2, "KEY 2: STAND STILL", RGB(255, 236, 130));
        }
    } else if (yd.idle > DO_WAIT - 3.5f && yd_drawn / 200u & 1u) {
        bar(84, 178, 72, 16, C_BLACK);
        centred(120, 181, 2, "RUN NOW", RGB(255, 110, 90));
    }
}

#ifdef PLAT_HOST
static int doors_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = yd.st;
    else if (!strcmp(what, "guard")) *got = yd.guard;
    else if (!strcmp(what, "points")) *got = yd.score[0] + yd.score[1];
    else if (!strcmp(what, "score0")) *got = yd.score[0];
    else if (!strcmp(what, "score1")) *got = yd.score[1];
    else if (!strcmp(what, "mark")) *got = yd.mark;
    else if (!strcmp(what, "out")) { *got = 0; for (int i = 0; i < DO_KIDS; i++) *got += yd.k[i].st == DOS_OUT; }
    else return 0;
    return 1;
}
#endif

static const cart_t DOORS_CART = {
    "DOORS", RGB(255, 176, 120),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"SECONDS", 3, 1, {"60", "120", "180"}}},
    doors_start, doors_step, doors_knob, doors_changes, doors_scene, CART_EXPECT(doors_expect), 0};
