/* SPDX-License-Identifier: GPL-3.0-or-later
 * HARPOON: the controls, the drawing and the sound; the rules are in harpoon_rules.h.
 * Three keys a player, the same way round on both sides: engine, ping, harpoon. */
#include "harpoon_rules.h"

enum { HP_VERSUS, HP_LEVEL, HP_HULLS, HP_SEA };
static hunt_t hg;
static uint8_t h_demo, h_force;
static float h_owed;
static uint32_t h_drawn, h_boom;
static float h_bx, h_by;

static void harpoon_start(int demo)
{
    static const uint8_t HULLS[3] = {1, 3, 5};
    h_demo = (uint8_t)demo;
    h_owed = 0.0f;
    h_force = 1;
    h_boom = 0;
    if (demo) hp_new(&hg, 1, 1, 1, 3, 0, seed());
    else hp_new(&hg, 0, !opt(HP_VERSUS), opt(HP_LEVEL), HULLS[opt(HP_HULLS)], !opt(HP_SEA), seed());
}

static void harpoon_event(uint32_t ev)
{
    int two = opt(HP_VERSUS);
    if (ev & HUV_HIT) {
        const sub_t *p = &hg.p[hg.p[1].safe > hg.p[0].safe];
        h_boom = plat_ms() | 1u;
        h_bx = p->x;
        h_by = p->y;
    }
    if (h_demo) return;
    if (ev & HUV_END) {
        static char line[28];
        char t[8];
        int left = hg.win == 1;
        if (hg.win == 3) { game_over("BOTH SUNK", "NOBODY WINS", 0); return; }
        num(line, hg.p[!left].hull);
        put(line, sizeof line, hg.p[!left].hull == 1 ? " HULL LEFT IN " : " HULLS LEFT IN ");
        num(t, (uint32_t)hg.clock);
        put(line, sizeof line, t);
        put(line, sizeof line, " S");
        game_over(two ? left ? "LEFT WINS" : "RIGHT WINS" : left ? "YOU WIN" : "FM-1 WINS", line, two || left);
    } else if (ev & HUV_HIT) beep(58, 420);
    else if (ev & HUV_FOUND) note(13970u, 2);
    else if (ev & HUV_PING) note(8800u, 2);
    else if (ev & HUV_FIRE) beep(165, 90);
    else if (ev & HUV_BUMP) beep(78, 120);
    else if (ev & HUV_ROCK) beep(110, 50);
    else if (ev & HUV_GO) beep(440, 160);
    else if (ev & HUV_BLIP) note(5230u, 1);
    else if (ev & HUV_LOADED) beep(660, 25);
}

static void harpoon_step(float dt)
{
    uint32_t k = keys_down();
    if (!h_demo) {                       /* alone, either three (the tanks' keys) */
        int two = opt(HP_VERSUS), l = !two;
        sub_t *a = &hg.p[0], *b = &hg.p[1];
        a->engine = (k & TF_KL0) || (l && (k & TF_KR0));
        a->call = (k & TF_KL1) || (l && (k & TF_KR1));
        a->trig = (k & TF_KL2) || (l && (k & TF_KR2));
        if (two) {
            b->engine = (k & TF_KR0) != 0u;
            b->call = (k & TF_KR1) != 0u;
            b->trig = (k & TF_KR2) != 0u;
        }
    }
    for (h_owed += dt; h_owed >= STEP; h_owed -= STEP) {
        uint32_t ev = hp_step(&hg);
        if (ev) harpoon_event(ev);
        if (h_demo && hg.st == HK_OVER) harpoon_start(1);
    }
}

static void harpoon_knob(int k, int32_t d, int fast)     /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(HP_VERSUS) && k != KNOB_SEL && k != 0) return;
    hp_turn(&hg, opt(HP_VERSUS) && k == 0, (fast ? 20.0f : 12.0f) * (float)d);
}

static void harpoon_changes(void)
{
    uint32_t now = plat_ms();
    if (!h_force && now - h_drawn < 33u) return;
    h_force = 0;
    h_drawn = now;
    dirty(0, 0, 240, h_demo ? DEMO_H : 240);
}

static uint16_t h_ink(int s, int32_t k)  /* a player's colour out of the dark: k 0 (none of it) .. 16 */
{
    int32_t r = s ? 255 : 70, g = s ? 150 : 225, b = s ? 50 : 240;
    return RGB(6 + (r - 6) * k / 16, 14 + (g - 14) * k / 16, 30 + (b - 30) * k / 16);
}

static void h_sub(int s, int32_t y0)
{
    const sub_t *p = &hg.p[s];
    float hs = dr_sin(p->a), hc = -dr_cos(p->a);
    int32_t k = (int32_t)(p->show * 20.0f), x = (int32_t)(p->x + 0.5f), y = y0 + (int32_t)(p->y + 0.5f), own = h_demo ? 5 : !opt(HP_VERSUS) && !s ? 8 : 0;
    if (k < own) k = own;                /* against the FM-1 your own is always there, dimly: the FM-1 doesn't look */
    if (hg.st == HK_OVER) k = 16;
    if (k <= 0 || (p->safe > 0.0f && h_drawn / 90u & 1u)) return;
    if (k > 16) k = 16;
    for (int32_t u = -8; u <= 8; u += 2) {               /* a cigar, its tower, its screw */
        int32_t w = u < -5 || u > 6 ? 1 : 3;
        for (int32_t v = -w; v <= w; v += 2) bar(x + (int32_t)(hs * (float)u - hc * (float)v) - 1, y + (int32_t)(hc * (float)u + hs * (float)v) - 1, 3, 3, h_ink(s, k));
    }
    for (int32_t v = -4; v <= 4; v += 2) bar(x - (int32_t)(hs * 10.0f + hc * (float)v) - 1, y + (int32_t)(-hc * 10.0f + hs * (float)v) - 1, 2, 2, h_ink(s, k * 2 / 3));
    bar(x + (int32_t)(hs * 2.0f) - 1, y + (int32_t)(hc * 2.0f) - 1, 3, 3, k > 9 ? C_WHITE : h_ink(s, k / 3));
}

static void h_dial(int32_t x, int32_t y, const sub_t *p, uint16_t ink)   /* which way a sub points: the one thing its captain always knows */
{
    sumo_disc(x, y, 13, RGB(60, 74, 98));
    sumo_disc(x, y, 11, RGB(10, 18, 34));
    for (int32_t i = -4; i <= 10; i += 2) bar(x + (int32_t)(dr_sin(p->a) * (float)i) - 1, y - (int32_t)(dr_cos(p->a) * (float)i) - 1, 3, 3, i > 4 ? C_WHITE : ink);
}

static void harpoon_scene(void)
{
    int32_t y0 = h_demo ? -18 : 32, i, x, y;
    bar(0, 0, 240, 240, RGB(6, 14, 30));
    for (i = 0; i < 26; i++) bar((i * 83 + (int32_t)(h_drawn / 260u)) % 250 - 6, y0 + i * 47 % 206, 6, 1, RGB(12, 26, 48));
    for (i = 0; i < hg.rocks; i++) {
        int32_t r = (int32_t)hg.rr[i];
        x = (int32_t)hg.rx[i];
        y = y0 + (int32_t)hg.ry[i];
        for (int s = 0; s < 2; s++) {                    /* a ping's ring lights a rock as it passes */
            float d = hp_far(hg.rx[i] - hg.p[s].rx, hg.ry[i] - hg.p[s].ry) - hg.p[s].ring;
            if (hg.p[s].ring > 0.0f && d < 14.0f && d > -40.0f) sumo_disc(x, y, r + 1, h_ink(s, 7));
        }
        sumo_disc(x, y, r, RGB(30, 42, 62));
        sumo_disc(x - r / 5, y - r / 5, r * 3 / 5, RGB(42, 56, 78));
    }
    for (int s = 0; s < 2; s++) {
        const sub_t *p = &hg.p[s];
        if (p->ring > 0.0f)
            for (i = 0; i < 72; i++) {
                x = (int32_t)(p->rx + dr_sin(5.0f * (float)i) * p->ring);
                y = y0 + (int32_t)(p->ry - dr_cos(5.0f * (float)i) * p->ring);
                if (y >= y0) bar(x - 1, y - 1, 3, 3, h_ink(s, 15 - (int32_t)(p->ring / 13.0f)));
            }
    }
    for (i = 0; i < HP_BUB; i++) {
        const puff_t *b = &hg.b[i];
        if (b->t <= 0.0f) continue;
        x = (int32_t)b->x;
        y = y0 + (int32_t)b->y;
        bar(x - 2, y - 1, 3, 3, h_ink(b->by, (int32_t)(b->t * 11.0f)));
        bar(x + 2, y + 2, 2, 2, h_ink(b->by, (int32_t)(b->t * 8.0f)));
    }
    h_sub(0, y0);
    h_sub(1, y0);
    for (int s = 0; s < 2; s++) {
        const sub_t *p = &hg.p[s];
        if (!p->shot) continue;
        for (i = 0; i < 9; i++) bar((int32_t)(p->hx - p->hdx * (float)(i * 2)) - 1, y0 + (int32_t)(p->hy - p->hdy * (float)(i * 2)) - 1, i ? 2 : 4, i ? 2 : 4, i ? h_ink(s, 14 - i) : C_WHITE);
    }
    if (h_boom && h_drawn - h_boom < 420u) {
        int32_t r = 6 + (int32_t)(h_drawn - h_boom) / 26;
        sumo_disc((int32_t)h_bx, y0 + (int32_t)h_by, r, RGB(236, 92, 40));
        sumo_disc((int32_t)h_bx, y0 + (int32_t)h_by, r * 3 / 5, RGB(255, 226, 130));
    }
    if (h_demo) return;
    bar(0, 0, 240, 32, C_BLACK);
    for (int s = 0; s < 2; s++) {
        const sub_t *p = &hg.p[s];
        uint16_t ink = h_ink(s, 16);
        int32_t l = s ? 126 : 36, w;
        h_dial(s ? 225 : 15, 15, p, ink);
        for (i = 0; i < p->hull; i++) bar(s ? 199 - i * 14 : 36 + i * 14, 2, 11, 7, ink);
        w = 78 - (int32_t)(u_clamp(p->ping / HP_PING, 0.0f, 1.0f) * 78.0f);
        bar(l, 13, 78, 6, RGB(44, 50, 64));              /* the ping, then the harpoon */
        bar(s ? l + 78 - w : l, 13, w, 6, w >= 78 ? RGB(150, 240, 190) : RGB(60, 110, 90));
        w = 78 - (int32_t)(u_clamp(p->load / HP_LOAD, 0.0f, 1.0f) * 78.0f);
        bar(l, 23, 78, 6, RGB(44, 50, 64));
        bar(s ? l + 78 - w : l, 23, w, 6, w >= 78 ? RGB(255, 226, 130) : RGB(120, 100, 50));
    }
    if (hg.st == HK_READY) {
        bar(16, 86, 208, 72, C_BLACK);
        centred(120, 94, 2, opt(HP_VERSUS) ? "SELECT AND K1 TURN" : "ANY KNOB TURNS", C_WHITE);
        centred(120, 110, 2, "THREE LIT KEYS", RGB(255, 225, 110));
        centred(120, 124, 2, "ENGINE - PING - HARPOON", RGB(255, 225, 110));
        centred(120, 142, 2, "THEN THE LIGHT GOES", RGB(130, 150, 180));
    }
}

#ifdef PLAT_HOST
static int harpoon_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = hg.st;
    else if (!strcmp(what, "x0")) *got = (int)hg.p[0].x;
    else if (!strcmp(what, "x1")) *got = (int)hg.p[1].x;
    else if (!strcmp(what, "head0")) *got = (int)(hg.p[0].want + 0.5f);
    else if (!strcmp(what, "head1")) *got = (int)(hg.p[1].want + 0.5f);
    else if (!strcmp(what, "show0")) *got = (int)(hg.p[0].show * 100.0f);
    else if (!strcmp(what, "show1")) *got = (int)(hg.p[1].show * 100.0f);
    else if (!strcmp(what, "ping0")) *got = (int)(hg.p[0].ping * 10.0f);
    else if (!strcmp(what, "load1")) *got = (int)(hg.p[1].load * 10.0f);
    else return 0;
    return 1;
}
#endif

static const cart_t HARPOON_CART = {
    "HARPOON", RGB(110, 190, 255),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}},
     {"HULLS", 3, 1, {"1", "3", "5"}}, {"SEA", 2, 0, {"DUSK", "DARK"}}},
    harpoon_start, harpoon_step, harpoon_knob, harpoon_changes, harpoon_scene, CART_EXPECT(harpoon_expect),
    TF_KL0 | TF_KL1 | TF_KL2 | TF_KR0 | TF_KR1 | TF_KR2};
