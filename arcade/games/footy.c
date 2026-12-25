/* SPDX-License-Identifier: GPL-3.0-or-later
 * FOOTY: the controls, the drawing and the sound; the rules are in footy_rules.h. Each player has a half of the screen and
 * stands behind the ball; both have the same spot and the same wind. */
#include "footy_rules.h"

enum { FTO_VERSUS, FTO_LEVEL, FTO_KICKS };
static foot_t ft;
static uint8_t ft_demo, ft_force;
static float ft_owed, ft_blown, ft_gone;            /* how far the wind has carried things, to the right and away; metres */
static uint32_t ft_drawn, ft_hum;
static int32_t ft_l, ft_r;                               /* the half being drawn: its first column, and the one after its last */
static const uint16_t FT_INK[2] = {C_CY, C_OR};
#define FT_HOR 104                       /* the horizon's row */
#define FT_LENS 160.0f
#define FT_EYE 2.7f                      /* metres up, and this far behind the ball */
#define FT_BACK 5.0f

static void footy_start(int demo)
{
    static const uint8_t OF[3] = {5, 10, 15};
    ft_demo = (uint8_t)demo;
    ft_owed = 0.0f;
    ft_force = 1;
    ft_hum = 0;
    if (demo) ft_new(&ft, 1, 1, 1, 10, seed());
    else ft_new(&ft, 0, !opt(FTO_VERSUS), opt(FTO_LEVEL), OF[opt(FTO_KICKS)], seed());
}

static void ft_tally(char *d, uint32_t room, const boot_t *p)    /* as they write it: goals, behinds, points */
{
    char t[8];
    num(t, (uint32_t)p->goals); put(d, room, t);
    put(d, room, ".");
    num(t, (uint32_t)p->behinds); put(d, room, t);
    put(d, room, ".");
    num(t, (uint32_t)p->points); put(d, room, t);
}

static void footy_event(int s, uint32_t ev)
{
    if (ft_demo) return;
    if (ev & FTV_KICK) beep(ev & FTV_WILD ? 87 : 175, 70);
    if (ev & FTV_GOAL) { note(s ? 13184u : 10465u, 2); if (!ft.p[s].cpu) say("GOAL", ""); }
    else if (ev & FTV_BEHIND) { beep(s ? 784 : 659, 110); if (!ft.p[s].cpu) say("BEHIND", ""); }
    else if (ev & FTV_POST) { beep(1976, 60); if (!ft.p[s].cpu) say("POST", ""); }
    else if (ev & FTV_MISS) { beep(110, 180); if (!ft.p[s].cpu) say("MISS", ""); }
}

static void footy_over(void)
{
    static char under[28];
    int a = ft.p[0].points, b = ft.p[1].points, two = opt(FTO_VERSUS);
    under[0] = 0;
    ft_tally(under, sizeof under, &ft.p[0]);
    put(under, sizeof under, " TO ");
    ft_tally(under, sizeof under, &ft.p[1]);
    game_over(a == b ? "A DRAW" : two ? a > b ? "LEFT WINS" : "RIGHT WINS" : a > b ? "YOU WIN" : "FM-1 WINS", under, two || a > b);
}

static void footy_step(float dt)
{
    uint32_t k = keys_down(), now = plat_ms(), by[2];
    if (!ft_demo) {                      /* either key of a pair; alone, any of the four */
        int two = opt(FTO_VERSUS);
        ft.p[0].key = (k & (KEY_L1 | KEY_L2 | (two ? 0u : KEY_R1 | KEY_R2))) != 0u;
        if (two) ft.p[1].key = (k & (KEY_R1 | KEY_R2)) != 0u;
        for (int s = 0; s <= two; s++)
            if (ft.p[s].st == FTP_AIM && ft.p[s].hold > 0.0f && now - ft_hum > 60u) {    /* the power, rising */
                float w = ft.p[s].hold / FT_FULL;
                ft_hum = now;
                beep(w > FT_RED ? 140u : (s ? 260u : 200u) + (uint32_t)(w * 420.0f), 22);
            }
    }
    ft_blown += dr_sin(ft.from) * ft.wind * 0.34f * dt;
    ft_gone += dr_cos(ft.from) * ft.wind * 0.34f * dt;
    if (ft_blown > 960.0f || ft_blown < -960.0f) ft_blown = 0.0f;
    if (ft_gone > 960.0f || ft_gone < -960.0f) ft_gone = 0.0f;
    for (ft_owed += dt; ft_owed >= STEP; ft_owed -= STEP) {
        uint32_t ev = ft_step(&ft, by);
        for (int s = 0; s < 2; s++) if (by[s]) footy_event(s, by[s]);
        if (ev & FTV_END) { if (ft_demo) { footy_start(1); return; } footy_over(); }
        else if ((ev & FTV_NEW) && !ft_demo) beep(659, 60);
    }
}

static void footy_knob(int k, int32_t d, int fast)       /* two players: SELECT left, K1 right; one: any knob */
{
    if (opt(FTO_VERSUS) && k != KNOB_SEL && k != 0) return;
    ft_turn(&ft, opt(FTO_VERSUS) && k == 0, (int)(fast ? d * 2 : d));
}

static void footy_changes(void)
{
    uint32_t now = plat_ms();
    if (!ft_force && now - ft_drawn < 33u) return;
    ft_force = 0;
    ft_drawn = now;
    dirty(0, 0, 240, ft_demo ? DEMO_H : 240);
}

static void ft_bar(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)       /* within the half */
{
    if (x < ft_l) { w += x - ft_l; x = ft_l; }
    if (x + w > ft_r) w = ft_r - x;
    if (w > 0 && h > 0) bar(x, y, w, h, c);
}

static void ft_egg(int32_t x, int32_t y, int32_t a, int32_t b, uint16_t c)       /* half as wide as a, half as high as b */
{
    for (int32_t i = -b; i <= b; i++) {
        int32_t w = a;
        while (w > 0 && w * w * (b * b + b) + i * i * (a * a + a) > (a * a + a) * (b * b + b)) w--;
        ft_bar(x - w, y + i, 2 * w + 1, 1, c);
    }
}

static void ft_see(int32_t cx, float side, float out, float up, int32_t *x, int32_t *y)
{
    float q = FT_LENS / (out + FT_BACK);
    *x = cx + (int32_t)(side * q + 500.5f) - 500;
    *y = FT_HOR + (int32_t)((FT_EYE - up) * q + 500.5f) - 500;
}

static void ft_kicker(int s, int32_t x, int32_t y, float t)      /* from behind: a koala on the left, an emu on the right. t: since the kick, < 0: not yet */
{
    int leg = t >= 0.0f && t < 0.45f;
    uint16_t ink = FT_INK[s], dark = s ? RGB(150, 72, 18) : RGB(18, 96, 116);
    int32_t sway = t < 0.0f ? (int32_t)(ft_drawn / 300u) & 1 : 0;
    ft_egg(x, y + 1, 14, 3, RGB(50, 98, 44));
    if (s) {
        ft_bar(x - 6, y - 14, 3, 15, RGB(90, 74, 62));
        ft_bar(x - 9, y - 1, 7, 3, RGB(60, 50, 44));
        if (leg) { ft_bar(x + 4, y - 16, 10, 3, RGB(90, 74, 62)); ft_bar(x + 13, y - 20, 3, 6, RGB(60, 50, 44)); }
        else { ft_bar(x + 4, y - 14, 3, 15, RGB(90, 74, 62)); ft_bar(x + 2, y - 1, 7, 3, RGB(60, 50, 44)); }
        ft_bar(x - 2, y - 50 + sway, 5, 22, RGB(120, 110, 112));         /* its neck */
        ft_egg(x, y - 52 + sway, 5, 5, RGB(64, 54, 52));
        ft_bar(x - 2, y - 60 + sway, 1, 4, RGB(64, 54, 52));
        ft_bar(x + 1, y - 61 + sway, 1, 5, RGB(64, 54, 52));
        ft_egg(x, y - 22 + sway, 14, 11, RGB(92, 70, 56));
        ft_egg(x, y - 24 + sway, 12, 8, ink);
        for (int i = 0; i < 5; i++) ft_bar(x - 10 + i * 5, y - 15 + sway, 2, 6, RGB(66, 48, 40));
    } else {
        ft_bar(x - 8, y - 8, 6, 9, RGB(132, 136, 148));
        if (leg) ft_bar(x + 4, y - 12, 14, 6, RGB(132, 136, 148));
        else ft_bar(x + 3, y - 8, 6, 9, RGB(132, 136, 148));
        ft_egg(x, y - 18 + sway, 11, 12, RGB(150, 154, 166));
        ft_egg(x, y - 18 + sway, 10, 9, ink);
        ft_bar(x - 14, y - 23 + sway, 4, 11, RGB(132, 136, 148));
        ft_bar(x + 11, y - 23 + sway, 4, 11, RGB(132, 136, 148));
        ft_egg(x - 11, y - 43 + sway, 6, 6, RGB(132, 136, 148));         /* its ears */
        ft_egg(x + 11, y - 43 + sway, 6, 6, RGB(132, 136, 148));
        ft_egg(x - 12, y - 42 + sway, 3, 3, RGB(214, 214, 222));
        ft_egg(x + 12, y - 42 + sway, 3, 3, RGB(214, 214, 222));
        ft_egg(x, y - 37 + sway, 11, 9, RGB(150, 154, 166));
    }
    ft_bar(x - 2, y - 26 + sway, 2, 9, C_WHITE);         /* 11 */
    ft_bar(x + 2, y - 26 + sway, 2, 9, C_WHITE);
    ft_bar(x - 9, y - 14 + sway, 19, 2, dark);
}

static void ft_ball(int32_t x, int32_t y, int32_t r, int turn)   /* end over end */
{
    int32_t a = r * 2 / 3, b = r;
    if (a < 1) a = 1;
    if (b < 2) b = 2;
    if (turn & 1) { int32_t q = a; a = b; b = q; }
    ft_egg(x, y, a + 1, b + 1, RGB(70, 16, 20));
    ft_egg(x, y, a, b, RGB(214, 52, 44));
    if (r > 4) { if (turn & 1) ft_bar(x - 3, y - 1, 7, 1, C_WHITE); else ft_bar(x, y - 3, 1, 7, C_WHITE); }
}

static void ft_half(int s)
{
    static const uint16_t HAT[6] = {RGB(214, 90, 90), RGB(90, 160, 214), RGB(232, 196, 90), RGB(130, 190, 110), RGB(226, 226, 232), RGB(190, 120, 200)};
    const boot_t *p = &ft.p[s];
    int32_t x0 = s * 120, cx = x0 + 60, x, y, z, gy, ug, i;
    int joy = p->said && (p->how == FTR_GOAL);
    float hs = dr_sin(p->a + p->shake) / dr_cos(p->a + p->shake);
    char t[12];
    ft_l = x0 + (s ? 1 : 0);
    ft_r = x0 + (s ? 120 : 119);
    ft_bar(x0, 0, 120, 60, RGB(116, 184, 232));          /* a fine afternoon */
    ft_bar(x0, 60, 120, 26, RGB(158, 208, 238));
    for (i = 0; i < 3; i++) {                            /* clouds: they go with the wind */
        x = ((i * 67 + 20 + (int32_t)(ft_blown * 2.0f)) % 160 + 160) % 160 - 26 + x0;
        ft_bar(x, 34 + i * 13, 26, 5, RGB(236, 244, 250));
        ft_bar(x + 5, 31 + i * 13, 14, 4, C_WHITE);
    }
    ft_see(cx, 0.0f, ft.far, 0.0f, &x, &ug);             /* the middle of the goal */
    gy = FT_HOR + (int32_t)(FT_EYE * FT_LENS / (ft.far + 10.0f * u_abs(dr_sin(ft.slant)) + 3.0f + FT_BACK));     /* where the grass ends, behind it */
    ft_bar(x0, 80, 120, gy - 80, RGB(74, 70, 98));       /* the stand, the crowd in it */
    ft_bar(x0, 77, 120, 4, RGB(206, 208, 218));
    for (i = 0; i < 60; i++) {
        x = x0 + 3 + i % 15 * 8 + (i / 15 & 1) * 4;
        y = 85 + i / 15 * 6 - (joy && (ft_drawn / 90u + (uint32_t)i) & 1u ? 2 : 0);
        ft_bar(x, y, 4, 3, HAT[(i * 7 + i / 15) % 6]);
        ft_bar(x + 1, y - 2, 2, 2, i % 3 ? RGB(232, 186, 150) : RGB(150, 100, 70));
    }
    ft_bar(x0, gy - 7, 120, 6, s ? RGB(226, 120, 52) : RGB(40, 132, 160));       /* the fence */
    for (z = 0; z < 9; z++) {                            /* the grass, in mown stripes */
        static const uint8_t AT[10] = {0, 3, 7, 12, 19, 29, 42, 60, 84, 140};
        ft_bar(x0, gy - 1 + AT[z], 120, AT[z + 1] - AT[z], z & 1 ? RGB(78, 152, 66) : RGB(90, 168, 74));
    }
    for (i = -26; i < 26; i++) {                         /* the goal line, as it lies from here */
        float a, b, c, d;
        int32_t u, v;
        ft_place(&ft, (float)i, 0.0f, &a, &b);
        ft_place(&ft, (float)i + 1.0f, 0.0f, &c, &d);
        ft_see(cx, a, b, 0.0f, &x, &y);
        ft_see(cx, c, d, 0.0f, &u, &v);
        ft_bar(x, y, u - x + 1, 1, C_WHITE);
        if (i > -5 && i < 5) {                           /* the goal square: its front, its sides */
            float m = (float)i * 0.7f;
            ft_place(&ft, m, 9.0f, &a, &b);
            ft_see(cx, a, b, 0.0f, &x, &y);
            ft_bar(x, y, 3, 1, C_WHITE);
            for (int e = -1; e <= 1; e += 2) {
                ft_place(&ft, 3.2f * (float)e, 4.5f + (float)i, &a, &b);
                ft_see(cx, a, b, 0.0f, &x, &y);
                ft_bar(x, y, 1, 2, C_WHITE);
            }
        }
    }
    for (int o = 0; o < 4; o++) {                        /* the posts, the far ones first: two tall ones, a short one on each side */
        int tall, w;
        float a, b;
        int32_t g, xg;
        i = ft.slant > 0.0f ? 3 - o : o;
        tall = i == 1 || i == 2;
        ft_place(&ft, ((float)i - 1.5f) * FT_GAP, 0.0f, &a, &b);
        w = FT_LENS / (b + FT_BACK) > 4.4f ? 3 : 2;
        ft_see(cx, a, b, tall ? 13.0f : 8.0f, &x, &y);
        ft_see(cx, a, b, 0.0f, &xg, &g);
        ft_bar(x - 1, y, w, g - y, p->how == FTR_POST && p->said && (ft_drawn / 80u & 1u) ? RGB(255, 226, 90) : C_WHITE);
        ft_bar(x - 1, g - 8, w, 8, FT_INK[s]);
        if (tall) {                                      /* the flag: limp, or straight out */
            float k = u_clamp(u_abs(dr_sin(ft.from)) * ft.wind / 26.0f, 0.06f, 1.0f), fx = 0.0f, fy = 0.0f;
            int32_t to = ft.from > 180.0f ? -1 : 1, beat = (int32_t)(ft_drawn / (150u - (uint32_t)(k * 100.0f)));
            for (int32_t j = 0; j < 16; j++) {
                float sag = u_clamp((1.0f - k) * (0.55f + 0.12f * (float)j), 0.0f, 1.0f);
                fx += 1.0f - sag;
                fy += sag;
                ft_bar(x + to * (2 + (int32_t)fx), y + (int32_t)fy + (j > 3 && ((j - beat) & 7) < 4 ? 1 : 0), 2, 6, j & 4 ? C_WHITE : RGB(232, 50, 56));
            }
        }
    }
    {                                                    /* the goal umpire: a flag for a behind, two for a goal */
        int flags = p->said ? p->how == FTR_GOAL ? 2 : p->how == FTR_BEHIND || p->how == FTR_POST ? 1 : 0 : 0;
        ft_bar(cx - 3, ug - 9, 6, 9, C_WHITE);
        ft_bar(cx - 2, ug - 13, 4, 4, RGB(238, 190, 150));
        ft_bar(cx - 3, ug - 14, 6, 2, C_WHITE);
        for (i = 0; i < flags; i++) {
            z = (int32_t)(ft_drawn / 110u) % 3 * 2;
            ft_bar(cx + (i ? -7 : 5) + (i ? -z / 2 : z / 2), ug - 19 + z, 2, 13, RGB(60, 60, 70));
            ft_bar(cx + (i ? -15 : 6) + (i ? -z / 2 : z / 2), ug - 19 + z, 9, 7, C_WHITE);
        }
    }
    if (p->st == FTP_AIM && !p->cpu) {                  /* the aim: along the grass, and a mark up at the goal */
        for (i = 0; i < 9; i++) {
            float d = 1.0f + (ft.far - 1.0f) * (float)(i * i) / 64.0f;
            int32_t r;
            ft_see(cx, d * hs, d, 0.0f, &x, &y);
            r = i < 3 ? 4 : i < 6 ? 3 : 2;
            ft_bar(x - r / 2, y - r / 2, r, r, i & 1 ? C_WHITE : FT_INK[s]);
        }
        ft_see(cx, ft.far * hs, ft.far, 5.5f, &x, &y);
        if (x < ft_l + 5) x = ft_l + 5;
        if (x > ft_r - 6) x = ft_r - 6;
        ft_bar(x - 6, y - 1, 13, 3, C_BLACK);
        ft_bar(x - 1, y - 6, 3, 13, C_BLACK);
        ft_bar(x - 5, y, 11, 1, FT_INK[s]);
        ft_bar(x, y - 5, 1, 11, FT_INK[s]);
    }
    {                                                    /* the ball, and who kicks it */
        float at = p->st == FTP_AIM || p->how == FTR_LATE ? 0.0f : p->t * p->v, len = p->st == FTP_AIM ? 1.0f : p->len, u, up, side = 0.0f;
        int32_t r;
        if (at > len) at = len;
        u = at / len;
        up = 0.35f + 0.9f * len * u * (1.0f - u);
        if (p->st != FTP_AIM && p->how != FTR_LATE) side = ft_side(&ft, p->wind, p->dir, p->v, at);
        ft_see(cx, side, at, 0.0f, &x, &y);
        r = (int32_t)(58.0f / (at + FT_BACK));
        if (at > 0.0f) ft_egg(x, y, r > 2 ? r : 2, 1, RGB(52, 104, 46));
        ft_see(cx, side, at, up, &x, &y);
        if (at < 12.0f) ft_kicker(s, cx - 22, FT_HOR + 100, p->st == FTP_AIM || p->how == FTR_LATE ? -1.0f : p->t);
        ft_ball(x, y, r > 2 ? r : 2, at > 0.0f && at < len ? (int)(p->t * 11.0f) : 0);
        if (at >= 12.0f) ft_kicker(s, cx - 22, FT_HOR + 100, p->t);
    }
    for (i = 0; i < 18; i++) {                           /* leaves, on the wind */
        float side = (float)((i * 37) % 60) * 0.25f + ft_blown, out = (float)((i * 23) % 44) * 0.25f + ft_gone, up;
        while (side < 0.0f) side += 15.0f;
        while (side >= 15.0f) side -= 15.0f;
        while (out < 0.0f) out += 11.0f;
        while (out >= 11.0f) out -= 11.0f;
        up = 0.4f + (float)(i % 5) * 0.65f + 0.35f * dr_sin((float)((ft_drawn / 4u + (uint32_t)i * 71u) % 360u));
        ft_see(cx, side - 7.5f, out + 3.0f, up, &x, &y);
        z = out < 3.0f ? 5 : out < 7.0f ? 4 : 3;
        ft_bar(x, y, (ft_drawn / 120u + (uint32_t)i) & 1u ? z : z / 2 + 1, z, i % 3 ? RGB(255, 196, 60) : RGB(214, 96, 40));
    }
    if (ft_demo) return;
    if (p->st == FTP_AIM) {                              /* the power: green is far enough, red is wild */
        float need = ft_need(&ft), w = u_clamp(p->hold / FT_FULL, 0.0f, 1.0f);
        x = s ? 229 : 3;
        bar(x, 140, 8, 72, C_BLACK);
        if (ft.level < 2) bar(x + 1, 211 - (int32_t)(FT_RED * 70.0f), 6, (int32_t)((FT_RED - need) * 70.0f), RGB(44, 116, 56));
        bar(x + 1, 141, 6, (int32_t)((1.0f - FT_RED) * 70.0f), RGB(128, 34, 34));
        z = (int32_t)(w * 70.0f);
        bar(x + 1, 211 - z, 6, z, w > FT_RED ? RGB(255, 60, 50) : w > need && ft.level < 2 ? RGB(110, 240, 130) : RGB(255, 214, 80));
    }
    if (p->said || p->how == FTR_LATE) {
        static const char *const WORD[7] = {"", "GOAL", "BEHIND", "POST", "WIDE", "SHORT", "LATE"};
        bar(cx - 48, 146, 96, 38, C_BLACK);
        centred(cx, 151, 3, WORD[p->how], p->how == FTR_GOAL ? RGB(255, 226, 90) : p->how == FTR_BEHIND || p->how == FTR_POST ? C_WHITE : RGB(255, 110, 90));
        num(t, p->how == FTR_GOAL ? 6u : p->how == FTR_BEHIND || p->how == FTR_POST ? 1u : 0u);
        put(t, sizeof t, p->how == FTR_BEHIND || p->how == FTR_POST ? " POINT" : " POINTS");
        centred(cx, 171, 2, t, FT_INK[s]);
    }
}

static void footy_scene(void)
{
    char t[24], q[8];
    ft_half(0);
    ft_half(1);
    bar(119, 0, 2, 240, C_BLACK);
    if (ft_demo) return;
    bar(0, 0, 240, 22, C_BLACK);
    for (int s = 0; s < 2; s++) {
        num(t, (uint32_t)ft.p[s].points);
        blocks(s ? 236 - blocks_w(t, 3) : 6, 4, 3, t, FT_INK[s]);
    }
    num(t, (uint32_t)ft.n);
    put(t, sizeof t, " OF ");
    num(q, (uint32_t)ft.of);
    put(t, sizeof t, q);
    centred(120, 6, 2, t, C_WHITE);
    bar(0, 218, 240, 22, C_BLACK);
    if (ft.st == FTK_AIM && ft.t < 5.0f && (ft.p[0].st == FTP_AIM || ft.p[1].st == FTP_AIM)) {
        put(t + (t[0] = 0), sizeof t, "KICK IN ");
        num(q, (uint32_t)(ft.t + 0.99f));
        put(t, sizeof t, q);
        centred(120, 224, 2, t, ft_drawn / 200u & 1u ? RGB(255, 110, 90) : C_WHITE);
    } else if (ft.n == 1 && ft.st == FTK_AIM) centred(120, 224, 2, opt(FTO_VERSUS) ? "SEL AND K1 AIM - HOLD A KEY" : "KNOB AIMS - HOLD A KEY", RGB(255, 226, 110));
    else {
        num(t, (uint32_t)ft.far);
        put(t, sizeof t, " METRES");
        centred(120, 224, 2, ft.n == 2 && ft.level && ft.st == FTK_AIM ? "LET GO WHEN IT IS STEADY" : t, ft.n == 2 && ft.level && ft.st == FTK_AIM ? RGB(255, 226, 110) : GREY);
    }
}

#ifdef PLAT_HOST
static int footy_expect(const char *what, int *got)
{
    if (!strcmp(what, "phase")) *got = ft.st;
    else if (!strcmp(what, "n")) *got = ft.n;
    else if (!strcmp(what, "aim0")) *got = (int)ft.p[0].a + 50;
    else if (!strcmp(what, "aim1")) *got = (int)ft.p[1].a + 50;
    else if (!strcmp(what, "st0")) *got = ft.p[0].st;
    else if (!strcmp(what, "st1")) *got = ft.p[1].st;
    else if (!strcmp(what, "points0")) *got = ft.p[0].points;
    else if (!strcmp(what, "points1")) *got = ft.p[1].points;
    else return 0;
    return 1;
}
#endif

static const cart_t FOOTY_CART = {
    "FOOTY", RGB(255, 214, 80),
    {{"VERSUS", 2, 0, {"FM-1", "PLAYER"}}, {"LEVEL", 3, 1, {"EASY", "NORMAL", "HARD"}}, {"KICKS", 3, 1, {"5", "10", "15"}}},
    footy_start, footy_step, footy_knob, footy_changes, footy_scene, CART_EXPECT(footy_expect), 0};
