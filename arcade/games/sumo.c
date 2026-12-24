/* SPDX-License-Identifier: GPL-3.0-or-later
 * SUMO: the controls, the drawing and the sound; the rules are in sumo_rules.h. */
#include "sumo_rules.h"

enum { SU_VERSUS, SU_LEVEL, SU_ROUNDS, SU_TABLE };
static sumo_t sg;
static uint8_t s_demo, s_force;
static float s_owed, s_spin, s_cx, s_cy, s_sx, s_sy;     /* the table's middle on the screen; where the sparks fly */
static uint32_t s_drawn, s_spark;

static void sumo_start(int demo)
{
    static const uint8_t TO[3] = {2, 3, 5};
    s_demo = (uint8_t)demo;
    s_owed = 0.0f;
    s_force = 1;
    s_spark = 0;
    s_cx = 120.0f;
    s_cy = demo ? 94.0f : 131.0f;
    if (demo) su_new(&sg, 72.0f, 1, 1, 1, 9, 0, seed());
    else su_new(&sg, 98.0f, 0, !opt(SU_VERSUS), opt(SU_LEVEL), TO[opt(SU_ROUNDS)], opt(SU_TABLE), seed());
}

static void sumo_event(uint32_t ev)
{
    char a[16], t[8];
    if (ev & SEV_BUMP) { s_spark = plat_ms() | 1u; s_sx = sg.hx; s_sy = sg.hy; }
    if (s_demo) return;
    a[0] = 0;
    num(a, sg.score[0]);
    put(a, sizeof a, " TO ");
    num(t, sg.score[1]);
    put(a, sizeof a, t);
    if (ev & SEV_END) {
        static char under[28];
        int two = opt(SU_VERSUS), left = sg.win == 1;
        under[0] = 0;
        put(under, sizeof under, a);
        game_over(two ? left ? "LEFT WINS" : "RIGHT WINS" : left ? "YOU WIN" : "FM-1 WINS", under, two || left);
    } else if (ev & SEV_FALL) { beep(98, 420); say(a, ""); }
    else if (ev & SEV_BUMP) beep(180u + (uint32_t)u_clamp(sg.hit, 0.0f, 300.0f), 35u + (uint32_t)u_clamp(sg.hit * 0.3f, 0.0f, 70.0f));
    else if (ev & SEV_DART) beep(587, 40);
    else if (ev & SEV_FULL) beep(1175, 25);
    else if (ev & SEV_GO) { beep(784, 160); say("GO", ""); }
}

static void sumo_step(float dt)
{
    uint32_t k = keys_down();
    int two = opt(SU_VERSUS);
    if (!s_demo) {                       /* the trigger: either key of a pair; alone, any of the four */
        sg.p[0].trig = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) sg.p[1].trig = (k & (KEY_R1 | KEY_R2)) != 0u;
    }
    s_spin += dt * 900.0f;
    while (s_spin >= 360.0f) s_spin -= 360.0f;
    for (s_owed += dt; s_owed >= STEP; s_owed -= STEP) {
        uint32_t ev = su_step(&sg);
        if (ev) sumo_event(ev);
        if (s_demo && sg.st == SK_OVER) sumo_start(1);
    }
}

static void sumo_knob(int k, int32_t d, int fast)
{
    if (opt(SU_VERSUS) && k != KNOB_SEL && k != 0) return;       /* two players: SELECT left, K1 right; one: any knob */
    su_turn(&sg, opt(SU_VERSUS) && k == 0, (fast ? 24.0f : 15.0f) * (float)d);
}

static void sumo_changes(void)
{
    uint32_t now = plat_ms();
    if (!s_force && now - s_drawn < 33u) return;
    s_force = 0;
    s_drawn = now;
    dirty(0, 0, 240, s_demo ? DEMO_H : 240);
}

static void sumo_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)     /* in rows of 2 pixels */
{
    int32_t w = 0;
    if (r <= 0 || cx + r < ox || cx - r > ox + (int32_t)cv_w || cy + r < oy || cy - r > oy + (int32_t)cv_h) return;
    for (int32_t y = -r; y < r; y += 2) {
        int32_t m = r * r - (y + 1) * (y + 1);
        while ((w + 1) * (w + 1) <= m) w++;
        while (w > 0 && w * w > m) w--;
        bar(cx - w, cy + y, 2 * w, 2, c);
    }
}

static void sumo_top(int s)
{
    static const uint16_t INK[2][3] = {{RGB(20, 92, 110), RGB(70, 220, 235), RGB(210, 250, 255)}, {RGB(140, 62, 20), RGB(255, 150, 50), RGB(255, 232, 196)}};
    const top_t *p = &sg.p[s];
    int32_t x = (int32_t)(s_cx + p->x), y = (int32_t)(s_cy + p->y), r = 11;
    float hs = dr_sin(p->a), hc = -dr_cos(p->a);
    if (p->off) {                        /* over the edge: smaller and smaller */
        float q = u_clamp(sg.t / 1.5f, 0.0f, 1.0f);
        r = (int32_t)(11.0f * (q * 2.0f - 1.0f));
        if (r < 2 || sg.st != SK_FALL) return;
        sumo_disc(x, y, r, INK[s][0]);
        sumo_disc(x, y, r - 2, INK[s][1]);
        return;
    }
    if (p->wind > 0.0f && (p->wind < 1.0f || s_drawn / 60u & 1u)) sumo_disc(x, y, 11 + (int32_t)(p->wind * 5.0f), RGB(255, 236, 130));
    sumo_disc(x + 2, y + 3, r, RGB(40, 26, 24));         /* its shadow */
    sumo_disc(x, y, r, INK[s][0]);
    sumo_disc(x, y, 9, INK[s][1]);
    for (int i = 0; i < 3; i++) {                        /* the marks that show it spin */
        float a = s_spin * (s ? -1.0f : 1.0f) + 120.0f * (float)i + 360.0f;
        int32_t mx = x + (int32_t)(dr_sin(a) * 6.0f), my = y - (int32_t)(dr_cos(a) * 6.0f);
        bar(mx - 1, my - 1, 3, 3, INK[s][2]);
    }
    bar(x - 2, y - 2, 4, 4, INK[s][0]);
    for (int i = 0; i < 3; i++) {                        /* the way it points; longer as it winds up */
        float q = 16.0f + (4.0f + 5.0f * p->wind) * (float)i;
        int32_t h = i < 2 ? 2 : 3, tx = x + (int32_t)(hs * q), ty = y + (int32_t)(hc * q);
        bar(tx - h / 2 - 1, ty - h / 2 - 1, h + 2, h + 2, RGB(40, 26, 24));
        bar(tx - h / 2, ty - h / 2, h, h, INK[s][2]);
    }
}

static void sumo_scene(void)
{
    int32_t cx = (int32_t)s_cx, cy = (int32_t)s_cy, r = (int32_t)sg.r, i;
    int ice = !s_demo && sg.ice;
    uint16_t top = ice ? RGB(176, 216, 232) : RGB(206, 160, 98), ring = ice ? RGB(140, 188, 214) : RGB(178, 130, 74);
    char t[8];
    bar(0, 0, 240, 240, RGB(24, 40, 44));
    for (i = 0; i < 30; i++) bar(i % 6 * 44 - (i / 6 & 1) * 22 + 8, i / 6 * 50 + 14, 5, 5, RGB(32, 54, 58));      /* a woven mat */
    sumo_disc(cx, cy + 9, (int32_t)sg.r0 + 5, RGB(15, 26, 30));
    sumo_disc(cx, cy, (int32_t)sg.r0 + 3, RGB(38, 60, 62));      /* where the table was */
    if (sg.st == SK_FIGHT && sg.clock > 4.0f && (sg.r > sg.r0 * SU_SMALL + 0.5f || sg.clock > 43.0f) && s_drawn / 160u & 1u) sumo_disc(cx, cy, r + 5, RGB(236, 92, 70));
    sumo_disc(cx, cy + 5, r + 2, ice ? RGB(70, 110, 140) : RGB(96, 48, 36));
    sumo_disc(cx, cy, r + 2, ice ? RGB(230, 246, 250) : RGB(150, 48, 40));
    sumo_disc(cx, cy, r - 1, top);
    sumo_disc(cx, cy, r * 2 / 3, ring);
    sumo_disc(cx, cy, r * 2 / 3 - 2, top);
    sumo_disc(cx, cy, 14, ring);
    sumo_disc(cx, cy, 12, top);
    sumo_top(0);
    sumo_top(1);
    if (s_spark && s_drawn - s_spark < 260u) {
        float q = 6.0f + (float)(s_drawn - s_spark) * 0.09f;
        for (i = 0; i < 8; i++) {
            float a = 45.0f * (float)i + 20.0f;
            bar(cx + (int32_t)(s_sx + dr_sin(a) * q) - 1, cy + (int32_t)(s_sy - dr_cos(a) * q) - 1, 3, 3, i & 1 ? C_WHITE : RGB(255, 226, 110));
        }
    }
    if (s_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++)                          /* a block for each round to win, filled as they are won */
        for (i = 0; i < sg.to; i++) {
            int32_t x = s ? 222 - i * 15 : 6 + i * 15;
            bar(x, 5, 12, 12, s ? C_OR : C_CY);
            if (i >= sg.score[s]) bar(x + 2, 7, 8, 8, C_BLACK);
        }
    if (sg.st == SK_READY) {
        char line[12] = "ROUND ";
        num(t, sg.round);
        put(line, sizeof line, t);
        centred(120, 6, 2, line, C_WHITE);
        if (sg.round == 1) {
            bar(16, 192, 208, 42, C_BLACK);
            centred(120, 198, 2, opt(SU_VERSUS) ? "SELECT AND K1 STEER" : "ANY KNOB STEERS", C_WHITE);
            centred(120, 216, 2, "HOLD A KEY - LET GO", RGB(255, 236, 130));
        }
    } else if (sg.st == SK_FALL)
        centred(120, 6, 2, sg.p[0].off && sg.p[1].off ? "BOTH OUT" : sg.p[0].off ? opt(SU_VERSUS) ? "RIGHT" : "FM-1" : opt(SU_VERSUS) ? "LEFT" : "YOU",
                sg.p[0].off && sg.p[1].off ? C_WHITE : sg.p[0].off ? C_OR : C_CY);
}

#ifdef PLAT_HOST
static int sumo_expect(const char *what, int *got)
{
    if (!strcmp(what, "left")) *got = sg.score[0];
    else if (!strcmp(what, "right")) *got = sg.score[1];
    else if (!strcmp(what, "phase")) *got = sg.st;
    else if (!strcmp(what, "head0")) *got = (int)(sg.p[0].a + 0.5f);
    else if (!strcmp(what, "head1")) *got = (int)(sg.p[1].a + 0.5f);
    else if (!strcmp(what, "wind0")) *got = (int)(sg.p[0].wind * 100.0f);
    else if (!strcmp(what, "wind1")) *got = (int)(sg.p[1].wind * 100.0f);
    else return 0;
    return 1;
}
#endif

static const cart_t SUMO_CART = {
    "SUMO", RGB(240, 180, 90),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"WINS", 3, 1, {"2", "3", "5"}}, {"TABLE", 2, 0, {"WOOD", "ICE"}}},
    sumo_start, sumo_step, sumo_knob, sumo_changes, sumo_scene, CART_EXPECT(sumo_expect), 0};
