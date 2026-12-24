/* SPDX-License-Identifier: GPL-3.0-or-later
 * BEACON: the controls, the drawing and the sound; the rules are in beacon_rules.h. */
#include "beacon_rules.h"

enum { BE_CREW, BE_LEVEL };
static beacon_t lg;
static uint8_t l_demo, l_force;
static float l_owed;
static uint32_t l_drawn, l_wreck;

static void beacon_start(int demo)
{
    l_demo = (uint8_t)demo;
    l_owed = 0.0f;
    l_force = 1;
    l_wreck = 0;
    if (demo) be_new(&lg, 152.0f, 3, 0, seed());
    else be_new(&lg, 196.0f, opt(BE_CREW) ? 0 : 2, opt(BE_LEVEL), seed());
}

static void beacon_event(uint32_t ev)
{
    if (ev & LEV_WRECK) l_wreck = plat_ms() | 1u;
    if (l_demo) return;
    if (ev & LEV_END) {
        static char line[16], under[28];
        char t[8];
        uint32_t was = best(0), top = best(lg.points);
        line[0] = under[0] = 0;
        num(t, lg.points);
        put(line, sizeof line, t);
        put(line, sizeof line, " POINTS");
        put(under, sizeof under, lg.points > was ? "A NEW BEST" : "BEST ");
        num(t, top);
        if (lg.points <= was) put(under, sizeof under, t);
        beep(62, 420);
        game_over(line, under, lg.points > was);
    } else if (ev & LEV_WRECK) { beep(62, 420); say("A WRECK", ""); }
    else if (ev & LEV_DAWN) { beep(784, 320); say("DAWN", ""); }
    else if (ev & LEV_HOME) { beep(659, 160); say("SHIP HOME", ""); }
    else if (ev & LEV_BUOY) beep(988, 110);
    else if (ev & LEV_DUSK) beep(131, 380);
}

static void beacon_step(float dt)
{
    uint32_t k = keys_down();
    int two = opt(BE_CREW);
    if (!l_demo) {
        lg.l[0].trig = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) lg.l[1].trig = (k & (KEY_R1 | KEY_R2)) != 0u;
    }
    for (l_owed += dt; l_owed >= STEP; l_owed -= STEP) {
        uint32_t ev = be_step(&lg);
        if (ev) beacon_event(ev);
        if (l_demo && lg.st == LK_OVER) beacon_start(1);
    }
}

static void beacon_knob(int k, int32_t d, int fast)      /* a crew of two: SELECT and K1; with the FM-1: any knob */
{
    if (opt(BE_CREW) && k != KNOB_SEL && k != 0) return;
    be_turn(&lg, opt(BE_CREW) && k == 0, (fast ? 7.0f : 4.0f) * (float)d);
}

static void beacon_changes(void)
{
    uint32_t now = plat_ms();
    if (!l_force && now - l_drawn < 33u) return;
    l_force = 0;
    l_drawn = now;
    dirty(0, 0, 240, l_demo ? DEMO_H : 240);
}

static void beacon_ship(const ship_t *p, int32_t up)
{
    int32_t x = (int32_t)p->x, y = up + (int32_t)p->y + (int32_t)((l_drawn / 350u + (uint32_t)x) & 1u);
    uint16_t hull = p->lit ? RGB(196, 84, 64) : RGB(44, 48, 66), sail = p->lit ? RGB(250, 240, 214) : RGB(66, 74, 98);
    bar(x - 8, y + 1, 16, 4, hull);
    bar(x - 6, y + 5, 12, 2, hull);
    bar(x - 1, y - 10, 2, 11, p->lit ? RGB(120, 84, 60) : RGB(50, 52, 70));
    bar(x + 2, y - 9, 5, 9, sail);
    bar(x - 6, y - 6, 4, 6, sail);
    if (!p->lit && l_drawn / 500u & 1u) bar(x - 8, y - 1, 2, 2, RGB(255, 190, 90));      /* its lantern */
}

static void beacon_scene(void)
{
    static const uint16_t SEA = RGB(14, 20, 44), GLOW = RGB(58, 78, 100), BOTH = RGB(126, 138, 128);
    int32_t up = l_demo ? 0 : 22, h = l_demo ? DEMO_H : 240, base = up + (int32_t)lg.h, i, x, y;
    uint32_t day = lg.st == LK_DAWN;
    char t[8];
    bar(0, 0, 240, h, day ? RGB(84, 116, 140) : SEA);
    if (!day)
        for (y = up & ~3; y < base; y += 4) {            /* the beams, a row at a time; brighter where they cross */
            float a0, a1, b0, b1, dy = (float)(base - y - 2);
            int32_t l0, l1, r0, r1, m0, m1;
            if (y + 4 <= oy || y >= oy + (int32_t)cv_h || dy <= 0.0f) continue;
            be_edges(&lg, 0, dy, &a0, &a1);
            be_edges(&lg, 1, dy, &b0, &b1);
            l0 = (int32_t)u_clamp(a0, 0.0f, 240.0f); l1 = (int32_t)u_clamp(a1, 0.0f, 240.0f);
            r0 = (int32_t)u_clamp(b0, 0.0f, 240.0f); r1 = (int32_t)u_clamp(b1, 0.0f, 240.0f);
            bar(l0, y, l1 - l0, 4, GLOW);
            bar(r0, y, r1 - r0, 4, GLOW);
            m0 = l0 > r0 ? l0 : r0;
            m1 = l1 < r1 ? l1 : r1;
            if (m1 > m0) bar(m0, y, m1 - m0, 4, BOTH);
        }
    for (i = 0; i < 16; i++) {                           /* waves */
        x = (i * 67 + (int32_t)(l_drawn / 120u)) % 250 - 8;
        y = up + 8 + i * 43 % ((int32_t)lg.h - 20);
        bar(x, y, 8, 1, day ? RGB(150, 180, 196) : RGB(40, 52, 86));
    }
    for (i = 0; i < lg.nrock; i++) {
        const rock_t *r = &lg.r[i];
        x = (int32_t)r->x;
        y = up + (int32_t)r->y;
        if (!r->buoy && r->seen <= 0.0f && !day) {       /* hidden: only now and then a little foam */
            if ((l_drawn / 260u + (uint32_t)i * 7u) % 14u == 0u) bar(x - 4, y + 2, 8, 1, RGB(74, 88, 122));
            continue;
        }
        bar(x - 8, y - 1, 16, 6, RGB(92, 90, 100));
        bar(x - 5, y - 6, 9, 6, RGB(128, 126, 134));
        bar(x - 9, y + 5, 18, 2, RGB(180, 196, 206));
        if (r->buoy) {
            bar(x - 2, y - 14, 4, 8, RGB(230, 66, 60));
            if ((l_drawn / 400u + (uint32_t)i) & 1u) bar(x - 1, y - 17, 2, 3, RGB(255, 236, 130));
        }
    }
    for (i = 0; i < BE_SHIPS; i++) if (lg.s[i].on) beacon_ship(&lg.s[i], up);
    if (l_wreck && l_drawn - l_wreck < 1100u) {
        int32_t q = (int32_t)(l_drawn - l_wreck) / 60;
        x = (int32_t)lg.wx;
        y = up + (int32_t)lg.wy;
        bar(x - 7, y - 6 + q, 14, 6 - q / 3, RGB(196, 84, 64));
        bar(x - 5 - q, y + 4, 4, 2, C_WHITE);
        bar(x + 2 + q, y + 4, 4, 2, C_WHITE);
    }
    bar(0, base + 8, 240, h - base, RGB(38, 34, 40));    /* the shore, the harbour with its lights, the towers */
    bar(0, base + 4, 84, 6, RGB(60, 54, 58));
    bar(156, base + 4, 84, 6, RGB(60, 54, 58));
    bar(88, base + 4, 64, 8, day ? RGB(84, 116, 140) : RGB(40, 58, 84));
    bar(84, base - 4, 5, 14, RGB(120, 96, 76));
    bar(151, base - 4, 5, 14, RGB(120, 96, 76));
    bar(84, base - 7, 5, 4, RGB(255, 214, 110));
    bar(151, base - 7, 5, 4, RGB(255, 214, 110));
    for (int s = 0; s < 2; s++) {
        x = s ? 226 : 14;
        bar(x - 6, base + 2, 12, 14, C_WHITE);
        bar(x - 6, base + 6, 12, 4, s ? C_OR : C_CY);
        bar(x - 4, base - 5, 8, 8, RGB(255, 240, 170));
        bar(x - 6, base - 8, 12, 3, s ? C_OR : C_CY);
    }
    if (l_demo) return;
    for (int s = 0; s < 2; s++) {                        /* the oil */
        int32_t w = (int32_t)(lg.l[s].oil * 56.0f);
        bar(s ? 154 : 26, 231, 60, 6, RGB(70, 64, 70));
        bar(s ? 156 : 28, 232, w, 4, lg.l[s].oil < 0.25f ? RGB(255, 90, 70) : s ? C_OR : C_CY);
    }
    bar(0, 0, 240, 22, C_BLACK);
    num(t, lg.points);
    blocks(8, 4, 3, t, C_WHITE);
    for (i = 0; i < lg.left; i++) {                      /* the wrecks still allowed */
        bar(222 - i * 16, 12, 12, 4, RGB(196, 84, 64));
        bar(228 - i * 16, 4, 4, 7, RGB(250, 240, 214));
    }
    if (lg.st == LK_DUSK) {
        char line[12] = "NIGHT ";
        num(t, lg.night + 1u);
        put(line, sizeof line, t);
        bar(8, 88, 224, lg.night ? 30 : 66, C_BLACK);
        centred(120, 96, 3, line, RGB(255, 236, 130));
        if (!lg.night) {
            centred(120, 120, 2, opt(BE_CREW) ? "SELECT AND K1 TURN A LAMP" : "ANY KNOB TURNS YOUR LAMP", C_WHITE);
            centred(120, 137, 2, "LIGHT THE SHIPS HOME", C_WHITE);
        }
    } else if (day)
        centred(120, 100, 4, "DAWN", C_WHITE);
}

#ifdef PLAT_HOST
static int beacon_expect(const char *what, int *got)
{
    if (!strcmp(what, "score")) *got = (int)lg.points;
    else if (!strcmp(what, "wrecks")) *got = lg.left;
    else if (!strcmp(what, "lamp0")) *got = (int)(lg.l[0].want + (lg.l[0].want < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "lamp1")) *got = (int)(lg.l[1].want + (lg.l[1].want < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "wide1")) *got = lg.l[1].wide;
    else return 0;
    return 1;
}
#endif

static const cart_t BEACON_CART = {
    "BEACON", RGB(255, 236, 130),
    {{"CREW", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}},
    beacon_start, beacon_step, beacon_knob, beacon_changes, beacon_scene, CART_EXPECT(beacon_expect), 0};
